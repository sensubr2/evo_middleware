/******************************************************************************
*           Copyright (c) 2015       : Cisco                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in Cisco Ltd.                      *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Native part of RF4CE                                *
*  File Name           :  natrf4ce.c                                          *
*  Author              :  Pooja S                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with RF4CE Device                 *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

/*  System common headers  */
#include "type.h"
#include "apitype.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif

#include "nds_comm.h"
#include "jni.h"
#include "nds_comm.h"
#include "jni.h"
#include "natdata.h"


/* Middleware specific headers */
#include "type.h"
#include "apitype.h"
#include "apievent.h"
#include "apidev.h"
#include "api_cmm.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "jni.h"
#include "natlocator.h"
#include "natutil.h"

#include "rf4ce.h"
#include "natrf4ce.h"

static NatEnv *gEnv = NULL;

static jobject    f_Rf4CEDEviceStatusCallbackObj = 0;
static NAT_METHOD f_Rf4CEDEviceStatusCallbackMeth = NULLVAL;

static STATUS DeSerializeRFDevice(NatEnv* env,
                        jobject jRfDevice, RF4CE_DEVICE *rf_device);

static STATUS SerializeRFDevice(NatEnv* env, jobjectArray jobjArrayRfDeviceList,
                        RF4CE_DEVICE *rf_device, jint numDevice);

static STATUS SerializeRF4CENetworkInfo(NatEnv* env, jobject jObjRf4ceNwInfo,
                    RF4CE_CONTROL_NETWORK_INFO *rf4ce_nw_info);

static STATUS SerializeRF4CEAgilityInfo(NatEnv* env, jobject jObjRf4ceAgilityInfo,
                    RF4CE_CONTROL_AGILITY *rf4ce_agility_info);

static STATUS SerializeRF4CEDeviceDiagnostics(NatEnv* env, jobject jObjRf4ceDevDiag,
                    RF4CE_DEVICE_DIAG_INFO *rf4ce_dev_diag_info);
                    
static STATUS
    NotifyJava_Rf4CEDEviceStatusHandler(_in_ USHORT device_handle, _in_ USHORT device_status)
    {
        /* make sure there are listeners */
        if ( f_Rf4CEDEviceStatusCallbackMeth != NULLVAL )
        {
            /* Call the callback method of the object registered earlier */
            CALL_VOID_METHOD_NPARAMS(gEnv,
                                         f_Rf4CEDEviceStatusCallbackMeth,
                                         f_Rf4CEDEviceStatusCallbackObj,
                                         0,    /* refs mask */
                                         2,
                                         (jint)device_handle,
                                         (jint)device_status);
        }

        return OK;
    }
    
void com_nds_core_rf4ce_shutdown(void)
{
    ENGAPIRF4CERegisterDeviceStatusNotificationHandler(NULL);
    if (0 != f_Rf4CEDEviceStatusCallbackObj)
    {
        NAT_CLEAR_PERSIST_OBJECT(gEnv, f_Rf4CEDEviceStatusCallbackObj);
        f_Rf4CEDEviceStatusCallbackObj  = 0;
    }
    f_Rf4CEDEviceStatusCallbackMeth = NULL;
    gEnv = NULL;
}

NATEXPORT void NATCALL NATRF4CE_natSetRF4CEDeviceStatusListener(NatEnv* env, jclass thisClass, jobject jObjrf4ceDeviceStatusHandler)
{
    NAT_CLASSREF clsp = NULL;
    i16 firstMethodIndx = 0;
    
    if ((env == NULL) || (jObjrf4ceDeviceStatusHandler == 0))
    {
        ENGAPIRF4CERegisterDeviceStatusNotificationHandler(NULL);
        if(f_Rf4CEDEviceStatusCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_Rf4CEDEviceStatusCallbackObj);
        }
        f_Rf4CEDEviceStatusCallbackObj = 0;
        f_Rf4CEDEviceStatusCallbackMeth = NULLVAL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jObjrf4ceDeviceStatusHandler);
        if(clsp != NULLVAL)
        {
            f_Rf4CEDEviceStatusCallbackObj = jObjrf4ceDeviceStatusHandler;
#ifndef FEATURE_STANDARD_JNI
            firstMethodIndx = clsp->first_method_index;
#endif
            f_Rf4CEDEviceStatusCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyRF4CEDeviceStatusInfo", "()V");
            f_Rf4CEDEviceStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_Rf4CEDEviceStatusCallbackObj);
            gEnv= env;
            ENGAPIRF4CERegisterDeviceStatusNotificationHandler(NotifyJava_Rf4CEDEviceStatusHandler);
        }
    }
}

NATEXPORT jstring NATCALL NATRF4CE_natGetRF4CEDevicePairingKeys(NatEnv* env, jclass thisClass, _in_ jint jDeviceHandle)
{
    jstring jPairingKeys = 0;
    UBYTE   pairing_key[MAX_RF_DEVICE_PAIRING_KEY_LEN]= {0};

    if (OK == ENGAPIRF4CEGetDevicePairingKeys((USHORT)jDeviceHandle, pairing_key))
    {
        jPairingKeys = JavaStringFromCByteArray (env,(UBYTE *)pairing_key);
    }
    return jPairingKeys;
}

NATEXPORT jint NATCALL NATRF4CE_natGetRF4CEDevicePairingStatus(NatEnv* env, jclass thisClass, _in_ jint jDeviceHandle)
{
    jint    jRet = JNI_ERROR;
    RF_DEVICE_PAIRING_STATUS    pairing_status = 0;

    if (OK == ENGAPIRF4CEGetDevicePairingStatus((USHORT)jDeviceHandle, &pairing_status))
    {
        jRet = pairing_status;
    }
    return jRet;
}

NATEXPORT jint NATCALL NATRF4CE_natSetRF4CEDevicePairingStatus(NatEnv* env, jclass thisClass, _in_ jint jProfileType, _in_ jint jPairing_status)
{
    jint    jRet = JNI_ERROR;

    if (OK == ENGAPIRF4CESetDevicePairingStatus((USHORT)jProfileType,(USHORT)jPairing_status))
    {
        jRet = JNI_OK;
    }
    return jRet;
}

NATEXPORT jint NATCALL NATRF4CE_natGetRF4CEBatteryStatus(NatEnv* env, jclass thisClass, _in_ jint jDeviceHandle)
{
    jint    jRet = JNI_ERROR;
    USHORT  battery_status = 0;

    if (OK == ENGAPIRF4CEGetDeviceBatteryStatus((USHORT)jDeviceHandle, &battery_status))
    {
        jRet = battery_status;
    }
    return jRet;
}

NATEXPORT jint NATCALL NATRF4CE_natStartScan(NatEnv* env, jclass thisClass, _in_ jint jProfileType, _in_ jint jScanTimeout)
{
    jint jRet = JNI_ERROR;

    if (OK == ENGAPIRF4CEDeviceStartScan((USHORT)jProfileType, (USHORT)jScanTimeout))
    {
        jRet = JNI_OK;
    }
    return jRet;
}

NATEXPORT jint NATCALL NATRF4CE_natGetBatteryLevel(NatEnv* env, jclass thisClass, _in_ jint jProfileType)
{
    jint    jRet = JNI_ERROR;
    USHORT  battery_level = 0;

    if (OK == ENGAPIRF4CEActiveDeviceGetBatteryLevel((USHORT)jProfileType, &battery_level))
    {
        jRet = battery_level;
    }
    return jRet;
}


NATEXPORT jint NATCALL NATRF4CE_natGetRF4CEDeviceUnPairingStatus(NatEnv* env, jclass thisClass, _in_ jint jDeviceHandle)
{
    jint    jRet = JNI_ERROR;
    RF_DEVICE_UNPAIRING_STATUS unpairing_status = 0;

    if (OK == ENGAPIRF4CEGetDeviceUnPairingStatus((USHORT)jDeviceHandle, &unpairing_status))
    {
        jRet = unpairing_status;
    }
    return jRet;
}

NATEXPORT jint NATCALL NATRF4CE_natGetRF4CEResetStatus(NatEnv* env, jclass thisClass)
{
    jint    jRet = JNI_ERROR;
    RF_RESET_STATUS reset_status = RF_RESET_FAILED;

    if (OK == ENGAPIRF4CEGetResetStatus(&reset_status))
    {
        jRet = reset_status;
    }
    return jRet;
}


NATEXPORT jint NATCALL NATRF4CE_natGetNumPairedDevice(NatEnv* env, jclass thisClass)
{
    return ENGAPIRF4CEGetNumPairedDevice();
}

NATEXPORT jint NATCALL NATRF4CE_natGetPairedDeviceList(NatEnv* env, jclass thisClass,
            jobjectArray jobjArrayRfDeviceList, jint numDevice)
{
    STATUS status = NOT_OK;
    jint jRet = JNI_ERROR;
    RF4CE_DEVICE *rf_device = NULL;

    rf_device = (RF4CE_DEVICE *)APIMalloc(numDevice * sizeof (RF4CE_DEVICE));
    if (NULL != rf_device)
    {
        memset(rf_device, 0x00, numDevice * sizeof (RF4CE_DEVICE));
        status = ENGAPIRF4CEGetPairedDeviceList(rf_device, &numDevice);
        if (OK == status)
        {
            SerializeRFDevice(env, jobjArrayRfDeviceList, rf_device, numDevice);
        }
        APIFree(rf_device);
        if (OK == status)
        {
            jRet = JNI_OK;
        }
    }
    return jRet;
}

NATEXPORT jint NATCALL NATRF4CE_natUnPairDevice(NatEnv* env, jclass thisClass,
            jobject jObjRfDevice)
{
    STATUS status = NOT_OK;
    jint    jRet = JNI_ERROR;
    RF4CE_DEVICE rf_device = {0};

    status = DeSerializeRFDevice(env, jObjRfDevice, &rf_device);
    if (OK == status)
    {
        status = ENGAPIRF4CEUnPairDevice(&rf_device);
    }

    if (OK == status)
    {
        jRet = JNI_OK;
    }
    return jRet;
}

NATEXPORT jint NATCALL NATRF4CE_natGetRF4CENetworkInfo(NatEnv* env, 
            jobject jObjRf4ceNwInfo)
{
    STATUS status = NOT_OK;
    RF4CE_CONTROL_NETWORK_INFO rf4ce_nw_info = {0};

    status = ENGAPIRF4CEGetNetworkInfo(&rf4ce_nw_info);
    if (OK == status)
    {
        status = SerializeRF4CENetworkInfo(env, jObjRf4ceNwInfo, &rf4ce_nw_info);
    }

    return (OK == status)? JNI_OK : JNI_ERROR;
}


NATEXPORT jint NATCALL NATRF4CE_natGetRF4CEAgilityInfo(NatEnv* env, 
            jobject jObjRf4ceAgilityInfo)
{
    STATUS status = NOT_OK;
    RF4CE_CONTROL_AGILITY rf4ce_agility_info = {0};

    status = ENGAPIRF4CEGetAgilityInfo(&rf4ce_agility_info);
    if (OK == status)
    {
        status = SerializeRF4CEAgilityInfo(env, jObjRf4ceAgilityInfo, &rf4ce_agility_info);
    }

    return (OK == status)? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATCALL NATRF4CE_natGetRF4CEDeviceDiagnostics(NatEnv* env, 
            jobject jObjRf4ceDevice, jobject jObjRf4ceDevDiag)
{
    STATUS status = NOT_OK;
    jint   jRet = JNI_ERROR;
    RF4CE_DEVICE_DIAG_INFO rf4ce_dev_diag_info = {0};
    RF4CE_DEVICE rf_device = {0};

    status = DeSerializeRFDevice(env, jObjRf4ceDevice, &rf_device);
    if (OK == status)
    {
        status = ENGAPIRF4CEGetDeviceDiagnostics(&rf_device, &rf4ce_dev_diag_info);
    }

    if (OK == status)
    {
        status = SerializeRF4CEDeviceDiagnostics(env, jObjRf4ceDevDiag, &rf4ce_dev_diag_info);
    }
    return (OK == status)? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATCALL NATRF4CE_natResetNetwork(NatEnv* env, 
            jclass thisClass, jboolean jFlush)
{
    STATUS status = OK;
    jint   jRet = JNI_ERROR;

	status = ENGAPIRF4CEResetControlDevice((BOOLEAN)jFlush);
    return (OK == status)? JNI_OK : JNI_ERROR;
}

static STATUS SerializeRFDevice(NatEnv* env, jobjectArray jobjArrayRfDeviceList,
                    RF4CE_DEVICE *rf_device, jint numDevice)
{
    STATUS                  status = NOT_OK;
    jobject                 jObjRefDevice = 0;
    JNI_RF4CE_DEVICE_REF    jni_rf_device = NULL;
    UBYTE                   *jByte    = NULL;
    jbyteArray              rf4ceAddress = 0;
    USHORT                  evt_index = 0;

    for (evt_index = 0; evt_index < numDevice; evt_index ++)
    {
        jObjRefDevice = NAT_GET_OBJECTARRAY_ELEMENT(env, jobjArrayRfDeviceList, evt_index);
        jni_rf_device = (JNI_RF4CE_DEVICE_REF)NAT_GET_OBJREF(env, jObjRefDevice);

        if (NULL != jni_rf_device)
        {
            NAT_SET_INT(env, jni_rf_device, deviceHandle, rf_device->device_handle);
            rf4ceAddress = NAT_GET_OBJECT(env, jni_rf_device, address, "[B");
            if (rf4ceAddress!= 0)
            {
                jByte = (UBYTE*)NAT_GET_BYTEARRAY_ELEMENTS(env, rf4ceAddress);

                memcpy(jByte, rf_device->address, MAX_RF4CE_DEVICE_ADDRESS_LENGTH);
                NAT_RELEASE_BYTEARRAY_ELEMENTS(env, rf4ceAddress, jByte);
            }
            status = OK;
        }
    }

    return status;
}

static STATUS DeSerializeRFDevice(NatEnv* env,
                    jobject jObjRfDevice, RF4CE_DEVICE *rf_device)
{
    STATUS                  status = NOT_OK;
    JNI_RF4CE_DEVICE_REF    jni_rf_device = NULL;
    UBYTE                   *jByte    = NULL;
    jbyteArray              rf4ceAddress = 0;

    jni_rf_device = (JNI_RF4CE_DEVICE_REF)NAT_GET_OBJREF(env, jObjRfDevice);
    if (NULL != jni_rf_device)
    {
        rf_device->device_handle = NAT_GET_INT(env, jni_rf_device, deviceHandle);

        rf4ceAddress = NAT_GET_OBJECT(env, jni_rf_device, address, "[B");
        if (rf4ceAddress!= 0)
        {
            jByte = (UBYTE*)NAT_GET_BYTEARRAY_ELEMENTS(env, rf4ceAddress);

            memcpy(rf_device->address, jByte, MAX_RF4CE_DEVICE_ADDRESS_LENGTH);
            NAT_RELEASE_BYTEARRAY_ELEMENTS(env, rf4ceAddress, jByte);
        }
        status = OK;
    }
    return status;
}

static STATUS SerializeRF4CENetworkInfo(NatEnv* env, jobject jObjRf4ceNwInfo,
                    RF4CE_CONTROL_NETWORK_INFO *rf4ce_nw_info)
{
    STATUS                  status = NOT_OK;
    JNI_RF4CE_NETWORK_INFO_REF jni_rf_nw_info = NULL;
    UBYTE                   *jByte    = NULL;
    jbyteArray              rf4ceAddress = 0;

    jni_rf_nw_info = (JNI_RF4CE_NETWORK_INFO_REF)NAT_GET_OBJREF(env, jObjRf4ceNwInfo);
    if (NULL != jni_rf_nw_info)
    {
        rf4ceAddress = NAT_GET_OBJECT(env, jni_rf_nw_info, address, "[B");
        if (rf4ceAddress!= 0)
        {
            jByte = (UBYTE*)NAT_GET_BYTEARRAY_ELEMENTS(env, rf4ceAddress);

            memcpy(jByte, rf4ce_nw_info->address, MAX_RF4CE_DEVICE_ADDRESS_LENGTH);
            NAT_RELEASE_BYTEARRAY_ELEMENTS(env, rf4ceAddress, jByte);
        }
        NAT_SET_INT(env, jni_rf_nw_info, shortAddress, rf4ce_nw_info->shortAddress);
        NAT_SET_INT(env, jni_rf_nw_info, panID, rf4ce_nw_info->panID);
        status = OK;
    }

    return status;
}

static STATUS SerializeRF4CEAgilityInfo(NatEnv* env, jobject jObjRf4ceAgilityInfo,
                    RF4CE_CONTROL_AGILITY *rf4ce_agility_info)
{
    STATUS                  status = NOT_OK;
    JNI_RF4CE_AGILITY_INFO_REF jni_rf_agility_info = NULL;
    JNI_RF4CE_CHANNEL_INFO_REF jni_rf_channel_info = NULL;
    jobject                 jObjRfChannel = 0;
    USHORT count = 0;

    jni_rf_agility_info = (JNI_RF4CE_AGILITY_INFO_REF)NAT_GET_OBJREF(env, jObjRf4ceAgilityInfo);
    if (NULL != jni_rf_agility_info)
    {
        /* Fill Transmit channels information. */
        jObjRfChannel = NAT_GET_OBJECTARRAY_ELEMENT(env, jni_rf_agility_info->channels, 0);
        if (0 != jObjRfChannel)
        {
            jni_rf_channel_info = (JNI_RF4CE_CHANNEL_INFO_REF)NAT_GET_OBJREF(env, jObjRfChannel);
            NAT_SET_INT(env, jni_rf_channel_info, channelNumber, rf4ce_agility_info->currentChan);
            NAT_SET_INT(env, jni_rf_channel_info, transmitFailure, rf4ce_agility_info->transmitFailures);
        }

            jObjRfChannel = NAT_GET_OBJECTARRAY_ELEMENT(env, jni_rf_agility_info->channels, 1);
        if (0 != jObjRfChannel)
        {
            jni_rf_channel_info = (JNI_RF4CE_CHANNEL_INFO_REF)NAT_GET_OBJREF(env, jObjRfChannel);
            NAT_SET_INT(env, jni_rf_channel_info, channelNumber, rf4ce_agility_info->bkChan1);
            NAT_SET_INT(env, jni_rf_channel_info, transmitFailure, rf4ce_agility_info->transmitFailureBkChan1);
        }

            jObjRfChannel = NAT_GET_OBJECTARRAY_ELEMENT(env, jni_rf_agility_info->channels, 2);
        if (0 != jObjRfChannel)
        {
            jni_rf_channel_info = (JNI_RF4CE_CHANNEL_INFO_REF)NAT_GET_OBJREF(env, jObjRfChannel);
            NAT_SET_INT(env, jni_rf_channel_info, channelNumber, rf4ce_agility_info->bkChan2);
            NAT_SET_INT(env, jni_rf_channel_info, transmitFailure, rf4ce_agility_info->transmitFailureBkChan2);
        }

        /* Fill rest of the Agility information. */
        NAT_SET_INT(env, jni_rf_agility_info, transmitThreshold, rf4ce_agility_info->agilityThreshold);
        status = OK;
    }

    return status;
}

static STATUS SerializeRF4CEDeviceDiagnostics(NatEnv* env, jobject jObjRf4ceDevDiag,
                    RF4CE_DEVICE_DIAG_INFO *rf4ce_dev_diag_info)
{
    STATUS                  status = NOT_OK;
    JNI_RF4CE_DEVICE_DIAGNOSTICS_REF jni_rf_dev_diag = NULL;
    jintArray               jProfiles = 0;

    jni_rf_dev_diag = (JNI_RF4CE_DEVICE_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jObjRf4ceDevDiag);
    if (NULL != jni_rf_dev_diag)
    {
        jProfiles = JavaIntArrayFromCShortArray(env, rf4ce_dev_diag_info->profileIds, rf4ce_dev_diag_info->numSupportedProfiles);
        NAT_SET_OBJECT(env, jni_rf_dev_diag, supportedProfiles,"[I",jProfiles);
        NAT_SET_INT(env, jni_rf_dev_diag, linkQuality, rf4ce_dev_diag_info->link_quality);
        NAT_SET_INT(env, jni_rf_dev_diag, srcNwAddress, rf4ce_dev_diag_info->sourceNetworkAddress);
        NAT_SET_INT(env, jni_rf_dev_diag, destNwAddress, rf4ce_dev_diag_info->destinationNetworkAddress);
        /* ToDo: Get proper values from CORE. */
        NAT_SET_INT(env, jni_rf_dev_diag, panID, 123);
        NAT_SET_INT(env, jni_rf_dev_diag, nodeCapabilities, 234);
        NAT_SET_INT(env, jni_rf_dev_diag, logicalChannel, 345);
        status = OK;
    }

    return status;
}


