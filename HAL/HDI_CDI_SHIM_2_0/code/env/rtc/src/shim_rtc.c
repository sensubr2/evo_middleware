/*****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  MOR
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_rtc.c
 *  Author              :  Sujith S
 *  Originated          :  18/04/2012
 *
 *  Description         :  Implementation of rtc time 
 *******************************************************************************/
/*CQ=>ULive01493264 - Request to add the RTC Device API in the SHIM - CI_297, CI_303 */

 #ifndef __ANDROID__
/* CDI Headers */
#include <common.h>
#include <rtc.h>
#else
#include <linux/ioctl.h>
#include <linux/rtc.h>
#include <utils/Atomic.h>
#include <linux/android_alarm.h>
#endif

#include <unistd.h>
#include <sys/time.h>
#include <limits.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <time.h>

#include "type.h"
#include "hditype.h"
#include "hdisys.h"
#include "shim_rtc.h"
#include "drvinit.h"

#ifdef __ANDROID__
#undef RTC_SET_CLOCK
#undef RTC_GET_CLOCK 	
#define RTC_SET_CLOCK	 ANDROID_ALARM_SET_RTC
#define RTC_GET_CLOCK	 ANDROID_ALARM_GET_TIME(0)
#endif

#define SECONDS_PER_DAY         (60 * 60 * 24)
#define SECONDS_PER_HOUR        (60 * 60)
#define SECONDS_PER_MINUTE      (60)
#define MJD_01JAN1970           (40587)  /* Modified Julian Date representation */
#define FIRSTJAN1900 			(15020) /* MJD for 1 Jan 1900 */
#define FIRSTMAR 				(31 + 28)
#define FOURYEARS 				((365*4)+1)

/* function declarations */
#ifdef SHIM_CONFIG_RTC_SUPPORTED
static HDI_STATUS SHIMSetRtcTime(NDS_TIME *rtc_p);
static HDI_STATUS SHIMGetRtcTime(NDS_TIME *rtc_p);
#endif

#ifdef __ANDROID__
static HDI_STATUS SHIMGetNDSTimeFromTimeSpec(NDS_TIME *rtc_p, struct timespec *ts_p);
static HDI_STATUS SHIMGetTimeSpecFromNDSTime(NDS_TIME *rtc_p, struct timespec *ts_p);
#endif

/* Alarm device file descriptor */
static int g_rtc_fd = -1;

/******************************************************************************
 * Function    :  HDISetRTC
 * Description :  This routine sets time in rtc device.
 * Inputs      :  rtc_p - mjd and utc time from TDT/TOT
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISetRTC (NDS_TIME *rtc_p)
{
    HDI_STATUS result = NOT_OK;
#ifndef SHIM_CONFIG_RTC_SUPPORTED
    result = FEATURE_NOT_SUPPORTED;
#else

    /* Note : Currently called only from one place, if called from multiple place needs syncronisation
       though not absolutely neccessary as mktime in SHIMSetRtcTime is thread-safe, still if you are 
       paranoid and likes extra overhead */

    if((NULL != rtc_p) && (g_rtc_fd != -1))
    {
		result = SHIMSetRtcTime(rtc_p);
    }
#endif /* SHIM_CONFIG_RTC_SUPPORTED */ 

	return result;
  
}


/******************************************************************************
 * Function    :  HDIGetRTC
 * Description :  This routine gets time from rtc device.
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDIGetRTC (NDS_TIME *rtc_p)
{
    HDI_STATUS result = NOT_OK;
#ifndef SHIM_CONFIG_RTC_SUPPORTED
    result = FEATURE_NOT_SUPPORTED;
#else
    /* Note : Currently called only from one place, if called from multiple place needs syncronisation
       though not absolutely neccessary as mktime in SHIMSetRtcTime is thread-safe, still if you are 
       paranoid and likes extra overhead */

    if((NULL != rtc_p) && (g_rtc_fd != -1))
    {
		result = SHIMGetRtcTime(rtc_p);
    }
#endif /* SHIM_CONFIG_RTC_SUPPORTED */ 
    
    return result;
}


/******************************************************************************
 * Function    :  H2C_OpenSetupRTC 
 * Description :  This routine open and initializes the  RTC device.
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS H2C_OpenSetupRTC(void)  
{
    HDI_STATUS result = NOT_OK;

    /* Open RTC device */
    result = SHIMOpenRtc();
   
   return result;
}


/******************************************************************************
 * Function    :  SHIMOpenRtc
 * Description :  This routine opens the rtc device.
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIMOpenRtc(void)
{
    HDI_STATUS result = NOT_OK;

    g_rtc_fd = RTC_DEVICE_OPEN(RTC_DEVICE, O_RDWR);
    if(g_rtc_fd > 0) 
    {
		result = OK;
    }
	
    return result;
}

/******************************************************************************
 * Function    :  SHIMCloseRtc
 * Description :  This routine closes the  rtc device.
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIMCloseRtc(void)
{
    /* This function is not used anywhere in the system, it is written only for completeness sake */
    HDI_STATUS result = NOT_OK;

    if(RTC_DEVICE_CLOSE(g_rtc_fd) >= 0) 
    {
		g_rtc_fd = -1;
		result = OK;		
    }

    return result;
}

/******************************************************************************
 * Function    :  SHIMSetRtcTime
 * Description :  This routine set the unix epozh time to rtc.
 * Inputs      :  rtc_p - mjd and utc time from TDT/TOT
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
#ifdef SHIM_CONFIG_RTC_SUPPORTED
static HDI_STATUS SHIMSetRtcTime(NDS_TIME *rtc_p)
{
    HDI_STATUS result = OK;
    int ioctl_result = -1;

#ifdef __ANDROID__
    struct timespec ts;
#else
	RTCValue ts;
#endif
	
#ifdef __ANDROID__	
	result = SHIMGetTimeSpecFromNDSTime(rtc_p, &ts);
#else
	ts.UTC=rtc_p->mutc;
	ts.MJD=rtc_p->mjd;
#endif

	if(result == OK)
	{
		/* Implementation is taken from SystemClock setCurrentTimeMillis(long millis) in android*/
		ioctl_result = RTC_DEVICE_IOCTL(g_rtc_fd, RTC_SET_CLOCK, &ts);
		if(ioctl_result < 0) 
		{
			result = NOT_OK;
		}
	}	
    return result;
}
#endif
/******************************************************************************
 * Function    :  SHIMGetRtcTime
 * Description :  This routine returns the current time in unix epoch seconds.
 * Inputs      :  None
 * Ouputs      :  unix_epoch - unix epoch time from rtc
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
#ifdef SHIM_CONFIG_RTC_SUPPORTED
static HDI_STATUS SHIMGetRtcTime(NDS_TIME *rtc_p)
{
    /* This function is not used anywhere in the system, it is written only for completeness sake */
	HDI_STATUS result = OK;
    int ioctl_result = -1;

#ifdef __ANDROID__
    struct timespec ts;
#else
	RTCValue ts;
#endif

	if(result == OK)
	{
		/* Implementation is taken from SystemClock setCurrentTimeMillis(long millis) in android*/
		ioctl_result = RTC_DEVICE_IOCTL(g_rtc_fd, RTC_GET_CLOCK, &ts);
		if(ioctl_result < 0) 
		{
			result = NOT_OK;
		}
	}
#ifdef __ANDROID__	
	result = SHIMGetNDSTimeFromTimeSpec(rtc_p, &ts);
#else
	rtc_p->mutc=ts.UTC;
	rtc_p->mjd=ts.MJD;
#endif
	
    return result;	
}
#endif
#ifdef __ANDROID__	
static HDI_STATUS SHIMGetNDSTimeFromTimeSpec(NDS_TIME *rtc_p, struct timespec *ts_p)
{
	HDI_STATUS hdi_status = OK;
	rtc_p->mjd = (ts_p->tv_sec / SECONDS_PER_DAY) + MJD_01JAN1970;
	rtc_p->mutc = ts_p->tv_sec % SECONDS_PER_DAY;

	return hdi_status;
}

static HDI_STATUS SHIMGetTimeSpecFromNDSTime(NDS_TIME *rtc_p, struct timespec *ts_p)
{
  HDI_STATUS hdi_status = NOT_OK;
  time_t epoch_time_sec = -1;
  
  epoch_time_sec = (rtc_p->mutc + (rtc_p->mjd - MJD_01JAN1970) * SECONDS_PER_DAY);

  if (epoch_time_sec > 0 && epoch_time_sec < INT_MAX)
  {
    ts_p->tv_sec = (time_t) epoch_time_sec; 
    ts_p->tv_nsec = 0;
    hdi_status = OK;
  } 
  
  return hdi_status;
}

#endif /* __ANDROID__ */

