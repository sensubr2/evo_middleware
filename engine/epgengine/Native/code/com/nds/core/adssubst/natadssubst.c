/******************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA                                            *
*                                                                             *
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L                      *
*                                                                             *
*  The copyright of this document is vested in SYNAMEDIA Ltd. without         *
*  whose prior written permission its contents must not be published,adapted  *
*  or reproduced in any form or disclosed or issued to any third party.       *
*******************************************************************************
*                                                                             *
*  Project Name        :  Dynamic Ad insertion                                *
*  Task/Module Name    :  Native part of Ads Substitution Module              *
*  File Name           :  natadssubst.c                                       *
*  Author              :  Ravi V                                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module deals with ads substitution native APIs *
                          exposed to java                                     *
*                      :                                                      *
******************************************************************************/
/* ANSI includes */
#include <stdint.h>
#include "type.h"
#include "string.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apidev.h"
#include "apievent.h"
#include "apigui.h"
#include "api_cmm.h"
#include "locator.h"

/* General includes */
#include "ucos.h"

#include "memcfg.h"

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif
#include "jni.h"
#include "natdata.h"
#include "natutil.h"
#include "nds_comm.h"
#include "natadssubst.h"


#include "adssubst.h"

/* Ads substitution status event callback members */
static jobject f_AdsSubstStatusCallBkObj = 0; /* The Java listener object ID */
static NAT_METHOD f_AdsSubstStatusCallBkMethod = NULLVAL;  /* The method pointer of the Java listener */
static NatEnv* gEnv = NULL;

static void NotifyJava_AdsSubstStatus(_in_ ULONG subst_status);

NATEXPORT void NATCALL NATADSSUBST_natAdsSubstStatusCallback(_in_ NatEnv *env ,_in_ jclass thisClass,
            jobject jAdsSubstStatusListener)
{
    NAT_CLASSREF clsp;
    int meth_index = 0;

    if ((env == NULL) || (0 == jAdsSubstStatusListener))
    {
        ENGAPIRegisterAdsSubstStatusHandler(NULL);
        if (f_AdsSubstStatusCallBkObj)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_AdsSubstStatusCallBkObj);
            f_AdsSubstStatusCallBkObj  = 0;
        }
        f_AdsSubstStatusCallBkMethod = NULLVAL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jAdsSubstStatusListener);
        if (clsp != NULLVAL)
        {
            f_AdsSubstStatusCallBkObj = jAdsSubstStatusListener;

#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            f_AdsSubstStatusCallBkMethod = NAT_GET_METHOD(env, clsp, meth_index, "NotifyJava_AdsSubstStatus", "(I)V");
            if (f_AdsSubstStatusCallBkObj != (jobject)0)
            {
                f_AdsSubstStatusCallBkObj= NAT_SET_PERSIST_OBJECT(env, f_AdsSubstStatusCallBkObj);
            }
            gEnv = env;
            ENGAPIRegisterAdsSubstStatusHandler(NotifyJava_AdsSubstStatus);
        }
    }
}

NATEXPORT jboolean NATCALL NATADSSUBST_natGetAdRunningStatus(NatEnv* env, jclass thisClass)
{
    BOOLEAN is_ad_running = FALSE;

    is_ad_running = ENGAPIIsAdsSubstitutionRunning();

    return ((is_ad_running == TRUE) ? JNI_TRUE : JNI_FALSE);
}

NATEXPORT void NATCALL NATADSSUBST_natNotifyNonSkippableAdsPopupVisibility(NatEnv * env, jclass thisClass,jboolean visibility)
{
    ENGNotifyNonSkippableAdsPopupVisibility(visibility);
}

/* callback function for Ads substitution status */
static void NotifyJava_AdsSubstStatus(_in_ ULONG subst_status)
{
    if ( 0 != f_AdsSubstStatusCallBkMethod)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, f_AdsSubstStatusCallBkMethod, f_AdsSubstStatusCallBkObj,
                    0, 1, (jint)subst_status);
    }
}

NATEXPORT jstring NATCALL NATADSSUBST_natAdsSubstGetDiagnosticsInfo(NatEnv *env, jclass thisClass, jint jDiagType)
{
    jstring jDiagString       = 0;
    STATUS status             = ERROR;
    USHORT buffer_size        = EPGE_DEBUG_DIAGNOSTICS_BUFFER_SIZE;
    UBYTE *diaginfo_buffer    = NULL ;

    if (( env != NULL) && (EPGE_DEBUG_DIAGNOSTICS_BUFFER_SIZE > 0))
    {
        diaginfo_buffer = APIMalloc(EPGE_DEBUG_DIAGNOSTICS_BUFFER_SIZE);
        if (diaginfo_buffer != NULL)
        {
            memset(diaginfo_buffer, 0x00, EPGE_DEBUG_DIAGNOSTICS_BUFFER_SIZE);
            status = ADSUBST_GetDiagnosticsInfo((DAI_SDK_DIAGNOSTICS_TYPE)jDiagType, buffer_size, diaginfo_buffer);
            if (status == OK)
            {
                jDiagString = JavaStringFromCByteArray(env, diaginfo_buffer);
            }
            APIFree(diaginfo_buffer);
        }
    }

    return jDiagString;
}
