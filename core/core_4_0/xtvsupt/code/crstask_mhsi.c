/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  CRID Resolver Database Search task
*  File Name           :  crstask_mhsi.c
*  Author              :  Yvonne Mendonsa
*  Originated          :  Nov 18 2010
*
*  Description         :  Main entry point for CRID Resolver database search task
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:15:00  $
*
******************************************************************************/

#ifdef ENABLE_MHSI_SUPPORT

#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes */
#include "rtc.h"
#include "tv_core.h"
#include "xpush_types.h"
#include "coretask.h"
#include "coredbg.h"
#include "enqutils.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"

/* Intramodule includes */
#include "cmi_cmm.h"        /* MEMORY_TAG definition  */
#include "crcommon.h"
#include "crsevent.h"
#include "crsmain.h"
#include "crievent.h"
#include "cridsrs.h"

/*******************************************************************************
    LOCAL MACROS
*******************************************************************************/
#define THIS_TASK                       (CRS_TASK)  /* This task id */

/* Some useful numbers in case I can't set am application timer */
#define MAX_ATTEMPTS_TO_SET_TIMER      (100)
/* Time to sleep after each failed attempt to set timer. Units are
   OSTimeDly units (1 unit = 10ms) */
#define TIMER_RETRY_SLEEP_TIME  (100)   /* wait 1 second before trying again */
#define SEARCH_SLICE_DURATION  (50) /*in ticks*/
#define COMPLETE_NOTIFICATION_TIMEOUT        (1 * 60 * 50)    /* 1 minute (in terms of timer ticks)*/
#define IMM_SEARCH_GROUP_DB_UPDATE_TIMEOUT             (1 * 60 * 50)    /* 1 minute (in terms of timer ticks)*/
#define DEFAULT_BG_SEARCH_TRIGGER_INTERVAL             (30 * 60 * 50)    /* 30 minutes (in terms of timer ticks)*/


/*******************************************************************************
    LOCAL DATA
*******************************************************************************/
OS_EVENT *             CRS_EV_QUEUE;                      /* Event queue for this task */

static ULONG           startup_timer = 0;                 /* Initialisation completed timer */
static ULONG           imm_search_timer = INVALID_TIMER_ID;   /* Immediate search timer */
static ULONG           bg_search_timer = INVALID_TIMER_ID;   /* Periodic search timer */
static ULONG           complete_ntfn_timer = INVALID_TIMER_ID;   /* Timer for complete notification */


/*******************************************************************************
    LOCAL FUNCTION PROTOTYPES
*******************************************************************************/
PRVFUNC void InitSearchTask(void);
PRVFUNC STATUS SetStartupTimer (ULONG delay);

/*******************************************************************************
    EXTERNALLY VISIBLE FUNCTIONS
*******************************************************************************/
/******************************************************************************
 *
 *  Function Name : ResumeSearch
 *  Description   : This function resumes Immediate/BG/Push searches (if they
 *                  are in progress) and resets the corresponding timers according
 *                  to the following priority order:
 *                  a)Immediate search
 *                  b)Retrieval of Push crids
 *                  c)Push search
 *                  d)Background (Periodic) search
 *
 *  Returns       : status
 *****************************************************************************/
STATUS ResumeSearch (void)
{
    STATUS status = OK;
    if ((CRS_SEARCH_STATE_PROGRESS == GetImmediateSearchState()) && (!IsGroupDBPending()))
    {
        ClearSearchTimer(SEARCH_TIMER_IMM);
        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_CB_ScheduleListener", "Resuming Immediate Search"));
        SetSearchTimer(&imm_search_timer,SEARCH_SLICE_DURATION, CR_S_EV_IMMEDIATE_SEARCH_SLICE);
    }
#ifdef XPUSH_USED
    else if (CRS_SEARCH_STATE_GET_PUSH_CRIDS == GetPushCridSearchState())
    {
        /*get push crids*/
        DoRetrievePushCrids();
    }
    else if (CRS_SEARCH_STATE_PROGRESS == GetPushCridSearchState())
    {
        /*Get Push events*/
        DoPushEventSearch();

    }
#endif
    else if (CRS_SEARCH_STATE_PROGRESS == GetBackgroundSearchState() && (IsSegmentCompleteNotification()))
    {
        ClearSearchTimer(SEARCH_TIMER_BG);
        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_CB_ScheduleListener", "Resuming Background Search"));
        SetSearchTimer(&bg_search_timer,SEARCH_SLICE_DURATION, CR_S_EV_PERIODIC_SEARCH_SLICE);
    }
    else if (CRS_SEARCH_STATE_COMPLETED == GetBackgroundSearchState())
    {
        if (bg_search_timer == INVALID_TIMER_ID) /*to prevent BG timer getting reset when it already running after a BG search is completed*/
        {
            /*if BG search is completed start 30 min timer again*/
            SetSegmentUpdated(FALSE);
            SetSegmentCompleteNotification(FALSE);
            CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_CB_ScheduleListener", "Setting BG Search timer"));
            SetSearchTimer (&bg_search_timer,DEFAULT_BG_SEARCH_TRIGGER_INTERVAL, CR_S_EV_PERIODIC_SEARCH);
        }

    }

    return (status);
}
/******************************************************************************
 *
 *  Function Name : EventCRSearchTask
 *  Description   : CRID Resolver Search Task.
 *
 *  Parameters    : data
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/

PUBFUNC void EventCRSearchTask(void *data)
{
    OSMsg           *msg;
    UBYTE            err;
    ULONG           event;
    void *            payload;
    NDS_TIME      dont_care_time;
    ULONG           ticks_to_next_search;

    /* Wait for the task synchronisation semaphore */
    OSSemPend (task_sync_sem, 0,  &err);

    /* Initialise CRID Resolver Search task */
    InitSearchTask();

    /* Now return the semaphore back to the system */
    OSSemPost(task_sync_sem);

    /* Enter an endless loop */
    for (;;)
    {

        /* Wait to extract an event from the queue */
        /* Wait indefinitely if required */
        msg = OSQPend(CRS_EV_QUEUE, OS_NO_TIMEOUT, &err);

        /* Ignore any failures */
        if( err != OS_NO_ERR ) continue;

        /* Read event and payload */
        event = msg->msg_ev;
        payload = msg->msg_pl;

        /* Look for event handler for this event */
        switch (event)
        {

            case CR_S_EV_CHECK_STARTUP:
                        /* wait till TDT arrives */
                if (GetUtcNdsCurrentTime (&dont_care_time) == OK)
                {
                    /* Initialise the service routines (this initialisation needs
                       to be able to get the current time accurately, so it can't be
                       done until we know we have got the time) */
                    CrsMainInitialise (&ticks_to_next_search);

                    /* Let CRID resolver interface task know we are ready to start now */
                    CriSearchInitialised (CRS_TASK);

                    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EventCRSearchTask", "CR_S_EV_CHECK_STARTUP , Setting BG search timer" ));
                    /* Set Timer to start periodic searches */
                    SetSearchTimer (&bg_search_timer,DEFAULT_BG_SEARCH_TRIGGER_INTERVAL, CR_S_EV_PERIODIC_SEARCH);
                }
                else
                {
                    /* Not ready yet, so wait and try again later */
                    SetStartupTimer (STARTUP_CHECK_DELAY);
                }
            break;

            case CR_S_EV_GROUP_UPDATE_TIMEOUT:

                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EventCRSearchTask", "CR_S_EV_GROUP_UPDATE_TIMEOUT , resuming search" ));

                ClearSearchTimer(SEARCH_TIMER_IMM);
                SetGroupDBPending(FALSE);
                ResumeSearch();
            break;

            case CR_S_EV_IMMEDIATE_SEARCH:
            {

                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EventCRSearchTask", "CR_S_EV_IMMEDIATE_SEARCH"));

                /*will come on XTV crid addition OR MHSI first segment update
                 *(we are not checking that there are crids in store (cridStore >0) because for first segment
                 *update it is checked in the MHSI listener and if XTV triggered it would be > 0*/
                SetImmediateSearchState (CRS_SEARCH_STATE_PROGRESS);

                if ( INVALID_SEARCH_TAG == ((CR_S_PL_IMMEDIATE_SEARCH *)payload)->search_id)
                {
                    /* immediate search triggered from MHSI, so reset the imm search flag for all the crid in the requeast store */
                    UpdateSearchFlagInCridStore(IMM_SEARCH_MASK, MASK_SET);
                }
                else
                {
                    /* search triggered from XTV(new crid added); reset imm serach flag for the specified crid in the request store */
                    UpdateSearchFlagForCridInCridStore(((CR_S_PL_IMMEDIATE_SEARCH *)payload)->search_id, IMM_SEARCH_MASK, MASK_SET);
                    SetSegmentUpdated(TRUE); /*As XTV added the srid we need to do BG search for it too, even if update is not received.*/
                    SetSegmentCompleteNotification(TRUE);
                }
#ifndef ENABLE_IBSI_SUPPORT
                if (1 /*is groupdb pending? : MHSI to provide API to return correct status, for now we always assume pending*/ )
                {
                    /*keep immediate search waiting for trigger*/
                    ClearSearchTimer(SEARCH_TIMER_IMM);
                    SetSearchTimer(&imm_search_timer,IMM_SEARCH_GROUP_DB_UPDATE_TIMEOUT, CR_S_EV_GROUP_UPDATE_TIMEOUT);

                    SetGroupDBPending(TRUE);
                }
                else
                {
                    /* do not start imm search if GRB DB is pending */
                    if (IsGroupDBAvailable())
                    {
                        CrsActionImmediateSearch (((CR_S_PL_IMMEDIATE_SEARCH *)payload)->search_id);
                    }
                }
#else
                if (IsGroupDBAvailable())
                {
                    CrsActionImmediateSearch (((CR_S_PL_IMMEDIATE_SEARCH *)payload)->search_id);
                }
#endif
            }

            break;

            case CR_S_EV_SEMS_EITSC_COMPLETE:
                {                    
                    SEMS_Notify_MHSI_Schdule_Updated ((SEMS_PL_SEARCH *)payload);
                }
            break;


            case CR_S_EV_SEMS_EITSC_TIMEOUT:
                {
                TriggerSemsOnTimerTimeout( );
                }
            break;


            case CR_S_EV_IMMEDIATE_SEARCH_SLICE:
            {
                /*comes from immediate search timer timeout*/
                if (CridSRSsize() > 0)
                {
                    if (IsGroupDBAvailable())
                    {
                        DoImmediateSearchSlice(INVALID_SEARCH_TAG);
                    }
                }
                else
                {
                    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EventCRSearchTask", "CR_S_EV_IMMEDIATE_SEARCH_SLICE : Immediate search Completed!" ));
                    SetImmediateSearchState (CRS_SEARCH_STATE_COMPLETED);
                }

            }

                break;

            case CR_S_EV_COMPLETE_NTFN_TIMEOUT:
                /*We got timeout Complete notification for an Event DB update.
                So clear the notification timer and allow BG/Push search to be triggered.*/

                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EventCRSearchTask", "CR_S_EV_COMPLETE_NTFN_TIMEOUT" ));

                ClearSearchTimer(SEARCH_TIMER_COMPLETE_NTFN);

                if (IsGroupDBAvailable())
                {
                    ResumeSearch();
                }

                break;

            case CR_S_EV_PERIODIC_SEARCH:
                /*We'll get here after 30 min BG timer timesout.*/

                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EventCRSearchTask", "CR_S_EV_PERIODIC_SEARCH" ));

                if (CridSRSsize() > 0)/*search only if theres something to search for*/
                {
                    if (IsGroupDBAvailable())
                    {
                        if (TRUE == IsSegmentUpdated())
                        {
                            /*Set BG mask for all crids in store*/
                            UpdateSearchFlagInCridStore(BACK_SEARCH_MASK, MASK_SET);
                            SetBackgroundSearchState(CRS_SEARCH_STATE_PROGRESS);

                            if (IsSegmentCompleteNotification())
                            {
                                ResumeSearch();
                            }
                            else
                            {
                                /*Start timer for 1 min within which Complete notification should come. If timer times out without
                                  notification, start BG*/
                                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EventCRSearchTask", "CR_S_EV_PERIODIC_SEARCH : Complete Notification not received" ));
                                ClearSearchTimer(SEARCH_TIMER_COMPLETE_NTFN);
                                SetSearchTimer(&complete_ntfn_timer,COMPLETE_NOTIFICATION_TIMEOUT, CR_S_EV_COMPLETE_NTFN_TIMEOUT);
                            }
                        }
                        else
                        {
                            CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EventCRSearchTask", "CR_S_EV_PERIODIC_SEARCH : No segment updates from last search" ));
                            ClearSearchTimer(SEARCH_TIMER_BG);
                            SetSearchTimer (&bg_search_timer,DEFAULT_BG_SEARCH_TRIGGER_INTERVAL, CR_S_EV_PERIODIC_SEARCH);
                        }
                    }
                    else
                    {
                        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EventCRSearchTask", "CR_S_EV_PERIODIC_SEARCH : Group DB unavailable" ));
                        ClearSearchTimer(SEARCH_TIMER_BG);
                        SetSearchTimer (&bg_search_timer,DEFAULT_BG_SEARCH_TRIGGER_INTERVAL, CR_S_EV_PERIODIC_SEARCH);
                    }
                }
                else
                {
                    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EventCRSearchTask", "CR_S_EV_PERIODIC_SEARCH : No crids in store" ));
                    SetBackgroundSearchState(CRS_SEARCH_STATE_COMPLETED);
                }
                break;

            case CR_S_EV_PERIODIC_SEARCH_SLICE:
                /*BG is meant to be triggered/resumed. Go ahead with it*/
                if (IsGroupDBAvailable())
                {
                    DoPeriodicSearchSlice();
                }

                break;

#ifdef XPUSH_USED
            case CR_S_EV_GET_PUSH_CRIDS:
                SetPushCridSearchState (CRS_SEARCH_STATE_GET_PUSH_CRIDS);
                if (IsSegmentCompleteNotification())
                {
                    /*search push crids*/
                    ResumeSearch();
                }
                else
                {
                    /*start timer to wait to complete. If timer times out or complete comes, resume push search*/
                    ClearSearchTimer(SEARCH_TIMER_COMPLETE_NTFN);
                    SetSearchTimer (&complete_ntfn_timer,COMPLETE_NOTIFICATION_TIMEOUT, CR_S_EV_COMPLETE_NTFN_TIMEOUT);
                }

            break;

            case CR_S_EV_PUSH_SEARCH:

                UpdateSearchFlagForCridInCridStore(((CR_S_PL_PUSH_SEARCH *)payload)->search_id, PUSH_SEARCH_MASK, MASK_SET);
                SetPushCridSearchState(CRS_SEARCH_STATE_PROGRESS);

                if (IsGroupDBAvailable())
                {
                    /*search for the events for the crid*/
                    ResumeSearch();
                }

            break;
            case CR_S_EV_PUSH_PENDING_SEARCH:
            /* The push crid search state is already progress */
            if (IsGroupDBAvailable())
            {
                /* Resume the pedning search for the push events for the cridstore */
                ResumeSearch();
            }

            break;			
#endif /*XPUSH_USED*/

        case CR_S_EV_REMOVE_SEARCH:
            /* Remove all references to search for search id specified in payload */
            CrsActionRemoveSearch (((CR_S_PL_REMOVE_SEARCH *)payload)->search_id);
            break;

        default:
            /* This is not what we expect! */
            break;
        }

        /* Free the messagebuffer if there is a message */
        if (msg)
        {
            OSFreeMsgBuffer(msg);
        }
    }
}


/******************************************************************************
 *
 *  Function Name : CrsDoImmediateSearch
 *  Description   : Posts to CRS task to trigger immediate search. Called when
 *                  XTV adds a crid and from MHSI crid listener function when
 *                  first event segment is updated.
 *
 * Arguments      : search_id         id of search to perform
 *
 * Modifies       : None
 *
 * Returns        : void
 *
 *******************************************************************************/

PUBFUNC STATUS CrsDoImmediateSearch(CR_SEARCH_ID search_id, UBYTE source_task)
{
    STATUS                   status = OK;
    USHORT                   number_of_retries;  /* number of times to try to post */
    CR_S_PL_IMMEDIATE_SEARCH payload;            /* Payload for message */

    /* Load payload */
    payload.search_id = search_id;

    /* Check the originating task */
    if (THIS_TASK != source_task)
    {
        /* Request is of external origin. Try to post message a reasonable
           number of times before giving up */
        number_of_retries = 20;
    }
    else
    {
        /* This has originated from crstask, so it is probably a retry.
           Only try to post once, as if it fails due to a full queue, repeated
           attempts will deadlock. */
        number_of_retries = 1;
    }

    /* Post Immediate Search message to CRID Resolver Search task */
    status = OSQEasyPostDlyLoop(&payload,
                       sizeof(payload),
                       CRS_EV_QUEUE,
                       source_task,
                       CRS_TASK,
                       CR_S_EV_IMMEDIATE_SEARCH, 1, number_of_retries);


    /* Return status for the caller to worry about */
    return status;
}

/******************************************************************************
 *
 *  Function Name : CrsDoPeriodicSearch
 *  Description   : Externally visible callback into CRID Resolver search task
 *                  to start a new periodic search (or slice). This interface is only
 *                  called from within crstask itself, and then only to retry a
 *                  pervious periodic search if the database was unavailable
 *                  at that time. (Periodic searches are normally initiated from
 *                  a timer) Note that if this post fails then it is almost certainly
 *                  because the event queue is full. So don't keep trying to post!
 *
 * Arguments      : source_task        task of origin
 *
 * Modifies       : None
 *
 * Returns        : OK if post was successful, NOT_OK otherwise
 *
 *******************************************************************************/

PUBFUNC STATUS CrsDoPeriodicSearch(UBYTE source_task)
{
    STATUS                   status = NOT_OK;

    /* Do a sanity check on the originating task ... */
    if (THIS_TASK != source_task)
    {
        /* This is unexpected and must be rejected */
        status = NOT_OK;
    }
    else
    {
        /* Post periodic search message to CRID Resolver search task. Only
           try to post the once, as if it fails due to a full queue, repeated
           attempts will deadlock */
        status = OSQEasyPostDlyLoop(NULL, 0, CRS_EV_QUEUE, source_task,
                                    THIS_TASK, CR_S_EV_PERIODIC_SEARCH, 1, 1);
    }

    /* Return status for the caller to worry about */
    return status;
}

#ifdef XPUSH_USED
/******************************************************************************
 *
 *  Function Name : CrsDoPushEventSearch
 *  Description   : Posts to CRS task to trigger push search. Called when
 *                  XTV adds a push crid.
 *
 * Arguments      : search_id         id of search to perform
 *
 * Modifies       : None
 *
 * Returns        : void
 *
 *******************************************************************************/
PUBFUNC STATUS CrsDoPushEventSearch(CR_SEARCH_ID search_id, UBYTE source_task)
{
    STATUS                   status = NOT_OK;
    CR_S_PL_PUSH_SEARCH payload;

    /* Load payload */
    payload.search_id = search_id;

    /* Do a sanity check on the originating task ... */
    if (THIS_TASK != source_task)
    {
        /* This is unexpected and must be rejected */
        status = NOT_OK;
    }
    else
    {
        /* Post pushsearch message to CRID Resolver search task. Only
           try to post the once, as if it fails due to a full queue, repeated
           attempts will deadlock */

        status = OSQEasyPostDlyLoop(&payload,
                       sizeof(payload),
                       CRS_EV_QUEUE,
                       source_task,
                       CRS_TASK,
                       CR_S_EV_PUSH_SEARCH, 1, 1);

    }

    /* Return status for the caller to worry about */
    return status;
}


/******************************************************************************
 *
 *  Function Name : CrsGetPushCrids
 *  Description   : Posts to CRS task to trigger retrieval of push crids from MHSI
 *                  Called when there is update to the group DB.
 *                  XTV adds a push crid.
 *
 * Arguments      : search_id         id of search to perform
 *
 * Modifies       : None
 *
 * Returns        : void
 *
 *******************************************************************************/
PUBFUNC STATUS CrsGetPushCrids(UBYTE source_task)
{
    STATUS                   status = NOT_OK;

    /* Do a sanity check on the originating task ... */
    if (THIS_TASK != source_task)
    {
        /* This is unexpected and must be rejected */
        status = NOT_OK;
    }
    else
    {
        /* Post periodic search message to CRID Resolver search task. Only
           try to post the once, as if it fails due to a full queue, repeated
           attempts will deadlock */
        status = OSQEasyPostDlyLoop(NULL, 0, CRS_EV_QUEUE, source_task,
                                    THIS_TASK, CR_S_EV_GET_PUSH_CRIDS, 1, 1);
    }

    /* Return status for the caller to worry about */
    return status;
}

/******************************************************************************
 *
 *  Function Name : CrsNotifyPushPendingSearch
 *  Description   : Posts to CRS task to trigger retrieval of pending push events 
 *                  search from MHSI Called when there is segement compelete.
 *
 * Arguments      : source_task         caller task
 *
 * Modifies       : None
 *
 * Returns        : STATUS
 *
 *******************************************************************************/
PUBFUNC STATUS CrsNotifyPushPendingSearch(UBYTE source_task)
{
    STATUS                   status = NOT_OK;

    /* Do a sanity check on the originating task ... */
    if (THIS_TASK != source_task)
    {
        /* This is unexpected and must be rejected */
        status = NOT_OK;
    }
    else
    {
        /* Post periodic search message to CRID Resolver search task. Only
           try to post the once, as if it fails due to a full queue, repeated
           attempts will deadlock */
        status = OSQEasyPostDlyLoop(NULL, 0, CRS_EV_QUEUE, source_task,
                                    THIS_TASK, CR_S_EV_PUSH_PENDING_SEARCH, 1, 1);
    }
    /* Return status for the caller to worry about */
    return status;
}
#endif /* XPUSH_USED*/
/******************************************************************************
 *
 *  Function Name : CrsRemoveSearch
 *  Description   : Externally visible callback into CRID Resolver search task
 *                  from CR Interface task to request removal of all references
 *                  to deleted search request.
 *
 * Arguments      : search_id         id of search to remove
 *
 * Modifies       : None
 *
 * Returns        : void
 *
 *******************************************************************************/

PUBFUNC STATUS CrsRemoveSearch(CR_SEARCH_ID search_id, UBYTE source_task)
{
    STATUS status = OK;
    CR_S_PL_REMOVE_SEARCH payload;       /* Payload for message */

    /* Load payload */
    payload.search_id = search_id;

    /* Post Remove Search message to CRID Resolver Search task
       Try 100 times or give up, to avoid deadlock */
    status = OSQEasyPostDlyLoop(&payload,
                       sizeof(payload),
                       CRS_EV_QUEUE,
                       source_task,
                       CRS_TASK,
                       CR_S_EV_REMOVE_SEARCH, 1, 100);
    return status;
}

/*******************************************************************************
    LOCAL FUNCTIONS
*******************************************************************************/

/*******************************************************************************
 *
 *  Function Name : InitSearchTask
 *  Description   : Initialise CRID Resolver search task
 *  Parameters    :
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

PRVFUNC void InitSearchTask(void)

{
#ifdef SERIES_LINK
    /*Initialise Search Task related variables here*/
    SetStartupTimer (STARTUP_CHECK_DELAY);
#endif
}

/*******************************************************************************
 *
 *  Function Name : SetStartUpTimer
 *  Description   : Sets timer to check whether boot objects are loaded yet.
 *                  We are actually interested in whether the time object has
 *                  been received and hence set the RTC clock.
 *
 *  Modifies      : startup_timer
 *
 *  Returns       : STATUS - OK if successful, TIMER_NOT_SET otherwise
 *
 ******************************************************************************/
PRVFUNC STATUS SetStartupTimer (ULONG delay)
{
    STATUS timer_status;

    timer_status = TimerSetTimerEx(&startup_timer, delay,
                                 CRS_EV_QUEUE, CRS_TASK,
                                 CRS_TASK, CR_S_EV_CHECK_STARTUP);

    if (OK != timer_status)
    {
        /* Can't get timer. */
        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetStartupTimer", "Timer not available"));

    }

    return (timer_status);
}

/*******************************************************************************
 *
 *  Function Name : SetSearchTimer
 *  Description   : Sets timer for next  search task
 *
 *  Parameters    : delay   delay period (in RTC clock ticks) to set
 *
 *  Modifies      : search_timer
 *
 *  Returns       : STATUS - OK if successful, NOT_OK otherwise
 *
 ******************************************************************************/
STATUS SetSearchTimer (ULONG *search_timer,ULONG delay, ULONG event)
{
    USHORT  tries = 0;
    STATUS timer_status ;

    /* Try to set search timer. We do expect this to succeed, but if it doesn't,
       try MAX_ATTEMPTS_TO_SET_TIMER times */
    while ((OK != TimerSetTimerEx(search_timer, delay,
                                CRS_EV_QUEUE, CRS_TASK,
                                CRS_TASK, event)) &&
           (MAX_ATTEMPTS_TO_SET_TIMER > tries))

    {
        /* Have a snooze */
        OSTimeDly (TIMER_RETRY_SLEEP_TIME);
        tries ++;
    }

    if (MAX_ATTEMPTS_TO_SET_TIMER == tries)
    {
        /* Can't get timer despite trying our best. If the system as a whole isn't
           about to die, then we will wake up again when and if another immediate
           search request is received. Otherwise, it seems best to stop trying now */
        timer_status = NOT_OK;
    }
    else
    {
        timer_status = OK;
    }

    return (timer_status);
}


/*******************************************************************************
 *
 *  Function Name : ClearSearchTimer
 *  Description   : Clears timer correspoding to the timer type (ref SEARCH_TIMER_TYPES)
 *
 *  Returns       : STATUS - OK if successful, TIMER_NOT_SET otherwise
 *
 ******************************************************************************/
STATUS ClearSearchTimer(SEARCH_TIMER_TYPES search_timer_type)
{
    STATUS timer_status = NOT_OK;
    ULONG *search_timer;

    switch (search_timer_type)
    {
        case SEARCH_TIMER_IMM:
        search_timer =  &imm_search_timer;
        break;

        case SEARCH_TIMER_BG:
        search_timer =  &bg_search_timer;
        break;

        case SEARCH_TIMER_COMPLETE_NTFN:
        search_timer = &complete_ntfn_timer;
        break;

    }

    if (INVALID_TIMER_ID != *search_timer)
    {
        timer_status = TimerClearTimerEx(CRS_TASK, *search_timer);
        *search_timer = INVALID_TIMER_ID;
    }

    return (timer_status);
}

#endif /*#ifdef ENABLE_MHSI_SUPPORT*/

