/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native Time Module                                  *
*  File Name           :  natTime.c                                           *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG time                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.4  $$Author:   ramarajb  $$Date:   12 Oct 2006 20:58:44  $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include <stdio.h>  /* for sprintf */
#include <time.h>

#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"

#include "apisienq.h"

#include "apirtc.h"

/* AppEngine specific headers */
#include "memcfg.h"
#include "appbase.h"
/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif
#include "natdata.h"
#include "nattime.h"


/* get utc time */
NATEXPORT jint NATCALL NATTIME_natGetUTCCurrentTime(NatEnv *env, jclass thisClass)
    {
        jint jRet;
        ULONG ansi_time;

        ENGAPIAppBaseGetCurrentUTCTimeAsLong(&ansi_time);
        jRet = ansi_time;

        return jRet;
    }

/* get local time */
NATEXPORT jint NATCALL NATTIME_natGetLocalCurrentTime(NatEnv *env, jclass thisClass)
    {
        jint jRet;
        ULONG ansi_time;

        ENGAPIAppBaseGetCurrentLocalTimeAsLong(&ansi_time);
        jRet = ansi_time;

        return jRet;
    }

/* Get UTC time in local time format */
NATEXPORT jint NATCALL NATTIME_natConvertUTCTimeToLocalTime(NatEnv *env, jclass thisClass, jint jUTCTimeInSec)
    {
        jint jRet;

        ENGAPIAppBaseConvertUTCTimeToLocalTimeInLong((ULONG)jUTCTimeInSec, (ULONG *)&jRet);

        return jRet;
    }

/* Get UTlocalC time in utc time format */
NATEXPORT jint NATCALL NATTIME_natConvertLocalTimeToUTCTime(NatEnv *env, jclass thisClass, jint jUTCTimeInSec)
    {
        jint jRet;

        /* TODO : */
        ENGAPIAppBaseConvertLocalTimeToUTCTimeInLong((ULONG)jUTCTimeInSec, (ULONG *)&jRet);
    
        return jRet;
    }

/* Validate the local time */
NATEXPORT jboolean NATCALL NATTIME_natIsLocalTimeValid(NatEnv *env, jclass thisClass, jint jUTCTimeInSec)
    {
        jboolean jRet;

        jRet = ENGAPIAppBaseIsLocalTimeValid((ULONG)jUTCTimeInSec);
    
        return (jboolean)jRet;
    }

NATEXPORT jint NATCALL NATTIME_natGetSecond(NatEnv *env, jclass thisClass, jint jTimeInSec)
    {
        jint jRet;
        struct tm ansi_tm;

        ENGAPIAppBaseConvertAnsiTimeToAnsiTM(jTimeInSec, &ansi_tm);
        jRet = ansi_tm.tm_sec;

        return jRet;
    }

NATEXPORT jint NATCALL NATTIME_natGetMinute(NatEnv *env, jclass thisClass, jint jTimeInSec)
    {
        jint jRet;
        struct tm ansi_tm;

        ENGAPIAppBaseConvertAnsiTimeToAnsiTM(jTimeInSec, &ansi_tm);
        jRet = ansi_tm.tm_min;

        return jRet;
    }

NATEXPORT jint NATCALL NATTIME_natGetHour(NatEnv *env, jclass thisClass, jint jTimeInSec)
    {
        jint jRet;
        struct tm ansi_tm;

        ENGAPIAppBaseConvertAnsiTimeToAnsiTM(jTimeInSec, &ansi_tm);
        jRet = ansi_tm.tm_hour;

        return jRet;
    }

NATEXPORT jint NATCALL NATTIME_natGetMonth(NatEnv *env, jclass thisClass, jint jTimeInSec)
    {
        jint jRet;
        struct tm ansi_tm;

        ENGAPIAppBaseConvertAnsiTimeToAnsiTM(jTimeInSec, &ansi_tm);
        jRet = (jint)(ansi_tm.tm_mon) + 1;

        return jRet;
    }

NATEXPORT jint NATCALL NATTIME_natGetYear(NatEnv* env, jclass thisClass, jint jTimeInSec)
    {
        jint jRet;
        struct tm ansi_tm;

        ENGAPIAppBaseConvertAnsiTimeToAnsiTM(jTimeInSec, &ansi_tm);
        jRet = 1900 + (jint)(ansi_tm.tm_year);

        return jRet;
    }

NATEXPORT jint NATCALL NATTIME_natGetDayOfWeek(NatEnv* env, jclass thisClass, jint jTimeInSec)
    {
        jint jRet;
        struct tm ansi_tm;

        ENGAPIAppBaseConvertAnsiTimeToAnsiTM(jTimeInSec, &ansi_tm);
        jRet = (jint)(ansi_tm.tm_wday) + 1;

        return jRet;
    }

NATEXPORT jint NATCALL NATTIME_natGetDayOfMonth(NatEnv *env, jclass thisClass, jint jTimeInSec)
    {
        jint jRet;
        struct tm ansi_tm;

        ENGAPIAppBaseConvertAnsiTimeToAnsiTM(jTimeInSec, &ansi_tm);
        jRet = ansi_tm.tm_mday;

        return jRet;
    }

NATEXPORT jint NATCALL NATTIME_natGetDayOfYear(NatEnv *env, jclass thisClass, jint jTimeInSec)
    {
        jint jRet;
        struct tm ansi_tm;

        ENGAPIAppBaseConvertAnsiTimeToAnsiTM(jTimeInSec, &ansi_tm);
        jRet = (jint)(ansi_tm.tm_yday) + 1;

        return jRet;
    }

/* This native call returns the OS ticks*/
NATEXPORT jlong NATCALL NATTIME_natGetOSTicks(NatEnv *env, jclass thisClass)
    {
        ULONG ticks = 0;
        jlong return_ticks = {0};

        STATUS status = ERROR;

        status = APIGetOSTime(&ticks);
        if(status != OK)
        {
            ticks = 0;
        }

        /*memcpy ( (void *)&(return_ticks.lo), (const void *)&ticks, sizeof(ULONG));*/
        NAT_SET_LONG_LO(return_ticks, ticks);

        return(return_ticks);
    }




