/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  Real Time Clock
*  File Name           :  rtc.h
*  Author              :  Adam Franks
*  Originated          :  14/02/96 08:59:42
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.27  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:49:44  $
*
******************************************************************************/

#ifndef RTC_INCLUDED
#define RTC_INCLUDED

#ifndef CLOCKS_PER_SEC
#include <time.h> /* for struct tm */
#endif /* ifndef CLOCKS_PER_SEC */

#ifdef STBS
#include "extime.h"
#endif

#include "xtvtypes.h"
#include "xt_t048.h"

#define RTC_COUNTRY_INITIALISED	(0X02)

#define	NEGATIVE		1

/* timer function specific defines */
#define TIMER_NOT_SET       (2)

/* Allocation of timers
Notice that the number of timers can be too high if the processor is not fast enough.*/
#define TMR_SVM				10	/* 2 frontends + 7 modules */
#define TMR_CASM			4   /* 2 for Finger print, 1 Option update, 1 FECM timer */
#define TMR_PSC				10  /* XTV services */
#define TMR_TRECK			2   /* 1 for Treck stack, 1 for HTTP */
#define TMR_GFX				1   /* Marquee timer */
#define TMR_SUBTITLES		2   /* 1 for PTS, 1 for Page timeout */
#define TMR_PLAYBACK        1   /* Playback */
#define TMR_CRID            3   /* 1 for Guard time to post matches, 1 for Periodic search, 1 Start up */
#define TMR_AMS				5   /* AMS timer */
#define TMR_DLD				1   /* Download task */
#define TMR_API             4  /* Application */

#ifdef RTSP_USED
#define TMR_RTSP            1  /* RTSP */
#else
#define TMR_RTSP            0 
#endif /* RTSP_USED */

#ifdef MSP_USED 
#define TMR_MSP             1  /* MSP */
#else
#define TMR_MSP             0 
#endif /* MSP_USED */

#ifdef ENABLE_CONFIG_DOC_SUPPORT
#define TMR_CFGDOC          1  /* Configuration document request for IP projects */
#else
#define TMR_CFGDOC          0
#endif /* ENABLE_CONFIG_DOC_SUPPORT */

/* For ping utility should be same as MAX_NO_PING_ENTRIES in utilping.h
   which is the maximum number of concurrent ping requests that are supported */
#ifdef ENABLE_PING_UTIL
#define TMR_PING           (4)
#else
#define TMR_PING           (0)
#endif /* ENABLE_PING_UTIL*/

#ifdef OQTP_USED

/* If any project wants a different value,
   they can define this in their defines.mk*/
/* Based on change in MAX_NUM_CONCURRENT_OQTP_REQUESTS the number of timers also
has to vary so this macro is been moved from oqtpc.h to here */

#ifndef MAX_NUM_CONCURRENT_OQTP_REQUESTS
#define MAX_NUM_CONCURRENT_OQTP_REQUESTS  (15)
#endif /* MAX_NUM_CONCURRENT_OQTP_REQUESTS */

#define TMR_OQTP            (MAX_NUM_CONCURRENT_OQTP_REQUESTS + 1)  /* MAX Concurrent request supported is 15  + 1 (OQTP_POLL_TIMER)*/
#else
#define TMR_OQTP            0
#endif

#ifdef HDTV
#define TMR_HDTV			2
#else
#define TMR_HDTV			0
#endif /* HDTV */

#ifdef SNTPC_USED
#define TMR_SNTP 			4
#else
#define TMR_SNTP 			0
#endif /* SNTPC_USED */

#ifdef MONITOR_SUBSCRIPTION_STATUS

#define TMR_SUBSCRIPTION_MONITORING 1

#else

#define TMR_SUBSCRIPTION_MONITORING 0

#endif /*MONITOR_SUBSCRIPTION_STATUS*/

typedef enum rtc_time_source
{
    RTC_SOURCE_TDT = 0,
    RTC_SOURCE_SNTPC
}RTC_TIME_SOURCE;

#define NUM_OF_TIMERS       (TMR_SVM + TMR_CASM + TMR_PSC + TMR_TRECK + TMR_GFX \
                             + TMR_SUBTITLES + TMR_PLAYBACK + TMR_CRID + TMR_AMS \
                             + TMR_DLD + TMR_API + TMR_HDTV + TMR_SNTP + TMR_OQTP \
                             + TMR_SUBSCRIPTION_MONITORING + TMR_RTSP + TMR_MSP + TMR_CFGDOC + TMR_PING)

#define RTC_TIMER_UNITS_MS  (20)   /* Intervals specified in 20ms units */
#define INVALID_TIMER_ID    (NUM_OF_TIMERS + 1)
typedef void (*ALARM_CALLBACK_FN)(void *);

typedef struct
{
    USHORT TimerId;
}   EV_PL_TIMER_TIMEOUT;

typedef struct
{
	ULONG		offset;
	ULONG		next_offset;
	ULONG		time_of_change_mutc;
	USHORT		time_of_change_mjd;
	UBYTE		polarity;
}TIME_OFFSET;

/* TIME_STAMP is a ULONG value representing UTC time & date in seconds since 01Jan1970.
   These values are compact and may be compared directly (eg. if (t1 > t2)...)

   Note that this value WILL WRAPAROUND SOMETIME DURING 2106. **YOU HAVE BEEN WARNED!**
*/
typedef ULONG TIME_STAMP;

#define SECONDS_PER_DAY         (60 * 60 * 24)
#define MJD_01JAN1970           (40587)  /* Modified Julian Date representation */
#define MILLISECS_PER_SEC       (1000)
#define TIMER_TICKS_PER_SEC     (50)
#define HANDLE_OFFSET           (0x100)

#define TIMER_TAG_VALID(tag)    ((tag>=HANDLE_OFFSET && tag<HANDLE_OFFSET+NUM_OF_TIMERS)?TRUE:FALSE)


/* #info Is NUMBER_OF_OS_TICKS_PER_SECOND still valid for target hardware? */
#ifdef WIN32
/* Windows simulator is different.- this is now handled in the kernel so its the same.. */
#define NUMBER_OF_OS_TICKS_PER_SECOND (100)
#else
#define NUMBER_OF_OS_TICKS_PER_SECOND (100) /* REMEMBER change this if target */
                                            /* hardware changes!!!!!!!!!!!!!! */
#endif

void InitRTC(void);

STATUS SetNewRTCTime (USHORT new_mjd, ULONG new_mutc, RTC_TIME_SOURCE source);
void SetMinuteMessage(OS_EVENT *pevent, UBYTE dest_id, USHORT message_id);
UBYTE GetLocalMjd(USHORT *lmjd);

void MjdToYMD(USHORT mjd, USHORT *year, UBYTE *month, UBYTE *day);
void YMDToMjd (USHORT *local_mjd, USHORT year, UBYTE month, UBYTE day);

STATUS GetMJD (USHORT *UTCmjd);

STATUS RTCGetSecondsOffset(ULONG *seconds);
void RTCSetAppSecondTickEvent(BOOLEAN enable);
void RTCSetAppMinuteTickEvent(BOOLEAN enable);
void RTCSetAppAlarmCall(ULONG ticks);
STATUS RTCGetAnsiTimeDate(struct tm *td);

/* timer functions */
STATUS TimerSetTimer(UBYTE *timer_id, ULONG delay,
                     OS_EVENT *pevent, UBYTE dest_id, UBYTE source_id,
                     ULONG msg_ev);
STATUS TimerRequestTimeLeft (UBYTE source_id, UBYTE timer_id, ULONG *time_left);
STATUS TimerClearTimer (UBYTE source_id, UBYTE timer_id);


STATUS AddSecondsToNdsTime(NDS_TIME *nds_time, LONG seconds);
STATUS ConvertNdsTimeToAnsiTime(NDS_TIME *nds_time, struct tm *ansi_time);
STATUS ConvertAnsiTimeToNdsTime(const struct tm *ansi_time, NDS_TIME *nds_time);

STATUS ConvertUtcTimeToLocalTime( NDS_TIME *nds_time );
STATUS ConvertLocalTimeToUtcTime( NDS_TIME *nds_time );

TIME_STAMP ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime);
void ConvertTimeStampToNdsTime(const TIME_STAMP time_stamp, NDS_TIME *p_ndsTime);


STATUS GetUtcNdsCurrentTime(NDS_TIME *nds_time);
STATUS GetLocalNdsCurrentTime(NDS_TIME *nds_time);
STATUS GetOffset(NDS_TIME *nds_time, LONG *seconds);
STATUS GetReverseOffset(NDS_TIME *nds_time, LONG *seconds);

void SetLocalTimeOffsetSeconds(LONG seconds);
void SetCountryAndRegion( COUNTRY_CODE country, UBYTE region);


STATUS GetTimeOffset( COUNTRY_CODE temp_country, UBYTE temp_region, TIME_OFFSET *seconds_offset);
void SetNewRtcOffset(TIME_OFFSET *seconds_offset);
void SetRtcCountryInitialised(void);

STATUS SetAlarmPscCallback(const XDURATION time_offset, MW_ALARM_CALLBACK *PscAlarmCallback, MW_ALARM_TAG *timer_tag);
STATUS CheckAlarmPsc(XDURATION *remaining_time, MW_ALARM_CALLBACK **PscAlarmCallback, MW_ALARM_TAG alarm_tag);
STATUS CancelAlarmPsc(MW_ALARM_TAG alarm_tag);

void CheckAndStartTimeClient(void);
void RtcSntpCallback(ULONG event, void *pl, STATUS status);
TAG SetAlarm(ULONG delay, ALARM_CALLBACK_FN AlarmCallback);
void CancelAlarm(TAG handle);

#endif /* #ifndef RTC_INCLUDED */
