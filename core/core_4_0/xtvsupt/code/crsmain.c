/******************************************************************************
*  Copyright (c) 1996  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*  Project Name        : XTV
*  Task/Module Name    : CRID Resolver Database Search task
*  File Name           : crsmain.c
*  Author              : Pramod Mohan
*  Originated          : 19/08/05
*
*  Description         : Implementation of task entry points for
*                      : CRID Resolver database search task
*
*
*******************************************************************************/

#if !defined (ENABLE_MHSI_SUPPORT)

/* ANSI includes */
#include <time.h>               /* Needed for gdb.h */
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"                 /* General types */
#include "ucos.h"                /* needed for rtc.h */
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "tv_core.h"
#include "rtc.h"
#include "coretask.h"
#include "cmi_cmm.h"        /* Compact memory manager */
#include "crcommon.h"       /* Common CRID resolver routines */
#include "crtimes.h"             /* Common time conversion routines */
#include "crmatch.h"          /* CRID match store */
#include "xpush_types.h"     /* Needed by crievent.h ... */
#include "cridres.h"            /* ... and also needed by crievent.h, which is ... */
#include "crievent.h"           /* ... needed by cridsrs.h */
#include "cridsrs.h"             /* CRID Search store */
#include "crparser.h"          /* CRID parser */
#include "crsmain.h"           /* This module */
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "coredbg.h"


#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
#include "ca_core.h"
#include "device.h"
#include "apisvm.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "oob.h"
#include "device.h"
#include "apisvm.h"
#include "cal_sienq.h"
#include "mem_obj.h"
#include "crcommon.h"
#include "cal_common.h"
#endif

/*******************************************************************************
    LOCAL MACROS
*******************************************************************************/
#define THIS_TASK   (CRS_TASK)          /* This task id */

/* Default value for maximum number of services in stream. */
#define DEFAULT_MAX_SERVICES_IN_STREAM              (300)

/* Default values for search cycle times (in TIMESTAMP seconds). We do
   a bg search every 30 minutes */
#define DEFAULT_BG_SEARCH_CYCLE_TIME                (30 * 60)

/* Default values for start and end times used for event searches, relative to now.
   Immediate searches cover events scheduled to be shown between now and now + 6 hrs,
   and bg searches will initially cover events to be shown between now and now + 4 days*/

/* These times are in seconds*/
#define DEFAULT_IMMEDIATE_SEARCH_START_OFFSET       (0)
#define DEFAULT_IMMEDIATE_SEARCH_END_OFFSET         (6 *60 * 60)        /*6 hours*/
#define DEFAULT_BG_SEARCH_START_OFFSET              (0)
#define DEFAULT_BG_SEARCH_END_OFFSET                (8* 24 * 60 * 60)   /* 8 days */
/* Default values for search slice times and intervals (in RTC delay timer ticks) */
/* Don'tt know yet what sensible values for these are, except the immediate slice
   interval must be small or the immediate search won't be! */


#define DEFAULT_IMMEDIATE_SEARCH_SLICE_TIME         (1)     /* Not currently used, done on services */
#define DEFAULT_BG_SEARCH_SLICE_TIME                (1)     /* Not currently used, done on services */

#define DEFAULT_IMMEDIATE_SEARCH_SLICE_INTERVAL     (20)    /* 0.2 sec */
#ifdef ENHANCED_DB_CRID_SEARCH
/* ENHANCED_DB_CRID_SEARCH Periodic search is running very fast .It finnish one slice ( i.e searching all the 75 crid in 1DB
* in less than 15 sec  Hence for this feature slice interval has been increased to 2 sec */
#define DEFAULT_BG_SEARCH_SLICE_INTERVAL            (200)    /* 2 sec */
#else
#define DEFAULT_BG_SEARCH_SLICE_INTERVAL            (50)    /* 0.5 sec */
#endif

#define DEFAULT_MAX_SERVICES_IN_SLICE               (1)     /* default number of service
                                                               searches per search slice */

#ifdef CDB_EI_MAX_NUMBER_OF_DAYS
#define MAX_NUMBER_OF_SI_DAYS   CDB_EI_MAX_NUMBER_OF_DAYS
#else
#define MAX_NUMBER_OF_SI_DAYS   (7)
#endif

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
/*
 * Increased MAX_NO_OF_PRIME_EVENTS_TO_BOOK_AT_A_TIME to 10 from 6. Incase of
 * smaller events, more than 6 events found with-in 30min of background search
 * cycle booking window. Booking only 6 events in event 30min leads to few
 * event partial recorded. Hence increased to 10.
 */
#define MAX_NO_OF_PRIME_EVENTS_TO_BOOK_AT_A_TIME    (10)
#define SECONDS_TO_HOUR (60*60)
#define TWENTY_FOUR_HOURS 24
#define HOUR_TO_SECOND (60*60)
#define SECONDS_FOR_24_HOURS ( 24*60*60)
#define SECONDS_FOR_MINUTE (60)
#endif
/*******************************************************************************
    LOCAL TYPES
*******************************************************************************/
#ifndef ENHANCED_DB_CRID_SEARCH
    typedef struct _SEARCH_STATE
    {
        TIME_STAMP          cycle_start_time;         /* Time this search cycle started, or time next cycle
                                                                              is scheduled to start (in seconds) */
        XBOOL                   in_search_cycle;         /* Is the search cycle current */
        SERVICE_REF         first_service;               /* First service ref returned this search cycle */
        SERVICE_REF         next_service;              /* Next service ref for this search cycle */
        USHORT                 service_count;            /* Count of services searched so far */
        ULONG                   event_start_time;       /* Searching for stream events from this time*/
        ULONG                   event_end_time;         /* Searching for stream events until this time*/
        ULONG                   ticks_to_next_search;/* Time to next search slice or cycle
                                                                           (in RTC delay timer ticks) */
    }SEARCH_STATE;
#else
    typedef struct _SEARCH_STATE
    {
        TIME_STAMP     cycle_start_time;         /* Time this search cycle started, or time next cycle
                                                                              is scheduled to start (in seconds) */
        XBOOL          in_search_cycle;         /* Is the search cycle current */
        ULONG          ticks_to_next_search;/* Time to next search slice or cycle
                                                                           (in RTC delay timer ticks) */
        USHORT         last_searched_dayindex;
        USHORT         max_day_of_si;
        USHORT         is_in_push_search;
    }SEARCH_STATE;
#endif


extern OS_EVENT * CRS_EV_QUEUE;     /* Event queue for this task */


/*******************************************************************************
    LOCAL MODULE LEVEL DATA
 *******************************************************************************/

/* Structures to maintain search states across events */
static SEARCH_STATE    f_immediate_search_state;

static SEARCH_STATE    f_bg_search_state;

static XBOOL bfirst_bg_search_done = XFALSE;

/* Number of ticks to next RTC delay timer */
static ULONG f_ticks_to_next_timeout;

static TIME_STAMP  f_bg_search_cycle_time;             /* Cycle time for bg searches */

/* Search slice times and intervals between slices. These times are measured in
   RTC delay timer ticks as the TIMESTAMP type is not granular enough for this.
   These times are variables, rather than constants so they can be changed
   at run-time if necessary for performance reasons */
static ULONG  f_immediate_search_slice_time;        /* Max time for immediate search slice */
static ULONG  f_bg_search_slice_time;                     /* Max time for bg search slice */
static ULONG  f_immediate_search_slice_interval;  /* Interval between immediate search slices */
static ULONG  f_bg_search_slice_interval;               /* Interval between bg search slices */

/* Information about range of database start and end times of interest.
   These times are variables, rather than constants so they can be changed
   at run-time if necessary for performance reasons */
static USHORT  f_immediate_search_start_offset; /* Offset from now for event start
                                                                                    times for immediate search */
static USHORT  f_immediate_search_end_offset;   /* Offset from now for event end
                                                                               times for immediate search */
static USHORT  f_bg_search_start_offset;        /* Offset from now for event start
                                                                         times for bg search */
static ULONG  f_bg_search_end_offset;          /* Offset from now for event end
                                                                         times for bg search */

/* List pointers for Matched events and Push CRID linked lists */
static MEMORY_TAG f_first_match_in_list_tag;
static MEMORY_TAG f_last_match_in_list_tag;
static MEMORY_TAG f_first_pushcrid_in_list_tag;
static MEMORY_TAG f_last_pushcrid_in_list_tag;

/* Maximum number of services in a search slice */
static USHORT     f_max_services_in_slice;

/* Maximum number of services in stream. This isn't an exact value,
   just a fail-safe value to limit the total number of services we
   search, just in case the service we save as the first is
   subsequently deleted. */
static LONG       f_max_services_in_stream =  DEFAULT_MAX_SERVICES_IN_STREAM;

/*******************************************************************************
    LOCAL FUNCTION PROTOTYPES
*******************************************************************************/
#ifndef ENHANCED_DB_CRID_SEARCH
PRVFUNC STATUS DoFirstSearchSlice (const TIME_STAMP    slice_time,
                                   const ULONG    event_start_time,
                                   const ULONG    event_end_time,
                                   SERVICE_REF *  first_service_ptr,
                                   SERVICE_REF *  next_service_ptr,
                                   USHORT *          service_count_ptr);

PRVFUNC STATUS DoNextSearchSlice (const TIME_STAMP    slice_time,
                                  const ULONG          event_start_time,
                                  const ULONG          event_end_time,
                                  const SERVICE_REF  first_service,
                                  SERVICE_REF *        next_service_ptr,
                                  USHORT *                service_count_ptr);

PRVFUNC XBOOL TimeLeft(void);

PRVFUNC STATUS GetFirstService(SERVICE_REF * /* Out */ first_service_ptr);

PRVFUNC STATUS GetNextService (SERVICE_REF * /* In/Out */ this_service_ptr);

PRVFUNC void SearchEventsInService (const SERVICE_REF  this_service,
                                                        const ULONG event_start_time,
                                                        const ULONG event_end_time);

PRVFUNC BOOLEAN  ServiceCompare(SERVICE_REF service_ref1, SERVICE_REF service_ref2);

#endif/*#ifndef ENHANCED_DB_CRID_SEARCH*/

PRVFUNC void DecrementTickCount(ULONG tick_count);

PRVFUNC ULONG GetTicksToCycleStart(const TIME_STAMP next_cycle_start,
                                                                    const TIME_STAMP now);

PRVFUNC STATUS SearchEventForMatches(CR_EVENT_DATA event_data,CR_SEARCH_TYPE search_type);
PRVFUNC STATUS SearchSRSForCrId(CR_EVENT_DATA event_data, CR_SEARCH_TYPE   search_type);

#ifdef XPUSH_USED
PRVFUNC STATUS ReportNewPushCrids(MEMORY_TAG * pushcrid_list_tag_ptr);

PRVFUNC STATUS AddNewPushCridToList(CR_PUSH_EVENT_DATA event_data,
                                    MEMORY_TAG *      first_pushcrid_tag_ptr,
                                    MEMORY_TAG *      last_pushcrid_tag_ptr);
#endif

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE

PRVFUNC STATUS CRS_MAIN_INTL_CheckCSERCrids(CR_EVENT_DATA event_data,BOOLEAN *IsPrimeEvent);
PRVFUNC BOOLEAN CRS_MAIN_INTL_IsCSEREvent(SRS_REQUEST_ITEM * srs_req_item, CR_EVENT_DATA event_data);

#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/


#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)

PRVFUNC void SearchEventsInServiceInCAL (const SERVICE_REF  this_service,
                                                        const ULONG event_start_time,
                                                        const ULONG event_end_time);

void CopyCALEventToCRSEvent(CR_EVENT_DATA *event_data, CAL_CR_EVENT_DATA *cal_event_data);

#ifdef XPUSH_USED
STATUS CheckPushCridInCalEventData(CAL_CR_EVENT_DATA *cal_event_data);
void CopyCALEventToPushEvent(CR_PUSH_EVENT_DATA *push_event_data, CAL_CR_EVENT_DATA *cal_event_data);
#endif
#endif

PRVFUNC STATUS AddNewMatchToList(CR_SEARCH_ID         search_id,
                                                     CR_EVENT_DATA        event_data,
                                                     MEMORY_TAG *         first_match_tag_ptr,
                                                     MEMORY_TAG *         last_match_tag_ptr);

PRVFUNC STATUS ReportNewMatches(MEMORY_TAG * match_list_tag);

PRVFUNC ULONG GetTicksForNextTimeout (void);

extern BOOLEAN CheckIfPushCridRegistered(XULONG push_id);

extern void GetUshortFromTwoUbytes(UBYTE in_byte1, UBYTE byte2,
                                  USHORT *out_short);
extern void GetUlongFromFourUbytes(UBYTE in_byte1, UBYTE in_byte2,
                                   UBYTE in_byte3, UBYTE byte4,
                                   ULONG *out_long);
#ifdef ENHANCED_DB_CRID_SEARCH
PRVFUNC STATUS DoEnhanceDBSearchSlice (void);

#ifdef FEATURE_PPVR_SUPPORT
extern STATUS DBP_ImmSearchSchGetCridEventInfo(IMM_SERIES_CDB_REQUEST_ITEM *requestItem);
extern STATUS DBP_PeriodicSearchSchGetCridEventInfo(PERIODIC_SERIES_CDB_REQUEST_ITEM *request_item);
#else
extern STATUS CDB_CCI_ImmSearchSchGetCridEventInfo(IMM_SERIES_CDB_REQUEST_ITEM *request_Item);
extern STATUS CDB_CCI_PeriodicSearchSchGetCridEventInfo(PERIODIC_SERIES_CDB_REQUEST_ITEM *request_Item);
#endif /* FEATURE_PPVR_SUPPORT */

#ifdef XPUSH_USED
#ifdef FEATURE_PPVR_SUPPORT
extern STATUS DBP_PeriodicSearchSchGetPushCridEventInfo(PUSH_CDB_REQUEST_ITEM *request_item);
#else
extern STATUS CDB_CCI_SchGetPushCridEventInfo(PUSH_CDB_REQUEST_ITEM *request_Item);
#endif /* FEATURE_PPVR_SUPPORT */
#endif /* XPUSH_USED */

#endif /* ENHANCED_DB_CRID_SEARCH */

/*******************************************************************************
    IMPLEMENTATION OF EXTERNALLY VISIBLE FUNCTIONS
*******************************************************************************/

/******************************************************************************
 *
 * Function Name : CrsMainInitialise
 *
 * Description: This function initialises the data structures local to
 *              this module. Note that the function needs the current time
 *              to be available when it is called for the initialisation
 *              to work as expected.
 *
 * Arguments  : None
 *
 * Modifies   : ticks_to_first_search_ptr references the number of RTC delay
 *              timer ticks before the first search
 *
 * Returns    : None
 *
 *
 *****************************************************************************/

 void CrsMainInitialise(ULONG * ticks_to_first_search_ptr)
{
    TIME_STAMP      timestamp_now = GetTimeStampNow ();          /* Timestamp */

    /* Create and Initialise Matching event store. Note that the
       Matching Event store is used to store matched series CRIDs
       located by this task */
    CrCreateMatchingEventStore ();
#if defined XPUSH_USED || defined SKEVT_B_SCHEDULE
    CrCreatePushCridStore ();
#endif
    /* Initialise matched event and pushcrid linked list pointers */
    f_first_match_in_list_tag = NULL;
    f_last_match_in_list_tag = NULL;
    f_first_pushcrid_in_list_tag = NULL;
    f_last_pushcrid_in_list_tag = NULL;

    /* Cycle time for background searches (immediate searches
       are not scheduled periodically, so don't have a cycle time)
       These times are in seconds */

    f_bg_search_cycle_time = DEFAULT_BG_SEARCH_CYCLE_TIME;

    /* Slice size and intervals for all search types. These times are in
       RTC delay timer ticks (1 tick = 20ms) */
    f_immediate_search_slice_interval = DEFAULT_IMMEDIATE_SEARCH_SLICE_INTERVAL;

    f_bg_search_slice_interval = DEFAULT_BG_SEARCH_SLICE_INTERVAL;
    f_immediate_search_slice_time = DEFAULT_IMMEDIATE_SEARCH_SLICE_TIME;
    f_bg_search_slice_time = DEFAULT_BG_SEARCH_SLICE_TIME;

    /* Search start/end times for the various searches. */
    f_immediate_search_start_offset = DEFAULT_IMMEDIATE_SEARCH_START_OFFSET;
    f_immediate_search_end_offset = DEFAULT_IMMEDIATE_SEARCH_END_OFFSET;
    f_bg_search_start_offset = DEFAULT_BG_SEARCH_START_OFFSET;
    f_bg_search_end_offset = DEFAULT_BG_SEARCH_END_OFFSET;

    /* Default value for max services in stream - updated periodically with
       real values */
    f_max_services_in_stream =  DEFAULT_MAX_SERVICES_IN_STREAM;

    /* Now set initial search states */

    /* Immediate searches do nothing till triggered */
    f_immediate_search_state.cycle_start_time = (TIME_STAMP) 0;
    f_immediate_search_state.in_search_cycle = XFALSE;

    f_immediate_search_state.ticks_to_next_search = 0;
#ifndef ENHANCED_DB_CRID_SEARCH
    f_immediate_search_state.first_service .service_id = 0;
    f_immediate_search_state.first_service.original_network_id = 0;
    f_immediate_search_state.first_service.transport_stream_id =0;
    f_immediate_search_state.next_service.service_id = 0;
    f_immediate_search_state.next_service.original_network_id = 0;
    f_immediate_search_state.next_service.transport_stream_id =0;
    f_immediate_search_state.service_count = 0;
    f_immediate_search_state.event_start_time = 0;
    f_immediate_search_state.event_end_time =  0;
#else
    f_immediate_search_state.last_searched_dayindex = 0;
	/* Maximum no of days ei to be stored in DB */
    f_immediate_search_state.max_day_of_si = MAX_NUMBER_OF_SI_DAYS;

    f_immediate_search_state.is_in_push_search = XFALSE;
#endif
    /* Set first bg search to start after a reasonable interval */
    f_bg_search_state.cycle_start_time = timestamp_now + f_bg_search_cycle_time / 2;
    f_bg_search_state.in_search_cycle = XFALSE;
#ifndef ENHANCED_DB_CRID_SEARCH
    f_bg_search_state.service_count = 0;
    f_bg_search_state.event_start_time = 0;
    f_bg_search_state.event_end_time = 0;
#else
    f_bg_search_state.last_searched_dayindex = 0;
    f_bg_search_state.max_day_of_si = MAX_NUMBER_OF_SI_DAYS;
    /*Push search will be run in last slice. hence initialy marking it FALSE*/
    f_bg_search_state.is_in_push_search = XFALSE;
#endif
    f_bg_search_state.ticks_to_next_search = (f_bg_search_cycle_time / 2)  * TIMER_TICKS_PER_SEC;


    /* Set maximum number of services to be searched in each search slice */
    f_max_services_in_slice = DEFAULT_MAX_SERVICES_IN_SLICE;

    /* Determine how many RTC delay timer ticks are needed before the first
       periodic search is scheduled, and save it for use after the timeout */
    f_ticks_to_next_timeout = GetTicksForNextTimeout ();

    /* Return number of RTC delay timer ticks until first search */
    * ticks_to_first_search_ptr = f_ticks_to_next_timeout;
}

/******************************************************************************
 *
 * Function Name : SetQuickSearchInterval
 *
 * Description:
 * Arguments  :
 * Modifies   :
 * Returns    : STATUS

 *****************************************************************************/

STATUS SetQuickSearchInterval(ULONG search_interval)
{
    f_bg_search_cycle_time=search_interval;
                  PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetQuickSearchInterval", "f_bg_search_cycle_time=%d mins",f_bg_search_cycle_time/60));
    return OK;
}
/******************************************************************************
 *
 * Function Name : SetJITWindow
 *
 * Description:
 * Arguments  :
 * Modifies   :
 * Returns    : STATUS

 *****************************************************************************/

STATUS SetJITWindow(ULONG jit_search_window)
{
    f_immediate_search_end_offset=(USHORT)jit_search_window;
    PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetJITWindow", "f_immediate_search_end_offset=%d mins",f_immediate_search_end_offset/(60)));
    return OK;
}

#ifndef ENHANCED_DB_CRID_SEARCH
/******************************************************************************
 *
 * Function Name : CrsActionImmediateSearch
 *
 * Description: This function performs the requested immediate search.
 *
 * Arguments  : search_id                   ID of search to perform
 *              ticks_to_next_search_ptr    Number of RTC delay timer ticks currently
 *                                          outstanding before next scheduled search
 *                                          cycle or slice
 *
 * Modifies   : On return, ticks_to_next_search_ptr references the number of RTC delay
 *              timer ticks before the next search or search slice following
 *              this one
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *****************************************************************************/
PUBFUNC STATUS CrsActionImmediateSearch(CR_SEARCH_ID search_id, ULONG * ticks_to_next_search_ptr)
{
     SERVICE_REF   new_next_service;                     /* Local copy of next service to be processed */
     SERVICE_REF   first_service;                        /* Local copy of first service processed in
                                                            this search cycle */
     USHORT        service_count;                        /* Local copy of number of services processed so far */
     TIME_STAMP    timestamp_now = GetTimeStampNow ();   /* Timestamp at start of this seach cycle */

     CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionImmediateSearch", "In Immediate Search"));
     if (XFALSE == f_immediate_search_state.in_search_cycle)
     {
         if (f_bg_search_state.ticks_to_next_search >= (* ticks_to_next_search_ptr) + 1)
         {
             f_bg_search_state.ticks_to_next_search = * ticks_to_next_search_ptr;
         }
         else
         {
              /* BG search is imminent (or overdue), Don't worry about doing it now,
              just arrange for it to be done on the next timer tick */
             f_bg_search_state.ticks_to_next_search = 1;
         }
     }
    /* Start an immediate search cycle */
    f_immediate_search_state.in_search_cycle = XTRUE;
    f_immediate_search_state.cycle_start_time = timestamp_now;
    f_immediate_search_state.event_start_time = timestamp_now +
                                                           f_immediate_search_start_offset;
    f_immediate_search_state.event_end_time =  timestamp_now +
                                                          f_immediate_search_end_offset;
    f_max_services_in_stream = DBM_GetNumServices();
    /* Now do first search slice in this cycle */
    DoFirstSearchSlice(f_immediate_search_slice_time,
                                    f_immediate_search_state.event_start_time,
                                    f_immediate_search_state.event_end_time,
                                    &first_service,
                                    &new_next_service,
                                    &service_count);
     /* Decide what to do next. As above, include a sanity check on the total number of
         services searched so far */
     if ((TRUE == ServiceCompare(new_next_service ,first_service)) ||
          (f_max_services_in_stream < service_count))
     {
         /* This immediate search cycle completed in this slice, do not set up another one
         as immediate search cycles are always externally initiated */
         f_immediate_search_state.in_search_cycle = XFALSE;
     }
     else
     {
         /* Just save context information about this immediate search slice, so we
            can start next search slice from here next time */
         f_immediate_search_state.first_service = first_service;
         f_immediate_search_state.next_service = new_next_service;
         f_immediate_search_state.service_count = service_count;
         f_immediate_search_state.ticks_to_next_search = f_immediate_search_slice_interval;
     }
      /* If this search slice found any new matches or if there are any matches
         from previous slices which we have been unable to report so far, then
         (try to) report them now */
     ReportNewMatches(&f_first_match_in_list_tag);
     /* Determine how many RTC delay timer ticks are needed before the next
         periodic search is scheduled, and save it for use after the timeout */
     f_ticks_to_next_timeout = GetTicksForNextTimeout();
     /* Return number of RTC delay timer ticks until first search */
     *ticks_to_next_search_ptr = f_ticks_to_next_timeout;
    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionImmediateSearch", "BG Ticks to next search:%d",
        f_bg_search_state.ticks_to_next_search));

    return OK;
}


/******************************************************************************
 *
 * Function Name : CrsActionPeriodicSearch
 *
 * Description: This function determines the search(es) needed to be carried out
 *                   at this time, and initiates the appropriate search slices to
 *                   look for events which match any of the stored search strings
 *
 * Arguments  : ticks_to_next_search_ptr    Number of RTC delay timer ticks currently
 *                                          outstanding before next scheduled search
 *                                          cycle or slice
 *
 * Modifies   : ticks_to_next_search_ptr references the number of RTC delay
 *                  timer ticks before the next search or search slice following
 *                  this one
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/

PUBFUNC STATUS CrsActionPeriodicSearch(ULONG * ticks_to_next_search_ptr)
{
    SERVICE_REF   new_next_service;                 /* Local copy of next service to be processed */
    SERVICE_REF   first_service;                    /* Local copy of first service processed in
                                                       this search cycle */
    USHORT        service_count;                    /* Local copy of number of services processed so far */
    XBOOL         in_immediate_search_cycle;        /* local copies of current search states */
    XBOOL         in_bg_search_cycle;

    TIME_STAMP    timestamp_now = GetTimeStampNow ();    /* Timestamp at start of this seach cycle */

    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionPeriodicSearch", "  "));
    /* Start the periodic search */
    /* Save current search states for use later */
    in_immediate_search_cycle = f_immediate_search_state.in_search_cycle;
    in_bg_search_cycle = f_bg_search_state.in_search_cycle;
    /* Decrement ticks to next search for each search type by the number of ticks that have
        elapsed with this timeout */
    DecrementTickCount (f_ticks_to_next_timeout);
     /* Are we in an immediate search cycle? If so, do it while we are here,
         regardless of the stored value of f_immediate_search_state.ticks_to_next_search */
    if (XTRUE == f_immediate_search_state.in_search_cycle)
    {
        /* Now do next search slice in this cycle */
        DoNextSearchSlice(f_immediate_search_slice_time,
                          f_immediate_search_state.event_start_time,
                          f_immediate_search_state.event_end_time,
                          f_immediate_search_state.first_service,
                          &f_immediate_search_state.next_service,
                          &f_immediate_search_state.service_count);

        /* Decide what to do next. As above, include a sanity check on the total number of
         services searched so far */
        if ((TRUE == ServiceCompare(f_immediate_search_state.next_service,f_immediate_search_state.first_service)) ||
          (f_max_services_in_stream < f_immediate_search_state.service_count))
        {
            /* Immediate search cycle completed.  */
            f_immediate_search_state.in_search_cycle = XFALSE;
        }
        else
        {
            /* Save context information about this immediate search slice, so we
            can start next immediate search slice from here next time */
            f_immediate_search_state.ticks_to_next_search = f_immediate_search_slice_interval;
        }
    }
    /* Do we need to do another slice in a background search cycle
      (this may be necessary whether or not we have done a quick
      or immediate slice above) */

    if ((XTRUE == f_bg_search_state.in_search_cycle) && (0 == f_bg_search_state.ticks_to_next_search))
    {
        /* Now do next search slice in this cycle */
        DoNextSearchSlice (f_bg_search_slice_time,
                            f_bg_search_state.event_start_time,
                            f_bg_search_state.event_end_time,
                            f_bg_search_state.first_service,
                            &f_bg_search_state.next_service,
                            &f_bg_search_state.service_count);

        /* Decide what to do next. As above, include a sanity check on the total number of
         services searched so far */
        if ((TRUE == ServiceCompare(f_bg_search_state.next_service,  f_bg_search_state.first_service)) ||
           (f_max_services_in_stream < f_bg_search_state.service_count))
        {
            /* Bg search cycle completed, set up the next cycle to start
                at appropriate time */
            f_bg_search_state.in_search_cycle = XFALSE;
            if(XFALSE == bfirst_bg_search_done)
            {
                bfirst_bg_search_done = XTRUE;
            }
            /* Derive ticks to start of next bg search cycle */
            f_bg_search_state.ticks_to_next_search =
                                      GetTicksToCycleStart
                                      (f_bg_search_state.cycle_start_time + f_bg_search_cycle_time,
                                      timestamp_now);
            /* Purge stores */
            CrPurgeStores ();
        }
        else
        {
            /* Just save context information about this bg search slice, so we
            can start next search slice from here next time */
            f_bg_search_state.ticks_to_next_search = f_bg_search_slice_interval;
        }
    }
    /* If we were not already in a bg search cycle, do we need to start one? */
    if ((XFALSE == in_bg_search_cycle) && (0 == f_bg_search_state.ticks_to_next_search))
    {
        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionPeriodicSearch", "In BG Search"));

        /* Start a bg search cycle */
        f_bg_search_state.in_search_cycle = XTRUE;
        f_bg_search_state.cycle_start_time = timestamp_now;
        f_bg_search_state.event_start_time = timestamp_now +
                                                   f_bg_search_start_offset;
        f_bg_search_state.event_end_time =  timestamp_now +
                                                   f_bg_search_end_offset;
        f_max_services_in_stream = DBM_GetNumServices();
        /* Now do first search in this cycle */
        DoFirstSearchSlice (f_bg_search_slice_time,
                           f_bg_search_state.event_start_time,
                           f_bg_search_state.event_end_time,
                           &first_service,
                           &new_next_service,
                           &service_count);
        /* Decide what to do next. As above, include a sanity check on the total number of
        services searched so far */
        if ((TRUE == ServiceCompare(new_next_service, first_service) )||
              (f_max_services_in_stream < service_count))
        {
            /* This bg search cycle completed in this slice, set up the next bg search
              cycle to start at appropriate time */
            f_bg_search_state.in_search_cycle = XFALSE;

            /* Derive ticks to start of next bg search cycle */
            f_bg_search_state.ticks_to_next_search =
            GetTicksToCycleStart(f_bg_search_state.cycle_start_time + f_bg_search_cycle_time,
                                              timestamp_now);
            /* Purge stores */
            CrPurgeStores ();
        }
        else
        {
            /* Just save context information about this bg search slice, so we
            can start next search slice from here next time */
            f_bg_search_state.first_service = first_service;
            f_bg_search_state.next_service = new_next_service;
            f_bg_search_state.service_count = service_count;
            f_bg_search_state.ticks_to_next_search = f_bg_search_slice_interval;
        }
    }
    /* If this search slice found any new matches or if there are any matches
       from previous slices which we have been unable to report so far, then
       (try to) report them now */
    ReportNewMatches(&f_first_match_in_list_tag);
#ifdef XPUSH_USED
           /* Ditto for any new pushcrids */
      ReportNewPushCrids(&f_first_pushcrid_in_list_tag);
#endif
      /* Determine how many RTC delay timer ticks are needed before the next
          periodic search is scheduled, and save it for use after the timeout */
      f_ticks_to_next_timeout = GetTicksForNextTimeout ();
      /* Return number of RTC delay timer ticks until next search */
      *ticks_to_next_search_ptr = f_ticks_to_next_timeout;
      return OK;
}

/*******************************************************************************
    IMPLEMENTATION OF LOCAL FUNCTIONS
*******************************************************************************/

/******************************************************************************
 *
 * Function Name : DoFirstSearchSlice
 *
 * Description: This function does a subsequent search slice in a search cycle
 *              Each slice searches a specific number of services.
 *              It always searches a service completely, and on exit, returns
 *              the service where the search must resume the next time.
 *
 * Arguments  : slice_time          max execution time allowed for this slice
 *              event_start_time    look for events showing at or after this time
 *              event_end_time      look for events showing at or before this time
 *              first_service_ptr   On return, points to the ID of the first service
 *                                         found in this search.
 *              next_service_ptr    On return, points to the service the next search
 *                                  must start at
 *              service_count_ptr   On return, points to number of services searched
 *                                  in this search this slice.
 *
 * Modifies   : first_service_ptr, next_service_ptr
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/

PRVFUNC STATUS DoFirstSearchSlice (const TIME_STAMP    slice_time,
                                                                  const ULONG  event_start_time,
                                                                  const ULONG  event_end_time,
                                                                  SERVICE_REF *       first_service_ptr,
                                                                  SERVICE_REF *       next_service_ptr,
                                                                  USHORT *      service_count_ptr)
{
    SERVICE_REF       this_service;
    XBOOL                 first_search = XTRUE;       /* Flag to help with database search */
    STATUS                status = NOT_OK;


   CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DoFirstSearchSlice", "In : BG Ticks to next Search:%d BG Search State:%d",
                   f_bg_search_state.ticks_to_next_search, f_bg_search_state.in_search_cycle));

   CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DoFirstSearchSlice", "In Start Time:%d End Time:%d",event_start_time,event_end_time));
    /* Initialise count of services in this search cycle */
    *service_count_ptr = 0;

    /* Find first service */
    if (OK != GetFirstService (&this_service))
    {
        /* No services in database. Odd, but return tidily all the same as
           this isn't a problem */
        /**********/
        /* RETURN */
        /**********/
        return OK;
    }

    first_service_ptr->service_id = this_service.service_id;
    first_service_ptr->original_network_id = this_service.original_network_id;
    first_service_ptr->transport_stream_id = this_service.transport_stream_id;

    /* Keep searching until we run out of time, or search all services and
      get back to where this search cycle started */
    while (TimeLeft())
    {
        if ((FALSE == ServiceCompare(this_service, *first_service_ptr)) || (XTRUE == first_search))
        {

            first_search = XFALSE;

            /* Increment service count */
            (*service_count_ptr)++;

            /* Search this service for events in time range */
            SearchEventsInService (this_service, event_start_time, event_end_time);

            /* Next service */
            status = GetNextService (&this_service);

            if(OK != status)
            {
                /* Something unexpected has happened. The safest thing to do is to tell the
                    caller that we have completed the searches for all the services. This will
                    allow the caller to schedule the start of the next search cycle as normal,
                    and hope things go a bit better then. We can't continue searching, as we have
                    an invalid next service value. */
                this_service.service_id = first_service_ptr->service_id;
                this_service.original_network_id = first_service_ptr->original_network_id;
                this_service.transport_stream_id = first_service_ptr->transport_stream_id;
            }
        }
    }

    /* Set service where next search must start */
    next_service_ptr->service_id= this_service.service_id;
    next_service_ptr->original_network_id  = this_service.original_network_id;
    next_service_ptr->transport_stream_id = this_service.transport_stream_id;

    return status;
}

/******************************************************************************
 *
 * Function Name : DoNextSearchSlice
 *
 * Description: This function does a subsequent search slice in a search cycle
 *              Each slice searches a specific number of services.
 *              It always searches a service completely, and on exit, returns
 *              the service where the search must resume the next time.
 *
 * Arguments  : slice_time              max execution time allowed for this slice
 *                     event_start_time    look for events showing at or after this time
 *                     event_end_time      look for events showing at or before this time
 *                     first_service           the first service found in this search cycle
 *                     next_service_ptr    On invocation, is a pointer to the ref of the service
 *                                                 to start searching at. On return, points to the service
 *                                                 where the next search must start at
 *                     service_count_ptr   On invocation, is a pointer to the number of services
 *                                  searched so far in this search cycle. On return, points
 *                                  to number of services searched in this search cycle
 *                                  up to and including those done in this slice.
 *
 * Modifies   : next_service_ptr
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
PRVFUNC STATUS DoNextSearchSlice (const TIME_STAMP    slice_time,
                                                         const ULONG          event_start_time,
                                                         const ULONG          event_end_time,
                                                         const SERVICE_REF  first_service,
                                                         SERVICE_REF *        next_service_ptr,
                                                         USHORT *                service_count_ptr)
{

    SERVICE_REF   this_service;
    STATUS  status = NOT_OK;

    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DoNextSearchSlice", "In : BG Ticks to next Search:%d BG Search State:%d",
                   f_bg_search_state.ticks_to_next_search, f_bg_search_state.in_search_cycle));
    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DoNextSearchSlice", "In Start Time:%d End Time:%d",event_start_time,event_end_time));

    /* Start search here */
    this_service.service_id = next_service_ptr->service_id;
    this_service.original_network_id = next_service_ptr->original_network_id;
    this_service.transport_stream_id = next_service_ptr->transport_stream_id;

    /* Keep searching until we run out of time, or get back to where this
       search cycle started */
    while (TimeLeft() && (TRUE!=ServiceCompare(this_service, first_service)))
    {
        /* Increment service count */
        (*service_count_ptr)++;

        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DoNextSearchSlice", "First Service:%d ---- This Service:%d",first_service.service_id,this_service.service_id));

        /* Search this service for events in time range */
        SearchEventsInService (this_service, event_start_time, event_end_time);

        /* Next service */
        status = GetNextService(&this_service);
        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DoNextSearchSlice", "Next Service:%d returned:%d", this_service.service_id, status));

        if (OK != status)
        {
            /* Something unexpected has happened. The safest thing to do is to tell the
                caller that we have completed the searches for all the services. This will
                allow the caller to schedule the start of the next search cycle as normal,
                and hope things go a bit better then. We can't continue searching, as we have
                an invalid next service value. */
            this_service.service_id = first_service.service_id;
            this_service.original_network_id = first_service.original_network_id;
            this_service.transport_stream_id = first_service.transport_stream_id;
        }
    }

    /* Return service where next search must start */
    next_service_ptr->service_id = this_service.service_id;
    next_service_ptr->original_network_id = this_service.original_network_id;
    next_service_ptr->transport_stream_id = this_service.transport_stream_id;

    return status;
}

/******************************************************************************
 *
 * Function Name : TimeLeft
 *
 * Description: This function determines whether there is time left to do another
 *              database service search in this search slice. The present
 *              implementation is very simple, byt a more intelligent routine
 *              could be used here
 *
 * Arguments  : None
 *
 * Modifies   : None
 *
 * Returns    : TRUE is there is time to do another database search, FALSE
 *              otherwise..
 *
 *
 *****************************************************************************/
PRVFUNC XBOOL TimeLeft (void)
{
    static USHORT loop_count = 0;

    loop_count ++;
    if (f_max_services_in_slice < loop_count)
    {
        loop_count = 0;
        return XFALSE;
    }
    else
    {
        return XTRUE;
    }
}


/******************************************************************************
 *
 * Function Name : GetFirstService
 *
 * Description      : This locates the first service in the BAT.
 *
 * Arguments      :  SERVICE_REF * first_service_ptr
 *
 * Modifies          : first_service_ptr
 *
 * Returns          : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
PRVFUNC STATUS GetFirstService(SERVICE_REF * /* Out */ first_service_ptr)
{

    STATUS     status = NOT_OK;        /* return status */

    /*Call DBM function to get first service in BAT*/
    if(DBM_GetFirstService(first_service_ptr) == OK)
    {
        status = OK;
    }

    return status;
}

/******************************************************************************
 *
 * Function Name : GetNextService
 *
 * Description: This locates the next service in BAT.
 *
 * Arguments  : this_service_ptr   On invocation, points to service reference
 *                                 to find next service from. On return
 *                                 points to next service reference
 *
 * Modifies   : this_service_ptr
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
PRVFUNC STATUS GetNextService (SERVICE_REF * /* In/Out */ this_service_ptr)
{

    STATUS   status = NOT_OK;        /* return status */

    if(DBM_GetNextService(this_service_ptr) == OK)
    {
        status = OK;
    }

    return status;
}

/******************************************************************************
 *
 * Function Name : SearchEventsInService
 *
 * Description: This searches all programs in the supplied service for events
 *              which match any of the  current search strings. Any new matching
 *              events are reported as they are found by a lower level routine.
 *
 * Arguments  : this_service        service to search
 *              event_start_time    time to start searching at
 *              event_end_time      time to stop searching at
 *
 * Modifies   : None
 *
 * Returns    : None
 *
 *
 *****************************************************************************/
PRVFUNC void SearchEventsInService (const SERVICE_REF  this_service,
                                                                    const ULONG  event_start_time,
                                                                    const ULONG  event_end_time)
{
    CR_EVENT_DATA event_data;
    BOOLEAN b_event_found = FALSE;
    DVB_EVENT_REF event_ref;
    DATA_IN_EX_INFO ex_info;
    STATUS ex_info_status=NOT_OK;
    STATUS push_status=NOT_OK;
    UBYTE crid_data_block[EXTENDED_DATA_LENGTH] = {0};

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	int events_found = 0;
	BOOLEAN IsPrimeEvent=FALSE;
#endif

#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
    if( OK == IsServiceAvailableInCAL(&this_service) )
    {
        SearchEventsInServiceInCAL(this_service,event_start_time,event_end_time);
    }
    else
#endif
    {
    ex_info.data = crid_data_block;

    /* Find the info for the first event in the service which starts at or after event_start_time*/
    if(OK == DBM_Get_First_Event_Info(this_service, event_start_time,&event_data))
    {
        b_event_found = TRUE;
    }

    /* Loop through all programs on this service, from event_start_time to
        event_end_time */
    while((b_event_found) && (event_data.start_time.time <= event_end_time))
    {

        event_ref.event_id=event_data.event_id;
        event_ref.service_id=event_data.service_id;
        event_ref.transport_stream_id=event_data.transport_stream_id;
        event_ref.original_network_id=event_data.original_network_id;

        /* CQ 775160 */
        memset(ex_info.data, 0, EXTENDED_DATA_LENGTH);
        ex_info.length = EXTENDED_DATA_LENGTH;

        ex_info_status=ExtractExtendedInfo(event_ref,&ex_info);

        /* Set BDL as false default */
        event_data.is_bdl = FALSE;

#ifdef XPUSH_USED
        if(OK==ex_info_status)
        {
            push_status=CheckPushCrid(ex_info.data, event_data, ex_info.length);
        }
#endif
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
        if( events_found <= MAX_NO_OF_PRIME_EVENTS_TO_BOOK_AT_A_TIME)
        {
            CRS_MAIN_INTL_CheckCSERCrids (event_data,&IsPrimeEvent);
            if(IsPrimeEvent)
            {
                events_found++;
            }
            IsPrimeEvent = FALSE;
        }

#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SearchEventsInService", "%d - event_id:%d - ucrid:%d push status %d",
                            event_data.start_time.time,
                            event_data.event_id,
                            event_data.ucrid,
                            push_status));

        if(push_status == NOT_OK)
        {
            SearchEventForMatches (event_data,CR_S_CRID);
        }

        /*Get next event info on this service*/
        b_event_found = FALSE;
        if (OK ==  DBM_Get_Next_Event_Info(&event_data))
        {
            b_event_found = TRUE;
        }
    }
 }

}

/******************************************************************************
 *
 * Function Name : ServiceCompare
 *
 * Description: This function checks whether the supplied service references are same.
 *
 *
 * Arguments  : service_ref1          service_ref2
 *
 * Modifies   : none
 *
 * Returns    : TRUE if it is, FALSE otherwise
 *
 *
 *****************************************************************************/
PRVFUNC BOOLEAN  ServiceCompare(SERVICE_REF service_ref1, SERVICE_REF service_ref2)
{
    BOOLEAN retval = FALSE;

    if((service_ref1.service_id == service_ref2.service_id)&&
      (service_ref1.original_network_id == service_ref2.original_network_id)&&
      (service_ref1.transport_stream_id == service_ref2.transport_stream_id))
    {
        retval = TRUE;
    }

    return retval;
}

#else /*#ifndef ENHANCED_DB_CRID_SEARCH*/
/******************************************************************************
 *
 * Function Name : CrsActionImmediateSearch
 *
 * Description: This function performs the requested immediate search.
 *
 * Arguments  : search_id                   ID of search to perform
 *              ticks_to_next_search_ptr    Number of RTC delay timer ticks currently
 *                                          outstanding before next scheduled search
 *                                          cycle or slice
 *
 * Modifies   : On return, ticks_to_next_search_ptr references the number of RTC delay
 *              timer ticks before the next search or search slice following
 *              this one
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *****************************************************************************/
PUBFUNC STATUS CrsActionImmediateSearch(CR_SEARCH_ID search_id, ULONG * ticks_to_next_search_ptr)
{

     TIME_STAMP    timestamp_now = GetTimeStampNow ();   /* Timestamp at start of this seach cycle */
     IMM_SERIES_CDB_REQUEST_ITEM series_cdb_requestItem = {0,};
#ifdef XPUSH_USED
     PUSH_CDB_REQUEST_ITEM push_cdb_requestItem = {0,};
#endif
     SRS_REQUEST_ITEM request_item;
     USHORT status = NOT_OK;

     CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionImmediateSearch", "In Immediate Search"));


    if (search_id != INVALID_SEARCH_TAG)
    {
        status = CridSRSfind(search_id,&request_item);
    }

    if (OK == status)
    {
        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionImmediateSearch", "Valid Crid is found"));
        if (XFALSE == f_immediate_search_state.in_search_cycle)
        {
            if (f_bg_search_state.ticks_to_next_search >= (* ticks_to_next_search_ptr) + 1)
            {
                f_bg_search_state.ticks_to_next_search = * ticks_to_next_search_ptr;
            }
            else
            {
                 /* BG search is imminent (or overdue), Don't worry about doing it now,
                 just arrange for it to be done on the next timer tick */
                f_bg_search_state.ticks_to_next_search = 1;
            }
        }
        f_immediate_search_state.in_search_cycle = XTRUE;
        f_immediate_search_state.cycle_start_time = timestamp_now;

        if((CR_S_CRID == request_item.type) 
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
        || (CR_CSER_CRID == request_item.type)
#endif
        )
        {
            series_cdb_requestItem.request_item = request_item;
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE            
            /* crid task is limiting the match crid result to MAX_MATCHING_EVENTS. Hence limiting the search result to same value*/
            series_cdb_requestItem.total_result = (CR_CSER_CRID == request_item.type) ? MAX_NO_OF_PRIME_EVENTS_TO_BOOK_AT_A_TIME : MAX_MATCHING_EVENTS;
#else
            series_cdb_requestItem.total_result = MAX_MATCHING_EVENTS;
#endif
            series_cdb_requestItem.DoSeariesEventMatches = SearchEventForMatches;

            CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionImmediateSearch", "Crid [%d]",
                series_cdb_requestItem.request_item.crid_id));
            /* Executing CDB base query to book series event for next 7 days availabel schdule */

#ifdef FEATURE_PPVR_SUPPORT
            DBP_ImmSearchSchGetCridEventInfo(&series_cdb_requestItem);
#else
            CDB_CCI_ImmSearchSchGetCridEventInfo(&series_cdb_requestItem);
#endif
        }
#ifdef XPUSH_USED
        else if(CR_P_CRID == request_item.type)
        {
            /* crid task is limiting the match crid result to MAX_MATCHING_EVENTS. Hence limiting the search result to same value*/
            push_cdb_requestItem.total_result = MAX_PUSHCRIDS;
            push_cdb_requestItem.day_index = 0;
            /* Executing CDB base query to book Push event for 1 day availabel schdule */
#ifdef FEATURE_PPVR_SUPPORT
            push_cdb_requestItem.DoPushCridCheck = SearchEventForMatches;
            DBP_PeriodicSearchSchGetPushCridEventInfo(&push_cdb_requestItem);
#else
            push_cdb_requestItem.DoPushCridCheck = CheckPushCrid;
            CDB_CCI_SchGetPushCridEventInfo(&push_cdb_requestItem);
#endif
        }
#endif
        f_immediate_search_state.in_search_cycle = XFALSE;
        /* If this search slice found any new matches or if there are any matches
          from previous slices which we have been unable to report so far, then
          (try to) report them now */
        ReportNewMatches(&f_first_match_in_list_tag);
        /* Determine how many RTC delay timer ticks are needed before the next
          periodic search is scheduled, and save it for use after the timeout */
        f_ticks_to_next_timeout = GetTicksForNextTimeout();

        /* Return number of RTC delay timer ticks until first search */
        *ticks_to_next_search_ptr = f_ticks_to_next_timeout;

        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionImmediateSearch", "BG Ticks to next search:%d", f_bg_search_state.ticks_to_next_search));
    }/* END (OK == status)*/

    return status;
}


/******************************************************************************
 *
 * Function Name : CrsActionPeriodicSearch
 *
 * Description: This function determines the search(es) needed to be carried out
 *                   at this time, and initiates the appropriate search slices to
 *                   look for events which match any of the stored search strings
 *
 * Arguments  : ticks_to_next_search_ptr    Number of RTC delay timer ticks currently
 *                                          outstanding before next scheduled search
 *                                          cycle or slice
 *
 * Modifies   : ticks_to_next_search_ptr references the number of RTC delay
 *                  timer ticks before the next search or search slice following
 *                  this one
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
PUBFUNC STATUS CrsActionPeriodicSearch(ULONG * ticks_to_next_search_ptr)
{
    TIME_STAMP    timestamp_now = GetTimeStampNow ();    /* Timestamp at start of this seach cycle */

    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionPeriodicSearch", "  "));
    /* Start the periodic search */
    /* Decrement ticks to next search for each search type by the number of ticks that have
        elapsed with this timeout */
    DecrementTickCount (f_ticks_to_next_timeout);

   if ((XFALSE == f_bg_search_state.in_search_cycle)&& (0 == f_bg_search_state.ticks_to_next_search))
   {
       CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionPeriodicSearch", "In BG Search"));
       /* Start a bg search cycle */
       f_bg_search_state.in_search_cycle = XTRUE;
       f_bg_search_state.cycle_start_time = timestamp_now;
       /* Now do first search in this cycle */
   }

   DoEnhanceDBSearchSlice ();

   if(f_bg_search_state.last_searched_dayindex == f_bg_search_state.max_day_of_si)
   {
       CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionPeriodicSearch", "reset the BG Cycle"));
       f_bg_search_state.in_search_cycle = XFALSE;
       f_bg_search_state.last_searched_dayindex = 0;
       if(XFALSE == bfirst_bg_search_done)
       {
           bfirst_bg_search_done = XTRUE;
       }
       /* Derive ticks to start of next bg search cycle */
       f_bg_search_state.ticks_to_next_search =
           GetTicksToCycleStart(f_bg_search_state.cycle_start_time + f_bg_search_cycle_time,
                                         timestamp_now);
       /* Purge stores */
       CrPurgeStores ();
    }

    /* If this search slice found any new matches or if there are any matches
       from previous slices which we have been unable to report so far, then
       (try to) report them now */
    ReportNewMatches(&f_first_match_in_list_tag);

#ifdef XPUSH_USED
    /* Ditto for any new pushcrids */
    ReportNewPushCrids(&f_first_pushcrid_in_list_tag);
#endif
    /* Determine how many RTC delay timer ticks are needed before the next
        periodic search is scheduled, and save it for use after the timeout */
    f_ticks_to_next_timeout = GetTicksForNextTimeout ();

    /* Return number of RTC delay timer ticks until next search */
    *ticks_to_next_search_ptr = f_ticks_to_next_timeout;

    return OK;
}


/******************************************************************************
 *
 * Function Name : DoEnhanceDBSearchSlice
 *
 * Description: This function will run the one slice of B.G search. In one slice all the event matching
 with all the crid present in cridstore  in one DB file will be Report to XTV
 *              in next slice again all the event matching with all the crid in next DB file will get report to XTV
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
PRVFUNC STATUS DoEnhanceDBSearchSlice (void)
{
    USHORT gindex,crid_index =0;
    SRS_REQUEST_ITEM  requestItem = {0,};
    PERIODIC_SERIES_CDB_REQUEST_ITEM series_cdb_requestItem = {0,};
#ifdef XPUSH_USED
    PUSH_CDB_REQUEST_ITEM push_cdb_requestItem = {0,};
#endif
    USHORT status = NOT_OK;

    if(f_bg_search_state.is_in_push_search == XFALSE)
    {
       while(crid_index < MAX_UNIQUE_CRID_IDS )
       {
          for(gindex=0;gindex < MAX_CRIDS_IN_ONE_SLICE;gindex++)
          {
             requestItem.searchId = INVALID_SEARCH_TAG;
             status = CridSRSgetNextSeriesCrid(&requestItem,&crid_index,CR_S_CRID);
             if (OK != status)
             {
                 CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionPeriodicSearch", "No more CRID found crid_index %d",crid_index));
                 break;
             }
             else
             {
                 series_cdb_requestItem.request_item[gindex] = requestItem;
                 CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionPeriodicSearch", "series_id %d",requestItem.crid_id));
             }
          }

          if(gindex > 0)
          {
             /* crid task is limiting the match crid result to MAX_MATCHING_EVENTS. Hence limiting the search result to same value*/
             series_cdb_requestItem.limit = MAX_MATCHING_EVENTS;
             series_cdb_requestItem.number_of_crid = gindex;
             series_cdb_requestItem.day_index = f_bg_search_state.last_searched_dayindex;
             series_cdb_requestItem.DoSeariesEventMatches = SearchEventForMatches;
#ifdef FEATURE_PPVR_SUPPORT
            DBP_PeriodicSearchSchGetCridEventInfo(&series_cdb_requestItem);
#else
             CDB_CCI_PeriodicSearchSchGetCridEventInfo(&series_cdb_requestItem);
#endif
          }
      }/* END while(crid_index < MAX_UNIQUE_CRID_IDS )*/

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
        if(f_bg_search_state.last_searched_dayindex == 0)// Always PT will be booked for MAX 6 events
        {
            crid_index = 0;

            for(gindex = 0; gindex < MAX_UNIQUE_CRID_IDS; gindex++)
            {
                requestItem.searchId = INVALID_SEARCH_TAG;

                status = CridSRSgetNextSeriesCrid(&requestItem, &crid_index, CR_CSER_CRID);

                if (OK != status)
                {
                    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionPeriodicSearch", "No more CRID found crid_index %d",crid_index));
                    break;
                }
                else
                {
                    series_cdb_requestItem.request_item[0] = requestItem;
                    /* crid task is limiting the match crid result to MAX_MATCHING_EVENTS. Hence limiting the search result to same value*/
                    series_cdb_requestItem.limit = MAX_NO_OF_PRIME_EVENTS_TO_BOOK_AT_A_TIME;
                    series_cdb_requestItem.number_of_crid = 1 ;
                    series_cdb_requestItem.day_index = f_bg_search_state.last_searched_dayindex;
                    series_cdb_requestItem.DoSeariesEventMatches = SearchEventForMatches;

#ifdef FEATURE_PPVR_SUPPORT
                    DBP_PeriodicSearchSchGetCridEventInfo(&series_cdb_requestItem);
#else
                    CDB_CCI_PeriodicSearchSchGetCridEventInfo(&series_cdb_requestItem);
#endif
                    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionPeriodicSearch", "series_id %d",requestItem.crid_id));
                }
            }
        }
#endif
#ifndef XPUSH_USED
      /* All Series Events in current slice are found. Now for project dont have push feature increase the day index here to
         run the next slice for next day */
     f_bg_search_state.last_searched_dayindex++;
#else
      /* All Series Events in current slice are found. Now set the Push Flag True to run push search in next slice for the same day*/
     f_bg_search_state.is_in_push_search = XTRUE;
#endif
    }/* End if(f_bg_search_state.is_in_push_search == XFALSE) */
#ifdef XPUSH_USED
    else
    {
        /* f_pushcrid_store is of size MAX_PUSHCRIDS . Hence limiting the search result to same value*/
         push_cdb_requestItem.total_result = MAX_PUSHCRIDS;
         push_cdb_requestItem.day_index = f_bg_search_state.last_searched_dayindex;
#ifdef FEATURE_PPVR_SUPPORT
         push_cdb_requestItem.DoPushCridCheck = SearchEventForMatches;
         DBP_PeriodicSearchSchGetPushCridEventInfo(&push_cdb_requestItem);
#else
         push_cdb_requestItem.DoPushCridCheck = CheckPushCrid;
         CDB_CCI_SchGetPushCridEventInfo(&push_cdb_requestItem);
#endif
         /* Push search for current slice is completed . Hence mark it FALSE ,
            so in next slice Series event match will be pick up first*/
         f_bg_search_state.is_in_push_search = XFALSE;
         /*All booked series and push event match found and store . Now increment the day index to run the
            search for next day in next slice */
         f_bg_search_state.last_searched_dayindex++;
    }
#endif

    /* Set the timer for next slice*/
    f_bg_search_state.ticks_to_next_search = f_bg_search_slice_interval;
    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DoEnhanceDBSearchSlice", "set next BG slice for day %d",
        f_bg_search_state.last_searched_dayindex));

    return status;
}
#endif /*#ifndef ENHANCED_DB_CRID_SEARCH*/

/******************************************************************************
 *
 * Function Name : CrsActionRemoveSearch
 *
 * Description: This function removes all references to the supplied search
 *              from the matching events store
 *
 * Arguments  : search_id      ID of search to remove
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
PUBFUNC STATUS CrsActionRemoveSearch (CR_SEARCH_ID search_id)
{

    /* Remove all matching events in the store which refer to this search */
    return CrRemoveAllMatchingEvents(search_id);
}

/******************************************************************************
 *
 * Function Name : CrsNotify_EIT_SC_Subtable_Complete
 *
 * Description: This function is called when a EIT-SC update is received
 *
 * Arguments  : None
 *
 * Modifies   : None
 *
 * Returns    : None
 *
 *
 *****************************************************************************/
PUBFUNC void CrsNotify_EIT_SC_Subtable_Complete(void)
{
    /*Start Immediate Search only if the Cris Store is not empty*/
    if((CridSRSsize() > 0) && (XTRUE == bfirst_bg_search_done))
    {
         CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsNotify_EIT_SC_Subtable_Complete", "  "));
          /*Start Immediate search*/
         CrsDoImmediateSearch(INVALID_SEARCH_TAG, THIS_TASK);
    }
}


/******************************************************************************
 *
 * Function Name : CheckPushCrid
 *
 * Description:
 * Arguments  :
 * Modifies   :
 * Returns    :
 *
 *****************************************************************************/
#ifdef XPUSH_USED
STATUS CheckPushCrid(UBYTE *extended_info,CR_EVENT_DATA event_data,USHORT length )
{
    USHORT bytes_processed = 0, temp_bytes_processed;
    UBYTE content_tag;
    UBYTE no_push_ids=0;
    ULONG push_id=0;
    USHORT push_exp_date={0};
    CR_PUSH_EVENT_DATA push_event_data={0};
    STATUS status = NOT_OK;
    USHORT temp_last_tx_time = 0;
    USHORT temp_exp_time = 0;


    push_event_data.duration=event_data.duration;
    push_event_data.event_id=event_data.event_id;
    push_event_data.service_id=event_data.service_id;
    push_event_data.transport_stream_id=event_data.transport_stream_id;
    push_event_data.original_network_id=event_data.original_network_id;
    push_event_data.push_id=0;
    push_event_data.exp_time.time=0;
    push_event_data.start_time=event_data.start_time;
    push_event_data.ucrid=event_data.ucrid;

    content_tag = extended_info[bytes_processed];
    bytes_processed += 1;
    if(content_tag & UPID_MASK)
    {
        bytes_processed += BYTES_UPID_DATA;
    }
    if(content_tag & SERIES_MASK)
    {
        bytes_processed += BYTES_SERIES_DATA;
    }
    if(content_tag & PUSH_MASK)
    {
        no_push_ids = extended_info[bytes_processed];
        bytes_processed+=1;

        /* before processing PUSH data check BDL is there or not if it is present
         * then get the BDL info and give it to PUSH mathches */

        temp_bytes_processed = bytes_processed + (no_push_ids * MIN_BYTES_PUSH_DATA);

        if(content_tag & PULL_MASK)
        {
            temp_bytes_processed = temp_bytes_processed + (MIN_BYTES_PULL_DATA * (UBYTE)extended_info[temp_bytes_processed]);
            temp_bytes_processed += 1; /* no of pulls */
        }

        if (content_tag & REPEAT_INFO_MASK)
        {
            temp_bytes_processed = temp_bytes_processed + (MAX_REPEAT_INFO_LENGTH * (UBYTE)extended_info[temp_bytes_processed]);
            temp_bytes_processed += 1; /* no of repeats */
        }

        if (content_tag & EXTENDED_INFO_MASK)
        {
            temp_bytes_processed += 2; /* For Extended info 2 bytes are used */
        }

        if (content_tag & BDL_INFO_MASK)
        {
            event_data.is_bdl = TRUE;

#ifdef SKEVT_B_SCHEDULE
            BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CheckPushCrid", "BDL Data %X %X %X %X %X %X %X %X %X %X %X %X %X %X %X",
#else
            BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CheckPushCrid", "BDL Data %X %X %X %X %X %X %X %X %X %X %X %X %X",
#endif            
                            extended_info[ temp_bytes_processed ],
                            extended_info[ temp_bytes_processed+1 ],
                            extended_info[ temp_bytes_processed+2 ],
                            extended_info[ temp_bytes_processed+3 ],
                            extended_info[ temp_bytes_processed+4 ],
                            extended_info[ temp_bytes_processed+5 ],
                            extended_info[ temp_bytes_processed+6 ],
                            extended_info[ temp_bytes_processed+7 ],
                            extended_info[ temp_bytes_processed+8 ],
                            extended_info[ temp_bytes_processed+9 ],
                            extended_info[ temp_bytes_processed+10 ],
                            extended_info[ temp_bytes_processed+11 ],
#ifdef SKEVT_B_SCHEDULE                            
                            extended_info[ temp_bytes_processed+12 ],
                            extended_info[ temp_bytes_processed+13 ],
                            extended_info[ temp_bytes_processed+14 ]));
#else
                            extended_info[ temp_bytes_processed+12 ]));
#endif

            event_data.bdl_ce_position_in_te = 0;                     /* always assign 0 as there is no bdl_ce_position_in_te info available in BDL desc */

            GetUshortFromTwoUbytes(extended_info[temp_bytes_processed],extended_info[temp_bytes_processed+1],
                                                                &temp_last_tx_time);
            event_data.bdl_content_last_transmission_time = ConvertExpiryDateToXTime(temp_last_tx_time);

            temp_bytes_processed +=2;

            GetUlongFromFourUbytes(extended_info[temp_bytes_processed],extended_info[temp_bytes_processed+1],
                               extended_info[temp_bytes_processed+2],extended_info[temp_bytes_processed+3], &event_data.bdl_content_size_msword);

            GetUlongFromFourUbytes(extended_info[temp_bytes_processed+4],extended_info[temp_bytes_processed+5],
                               extended_info[temp_bytes_processed+6],extended_info[temp_bytes_processed+7], &event_data.bdl_content_size_lsword);

            temp_bytes_processed +=8;
            temp_bytes_processed +=1; /* skipping the byte for Asset type */


            GetUshortFromTwoUbytes(extended_info[temp_bytes_processed],extended_info[temp_bytes_processed+1],
                                                                &temp_exp_time);

            event_data.bdl_asset_exp_time = ConvertExpiryDateToXTime(temp_exp_time);


            BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckPushCrid", "BDL Found EV:%d,SR:%d,TS:%d ce pos in te %d ltt %x ce size msw %u ce size lsw %u asset exp time %x",
                                                      push_event_data.event_id,
                                                      push_event_data.service_id,
                                                      push_event_data.transport_stream_id,
                                                      event_data.bdl_ce_position_in_te,
                                                      event_data.bdl_content_last_transmission_time,
                                                      event_data.bdl_content_size_msword,
                                                      event_data.bdl_content_size_lsword,
                                                      event_data.bdl_asset_exp_time));
        }

        while(no_push_ids>0 )
        {
            no_push_ids-=1;
            GetUshortFromTwoUbytes(extended_info[bytes_processed], extended_info[bytes_processed+1],&push_exp_date);
            GetUlongFromFourUbytes(extended_info[bytes_processed+2],extended_info[bytes_processed+3],
                                    extended_info[bytes_processed+4],extended_info[bytes_processed+5],&push_id);
            bytes_processed+= MIN_BYTES_PUSH_DATA;
            push_event_data.push_id=push_id;
            push_event_data.exp_time.time=ConvertExpiryDateToXTime(push_exp_date);
            PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckPushCrid", "PushCrid found ID:%d,EV:%d,SR:%d,TS:%d",push_event_data.push_id,
                                            push_event_data.event_id,
                                            push_event_data.service_id,
                                            push_event_data.transport_stream_id));
            CheckForPushCrid(push_event_data,CR_P_CRID);
            event_data.push_id=push_event_data.push_id;

            /* assign xpush expiry date */
            event_data.exp_time = push_event_data.exp_time;
            SearchEventForMatches(event_data,CR_P_CRID);
        }
        status = OK;
    }
    if(content_tag & PULL_MASK)
    {
        /*Not supported*/
    }

    return status;
}
#endif


#if (defined(XPUSH_USED) && defined(IP_CMDC_SI_CLIENT)) && !defined (ENABLE_EMD_SUPPORT)
/******************************************************************************
 *
 *  Function Name : CheckPushCridInCalEventData
 *
 *  Description   :Check if a valid Push Crid is available
 *
 *  Params        :
 *  Changes       : none
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/
 /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
STATUS CheckPushCridInCalEventData(CAL_CR_EVENT_DATA *cal_event_data)
{
    STATUS status = NOT_OK;
	CR_EVENT_DATA event_data = {0};
	CR_PUSH_EVENT_DATA push_event_data= {0};

	if( cal_event_data->push_id != 0 )
	{
		CopyCALEventToPushEvent(&push_event_data,cal_event_data);
		CheckForPushCrid(push_event_data,CR_P_CRID);
		CopyCALEventToCRSEvent(&event_data,cal_event_data);
		event_data.exp_time = cal_event_data->push_exp_time;
        SearchEventForMatches(event_data,CR_P_CRID);
		status = OK;
	}
    return status;
}

/******************************************************************************
 *
 *  Function Name : CopyCALEventToPushEvent
 *
 *  Description   :Copies CAL Event Info to Push event Info
 *
 *  Params        :
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
 /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
void CopyCALEventToPushEvent(CR_PUSH_EVENT_DATA *push_event_data, CAL_CR_EVENT_DATA *cal_event_data)
{
    push_event_data->duration = cal_event_data->duration;
    push_event_data->event_id=cal_event_data->event_id;
    push_event_data->service_id=cal_event_data->service_id;
    push_event_data->transport_stream_id=cal_event_data->transport_stream_id;
    push_event_data->original_network_id=cal_event_data->original_network_id;
    push_event_data->push_id=cal_event_data->push_id;
    push_event_data->exp_time.time=cal_event_data->push_exp_time.time;
    push_event_data->start_time=cal_event_data->start_time;
    push_event_data->ucrid=cal_event_data->ucrid;

}
#endif


#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
/******************************************************************************
 *
 *  Function Name : CopyCALEventToCRSEvent
 *
 *  Description   :Copies data from CAL Event Strurcture to CR Event Structure
 *
 *  Params        :
 *  Changes       : none
 *  Returns       : none
 *
******************************************************************************/
 /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
void CopyCALEventToCRSEvent(CR_EVENT_DATA *event_data, CAL_CR_EVENT_DATA *cal_event_data)
{
    event_data->series_id = cal_event_data->series_id;
    event_data->push_id = cal_event_data->push_id;
    event_data->event_id = cal_event_data->event_id;
    event_data->service_id=cal_event_data->service_id;
    event_data->transport_stream_id=cal_event_data->transport_stream_id;
    event_data->original_network_id=cal_event_data->original_network_id;
    event_data->duration = cal_event_data->duration ;
    event_data->start_time.time = cal_event_data->start_time.time;
    event_data->ucrid = cal_event_data->ucrid;
    event_data->upid_exp_time.time =cal_event_data->upid_exp_time.time;
    event_data->upid_exp_time.milli = 0;
    event_data->start_time.milli = 0;
    event_data->exp_time.milli = 0;
}


/******************************************************************************
 *
 * Function Name : SearchEventsInServiceInCAL
 *
 * Description: This searches all programs in the supplied service for events
 *              which match any of the  current search strings. Any new matching
 *              events are reported as they are found by a lower level routine.
 *
 * Arguments  : this_service        service to search
 *              event_start_time    time to start searching at
 *              event_end_time      time to stop searching at
 *
 * Modifies   : None
 *
 * Returns    : None
 *
 *
 *****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
void SearchEventsInServiceInCAL (const SERVICE_REF  this_service,
                                                                    const ULONG  event_start_time,
                                                                    const ULONG  event_end_time)
{
    CR_EVENT_DATA event_data = {0};
    CAL_CR_EVENT_DATA cal_event_data = {0};
    BOOLEAN b_event_found = FALSE;
    STATUS push_status=NOT_OK;
    ULONG event_indx=0;

    cal_event_data.service_id = this_service.service_id;
    cal_event_data.transport_stream_id = this_service.transport_stream_id;
    cal_event_data.original_network_id = this_service.original_network_id;

    /* ULive01720658: [Astro]Avoiding Duplicate events */
    /* Find the info for the first event in the service which starts at or after event_start_time*/
    if(OK == CAL_Get_Event_Info(&cal_event_data, event_start_time, &event_indx))
    {
        b_event_found = TRUE;
    }

    /* Loop through all programs on this service, from event_start_time to
        event_end_time */

    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SearchEventsInServiceinCAL", "Service Ref service id [%d] TS  id [%d] Net Id [%d] ",
        this_service.service_id,
        this_service.transport_stream_id,
        this_service.original_network_id));

    while((b_event_found) && (cal_event_data.start_time.time <= event_end_time))
    {
        cal_event_data.is_bdl = FALSE;

#ifdef XPUSH_USED
        push_status=CheckPushCridInCalEventData(&cal_event_data);
#endif

        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SearchEventsInServiceinCAL", "%d - event_id:%d - ucrid:%d",
            event_data.start_time.time,
            event_data.event_id,
            event_data.ucrid));

        if(push_status == NOT_OK)
        {
            CopyCALEventToCRSEvent(&event_data, &cal_event_data);
            event_data.exp_time = cal_event_data.series_exp_time;
            SearchEventForMatches (event_data,CR_S_CRID);
        }

        /*Get next event info on this service*/
        b_event_found = FALSE;
        if (OK == CAL_Get_Event_Info(&cal_event_data, event_start_time, &event_indx))
        {
            b_event_found = TRUE;
        }
    }

}
#endif

/******************************************************************************
 *
 * Function Name : SearchEventForMatches
 *
 * Description: This searches the supplied program for events which match any of
 *              the  current searches, and which are within the supplied start
 *              and end times. Any new matching events are reported as they are
 *              found by a lower level routine.
 *
 * Arguments  : event_data - event info to be searched
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
PRVFUNC STATUS SearchEventForMatches(CR_EVENT_DATA event_data,CR_SEARCH_TYPE search_type)
{
    return SearchSRSForCrId(event_data, search_type);
}

/******************************************************************************
 *
 * Function Name : SearchSRSForCrId
 *
 * Description: This searches the Search Requests Store for the supplied event info
 *                   and arranges to report any new matches it finds.
 *
 * Arguments  : event_data         event info to be searched
 *                     search_type
 *                     match_ptr           pointer to boolean indicating whether one
 *                                              or more matches were found. Note that this is set
 *                                              to indicate any match, not just a previously
 *                                              unreported one.
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
PRVFUNC STATUS SearchSRSForCrId(CR_EVENT_DATA event_data, CR_SEARCH_TYPE   search_type)
{
    SRS_REQUEST_ITEM        search_data;            /* Information about this search */
    CR_EVENT_DATA             temp_event_data;             /* Information about program event */
    CR_STORE_UPDATE_TYPE    match_store_action;     /* Action taken wrt match store */
    BOOLEAN                 this_match = FALSE;     /* Does current comparison yield a match? */
    XULONG temp_crid = INVALID_CRID;

    /* Start search data retrieval, for this type of search */
    CridSRSbegin (search_type);

    /* Get first search item from search requests store*/
    if (OK == CridSRSgetNext(&search_data))
    {
        while ((search_data.crid_id != INVALID_CRID)
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
            || ((CR_CSER_CRID == search_type) && (search_data.duration != 0))
#endif
            )
        {
            if(search_type==CR_S_CRID)
            {
                temp_crid = event_data.series_id;
            }
            else if (search_type==CR_P_CRID)
            {
                temp_crid = event_data.push_id;
            }
            if (temp_crid == search_data.crid_id)
            {
                this_match = TRUE;
            }

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
            /* avoid booking prime time event (CR_CSER_CRID) duration less than or equal to 2 minute */
            if((CR_CSER_CRID == search_type) && ((2*SECONDS_FOR_MINUTE) >= event_data.duration))
            {
                this_match = FALSE;/* just skip PT event less than or equal to 2min duration */
                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SearchSRSForCrId", "duration: %d seconds event_id: %d not booked",
                                                            event_data.duration,
                                                            event_data.event_id));
            }
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */

            if (TRUE == this_match)
            {
               temp_event_data.event_id = event_data.event_id;
               temp_event_data.service_id = event_data.service_id;
               temp_event_data.ucrid= event_data.ucrid;
               temp_event_data.original_network_id= event_data.original_network_id;
               temp_event_data.start_time.time = event_data.start_time.time;
               temp_event_data.start_time.milli = 0;
               temp_event_data.duration = event_data.duration;
               temp_event_data.transport_stream_id = event_data.transport_stream_id;
               temp_event_data.upid_exp_time.time = event_data.upid_exp_time.time;
               temp_event_data.upid_exp_time.milli = 0;

               temp_event_data.exp_time.time = event_data.exp_time.time;
               temp_event_data.exp_time.milli = 0;

               /* Copy BDL Data */
               temp_event_data.is_bdl = event_data.is_bdl;
               temp_event_data.bdl_ce_position_in_te = event_data.bdl_ce_position_in_te;
               temp_event_data.bdl_content_size_msword = event_data.bdl_content_size_msword;
               temp_event_data.bdl_content_size_lsword = event_data.bdl_content_size_lsword;
               temp_event_data.bdl_content_last_transmission_time = event_data.bdl_content_last_transmission_time;
               temp_event_data.bdl_asset_exp_time = event_data.bdl_asset_exp_time;

               /* Try to add to matching events store */
               if (OK != CrAddMatchingEvent(&temp_event_data,
                                              search_data.searchId,
                                               &match_store_action))
               {
                   /* Make sure action is something sensible if there were problems */
                   match_store_action = CR_NOT_OK;
               }

               if ((CR_NEW_ITEM == match_store_action) ||
                    (CR_CHANGED_ITEM == match_store_action))
               {

                /* New event added to store, so add it to the list of events
                       to pass to the interface task at the end of this slice */
                       AddNewMatchToList(search_data.searchId, temp_event_data,
                                        &f_first_match_in_list_tag, &f_last_match_in_list_tag);
               }
               this_match = FALSE;
            }

            /* Next item in search requests store, drop out if error, or at end */
            if (OK != CridSRSgetNext(&search_data))
            {
                search_data.crid_id = INVALID_CRID;
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
                search_data.duration = 0;
#endif
            }
        }
    }

    /* Always return OK, as there's nothing much we can do otherwise */
    return OK;
}

/******************************************************************************
 *
 * Function Name : CheckForPushCrid
 *
 * Description: This checks if the supplied name label string is a Push CRID,
 *              and arranges to report any new push CRIDs it finds.
 *
 * Arguments  : gdb_handle          handle for APG database accesses
 *              channel_handle      handle for current channel
 *              start_time          start_time of current program
 *              duration            duration of current program
 *              name_label_string   name label string.
 *              name_label_string_lcase  lower case version of name label string.
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
 #ifdef XPUSH_USED
void CheckForPushCrid(CR_PUSH_EVENT_DATA event_data, CR_SEARCH_TYPE   search_type)
{
    CR_STORE_UPDATE_TYPE    pushcrid_store_action;     /* Action taken wrt pushcrid store */
    BOOLEAN push_registerd = FALSE;
    /* Is this a Push CRID? */
    if (event_data.push_id !=INVALID_PUSH_ID)
    {

        /* Now try to add it to Push CRIDs store */
        if (OK != CrAddPushCrid(event_data,
                                &pushcrid_store_action))
        {
            /* Make sure action is something sensible if there were problems */
            pushcrid_store_action = CR_NOT_OK;
        }

        push_registerd = CheckIfPushCridRegistered(event_data.push_id);

        if ((CR_NEW_ITEM == pushcrid_store_action) ||
            (CR_CHANGED_ITEM == pushcrid_store_action)||
            (FALSE == push_registerd))
        {
            /* New Push CRID added to store, so add it to the list of Push
               CRID to pass to the interface task at the end of this slice */
            PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckForPushCrid", "PUSH CRID to be posted APP:%d",event_data.push_id));
            AddNewPushCridToList(event_data,
                                 &f_first_pushcrid_in_list_tag,
                                 &f_last_pushcrid_in_list_tag);
         }
    }
}
#endif
/******************************************************************************
 *
 * Function Name : AddNewMatchToList
 *
 * Description: This function adds the new match to the linked list of matches
 *              to be reported to the Interface task. Note that it allocates
 *              CMM memory for the list item. The interface task is
 *              responsible for freeing this memory when it has finished with it.
 *
 * Arguments  : search_id           Id of search that has been matched
 *                     event_data          Event data which defines match
 *                     first_match_tag_ptr pointer to memory tag of first list item
 *                     last_match_tag_ptr  pointer to memory tag of last list item
 *
 * Modifies   : first_match_tag_ptr (possibly) and last_match_tag_ptr
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
PRVFUNC STATUS AddNewMatchToList(CR_SEARCH_ID         search_id,
                                                                    CR_EVENT_DATA    event_data,
                                                                    MEMORY_TAG *      first_match_tag_ptr,
                                                                    MEMORY_TAG *      last_match_tag_ptr)
{
    MEMORY_TAG                      matched_item_tag  = NULL;/* CMM memory tag for matched item
                                                                                          list entry */
    CR_MATCHED_EVENT_LIST_ITEM *    temp_matched_item_ptr; /* Another pointer to matched item
                                                                                                     list entry */
    STATUS                status = NOT_OK;        /* Status */

    /* Try to allocate some memory for the list item */
    if (OK == CMIMemoryRequest(&matched_item_tag, 0,
                                                     sizeof (CR_MATCHED_EVENT_LIST_ITEM)))
    {
        /* Try to lock temporary pointer onto the memory allocated for list entry */
        if (OK == CMIMemoryLock(matched_item_tag, (void**)&temp_matched_item_ptr))
        {
            /* Start copying the matched event data to the allocated memory */
            temp_matched_item_ptr->matchedEvent.searchId = search_id;
            temp_matched_item_ptr->matchedEvent.eventData = event_data;

            /* Next item in list is null */
            temp_matched_item_ptr->nextMatchedEvent = NULL;

            /* Release temporary pointer to matched item list entry memory */
            (void)CMIMemoryUnlock(matched_item_tag);

            /* Now add new list item to appropriate point in list */
            if (NULL == *first_match_tag_ptr)
            {
                /* This item is at the start of the list */
                *first_match_tag_ptr = matched_item_tag;

                /* Update last match pointer to point at this record too */
                *last_match_tag_ptr = matched_item_tag;

                status = OK;
            }
            else
            {
                   /* Need to add to end of list. Try to lock temporary pointer onto
                   current last entry in list */
                  if (OK == CMIMemoryLock(*last_match_tag_ptr,(void**)&temp_matched_item_ptr))
                  {
                      /* Forward link from the previous end of list to the new list item */
                      temp_matched_item_ptr->nextMatchedEvent = matched_item_tag;

                      /* Release temporary pointer to list entry memory */
                      (void)CMIMemoryUnlock(*last_match_tag_ptr);

                      /* Update last match pointer to point at this record */
                      *last_match_tag_ptr = matched_item_tag;

                      status = OK;

                  }/* End if (able to lock onto memory for last_match_tag) */

            }/* End if (is this first item in linked list?) */

        }/* End if (able to lock onto memory for matched item) */

    }/* End if (able to allocate memory for matched item) */

    /* If we didn't succeed for any reason, free any memory that
       was successfully allocated, to avoid memory leaks */
    if (OK != status)
    {
        if (NULL != matched_item_tag)
        {
             CMIMemoryRelease(&matched_item_tag);
        }
    }

    return status;
}


/******************************************************************************
 *
 * Function Name : ReportNewMatches
 *
 * Description: This function reports the new matches to the Interface task.
 *
 * Arguments  : match_list_tag_ptr  Memory tag which contains the first match
 *                                  in the list
 *
 * Modifies   : Data referenced by match_list_tag_ptr is set to NULL if matches
 *              are reported successfully.
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
PRVFUNC STATUS ReportNewMatches(MEMORY_TAG * match_list_tag_ptr)
{

   CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReportNewMatches", "  "));

    if (NULL != *match_list_tag_ptr)
    {
        /* Tell interface task about these events */
        if (OK == CriMatchingEvent(*match_list_tag_ptr, CRS_TASK))
        {
            /* Matching events list passed successfully to interface task. The
               interface task is responsible for freeing the memory for each match
               in the list when it has processed it. We just need to clear our
               pointer to the start of the list */
            *match_list_tag_ptr = NULL;
        }
        else
        {
            /* We have tried several times to post an event to the interface task
               and failed. This probably means the interface task's event queue is full.
               We must back off now as a deadly embrace may result otherwise (the interface
               task could be trying repeatedly to post to us, and failing because our
               event queue could be full too. If we carry on trying neither task will
               ever succeed in posting). Retain the list of matches and we will
               try to post them again at the end of the next search slice */
        }
    }

    /* Always return OK, as there's nothing much we can do otherwise */
    return OK;
}

#ifdef XPUSH_USED
/******************************************************************************
 *
 * Function Name : AddNewPushCridToList
 *
 * Description: This function adds the new Push CRID to the linked list of
 *              Push CRIDs to be reported to the Interface task. Note that
 *              it allocates CMM memory, some for the list item and
 *              some to pass the pushcrid string to the interface task.
 *              The interface task is responsible for freeing this memory
 *              when it has finished with it.
 *
 * Arguments  : pushcrid_string        pushcrid string
 *              first_pushcrid_tag_ptr pointer to memory tag of first list item
 *              last_pushcrid_tag_ptr  pointer to memory tag of last list item
 *
 * Modifies   : Data referenced by first_pushcrid_tag_ptr (possibly) and
 *              last_pushcrid_tag_ptr
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
PRVFUNC STATUS AddNewPushCridToList(CR_PUSH_EVENT_DATA event_data,
                                    MEMORY_TAG *      first_pushcrid_tag_ptr,
                                    MEMORY_TAG *      last_pushcrid_tag_ptr)
{

    MEMORY_TAG                      pushcrid_list_item_tag = NULL;
                                                           /* CMM memory tag for pushcrid list entry */
    CR_PUSHCRID_LIST_ITEM *         temp_pushcrid_list_item_ptr; /* Another pointer to pushcrid
                                                                    list entry */

       STATUS                status = NOT_OK;        /* Status */

     /* Try to allocate some memory for the list item */
    if (OK == CMIMemoryRequest(&pushcrid_list_item_tag, 0,
                               sizeof (CR_PUSHCRID_LIST_ITEM)))
    {
        /* Try to lock temporary pointer onto the memory allocated for list entry */
        if (OK == CMIMemoryLock(pushcrid_list_item_tag, (void**)&temp_pushcrid_list_item_ptr))
        {

                    /* Store pushcrid  in pushcrid list item */
                    temp_pushcrid_list_item_ptr->pushCridData.push_event_data=event_data;


                    /* Next item in list is null */
                    temp_pushcrid_list_item_ptr->nextPushCrid = NULL;

                     /* Release temporary pointer to pushcrid list entry memory */
                    (void)CMIMemoryUnlock(pushcrid_list_item_tag);

                    /* Add to appropriate point in list */
                    if (NULL == *first_pushcrid_tag_ptr)
                    {
                        /* This item is at the start of the list */
                        *first_pushcrid_tag_ptr = pushcrid_list_item_tag;

                         /* Update last match pointer to point at this record too */
                        *last_pushcrid_tag_ptr = pushcrid_list_item_tag;

                        /* We have succeeded! */
                        status = OK;
                    }
                    else
                    {
                        /* Add to end of list. Try to lock temporary pointer
                           onto current last entry in list */
                        if (OK == CMIMemoryLock(*last_pushcrid_tag_ptr,
                                                (void**)&temp_pushcrid_list_item_ptr))
                        {
                            /* Forward link from the previous end of list to the new list item */
                            temp_pushcrid_list_item_ptr->nextPushCrid = pushcrid_list_item_tag;

                            /* Release temporary pointer to list entry memory */
                            (void)CMIMemoryUnlock(*last_pushcrid_tag_ptr);

                            /* Update last pushcrid list item pointer to point
                               at this record */
                            *last_pushcrid_tag_ptr = pushcrid_list_item_tag;

                            /* We have succeeded! */
                            status = OK;
                        } /* End if (able to lock onto memory for last_pushcrid_tag) */

                    } /* End if (is this first item in linked list?) */


        } /* End if (able to lock onto memory for pushcrid list item) */

    } /* End if (able to allocate memory for pushcrid list item) */

    /* If we didn't succeed for any reason, free any memory that
       was successfully allocated, to avoid memory leaks */
    if (OK != status)
    {
        if (NULL != pushcrid_list_item_tag)
        {
            CMIMemoryRelease(&pushcrid_list_item_tag);
        }
    }

    return status;
}

/******************************************************************************
 *
 * Function Name : ReportNewPushCrids
 *
 * Description: This function reports the new pushcrids to the Interface task.
 *
 * Arguments  : pushcrid_list_tag_ptr  Memory tag which contains the first
 *                                     push CRID in the list
 *
 * Modifies   : Data referenced by pushcrid_list_tag_ptr is set to NULL if matches
 *              are reported successfully.
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
PRVFUNC STATUS ReportNewPushCrids(MEMORY_TAG * pushcrid_list_tag_ptr)
{
    /* Optional debug output */

    if (NULL != *pushcrid_list_tag_ptr)
    {
        /* Tell interface task about these events */
        if (OK == CriPushCRID(*pushcrid_list_tag_ptr, CRS_TASK))
        {
            /* Matching events list passed successfully to interface task. The
               interface task is responsible for freeing the memory for each match
               in the list when it has processed it. We just need to clear our
               pointer to the start of the list */
            *pushcrid_list_tag_ptr = NULL;
        }
        else
        {
            /* We have tried several times to post an event to the interface task
               and failed. This probably means the interface task's event queue is full.
               We must back off now as a deadly embrace may result otherwise (the interface
               task could be trying repeatedly to post to us, and failing because our
               event queue could be full too. If we carry on trying neither task will
               ever succeed in posting). Retain the list of matches and we will
               try to post them again at the end of the next search slice */
            /* Optional debug output */

        }
    }

    /* Always return OK, as there's nothing much we can do otherwise */
    return OK;
}
#endif /*#ifdef XPUSH_USED*/
/******************************************************************************
 *
 * Function Name : GetTicksForNextTimeout
 *
 * Description: This function inspects the current search state data, determines
 *              the closest next_search_time and converts it to RTC ticks
 *
 * Arguments  : None.
 *
 * Modifies   : none
 *
 * Returns    : time to next RTC delay timer timeout in rtc ticks
 *
 *
 *****************************************************************************/
PRVFUNC ULONG GetTicksForNextTimeout (void)
{
    ULONG  soonest_timeout_ticks;       /* closest time, as we look for it */

    /* initialise to something way out */
    soonest_timeout_ticks = 10 * f_bg_search_cycle_time * TIMER_TICKS_PER_SEC;

    /* Now look for search/search slice which is soonest from now ... */
    /* Only interested in immediate searches if we are actually in one at present */
    if ((XTRUE == f_immediate_search_state.in_search_cycle) &&
        (f_immediate_search_state.ticks_to_next_search < soonest_timeout_ticks))
    {
        soonest_timeout_ticks = f_immediate_search_state.ticks_to_next_search;
    }

    if (f_bg_search_state.ticks_to_next_search < soonest_timeout_ticks)
    {
        soonest_timeout_ticks = f_bg_search_state.ticks_to_next_search;
    }

    /* The value we have just derived should never be zero, but in case it is,
       set it to something safe */
    if (0 == soonest_timeout_ticks)
    {
        soonest_timeout_ticks = 1;
    }

    return soonest_timeout_ticks;
}

/******************************************************************************
 *
 * Function Name : DecrementTickCount
 *
 * Description: This function decrements the ticks_to_next_search field for all
 *              pending search cycles/slices by the specified number of RTC
 *              delay timer ticks that have just elapsed. If this would make the
 *              ticks_to_next_search value negative, it is set to 0 instead
 *              (ticks_to_next_search is unsigned)
 *
 * Arguments  : tick_count          number of ticks to decrement
 *
 * Modifies   : ticks_to_next_search field for immediate_search_state,
 *              quick_search_state and bg_search_state.
 *
 * Returns    : Nothing
 *
 *
 *****************************************************************************/
PRVFUNC void DecrementTickCount (ULONG tick_count)
{
    /* Only decrement counts if they're not already zero */

    if ((0 != f_immediate_search_state.ticks_to_next_search) &&
        (f_immediate_search_state.ticks_to_next_search >= tick_count))
    {
        f_immediate_search_state.ticks_to_next_search =
                f_immediate_search_state.ticks_to_next_search - tick_count;
    }
    else
    {
        f_immediate_search_state.ticks_to_next_search = 0;
    }

    if ((0 != f_bg_search_state.ticks_to_next_search) &&
        (f_bg_search_state.ticks_to_next_search >= tick_count))
    {
        f_bg_search_state.ticks_to_next_search =
                f_bg_search_state.ticks_to_next_search - tick_count;
    }
}


/******************************************************************************
 *
 * Function Name : GetTicksToCycleStart
 *
 * Description: This function calculates the number of RTC delay timer ticks until
 *              between now and the scheduled next cycle start time. If the
 *              current cycle has overrun and the next cycle is due to start
 *              this routine returns 1, so the next cycle can start on the next tick.
 *
 * Arguments  : next_cycle_start          Time the next cycle is due to start
 *              now                       Current time
 *
 * Modifies   : none
 *
 * Returns    : number of RTC delay timer ticks to next cycle start
 *
 *
 *****************************************************************************/
PRVFUNC ULONG GetTicksToCycleStart (const TIME_STAMP next_cycle_start,
                                    const TIME_STAMP now)
{
    if (next_cycle_start > now)
    {
        return (next_cycle_start - now) * TIMER_TICKS_PER_SEC;
    }
    else
    {
        /* A cycle has overrun, so output some diagnostics and return something safe */
        return 1;
    }
}

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE

PRVFUNC STATUS CRS_MAIN_INTL_CheckCSERCrids(CR_EVENT_DATA event_data,BOOLEAN *IsPrimeEvent)
{
    SRS_REQUEST_ITEM        search_data;            /* Information about this search */
    CR_EVENT_DATA           temp_event_data;             /* Information about program event */
    CR_STORE_UPDATE_TYPE    crcird_store_action;     /* Action taken wrt match store */
    BOOLEAN                 this_match = FALSE;     /* Does current comparison yield a match? */

    *IsPrimeEvent = FALSE;

    /* Start search data retrieval, for this type of search */
    CridSRSbegin (CR_CSER_CRID);

    /* Get first search item from search requests store*/
    if (OK == CridSRSgetNext(&search_data))
    {
        while(search_data.duration != 0)
        {
				this_match = CRS_MAIN_INTL_IsCSEREvent (&search_data, event_data);

            if (TRUE == this_match)
            {
            		*IsPrimeEvent = TRUE;

               temp_event_data.event_id = event_data.event_id;
               temp_event_data.service_id = event_data.service_id;
               temp_event_data.ucrid= event_data.ucrid;
               temp_event_data.original_network_id= event_data.original_network_id;
               temp_event_data.start_time.time = event_data.start_time.time;
               temp_event_data.start_time.milli = 0;
               temp_event_data.duration = event_data.duration;
               temp_event_data.transport_stream_id = event_data.transport_stream_id;
               temp_event_data.upid_exp_time.time = event_data.upid_exp_time.time;
               temp_event_data.upid_exp_time.milli = 0;

               temp_event_data.exp_time.time = event_data.exp_time.time;
               temp_event_data.exp_time.milli = 0;

               /* Try to add to matching events store */
                if (OK != CrAddMatchingEvent(&temp_event_data, search_data.searchId, &crcird_store_action))
               {
                   /* Make sure action is something sensible if there were problems */
                   crcird_store_action = CR_NOT_OK;
               }

                if ((CR_NEW_ITEM == crcird_store_action) || (CR_CHANGED_ITEM == crcird_store_action))
               {
                /* New event added to store, so add it to the list of events
                       to pass to the interface task at the end of this slice */
                       AddNewMatchToList(search_data.searchId, temp_event_data,
                                        &f_first_match_in_list_tag, &f_last_match_in_list_tag);
               }

               this_match = FALSE;
            }

            /* Next item in search requests store, drop out if error, or at end */
            if (OK != CridSRSgetNext(&search_data))
            {
                search_data.duration = 0;
            }
        }
    }

    /* Always return OK, as there's nothing much we can do otherwise */
    return OK;
}

#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
#if (defined(ENABLE_OOB_SUPPORT) || defined (IP_CMDC_SI_CLIENT)) && !defined (ENABLE_EMD_SUPPORT)

/********************************************************************************
 *
 *  Function Name : AddOOBEventToStoreAndList
 *
 *  Description   : This function acts as a wrapper to add OOB event belonging to
 *                  a specific group/series to Crid Store and to the linked list
 *                  of matches to be reported to the Interface task
 *
 *  Parameters    : CR_EVENT_DATA *event_data  - pointer to data of matching event
 *                  CR_SEARCH_ID search_tag    - search tag
 *
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 ********************************************************************************/

STATUS AddOOBEventToStoreAndList(CR_EVENT_DATA *event_data, CR_SEARCH_ID search_tag)
{
    CR_STORE_UPDATE_TYPE  match_store_action;     /* Action taken wrt match store */
    STATUS status = NOT_OK;

    /* Try to add to matching events store */
    if (OK != CrAddMatchingEvent(event_data,
                                 search_tag,
                                 &match_store_action))
    {

        /* Make sure action is something sensible if there were problems */
        match_store_action = CR_NOT_OK;
    }

    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddOOBEventToStoreAndList", "match_store_action %d ",match_store_action));

    if ((CR_NEW_ITEM == match_store_action) ||
      (CR_CHANGED_ITEM == match_store_action))
    {
        /* New event added to store, so add it to the list of events
             to pass to the interface task at the end of this slice */
        status = AddNewMatchToList(search_tag, *event_data,
                         &f_first_match_in_list_tag, &f_last_match_in_list_tag);
    }

    return status;
}

/********************************************************************************
 *
 *  Function Name : ReportOOBEventMatches
 *
 *  Description   : This function acts as a wrapper to report OOB events belonging
 *                  to specific group/series to Interface Task
 *
 *  Parameters    : None
 *
 *  Returns       : None
 ********************************************************************************/

void ReportOOBEventMatches(void)
{
   ReportNewMatches(&f_first_match_in_list_tag);
}

#endif


#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
PRVFUNC BOOLEAN  CRS_MAIN_INTL_IsCSEREvent(SRS_REQUEST_ITEM * srs_req_item, CR_EVENT_DATA event_data)
{
    NDS_TIME nds_time;
    BOOLEAN returnStatus = FALSE;
    ULONG cser_start_time = 0 ;
    ULONG cser_end_time = 0;
    ULONG event_end_time = 0 , PrimeStartGuardTime = 0 , PrimeWindowWithDuration = 0 ;
    ULONG PrimeStartTime = 0 ,PrimeWindowWithEndGuardTime = 0 ,PrimeWindowExtendsCurrentDay = FALSE;
    ULONG event_start_time = 0;

    /*Validate the service locator*/
    if((srs_req_item->service.service_id != event_data.service_id) ||
    (srs_req_item->service.transport_stream_id != event_data.transport_stream_id) ||
    (srs_req_item->service.original_network_id != event_data.original_network_id))
    {
        return FALSE;
    }

    /* Prime Window start Time */
    cser_start_time = srs_req_item->start_time;
    /* Prime Window End Time */
    cser_end_time = srs_req_item->start_time + srs_req_item->duration;

    /* convert Event Time to NDS time */
    ConvertTimeStampToNdsTime(event_data.start_time.time, &nds_time);

    /* Convert the event UTC time to local time - introduced as part of DST handling */
    APIConvertUtcTimeToLocalTime(&nds_time);

    event_start_time = nds_time.mutc;
    event_end_time = nds_time.mutc + event_data.duration;

    /* Check whether Prime time window starts on current day and extends to next day */
    /* If Prime Time start window + duration is > 24Hrs it means , window enters next day */
    if ( cser_end_time > SECONDS_FOR_24_HOURS)
    {
        PrimeStartGuardTime = cser_start_time - srs_req_item->start_guard_duration ;
        PrimeWindowWithDuration                =   cser_end_time - SECONDS_FOR_24_HOURS;
        PrimeStartTime = 0;
        PrimeWindowWithEndGuardTime = cser_end_time - SECONDS_FOR_24_HOURS + srs_req_item->end_guard_duration;
        PrimeWindowExtendsCurrentDay = TRUE;
    }/* Check whether Prime time window starts on previous day and extends to current day */
      /* If guard_duration is > than startTime , it means window starts from Previous day with guard Time */
    else if (  srs_req_item->start_guard_duration >  cser_start_time)
    {
        PrimeStartGuardTime = SECONDS_FOR_24_HOURS - ( srs_req_item->start_guard_duration -cser_start_time);
        PrimeWindowWithDuration                =   srs_req_item->start_time + srs_req_item->duration ;
        PrimeStartTime = cser_start_time;
        PrimeWindowWithEndGuardTime = cser_end_time + srs_req_item->end_guard_duration;
        PrimeWindowExtendsCurrentDay = TRUE;
    }
    else
    {
        PrimeStartGuardTime = cser_start_time - srs_req_item->start_guard_duration ;
        PrimeWindowWithDuration                =  srs_req_item->start_time + srs_req_item->duration ;
        PrimeStartTime =  cser_start_time;
        PrimeWindowWithEndGuardTime = cser_end_time + srs_req_item->end_guard_duration;
    }

    /* Prime Window including guardtime extends current day */
    if ( PrimeWindowExtendsCurrentDay)
    {
        /* Discard if events fall outside the start guard time and end guard time */
        if ( ( event_start_time < PrimeStartGuardTime) && ( event_start_time >= PrimeWindowWithDuration ) )
        {
            returnStatus = FALSE;
        }/* check if the event extends to start time and event is within the Window with Endguardtime for time < 0*/
        else if (( event_end_time >  PrimeStartGuardTime + srs_req_item->start_guard_duration ) &&
         ( event_end_time <= PrimeStartGuardTime + srs_req_item->start_guard_duration + srs_req_item->duration + srs_req_item->end_guard_duration))
        {
            returnStatus = TRUE;
        }/* check if the event extends to start time and event is within the Window with Endguardtime for time > 0*/
        else if (( event_end_time > PrimeStartTime) &&
          (event_end_time <= PrimeWindowWithEndGuardTime))
        {
            returnStatus = TRUE;
        }
    }
    else /* Prime Window including guardtime is completeley within current day */
    {
         /* Discard if events start outside the start guard time and Prime Window  , if Prime window ends  at 24Hrs or 0 */
        if (( PrimeWindowWithDuration == SECONDS_FOR_24_HOURS) &&
        ( ( event_start_time < PrimeStartGuardTime) && ( event_start_time >= 0 ) ))
        {
            returnStatus = FALSE;
        } /* Discard if events start outside the start guard time and Prime Window , if Prime window ends  < 24Hrs    */
        else if  ( ( PrimeWindowWithDuration != SECONDS_FOR_24_HOURS) &&
        ( event_start_time < PrimeStartGuardTime) || ( event_start_time >= PrimeWindowWithDuration ) )
        {
            returnStatus = FALSE;
        } /* Check if events endtime extends startTime ( This takes care of  event started in guard time to enter window)
                and event ends within the end guard time ( Here the use case where window do not end at 24(00) hrs is checked*/
        else if (( event_end_time > PrimeStartTime) &&
             (event_end_time <= PrimeWindowWithEndGuardTime))
        {
            returnStatus = TRUE;
        }/* Check if events starts at 00(Exactly end of Prime window falling at 00(24)) and ends within endguard time
                                Here window ends at 00 current day , but with guard time enters next day */
        else if  ( ( PrimeWindowWithDuration == SECONDS_FOR_24_HOURS) &&
              ( event_end_time <= (PrimeWindowWithEndGuardTime - SECONDS_FOR_24_HOURS))
           )
        {
            returnStatus = TRUE;
        }
    }
    return returnStatus;
}

#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */

#if (defined(FEATURE_PPVR_SUPPORT) && defined(XPUSH_USED) && defined(ENHANCED_DB_CRID_SEARCH))

/*
 * Function needs to be implemented once we support XPUSH.
 */

STATUS CDB_CCI_SchGetPushCridEventInfo(PUSH_CDB_REQUEST_ITEM *request_Item)
{
    STATUS status = NOT_OK;
    return status;
}
#endif



#endif /*#ifndef ENABLE_MHSI_SUPPORT*/
