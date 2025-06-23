/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Astro                                            *
*  Task/Module Name    :  VM native methods                                            *
*  File Name           :  natrtctimer.c                                            *
*  Author              :  Hemanth Manyam                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module deals with rtc timer native APIs exposed     *
                          to java                                             *
*                      :                                                      *
******************************************************************************/

/* Std includes */
#include "type.h"
#include "string.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apirtc.h"


/* AppEngine specific headers*/
#include "appbase.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "jni.h"
#include "natrtctimer.h"
#include "natutil.h"
#include "nds_comm.h"
#include "nat.h"


/*Rtc Timer event callback members*/
static jobject f_RtcTimerCallBkObj = 0; /* The Java listener object ID */
static NAT_METHOD f_RtcTimerCallBkMethod = NULLVAL;  /* The method pointer of the Java listener */
static NatEnv* gEnv = NULL;

/*static functions*/
static void NotifyJava_RtcTimerExpiryCallback(_in_ ULONG timer_id);
static STATUS DeSerializeUserData(_in_ NatEnv *env, _in_ jobject jUserData,_in_out_ APP_RTC_TIMER_USERDATA *rtc_timer_user_data);

NATEXPORT void NATCALL NATRTCTimer_natSetRtcTimerListener(_in_ NatEnv *env,_in_ jclass thisClass,_in_ jobject jRtcTimerListener)
{
    NAT_CLASSREF clsp;
    int meth_index = 0;

    if ((env == NULL) || (0 == jRtcTimerListener))
    {
        ENGAPIAppbaseSetRtcTimerExpiryHandler(NULL);
        if (f_RtcTimerCallBkObj)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_RtcTimerCallBkObj);
            f_RtcTimerCallBkObj  = 0;
        }
        f_RtcTimerCallBkMethod = NULLVAL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jRtcTimerListener);
        if (clsp != NULLVAL)
        {
            f_RtcTimerCallBkObj = jRtcTimerListener;

#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            f_RtcTimerCallBkMethod = NAT_GET_METHOD(env, clsp, meth_index, "rtcTimerExpired", "(I)V");

            if (f_RtcTimerCallBkObj != (jobject)0)
            {
                f_RtcTimerCallBkObj= NAT_SET_PERSIST_OBJECT(env, f_RtcTimerCallBkObj);

            }
            gEnv = env;
            ENGAPIAppbaseSetRtcTimerExpiryHandler(NotifyJava_RtcTimerExpiryCallback);
        }
    }
}

NATEXPORT jlong NATCALL NATRTCTimer_natStartTimer(_in_ NatEnv *env, _in_ jclass thisClass, _in_ jlong jtimeout, _in_ jobject jUserData)
{
    STATUS status = ERROR;
    ULONG timer_id = 0;
    jlong jtimerId = {0};
    ULONG delay = 0;
    APP_RTC_TIMER_USERDATA user_data = {0};

    if ((env != NULL) && (0 != jUserData))
    {
        status = DeSerializeUserData(env,jUserData,&user_data);
        if (OK == status)
        {
            delay = (ULONG) NAT_GET_LONG_LO(jtimeout);
            if(OK != ENGAPIAppbaseStartRtcTimer(&timer_id, delay, &user_data, sizeof(APP_RTC_TIMER_USERDATA)))
            {
                timer_id = API_TIMER_ID_INVALID;
            }
            NAT_SET_LONG_VAL(jtimerId,0,timer_id);
        }
    }

    return jtimerId;
}

NATEXPORT jint NATCALL NATRTCTimer_natStopTimer(_in_ NatEnv *env, _in_ jclass thisClass, _in_ jlong jtimerId)
{
    jint ret = JNI_ERROR;
    ULONG timer_id = 0;

    if (env != NULL)
    {
        timer_id = (ULONG) NAT_GET_LONG_LO(jtimerId);
        if((timer_id != API_TIMER_ID_INVALID) && (OK == ENGAPIAppbaseStopRtcTimer(timer_id)))
        {
            ret = JNI_OK;
        }
    }
    return ret;
}

/* callback function On Rtc Timer Expiry*/
static void NotifyJava_RtcTimerExpiryCallback(_in_ ULONG timer_id)
{
    if ( 0 != f_RtcTimerCallBkObj)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, f_RtcTimerCallBkMethod, f_RtcTimerCallBkObj,
                                0, 2, 0, (jint)timer_id);
    }
}

static STATUS DeSerializeUserData(_in_ NatEnv *env, _in_ jobject jUserData,_in_out_ APP_RTC_TIMER_USERDATA *rtc_timer_user_data)
{
    STATUS status = ERROR;
    JNI_RTC_TIMER_USERDATA_OBJREF jni_timer_user_data = NULLVAL;
    if (NULL == rtc_timer_user_data)
    {
        return status;
    }

    jni_timer_user_data = (JNI_RTC_TIMER_USERDATA_OBJREF) NAT_GET_OBJREF(env, jUserData);

    if (NULLVAL != jni_timer_user_data)
    {
        rtc_timer_user_data->is_itv_exit_required = (BOOLEAN) NAT_GET_INT(env, jni_timer_user_data, is_itv_exit_required);
        status = OK;
    }
    return status;
}

