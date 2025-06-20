/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Engine interface for voice recognition Module
 *  File Name           :  natmoca.c
 *  Author              :  lshama
 *  Originated          :
 *
 *************************************************************************************/
/* System common headers */

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apidld.h"
#include "apicagen.h"
#include "apisvm.h"
#include "appevent.h"
#include "api_cmm.h"
#include "apiinit.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apidld.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "nds_comm.h"
#include "jni.h"
#include "com_nds.h"
#include "natutil.h"
#include "nat.h"
#include "natdata.h"
#include "natmoca.h"

#include "moca_api.h"

/* AppEngine specific headers */
#include "moca.h"
#include "appenglog.h"



#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_MOCA_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static NatEnv *gEnv = NULL;

static jobject    f_MoCAEventStatusCallbackObj = 0;
static NAT_METHOD f_MocAEventStatusCallbackMeth = NULLVAL;


/*************************** Static Variables. ********************************/


/****************************** Static Functions ******************************/

static STATUS SerializeMoCASettings(NatEnv          *env,
                                    jobject         jMoCASettings,
                                    MOCA_SETTINGS   *moca_settings)
{
    STATUS                      status = ERROR;
    JNI_MOCA_SETTINGS_OBJREF    jni_moca_settings = NULLVAL;
    jbyteArray                  jMocaPasswd = 0;

    jni_moca_settings = (JNI_MOCA_SETTINGS_OBJREF) NAT_GET_OBJREF(env, jMoCASettings);
    if (NULLVAL != jni_moca_settings)
    {
        NAT_SET_INT(env, jni_moca_settings, bridgeMode, moca_settings->bridge_status);
        NAT_SET_INT(env, jni_moca_settings, encryptionMode, moca_settings->encryption_mode);
        if (MOCA_PASSWORD_VALID == moca_settings->password_state)
        {
            jMocaPasswd = JavaByteArrayFromCDataArray(env,
                                                      moca_settings->password,
                                                      moca_settings->password_length);
            NAT_SET_OBJECT(env, jni_moca_settings, mocaPassword, "[B", jMocaPasswd);
        }
        status = OK;
    }
    return status;
}

static STATUS DeSerializeMoCASettings(NatEnv        *env,
                                      jobject       jMoCASettings,
                                      MOCA_SETTINGS *moca_settings)
{
    STATUS                      status = ERROR;
    JNI_MOCA_SETTINGS_OBJREF    jni_moca_settings = NULLVAL;
    jbyteArray                  jPassword = 0;
    UBYTE                       *password = NULL;

    jni_moca_settings = (JNI_MOCA_SETTINGS_OBJREF)NAT_GET_OBJREF(env, jMoCASettings);
    if (NULLVAL != jni_moca_settings)
    {
        moca_settings->moca_settings_mask = NAT_GET_INT(env, jni_moca_settings, MoCASettingsMask);
        moca_settings->bridge_status = NAT_GET_INT(env, jni_moca_settings, bridgeMode);
        moca_settings->encryption_mode = NAT_GET_INT(env, jni_moca_settings, encryptionMode);

        jPassword = NAT_GET_OBJECT(env, jni_moca_settings, mocaPassword, "[B");
        if (NULLVAL != jPassword)
        {
            moca_settings->password_length = NAT_GET_ARRAY_LEN(env,jPassword);
            password = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jPassword);
            memcpy(moca_settings->password,
                   password,
                   moca_settings->password_length);
        }
        status = OK;
    }
    return status;
}

/* MoCA NetworkInfo */

static STATUS SerializeMoCANetworkInfo(NatEnv  *env,
            jobject jMoCANetworkInfo,
            MOCA_NETWORK_INFO   *moca_network_info)
{
    STATUS  status = ERROR;
    JNI_MOCA_NETWORK_INFO_OBJREF  jni_moca_network_info = NULLVAL;

    jni_moca_network_info = (JNI_MOCA_NETWORK_INFO_OBJREF) NAT_GET_OBJREF(env, jMoCANetworkInfo);
    if (NULLVAL != jni_moca_network_info)
    {
        NAT_SET_INT(env, jni_moca_network_info, version, moca_network_info->networkVersion);
        NAT_SET_INT(env, jni_moca_network_info, ncNodeId, moca_network_info->ncNodeID);
        NAT_SET_INT(env, jni_moca_network_info, numberOfNodes, moca_network_info->numConnectedNodes);
        status = OK;
    }

    return status;
}

/*******************************************************************************/

/* MoCA InterfaceInfo */

static STATUS SerializeMoCAInterfaceInfo(NatEnv          *env,
                                    jobject         jMoCAInterfaceInfo,
                                    MOCA_INTERFACE_INFO   *moca_interface_info)
{
    STATUS                          status = ERROR;
    JNI_MOCA_INTERFACE_INFO_OBJREF  jni_moca_moca_interface_info = NULLVAL;
    jbyteArray                      jguid = 0;
    jbyteArray                      jDriverVer = 0;

    jni_moca_moca_interface_info = (JNI_MOCA_INTERFACE_INFO_OBJREF) NAT_GET_OBJREF(env, jMoCAInterfaceInfo);
    if (NULLVAL != jni_moca_moca_interface_info)
    {
        jguid = JavaByteArrayFromCDataArray(env,moca_interface_info->guid,MOCA_GUID_LENGTH);
        NAT_SET_OBJECT(env, jni_moca_moca_interface_info, guid, "[B", jguid);

        jDriverVer = JavaByteArrayFromCDataArray(env, moca_interface_info->driverVer, MOCA_MAX_DRIVER_VER_LENGTH);
        NAT_SET_OBJECT(env, jni_moca_moca_interface_info, swVersion, "[B", jDriverVer);

        NAT_SET_INT(env, jni_moca_moca_interface_info, nodeNC, moca_interface_info->isNC);
        NAT_SET_INT(env, jni_moca_moca_interface_info, chFreqMHz, moca_interface_info->channelFreq);
        NAT_SET_INT(env, jni_moca_moca_interface_info, encryptionMode, moca_interface_info->privacyEnabled);
        NAT_SET_INT(env, jni_moca_moca_interface_info, txPktCount, moca_interface_info->txPktCnt);
        NAT_SET_INT(env, jni_moca_moca_interface_info, rxPktCount, moca_interface_info->rxPktCnt);
        NAT_SET_INT(env, jni_moca_moca_interface_info, errPktCount, moca_interface_info->errPktCnt);

        status = OK;
    }

    return status;
}

/*******************************************************************************/

/* MoCA DeviceInfo */

static STATUS SerializeMoCADeviceInfo(NatEnv  *env, 
                                jobject  jMoCADeviceInfo, 
                                MOCA_DEVICE_INFO  *moca_device_info)
{
    STATUS  status = ERROR;
    JNI_MOCA_DEVICE_INFO_OBJREF jni_moca_device_info = NULLVAL;
    jbyteArray  jbyteArrayObj = 0;

    jni_moca_device_info = (JNI_MOCA_DEVICE_INFO_OBJREF) NAT_GET_OBJREF(env, jMoCADeviceInfo);

    if (NULLVAL != jni_moca_device_info)
    {
        jbyteArrayObj = JavaByteArrayFromCDataArray(env, moca_device_info->hwVersion, MOCA_HARDWARE_STRING_LENGTH);
        NAT_SET_OBJECT(env, jni_moca_device_info, hwVersion, "[B", jbyteArrayObj);

        jbyteArrayObj = JavaByteArrayFromCDataArray(env, moca_device_info->vendorID, MOCA_VENDOR_STRING_LENGTH);
        NAT_SET_OBJECT(env, jni_moca_device_info, vendorId, "[B", jbyteArrayObj);

        NAT_SET_INT(env, jni_moca_device_info, lofFreqMHz, moca_device_info->lof);
        NAT_SET_INT(env, jni_moca_device_info, linkStatus, moca_device_info->linkStatus);
        NAT_SET_INT(env, jni_moca_device_info, versionSupported, moca_device_info->mocaSupportedVersion);

        status = OK;
    }
 return status;
}

/*******************************************************************************/

/*******************************************************************************/

NATEXPORT jint NATCALL NATMOCA_natGetSettings(NatEnv    *env,
                                                  jclass    thisClass,
                                                  jobject   jMoCASettings)
{
    STATUS          status = ERROR;
    jint            jRet = JNI_ERROR;
    MOCA_SETTINGS   moca_settings = {0};

    if ((env != NULL) && (jMoCASettings != 0))
    {
        status = ENGAPIMoCAGetSettings(&moca_settings);
        if (OK == status)
        {
            status = SerializeMoCASettings(env, jMoCASettings, &moca_settings);
            if (OK == status)
            {
                jRet = JNI_OK;
            }
        }
    }
    EPGE_DBG(("NATMOCA_natGetMoCASettings: jRet[%d] status[%d] ",jRet, status));
    return jRet;
}

NATEXPORT jint NATCALL NATMOCA_natSetSettings(NatEnv    *env,
                                                  jclass    thisClass,
                                                  jobject   jMoCASettings)
{
    STATUS          status = ERROR;
    jint            jRet = JNI_ERROR;
    MOCA_SETTINGS   moca_settings = {0};

    if ((env != NULL) && (jMoCASettings != 0))
    {
        status = DeSerializeMoCASettings(env, jMoCASettings, &moca_settings);
        if (OK == status)
        {
            status = ENGAPIMoCASetSettings(moca_settings);
            if (OK == status)
            {
                jRet = JNI_OK;
            }
        }
    }
    EPGE_DBG(("NATMOCA_natSetMoCASettings: jRet[%d] status[%d] ",jRet, status));
    return jRet;
}

NATEXPORT jint NATCALL NATMOCA_natGetMoCANetworkInfo(NatEnv    *env,
                                              jclass    thisClass,
                                              jobject   jMoCANetworkInfo)
{
    STATUS          status = ERROR;
    jint            jRet = JNI_ERROR;
    MOCA_NETWORK_INFO   moca_network_info = {0};

    if ((env != NULL) && (jMoCANetworkInfo != 0))
    {
        status = ENGAPIMoCAGetNetworkInfo(&moca_network_info);
        if (OK == status)
        {
            status = SerializeMoCANetworkInfo(env, jMoCANetworkInfo, &moca_network_info);
            if (OK == status)
            {
                jRet = JNI_OK;
            }
        }
    }
    EPGE_DBG(("NATMOCA_natGetMoCANetworkInfo: jRet[%d] status[%d] ",jRet, status));
    return jRet;
}

NATEXPORT jint NATCALL NATMOCA_natGetMoCAInterfaceInfo(NatEnv    *env,
                                                  jclass    thisClass,
                                                  jobject   jMoCAInterfaceInfo)
{
    STATUS          status = ERROR;
    jint            jRet = JNI_ERROR;
    MOCA_INTERFACE_INFO   moca_interface_info = {0};

    if ((env != NULL) && (jMoCAInterfaceInfo != 0))
    {
        status = ENGAPIMoCAGetInterfaceInfo(&moca_interface_info);
        if (OK == status)
        {
            status = SerializeMoCAInterfaceInfo(env, jMoCAInterfaceInfo, &moca_interface_info);
            if (OK == status)
            {
                jRet = JNI_OK;
            }
        }
    }
    EPGE_DBG(("NATMOCA_natGetMoCAInterfaceInfo: jRet[%d] status[%d] ",jRet, status));
    return jRet;
}

NATEXPORT jint NATCALL NATMOCA_natGetMoCADeviceInfo(NatEnv    *env,
                                                  jclass    thisClass,
                                                  jobject   jMoCADeviceInfo)
{
    STATUS          status = ERROR;
    jint            jRet = JNI_ERROR;
    MOCA_DEVICE_INFO   moca_device_info = {0};

    if ((env != NULL) && (jMoCADeviceInfo != 0))
    {
        status = ENGAPIMoCAGetDeviceInfo(&moca_device_info);
        if (OK == status)
        {
            status = SerializeMoCADeviceInfo(env, jMoCADeviceInfo, &moca_device_info);
            if (OK == status)
            {
                jRet = JNI_OK;
            }
        }
    }
    EPGE_DBG(("NATMOCA_natGetMoCADeviceInfo: jRet[%d] status[%d] ",jRet, status));
    return jRet;
}

NATEXPORT jint NATCALL NATMOCA_natDisableNetwork(NatEnv    *env,
                                                 jclass    thisClass)
{
    STATUS          status = ERROR;
    jint            jRet = JNI_ERROR;

    if(env != NULL)
    {
        status = ENGAPIMoCADeActivate();
        if (OK == status)
        {
            jRet = JNI_OK;
        }
    }
    EPGE_DBG(("NATMOCA_natDeActivateMoCA: jRet[%d] status[%d] ",jRet, status));
    return jRet;
}

NATEXPORT jint NATCALL NATMOCA_natActivateNetwork(NatEnv    *env,
                                                  jclass    thisClass)
{
    STATUS          status = ERROR;
    jint            jRet = JNI_ERROR;

    if(env != NULL)
    {
        status = ENGAPIMoCAActivate();
        if (OK == status)
        {
            jRet = JNI_OK;
        }
    }
    EPGE_DBG(("NATMOCA_natActivateMoCA: jRet[%d] status[%d] ",jRet, status));
    return jRet;
}

static STATUS
     NotifyJava_MoCADeviceStatusHandler(_in_ ULONG device_status, _in_ void *device_handle)
     {
         /* make sure there are listeners */
         if (f_MocAEventStatusCallbackMeth != NULLVAL)
         {
             /* Call the callback method of the object registered earlier */
             CALL_VOID_METHOD_NPARAMS(gEnv,
                                          f_MocAEventStatusCallbackMeth,
                                          f_MoCAEventStatusCallbackObj,
                                          0,    /* refs mask */
                                          2,
                                          (jint)device_handle,
                                          (jint)device_status);
         }
         return OK;
     }


NATEXPORT void NATCALL NATMOCA_natSetMoCADeviceStatusListener(NatEnv* env, jclass thisClass, jobject jObjmocaDeviceStatusHandler, jint eventMask)
{
     NAT_CLASSREF clsp = NULL;
     i16 firstMethodIndx = 0;

     if ((env == NULL) || (jObjmocaDeviceStatusHandler == 0))
     {
         ENGAPIMoCARegisterEventCallback(NULL, 0);
         if(f_MoCAEventStatusCallbackObj != 0)
         {
             NAT_CLEAR_PERSIST_OBJECT(env, f_MoCAEventStatusCallbackObj);
         }
         f_MoCAEventStatusCallbackObj = 0;
         f_MocAEventStatusCallbackMeth = NULLVAL;
     }
     else
     {
         clsp = NAT_GET_OBJCLASSREF(env, jObjmocaDeviceStatusHandler);
         if(clsp != NULLVAL)
         {
             f_MoCAEventStatusCallbackObj = jObjmocaDeviceStatusHandler;
#ifndef FEATURE_STANDARD_JNI
             firstMethodIndx = clsp->first_method_index;
#endif
             f_MocAEventStatusCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyMoCAEventStatus", "()V");
             f_MoCAEventStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_MoCAEventStatusCallbackObj);
             gEnv = env;
             ENGAPIMoCARegisterEventCallback(NotifyJava_MoCADeviceStatusHandler, eventMask);
         }
     }
}

NATEXPORT jint NATCALL NATMOCA_natGetActivationStatus(NatEnv *env, jclass thisClass)
{
    STATUS  status = ERROR;
    jint    jActivationStaus   = JNI_ERROR;
    MOCA_SETTINGS   moca_settings = {0};

    status = ENGAPIMoCAGetSettings(&moca_settings);
    if (OK == status)
    {
        jActivationStaus = moca_settings.activation_status;
    }
    EPGE_DBG(("NATMOCA_natGetActivationStaus: jActivationStatus[%d] status[%d]", jActivationStaus, status));
    return jActivationStaus;
}

NATEXPORT jint NATCALL NATMOCA_natResetNetwork(NatEnv *env,          jclass thisClass)
{
    STATUS  status = ERROR;
    jint    jRet   = JNI_ERROR;

    status = ENGAPIMoCAResetNetwork();
    if (OK == status)
    {
        jRet = JNI_OK;
    }
    EPGE_DBG(("NATMOCA_natResetNetwork: jRet[%d] status[%d]", jRet, status));
    return jRet;
}
