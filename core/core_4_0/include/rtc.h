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
#ifdef __ANDROID__
/* don't include <linux/time.h> */
#define _LINUX_TIME_H
#endif
#include <time.h> /* for struct tm */
#endif /* ifndef CLOCKS_PER_SEC */

#ifdef STBS
#include "extime.h"
#endif

#include "xtvtypes.h"
#include "xt_t048.h"

#define MAX_ULONG_VALUE (0xFFFFFFFF)

#define RTC_COUNTRY_INITIALISED	(0X02)

#define	NEGATIVE		1

/* timer function specific defines */
#define TIMER_NOT_SET       API_TIMER_NOT_SET

/* Allocation of timers
Notice that the number of timers can be too high if the processor is not fast enough.*/
#define TMR_SVM				10	/* 2 frontends + 7 modules */
#define TMR_CASM			4   /* 2 for Finger print, 1 Option update, 1 FECM timer */
#define TMR_PSC				10  /* XTV services */
#define TMR_TRECK			2   /* 1 for Treck stack, 1 for HTTP */
#define TMR_GFX				1   /* Marquee timer */
#define TMR_SUBTITLES		2   /* 1 for PTS, 1 for Page timeout */
#define TMR_PLAYBACK        1   /* Playback */
#define TMR_STEPSCAN        1   /* Stepscan */
#ifdef ENABLE_MHSI_SUPPORT
#define TMR_CRID            5   /* 1 for Guard time to post matches, 1 for immediate search, 1 for Periodic search,1 for push search, 1 Start up */
#define TMR_SEMS	     1      /*Complete notification timer*/
#else
#define TMR_CRID            3   /* 1 for Guard time to post matches, 1 for Periodic search, 1 Start up */
#define TMR_SEMS	     0
#endif
#define TMR_AMS				5   /* AMS timer */
#define TMR_DLD				1   /* Download task */
#define TMR_API             4  /* Application */
#define TMR_ADNS            1  /* Timer for Asynchronous DNS */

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

#ifdef ENABLE_REMOTE_UI_SERVICE
/* Reference:
 * [ CQ1125427: CLONE of 983184: Companion Devices - Work Package1 development changes. ]
 * TMR_SYSALARM: This timer is of CMCF System Alarm for UPNP CMC component of Companion Devices project.
 * UPNP CMC's requirement of alarm count, does varies dynamically i.e. based on the number of incoming
 * SSDP advertisement requests. Hence, the below timer value is chosen considering optimistic value.
 */
#define TMR_SYSALARM        (8)
#else
#if (defined(ENABLE_MEDIA_EXTENDER) || defined(ENABLE_MR_DVR_CLIENT) || defined(ENABLE_MR_DVR_CLIENT_PH2))
/*CQ1256712: MRDVR WP1.5, requried to add further SystemAlarams considering overhead at UPNP Stack*/
/*Value 16 consideration from: STB Action as a Client (Control Point)*/
#define TMR_SYSALARM        (16)
#else
#define TMR_SYSALARM        (0)
#endif
#endif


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

#ifdef ENABLE_SATCR_SUPPORT
#define TMR_SATCR           (4) /* Hardcoded the value as it is depedent on XC_MAX_NUM_PRODUCERS.
                                   Anytime one timer (either power off or
                                   tune request timer) per tuner can be active. */
#else
#define TMR_SATCR           0
#endif /* ENABLE_SATCR_SUPPORT */

#ifdef CABLE_VOD_PLAYER_USED
#define TMR_HTTP_HEART_BEAT  (1) /* For HTTP heart-beats in Wenzhou VOD */
#else
#define TMR_HTTP_HEART_BEAT  (0)
#endif /* CABLE_VOD_PLAYER_USED */

#ifdef IP_CMDC_SI_CLIENT
#define TMR_CMDC_SI_CLIENT (2)
#else
#define TMR_CMDC_SI_CLIENT (0)
#endif /*IP_CMDC_SI_CLIENT*/

#ifdef ENABLE_WIFI_SUPPORT
#define TMR_WIFI_TIMER  (1) /* For WiFi */
#else
#define TMR_WIFI_TIMER  (0)
#endif /* ENABLE_WIFI_SUPPORT */

#ifdef ENABLE_UPNP_MEDIARENDERER
#define TMR_UMR_AVT_COMM_ACCP_TIMER  (1) /* For UMR AVT */
#define TMR_UMR_AVT_RESP_COMM_TIMER  (1) /* For UMR AVT */
#define TMR_UMR_RCS_RESP_COMM_TIMER  (1) /* For UMR RCS */
#define TMR_UMR_RCS_LAST_CHANGE_TIMER  (1) /* For UMR RCS */
#else
#define TMR_UMR_AVT_COMM_ACCP_TIMER  (0)
#define TMR_UMR_AVT_RESP_COMM_TIMER  (0)
#define TMR_UMR_RCS_RESP_COMM_TIMER  (0)
#define TMR_UMR_RCS_LAST_CHANGE_TIMER  (0)
#endif /* ENABLE_UPNP_MEDIARENDERER */

/* CQ:01264444, This is a temporary fix for
supporting companion device, this should be handled
in system alarm later */
#if defined(ENABLE_UPNP_MEDIASERVER) || defined (ENABLE_UPNP_MEDIARENDERER) || defined(ENABLE_REMOTE_UI_SERVICE)
#define TMR_UPNP_TIMER  (50)
#else
#define TMR_UPNP_TIMER  (0)
#endif /* ENABLE_UPNP_MEDIASERVER || ENABLE_UPNP_MEDIARENDERER || ENABLE_REMOTE_UI_SERVICE*/

#ifdef ENABLE_ABR_LIVE_STREAMING
#define TMR_ABR (1)
#else
#define TMR_ABR (0)
#endif /*ENABLE_ABR_LIVE_STREAMING*/

/* Add a Timer for MHC for Module Timeout */
#ifdef ENABLE_MHC_SUPPORT
#ifdef MAX_NUM_MHC_TIMERS
#define TMR_MHC (MAX_NUM_MHC_TIMERS)
#else
#error "MAX_NUM_MHC_TIMERS is not defined in project defines"
#endif
#else
#define TMR_MHC (0)
#endif /* ENABLE_MHC_SUPPORT */

/* Add a Timer for MDM for Housekeeping & Retry Mechanism */
#ifdef ENABLE_MDM_THUMBNAIL_SUPPORT
#define TMR_MDM_TNL (1)
#else
#define TMR_MDM_TNL (0)
#endif /* ENABLE_MDM_THUMBNAIL_SUPPORT */

/* Add a Timer for MDM for updation & Retry Mechanism */
#ifdef ENABLE_MDM_CHANNELLOGO_SUPPORT
#define TMR_MDM_CHL (1)
#else
#define TMR_MDM_CHL (0)
#endif /* ENABLE_MDM_CHANNELLOGO_SUPPORT */

/* ULive01481504 */
#define TMR_OIG_SI_SERVLIST     (1)

/*ULive01507218*/
#ifdef CORE_DSMCC_OPEN_FILTER
#ifdef CONTINUOUS_MONITOR_DSMCC        
#define TMR_DSMCC          (20+1+1)   /* 1 - used for dsmcc monitoring
                                         1 - used for internal request from SRG object
									  20 - used for finding out the module timed out*/
#else
#define TMR_DSMCC          (20+1)      /* 1  - used for internal request from SRG object
                                          20 - used for finding out the module timed out*/
#endif
#else
#ifdef CONTINUOUS_MONITOR_DSMCC        
#define TMR_DSMCC          1   /* used for dsmcc monitoring*/
#else
#define TMR_DSMCC          0
#endif
#endif /* CORE_DSMCC_OPEN_FILTER */

#ifdef PULL_EMM
#define TMR_PULL_EMM       1
#else
#define TMR_PULL_EMM       0
#endif /*PULL_EMM*/

#ifdef ENABLED_WATER_MARKING_SUPPORT
#define TMR_WATER_MARK     1
#else
#define TMR_WATER_MARK     0
#endif /*ENABLED_WATER_MARKING_SUPPORT*/

#ifdef HANDLE_REBOOT_REQUEST_EMM_IN_MW
#define TMR_REBOOT_EMM         1
#else 
#define TMR_REBOOT_EMM         0
#endif

#ifdef FEATURE_OPEN_APP_SUPPORT
#define TMR_COMMERCIAL_ICON    1
#else
#define TMR_COMMERCIAL_ICON    0
#endif

#define NUM_OF_TIMERS       (TMR_SYSALARM + TMR_SVM + TMR_CASM + TMR_PSC + TMR_TRECK + TMR_GFX \
                             + TMR_SUBTITLES + TMR_PLAYBACK + TMR_CRID + TMR_AMS \
                             + TMR_DLD + TMR_API + TMR_HDTV + TMR_SNTP + TMR_OQTP \
                             + TMR_SUBSCRIPTION_MONITORING + TMR_RTSP + TMR_MSP \
                             + TMR_CFGDOC + TMR_PING + TMR_SATCR + TMR_SEMS \
                             + TMR_HTTP_HEART_BEAT + TMR_STEPSCAN + TMR_ADNS + TMR_CMDC_SI_CLIENT \
                             + TMR_WIFI_TIMER + TMR_UMR_AVT_COMM_ACCP_TIMER + TMR_UMR_AVT_RESP_COMM_TIMER \
                             + TMR_UMR_RCS_RESP_COMM_TIMER + TMR_UMR_RCS_LAST_CHANGE_TIMER + TMR_UPNP_TIMER + TMR_ABR \
                             + TMR_MHC + TMR_MDM_TNL + TMR_MDM_CHL + TMR_OIG_SI_SERVLIST + TMR_DSMCC \
                             + TMR_PULL_EMM + TMR_WATER_MARK + TMR_REBOOT_EMM + TMR_COMMERCIAL_ICON)

#define RTC_TIMER_UNITS_MS  (20)   /* Intervals specified in 20ms units */
typedef void (*ALARM_CALLBACK_FN)(void *);

typedef struct
{
    ULONG TimerId;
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
/*Changing TIME_STAMP ULONG to unit32_t for 64 bit compliant .Fix for correcting the event start time for booking for record*/
typedef uint32_t TIME_STAMP;

#define MJD_01JAN1970           (40587)  /* Modified Julian Date representation */
#define MILLISECS_PER_SEC       (1000)
#define TIMER_TICKS_PER_SEC     (50)
#define HANDLE_OFFSET           (0x100)

/*
 * The higher two bytes are used to set unique to timer index
 * So, the max value is used for invalid Index
 */
#define INVALID_UNIQUE_NUMBER (0xFFFF) /* Invalid Unique Number  */
#define FIRST_UNIQUE_NUMBER   (0x0001) /* Unique number starts from here */
#define UNIQUE_NUMBER_BITS_POSITION (16) /* Number of bits to shift to place uer in unique handle */
#define TIMER_INDEX_OFFSET    (0xFFFF)  /* Offest to retrieve timer index in timer list from ULONG */

#define GET_TIMER_INDEX_FROM_HANDLE(timer_handle) ((ULONG)timer_handle & TIMER_INDEX_OFFSET)

#define INVALID_TIMER_ID    API_TIMER_ID_INVALID

#define TIMER_TAG_VALID(tag)    ((tag != INVALID_TIMER_ID)? TRUE : FALSE)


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
void RTCGetOSTicks (ULONG *ticks);


/* timer functions */
STATUS TimerSetTimerEx(ULONG *timer_id, ULONG delay,
                     OS_EVENT *pevent, UBYTE dest_id, UBYTE source_id,
                     ULONG msg_ev);
STATUS TimerClearTimerEx (UBYTE source_id, ULONG timer_id);

STATUS SetTimerCallbackWithUserData(ULONG delay,
                                    TAG user_data,
                                    API_TIMER_CALLBACK timer_callback,
                                    ULONG *timer_id);

STATUS CancelAlarmWithUserData(ULONG handle);

STATUS TimerRequestTimeLeft (UBYTE source_id, ULONG timer_id, ULONG *time_left);

void CalculateNDSTimeDiff(NDS_TIME *time1,NDS_TIME *time2,LONG *sec_diff);
STATUS ConvertISO8601toNdsTime(UBYTE *isotime,NDS_TIME *nds_time);
void ConvertSecsToHMS(ULONG mutc,UBYTE *hour,UBYTE *min,UBYTE *sec);
STATUS ConvertNdsTimetoISO8601(NDS_TIME *nds_time,UBYTE *isotime);
STATUS AddSecondsToNdsTime(NDS_TIME *nds_time, LONG seconds);
STATUS ConvertNdsTimeToAnsiTime(NDS_TIME *nds_time, struct tm *ansi_time);
STATUS ConvertAnsiTimeToNdsTime(const struct tm *ansi_time, NDS_TIME *nds_time);

STATUS ConvertUtcTimeToLocalTime( NDS_TIME *nds_time );
STATUS ConvertLocalTimeToUtcTime( NDS_TIME *nds_time );

TIME_STAMP ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime);
void ConvertTimeStampToNdsTime(const TIME_STAMP time_stamp, NDS_TIME *p_ndsTime);


STATUS GetUtcNdsCurrentTime(NDS_TIME *nds_time);
STATUS GetUtcNdsCurrentTimeInMs(USHORT *date, ULONG *time_in_ms);
STATUS GetLocalNdsCurrentTime(NDS_TIME *nds_time);
STATUS GetLocalNdsCurrentTimeInMs(USHORT *date, ULONG *time_in_ms);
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

/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
USHORT RtcCloseSNTPSockets(void);

void RtcSntpCallback(ULONG event, void *pl, STATUS status);
TAG SetAlarm(ULONG delay, ALARM_CALLBACK_FN AlarmCallback);
void CancelAlarm(TAG handle);
BOOLEAN CheckTimeValidity(NDS_TIME *nds_time);
void RtcCalTotCallback(LONG applicable_offset, ULONG current_time);

#ifdef ENABLE_AUTOMATIC_KEY_POSTING
void EnableAutoKeyPosting (BOOLEAN enable_key_posting);
BOOLEAN GetAutoKeyPostingState(void);
#if defined(CDI) && defined (ENABLE_AUTOMATIC_KEY_POSTING_FILE_IMPLEMENTATION)
void StartAutoKeyConfigTimer(ULONG msg_ev);
void AutoKeyConfigTimerProc(ULONG msg_ev);
#endif
#endif

#endif /* #ifndef RTC_INCLUDED */
