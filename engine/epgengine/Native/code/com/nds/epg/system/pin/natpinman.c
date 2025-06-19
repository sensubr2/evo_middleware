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
*  Project Name        :  EPGEngine                                           *
*  Task/Module Name    :  Native part of Pin Manager Module                   *
*  File Name           :  natpinman.c                                         *
*  Author              :  Saravanan KR                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

/*  System common headers  */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"

#include "apisvm.h"
#include "apisienq.h"

/* AppEngine specific headers */
#include "memcfg.h"
#include "appbase.h"
#include "appevent.h"
#include "pinman.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "nds_comm.h"
#include "jni.h"
#include "natutil.h"
#include "natpinman.h"

/*For Logger*/
#include "applog.h"
#define EPGE_DBG(params)

static void NotifyPinStateChangeEvent(GENERIC_PIN_TYPE pin_type, PIN_STATE_UPDATE state);
static jint GetJNIReturnStatus(STATUS status);

static jobject   f_PinStateChangeListenerCallbackObj  = 0;
static NAT_METHOD f_PinStateChangeListenerCallbackMeth = NULLVAL;

static NatEnv * gEnv = NULLVAL;

NATEXPORT jint NATCALL NATPINMAN_natChange(NatEnv *env, jclass thisClass, jbyteArray jNewPin, jint jPinType)
{
    jint jRetStatus = JNI_ERROR;
    STATUS status = ERROR;
    USHORT pin_len = 0;
    UBYTE *pin_data = NULL;

    if ((env != NULL) && (jNewPin != 0))
    {

        pin_data = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jNewPin);
        if(pin_data != NULL)
        {
            pin_len  = (UBYTE)NAT_GET_ARRAY_LEN(env, jNewPin);

            status = ENGAPIPinManChangePin((GENERIC_PIN_TYPE)jPinType, pin_data, pin_len);
            jRetStatus = GetJNIReturnStatus(status);

            NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jNewPin, pin_data);
        }
    }

    return jRetStatus;
}

NATEXPORT jint NATCALL NATPINMAN_natGetTimeLeft(NatEnv *env, jclass thisClass, jint jPinType)
{
    jint jRetStatus = JNI_ERROR;
    STATUS status = ERROR;
    UBYTE time_in_mins = 0;

    if (env != NULL)
    {
        status = ENGAPIPinManGetTimeLeft((GENERIC_PIN_TYPE)jPinType, &time_in_mins);
        if (status == OK)
        {
            jRetStatus = (jint)time_in_mins;
        }
        else
        {
            jRetStatus = GetJNIReturnStatus(status);
        }
    }

    return jRetStatus;
}

NATEXPORT jint NATCALL NATPINMAN_natGetTriesLeft(NatEnv *env, jclass thisClass, jint jPinType)
{
    jint jRetStatus = JNI_ERROR;
    STATUS status = ERROR;
    UBYTE tries = 0;

    if (env != NULL)
    {
        status = ENGAPIPinManGetTriesLeft((GENERIC_PIN_TYPE)jPinType, &tries);
        if (status == OK)
        {
            jRetStatus = (jint)tries;
        }
        else
        {
            jRetStatus = GetJNIReturnStatus(status);
        }
    }

    return jRetStatus;
}

NATEXPORT jint NATCALL NATPINMAN_natIsDefaultPasswordChanged(NatEnv *env, jclass thisClass, jint jPinType)
{
    jint jRetStatus = JNI_ERROR;
    BOOLEAN is_default = FALSE;
    STATUS status = ERROR;

    if (env != NULL)
    {
        status = ENGAPIPinManIsDefaultPasswordChanged((GENERIC_PIN_TYPE)jPinType, &is_default);
        if (status == OK)
        {
            jRetStatus = (jint)is_default;
        }
        else
        {
            jRetStatus = GetJNIReturnStatus(status);
        }
    }

    return jRetStatus;
}

NATEXPORT jint NATCALL NATPINMAN_natIsEnabled(NatEnv *env, jclass thisClass, jint jPinType)
{
    jint jRetStatus = JNI_ERROR;
    BOOLEAN state = FALSE;
    STATUS status = ERROR;

    if (env != NULL)
    {
        status = ENGAPIPinManIsPinEnabled((GENERIC_PIN_TYPE)jPinType, &state);
        if (status == OK)
        {
            jRetStatus = (jint)state;
        }
        else
        {
            jRetStatus = GetJNIReturnStatus(status);
        }
    }

    return jRetStatus;
}

NATEXPORT jint NATCALL NATPINMAN_natIsPinEnabled(NatEnv *env, jclass thisClass, jint jUseCaseType)
{
    jint jRetStatus = JNI_ERROR;
    BOOLEAN state = FALSE;
    STATUS status = ERROR;

    status = ENGAPIPinManIsPinPoupEnabled((ULONG)jUseCaseType, &state);

    if (status == OK)
    {
        jRetStatus = (jint)state;
    }
    else
    {
        jRetStatus = GetJNIReturnStatus(status);
    }

    return jRetStatus;
}

NATEXPORT jint NATCALL NATPINMAN_natIsLocked(NatEnv *env, jclass thisClass, jint jPinType)
{
    jint jRetStatus = JNI_ERROR;
    BOOLEAN is_locked = FALSE;
    STATUS status = ERROR;

    if (env != NULL)
    {
        status = ENGAPIPinManIsLocked((GENERIC_PIN_TYPE)jPinType, &is_locked);
        if (status == OK)
        {
            jRetStatus = (jint)is_locked;
        }
        else
        {
            jRetStatus = GetJNIReturnStatus(status);
        }
    }

    return jRetStatus;
}

NATEXPORT jint NATCALL NATPINMAN_natSetEnable(NatEnv *env, jclass thisClass, jint jPinType, jboolean jPinEnableState)
{
    jint jRetStatus = JNI_ERROR;
    STATUS status = ERROR;

    if (env != NULL)
    {
        status = ENGAPIPinManSetPinEnable((GENERIC_PIN_TYPE)jPinType, (BOOLEAN)jPinEnableState);
        jRetStatus = GetJNIReturnStatus(status);
    }
    return jRetStatus;
}

NATEXPORT jint NATCALL NATPINMAN_natSetPinState(NatEnv *env, jclass thisClass, jboolean jPinEnableState, jint jUsecaseType)
{
    jint jRetStatus = JNI_ERROR;
    STATUS status = ERROR;

    if (env != NULL)
    {
        status = ENGAPIPinManSetPinState((ULONG)jUsecaseType, (BOOLEAN)jPinEnableState);
        jRetStatus = GetJNIReturnStatus(status);
    }
    return jRetStatus;
}

NATEXPORT jint NATCALL NATPINMAN_natVerify(NatEnv *env, jclass thisClass, jbyteArray jPinToVerify, jint jPinType, jboolean jCanLock)
{
    jint jRetStatus = JNI_ERROR;
    STATUS status = ERROR;
    USHORT pin_len = 0;
    UBYTE *pin_data = NULL;

    if ((env != NULL) && (jPinToVerify != 0))
    {
        pin_data = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jPinToVerify);
        if(pin_data != NULL)
        {
        pin_len  = (UBYTE)NAT_GET_ARRAY_LEN(env, jPinToVerify);

        status = ENGAPIPinManVerify((GENERIC_PIN_TYPE)jPinType, pin_data, pin_len, (BOOLEAN)jCanLock);
        jRetStatus = GetJNIReturnStatus(status);

        NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jPinToVerify, pin_data);
        }
    }
    return jRetStatus;
}

NATEXPORT void NATCALL NATPINMAN_natSetPinStateChangeCallback(NatEnv *env, jclass thisClass, jobject jCallback)
{
    int meth_index = 0;
    NAT_CLASSREF clsp = NULLVAL;

    if (env != NULL)
    {
        if (jCallback != 0)
        {
            clsp = NAT_GET_OBJCLASSREF(env, jCallback);
			if(clsp != NULLVAL)
			{
	            f_PinStateChangeListenerCallbackObj = jCallback;
#ifndef FEATURE_STANDARD_JNI
	            meth_index = clsp->first_method_index;
#endif
	            f_PinStateChangeListenerCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "pinStateEvent", "(II)V");
		     	gEnv = env;
	            ENGAPIPinManRegisterCallback(NotifyPinStateChangeEvent);
			}
			else
			{
				EPGE_DBG(("NATPINMAN_natSetPinStateChangeCallback: Failed to Set the call back"));
			}
        }
        else
        {
            f_PinStateChangeListenerCallbackObj = 0;
            f_PinStateChangeListenerCallbackMeth = NULLVAL;
            ENGAPIPinManRegisterCallback(NULL);
        }
    }
}

NATEXPORT void NATCALL NATPINMAN_natSetPinUseCaseTypeConfig(NatEnv *env, jclass thisClass, jintArray jUseCaseTypeArrayObj)
{
    jint *use_case_table = NULL;
    UBYTE max_num_use_case_types = 0;
    UBYTE count = 0;
    BYTE use_case_array[PIN_USE_CASE_TYPE_MAX];
    STATUS status = ERROR;

    if (jUseCaseTypeArrayObj != 0)
    {
        max_num_use_case_types = NAT_GET_ARRAY_LEN(env, jUseCaseTypeArrayObj);
        use_case_table = (jint *)NAT_GET_INTARRAY_ELEMENTS(env, jUseCaseTypeArrayObj);
        if ((use_case_table != NULL) && (max_num_use_case_types != 0))
        {
            for (; count < max_num_use_case_types; count++)
            {
                use_case_array[count] = use_case_table[count];
            }
            status = ENGAPIPinManSetPinUseCaseTypeConfig(max_num_use_case_types, use_case_array);
            EPGE_DBG(("NATPINMAN_natSetPinUseCaseTypeConfig : STATUS %d", status));
        }
    }
}

void com_nds_core_epg_system_pin_shutdown(void)
{
    f_PinStateChangeListenerCallbackObj = 0;
    f_PinStateChangeListenerCallbackMeth = NULL;
    ENGAPIPinManRegisterCallback(NULL);
}

static void NotifyPinStateChangeEvent(GENERIC_PIN_TYPE pin_type, PIN_STATE_UPDATE state)
{
    if (f_PinStateChangeListenerCallbackMeth != NULLVAL)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv,f_PinStateChangeListenerCallbackMeth,
                             f_PinStateChangeListenerCallbackObj,
                             0,
                             2,
                             pin_type,
                             state);
    }
}

static jint GetJNIReturnStatus(STATUS status)
{
    jint jRetValue = JNI_ERROR;

    switch (status)
    {
        case OK:
        case PINMAN_STATUS_WRONG_PIN:
        case PINMAN_STATUS_PIN_LOCKED:
        case PINMAN_STATUS_INVALID_PIN_TYPE:
        case PINMAN_STATUS_LOCK_NOT_SUPPORTED:
            /* Known error codes */
            jRetValue = status;
            break;
        default:
            /* Unknown eror codes, convert in to general error */
            jRetValue = JNI_ERROR;
            break;
    }
    return jRetValue;
}
 