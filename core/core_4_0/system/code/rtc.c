/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    XTV Core
*  Task/Module Name    :    SYSTEM: Real Time Clock
*  File Name           :    rtc.c
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.39  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:15:24  $
*
******************************************************************************/

/*lint -e10 -e19 -e612 -e49 -e508*/

/* ANSI includes */
#include <time.h>
#include <stdio.h>
#include <string.h>

/* General includes */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "device.h"
#include "hditype.h"
#include "hdisys.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"   /* event definitions */
#include "apiusrio.h"
#include "apirtc.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apicdb.h"
#include "apirtc.h"
#ifdef SW_WATCHDOG_SUPPORT
#include "sw_wdt.h"
#endif

/* Intermodule includes */
#include "coretask.h"
#include "xt_t048.h"
#include "rtc.h"
#include "ca_core.h"
#include "coredbg.h"
#include "sntpc.h"
#include "svmdiags.h"
#include "amsmgr.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"
#include "cdb.h"
#ifdef ENABLE_STACK_PROFILING
#include "assert.h"
#endif
#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
#include <unistd.h>
#include <stdint.h>
#include <fcntl.h>
#include <sys/mman.h>
#endif /* ENABLE_MULTI_PROCESS_FRAMEWORK */

#ifdef SYNC_SYSTEMTIME_WITH_RTC
#include "systemtime.h"
#endif

#ifdef ENABLE_AUTOMATIC_KEY_POSTING
#include "keyhandling.h"
#if defined (FEATURE_CMAF_2_0)
#include <syslog.h>
#endif /* FEATURE_CMAF_2_0 */
#endif
#ifdef FEATURE_CMAF_2_0
/*send the key event to graphics*/
#include "apigfxkeyevent.h"
#endif

#ifdef ENABLE_ANDROID_SUPPORT
#include "ashmem_wrapper.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_sanity_check_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

/*lint +e10 +e19 +e612 +e49 +e508*/

#define SIGNED_LONG_MAX      2147483647L   /* maximum (signed) long value */
extern OS_EVENT* g_timer_sem;
#ifdef ENABLE_STACK_PROFILING
extern BOOLEAN stack_overflow_status;
#endif


#define MAX_LARGE_VALUE_FOR_DAYLIGHT_SAVINGS (1903046400)
#define TIME_UPDATED_IN_MW      (0X01)  /* This value must always match with TIME_AVAILABLE_IN_MW in cmcf_systemtime_mpf.c */

#define SECONDS_IN_MINUTE       (60)
#define MINUTES_IN_HOUR         (60)
#define HOURS_IN_DAY            (24)

#define    END_OF_DAY    86400
#define NEGATIV     1

#define RTC_OFFSET_INITIALISED    (0X01)
#define RTC_TIME_OF_CHANGE_INITIALISED (0x04)

#define NUM_OF_TICKS_PER_20ms (2)

                                             /* We want to kick the watch dog twice a second */
#define NUM_OF_TICKS_PER_HALF_SECOND (NUMBER_OF_OS_TICKS_PER_SECOND/2)
#define NUM_OF_MILLI_SECONDS_PER_TICK (10)
#define DUMMY_SOURCE_ID               (100) /* Dummy is given */
#define DUMMY_DESTINATION_ID          (100)


#define FIRSTJAN1900 (15020) /* MJD for 1 Jan 1900 */
#define FIRSTMAR (31 + 28)
#define FOURYEARS ((365*4)+1)


#define RTC_CLEARED_FLAG    (0x00)
#define RTC_SECOND_FLAG     (0x01)
#define RTC_MINUTE_FLAG     (0x02)
#define RTC_HOUR_FLAG       (0x04)
#define RTC_DAY_FLAG        (0x08)

#define RTC_CLEARED_EVENT   (0x00)
#define RTC_SECOND_EVENT    (0x01)
#define RTC_MINUTE_EVENT    (0x02)
#define RTC_ALARM_EVENT     (0x04)


/*
4 = Generic timer
1 = SUBSCRIPTION_MONITORING_TIME_EVENT_LISTNER
1 = MDM_MONITORING_TIME_EVENT_LISTNER
*/

#define MAX_RTC_TIME_EVENT_LISTENERS  (6)

static MW_NOTIFY_TIME_AVAILABLE_FUNC rtc_notify_event_listener [MAX_RTC_TIME_EVENT_LISTENERS] = {0};

static const USHORT rtc_mthday[] =
  { 31, 30, 31, 30, 31, 31, 30, 31, 30, 31, 31, 29 };
/*  Mar Apr May Jun Jul Aug Sep Oct Nov Dec Jan Feb */

typedef struct
{
    UBYTE sec;
    UBYTE min;
    UBYTE hour;
} RTC_TIME;

typedef struct
{
    int initialised;
    union
    {
    TIME_OFFSET time_offset;
    LONG seconds_offset;
    } offset;
}RTC_OFFSET;

static OS_EVENT *rtc_time_semaphore;
static OS_EVENT *rtc_offset_semaphore;
static BOOLEAN rtc_initialised_flag = FALSE;
static RTC_TIME rtc_time_utc;       /* Universal Time, Coordinated */
static NDS_TIME rtc_time;

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
#ifdef ENABLE_LP64_SUPPORT
typedef struct _TIME_RELATED_INFO_
{
    uint32_t utc_time;
    uint32_t local_time;
    uint32_t dst_change_timestamp;
    uint32_t is_time_available;
    uint32_t milli_seconds_offset;
    int32_t  offset;
    int32_t  next_offset;
} TIME_RELATED_INFO;
#else
typedef struct _TIME_RELATED_INFO_
{
    ULONG utc_time;
    ULONG local_time;
    ULONG dst_change_timestamp;
    ULONG is_time_available;
    ULONG milli_seconds_offset;
    LONG  offset;
    LONG  next_offset;
} TIME_RELATED_INFO;
#endif /* ENABLE_LP64_SUPPORT */

TIME_RELATED_INFO *f_mpf_shared_time_info = NULL;
#endif /* ENABLE_MULTI_PROCESS_FRAMEWORK */

static ULONG new_ticks;
static UBYTE rtc_ms_ticks = 0;

#ifdef TEST_UPDATE_TASK
BOOLEAN update_time = TRUE;
#endif /* TEST_UPDATE_TASK */

/* timer variables */
static UBYTE rtc_enabled_events = RTC_CLEARED_EVENT;
static ULONG rtc_alarm_call_timeout;      /* timeout period in ticks */
static RTC_OFFSET rtc_seconds_offset;
#ifdef SNTPC_USED
static BOOLEAN sntp_client_started = FALSE;
extern SNTPC_CONFIG g_sntpc_config;
extern BOOLEAN api_sntpc_configured;
#endif

typedef struct                          /* declaration for general timers */
{
    enum timer {NOT_SET = 0, TIMER_EV = 1, ALARM_FN = 2, ALARM_PSC = 3, TIMER_USER_DATA = 4} timer_set;
    ULONG delay;
    ULONG handle; /* Alarm handle */
    union
    {
        struct
        {
            OS_EVENT *pevent;
            ULONG msg_ev;
            BOOLEAN event_sent;
        } timer_ev;
        struct
        {
            MW_ALARM_CALLBACK *PscAlarmCallback;
        } timer_psc;
         ALARM_CALLBACK_FN AlarmCallback;
        struct
        {
            API_TIMER_CALLBACK timer_callback;
            TAG user_data;
        } timer_user_data;
   } timer_types;
} TIMER;

static void UpdateTimers (void);
static void RebootOnEMMCallback(void *vPtr);
static void MjdToYMDWDYD(USHORT mjd, USHORT *year, UBYTE *month, UBYTE *day, UBYTE *weekday, USHORT *yearday);
#ifdef CORE_FUTURE_USE
static ULONG CORE_ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime);
#endif /* CORE_FUTURE_USE */
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
static void NotifyNewMgwTimeReceivedEvent(void);
#endif
static STATUS GetTimeOfChangeUTC(NDS_TIME *time_of_change);
static STATUS CalculateOffsetDifference(LONG *offsetDiff);
static STATUS ConvertLocalTimeToUtcTimeUsingCurrentOffset(NDS_TIME *nds_time);
static STATUS GetCurrentReverseOffset(LONG *seconds);

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
static STATUS GetOffsetNew(NDS_TIME *nds_time, LONG *seconds);
#endif

#ifdef SYNC_SYSTEMTIME_WITH_RTC
static void SyncRTCWithSystemTime(void);
#endif

USHORT RegisterNotifyTimeAvailable(MW_NOTIFY_TIME_AVAILABLE_FUNC time_callback_fn);
int COREGetLocalTime(struct tm *ansi_time);

/* This function is in config.c which is created at link time by the configuration builder */
extern BOOLEAN TargetIsProduct( void );

#ifdef ENABLE_AUTOMATIC_KEY_POSTING

AUTO_KEY_POSTING_NODE *auto_key_posting;
extern ULONG num_of_test_iterations;
OS_EVENT *auto_key_post_semaphore;
BOOLEAN enable_auto_key_posting = FALSE;
static ULONG milli_second_count = 0;
static ULONG test_iteration = 0;
static ULONG old_rtc_ms_ticks = 0;

#if defined(CDI) && defined (ENABLE_AUTOMATIC_KEY_POSTING_FILE_IMPLEMENTATION)
#define AUTO_KEY_CONFIG_TIMEOUT_IN_MS 5*1000/* in ms */
static ULONG auto_key_config_timer_id = INVALID_TIMER_ID;
#endif

#endif /* ENABLE_AUTOMATIC_KEY_POSTING */

#define IS_STATUS_OK(status) (((ULONG)(status)) == OK)

/* Alarm handle macros */

/* max number of timers that RTC support */
#define RTC_NUM_OF_TIMERS NUM_OF_TIMERS

#define SET_HANDLE_INVALID(handle) (handle = API_TIMER_ID_INVALID)
#define IS_HANDLE_INVALID(handle)  (handle == API_TIMER_ID_INVALID)

#define END_OF_LIST 0xFFFFU

/* List of alarms that are active in the system */
typedef struct _RTC_ALARM_INFO_
{
    TIMER  alarm_list[RTC_NUM_OF_TIMERS]; /* The data - list of alarms */
    USHORT alarm_list_sort_next[RTC_NUM_OF_TIMERS]; /* The alarms sort. alarm_list_sort_next[i] is the index of the following element to the i'th element in the alarm list */
    USHORT alarm_list_sort_prev[RTC_NUM_OF_TIMERS]; /* The alarms sort. alarm_list_sort_prev[i] is the index of the previous element to the i'th element in the alarm list */
    USHORT alarm_list_sort_head; /* head of the sorted alarm list */
    USHORT next_free_timer_index; /* stores next free timer index in the alarm_list */
}RTC_ALARM_INFO;

/* global valiables */
static RTC_ALARM_INFO   f_alarm_list; /* the alarm list for all timers set to RTC */

/* Internal Functions prototype */
/* Initializing all timer info to default */
static void RTC_AlarmInit(void);
/* Set alarm */
static STATUS RTC_SetAlarm(const TIMER *info,ULONG *handle);
/* Cancels alarm */
static STATUS RTC_CancelAlarm(ULONG handle);
/* find the next free slot in the alarms array */
static STATUS RTC_GetFreeTimerId(ULONG *free_timer_id);
/* remove the alarm with the given index from the alarm sort */
static void RTC_RemoveAlarmFromList(USHORT timer_index);
/* Add an alarm to the sorted list, calculate timeout for relative alarm */
static void RTC_PerformInsertionSort(USHORT timer_index);

static STATUS RTC_GetTimeDifference(ULONG systemtime1,
                             ULONG systemtime2,
                             LONG *difference);

#ifdef SET_TIME_IN_KERNEL
static void RTC_SetBuildTimeInKernel();
#endif /* SET_TIME_IN_KERNEL */

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
static void CreateSharedMemory(void **shared_var, char *var_name, ULONG size);
#endif

#ifdef IP_CMDC_SI_CLIENT
extern void Cal_SntpcInitialised(void);
extern void Cal_SntpcStopped(void);
#endif /* IP_CMDC_SI_CLIENT */

#if defined(ENABLE_MDM_THUMBNAIL_SUPPORT) || defined(ENABLE_MDM_CHANNELLOGO_SUPPORT)
extern void MDM_CTRL_PostTimerMsg(void);
#endif /* ENABLE_MDM_THUMBNAIL_SUPPORT || ENABLE_MDM_CHANNELLOGO_SUPPORT*/

#ifdef ENABLE_MEM_STATS
extern void SvmPeriordicMemStats(void);
#endif /* ENABLE_MEM_STATS  */
/*******************************************************************************
 *
 *  Function Name : InitRTC
 *  Description   : Create rtc_semaphore
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void InitRTC(void)
{
    rtc_time_semaphore = OSSemCreate(1);
    rtc_offset_semaphore = OSSemCreate(1);

    RTC_AlarmInit();
}

/*******************************************************************************
 *
 *  Function Name : GetUtcNdsCurrentTime
 *  Description   : gets current time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS GetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    STATUS status = ERROR;
    UBYTE err;

    /* CQ 1115232 - Pend on the semaphore only if it is available */
    if(rtc_time_semaphore)
    {
        OSSemPend(rtc_time_semaphore, 0, &err);     /*pend for ever will only return when available*/
        if (rtc_initialised_flag == TRUE)
        {
            nds_time->mutc = rtc_time.mutc;
            nds_time->mjd = rtc_time.mjd;
            status = OK;
        }
        OSSemPost(rtc_time_semaphore);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetUtcNdsCurrentTimeInMs
 *  Description   : Gets UTC current time in milliseconds with a RESOLUTION of 20ms
 *  Parameters    : date        - Modified Julien Date
 *                  time_in_ms  - UTC  in ms
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS GetUtcNdsCurrentTimeInMs(USHORT *date, ULONG *time_in_ms)
{
    STATUS status = ERROR;
    NDS_TIME nds_time;

    status = GetUtcNdsCurrentTime(&nds_time);

    if(OK == status)
    {
        *date       = nds_time.mjd;
        *time_in_ms = (nds_time.mutc * MILLISECS_PER_SEC) + ((rtc_ms_ticks / NUM_OF_TICKS_PER_20ms) * RTC_TIMER_UNITS_MS);
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : GetLocalNdsCurrentTime
 *  Description   : Gets Utc current time and converts it to local time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS GetLocalNdsCurrentTime(NDS_TIME *nds_time)
{
    STATUS status = ERROR;

    if (GetUtcNdsCurrentTime(nds_time)==OK)
    {
        status = ConvertUtcTimeToLocalTime(nds_time);
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : GetLocalNdsCurrentTimeInMs
 *  Description   : Gets local current time in milliseconds with a RESOLUTION of 20ms
 *  Parameters    : date        - Modified Julien Date
 *                  time_in_ms  - Local time in ms
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS GetLocalNdsCurrentTimeInMs(USHORT *date, ULONG *time_in_ms)
{
    STATUS status = ERROR;
    NDS_TIME nds_time;

    status = GetLocalNdsCurrentTime(&nds_time);

    if(OK == status)
    {
        *date       = nds_time.mjd;
        *time_in_ms = (nds_time.mutc * MILLISECS_PER_SEC) + ((rtc_ms_ticks / NUM_OF_TICKS_PER_20ms) * RTC_TIMER_UNITS_MS);
    }

    return status;
}
 /*******************************************************************************
 *
 *  Function Name : GetOffset
 *  Description   : Gets Utc current time
 *  Parameters    :  Offset parameters
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS GetOffset(NDS_TIME *nds_time, LONG *seconds)
{
    STATUS status = ERROR;
    UBYTE err;

    OSSemPend(rtc_offset_semaphore, 0, &err);  /*pend for ever will only return when available*/
    if (rtc_seconds_offset.initialised & RTC_OFFSET_INITIALISED)
    {
        if((rtc_seconds_offset.initialised & RTC_COUNTRY_INITIALISED) &&
           (rtc_seconds_offset.initialised & RTC_TIME_OF_CHANGE_INITIALISED))
        {
            *seconds = (LONG)rtc_seconds_offset.offset.time_offset.offset;    /*offset from APISetCountryAndRegion is used*/
            if(rtc_seconds_offset.offset.time_offset.time_of_change_mjd == nds_time->mjd)/*check for change of time*/
            {
                if(rtc_seconds_offset.offset.time_offset.time_of_change_mutc <= nds_time->mutc)
                {
                    *seconds = (LONG)rtc_seconds_offset.offset.time_offset.next_offset;
                }
            }
            if(rtc_seconds_offset.offset.time_offset.time_of_change_mjd < nds_time->mjd)
            {
                *seconds = (LONG)rtc_seconds_offset.offset.time_offset.next_offset;
            }
            if (rtc_seconds_offset.offset.time_offset.polarity == NEGATIV)
            {
                *seconds = *seconds * (-1);
            }
        }
        else
        {
            *seconds = rtc_seconds_offset.offset.seconds_offset;       /*offset from APISetLocalTimeOffset is used*/
        }
        status = OK;
    }
    OSSemPost(rtc_offset_semaphore);
    return (status);
}

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
static STATUS GetOffsetNew(NDS_TIME *nds_time, LONG *seconds)
{
    STATUS status = ERROR;

    if (rtc_seconds_offset.initialised & RTC_OFFSET_INITIALISED)
    {
        if((rtc_seconds_offset.initialised & RTC_COUNTRY_INITIALISED) &&
           (rtc_seconds_offset.initialised & RTC_TIME_OF_CHANGE_INITIALISED))
        {
            *seconds = (LONG)rtc_seconds_offset.offset.time_offset.offset;    /*offset from APISetCountryAndRegion is used*/
            if(rtc_seconds_offset.offset.time_offset.time_of_change_mjd == nds_time->mjd)/*check for change of time*/
            {
                if(rtc_seconds_offset.offset.time_offset.time_of_change_mutc <= nds_time->mutc)
                {
                    *seconds = (LONG)rtc_seconds_offset.offset.time_offset.next_offset;
                }
            }
            if(rtc_seconds_offset.offset.time_offset.time_of_change_mjd < nds_time->mjd)
            {
                *seconds = (LONG)rtc_seconds_offset.offset.time_offset.next_offset;
            }
            if (rtc_seconds_offset.offset.time_offset.polarity == NEGATIV)
            {
                *seconds = *seconds * (-1);
            }
        }
        else
        {
            *seconds = rtc_seconds_offset.offset.seconds_offset;       /*offset from APISetLocalTimeOffset is used*/
        }
        status = OK;
    }

    return (status);
}
#endif

/*******************************************************************************
 *
 *  Function Name : ConvertUtcTimeToLocalTime
 *  Description   : Convert utc time to local time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS ConvertUtcTimeToLocalTime( NDS_TIME *nds_time )
{
    STATUS status = ERROR;
    LONG offset_seconds;

    if((GetOffset(nds_time, &offset_seconds)==OK))
    {
        status = AddSecondsToNdsTime(nds_time, offset_seconds);
    }
    return (status);
}

  /*******************************************************************************
  *
  *  Function Name : GetReverseOffset
  *  Description   : Gets the reverse offset from local time to utc time
  *  Parameters    : Offset parameters
  *  Changes       :
  *  Returns       : OK or ERROR
  *
  ******************************************************************************/
 STATUS GetReverseOffset(NDS_TIME *nds_time, LONG *seconds)
 {
     STATUS status = ERROR;
     UBYTE err;

     OSSemPend(rtc_offset_semaphore, 0, &err);  /*pend for ever will only return when available*/
     if (rtc_seconds_offset.initialised & RTC_OFFSET_INITIALISED)
     {
         if((rtc_seconds_offset.initialised & RTC_COUNTRY_INITIALISED) &&
           (rtc_seconds_offset.initialised & RTC_TIME_OF_CHANGE_INITIALISED))
         {
             *seconds = (LONG)rtc_seconds_offset.offset.time_offset.offset;    /*offset from APISetCountryAndRegion is used*/
             if(rtc_seconds_offset.offset.time_offset.time_of_change_mjd == nds_time->mjd)/*check for change of time*/
             {
                 if(rtc_seconds_offset.offset.time_offset.time_of_change_mutc <= nds_time->mutc)
                 {
                     *seconds = (LONG)rtc_seconds_offset.offset.time_offset.next_offset;
                 }
             }
             if(rtc_seconds_offset.offset.time_offset.time_of_change_mjd < nds_time->mjd)
             {
                 *seconds = (LONG)rtc_seconds_offset.offset.time_offset.next_offset;
             }
             if (rtc_seconds_offset.offset.time_offset.polarity != NEGATIV)
             {
                 *seconds = *seconds * (-1);
             }
         }
         else
         {
             *seconds = rtc_seconds_offset.offset.seconds_offset;       /*offset from APISetLocalTimeOffset is used*/
             *seconds = *seconds * (-1);
         }
         status = OK;
     }
     OSSemPost(rtc_offset_semaphore);
     return (status);
 }

/*******************************************************************************
*
*  Function Name : ConvertLocalTimeToUtcTime
*  Description   : Convert local time to utc time
*  Parameters    : mjd - Modified Julien Date
*                  mutc - Modified UTC - based on the MJD principal for seconds
*                         ie. a single ULONG is used to represent any hours, mins
*                         and seconds in a day.
*  Changes       :
*  Returns       : OK or ERROR
*
******************************************************************************/
STATUS ConvertLocalTimeToUtcTime( NDS_TIME *nds_time )
{
    STATUS status = ERROR;
    LONG offset_seconds;
    NDS_TIME utc_nds_time = {0};

    memcpy(&utc_nds_time, nds_time, sizeof(NDS_TIME));
    /*ULive01478476: Need to convert the local time to UTC time before getting the reverse offset,
     as the reverse offset is computed for the UTC time*/
    status = ConvertLocalTimeToUtcTimeUsingCurrentOffset(&utc_nds_time);
    if(status == OK)
    {
        if (GetReverseOffset(&utc_nds_time, &offset_seconds) == OK)
        {
            status = AddSecondsToNdsTime(nds_time, offset_seconds);
        }
    }
    return (status);
}

 /*******************************************************************************
 *
 *  Function Name : ConvertNdsTimeToAnsiTime
 *  Description   : converts utc time to ansi time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS ConvertNdsTimeToAnsiTime(NDS_TIME *nds_time, struct tm *ansi_time)
{
    USHORT year;
    UBYTE  month;
    UBYTE  day;
    UBYTE  wday;
    USHORT yday;

    ansi_time->tm_sec = (UBYTE) (nds_time->mutc % 60);                /*changes time*/
    ansi_time->tm_min = (UBYTE) ((nds_time->mutc %3600) / 60);
    ansi_time->tm_hour = (UBYTE) (nds_time->mutc / 3600);

    /* calculate year/month/day/weekday/yearday from mjd */
    MjdToYMDWDYD (nds_time->mjd, &year, &month, &day, &wday, &yday);
    ansi_time->tm_mday = day;
    ansi_time->tm_mon  = month;
    ansi_time->tm_year = year;
    ansi_time->tm_wday = wday;
    ansi_time->tm_yday = yday;
    ansi_time->tm_isdst = -1; /* -1 indicates information not available */

    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : ConvertAnsiTimeToNdsTime
 *  Description   : converts ansi time to utc time
 *  Parameters    : ansi_time the pointer to ansi time structure
 *                  mjd - Modified Julien Date (NDS_TIME).
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day (NDS_TIME).
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS ConvertAnsiTimeToNdsTime(const struct tm *ansi_time,NDS_TIME *nds_time)
{

    YMDToMjd(&(nds_time->mjd),(USHORT)ansi_time->tm_year, (UBYTE)ansi_time->tm_mon, (UBYTE)ansi_time->tm_mday);

    nds_time->mutc =(ULONG)(ansi_time->tm_hour*(MINUTES_IN_HOUR*SECONDS_IN_MINUTE) + ansi_time->tm_min*SECONDS_IN_MINUTE + ansi_time->tm_sec);
    return OK;

}

 /*******************************************************************************
 * ConvertNdsTimeToTimeStamp
 *
 * This function converts an NDS_TIME structure to a 32-bit TIME_STAMP value.
 * Timestamps are stored as seconds since 01-Jan-1970, so WILL WRAPAROUND
 * SOMETIME DURING 2106. **YOU HAVE BEEN WARNED!**
 *
 * Inputs:        p_ndsTime      points to the NDS_TIME structure to be
 *                               converted
 * Returns:       32-bit TIME_STAMP
 * Side effects:  none
 ******************************************************************************/
TIME_STAMP ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime)
{
  /* Avoid overflow by basing dates on 01Jan1970 */
  return (p_ndsTime->mutc + (p_ndsTime->mjd - MJD_01JAN1970) * SECONDS_PER_DAY);
}

#ifdef CORE_FUTURE_USE
 /*******************************************************************************
 * CORE_ConvertNdsTimeToTimeStamp
 *
 * This function converts an NDS_TIME structure to a 32-bit TIME_STAMP value.
 * Timestamps are stored as seconds since 01-Jan-1970, so WILL WRAPAROUND
 * SOMETIME DURING 2106. **YOU HAVE BEEN WARNED!**
 * This is wrapper for ConvertNdsTimeToTimeStamp() for other modules
 *
 * Inputs:        p_ndsTime      points to the NDS_TIME structure to be
 *                               converted
 * Returns:       32-bit seconds from 1970
 * Side effects:  none
 ******************************************************************************/
static ULONG CORE_ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime)
{
    return (ULONG)ConvertNdsTimeToTimeStamp(p_ndsTime);
}
#endif /* CORE_FUTURE_USE */

 /*******************************************************************************
 * CORE_GetCurrentTimeSince1970
 *
 * This function give the current second since 1970
 *
 * Inputs:        p_current_time      points to the ULONG where output needs to
 *                                     stored(32-bit seconds from 1970)
 * Returns:       OK
 * Side effects:  none
 ******************************************************************************/
int CORE_GetCurrentTimeSince1970(ULONG *p_current_time)
{
    STATUS ret_status = NOT_OK;
    NDS_TIME nds_time;

    if(OK == GetLocalNdsCurrentTime(&nds_time))
    {
        *p_current_time = (ULONG)ConvertNdsTimeToTimeStamp(&nds_time);
        ret_status = OK;
    }

    return (int)ret_status;
}
 /*******************************************************************************
 * ConvertTimeStampToNdsTime
 *
 * This function converts a 32-bit TIME_STAMP value to an NDS_TIME structure.
 * Timestamps are stored as seconds since 01-Jan-1970, so WILL WRAPAROUND
 * SOMETIME DURING 2106. **YOU HAVE BEEN WARNED!**
 *
 * Inputs:        time_stamp     a 32-bit TIME_STAMP
 *                p_ndsTime      points to an NDS_TIME structure in which
 *                               the converted time is returned
 * Returns:       none
 * Side effects:  none
 ******************************************************************************/
void ConvertTimeStampToNdsTime(const TIME_STAMP time_stamp, NDS_TIME *p_ndsTime)
{
  p_ndsTime->mjd = (USHORT)(time_stamp / SECONDS_PER_DAY) + MJD_01JAN1970;
  p_ndsTime->mutc = time_stamp % SECONDS_PER_DAY;
}

 /*******************************************************************************
 *  Function Name : CalculateNDSTimeDiff
 *  Description   : Calculates difference between two NDS time and returns the result in seconds
 *  Parameters    : time1 - Param holding the greater time
 *                : time2 - Param holding the lesser time
 *                : sec_diff - Out param holding the difference in seconds
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void CalculateNDSTimeDiff(NDS_TIME *time1,NDS_TIME *time2,LONG *sec_diff)
{
    *sec_diff = (time1->mjd - time2->mjd) * SECONDS_PER_DAY;
    *sec_diff += (time1->mutc - time2->mutc);
}

 /*******************************************************************************
 *  Function Name : ConvertSecsToHMS
 *  Description   : Calcualtes UTC time to Hour Mins Secs
 *  Parameters    : mutc - UTC time to convert
 *                : hour -pointer to varibale to hold hour
 *                : min -pointer to varibale to hold min
 *                : sec -pointer to varibale to hold sec
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void ConvertSecsToHMS(ULONG mutc,UBYTE *hour,UBYTE *min,UBYTE *sec)
{
    *hour = mutc/SECONDS_PER_HOUR;
    mutc %= SECONDS_PER_HOUR;
    *min = mutc/SECONDS_PER_MINUTE;
    *sec = mutc%SECONDS_PER_MINUTE;
}

  /*******************************************************************************
 *
 *  Function Name : ConvertNdsTimetoISO8601
 *  Description   : Converts NDS time to ISO 8601
 *  Parameters    : isotime - String to hold time in iso 8601 format
 *                  nds_time - Pointer to a structure to holding NDS time
 *  Changes       :
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
STATUS ConvertNdsTimetoISO8601(NDS_TIME *nds_time,UBYTE *isotime)
{
    /*ISO 8601 time format "YYYY-MM-DDThh:mm:ssZ". 'Z' denotes time mentioned in UTC*/
    STATUS status = NOT_OK;
    USHORT year,seconds;
    UBYTE month,day,hour,minute;

    if((nds_time != NULL) && (isotime != NULL))
    {
        MjdToYMD(nds_time->mjd,&year,&month,&day);
        month++;
        year+=1900;
        hour = nds_time->mutc/SECONDS_PER_HOUR;
        seconds = nds_time->mutc % SECONDS_PER_HOUR;
        minute = seconds/SECONDS_PER_MINUTE;
        seconds =  seconds%SECONDS_PER_MINUTE;
        sprintf((char *)isotime,"%u-%02u-%02uT%02u:%02u:%02uZ",year,month,day,hour,minute,seconds);
        status = OK;
    }
    return status;
}

 /*******************************************************************************
 *
 *  Function Name : ConvertISO8601toNdsTime
 *  Description   : Converts ISO 8601 to NDS time
 *  Parameters    : isotime - String holding time in iso 8601 format
 *                  time - Pointer to a tructure to hold the converted time
 *  Changes       :
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
STATUS ConvertISO8601toNdsTime(UBYTE *isotime,NDS_TIME *nds_time)
{
    /*ISO 8601 time format "YYYY-MM-DDThh:mm:ssZ". 'Z' denotes time mentioned in UTC*/
    STATUS status = NOT_OK;
    USHORT year;
    UBYTE month,day,hour,minute,seconds;

    if((nds_time != NULL) && (isotime != NULL))
    {
        sscanf((char *)isotime,"%hu-%hhu-%hhuT%hhu:%hhu:%hhuZ",&year,&month,&day,&hour,&minute,&seconds);
        year -= 1900;
        month -= 1;
        YMDToMjd(&(nds_time->mjd),year,month,day);
        nds_time->mutc = (hour * SECONDS_PER_HOUR) + (minute * SECONDS_PER_MINUTE) + seconds;
        status = OK;
    }
    return status;
}

 /*******************************************************************************
 *
 *  Function Name : AddSecondsToNdsTime
 *  Description   : Adds seconds to the time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *                    seconds
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS AddSecondsToNdsTime(NDS_TIME *nds_time, LONG seconds)
{
    nds_time->mjd += (USHORT)((seconds / END_OF_DAY) - 1);
    nds_time->mutc = (ULONG)((LONG)nds_time->mutc + (END_OF_DAY + (seconds % END_OF_DAY)));
    nds_time->mjd +=  (USHORT)(nds_time->mutc / END_OF_DAY);
    nds_time->mutc %= END_OF_DAY;
    return (OK);
}

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
 /**************************************************************************************
 *
 *  Function Name : NotifyNewMgwTimeReceivedEvent
 *  Description   : Notify new time is received in IP Client rtc from Gateway to APPTASK
 *  Parameters    : None
 *  Returns       : None
 *
 *************************************************************************************/
static void NotifyNewMgwTimeReceivedEvent(void)
{
    OSQEasyPost (NULL, 0, APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_IPC_TIME_SET);
}
#endif

/*******************************************************************************
 *
 *  Function Name : SetNewRTCTime
 *  Description   : Sets the internal time structure with the correct time
 *
 *  Parameters    : mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours,
 *                         minutes and seconds in a day.
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS SetNewRTCTime ( USHORT new_mjd, ULONG new_mutc, RTC_TIME_SOURCE source  )
{
    UBYTE i;
    UBYTE err;
    XTIME local_time;
    NDS_TIME nds_time;
    static BOOLEAN notified_listeners = FALSE;
    LONG offset_seconds = 0;
#ifdef ONLY_FORWARD_CLOCK
    BOOLEAN rtc_updated = FALSE;
#endif


    OSSemPend(rtc_time_semaphore, OS_NO_TIMEOUT, &err);    /* pend until available */

#ifdef ONLY_FORWARD_CLOCK
    if( (rtc_initialised_flag == FALSE) || ( (new_mjd >= rtc_time.mjd) && (new_mutc > rtc_time.mutc) ) )
    {
#endif

        nds_time.mutc = new_mutc;
        nds_time.mjd  = new_mjd;

        if (OK != HDISetRTC(&nds_time))
        {
            RTC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetNewRTCTime","Setting rtc time failed"));
        }

        OSEnterCritical();              /* prevent UpdateRTC while setting time */

#ifdef TEST_UPDATE_TASK
        if(update_time == TRUE)
        {
            rtc_time.mjd  = new_mjd;
        }
#else
        rtc_time.mjd  = new_mjd;
#endif /* TEST_UPDATE_TASK */

        rtc_time.mutc = new_mutc;

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
        f_mpf_shared_time_info->utc_time = (ULONG)ConvertNdsTimeToTimeStamp(&rtc_time);
#endif

        rtc_time_utc.sec  = (UBYTE) (rtc_time.mutc % 60);
        rtc_time_utc.min  = (UBYTE) ((rtc_time.mutc % 3600) / 60);
        rtc_time_utc.hour = (UBYTE) (rtc_time.mutc / 3600);

        OSExitCritical();

#ifdef SET_TIME_IN_KERNEL
       OSTimeSet((ULONG)ConvertNdsTimeToTimeStamp(&rtc_time));
#endif

        rtc_initialised_flag = TRUE;
#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
        if ( f_mpf_shared_time_info->is_time_available != TIME_UPDATED_IN_MW )
        {
            f_mpf_shared_time_info->is_time_available = TIME_UPDATED_IN_MW;
        }
#endif

#ifdef ONLY_FORWARD_CLOCK
        rtc_updated = TRUE;
    }
#endif

    OSSemPost(rtc_time_semaphore);

#ifdef SNTPC_USED
    if((TRUE == sntp_client_started) && (RTC_SOURCE_TDT == source))
    {
        SNTPCStop();
        /* Check status and set the variable */
        sntp_client_started = FALSE;

#ifdef IP_CMDC_SI_CLIENT
        Cal_SntpcStopped();
#endif /* IP_CMDC_SI_CLIENT */
    }
#endif

#ifdef ONLY_FORWARD_CLOCK
    if(rtc_updated)
    {
#endif
        /* notify PSC that the TDT time is available from now on */
        if(FALSE == notified_listeners) /* send this notification only once */
        {
            nds_time.mutc = new_mutc;
            nds_time.mjd = new_mjd;
            local_time.time = ConvertNdsTimeToTimeStamp(&nds_time); /* convert nds time to sec from 01/01/1970 */
            local_time.milli = 0;      /* not supported */
            X48_TIME_Notify_Available(&local_time);
            AMSMGR_NotifyTDTAvailable();
#ifdef EITSC_FLASH_STORAGE
            (void)CDB_SYS_NotifyTDTAvailable();
#endif

/* To update the system time changes to notification service module(NS/RNC),
  * RTC intimates to  CMCF.
  * :: For CQ 2378349 - CLONE of 2377821
  * The below FD can be removed if requires in future.
  */
#ifdef SYNC_SYSTEMTIME_WITH_RTC
            SyncRTCWithSystemTime();
#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
            if(RTC_SOURCE_MGW == source)
            {
                NotifyNewMgwTimeReceivedEvent();
            }
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
            EMS_SRV_SET_CompStatusInBootup(EMS_SRV_BOOTUP_RTC_TIME_UPDATED);
#endif /* FEATURE_EMS_TEST_FRAME_WORK */


            for(i=0; ((i < MAX_RTC_TIME_EVENT_LISTENERS) && (NULL != rtc_notify_event_listener[i])); i++)
            {
                rtc_notify_event_listener[i](&nds_time);
            }
            notified_listeners = TRUE;
        }
#ifdef POWER_MGR_SUPPORT
        else if (GetResendTimeNotification())
        {
            nds_time.mutc = new_mutc;
            nds_time.mjd = new_mjd;
            local_time.time = ConvertNdsTimeToTimeStamp(&nds_time); /* convert nds time to sec from 01/01/1970 */
            local_time.milli = 0;      /* not supported */
            X48_TIME_Notify_Available(&local_time);
            printf ("[UKR]X48_TIME_Notify_Available -> resend_time_notification\n");
            SetResendTimeNotification(FALSE);
        }
#endif /*POWER_MGR_SUPPORT*/

        /* Reset Local Time whenever Time is ReSet */
        GetOffset(&rtc_time, &offset_seconds);

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
        f_mpf_shared_time_info->local_time = f_mpf_shared_time_info->utc_time + offset_seconds;
#endif

/*Set time in kernel TDT+TOT*/
#ifdef SET_TIME_IN_KERNEL_WITH_OFFSET
        OSTimeSet(((ULONG)ConvertNdsTimeToTimeStamp(&rtc_time)+ offset_seconds));
#endif

#ifdef ONLY_FORWARD_CLOCK
    }
#endif

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : MjdToYMD
 *  Description   : Convert MJD to YMD
 *                  (Modified Julien Date to Month, Day, Year)
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void MjdToYMD(USHORT mjd, USHORT *year, UBYTE *month, UBYTE *day)
{
    UBYTE weekday;
    USHORT yearday;

    MjdToYMDWDYD(mjd, year, month, day, &weekday, &yearday);
}

/*******************************************************************************
 *
 *  Function Name : MjdToYMDWDYD
 *  Description   : Convert MJD to YMD WD YD
 *                  (Modified Julien Date to Month, Day, Year, Week Day, Year Day)
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void MjdToYMDWDYD(USHORT mjd, USHORT *year, UBYTE *month, UBYTE *day, UBYTE *weekday, USHORT *yearday)
{
    USHORT temp, temp2;
    USHORT tmpmjd=mjd;

    tmpmjd -= FIRSTJAN1900;

    tmpmjd -= FIRSTMAR;        /* adjust to make things easier */

    temp = (USHORT)(tmpmjd / FOURYEARS);
    tmpmjd -= (USHORT)(temp * FOURYEARS);

    if ((*year = tmpmjd/365) > 3)
    {
      *year = 3;
    }

    tmpmjd = (USHORT)(tmpmjd - (*year * 365));

    *year += (USHORT)(temp * 4);

    for (temp = 0; temp < 12; temp++)
    {
        if (tmpmjd < rtc_mthday[temp])
        {
            break;
        }
        else
        {
            tmpmjd -= rtc_mthday[temp];
        }
    }

    *day = (UBYTE)(tmpmjd + 1);
    if ((temp += 3) > 12)
    {
        temp -= 12;
        (*year)++;
    }

    /* months from 0  for compatibility with struct tm */
    *month = ((UBYTE)temp - 1);

    *weekday  = ((mjd + 2) %7) + 1; /* calculate wday */
                                      /* this is calculated using the DVB */
                                      /* spec Annex C formulae */
                                      /* NB: the DVB spec states wday */
                                      /* to be between 1 and 7, and ANSI spec */
                                      /* between 0 and 6 */
    if( *weekday == 7 )
    {
        *weekday = 0; /* ANSI states Sunday as 0, not seven as in DVB spec */
    }

    /* equation for calculating mjd from year Y, month M, date D is: */
    /* if M = 1 or M = 2 then L = 1; else L = 0 */
    /* MJD=14956 + D + int[(Y-L) * 365.25] + int[(M + 1 + (L*12)) * 30.6001] */

    /* to calc the day of year, calc the MJD for the 1st Jan XXXX */
    /* and subtract this from the current MJD for year XXXX */
    temp = (USHORT)( ((*year - 1) * 36525) / 100 );
    temp2 = (USHORT)( ((1 + 1 + (1 * 12)) * 306001) / 10000 );
    temp = temp + 14956 + 1 + temp2;

    *yearday = (USHORT)(mjd - temp);
}

/*******************************************************************************
 *
 *  Function Name : YMDToMjd
 *  Description   : Converts YMD to MJD
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void YMDToMjd ( USHORT *local_mjd, USHORT year, UBYTE month, UBYTE day )
{
    UBYTE L;

    if( month == 0 || month == 1 )
    {
        L = 1;
    }
    else
    {
        L = 0;
    }

    *local_mjd =  14956 + day;
    *local_mjd +=(USHORT) ( ((year - L) * 36525 ) / 100 );
    *local_mjd +=(USHORT) ( ((month + 2 + (L * 12)) * 306001 ) / 10000 ) ;

}

/*******************************************************************************
 *
 *  Function Name : GetLocalMjd
 *  Description   : This function is used to correct MJD (in UTC time) to MJD
 *                  in local time.
 *                  In order to correctly adjust both time & date to local time
 *                  one should first of call CorrectTimeToLocal and then call
 *                  GetLocalMJD
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
UBYTE GetLocalMjd(USHORT *lmjd)
/* Updates lmjd with the locally adjusted value of mjd   */
/* Returns error if clock has not yet been set */
{
    NDS_TIME local_time;
    BOOLEAN time_not_valid = TRUE;

    if (GetLocalNdsCurrentTime(&local_time))
    {
        *lmjd = (USHORT) local_time.mjd;
        time_not_valid = FALSE; /* succesfully got time */
    }

    return ((UBYTE)time_not_valid);  /* FALSE = OK, got time */
}

/*******************************************************************************
 *
 *  Function Name : GetMJD
 *  Description   : Returns the UTC MJD (NOT corrected to Local time)
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetMJD ( USHORT *UTCmjd )
{
    STATUS status;

    if ( rtc_initialised_flag == TRUE )
    {
        *UTCmjd = rtc_time.mjd;
        status = OK;
    }
    else
    {
        status = ERROR;
    }

    return status;
}

/**********************************************
**
** The following code has been added to satisfy
** the API requirements
**
**********************************************/

/*******************************************************************************
 *
 *  Function Name : RTCGetSecondsOffset
 *  Description   : Returns mutc (Modified UTC)
 *
 *  Parameters    : enable
 *  Changes       :
 *  Returns       : Nothing
 *
 ******************************************************************************/
STATUS RTCGetSecondsOffset( ULONG *seconds )
{
    STATUS status;

    if ( rtc_initialised_flag == TRUE )
    {
        *seconds = rtc_time.mutc;
        status = OK;
    }
    else
    {
        status = ERROR;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : RTCSetAppSecondTickEvent
 *  Description   : Requests events to be sent to the application every second
 *                  These are repetative events and will continue to be sent
 *                  until disabled
 *                  NB: Only for use from an application
 *
 *  Parameters    : enable
 *  Changes       :
 *  Returns       : Nothing
 *
 ******************************************************************************/
void RTCSetAppSecondTickEvent (BOOLEAN enable )
{
    if (enable == TRUE)
    {
        rtc_enabled_events |= RTC_SECOND_EVENT;
    }
    else
    {
        rtc_enabled_events &= (UBYTE)(~RTC_SECOND_EVENT);
    }
}

/*******************************************************************************
 *
 *  Function Name : RTCSetAppMinuteTickEvent
 *  Description   : Requests events to be sent to the application every minute
 *                  IMPORTANT: These events will be sent at one minute intervals
 *                  however, the first event to be sent to the application could
 *                  occur at any time within the first minute.
 *                  These are repetative events and will continue to be sent
 *                  until disabled
 *                  NB: Only for use from an application
 *
 *  Parameters    : enable
 *  Changes       :
 *  Returns       : Nothing
 *
 ******************************************************************************/
void RTCSetAppMinuteTickEvent (BOOLEAN enable )
{
    if (enable == TRUE)
    {
        rtc_enabled_events |= RTC_MINUTE_EVENT;
    }
    else
    {
        rtc_enabled_events &= (UBYTE)(~RTC_MINUTE_EVENT);
    }
}

/*******************************************************************************
 *
 *  Function Name : RTCSetAppAlarmCall
 *  Description   : Sets a timeout for an AlarmCall callback
 *                  NB: Only for use from an application
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void RTCSetAppAlarmCall (ULONG ticks)
{
    OSEnterCritical();
    rtc_alarm_call_timeout = ticks;
    if (ticks != 0)
    {
      rtc_enabled_events |= RTC_ALARM_EVENT;
    }
    else
    {
      rtc_enabled_events &= (UBYTE)(~RTC_ALARM_EVENT);
    }
    OSExitCritical();
}

/*******************************************************************************
 *
 *  Function Name : RTCGetOSTicks
 *  Description   : Gets RTC Ticks
 *                  NB: Only for use from an application
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void RTCGetOSTicks (ULONG *ticks)
{
    /* CQ798177 : Removed critical section as it was causing isses if
       debugs are enabled */

    *ticks = new_ticks;
}

/*******************************************************************************
 *
 *  Function Name : RTCGetAnsiTimeDate
 *  Description   : Convert internal datetime to ANSI C structure tm
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS RTCGetAnsiTimeDate( struct tm *td )
{
    STATUS status;
    USHORT year;
    UBYTE  month;
    UBYTE  day;
    UBYTE  wday;
    USHORT yday;
    USHORT date;

    /* only return time if it has already been set */
    if ( rtc_initialised_flag == TRUE )
    {
        /* copy datetime values to ANSI standard structure */
        OSEnterCritical(); /* stop the time being updated during get */
        td->tm_sec   = rtc_time_utc.sec;
        td->tm_min   = rtc_time_utc.min;
        td->tm_hour  = rtc_time_utc.hour;
        date = rtc_time.mjd;
        OSExitCritical();

        /* calculate year/month/day from mjd */
        MjdToYMDWDYD (date, &year, &month, &day, &wday, &yday);

        td->tm_mday = day;
        td->tm_mon  = month;
        td->tm_year = year;
        td->tm_wday = wday;
        td->tm_yday = yday;
        td->tm_isdst = -1; /* -1 indicates information not available */

        status = OK;
    }
    else
    {
        status = ERROR;
    }

    return status;
}

/*******************************************************************************
 *******************************************************************************
 **
 ** Multiple timer functions
 **
 ******************************************************************************/

/*******************************************************************************
 *
 *  Important Note : Whoever calls this function should ensure it updates
 *  the NUM_OF_TIMERS defined in rtc.h according to the usage
 *
 ******************************************************************************/

/*******************************************************************************
 *
 *  Function Name : RTC_AlarmInit
 *  Description   : Initiazing the Alarm List to Default.
 *
 *  Parameters    : None
 *  Returns       : None
 *
 ******************************************************************************/
static void RTC_AlarmInit(void)
{
    USHORT list_index = 0U;

    /* initialize the alarm list */
    f_alarm_list.alarm_list_sort_head = END_OF_LIST;
    f_alarm_list.next_free_timer_index = 0; /* This is the first free timer index for timers created more than 255 */

    for (list_index = 0U ; list_index < RTC_NUM_OF_TIMERS ; list_index++)
    {
        f_alarm_list.alarm_list_sort_prev[list_index] = END_OF_LIST; /* A random initialization, which is unused */
            /* Init Next array to maintain next free timer index */
        f_alarm_list.alarm_list_sort_next[list_index] = list_index + 1;
        SET_HANDLE_INVALID(f_alarm_list.alarm_list[list_index].handle);
    }
    /* Assign the next free index to last timer id as invalid */
    f_alarm_list.alarm_list_sort_next[list_index - 1] = END_OF_LIST;

    RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "RTC_AlarmInit", "finished "));
}

/*******************************************************************************
 *
 *  Function Name : RTC_SetAlarm
 *  Description   : This function sets the alarm for the requested time and
 *                  returns handle to client
 *
 *  Parameters    : [IN] info - Alarm info of the client
 *                  [OUT] handle - the alarm handle for the timer
 *
 *  Returns       : OK - Success
 *                  NOT_OK - any other error
 *                  TIMER_NOT_SET - max timers reached
 *
 ******************************************************************************/
static STATUS RTC_SetAlarm(const TIMER *info, ULONG *handle)
{
    ULONG   free_timer_id;
    USHORT  timer_index;
    STATUS  status = OK;
    UBYTE   err  = 0;

    OSEnterCritical();
    OSSemPend(g_timer_sem, OS_NO_TIMEOUT, &err);

    /* Get next location in the alarm data */
    status = RTC_GetFreeTimerId(&free_timer_id);

    if(IS_STATUS_OK(status))
    {
        timer_index = GET_TIMER_INDEX_FROM_HANDLE(free_timer_id);
        /* copy the alarm data */
        f_alarm_list.alarm_list[timer_index] = *info;

        f_alarm_list.alarm_list[timer_index].handle = free_timer_id;
        *handle = free_timer_id;

        RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "RTC_AddAlarmToList", "set new handle 0x%X timer_index %d by %u",
                        f_alarm_list.alarm_list[timer_index].handle,
                        timer_index,
                        OSGetTaskID()));

        RTC_PerformInsertionSort(timer_index);

    }
    else
    {
        RTC_MSG((CORE_SEVERITY_CRITICAL,  INS_FILE_LINE, "RTC_AddAlarmToList", "RTC_GetFreeTimerId returned error = 0x%x",status));
    }

    OSSemPost(g_timer_sem);
    OSExitCritical();

    return status;
}

/*******************************************************************************
 *
 *  Function Name : RTC_CancelAlarm
 *  Description   : This function cancels the alarm
 *
 *  Parameters    : [IN] handle - the alarm handle
 *
 *  Returns       : OK - Success
 *                  NOT_OK - any other error
 *
 ******************************************************************************/
static STATUS RTC_CancelAlarm(ULONG handle)
{
    STATUS status = OK;
    USHORT timer_index = GET_TIMER_INDEX_FROM_HANDLE(handle);
    UBYTE   err  = 0;

    OSSemPend(g_timer_sem, OS_NO_TIMEOUT, &err);

    if((IS_HANDLE_INVALID(handle)) || (f_alarm_list.alarm_list[timer_index].handle != handle))
    {
        /* the alarm index was not found */
        status = NOT_OK;
        RTC_MSG((CORE_SEVERITY_CRITICAL,  INS_FILE_LINE, "RTC_CancelAlarm", "Alarm not found"));
    }
    else /* remove the alarm from the list */
    {
        RTC_RemoveAlarmFromList(timer_index);
        SET_HANDLE_INVALID(f_alarm_list.alarm_list[timer_index].handle);
        RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "RTC_CancelAlarm", "Alarm found and deleted"));
    }

    OSSemPost(g_timer_sem);

    RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE,
                "RTC_CancelAlarm",
                "By %u handle 0x%X Index %u sta %u",
                OSGetTaskID(), handle, GET_TIMER_INDEX_FROM_HANDLE(handle), status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : RTC_GetFreeTimerId
 *  Description   : This function finds the free alarm from the global alarm list
 *
 *  Parameters    : [OUT] free_timer_id - the alarm handle
 *
 *  Returns       : OK - Success
 *                  NOT_OK - any other error
 *                  TIMER_NOT_SET - max timers reached
 *
 ******************************************************************************/
static STATUS RTC_GetFreeTimerId(ULONG *free_timer_id)
{
    STATUS status = OK;
    USHORT timer_index = END_OF_LIST;
    static ULONG unique_number = 0;
    ULONG unique_timer_handle;

    timer_index = f_alarm_list.next_free_timer_index;
    if(END_OF_LIST != timer_index)
    {
        f_alarm_list.next_free_timer_index = f_alarm_list.alarm_list_sort_next[timer_index];
        /*
         * Generate an unique number and join with free index to give a
         * unique timer id and to avoid problems in timers
         */
        /* Refer rtc.h for defines */
        if(unique_number == INVALID_UNIQUE_NUMBER)
        {
            unique_number = FIRST_UNIQUE_NUMBER;
        }
        else
        {
            /*
             *  UNIQUE NUMBER for TIMER ID
             * |    4th Byte    |   3rd Byte    |   2nd Byte       |   1st Byte      |
             * |    UNIQUE NUMBER (USHORT)      | Timer Index Location in alarm List |
             *  The Unique number values 0 and 65535 are considered invalid
             * '0' is invalid as both timer id, unique nuber number generates timer id '0'
             * 65535 is to identify invalid timer id as it joins with max timer id Value
             */
            unique_number++;
        }
        unique_timer_handle = (unique_number << UNIQUE_NUMBER_BITS_POSITION);
        unique_timer_handle |= timer_index;

        *free_timer_id = unique_timer_handle;
        RTC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RTC_GetFreeTimerId",
                    "Timer Given %u unique_number %u *free_timer_id 0x%X Next Free Timer %u",
                    timer_index,
                    unique_number,
                    *free_timer_id,
                    f_alarm_list.next_free_timer_index));
    }
    else
    {
        status = TIMER_NOT_SET;
        RTC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "RTC_GetFreeTimerId",
                                        "Alarm max alarms limit reached %u",
                                        RTC_NUM_OF_TIMERS));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : RTC_RemoveAlarmFromList
 *  Description   : This function removes the alarm from sorted alarm list
 *
 *  Parameters    : [IN] timer_index - the alarm handle
 *
 *  Returns       : None
 *
 ******************************************************************************/
void RTC_RemoveAlarmFromList(USHORT timer_index)
{
    USHORT next_timer_index;
    USHORT prev_timer_index;

    next_timer_index = f_alarm_list.alarm_list_sort_next[timer_index];
    prev_timer_index = f_alarm_list.alarm_list_sort_prev[timer_index];

    if (next_timer_index != END_OF_LIST)
    {
        f_alarm_list.alarm_list_sort_prev[next_timer_index] = prev_timer_index;
    }
    if (prev_timer_index != END_OF_LIST)
    {
        f_alarm_list.alarm_list_sort_next[prev_timer_index] = next_timer_index;
    }
    else /* the deleted element is the top element in the list */
    {
        f_alarm_list.alarm_list_sort_head = f_alarm_list.alarm_list_sort_next[timer_index];
    }

    /*
     * Always keep the deleted one is the next free index not the immediate to avoid
     * giving the same timer id to the client
     */
    RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "RTC_RemoveAlarmFromList",
                                    "Timer Deleted %u alarm_list_sort_head %u",
                                    timer_index,
                                    f_alarm_list.alarm_list_sort_head));

    /* keep the latest freed timer index as the free_timer_index */
    f_alarm_list.alarm_list_sort_prev[timer_index] = END_OF_LIST;
    f_alarm_list.alarm_list_sort_next[timer_index] = f_alarm_list.next_free_timer_index;
    f_alarm_list.next_free_timer_index = timer_index;
}

/*******************************************************************************
 *
 *  Function Name : RTC_PerformInsertionSort
 *  Description   : This function adds the alarm to sorted list
 *                  It compares ewith every timer delay in sorted list and inserts
 *                  the sorting technique used is Insertion Sort
 *                  Either reaching the end of the sorted list or if current
 *                  timer is greater than the new allows you to add the timer
 *                  to the list
 *
 *  Parameters    : [IN] timer_index - the alarm handle
 *
 *  Returns       : None
 *
 ******************************************************************************/
void RTC_PerformInsertionSort(USHORT timer_index)
{

    USHORT  current_timer_index;
    USHORT  prev_timer_index;
    BOOLEAN add_to_list = FALSE;

    current_timer_index = f_alarm_list.alarm_list_sort_head;
    prev_timer_index = END_OF_LIST;

    /* add the alarm to the sorted list */
    for (;;)
    {

        if(current_timer_index != END_OF_LIST)
        {
            if (f_alarm_list.alarm_list[current_timer_index].delay >
                     f_alarm_list.alarm_list[timer_index].delay)
            {
                add_to_list = TRUE;
            }
        }

        if(current_timer_index != TIMER_INDEX_OFFSET)
        {
            RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "RTC_PerformInsertionSort", "PrevIndex %u NextIndex %u",
                            f_alarm_list.alarm_list_sort_prev[current_timer_index],
                            f_alarm_list.alarm_list_sort_next[current_timer_index]));
        }

        if ((current_timer_index == END_OF_LIST) || (add_to_list == TRUE))
        {
            /* index comes before current_timer_index */
            /* insert the element to the list */
            f_alarm_list.alarm_list_sort_next[timer_index] = current_timer_index;
            f_alarm_list.alarm_list_sort_prev[timer_index] = prev_timer_index;
            if (current_timer_index != END_OF_LIST)
            {
                f_alarm_list.alarm_list_sort_prev[current_timer_index] = timer_index;
            }
            if (prev_timer_index != END_OF_LIST)
            {
                f_alarm_list.alarm_list_sort_next[prev_timer_index] = timer_index;
            }
            else /* this is the top element in the heap */
            {
                f_alarm_list.alarm_list_sort_head = timer_index;
            }
            RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "RTC_PerformInsertionSort", "PrevIndex %u NextIndex %u",
                            f_alarm_list.alarm_list_sort_prev[timer_index],
                            f_alarm_list.alarm_list_sort_next[timer_index]));
            break;
        }
        else /* go to next element */
        {
            prev_timer_index = current_timer_index;
            current_timer_index = f_alarm_list.alarm_list_sort_next[current_timer_index];
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : RTC_GetTimeDifference
 *  Description   : This function gives difference between the two timers
 *
 *  Parameters    : [IN] systemtime1 - alarm time of one timer
 *                  [IN] systemtime2 - alarm time of another timer
 *                  [OUT] difference - difference between two timer delays
 *
 *  Returns       : OK - Success
 *                  NOT_OK - if long max exceeded
 *
 ******************************************************************************/
static STATUS RTC_GetTimeDifference(ULONG systemtime1,
                                    ULONG systemtime2,
                                    LONG *difference)
{
    STATUS status = OK;

    RTC_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "RTC_GetTimeDifference", "systemtime1 %u systemtime2 %u", systemtime1, systemtime2));

    /* Check for out-of-range result. */
    if( ((systemtime2 > systemtime1) && ((systemtime2 - systemtime1) > (ULONG)SIGNED_LONG_MAX))
              || ((systemtime2 < systemtime1) && ((systemtime1 - systemtime2) > (ULONG)SIGNED_LONG_MAX)) )
    {
        RTC_MSG((CORE_SEVERITY_CRITICAL,  INS_FILE_LINE, "RTC_GetTimeDifference","Calculated difference exceeds +/-SIGNED_LONG_MAX %u %u", systemtime1, systemtime2));
        status = NOT_OK;
    }
    else
    {
        *difference = ((LONG)systemtime2 - (LONG)systemtime1);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TimerSetTimerEx
 *  Description   : searches the array of timers for a free timer. If no free
 *                  timers exist it returns TIMER_NOT_SET.
 *                  If a timer does exist it is enabled and the timeout period
 *                  starts. The timer id is returned in timer_id
 *                  source_id, dest_id are unused.
 *
 *  Parameters    : timer_id [OUT] - it is changed to ulong to accomodate maximum
 *                          number of timers
 *                : delay [IN] - delay in RTC ticks
 *                : pevent [IN] - event queue to be used to post the msg_ev when
 *                          timer expires
 *                : dest_id [IN] - dest thread id to be used to post the msg_ev.
 *                : source_id [IN] - source thread id which is posting the msg_ev
 *                : msg_ev [IN] - event to be notified when the timer expires
 *
 *  Changes       : creates timer with RTC
 *
 *  Returns       : TIMER_NOT_SET - Free timer slot is not found in RTC
 *                : OK - if timer is set  with RTC successfully
 *                : NOT_OK - An error occurred in setting timer
 *
 ******************************************************************************/
STATUS TimerSetTimerEx(ULONG *timer_id, ULONG delay, OS_EVENT *pevent,
                      UBYTE dest_id, UBYTE source_id, ULONG msg_ev )
{
    STATUS status = TIMER_NOT_SET;
    TIMER timer_info = {0};
    ULONG handle;

    RTC_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "TimerSetTimerEx", "entry delay %u", delay));

    source_id = source_id;
    dest_id = dest_id;

    timer_info.timer_set = TIMER_EV; /* flag timer has been set */
    /* Always multiply the delay by 2 as we compare the time with current time: we do not reduce */
    timer_info.delay     = OSTimeGet() + (delay * 2);        /* set timer delay */
    timer_info.timer_types.timer_ev.pevent    = pevent;       /* set timer event */
    timer_info.timer_types.timer_ev.msg_ev    = msg_ev;           /* set message */
    timer_info.timer_types.timer_ev.event_sent= FALSE;

    status = RTC_SetAlarm(&timer_info, &handle);
    if(IS_STATUS_OK(status))
    {
        *timer_id = handle;
    }

    RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "TimerSetTimerEx",
        "By %u delay %u handle 0x%X timer_index %u sta %u",
        OSGetTaskID(), timer_info.delay, handle, GET_TIMER_INDEX_FROM_HANDLE(handle), status));

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : SetAlarm
 *  Description   :
 *
 *  Parameters    :IN: delay, AlarmCallback
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
TAG SetAlarm(ULONG delay, ALARM_CALLBACK_FN AlarmCallback)
{
    TIMER timer_info= {0};
    ULONG handle;
    STATUS status = NOT_OK;

    RTC_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SetAlarm", "entry delay %u", delay));

    status = status; /* to satisfy PCLint */
    timer_info.timer_set = ALARM_FN; /* flag timer has been set */
    /* Always multiply the delay by 2 as we compare the time with current time: we do not reduce */
    timer_info.delay     = OSTimeGet() + (delay * 2);        /* set timer delay */
    timer_info.timer_types.AlarmCallback = AlarmCallback; /* set alarm function */

    status = RTC_SetAlarm(&timer_info, &handle);
    if(!(IS_STATUS_OK(status)))
    {
        handle = (ULONG)NULL;
    }

    RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "SetAlarm",
        "By %u delay %u handle 0x%X imer_index %u sta %u",
        OSGetTaskID(), timer_info.delay, handle, GET_TIMER_INDEX_FROM_HANDLE(handle), status));

    return((TAG)handle);
}

/*******************************************************************************
 *
 *  Function Name : SetAlarmPscCallback
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS SetAlarmPscCallback(const XDURATION time_offset, MW_ALARM_CALLBACK *PscAlarmCallback, MW_ALARM_TAG *alarm_tag)
{

    STATUS status = NOT_OK;
    TIMER timer_info = {0};
    ULONG handle;

    RTC_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SetAlarmPscCallback", "entry delay %u", time_offset));

    timer_info.timer_set = ALARM_PSC; /* flag timer has been set */
    /* Always multiply the delay by 2 as we compare the time with current time: we do not reduce */
    timer_info.delay     = (ULONG)(OSTimeGet() + (ULONG)(time_offset * 2));        /* set timer delay */
    timer_info.timer_types.timer_psc.PscAlarmCallback = *PscAlarmCallback; /* set alarm function */

    status = RTC_SetAlarm(&timer_info, &handle);

    if(IS_STATUS_OK(status))
    {
        *alarm_tag = (MW_ALARM_TAG)handle;
    }

    RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "SetAlarmPscCallback",
                "By %u delay %u handle 0x%X timer_index %u sta %u",
                OSGetTaskID(), timer_info.delay, handle, GET_TIMER_INDEX_FROM_HANDLE(handle), status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : CheckAlarmPsc
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS CheckAlarmPsc(XDURATION *remaining_time, MW_ALARM_CALLBACK **PscAlarmCallback,
                           MW_ALARM_TAG alarm_tag)
{
    USHORT timer_index = GET_TIMER_INDEX_FROM_HANDLE(alarm_tag);
    ULONG current_time;
    STATUS status = NOT_OK;

    current_time = OSTimeGet();

    if((f_alarm_list.alarm_list[timer_index].timer_set == ALARM_PSC) &&
       (f_alarm_list.alarm_list[timer_index].handle == (ULONG)alarm_tag))
    {
        if(current_time <= f_alarm_list.alarm_list[timer_index].delay)
        {
            *remaining_time = (XDURATION)((f_alarm_list.alarm_list[timer_index].delay - current_time) * 10);
        }
        else
        {
            *remaining_time = 0;
        }
        status = OK;
    }
    RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "CheckAlarmPsc",
            "By %u cur %u remain %u delay %u timer_index %u status %u",
            OSGetTaskID(),
            current_time,
            *remaining_time,
            f_alarm_list.alarm_list[timer_index].delay,
            timer_index,
            status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : CancelAlarmPsc
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS CancelAlarmPsc(MW_ALARM_TAG alarm_tag)
{
    USHORT timer_index = GET_TIMER_INDEX_FROM_HANDLE(alarm_tag);
    STATUS status = NOT_OK;

    OSEnterCritical();

    if((f_alarm_list.alarm_list[timer_index].timer_set == ALARM_PSC) &&
       (f_alarm_list.alarm_list[timer_index].handle == (ULONG)alarm_tag))
    {
        status = RTC_CancelAlarm((ULONG) alarm_tag);
    }
    else
    {
        RTC_MSG((CORE_SEVERITY_CRITICAL,  INS_FILE_LINE, "CancelAlarmPsc",
                    "By %u Could not cancel alarm 0x%X timer_index %u time is %u handle %u",
                    OSGetTaskID(),
                    alarm_tag,
                    timer_index,
                    f_alarm_list.alarm_list[timer_index].timer_set,
                    f_alarm_list.alarm_list[timer_index].handle));
    }

    OSExitCritical();

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : CancelAlarm
 *  Description   :
 *
 *  Parameters    : IN: handle
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CancelAlarm(TAG handle)
{
    USHORT timer_index = (((ULONG)handle) & TIMER_INDEX_OFFSET);

    OSEnterCritical();
    /* only task who creates timer may clear it */
    if((f_alarm_list.alarm_list[timer_index].timer_set == ALARM_FN) &&
       (f_alarm_list.alarm_list[timer_index].handle == (ULONG)handle))
    {
        (void)RTC_CancelAlarm((ULONG)handle);
    }
    else
    {
        RTC_MSG((CORE_SEVERITY_CRITICAL,  INS_FILE_LINE, "CancelAlarmPsc",
                    "By %u Could not cancel alarm 0x%X timer_index %u",
                    OSGetTaskID(), handle, timer_index));
    }

    OSExitCritical();
}

/*******************************************************************************
 *
 *  Function Name : RequestTimerTimeLeft
 *  Description   : returns the timeout period remaining on a specific timer
 *                  only the task who creates timer may request this information
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS TimerRequestTimeLeft (UBYTE source_id, ULONG timer_id, ULONG *time_left)
{
    STATUS status = OK;
    USHORT timer_index;

    source_id = source_id;
    OSEnterCritical();

    timer_index = GET_TIMER_INDEX_FROM_HANDLE(timer_id);

    if(IS_HANDLE_INVALID(timer_id))
    {
        status = NOT_OK;
    }
    else if(f_alarm_list.alarm_list[timer_index].handle == timer_id)
    {
        if(f_alarm_list.alarm_list[timer_index].timer_set == TIMER_EV)
        {
            *time_left = (f_alarm_list.alarm_list[timer_index].delay - OSTimeGet())/2;
        }
        else
        {
            status = TIMER_NOT_SET;
        }
    }
    else
    {
        ;
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TimerRequestTimeLeft",
                "timer_id 0x%X timer_index %u *time_left %u",
                timer_id, GET_TIMER_INDEX_FROM_HANDLE(timer_id), *time_left));

    OSExitCritical();
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : TimerClearTimerEx
 *  Description   : Frees a timer
 *
 *  Parameters    : source_id - caller thread id
 *                : timer_id - timer handle returned using TimerSetTimerEx
 *
 *  Changes       :
 *  Returns       : OK - if timer is cancelled  with RTC successfully
 *                : NOT_OK - An error occurred in setting timer
 ******************************************************************************/
STATUS TimerClearTimerEx (UBYTE source_id, ULONG timer_id)
{
    USHORT timer_index = GET_TIMER_INDEX_FROM_HANDLE(timer_id);
    STATUS status = OK;

    source_id = source_id;
    OSEnterCritical();
    /* only task who creates timer may clear it */
    if(f_alarm_list.alarm_list[timer_index].timer_set == TIMER_EV)
    {
        status = RTC_CancelAlarm(timer_id);
    }
    else
    {
        RTC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "TimerClearTimerEx",
                    "By %u Could not cancel alarm %u timer_index %u",
                    OSGetTaskID(),timer_id, GET_TIMER_INDEX_FROM_HANDLE(timer_id)));
    }


    OSExitCritical();

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : UpdateTimers
 *  Description   : This function checks the least timer delay with current time
 *                  and fires the timer if reached. And then removes the timer
 *                  from the list
 *                  NB This function needs to be called every 20ms
 *
 *  Parameters    : None
 *  Changes       : fires the timers which are expired
 *  Returns       : None
 *
 ******************************************************************************/
static void UpdateTimers(void)
{
    LONG                abs_sec_timeout;
    ULONG               current_time;
    static ULONG no_posts_failed = 0;
    EV_PL_TIMER_TIMEOUT timer_payload;
    TIMER               *timer_info = NULL;
    USHORT              timer_index;
    STATUS              status = OK;

    RTC_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "UpdateTimers", "Entry 0x%X status %u", f_alarm_list.alarm_list_sort_head, status));

    /* TBD: need to check whether we need to introduce a statement in RTc or ignore PCLint warning */
    no_posts_failed = no_posts_failed;
    /* go over the absolute alarm list and get timeout of the first element in the list */
    timer_index = f_alarm_list.alarm_list_sort_head;
    /* Status check removed as to proceed with other timers when event posting fails */
    while(timer_index != END_OF_LIST)
    {
        current_time = OSTimeGet(); /* we can change this to get time only once outside for loop: wat do u say ? */
        timer_info = &(f_alarm_list.alarm_list[timer_index]);

        status = RTC_GetTimeDifference(current_time,
                                       timer_info->delay,
                                       &abs_sec_timeout);

        RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "UpdateTimers",
                    "RtcTask timer_index %u Absolute time arrived for alarm handle 0x%x, nex %u prev %u diff %ld timer %u delay %u",
                        timer_index,
                        timer_info->handle,
                        f_alarm_list.alarm_list_sort_next[timer_index],
                        f_alarm_list.alarm_list_sort_prev[timer_index],
                        abs_sec_timeout,
                        timer_info->timer_set,
                        timer_info->delay));
        if((IS_STATUS_OK(status)) && (abs_sec_timeout <= 0))
        {
            RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "UpdateTimers",
                        "Absolute time arrived for timer_index %u alarm handle 0x%X, diff %ld timer %u delay %u",
                            timer_index,
                            timer_info->handle,
                            abs_sec_timeout,
                            timer_info->timer_set,
                            timer_info->delay));

            /* execute callback and delete the alarm */
            switch (timer_info->timer_set)
            {
                case TIMER_EV:
                {
                    if(timer_info->timer_types.timer_ev.event_sent == FALSE)
                    {
                        timer_payload.TimerId = timer_info->handle;
                        status = OSQEasyPost (&timer_payload,sizeof(EV_PL_TIMER_TIMEOUT),
                                         timer_info->timer_types.timer_ev.pevent,
                                         DUMMY_SOURCE_ID,
                                         DUMMY_DESTINATION_ID,
                                         timer_info->timer_types.timer_ev.msg_ev);
                        if(status == OK)
                        {
                            timer_info->timer_types.timer_ev.event_sent = TRUE;
                            timer_info->timer_set = NOT_SET;
                        }
                        else
                        {
                            no_posts_failed++;  /* count number of times post failed */
                                            /* used only for debugging purposes */
                        }
                    }
                }
                    break;

                case ALARM_FN:
                {
                            /* call function */
                    ((ALARM_CALLBACK_FN)timer_info->timer_types.AlarmCallback)((void *)timer_info->handle);
                            /* release timer resource immediately */
                            timer_info->timer_set = NOT_SET;
                }
                    break;

                case ALARM_PSC:
                {
                    /* call PSC function with alarm tag */
                    (*timer_info->timer_types.timer_psc.PscAlarmCallback)((ULONG)timer_info->handle);
                    /* release timer resource immediately */
                    timer_info->timer_set = NOT_SET;
                }
                    break;

                case TIMER_USER_DATA:
                {
                    /* call PSC function with alarm tag */
                    (*timer_info->timer_types.timer_user_data.timer_callback)
                            (timer_info->handle,
                             timer_info->timer_types.timer_user_data.user_data);
                    /* release timer resource immediately */
                    timer_info->timer_set = NOT_SET;
                }
                    break;

                default:
                    break;
            }

            RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "UpdateTimers",
                        "timer_info->handle 0x%X timer_index %u no_posts_failed %u",
                         timer_info->handle,
                         timer_index,
                         no_posts_failed));

            if(timer_info->timer_set == NOT_SET)
            {
                status = RTC_CancelAlarm(timer_info->handle);
                /* start from the beginning of the list.*/
                timer_index = f_alarm_list.alarm_list_sort_head;
            }
            else
            {
                /* This should enter only when there is a OSQEasyPost failure */
                /* This should be resolved next time when this function is called atleast */
                timer_index = f_alarm_list.alarm_list_sort_next[timer_index];
            }
        }
        else
        {
            break;
        }
    }

    RTC_MSG((CORE_SEVERITY_EXIT,  INS_FILE_LINE, "UpdateTimers", "Exit"));
    no_posts_failed = no_posts_failed;/* For the sake of PCLint */
}

/*******************************************************************************
 *
 *  Function Name : CORE_HandleRebootEMM
 *  Description   : This function checks the least timer delay with current time
 *                  and fires the timer if reached. And then removes the timer
 *                  from the list
 *                  NB This function needs to be called every 20ms
 *
 *  Parameters    : None
 *  Changes       : Reboots the STB after receiving Reset EMM
 *  Returns       : None
 *
 ******************************************************************************/
void CORE_HandleRebootEMM(void)
{
    static HANDLE f_config_doc_alarm = NULL;
    USHORT reboot_time, reboot_time_in_ticks;
    
    reboot_time = CLIENT_GetEMMRebootWaitTime();
    
    /* Converting the seconds to ticks */ 
    reboot_time_in_ticks = reboot_time * TIMER_TICKS_PER_SEC;
    
    f_config_doc_alarm = CORE_SetAlarm(reboot_time_in_ticks, RebootOnEMMCallback);
}

static void RebootOnEMMCallback(void *vPtr)
{
    vPtr = vPtr; /*Just to keep the compilers and pc lint mouth shut*/
    
    /* Alarm expired. Reboot the STB now */
    HDIResetSTB();
}

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
/*******************************************************************************
 *
 *  Function Name : CreateUlongSharedMemory
 *  Description   : This created shared memory
 *
 *  Parameters    : [out]shared_var - shared memory variable
 *                  [in] var_name   - shared memory name
 *  Returns       : None
 *
 ******************************************************************************/
#ifdef ENABLE_ANDROID_SUPPORT
static void CreateSharedMemory(void **shared_var, char *var_name, ULONG size)
{
    int fd = -1;

    if(NULL == *shared_var)
    {
        fd = android_shm_open((const char*)var_name, size, true);
        if(fd == -1)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CreateSharedMemory",
                                    "Error opening file %s for writing", var_name));
            return;
        }

        *shared_var = (ULONG *)mmap(0, size, (int)((uint32_t)PROT_READ | (uint32_t)PROT_WRITE), MAP_SHARED, fd, 0);
        if(MAP_FAILED == *shared_var)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CreateSharedMemory",
                                    "Error mmapping the file %s", var_name));
        }
        else
        {
            memset(*shared_var,0x00,size);
        }
    }
}
#else
static void CreateSharedMemory(void **shared_var, char *var_name, ULONG size)
{
    int fd = -1;

    if(NULL == *shared_var)
    {
        mode_t l_mode = (mode_t)((uint32_t)S_IRUSR | (uint32_t)S_IWUSR | (uint32_t)S_IXUSR |
                        (uint32_t)S_IRGRP | (uint32_t)S_IWGRP | (uint32_t)S_IXGRP |
                        (uint32_t)S_IROTH | (uint32_t)S_IWOTH | (uint32_t)S_IXOTH);
        fd = shm_open(var_name, (int)((uint32_t)O_RDWR | (uint32_t)O_CREAT), l_mode);
        if(fd == -1)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CreateSharedMemory",
                                    "Error opening file %s for writing", var_name));
            return;
        }
        ftruncate(fd, (off_t)size);

        *shared_var = (ULONG *)mmap(0, size, (int)((uint32_t)PROT_READ | (uint32_t)PROT_WRITE), MAP_SHARED, fd, 0);
        if(MAP_FAILED == *shared_var)
        {
            close(fd);
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CreateSharedMemory",
                                    "Error mmapping the file %s", var_name));
        }
        else
        {
            memset(*shared_var,0x00,size);
        }
    }
}
#endif
#endif

#ifdef ENABLE_AUTOMATIC_KEY_POSTING

/*******************************************************************************
 *
 *  Function Name : EnableAutoKeyPosting
 *  Description   :This function is used to Enable/Disable Auto Key Posting
 *
 *  Parameters    :BOOLEAN enable_key_posting
 *  Changes       :
 *  Returns       :None
 *
 ******************************************************************************/
void EnableAutoKeyPosting (BOOLEAN enable_key_posting)
{
    UBYTE err;
    {
        OSSemPend(auto_key_post_semaphore, OS_NO_TIMEOUT, &err);
        enable_auto_key_posting = enable_key_posting;
        if(enable_key_posting)
        {
            old_rtc_ms_ticks = OSTimeGet();
            auto_key_posting = auto_key_posting_head;
            milli_second_count = 0;
            test_iteration = 0;
        }
        RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "EnableAutoKeyPosting", "Auto Key Posting %s",enable_auto_key_posting?"ENABLED":"DISABLED"));

#if defined (FEATURE_CMAF_2_0)
        syslog(LOG_INFO, "AUTO KEY POSTING %s",enable_auto_key_posting?"ENABLED":"DISABLED");
#endif /* FEATURE_CMAF_2_0 */       

        OSSemPost(auto_key_post_semaphore);
    }
}

/*******************************************************************************
 *
 *  Function Name : GetAutoKeyPostingState
 *  Description   :This function returns the Auto Key Posting State
 *
 *  Parameters    :None
 *  Changes       :
 *  Returns       :TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN GetAutoKeyPostingState(void)
{
    return enable_auto_key_posting;
}

#if defined(CDI) && defined (ENABLE_AUTOMATIC_KEY_POSTING_FILE_IMPLEMENTATION)

/*******************************************************************************
 *
 *  Function Name : StartAutoKeyConfigTimer
 *  Description   :This function starts AutoKeyConfig Timer
 *
 *  Parameters    :None
 *  Changes       :
 *  Returns       :None
 *
 ******************************************************************************/
void StartAutoKeyConfigTimer(ULONG msg_ev)
{
    ULONG delay;
    delay = AUTO_KEY_CONFIG_TIMEOUT_IN_MS;

    if(OK != TimerSetTimerEx(&auto_key_config_timer_id,
                           delay,
                           LSD_EV_QUEUE,
                           LSD_TASK,
                           LSD_TASK,
                           msg_ev))
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StartAutoKeyConfigTimer",
                                    "Failed to set AutoKeyConfig Timer"));
        }

}

/*******************************************************************************
 *
 *  Function Name : AutoKeyConfigTimerProc
 *  Description   :Proc to execute on timeout of AutoKeyConfigTimer
 *
 *  Parameters    :_in_ TAG user_data
 *  Changes       :
 *  Returns       :None
 *
 ******************************************************************************/
void AutoKeyConfigTimerProc(ULONG msg_ev)
{
    ReadAutoKeyConfigHeader();
    StartAutoKeyConfigTimer(msg_ev);
}

#endif

#endif /* ENABLE_AUTOMATIC_KEY_POSTING */

#ifdef SET_TIME_IN_KERNEL
static void RTC_SetBuildTimeInKernel()
{
    struct tm tm = {0};
    time_t t = 0;
    char *s = __DATE__" 00:00:00";

    /* Formatting the build time to tm structure */
    if (strptime(s, "%b %d %Y %H:%M:%S", &tm) != NULL)
    {
        tm.tm_isdst = -1;
    }
    t = mktime(&tm);

    RTC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RTC_SetBuildTimeInKernel", "Calling OSTimeSet with %ld ", t));

    (void) OSTimeSet(t);
}
#endif /* SET_TIME_IN_KERNEL */

/*******************************************************************************
 *
 *  Function Name : CORE_SetVGDRMTimeToRTC
 *  Description   : Set the time to kernal based on drm epoch time value.
 *  Parameters    :  drm_epoch_time (It is the number of seconds that have elapsed since
 00:00:00 Thursday, 1 January 1970, Coordinated Universal Time (UTC))
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void CORE_SetVGDRMTimeToRTC(time_t drm_epoch_time)
{
    time_t system_epoch_time;
    struct tm *time_now;
    NDS_TIME nds_time = {0};

    if( FALSE == rtc_initialised_flag )
    {
        time_now = gmtime(&drm_epoch_time);
        nds_time.mutc = (ULONG)((time_now->tm_hour * 3600)
                         + (time_now->tm_min * 60)
                         + (time_now->tm_sec));

        /* calculate the mjd from the year, month and day  */
        YMDToMjd( &(nds_time.mjd),
                  (USHORT)(time_now->tm_year),
                  (UBYTE)(time_now->tm_mon),
                  (UBYTE)(time_now->tm_mday) );

        SetNewRTCTime(nds_time.mjd,
                      nds_time.mutc,
                      RTC_SOURCE_VGDRM);

        RTC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CORE_SetVGDRMTimeToRTC", "drm epoch time %ld", drm_epoch_time));
    }
    else
    {
        RTC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CORE_SetVGDRMTimeToRTC", "drm epoch time not updated"));
    }

}

/*******************************************************************************
 *
 *  Function Name : RtcTask
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void RtcTask(void *pdata)
{
    UBYTE os_err;
    ULONG tick = 0;
    ULONG timer_tick = MAX_ULONG_VALUE;
    ULONG old_ticks = 0;
    ULONG ticks_elapsed = 0;
    UBYTE time_elapsed_mask;
    BOOLEAN WdogEnabled = FALSE;
    BOOLEAN first_half_second = TRUE;
    OS_STATUS os_status;
#ifdef FEATURE_CMAF_2_0
    GfxKeyEventInfo keyInfo;
#endif

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
    char *name = "CMCF_Time_Information";

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RtcTask",
                        "Opening shared memory : %s", name));
    CreateSharedMemory(((void**)&f_mpf_shared_time_info), name,sizeof(TIME_RELATED_INFO));
#endif /* ENABLE_MULTI_PROCESS_FRAMEWORK */

    /*Remove warnings as parameter pdata is only required for uniform signature*/
    pdata = pdata;

    OSSemPend(task_sync_sem, OS_NO_TIMEOUT, &os_err);
    OSSemPost(task_sync_sem);

#ifdef SET_TIME_IN_KERNEL
    RTC_SetBuildTimeInKernel();
#endif /* SET_TIME_IN_KERNEL */

    if ( (TargetIsProduct( ) != FALSE) &&
        (HDIWatchdogEnable() == OK)     )
    {
        WdogEnabled = TRUE;
    }

#ifdef ENABLE_AUTOMATIC_KEY_POSTING
    auto_key_post_semaphore = OSSemCreate(1);
    auto_key_capture_semaphore = OSSemCreate(1);
    auto_key_posting_head = NULL;
#endif /* ENABLE_AUTOMATIC_KEY_POSTING */

    old_ticks = OSTimeGet(); /* Initialiseold_ticks */

    for (;;)
    {
        time_elapsed_mask = RTC_CLEARED_FLAG;

        OSTimeDly(1);
        new_ticks = OSTimeGet();
        if (new_ticks >= old_ticks)
        {
            ticks_elapsed = (new_ticks - old_ticks);
        }
        else
        {
            ticks_elapsed = ((ULONG)(-1) - old_ticks) + new_ticks;
        }
        old_ticks = new_ticks; /* Record old_ticks for next time round the loop */

        tick += ticks_elapsed;

        /* update the ticks counter to calculate time in milliseconds */
        rtc_ms_ticks += ticks_elapsed;

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
        f_mpf_shared_time_info->milli_seconds_offset = rtc_ms_ticks * NUM_OF_MILLI_SECONDS_PER_TICK;
#endif /* ENABLE_MULTI_PROCESS_FRAMEWORK */

#ifdef ENABLE_AUTOMATIC_KEY_POSTING
        milli_second_count = (new_ticks - old_rtc_ms_ticks) * NUM_OF_MILLI_SECONDS_PER_TICK;
#endif /* ENABLE_AUTOMATIC_KEY_POSTING */

        if (tick >= NUM_OF_TICKS_PER_HALF_SECOND) /* every 1/2 second */
        {
            tick -= NUM_OF_TICKS_PER_HALF_SECOND;
            if ( first_half_second != FALSE )
            {
                first_half_second = FALSE;

                if(WdogEnabled == TRUE)
                {
                    (void) HDIWatchdogKick();
                }
            }
            else
            {
                first_half_second = TRUE;

                time_elapsed_mask |= RTC_SECOND_FLAG;

                if(WdogEnabled == TRUE)
                {
                    (void) HDIWatchdogKick();
                }

                OSEnterCritical();
                rtc_time_utc.sec++;

                /* reset the millisecond ticks counter every second */
                rtc_ms_ticks -= NUMBER_OF_OS_TICKS_PER_SECOND;
#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
                f_mpf_shared_time_info->milli_seconds_offset = rtc_ms_ticks * NUM_OF_MILLI_SECONDS_PER_TICK;
#endif /* ENABLE_MULTI_PROCESS_FRAMEWORK */

                rtc_time.mutc++; /* update Modified UTC */
                rtc_time.mutc %= END_OF_DAY;

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
                f_mpf_shared_time_info->utc_time++;
                f_mpf_shared_time_info->local_time++;
                RTC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RtcTask",
                                "RTCTask Updated utc_time %u milli %u local_time %u init flag 0x%X",
                                f_mpf_shared_time_info->utc_time,
                                f_mpf_shared_time_info->milli_seconds_offset,
                                f_mpf_shared_time_info->local_time,
                                rtc_seconds_offset.initialised));
#endif /* ENABLE_MULTI_PROCESS_FRAMEWORK */

                if (rtc_time_utc.sec >= SECONDS_IN_MINUTE)
                {
                    rtc_time_utc.min++;
                    rtc_time_utc.sec -= SECONDS_IN_MINUTE;
                    time_elapsed_mask |= RTC_MINUTE_FLAG;
                    if (rtc_time_utc.min >= MINUTES_IN_HOUR)
                    {
                        rtc_time_utc.hour++;
                        rtc_time_utc.min -= MINUTES_IN_HOUR;
                        time_elapsed_mask |= RTC_HOUR_FLAG;
                        if (rtc_time_utc.hour >= HOURS_IN_DAY )
                        {
                            rtc_time.mjd++;
                            rtc_time_utc.hour -= HOURS_IN_DAY;
                            time_elapsed_mask |= RTC_DAY_FLAG;
                        }
                    }
                }
                OSExitCritical();
            }
        }

/* ULive00854217 */
#ifdef SW_WATCHDOG_SUPPORT
        if (time_elapsed_mask & RTC_SECOND_FLAG)
        {
#ifdef ENABLE_STACK_PROFILING
           if ((MonitorStackOverflow() == TRUE)||(stack_overflow_status == TRUE))
           {
              printf("[Aj]: !!!STACK OVERFLOW SUSPECTED - CAUSING ASSERT!!!\n");
              assert(0);
           }
#else
           SW_WDT_MonitorAllTaskEverySecond ( );
#endif
        }
#endif /* SW_WATCHDOG_SUPPORT */

        if ((time_elapsed_mask & RTC_SECOND_FLAG) &&
            (rtc_enabled_events & RTC_SECOND_EVENT))
        {
            /* send second event to Application  */
            OSQEasyPost (NULL, 0, APP_EV_QUEUE, SVM_TASK,
                    APP_TASK, EV_TICK_SECOND);
        }

        if ((time_elapsed_mask & RTC_MINUTE_FLAG) &&
                (rtc_enabled_events & RTC_MINUTE_EVENT))
        {
            /* send minute event to Application  */
            OSQEasyPost ( NULL, 0, APP_EV_QUEUE, SVM_TASK,
                    APP_TASK, EV_TICK_MINUTE);
        }

        /* MDM component needs to be notified for each minute for rescue timer handling.
         * MDM will be taking this time as a reference and will check whether any features
         * (TNL,CHL) are stopped. If it is stopped, using this timer, the same feature will be
         * re-started again */
#if defined(ENABLE_MDM_THUMBNAIL_SUPPORT) || defined(ENABLE_MDM_CHANNELLOGO_SUPPORT)
        if(time_elapsed_mask & RTC_MINUTE_FLAG)
        {
            MDM_CTRL_PostTimerMsg( );
        }
#endif /* ENABLE_MDM_THUMBNAIL_SUPPORT || ENABLE_MDM_CHANNELLOGO_SUPPORT*/
#ifdef ENABLE_MEM_STATS
        if(time_elapsed_mask & RTC_MINUTE_FLAG)
        {
            SvmPeriordicMemStats( );
        }
#endif /* ENABLE_MEM_STATS  */

#ifdef ENABLE_AUTOMATIC_KEY_POSTING
        if ((GetAutoKeyPostingState() == TRUE) && (auto_key_posting != NULL))
            {
                UBYTE err;

                OSSemPend(auto_key_post_semaphore, OS_NO_TIMEOUT, &err);

                if(milli_second_count >= auto_key_posting->delay_in_milli_seconds)
                {
                        if(auto_key_posting == auto_key_posting_head)
                        {
                            test_iteration++;
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RtcTask","Automatic Key Posting Iteration: %lu",
                                    test_iteration));
#if defined (FEATURE_CMAF_2_0)
                            syslog(LOG_INFO, "Automatic Key Posting Iteration: %u",test_iteration);
#endif /* FEATURE_CMAF_2_0 */
                        }


#ifndef LONG_REPEAT_KEY_SUPPORT
#ifndef ADVANCE_KEY_EVENT
                        PL_KEY key_payload;

                        key_payload.time = OSTimeGet();  /* record time of key press */
                        OSQEasyPost(&key_payload, sizeof(key_payload), APP_EV_QUEUE,
                                             OSGetTaskID(), APP_TASK, auto_key_posting->key_value);
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RtcTask","%s %u",
                            GetDebugKeyName(auto_key_posting->key_value),key_payload.time));
#else
                        PL_KEY_HCI pl_key_hci_auto_key_post;

                        pl_key_hci_auto_key_post.key_event = auto_key_posting->key_value;
                        pl_key_hci_auto_key_post.input_source = IR_REMOTE;

                        pl_key_hci_auto_key_post.key_state = KEY_DOWN;
                        pl_key_hci_auto_key_post.time = OSTimeGet();  /* record time of KEY_DOWN */
#ifdef FEATURE_CMAF_2_0
                        keyInfo.event = EV_KEY_HCI;
                        keyInfo.payload = (void *)&pl_key_hci_auto_key_post;
                        keyInfo.payload_size = sizeof(pl_key_hci_auto_key_post);
                        keyInfo.key_origin = KEY_ORIGIN_AUTO;

                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RtcTask: invoking APIGFXKeyEvent_NofityEvent(1) with event:"," 0x%0x @ pl_key_hci_auto_key_post.time: %d",
                            EV_KEY_HCI,pl_key_hci_auto_key_post.time));

                        APIGFXKeyEvent_NofityEvent(&keyInfo);
#else
                        KH_HandleKey(EV_KEY_HCI, (void *)&pl_key_hci_auto_key_post, sizeof(pl_key_hci_auto_key_post), KEY_ORIGIN_AUTO);
#endif
                        pl_key_hci_auto_key_post.key_state = KEY_UP;
                        pl_key_hci_auto_key_post.time = OSTimeGet();  /* record time of KEY_UP */

                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RtcTask: invoking APIGFXKeyEvent_NofityEvent(2) with event:"," 0x%0x @ pl_key_hci_auto_key_post.time: %d",
                            EV_KEY_HCI,pl_key_hci_auto_key_post.time));
#ifdef FEATURE_CMAF_2_0
                        APIGFXKeyEvent_NofityEvent(&keyInfo);
#else
                        KH_HandleKey(EV_KEY_HCI, (void *)&pl_key_hci_auto_key_post, sizeof(pl_key_hci_auto_key_post), KEY_ORIGIN_AUTO);
#endif
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RtcTask","%s %u",
                            GetDebugKeyName(pl_key_hci_auto_key_post.key_event),pl_key_hci_auto_key_post.time));
#endif

#else
                        PL_KEY_HCI pl_key_hci_auto_key_post;

                        /* If driver does not support this functionality, CORE will generate the
                                            * DOWN and UP key notification for the pressed KEY
                                        */
                        pl_key_hci_auto_key_post.key_event = auto_key_posting->key_value;
                        pl_key_hci_auto_key_post.input_source = IR_REMOTE;

                        pl_key_hci_auto_key_post.key_state = KEY_DOWN;
                        pl_key_hci_auto_key_post.time = OSTimeGet();  /* record time of KEY_DOWN */

#ifdef FEATURE_CMAF_2_0
                        keyInfo.event = EV_KEY_HCI;
                        keyInfo.payload = (void *)&pl_key_hci_auto_key_post;
                        keyInfo.payload_size = sizeof(pl_key_hci_auto_key_post);
                        keyInfo.key_origin = KEY_ORIGIN_AUTO;

                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RtcTask: invoking APIGFXKeyEvent_NofityEvent(1) with event: "," 0x%0x pl_key_hci_auto_key_post.time: %d",
                            EV_KEY_HCI,pl_key_hci_auto_key_post.time));

                        APIGFXKeyEvent_NofityEvent(&keyInfo);
#else
                        OSQEasyPost(&pl_key_hci_auto_key_post, sizeof(pl_key_hci_auto_key_post), APP_EV_QUEUE,
                                             OSGetTaskID(), APP_TASK, EV_KEY_HCI);
#endif

                        pl_key_hci_auto_key_post.key_state = KEY_UP;
                        pl_key_hci_auto_key_post.time = OSTimeGet();  /* record time of KEY_UP */

#ifdef FEATURE_CMAF_2_0
                        keyInfo.event = EV_KEY_HCI;
                        keyInfo.payload = (void *)&pl_key_hci_auto_key_post;
                        keyInfo.payload_size = sizeof(pl_key_hci_auto_key_post);
                        keyInfo.key_origin = KEY_ORIGIN_AUTO;

                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RtcTask: invoking APIGFXKeyEvent_NofityEvent(1) with event: ","0x%0x, pl_key_hci_auto_key_post.time: %d",
                            EV_KEY_HCI,pl_key_hci_auto_key_post.time));

                        APIGFXKeyEvent_NofityEvent(&keyInfo);
#else
                        OSQEasyPost(&pl_key_hci_auto_key_post, sizeof(pl_key_hci_auto_key_post), APP_EV_QUEUE,
                                             OSGetTaskID(), APP_TASK, EV_KEY_HCI);
#endif
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RtcTask","%s %u",
                            GetDebugKeyName(pl_key_hci_auto_key_post.key_event),pl_key_hci_auto_key_post.time));
#endif

                        old_rtc_ms_ticks = new_ticks;
#if defined (FEATURE_CMAF_2_0)
                        syslog(LOG_INFO, "@ %lu (in ticks) Posting: Key: %s (0x%x), delay_in_ms: %lu",OSTimeGet(),GetDebugKeyName(pl_key_hci_auto_key_post.key_event),pl_key_hci_auto_key_post.key_event, auto_key_posting->delay_in_milli_seconds);
#endif /* FEATURE_CMAF_2_0 */
                        milli_second_count = 0;
                        auto_key_posting = auto_key_posting->next;
                }
                OSSemPost(auto_key_post_semaphore);
                if((test_iteration == num_of_test_iterations) && (auto_key_posting == auto_key_posting_head))
                {
                    EnableAutoKeyPosting(FALSE);
                }
            }
#endif /* ENABLE_AUTOMATIC_KEY_POSTING */

#ifdef ENABLE_EVENT_PROFILING
        if(time_elapsed_mask & RTC_SECOND_FLAG)
        {
            CheckAnyEventIsTakingMoreTime();
        }
#endif /* ENABLE_EVENT_PROFILING */
        if (rtc_enabled_events & RTC_ALARM_EVENT)
        {
            if (rtc_alarm_call_timeout > ticks_elapsed)
            {
                rtc_alarm_call_timeout -= ticks_elapsed;
            }
            else
            {
                rtc_alarm_call_timeout = 0;

                /* send alarm event to application */
                os_status = OSQEasyPost(NULL, 0, APP_EV_QUEUE, OSGetTaskID(),
                                        APP_TASK, EV_ALARM_CALL);

                /* CQ280075:Resetting the flag only if OSQEasyPost succeeds
                 * a preventive measure from EPG getting stuck when EPG queue overflows
                 */
                if(os_status == OS_NO_ERR)
                {
                    rtc_enabled_events &= (UBYTE)(~RTC_ALARM_EVENT);
                }
            }
        }

        if(timer_tick == MAX_ULONG_VALUE)
        {
            /* This if must be entered only once or else during wrap around */
            /*
             * This is to make sure that timers are always fired for every 2 ticks.
             * The reason adding this check is, on boot up sometimes its observed that
             * ticks_elapsed comes as max value which means there is a diff between
             * OS start time RTC start time.
             */
            timer_tick = 1; /* which is nothing but teh first tick */
        }
        else
        {
        timer_tick += ticks_elapsed;
        }

        if (timer_tick >= NUM_OF_TICKS_PER_20ms)
        {
            timer_tick -= NUM_OF_TICKS_PER_20ms;
            UpdateTimers();
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : AddSecondsToNdsTime
 *  Description   : Adds seconds to the time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *                    seconds
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
void SetLocalTimeOffsetSeconds(LONG seconds)
{
    UBYTE err;
#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
    LONG offset_seconds = 0;
#endif

    OSSemPend(rtc_offset_semaphore, 0, &err);    /*pend for ever will only return when available */
    rtc_seconds_offset.offset.seconds_offset = seconds;
    rtc_seconds_offset.initialised |=RTC_OFFSET_INITIALISED;
#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
    /* Reset Local time whenver offset is set */
    (void)GetOffsetNew(&rtc_time, &offset_seconds);
    f_mpf_shared_time_info->local_time = f_mpf_shared_time_info->utc_time + offset_seconds;

   /* For some strange reason, we have not acquired TOT & we are relying on the value set by Application,
    * so assume the current offset & next offset are all same. Also, to keep math simple, mention the
    * the daylight change time = a large date:22-Apr-2030; & mutc=0 */
    f_mpf_shared_time_info->offset               = seconds;
    f_mpf_shared_time_info->next_offset          = seconds;
    f_mpf_shared_time_info->dst_change_timestamp = MAX_LARGE_VALUE_FOR_DAYLIGHT_SAVINGS;
#endif
    OSSemPost(rtc_offset_semaphore);

    RTC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetLocalTimeOffsetSeconds", "offset:%d",
             seconds));
}

/*******************************************************************************
 *
 *  Function Name : SetNewRtcOffset( )
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void SetNewRtcOffset(TIME_OFFSET *seconds_offset)
{
    UBYTE err;
#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
    LONG offset_seconds = 0;
     NDS_TIME nds_time;
    OSSemPend(rtc_time_semaphore, OS_NO_TIMEOUT, &err);    /* pend until available */
#endif

    OSSemPend(rtc_offset_semaphore, 0, &err);  /*pend for ever will only return when available*/
    rtc_seconds_offset.offset.time_offset.offset = seconds_offset->offset;
    rtc_seconds_offset.offset.time_offset.next_offset = seconds_offset->next_offset;
    rtc_seconds_offset.offset.time_offset.time_of_change_mutc = seconds_offset->time_of_change_mutc;
    rtc_seconds_offset.offset.time_offset.time_of_change_mjd = seconds_offset->time_of_change_mjd;
    rtc_seconds_offset.offset.time_offset.polarity = seconds_offset->polarity;
    rtc_seconds_offset.initialised |=RTC_OFFSET_INITIALISED;
    rtc_seconds_offset.initialised |=RTC_TIME_OF_CHANGE_INITIALISED;

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
    GetOffsetNew(&rtc_time,&offset_seconds);
    f_mpf_shared_time_info->local_time    = f_mpf_shared_time_info->utc_time + offset_seconds;
    f_mpf_shared_time_info->offset        = seconds_offset->offset;
    f_mpf_shared_time_info->next_offset   = seconds_offset->next_offset;
    if (  seconds_offset->polarity == NEGATIV )
    {
        f_mpf_shared_time_info->offset       = ( f_mpf_shared_time_info->offset * (-1));
        f_mpf_shared_time_info->next_offset  = ( f_mpf_shared_time_info->next_offset * (-1));
    }

    nds_time.mjd = seconds_offset->time_of_change_mjd;
    nds_time.mutc = seconds_offset->time_of_change_mutc;
    f_mpf_shared_time_info->dst_change_timestamp = ConvertNdsTimeToTimeStamp(&nds_time);
#endif

    OSSemPost(rtc_offset_semaphore);
#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
    OSSemPost(rtc_time_semaphore);
#endif

    RTC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetNewRtcOffset", "offset:%d; next_offset:%d; mjd:%d; mutc:%d; poloarity:%d",
             seconds_offset->offset,seconds_offset->next_offset,seconds_offset->time_of_change_mjd,
             seconds_offset->time_of_change_mutc,seconds_offset->polarity));

}

/*******************************************************************************
 *
 *  Function Name : RTCSetSecondsInitialised( )
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void SetRtcCountryInitialised(void)
{
    rtc_seconds_offset.initialised |= RTC_COUNTRY_INITIALISED;
}

/*******************************************************************************
 *
 *  Function Name : CORE_SetAlarm
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

/*******************************************************************************
 *
 *  Important Note : Whoever calls this function should ensure it updates
 *  the NUM_OF_TIMERS defined in rtc.h according to the usage
 *
 ******************************************************************************/

TAG CORE_SetAlarm(ULONG delay, ALARM_CALLBACK_FN AlarmCallback)
{
    TAG return_handle = NULL;

    return_handle = SetAlarm(delay, AlarmCallback);

    if(return_handle == NULL)
    {
        RTC_MSG((CORE_SEVERITY_CRITICAL,  INS_FILE_LINE, "CORE_SetAlarm",
                            "return_handle is 0x%X", return_handle));
    }

    return(return_handle);
}

/****************************************************************************
 *  Function Name       : SetTimerCallbackWithUserData
 ****************************************************************************/
 /*!
 *  \brief                 This function sets the alarm with user data and
 *                         returns an unique handle
 *
 *  \param[In]             delay     - Delay set in milli sec
 *                                    [the least resolution is 20ms & also the
 *                                     delay must be in multiple of 20ms]
 *  \param[In]             user_data - User data to be returned in the
 *                                     registered callback by client.
 *  \param[In]             callback  - Callback to be registered by client
 *                                     which will be fired when timer elapses
 *  \param[Out]            timer_id  - Timer id value returned during Set &
 *                                     same will be returned to client in
 *                                     callback when timer elapses
 *
 *  \return                 STATUS
 *                          OK - success,
 *                          TIMER_NOT_SET - max timers are used,
 *                          NOT_OK - unknown error,
 *                          ILLEGAL_PARAMETER - Invalid Parameter
 *                                     (If timer id or Callback is a NULL pointer)
 *
 ********************************************************************************/
STATUS SetTimerCallbackWithUserData(ULONG delay,
                                    TAG user_data,
                                    API_TIMER_CALLBACK timer_callback,
                                    ULONG *timer_id)
{
    TIMER timer_info = {0};
    STATUS status = NOT_OK;

    RTC_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SetTimerCallbackWithUserData",
                                                "entry delay %u", delay));

    status = status; /* to satisfy PCLint */
    /* flag timer has been set */
    timer_info.timer_set = TIMER_USER_DATA;
    /* set timer delay */
    /* divide the time by 10ms. So that the delay will be set in ticks */
    timer_info.delay     = OSTimeGet() + (delay / NUM_OF_MILLI_SECONDS_PER_TICK);
    /* set alarm function & store data */
    timer_info.timer_types.timer_user_data.timer_callback = timer_callback;
    timer_info.timer_types.timer_user_data.user_data = user_data;

    status = RTC_SetAlarm(&timer_info, timer_id);

    RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "SetTimerCallbackWithUserData",
                                    "By %u delay %u handle 0x%X Timer_index %u sta %u",
                                     OSGetTaskID(),
                                     timer_info.delay,
                                     *timer_id,
                                     GET_TIMER_INDEX_FROM_HANDLE(*timer_id),
                                     status));

    return(status);
}

/****************************************************************************
 *  Function Name       : CancelAlarmWithUserData
 ****************************************************************************/
 /*!
 *  \brief                 This function is used to cancel a timer that was already
 *                         set using SetTimerCallbackWithUserData.
 *
 *  \param[In]             timer_id  - timer id to eb cancelled
 *
 *  \return                 STATUS
 *                          OK - success,
 *                          TIMER_NOT_SET - timer is not set,
 *                          NOT_OK - unknown error,
 *
 ********************************************************************************/
STATUS CancelAlarmWithUserData(ULONG handle)
{
    STATUS status = TIMER_NOT_SET;
    USHORT timer_index = (handle & TIMER_INDEX_OFFSET);

    OSEnterCritical();
    /* only task who creates timer may clear it */
    if((f_alarm_list.alarm_list[timer_index].timer_set == TIMER_USER_DATA) &&
       (f_alarm_list.alarm_list[timer_index].handle == handle))
    {
        status = RTC_CancelAlarm(handle);
    }
    else
    {
        RTC_MSG((CORE_SEVERITY_CRITICAL,  INS_FILE_LINE, "CancelAlarmWithUserData",
                    "By %u Could not cancel alarm 0x%X timer_index %u",
                    OSGetTaskID(), handle, timer_index));
    }
    OSExitCritical();

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CORE_CancelAlarm
 *  Description   :
 *
 *  Parameters    : IN: handle
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CORE_CancelAlarm(TAG handle)
{
    CancelAlarm(handle);
}

/*******************************************************************************
 *
 *  Function Name : CORE_GetCurrentTime
 *  Description   : This function will return the current time as an
 *                : ANSI struct tm
 *  Parameters    : struct *tm ansi_time
 *  Changes       : *tm ansi_time
 *  Returns       : int status
 *
 *******************************************************************************/
int CORE_GetCurrentTime(struct tm *ansi_time)
{
    NDS_TIME nds_time;

    if(GetUtcNdsCurrentTime(&nds_time) == OK)
    {
        ConvertNdsTimeToAnsiTime(&nds_time, ansi_time);
        return OK;
    }
    return NOT_OK;
}

/*******************************************************************************
 *
 *  Function Name : CORE_GetLocalTime
 *  Description   : This function will return current local time as an
 *                : ANSI struct tm
 *  Parameters    : struct *tm ansi_time
 *  Changes       : *tm ansi_time
 *  Returns       : STATUS status
 *
 *******************************************************************************/

int CORE_GetLocalTime(struct tm *ansi_time)
{
    NDS_TIME nds_time;
    int status = ERROR;

    if(GetLocalNdsCurrentTime(&nds_time) == OK)
    {
        ConvertNdsTimeToAnsiTime(&nds_time, ansi_time);
        status = OK;
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : COREGetLocalTime
*  Description   : This API is exposed to the lower layer to get current local time as an ANSI struct tm.
*                       If the TOT is not acquired by either RF or IP the rtc won't be updated and hence the API
*                       will return 0 for the whole fields (Year, Month, Day, Hour, Min).
*  Parameters    : struct *tm ansi_time
*  Changes       : *tm ansi_time
*  Returns       : STATUS status
*
*******************************************************************************/
/* ULive01945742 UTC shall be the time standard to be seen in watermarked content*/
int COREGetLocalTime(struct tm *ansi_time)
{
    int status = ERROR;

    if (NULL != ansi_time)
    {
        status = CORE_GetLocalTime(ansi_time);
    }

    return status;
}


 /*******************************************************************************
 *
 *  Function Name : GetCurrentReverseOffset
 *  Description   : Gets the reverse offset from local time to utc time
 *  Parameters    : Offset parameters
 *  Changes       : seconds
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
static STATUS GetCurrentReverseOffset(LONG *seconds)
{
    STATUS status = NOT_OK;
    UBYTE err;

    /*ULive00887745*/
    /*pend for ever will only return when available*/
    OSSemPend(rtc_offset_semaphore, 0, &err);
    if (rtc_seconds_offset.initialised & RTC_OFFSET_INITIALISED)
    {
        if((rtc_seconds_offset.initialised & RTC_COUNTRY_INITIALISED) &&
          (rtc_seconds_offset.initialised & RTC_TIME_OF_CHANGE_INITIALISED))
        {
            *seconds = (LONG)rtc_seconds_offset.offset.time_offset.offset;

            if (rtc_seconds_offset.offset.time_offset.polarity != NEGATIV)
            {
                *seconds = *seconds * (-1);
            }
        }
        else
        {
            *seconds = rtc_seconds_offset.offset.seconds_offset;
            *seconds = *seconds * (-1);
        }
        status = OK;
    }
    OSSemPost(rtc_offset_semaphore);
    return (status);
}

/*******************************************************************************
*
*  Function Name : ConvertLocalTimeToUtcTimeUsingCurrentOffset
*  Description   : Converts local time to UTC time using current offset
*  Parameters    : nds_time
*  Changes       : nds_time
*  Returns       : OK or NOT_OK
*
******************************************************************************/
static STATUS ConvertLocalTimeToUtcTimeUsingCurrentOffset(NDS_TIME *nds_time)
{
    STATUS status = NOT_OK;
    LONG offset_seconds;

    /*ULive00887745*/
    if(GetCurrentReverseOffset(&offset_seconds) == OK)
    {
        status = AddSecondsToNdsTime(nds_time, offset_seconds);
    }
    return (status);
}

/*******************************************************************************
*
*  Function Name : CalculateOffsetDifference
*  Description   : Gets the differnece between the next offset and current offset
*  Parameters    : Offset parameters
*  Changes       : None
*  Returns       : OK or NOT_OK
*
******************************************************************************/
static STATUS CalculateOffsetDifference(LONG *offsetDiff)
{
    UBYTE err;
    LONG current_offset;
    LONG next_offset;
    STATUS status = NOT_OK;

    /*ULive00887745*/
    /*pend for ever will only return when available*/
    OSSemPend(rtc_offset_semaphore, 0, &err);
    if (rtc_seconds_offset.initialised & RTC_OFFSET_INITIALISED)
    {
        if((rtc_seconds_offset.initialised & RTC_COUNTRY_INITIALISED) &&
           (rtc_seconds_offset.initialised & RTC_TIME_OF_CHANGE_INITIALISED))
        {
            current_offset = (LONG)rtc_seconds_offset.offset.time_offset.offset;
            next_offset = (LONG)rtc_seconds_offset.offset.time_offset.next_offset;

            if(rtc_seconds_offset.offset.time_offset.polarity == NEGATIV)
            {
                current_offset = (current_offset)*(-1);
                next_offset = (next_offset)*(-1);
            }

            /*Finding the difference between offsets*/
            current_offset = current_offset * (-1);
            *offsetDiff = current_offset + next_offset;
            status = OK;
        }
    }
    OSSemPost(rtc_offset_semaphore);
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : GetTimeOfChangeUTC
 *  Description   : Gets the UTC time of change when the DST needs to be applied
 *
 *  Parameters    : time_of_change
 *  Changes       : time_of_change
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
static STATUS GetTimeOfChangeUTC(NDS_TIME *time_of_change)
{
    UBYTE err;
    STATUS status = NOT_OK;

    /*ULive00887745*/
    /*pend for ever will only return when available*/
    OSSemPend(rtc_offset_semaphore, 0, &err);
    if (rtc_seconds_offset.initialised & RTC_OFFSET_INITIALISED)
    {
        if((rtc_seconds_offset.initialised & RTC_COUNTRY_INITIALISED) &&
           (rtc_seconds_offset.initialised & RTC_TIME_OF_CHANGE_INITIALISED))
        {
            time_of_change->mutc = rtc_seconds_offset.offset.time_offset.time_of_change_mutc;
            time_of_change->mjd = rtc_seconds_offset.offset.time_offset.time_of_change_mjd;
            status = OK;
        }
    }
    OSSemPost(rtc_offset_semaphore);
    return(status);
}

#ifdef SYNC_SYSTEMTIME_WITH_RTC
/*******************************************************************************
 *
 *  Function Name : SyncRTCWithSystemTime
 *  Description   : Synchronising RTC time with with CMCF System Time
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void SyncRTCWithSystemTime(void)
{
    SYSTEMTIME_TIMEDATE systemtime = 0;
    SYSTEMTIME_CLOCK_CALENDAR clock_calendar = { 0 };
    LONG local_offset = 0;
    NDS_TIME nds_time = {0};

    do {
         if (OK != GetUtcNdsCurrentTime(&nds_time))
        {
            RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "SyncRTCWithSystemTime",
                                            "GetUtcNdsCurrentTime fails "));
            break;
        }

        systemtime = ConvertNdsTimeToTimeStamp(&nds_time);

        if (!SYSTEM_STATUS_IS_OK(
            SYSTEMTIME_ConvertTimeDateToClockCalendar(systemtime, &clock_calendar)))
        {
            RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "SyncRTCWithSystemTime",
                "SYSTEMTIME_ConvertTimeDateToClockCalendar fails "));
        }
        else if (OK != GetOffset(&nds_time, &local_offset))
        {
            RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "SyncRTCWithSystemTime",
                "GetOffset fails "));
        }
        else if (!SYSTEM_STATUS_IS_OK(
            SYSTEMTIME_SetTime(&clock_calendar, local_offset)))
        {
            RTC_MSG((CORE_SEVERITY_NONE,  INS_FILE_LINE, "SyncRTCWithSystemTime",
                "SYSTEMTIME_SetTime fails "));
        }
    }while(0);
}
#endif
/*******************************************************************************
 *
 *  Function Name : CheckTimeValidity
 *  Description   : Check if the given time exists
 *      If current offset is x and next offset is y then when the time
 *      shifts from UTC+x to UTC+y. Time do not exist between UTC+x and UTC+y.
 *      There is direct jump at this time. (DaylightSavingTime)
 *      The Algorithm to check if the given local time is valid or not is as below:
 *      1. Calculate the difference between the current offset and next offset.
 *      2. Convert local time to UTC with current offset.
 *      3. If date of change is equal to date given by app then proceed to check.
 *      4. If (Time of change UTC) < (converted UTC time) < (Time of change UTC+diff b/w offsets)
 *      5. Then the given time do not exists. The problem happens only when offset increases positively.
 *
 *  Parameters    : nds_time - local time given by app
 *  Changes       : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN CheckTimeValidity(NDS_TIME *nds_time)
{
    LONG offsetDiff;
    BOOLEAN valid = TRUE;
    NDS_TIME time_of_change;
    STATUS status = NOT_OK;

    /*ULive00887745*/
    status = CalculateOffsetDifference(&offsetDiff);
    if((status == OK) && (offsetDiff>0))
    {
        status = ConvertLocalTimeToUtcTimeUsingCurrentOffset(nds_time);
        if(status == OK)
        {
            status = GetTimeOfChangeUTC(&time_of_change);
            if((status == OK) && (nds_time->mjd == time_of_change.mjd))
            {
                if((nds_time->mutc >= time_of_change.mutc) &&
                    (nds_time->mutc < (time_of_change.mutc + (ULONG)offsetDiff)))
                {
                    valid = FALSE;
                    CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CheckTimeValidity",
                                                "Time given by application do not exist"));
                }
            }
        }
    }

    return (valid);
}


/******************************************************************************
 *
 *  Function Name : RegisterNotifyTimeAvailable
 *  Description   : Registers the function callback and
 *                  notify the time when available.
 *
 *  Parameters    : MW_NOTIFY_TIME_AVAILABLE_FUNC time_callback_fn.
 *
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
USHORT RegisterNotifyTimeAvailable(MW_NOTIFY_TIME_AVAILABLE_FUNC time_callback_fn)
{
    int listener_index;
    STATUS status = OK;
    static NDS_TIME current_time;
    BOOLEAN flag = FALSE;

    do
    {
        if(time_callback_fn == NULL)
        {
            RTC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CORE_RegisterNotifyTimeAvailable", "- ERROR!!! Callback registerd is NULL"));
            status = NOT_OK;
            break;
        }
        if(rtc_initialised_flag == TRUE)
        {
            GetUtcNdsCurrentTime(&current_time);
            time_callback_fn(&current_time);
            break;
        }

        for (listener_index = 0; listener_index < MAX_RTC_TIME_EVENT_LISTENERS; listener_index++)
        {
            if (NULL == rtc_notify_event_listener[listener_index])
            {
                rtc_notify_event_listener[listener_index] = time_callback_fn;
                break;
            }
        }

        if (MAX_RTC_TIME_EVENT_LISTENERS == listener_index)
        {
            RTC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CORE_RegisterNotifyTimeAvailable", "- ERROR!!! Listeners exceeded max "));
            status = NOT_OK;
            break;
        }
    }while(flag);

    return (USHORT)status;
}

/******************************************************************************
 *
 *  Function Name : CORE_RegisterNotifyTimeAvailable
 *  Description   : Registers the function callback and
 *                  notify the time when available.
 *
 *  Parameters    : MW_NOTIFY_TIME_AVAILABLE_FUNC time_callback_fn.
 *
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
USHORT CORE_RegisterNotifyTimeAvailable(MW_NOTIFY_TIME_AVAILABLE_FUNC time_callback_fn)
{
    return (USHORT)RegisterNotifyTimeAvailable(time_callback_fn);
}
/*******************************************************************************
 *
 *  Function Name : CheckAndStartTimeClient
 *  Description   : Starts the SNTPClient.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
#ifdef SNTPC_USED
void CheckAndStartTimeClient(void)
{
    SNTPC_STATUS status = SNTPC_STATUS_ERROR;

    if((FALSE == rtc_initialised_flag) && (TRUE == api_sntpc_configured ))
    {
        status = SNTPCInitialize();

        if(SNTPC_STATUS_OK == status)
        {
            status = SNTPCStart(&g_sntpc_config, (SNTPC_TIME_LISTENER_CB)RtcSntpCallback);

            if(SNTPC_STATUS_ASYNCHRONOUS == status)
            {
                RTC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CheckAndStartTimeClient", "SNTP Client has started"));
                sntp_client_started = TRUE;
            }
        }

#ifdef IP_CMDC_SI_CLIENT
        Cal_SntpcInitialised();
#endif /* IP_CMDC_SI_CLIENT */
    }
}

/*******************************************************************************
 *
 *  Function Name : RtcCalTotCallback
 *  Description   : Call back to be notified when TOT is acquired from CMDC
 *
 *  Parameters    : INPUT : struct tm *time_now,
 *                            STATUS status
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void RtcCalTotCallback(LONG applicable_offset, ULONG current_time)
{

    TIME_OFFSET seconds_time_offset = {0};
    LONG gmtTime = 0, localTime =0;
    PL_TIME_RETRIEVED time_pld = {0};

    CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RtcCalTotCallback", "applicable_offset %d", applicable_offset));

    seconds_time_offset.time_of_change_mjd = 0xFFFF;
    seconds_time_offset.time_of_change_mutc = 0xFFFFFFFF;

    if(applicable_offset < 0)
    {
        seconds_time_offset.polarity = 1;/*negative */
        seconds_time_offset.offset = (ULONG)(0 - applicable_offset);
    }
    else
    {
        seconds_time_offset.polarity = 0; /*non 1 values are positive. undefined in rtc*/
        seconds_time_offset.offset = (ULONG)applicable_offset;
    }

    SetNewRtcOffset(&seconds_time_offset);

    gmtTime = (LONG)current_time;
    localTime = ((LONG)current_time + applicable_offset);

    time_pld.TimeFlag = (GMT_TIME | LOCAL_TIME);
    time_pld.time_type.local_time = (ULONG)localTime;
    time_pld.time_type.gmt_time = (ULONG)gmtTime;
    time_pld.time_source = IP_NW_SOURCE;

    OSQEasyPost(&time_pld, sizeof(time_pld), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_TIME_RETRIEVED);
}
/*******************************************************************************
 *
 *  Function Name : RtcCloseSNTPSockets
 *  Description   : This fuction tries to close the SNTP sockets.
 *
 *  Parameters    :None
 *  Changes       : None
 *  Returns       : OK on success. NOT_OK on failure.
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
USHORT RtcCloseSNTPSockets(void)
{
    USHORT ret_val = NOT_OK;

    RTC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "-> RtcCloseSNTPSockets", "Entry"));

    ret_val = SNTPCCloseSockets();

    RTC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "<- RtcCloseSNTPSockets", "Exit ret_val=%d", ret_val));

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : RtcSntpCallback
 *  Description   : Call back to be notified when time is received
 *
 *  Parameters    : INPUT : struct tm *time_now,
 *                            STATUS status
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void RtcSntpCallback(ULONG event, void *pl, STATUS status)
{
    struct tm *time_now;
    NDS_TIME nds_time;

    /* Convert GMT to Local Time - get necessary offset from NVRAM */
    /* conversion to be done here */
    switch(event)
    {
        case EV_SNTPC_TIME_UPDATE:
             if(pl != NULL)
             {
                 time_now = (struct tm *)pl;

                 RTC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RtcSntpCallback",
                           "TIME IN YYYY:MM:DD - HH:MM:SS is  %4d:%2d:%2d - %2d:%2d:%2d",
                          (1900 + (time_now->tm_year)),
                         time_now->tm_mon + 1,
                         time_now->tm_mday,
                         time_now->tm_hour,
                         time_now->tm_min,
                         time_now->tm_sec));


                 nds_time.mutc = (ULONG)((time_now->tm_hour * 3600)
                                  + (time_now->tm_min * 60)
                                  + (time_now->tm_sec));

                     /* calculate the mjd from the year, month and day  */
                 YMDToMjd( &(nds_time.mjd),
                           (USHORT)(time_now->tm_year),
                           (UBYTE)(time_now->tm_mon),
                           (UBYTE)(time_now->tm_mday) );

                 if((STATUS)SNTPC_STATUS_OK == status)
                 {
#ifdef IP_CMDC_SI_CLIENT
                     PL_TIME_RETRIEVED time_pld = {0};
                     TIME_STAMP cur_time = 0;
#endif /*IP_CMDC_SI_CLIENT*/

                     SetNewRTCTime(nds_time.mjd,
                                   nds_time.mutc,
                                   RTC_SOURCE_SNTPC);

#ifdef IP_CMDC_SI_CLIENT
                     cur_time = ConvertNdsTimeToTimeStamp(&nds_time);

                     time_pld.TimeFlag = GMT_TIME ;
                     time_pld.time_type.local_time = 0;/*local time is unknown as offset is not present*/
                     time_pld.time_type.gmt_time = cur_time;
                     time_pld.time_source = IP_NW_SOURCE;

                     /*send time */
                     status = OSQEasyPost(&time_pld, sizeof(time_pld), APP_EV_QUEUE,
                                           OSGetTaskID(), APP_TASK, EV_TIME_RETRIEVED);

#endif/*IP_CMDC_SI_CLIENT*/
                 }
             }
             else
             {
                RTC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "RtcSntpCallback", "- ERROR!!!  NULL Parameter"));
             }
             break;

        case EV_SNTPC_START_STATUS:
             if(status != (STATUS)SNTPC_STATUS_OK)
             {
                 RTC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "RtcSntpCallback",
                           "EV_SNTPC_START_STATUS - Status = %d", event));
             }
             else
             {
                 RTC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RtcSntpCallback", "EV_SNTPC_START_STATUS - Status = OK"));
             }
             break;

        case EV_SNTPC_STOP_STATUS:
             if(status != (STATUS)SNTPC_STATUS_OK)
             {
                 RTC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "RtcSntpCallback",
                           "EV_SNTPC_STOP_STATUS - Status = %d", event));
             }
             else
             {
                 RTC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RtcSntpCallback", "EV_SNTPC_STOP_STATUS - Status = OK"));
             }
             break;

        case EV_SNTPC_TIMED_OUT:
             if(status != (STATUS)SNTPC_STATUS_OK)
             {
                 RTC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "RtcSntpCallback",
                           "EV_SNTPC_TIMED_OUT - Status = %d", event));
             }
             else
             {
                 RTC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RtcSntpCallback", "EV_SNTPC_TIMED_OUT - Status = OK"));
             }
             break;
         default:
             break;
    }
}

#endif /* SNTPC_USED */

#ifdef TEST_UPDATE_TASK
void IncrementRTCDate(void)
{
    UBYTE err;
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IncrementRTCDate", "MJD before increment :%d", rtc_time.mjd));
    OSSemPend(rtc_time_semaphore, OS_NO_TIMEOUT, &err);    /* pend until available */
    OSEnterCritical();
    update_time = FALSE;
    rtc_time.mjd++;

    OSExitCritical();
    OSSemPost(rtc_time_semaphore);

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IncrementRTCDate", "MJD after increment :%d", rtc_time.mjd));
}

void AllowTimeUpdate(BOOLEAN allow)
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AllowTimeUpdate", "%d", allow));
    update_time = allow;
}

void PrintMJD(void)
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintMJD", "MJD :d", rtc_time.mjd));
}
#endif /* TEST_UPDATE_TASK */

#ifdef RTC_TEST_CODE
API_TIMER_CALLBACK RTC_Test_timer_callback(ULONG timer_id, TAG user_data)
{
    printf("[%u] CB received for timer id 0x%X user data 0x%X\n", OSTimeGet(), timer_id, user_data);
}

/* Create RTC_NUM_OF_TIMERS + 10 timers */
void RTC_Test_CreateMoreTimers(void)
{
    ULONG delay;
    TAG user_data;
    ULONG timer_id;
    ULONG index_loc = 0;
    STATUS status;

    while(index_loc <= (RTC_NUM_OF_TIMERS + 10))
    {
        timer_id = 0;
        status = SetTimerCallbackWithUserData(500,NULL, RTC_Test_timer_callback, &timer_id);
        printf("[%u] %u:RTC_Test_CreateMoreTimers timer_id 0x%X status %u RTC_NUM_OF_TIMERS %u\n",
                    OSTimeGet(),
                    index_loc,
                    timer_id,
                    status,
                    RTC_NUM_OF_TIMERS);
        index_loc++;
    }
}
#endif

#ifdef TEST_OFFSET_CONVERSIONS
/*  ----  NOTE!!!! ----
 * 1.  This function shall modify the global structure: rtc_seconds_offset
 *
 */

void Test_SetNewValue(UBYTE case_value)
{
    TIME_OFFSET time_offset;
    switch ( case_value )
    {
        case 1:  /* GMT + 8, without daylight savings */
        time_offset.offset = 28800;
        time_offset.next_offset = 28800;
        time_offset.polarity = 0;
        time_offset.time_of_change_mjd = 65534;
        time_offset.time_of_change_mutc = 0;
        break;

        case 2:  /* GMT - 6, without daylight savings */
        time_offset.offset = 21600;
        time_offset.next_offset = 21600;
        time_offset.polarity = 1;
        time_offset.time_of_change_mjd = 65534;
        time_offset.time_of_change_mutc = 0;
        break;

        case 3:  /* GMT + 3.5, with daylight savings on 25-Oct-2013 */
        time_offset.offset = 12600;
        time_offset.next_offset = 9000;
        time_offset.polarity = 0;
        time_offset.time_of_change_mjd = 56590;
        time_offset.time_of_change_mutc = 0;
        break;

        case 4: /* GMT - 3.5, with daylight savings on 25-Oct-2013 */
        time_offset.offset = 12600;
        time_offset.next_offset = 9000;
        time_offset.polarity = 1;
        time_offset.time_of_change_mjd = 56590;
        time_offset.time_of_change_mutc = 0;
        break;

        case 5:
        time_offset.offset = 9000;
        time_offset.next_offset = 12600;
        time_offset.polarity = 0;
        time_offset.time_of_change_mjd = 56590;
        time_offset.time_of_change_mutc = 0;
        break;

        case 6:
        time_offset.offset = 9000;
        time_offset.next_offset = 12600;
        time_offset.polarity = 1;
        time_offset.time_of_change_mjd = 56590;
        time_offset.time_of_change_mutc = 0;
        break;

        default:
        break;

    }

    SetNewRtcOffset(&time_offset);
}

void Test_sharedmemoryvalues(void)
{
    static UBYTE i = 1;

    printf("[F:%s L:%d %s T:%d] \n",__FILE__,__LINE__,__FUNCTION__,OSTimeGet());

        Test_SetNewValue(i);
        printf("TestCase:%d; output set:%d %d %u\n",i,
        f_mpf_shared_time_info->offset,f_mpf_shared_time_info->next_offset,f_mpf_shared_time_info->dst_change_timestamp);
    i++;
}
#endif
