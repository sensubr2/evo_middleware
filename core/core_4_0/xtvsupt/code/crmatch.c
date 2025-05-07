/*****************************************************************************
*  Copyright (c) 2004  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DirecTV Core
*  Task/Module Name    :  CRID Resolver
*  File Name           :  crmatch.c
*  Author              :  Marjorie Jones
*  Originated          :  12/03/04
*
*  Description         :  This file is part of the CRID Resolver. It implements
*                         the interfaces to the Matching Events Store and the
*                         Push CRIDs Store defined in CRmatch.h.
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.1  $$Author:   pramodm  $$Date:   Nov 24 2005 14:54:00  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"           /* Needed for rtc.h */

/* API includes */
#include "apitype.h"
#include "api_cmm.h"    /*Needed for crcommon.h*/
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "tv_core.h"
#include "rtc.h"            /* Needed by gdb.h */
#include "xpush_types.h"    /* Needed for crievent.h */
#include "crcommon.h"
#include "crievent.h"
#include "crtimes.h"
#include "crmatch.h"
#include "cridsrs.h"        /* CRID Search store API */
#include "coredbg.h"
#ifdef SKEVT_B_SCHEDULE
#include "coretask.h"
#include "systemconfig.h"
#include "saevtb_sqlite.h"
#include "x37_ctlg.h"
#include "saevtb_booking.h"
#endif

/*********************************************************************
 *	LOCAL MACROS
 *********************************************************************/
#ifdef ENHANCED_DB_CRID_SEARCH
#define DEFAULT_MIN_FREE_MATCHING_EVENTS     (100)        /* Default number of matching event records
                                                            we try to leave free for
                                                            imminent matching events */
#else

#define DEFAULT_MIN_FREE_MATCHING_EVENTS     (10)        /* Default number of matching event records
                                                            we try to leave free for
                                                            imminent matching events */
#endif
#define MATCHING_EVENT_PURGE_PERIOD      (2*60*60)       /* Period of time to pass (in TIME_STAMP units)
                                                            without finding a given matching event
                                                            for it to be regarded as out-of-date */
#define DEFAULT_MATCHING_EVENT_LOOKAHEAD_TIME (120*60*60)/* Default lookahead time (seconds from now)
                                                            for matching event store */
#define DEFAULT_IMMINENT_MATCHING_EVENT_TIME  (6*60*60)  /* Default latest start time for a matching
                                                            event to be  regarded as imminent */

#define DEFAULT_MIN_FREE_PUSHCRIDS       (20)         /* Default number of pushcrid records we
                                                         try to leave free for imminent pushcrids */
#define PUSHCRID_PURGE_PERIOD       (2*60*60)         /* Period of time to pass (in TIME_STAMP units)
                                                         without finding a given pushcrid for it to be regarded as out-of-date*/
#define DEFAULT_PUSHCRID_LOOKAHEAD_TIME (120*60*60)   /* Default lookahead time (seconds from now)
                                                         for Pushcrid store */
#define DEFAULT_IMMINENT_PUSHCRID_TIME  (6*60*60)     /* Default latest start time for a pushcrid*/


/*********************************************************************
 *	LOCAL TYPES
 *********************************************************************/
/* Enumeration type for store states */
typedef enum _CR_STORE_STATE
{
    CR_UNDEFINED = 0,
    CR_STORE_FULL,
    CR_STORE_NEARLY_FULL,
    CR_STORE_NOT_FULL
} CR_STORE_STATE_TYPE;

#if !defined (ENABLE_MHSI_SUPPORT) && !defined (SKEVT_B_SCHEDULE)
/* Type for matching event store item */
typedef struct cr_matching_event_store_item
{
    BOOLEAN                  used;               /* Is this item used to hold current data? */
    CR_SEARCH_ID         search_id;          /* Search id which this event matched */
    CR_EVENT_DATA       event_data;         /* Event data for matched event */
    TIME_STAMP              last_time_stamp;    /* Last timestamp when this matching event
                                                                     was found */
} CR_MATCHING_EVENT_STORE_ITEM;

/* Type for push CRID store item */
typedef struct cr_pushcrid_store_item
{
    BOOLEAN                 used;               /* Is this item used to hold current data? */
    ULONG              push_crid;       /* pushcrid  */
	XTIME 				exp_time;
    DVB_EVENT_REF  dvb_event_ref;  /* event ref Pushcrid */
    XTIME             start_time;         /* Pushcrid event start time */
    XULONG            	duration;           /* Pushcrid event duration */
    TIME_STAMP   last_time_stamp;    /* Last timestamp when this Pushcrid
                                                  was found */
} CR_PUSHCRID_STORE_ITEM;
#endif

/********************************************************************
 *	LOCAL DATA
 *********************************************************************/

/* Matching event store (used to store matches for Series CRIDs) */

static OS_EVENT*    f_matching_event_store_sem;           /* Semaphore to protect matching event store */

#if !defined (ENABLE_MHSI_SUPPORT)
static ULONG           f_matching_event_lookahead_time;  /* Lookahead time (in seconds) for matching event store */
#endif

static ULONG           f_imminent_matching_event_time;   /* Latest start time for a matching event to
                                                                                              be regarded as imminent (in seconds from now) */
static USHORT         f_min_free_matching_events;           /* Minimum number of matching event slots we need
                                                                                              to leave free for imminent matchs */

#if defined (ENABLE_MHSI_SUPPORT) || defined (SKEVT_B_SCHEDULE)
CR_MATCHING_EVENT_STORE_ITEM     f_matching_event_store [MAX_MATCHING_EVENTS];
#else
static CR_MATCHING_EVENT_STORE_ITEM     f_matching_event_store [MAX_MATCHING_EVENTS];
#endif

static USHORT                           f_matching_event_count = 0;  /* Number of matching events in store */

static CR_STORE_STATE_TYPE   f_matching_event_store_state = CR_UNDEFINED;  /* State of matching events store */

/* PushCRID store */

#if defined (XPUSH_USED) || defined (SKEVT_B_SCHEDULE)
static OS_EVENT* f_pushcrid_store_sem ;       /* Semaphore to protect pushcrid store */
static ULONG     f_pushcrid_lookahead_time;   /* Lookahead time (in seconds) for pushcrid store */
static ULONG     f_imminent_pushcrid_time;    /* Latest start time for a pushcrid to be regarded
                                                 as imminent (in seconds from now) */
static USHORT    f_min_free_pushcrids;        /* Minimum number of pushcrids we to to leave
                                                 free for imminent pushcrids */
static CR_STORE_STATE_TYPE      f_pushcrid_store_state = CR_UNDEFINED;
                                             /* State of push CRID store */
#endif

#if defined (XPUSH_USED) || defined (SKEVT_B_SCHEDULE)
#if defined (ENABLE_MHSI_SUPPORT) || defined (SKEVT_B_SCHEDULE)
CR_PUSHCRID_STORE_ITEM   f_pushcrid_store [MAX_PUSHCRIDS];   /* The Pushcrid Store */
#else
static CR_PUSHCRID_STORE_ITEM   f_pushcrid_store [MAX_PUSHCRIDS];   /* The Pushcrid Store */
#endif

static USHORT                   f_pushcrid_count = 0; /* Number of pushcrids in store */
#endif


/********************************************************************
 *	LOCAL FUNCTIONS
 *********************************************************************/
/* Matching events */

static BOOLEAN MatchingEventInStore(const CR_EVENT_DATA*          event_data_ptr,
                                                                   const CR_SEARCH_ID             search_id);

static void PurgeMatchingEventStore(void);

static STATUS AddMatchingEventToStore (const CR_EVENT_DATA*       event_data_ptr,
                                       const CR_SEARCH_ID          search_id);

static BOOLEAN DeleteMostAdvancedMatchingEvent(const TIME_STAMP start_time);

static void DeleteMatchingEventFromStore(const SHORT  indx);


static void SetMatchingEventStoreState (void);
#if defined (XPUSH_USED) || defined (SKEVT_B_SCHEDULE)
static void PurgePushCridStore(void);
static void SetPushCridStoreState(void);
static STATUS AddPushCridToStore (CR_PUSH_EVENT_DATA event_data);

static BOOLEAN PushCridInStore(CR_PUSH_EVENT_DATA event_data);
static void DeletePushCridFromStore(const SHORT   index);
static BOOLEAN DeleteMostAdvancedPushCrid(const XTIME  start_time);
#endif


/********************************************************************
 *    PUBLIC FUNCTIONS
 *********************************************************************/
void RemovePushCridFromStore (ULONG push_id);

/***********************************************************************
 * Function: CrCreateMatchingEventStoreCreate
 *
 * Description: This function creates and initialises the Matching
 *                   Events Store
 *
 * Arguments  : None
 *
 * Modifies   : None
 *
 * Returns    : None
 *
 ***********************************************************************/

void CrCreateMatchingEventStore (void)
{
    USHORT i;  /* Loopcount */
    UBYTE semaphore_error = 0;

    /* Create the matching event store semaphore */
    f_matching_event_store_sem = OSSemCreate(1);

    /* Obtain the matching event store semaphore */
    OSSemPend(f_matching_event_store_sem, OS_NO_TIMEOUT, &semaphore_error);

    /* Initialise store parameters */
#if !defined (ENABLE_MHSI_SUPPORT)
    f_matching_event_lookahead_time = DEFAULT_MATCHING_EVENT_LOOKAHEAD_TIME;
#endif
    f_imminent_matching_event_time = DEFAULT_IMMINENT_MATCHING_EVENT_TIME;
    f_min_free_matching_events = DEFAULT_MIN_FREE_MATCHING_EVENTS;

    /* Initialise the store */
    for (i = 0; i < MAX_MATCHING_EVENTS; i++)
    {
        f_matching_event_store[i].used = FALSE;
#if defined (ENABLE_MHSI_SUPPORT)
        f_matching_event_store[i].bsent_to_cri = FALSE;
#endif
    }
    f_matching_event_count = 0;
    SetMatchingEventStoreState ();

    /* Release the store semaphore */
    OSSemPost(f_matching_event_store_sem);
}
#if defined (XPUSH_USED) || defined (SKEVT_B_SCHEDULE)
/***********************************************************************
 * Function: CrCreatePushCridStore
 *
 * Description: This function creates and initialises the
 *              PushcCRIDs Store
 *
 * Arguments  : None
 *
 * Modifies   : None
 *
 * Returns    : None
 *
 ***********************************************************************/
void CrCreatePushCridStore (void)
{
    USHORT  i;                        /* Loopcount */
    UBYTE   semaphore_error = 0;

    /* Create the Push CRID store semaphore */
    f_pushcrid_store_sem = OSSemCreate(1);

    /* Obtain the Push CRID store semaphore */
    OSSemPend(f_pushcrid_store_sem, OS_NO_TIMEOUT, &semaphore_error);

    /* Initialise store parameters */
    f_pushcrid_lookahead_time = DEFAULT_PUSHCRID_LOOKAHEAD_TIME;
    f_imminent_pushcrid_time = DEFAULT_IMMINENT_PUSHCRID_TIME;
    f_min_free_pushcrids = DEFAULT_MIN_FREE_PUSHCRIDS;

    /* Initialise the store */
    for (i = 0; i < MAX_PUSHCRIDS; i++)
    {
        f_pushcrid_store[i].used = FALSE;
    }
    f_pushcrid_count = 0;
    SetPushCridStoreState ();

    /* Release the store semaphore */
    OSSemPost(f_pushcrid_store_sem);

}
#endif /*XPUSH_USED*/
/***********************************************************************
 * Function: CrAddMatchingEvent
 *
 * Description: This function tries to add the supplied search
 *                   event to the Matching Events Store
 *
 * Arguments  : event_data_ptr        pointer to data for matching event
 *                     search_id	     	  search_id which event matches
 *
 * Modifies   : action                What action took place
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 ***********************************************************************/

STATUS CrAddMatchingEvent(const CR_EVENT_DATA *         event_data_ptr,
                                                       const CR_SEARCH_ID             search_id,
                                                       CR_STORE_UPDATE_TYPE *    action)
{
    BOOLEAN          is_imminent = FALSE;
    BOOLEAN          item_deleted = FALSE;
    STATUS            status = NOT_OK;
    TIME_STAMP     time_stamp_now = GetTimeStampNow();
    TIME_STAMP     event_start_time = (TIME_STAMP)(event_data_ptr->start_time.time);
    TIME_STAMP     event_end_time = (TIME_STAMP)(event_start_time + event_data_ptr->duration);
    UBYTE              semaphore_error = 0;


    /* Set default return action */
    *action = CR_ITEM_NOT_ADDED;

    /* Obtain the matching event store semaphore */
    OSSemPend(f_matching_event_store_sem, OS_NO_TIMEOUT, &semaphore_error);

    /* Is this matching event already in the store? */
    if (TRUE == MatchingEventInStore(event_data_ptr, search_id))
    {
        /* Already in store, don't add it */
        status = OK;
    }
    else if (event_end_time < time_stamp_now)
    {
        /* Event is in the past. Don't add it */
        status = OK;
    }
    else
    {
        /* Item not yet in store. Decide whether we can add it. */
#ifndef ENHANCED_DB_CRID_SEARCH
/* EXTENDED IMMEDIATE Search is searching for matches in 7 Days schedule. Hence this condition of checking event is Imminent, is need to bypass */
        if (event_start_time <= time_stamp_now + f_imminent_matching_event_time)
#endif /* ENHANCED_DB_CRID_SEARCH */
        {
            is_imminent = TRUE;
        }

        switch (f_matching_event_store_state)
        {
        case CR_STORE_FULL:

            /* Store is full */
            if (is_imminent)
            {
                /* Imminent matching event, so must make space for it. First, purge store to
                   see if this makes space */
                PurgeMatchingEventStore ();
                if (CR_STORE_FULL != f_matching_event_store_state)
                {
                    /* There is space now, so add this matching event */
                    if (OK == AddMatchingEventToStore (event_data_ptr,search_id))
                    {
                        *action = CR_NEW_ITEM;
                        status = OK;
                    }
                }
                else
                {
                    /* Still no space. Try deleting the matching event furthest in the future
                       to make space for this one */
                    item_deleted = DeleteMostAdvancedMatchingEvent (event_start_time);
                    if (item_deleted)
                    {
                        /* We have got space, so add it now */
                        if (OK == AddMatchingEventToStore (event_data_ptr,search_id))
                        {
                            * action = CR_NEW_ITEM;
                            status = OK;
                        }
                    }
                    else
                    {
                        /* Still no space (this matching event, although imminent, is probably
                           further in the future than all those currently in the store).
                           This is very unlikely to happen, but if it does, all we can do
                           is tell the caller that we have a new matching event, even though we
                           couldn't actually add it. */
                        *action = CR_NEW_ITEM;
                        status = OK;
                    }
                }
            }
            else
            {
                /* Matching event not imminent, and no space at the moment, so don't add it */
                status = OK;
            }
            break;

        case CR_STORE_NEARLY_FULL:


            /* Store is nearly full ... */
            if (is_imminent)
            {
                /* ... but matching event is imminent, so add it */
                if (OK == AddMatchingEventToStore (event_data_ptr, search_id))
                {
                    *action = CR_NEW_ITEM;
                    status = OK;
                }
            }
            else
            {
                /* Matching event is not imminent, so don't add it this time round */
                status = OK;
            }
            break;

        case CR_STORE_NOT_FULL:

            /* There is plenty of space in the store, so add this matching event */
            if (OK == AddMatchingEventToStore (event_data_ptr, search_id))
            {
                *action = CR_NEW_ITEM;
                status = OK;
            }
            break;

        default:
            break;
        }
    }

    /* Release the store semaphore */
    OSSemPost(f_matching_event_store_sem);

    return status;
}

/**********************************************************************
 * Function: CrRemoveMatchingEvent
 *
 * Description: This function removes the supplied matching event
 *              from the Matching Events Store
 *
 * Arguments  : search_id	-    search_id which event to be removed
 *                                             had matched
 *                     event_data     - event data for the matching
 *                                             event to be removed
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 ***********************************************************************/

STATUS CrRemoveMatchingEvent (const CR_SEARCH_ID      search_id,
                                                               const CR_EVENT_DATA *   event_data_ptr)
{
    USHORT      i = 0;
    UBYTE       semaphore_error = 0;
#ifdef SKEVT_B_SCHEDULE
    ASSET_ACQUISTION_STATUS status = ASSET_ACQUISTION_STATUS_OK;
#endif

    /* Obtain the matching event store semaphore */
    OSSemPend(f_matching_event_store_sem, OS_NO_TIMEOUT, &semaphore_error);

    /* Loop through store looking for this search id and matching event to remove */

    for (i = 0; i < MAX_MATCHING_EVENTS ; i++)
    {
        if ((TRUE == f_matching_event_store[i].used) &&
#ifdef SKEVT_B_SCHEDULE
            ((f_matching_event_store[i].search_id == search_id) || (f_matching_event_store[i].event_data.is_bdl == TRUE) ) &&
#else
            (f_matching_event_store[i].search_id == search_id) &&
#endif
            (f_matching_event_store[i].event_data.ucrid
                == event_data_ptr->ucrid) &&
            (f_matching_event_store[i].event_data.event_id == event_data_ptr->event_id))
        {
            /* Remove this matching event */
            DeleteMatchingEventFromStore (i);
#ifdef SKEVT_B_SCHEDULE
            status = Saevtb_AssetAcquisition_UpdateAssetState(f_matching_event_store[i].event_data.ucrid, SAEVTB_ASSET_ACQUISITION_ASSET_STATE_NOT_BOOKED);
#endif
            break;
        }
    }

    /* Release the store semaphore */
    OSSemPost(f_matching_event_store_sem);

    return OK;
}
/**********************************************************************
 * Function: CrRemoveNonMatchingEvent
 *
 * Description: This function keep the current supplied matching event
 *              in the Matching Events Store. But Remove the other matching UCRID instances
 *              so that in next search CRID Task will report it back to XTV to book again.
 * Arguments  : search_id	-    search_id which event to be removed
 *                                             had matched
 *                     event_data     - event data for the matching
 *                                             event to be removed
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 ***********************************************************************/
STATUS CrRemoveNonMatchingEvent (const CR_SEARCH_ID      search_id,
                                                               const CR_EVENT_DATA *   event_data_ptr)
{
    USHORT      i = 0;
    UBYTE       semaphore_error = 0;


    /* Obtain the matching event store semaphore */
    OSSemPend(f_matching_event_store_sem, OS_NO_TIMEOUT, &semaphore_error);

    /* Loop through store looking for this search id and matching event to remove */

    for (i = 0; i < MAX_MATCHING_EVENTS ; i++)
    {
        /* CQ 973491 - Added start time condition to ensure that the event for which alternate locator is
         *          queried - is not deleted from the store. If it is deleted, it would notify the same
         *          locator to xtv again on periodic search; thus throwing conflict OSD to user repeatedly. */
        if ((TRUE == f_matching_event_store[i].used) &&
            (f_matching_event_store[i].search_id == search_id) &&
            (f_matching_event_store[i].event_data.ucrid
                == event_data_ptr->ucrid)&&
            (f_matching_event_store[i].event_data.start_time.time !=
                                 event_data_ptr->start_time.time))
        {
            /* Remove this matching event */
            DeleteMatchingEventFromStore (i);
        }
    }

    /* Release the store semaphore */
    OSSemPost(f_matching_event_store_sem);

    return OK;
}

/***********************************************************************
 * Function: CrRemoveAllMatchingEvents
 *
 * Description: This function removes all matching events for the
 *              supplied search id from the Matching Events Store
 *
 * Arguments  : search_id	  -search_id which event matches
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 ***********************************************************************/

STATUS CrRemoveAllMatchingEvents (const CR_SEARCH_ID  search_id)
{
    USHORT      i = 0;
    UBYTE       semaphore_error = 0;


    /* Obtain the matching event store semaphore */
    OSSemPend(f_matching_event_store_sem, OS_NO_TIMEOUT, &semaphore_error);

    /* Loop through store looking for matching events for supplied search id to remove */
    for (i = 0; i < MAX_MATCHING_EVENTS ; i++)
    {
        if ((TRUE == f_matching_event_store[i].used) &&
            (search_id == f_matching_event_store[i].search_id))
        {
            /* This matching event relates to the supplied search_id, so remove it */
            DeleteMatchingEventFromStore (i);
        }
    }

    /* Release the store semaphore */
    OSSemPost(f_matching_event_store_sem);

    return OK;
}

#if defined (XPUSH_USED) || defined (SKEVT_B_SCHEDULE)
/***********************************************************************
 * Function: CrAddPushCrid
 *
 * Description: This function tries to add the supplied Push CRID
 *              to the Push CRIDs Store
 *
 * Arguments  : pushcrid_string      Push CRID string
 *                     pushcrid_string_lcase    Lower case version of CRID string
 *              channel_object_id    id of channel object for push CRID
 *              start_time           start time of event corresponding to push CRID
 *                                   (in APG time units).
 *
 * Modifies   : action               what action took place
 *
 * Note       : Unlike CrMatchingEventAdd this function uses apg time for
 *              comparisons, rather than XTIME/TIME_STAMP, because we already
 *              have that, so there is no need to convert it to anything else.
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 ***********************************************************************/
STATUS CrAddPushCrid
            (CR_PUSH_EVENT_DATA event_data,
                   CR_STORE_UPDATE_TYPE *   action)
{

    BOOLEAN          is_imminent = FALSE;
    BOOLEAN          item_deleted = FALSE;
    STATUS           status = NOT_OK;
    TIME_STAMP apg_time_now =  GetTimeStampNow();
    UBYTE            semaphore_error = 0;


    /* Set default return action */
    * action = CR_ITEM_NOT_ADDED;

    /* Obtain the Push CRID store semaphore */
    OSSemPend(f_pushcrid_store_sem, OS_NO_TIMEOUT, &semaphore_error);

    /* Is this pushcrid already in the store? */
    if (TRUE == PushCridInStore(event_data))
    {
        /* Already in store, don't add it */
        status = OK;
    }
    else if (event_data.start_time.time+ event_data.duration < apg_time_now)
    {
        /* Event is in the past. Don't add it */
        status = OK;
    }
    else
    {
        /* Item not yet in store. Decide whether we can add it. */
        if (event_data.start_time.time <= apg_time_now + f_imminent_pushcrid_time)
        {
            is_imminent = TRUE;
        }

        switch (f_pushcrid_store_state)
        {
        case CR_STORE_FULL:

             /* Store is full */
            if (is_imminent)
            {
                /* Imminent pushcrid, so must make space for it. First, purge store to
                   see if this makes space */
                PurgePushCridStore ();
                if (CR_STORE_FULL != f_pushcrid_store_state)
                {
                    /* There is space now, so add this pushcrid */
                    if (OK == AddPushCridToStore (event_data))
                    {
                        * action = CR_NEW_ITEM;
                        status = OK;
                    }
                }
                else
                {
                    /* Still no space. Try deleting the push CRID furthest in the future
                       to make space for this one */
                    item_deleted = DeleteMostAdvancedPushCrid (event_data.start_time);
                    if (item_deleted)
                    {
                        /* We have got space, so add it now */
                        if (OK == AddPushCridToStore (event_data))
                        {
                            * action = CR_NEW_ITEM;
                            status = OK;
                        }
                    }
                    else
                    {
                        /* Still no space (this push CRID, although imminent, is probably
                           further in the future than all those currently in the store).
                           This is very unlikely to happen, but if it does, all we can do
                           is tell the caller that we have a new push CRID, even though we
                           couldn't actually add it. */
                        * action = CR_NEW_ITEM;
                        status = OK;
                    }
                }
            }
            else
            {
                /* Push CRID not imminent, and no space at the moment, so don't add it */
                status = OK;
            }
            break;

        case CR_STORE_NEARLY_FULL:

            /* Optional debug output */

            /* Store is nearly full ... */
            if (is_imminent)
            {
                /* ... but pushcrid is imminent, so add it */
                if (OK == AddPushCridToStore (event_data))
                {
                    * action = CR_NEW_ITEM;
                    status = OK;
                }
            }
            else
            {
                /* Pushcrid is not imminent, so don't add it this time round */
                status = OK;
            }
            break;

        case CR_STORE_NOT_FULL:

            /* There is plenty of space in the store, so add this pushcrid */
            if (OK == AddPushCridToStore (event_data))
            {
                * action = CR_NEW_ITEM;
                status = OK;
            }
            break;

        default:

            break;
        }
    }

    /* Release the store semaphore */
    OSSemPost(f_pushcrid_store_sem);

    return status;
}
#endif /*XPUSH_USED*/
/***********************************************************************
 * Function: CrPurgeStores
 *
 * Description: This function purges the Matching Event
 *              store of old or out of date events.
 *
 * Arguments  : None

 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 ***********************************************************************/

STATUS CrPurgeStores (void)
{
    STATUS status = OK;
    UBYTE   semaphore_error = 0;

    /* Obtain the matching event store semaphore */
    OSSemPend(f_matching_event_store_sem, OS_NO_TIMEOUT, &semaphore_error);

    /* Purge the store */
    PurgeMatchingEventStore ();

    /* Release the store semaphore */
    OSSemPost(f_matching_event_store_sem);

    return status;

}

/********************************************************************
 *	LOCAL FUNCTIONS
 *********************************************************************/

/**********************************************************************
 * Function: MatchingEventInStore
 *
 * Description: This function determines whether the supplied matching
 *              event is already in the store, as a match for the supplied
 *              search_id.
 *
 * Arguments  : event_data_ptr       pointer to event data to check store for
 *                     search_id               search_id which event matches
 *
 * Modifies   : If the matching event is already in the store against this
 *                  search_id, the  timestamp for the matching event is
 *                  updated to refelect the most recent time that it was checked
 *
 * Returns    : STATUS - TRUE if matching event is already there, FALSE otherwise
 *
 ***********************************************************************/
static BOOLEAN MatchingEventInStore(const CR_EVENT_DATA *      event_data_ptr,
                                                                   const CR_SEARCH_ID          search_id)
{
    BOOLEAN     found = FALSE;
    USHORT      i = 0;

    /* Loop through store looking for the supplied event */
    while ((MAX_MATCHING_EVENTS > i) && (FALSE == found))
    {
        if (TRUE == f_matching_event_store[i].used)
        {
            /* This entry has a matching event stored in it */
            if ((f_matching_event_store[i].search_id == search_id) &&
                (f_matching_event_store[i].event_data.event_id  ==
                                                  event_data_ptr->event_id) &&
                (f_matching_event_store[i].event_data.service_id ==
                                                  event_data_ptr->service_id) &&
                (f_matching_event_store[i].event_data.transport_stream_id ==
                                                  event_data_ptr->transport_stream_id) &&
                (f_matching_event_store[i].event_data.original_network_id ==
                                                  event_data_ptr->original_network_id) &&
                (f_matching_event_store[i].event_data.start_time.time ==
                                                 event_data_ptr->start_time.time) &&
                (f_matching_event_store[i].event_data.duration == event_data_ptr->duration))
            {

			found = TRUE;
                     CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MatchingEventInStore", "Already in store: Event Id:%d",
 				f_matching_event_store[i].event_data.event_id));

			f_matching_event_store[i].last_time_stamp = GetTimeStampNow();
			break;
            }
        }

        /* Next store position */
        i++;
    }

    return found;
}

/**********************************************************************
 * Function: PushCridInStore
 *
 * Description: This function determines whether the supplied Push CRID is
 *              already in the store..
 *
 * Arguments  : pushcrid_string      pushcrid string
 *              channel_object_id    id of channel object for push CRID
 *
 * Modifies   : If the pushcrid is already in the store, the timestamp
 *              for the pushcrid is updated to refelect most recent time
 *              that it was checked
 *
 * Returns    : STATUS - TRUE if pushcrid is already there, FALSE otherwise
 *
 ***********************************************************************/
#if defined (XPUSH_USED) || defined (SKEVT_B_SCHEDULE)
static BOOLEAN PushCridInStore(CR_PUSH_EVENT_DATA event_data)
{
    BOOLEAN     found = FALSE;
    USHORT      i = 0;

    /* Loop through store looking for the supplied Push CRID */
    while ((MAX_PUSHCRIDS > i) && (FALSE == found))
    {
        if (TRUE == f_pushcrid_store[i].used)
        {
            /* This entry has a push CRID stored in it */

                    if (f_pushcrid_store[i].push_crid == event_data.push_id )
                    {
                        /* We have a match, so update the last timestamp for this record */
                        f_pushcrid_store[i].last_time_stamp = GetTimeStampNow();
                        found = TRUE;
                    }
        }

        /* Next store position */
        i++;
    }

    return found;
}
#endif
/**********************************************************************
 * Function: PurgeMatchingEventStore
 *
 * Description: This function purges the matching event store of any
 *              matching events which were last found more than
 *              MATCHING_EVENT_PURGE_PERIOD timestamp units ago, or
 *              which relate to events that have already finished.
 *
 * Arguments  : None
 *
 * Modifies   : None
 *
 * Returns    : None
 *
 ***********************************************************************/
static void PurgeMatchingEventStore(void)
{
    SHORT       i = 0;
    TIME_STAMP  time_stamp_now = GetTimeStampNow();

    /* Loop through store looking for out-of-date matching events to remove */
    for (i = 0; i < MAX_MATCHING_EVENTS ; i++)
    {
        if (TRUE == f_matching_event_store[i].used)
        {
            /* This entry has a matching event stored in it. Look to see whether it can go. */
            if ((f_matching_event_store[i].event_data.start_time.time +
                 f_matching_event_store[i].event_data.duration <= time_stamp_now) ||
                (time_stamp_now - f_matching_event_store[i].last_time_stamp
                                       >= MATCHING_EVENT_PURGE_PERIOD))
            {
                /* Matching event has already finished or hasn't been found recently, so remove it */
                DeleteMatchingEventFromStore (i);
            }
        }
    }
}

#if defined (XPUSH_USED) || defined (SKEVT_B_SCHEDULE)
/**********************************************************************
 * Function: PurgePushCridStore
 *
 * Description: This function purges the pushcrid store of any pushcrids
 *              which were last found more than PUSHCRID_PURGE_PERIOD
 *              timestamp units ago, or which relate to events that have already
 *              finished.
 *
 * Arguments  : None
 *
 * Modifies   : None
 *
 * Returns    : None
 *
 ***********************************************************************/
static void PurgePushCridStore(void)
{
    SHORT               i = 0;
    NDS_TIME        time_now;
    TIME_STAMP          time_stamp_now = GetTimeStampNow();
	GetUtcNdsCurrentTime(&time_now);

    /* Loop through store looking for out-of-date Push CRIDs to remove */
    for (i = 0; i < MAX_PUSHCRIDS ; i++)
    {
        if (TRUE == f_pushcrid_store[i].used)
        {
            /* This entry has a Push CRID stored in it. Look to see whether it can go. */
            if ((f_pushcrid_store[i].start_time.time + f_pushcrid_store[i].duration <= time_now.mutc) ||
                (time_stamp_now - f_pushcrid_store[i].last_time_stamp >= PUSHCRID_PURGE_PERIOD))
            {
                /* Pushcrid has already finished or hasn't been found recently, so remove it */
                DeletePushCridFromStore (i);
            }
        }
    }
}
#endif

/**********************************************************************
 * Function: AddMatchingEventToStore
 *
 * Description: This function adds the supplied matching event to a
 *              free slot in the matching event store. It is up to
 *              the caller of this routine to check
 *              f_matching_event_store_state to ensure that there is
 *              enough space in the store and that the event is not already
 *              in the store before calling this routine.
 *
 * Arguments  : event_data_ptr       event data for event to be added
 *                    search_id            search_id which event matches
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if no problems, NOT_OK otherwise
 *
 ***********************************************************************/
static STATUS AddMatchingEventToStore (const CR_EVENT_DATA*  event_data_ptr,
                                                                           const CR_SEARCH_ID   search_id)
{
    STATUS             status = NOT_OK;
    SHORT               i = 0;

    /* Find first free slot in the store */
    for (i = 0; i < MAX_MATCHING_EVENTS ; i++)
    {
        if (TRUE != f_matching_event_store[i].used)
        {
		memcpy (&(f_matching_event_store[i].event_data), event_data_ptr,
				  sizeof (CR_EVENT_DATA));
		f_matching_event_store[i].last_time_stamp = GetTimeStampNow();
		f_matching_event_store[i].search_id = search_id;
		f_matching_event_store[i].used = TRUE;
#if defined (ENABLE_MHSI_SUPPORT)
		f_matching_event_store[i].bsent_to_cri = FALSE;
#endif
		f_matching_event_count ++;
		SetMatchingEventStoreState ();
		status = OK;
             /* Break once we have found a free slot (whether we succeeded in using it or not) */
             break;
	}
    }
    return status;
}

#if defined (XPUSH_USED) || defined (SKEVT_B_SCHEDULE)
/**********************************************************************
 * Function: AddPushCridToStore
 *
 * Description: This function adds the supplied pushcrid to a free slot
 *              in the pushcrid store. It is up to
 *              the caller of this routine to check
 *              f_matching_event_store_state to ensure that there is
 *              enough space in the store and that the pushcrid is not already
 *              there before calling this routine.
 *
 * Arguments  : pushcrid_string      pushcrid string
 *              channel_object_id    id of channel object for push CRID
 *              start_time           start time of corresponding event
 *              duration             duration time of corresponding event
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if no problems, NOT_OK otherwise
 *
 ***********************************************************************/
static STATUS AddPushCridToStore (CR_PUSH_EVENT_DATA event_data)
{
    STATUS              status = NOT_OK;
    SHORT               i = 0;

    /* Find first free slot in the store */
    for (i = 0; i < MAX_PUSHCRIDS ; i++)
    {
        if (TRUE != f_pushcrid_store[i].used)
        {

                    f_pushcrid_store[i].dvb_event_ref.event_id= event_data.event_id;
	       	f_pushcrid_store[i].dvb_event_ref.original_network_id=event_data.original_network_id;
			f_pushcrid_store[i].dvb_event_ref.service_id=event_data.service_id;
			f_pushcrid_store[i].dvb_event_ref.transport_stream_id=event_data.transport_stream_id;
                    f_pushcrid_store[i].start_time = event_data.start_time;
			f_pushcrid_store[i].exp_time=event_data.exp_time;
                    f_pushcrid_store[i].duration = event_data.duration;
                    f_pushcrid_store[i].last_time_stamp = GetTimeStampNow();
			f_pushcrid_store[i].push_crid=event_data.push_id;
                    f_pushcrid_store[i].used = TRUE;
                    f_pushcrid_count ++;
                    SetPushCridStoreState ();

                    status = OK;

            /* Break once we have found a free slot (whether we succeeded in using it or not) */
            break;
        }
    }

    return status;
}
#endif
/**********************************************************************
 * Function: DeleteMostAdvancedMatchingEvent
 *
 * Description: This function deletes the matching event that is furthest in the
 *              future in the matching event store, provided it is further in the
 *              future than the supplied start_time. If the supplied start
 *              time is itself further in the future than the matching event
 *              which is about to be deleted, then no action is taken.
 *
 * Arguments  : start_time           start time of matching event to make space for
 *                                   (as a TIME_STAMP)
 *
 * Modifies   : None
 *
 * Returns    : TRUE - if a matching event was deleted, FALSE otherwise
 *
 ***********************************************************************/
static BOOLEAN DeleteMostAdvancedMatchingEvent(const TIME_STAMP start_time)
{

    BOOLEAN        deleted = FALSE;
    TIME_STAMP   max_time = 0;
    SHORT            index_of_max = 0;
    SHORT            i = 0;

    /* Find matching event that is furthest in the future */
    for (i = 0; i < MAX_MATCHING_EVENTS ; i++)
    {
        if (TRUE == f_matching_event_store[i].used)
        {
            /* This entry has a matching event stored in it. Check the event time */
            if (f_matching_event_store[i].event_data.start_time.time > max_time)
            {
                max_time = f_matching_event_store[i].event_data.start_time.time;
                index_of_max = i;
            }
        }
    }

    /* If this matching event we have just found is further in the future than the one
       we want space for, delete it */
    if (max_time > start_time)
    {
        DeleteMatchingEventFromStore (index_of_max);
        deleted = TRUE;
    }
    else
    {
        /* We could consider dynamically dropping f_imminent_matching_event_time to reflect the
           current situation (a matching event we defined as imminent cannot fit in the store)
           but then we have to make sure we raise it again when the situation improves */
    }

    return deleted;

}

/**********************************************************************
 * Function: DeleteMostAdvancedPushCrid
 *
 * Description: This function deletes the pushcrid that is furthest in the
 *              future in the pushcrid store, provided it is further in the
 *              future than the supplied start_time. If the supplied start
 *              time is itself further in the future than the pushcrid
 *              which is about to be deleted, then no action is taken.
 *
 * Arguments  : start_time           start time of pushcrid to make space for
 *                                   (in APG time units).
 *
 * Modifies   : None
 *
 * Returns    : TRUE - if a push CRID was deleted, FALSE otherwise
 *
 ***********************************************************************/
#if defined (XPUSH_USED) || defined (SKEVT_B_SCHEDULE)
static BOOLEAN DeleteMostAdvancedPushCrid(const XTIME  start_time)
{
    BOOLEAN          deleted = FALSE;
    XULONG  max_time = 0;
    SHORT            index_of_max = 0;
    SHORT            i = 0;


    /* Find pushcrid that is furthest in the future */
    for (i = 0; i < MAX_PUSHCRIDS ; i++)
    {
        if (TRUE == f_pushcrid_store[i].used)
        {
            /* This entry has a Push CRID stored in it. Check the event time */
            if (f_pushcrid_store[i].start_time.time > max_time)
            {
                max_time = f_pushcrid_store[i].start_time.time;
                index_of_max = i;
            }
        }
    }

    /* If this pushcrid we have just found is further in the future than the one
       we want space for, delete it */
    if (max_time > start_time.time)
    {
        DeletePushCridFromStore (index_of_max);
        deleted = TRUE;
    }
    else
    {
        /* We could consider dynamically dropping f_imminent_pushcrid_time to reflect the
           current situation (a pushcrid we defined as imminent cannot fit in the store)
           but then we have to make sure we raise it again when the situation improves */
    }


    return deleted;
}
#endif
/**********************************************************************
 * Function: DeleteMatchingEventFromStore
 *
 * Description: This function deletes the supplied matching event from
 *              the matching event store.
 *
 * Arguments  : indx           indx of matching event to delete
 *
 * Modifies   : None
 *
 * Returns    : None
 *
 ***********************************************************************/
static void DeleteMatchingEventFromStore(const SHORT indx)

{
    /* Remove matching event from the store */
    f_matching_event_store[indx].used = FALSE;
#if defined (ENABLE_MHSI_SUPPORT)
    f_matching_event_store[indx].bsent_to_cri = FALSE;
#endif
    f_matching_event_count --;
    SetMatchingEventStoreState ();
}

/**********************************************************************
 * Function: DeletePushCridFromStore
 *
 * Description: This function deletes the supplied pushcrid from the
 *              pushcrid store.
 *
 * Arguments  : indx           indx of pushcrid to delete
 *
 * Modifies   : None
 *
 * Returns    : None
 *
 ***********************************************************************/
#if defined (XPUSH_USED) || defined (SKEVT_B_SCHEDULE)
static void DeletePushCridFromStore(const SHORT   indx)
{
    /* Remove it from the store */
    f_pushcrid_store[indx].used = FALSE;
    f_pushcrid_count --;
    SetPushCridStoreState ();
}
#endif
/**********************************************************************
 * Function: SetMatchingEventStoreState
 *
 * Description: This function sets the state of the the matching event store,
 *              based on the current value of f_matching_event_count
 *
 * Arguments  : None
 *
 * Modifies   : f_matching_event_store_state to reflect state of store
 *
 * Returns    : None
 *
 ***********************************************************************/
static void SetMatchingEventStoreState(void)

{
    if (MAX_MATCHING_EVENTS - f_matching_event_count >= f_min_free_matching_events)
    {
        f_matching_event_store_state = CR_STORE_NOT_FULL;
    }
    else if (MAX_MATCHING_EVENTS > f_matching_event_count)
    {
        f_matching_event_store_state = CR_STORE_NEARLY_FULL;
    }
    else
    {
        f_matching_event_store_state = CR_STORE_FULL;
    }
}

#if defined (XPUSH_USED) || defined (SKEVT_B_SCHEDULE)
/**********************************************************************
 * Function: SetPushCridStoreState
 *
 * Description: This function sets the state of the the Push CRID store,
 *              based on the current value of f_pushcrid_count
 *
 * Arguments  : None
 *
 * Modifies   : f_pushcrid_store_state to reflect state of store
 *
 * Returns    : None
 *
 ***********************************************************************/
static void SetPushCridStoreState(void)

{
    if (MAX_PUSHCRIDS - f_pushcrid_count >= f_min_free_pushcrids)
    {
        f_pushcrid_store_state = CR_STORE_NOT_FULL;
    }
    else if (MAX_PUSHCRIDS > f_pushcrid_count)
    {
        f_pushcrid_store_state = CR_STORE_NEARLY_FULL;
    }
    else
    {
        f_pushcrid_store_state = CR_STORE_FULL;
    }
}
/**********************************************************************
 * Function	  : RemovePushCridFromStore
 * Description:
 * Arguments  :
 * Modifies   :
 * Returns    :
 ***********************************************************************/
void RemovePushCridFromStore (ULONG push_id)
{
	BOOLEAN     found = FALSE;
	USHORT      i = 0;
	UBYTE   semaphore_error = 0;

	OSSemPend(f_pushcrid_store_sem, OS_NO_TIMEOUT, &semaphore_error);

	/* Loop through store looking for the supplied Push CRID */
	while ((MAX_PUSHCRIDS > i) && (FALSE == found))
	{
		if (TRUE == f_pushcrid_store[i].used)
		{
			/* This entry has a push CRID stored in it */
			if (f_pushcrid_store[i].push_crid == push_id )
			{
				found = TRUE;
                            PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RemovePushCridFromStore", "%d",push_id));
				DeletePushCridFromStore(i);
			}
		}
		/* Next store position */
		i++;
	}
	OSSemPost(f_pushcrid_store_sem);
}
#endif

#if defined (ENABLE_MHSI_SUPPORT)
void UpdateMatchingEventStateInStore(const SHORT match_ev_index, BOOLEAN state)
{
	UBYTE   semaphore_error = 0;

    /* CAUTION: THIS FUNCTIONS SHOULDN'T BE CALLED FROM CRS_TASK */
	OSSemPend(f_matching_event_store_sem, OS_NO_TIMEOUT, &semaphore_error);

    /* Remove matching event from the store */
    f_matching_event_store[match_ev_index].bsent_to_cri = state;

	OSSemPost(f_matching_event_store_sem);
}
#endif

/**********************************************************************
 * Function	  : GetMaxMatchingEventsInStore
 * Description:   Function returns the maximum events in store.
 * Arguments  :
 * Modifies   :
 * Returns    :
 ***********************************************************************/
USHORT GetMaxMatchingEventsInStore(void)
{
	return (MAX_MATCHING_EVENTS);
}

#ifdef SKEVT_B_SCHEDULE
/*******************************************************************************
 *
 *  Function Name     : CriPostGroupIdtoAPP
 *  Description       : Posting the Group Id to Application
 *  Parameters        : void
 *  Returns           : void 
 ******************************************************************************/
void CriPostGroupIdtoAPP(void)
{
    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CriPostGroupIdtoAPP", " Posting the Group Id to Application"));

    /*post f_push_crid_store to Application*/
    CriPushCRID(f_pushcrid_store,CRS_TASK);
}

/*******************************************************************************
 *
 *  Function Name     : CriPostMatchingEventtoXTV
 *  Description       : Posting the Matching Events List to XTV
 *  Parameters        : void
 *  Returns           : void 
 ******************************************************************************/
void CriPostMatchingEventtoXTV(void)
{
    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CriPostMatchingEventtoXTV", " Posting the Matching Events List to XTV"));

	/*Post whole list of events including the newly added ones to XTV*/
    CriMatchingEvent(f_matching_event_store, CRS_TASK);
}
#endif


