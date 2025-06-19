/******************************************************************************
*           Copyright (c) 2JNI_OK11       : NDS - News Digital Systems        *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Bluetooth extension to STB                          *
*  Task/Module Name    :  Native part of Bluetooth Module                     *
*  File Name           :  natbluetooth.c                                      *
*  Author              :  Ritesh                                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module deals with bluetooth native APIs        *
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
#include "apigui.h"
#include "api_cmm.h"
#include "locator.h"

/* General includes */
#include "ucos.h"

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif
#include "jni.h"
#include "natdata.h"
#include "natutil.h"
#include "nds_comm.h"
#include "natbluetooth.h"
#include "natdvbstringutil.h"
#include "natresourcepool.h"

#include "btmanager.h"
#include "bluetooth.h"

/* Bluetooth status event callback members */
static jobject f_BluetoothPairingStatusCallBkObj = 0; /* The Java listener object ID */
static NAT_METHOD f_BluetoothPairingStatusCallBkMethod = NULLVAL;  /* The method pointer of the Java listener */
static jobject f_BluetoothPairingConfirmationRequestCallBkObj = 0; /* The Java listener object ID */
static NAT_METHOD f_BluetoothPairingConfirmationRequestCallBkMethod = NULLVAL;  /* The method pointer of the Java listener */
static NatEnv* gEnv = NULL;


/* callback function for Bluetooth Pairing status */
static void NotifyJava_BluetoothPairingStatus(_in_ UBYTE adapter_id, _in_ ULONG request_handle, _in_ ULONG pairing_status)
{
    if ( 0 != f_BluetoothPairingStatusCallBkMethod)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, f_BluetoothPairingStatusCallBkMethod, f_BluetoothPairingStatusCallBkObj,
                    0, 3, (jint)adapter_id, (jint)request_handle, (jint)pairing_status);
    }
}

/* callback function for Bluetooth Pairing confirmation request */
static void NotifyJava_BluetoothPairingConfirmationRequest(_in_ UBYTE adapter_id, _in_ ULONG request_handle, _in_ UBYTE *remote_address, _in_ ULONG pairing_request, _in_ ULONG passkey, _in_ UBYTE *pincode)
{
    jstring jRemoteAddressString = 0;
    jstring jPincodeString = 0;

    if ( 0 != f_BluetoothPairingConfirmationRequestCallBkMethod)
    {
        jRemoteAddressString = JavaStringFromCByteArray(gEnv, remote_address);

        if(pairing_request == BTM_PAIRING_REQUEST_DISPLAY_PINCODE)
        {
            jPincodeString = JavaStringFromCByteArray(gEnv, pincode);
        }
        CALL_VOID_METHOD_NPARAMS(gEnv, f_BluetoothPairingConfirmationRequestCallBkMethod, f_BluetoothPairingConfirmationRequestCallBkObj,
                    0, 6, (jint)adapter_id, (jint)request_handle, jRemoteAddressString, (jint)pairing_request, (jint)passkey, jPincodeString);
    }
}



static STATUS SerializeBluetoothScannedDevice(_in_ NatEnv *env, _in_ BLUETOOTH_SCANNED_DEVICE *bluetooth_scanned_device, _in_out_ jobject jBluetoothScannedDeviceObject)
{
    STATUS status = ERROR;
    JNI_BLUETOOTH_SCANNED_DEVICE_OBJREF jni_bluetooth_scanned_device = NULLVAL;
    jstring jAddressTempString = 0;
    jstring jFriendlyNameTempString = 0;
    jstring jIconTempString = 0;
    jstring jNameTempString = 0;

    if ((NULL != env) && (jBluetoothScannedDeviceObject != 0) && (NULL != bluetooth_scanned_device))
    {
        jni_bluetooth_scanned_device = (JNI_BLUETOOTH_SCANNED_DEVICE_OBJREF)NAT_GET_OBJREF(env, jBluetoothScannedDeviceObject);
        if (NULLVAL != jni_bluetooth_scanned_device)
        {
            NAT_SET_INT(env, jni_bluetooth_scanned_device, isBroadcaster, bluetooth_scanned_device->broadcaster);
            NAT_SET_INT(env, jni_bluetooth_scanned_device, isLegacyPairingSupported, bluetooth_scanned_device->legacy_pairing_supported);
            NAT_SET_INT(env, jni_bluetooth_scanned_device, isPaired, bluetooth_scanned_device->paired);
            NAT_SET_INT(env, jni_bluetooth_scanned_device, numServices, bluetooth_scanned_device->num_services);
            NAT_SET_INT(env, jni_bluetooth_scanned_device, deviceClass, bluetooth_scanned_device->device_class);
            NAT_SET_INT(env, jni_bluetooth_scanned_device, rssi, bluetooth_scanned_device->rssi);

            jAddressTempString = JavaStringFromCByteArray(env, (UBYTE*) bluetooth_scanned_device->address);
            jFriendlyNameTempString = JavaStringFromCByteArray(env, (UBYTE*) bluetooth_scanned_device->friendly_name);
            jIconTempString = JavaStringFromCByteArray(env, (UBYTE*) bluetooth_scanned_device->icon);
            jNameTempString = JavaStringFromCByteArray(env, (UBYTE*) bluetooth_scanned_device->name);
            jni_bluetooth_scanned_device = (JNI_BLUETOOTH_SCANNED_DEVICE_OBJREF)NAT_GET_OBJREF(env, jBluetoothScannedDeviceObject);

            if (NULLVAL != jni_bluetooth_scanned_device)
            {
                NAT_SET_OBJECT(env, jni_bluetooth_scanned_device, address, "Ljava/lang/String;", jAddressTempString);
                NAT_SET_OBJECT(env, jni_bluetooth_scanned_device, friendlyName, "Ljava/lang/String;", jFriendlyNameTempString);
                NAT_SET_OBJECT(env, jni_bluetooth_scanned_device, icon, "Ljava/lang/String;", jIconTempString);
                NAT_SET_OBJECT(env, jni_bluetooth_scanned_device, name, "Ljava/lang/String;", jNameTempString);

                status = OK;
            }
        }
    }
    return status;
}

static STATUS DeSerializeBluetoothScannedDevice(_in_ NatEnv *env, _in_ jobject jBluetoothScannedDeviceObject, _out_ BLUETOOTH_SCANNED_DEVICE *bluetooth_scanned_device)
{
    STATUS status = ERROR;
    USHORT length = 0;
    JNI_BLUETOOTH_SCANNED_DEVICE_OBJREF jni_bluetooth_scanned_device = NULLVAL;

    if ((0 != jBluetoothScannedDeviceObject) && (NULL != bluetooth_scanned_device))
    {
        jni_bluetooth_scanned_device = (JNI_BLUETOOTH_SCANNED_DEVICE_OBJREF)NAT_GET_OBJREF(env, jBluetoothScannedDeviceObject);
        if (NULLVAL != jni_bluetooth_scanned_device)
        {
            bluetooth_scanned_device->broadcaster = (UBYTE)NAT_GET_INT(env, jni_bluetooth_scanned_device, isBroadcaster);
            bluetooth_scanned_device->legacy_pairing_supported = (UBYTE)NAT_GET_INT(env, jni_bluetooth_scanned_device, isLegacyPairingSupported);
            bluetooth_scanned_device->paired = (UBYTE)NAT_GET_INT(env, jni_bluetooth_scanned_device, isPaired);
            bluetooth_scanned_device->num_services = (USHORT)NAT_GET_INT(env, jni_bluetooth_scanned_device, numServices);
            bluetooth_scanned_device->device_class = (USHORT)NAT_GET_INT(env, jni_bluetooth_scanned_device, deviceClass);
            bluetooth_scanned_device->rssi = (USHORT)NAT_GET_INT(env, jni_bluetooth_scanned_device, rssi);
            JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_bluetooth_scanned_device, address, "Ljava/lang/String;"), bluetooth_scanned_device->address, BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH);
            JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_bluetooth_scanned_device, friendlyName, "Ljava/lang/String;"), bluetooth_scanned_device->friendly_name, BLUETOOTH_DEVICE_NAME_MAX_LENGTH);
            JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_bluetooth_scanned_device, icon, "Ljava/lang/String;"), bluetooth_scanned_device->icon, BLUETOOTH_DEVICE_ICON_MAX_LENGTH);
            JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_bluetooth_scanned_device, name, "Ljava/lang/String;"), bluetooth_scanned_device->name, BLUETOOTH_DEVICE_NAME_MAX_LENGTH);
            status = OK;
        }
    }
    return status;
}

static STATUS SerializeBluetoothRemoteDevice(_in_ NatEnv *env, _in_ BLUETOOTH_REMOTE_DEVICE *bluetooth_remote_device, _in_out_ jobject jBluetoothRemoteDeviceObject)
{
    STATUS status = ERROR;
    JNI_BLUETOOTH_REMOTE_DEVICE_OBJREF jni_bluetooth_remote_device = NULLVAL;
    jstring jAddressTempString = 0;

    if ((NULL != env) && (jBluetoothRemoteDeviceObject != 0) && (NULL != bluetooth_remote_device))
    {
        jni_bluetooth_remote_device = (JNI_BLUETOOTH_REMOTE_DEVICE_OBJREF)NAT_GET_OBJREF(env, jBluetoothRemoteDeviceObject);
        if (NULLVAL != jni_bluetooth_remote_device)
        {
            NAT_SET_OBJECT(env, jni_bluetooth_remote_device, address, "Ljava/lang/String;", jAddressTempString);
            status = OK;
        }
    }
    return status;
}

static STATUS SerializeBluetoothRemoteDeviceInfo(_in_ NatEnv *env, _in_ BLUETOOTH_REMOTE_DEVICE_INFO *bluetooth_remote_device_info, _in_out_ jobject jBluetoothRemoteDeviceInfoObject)
{
    STATUS status = ERROR;
    JNI_BLUETOOTH_REMOTE_DEVICE_INFO_OBJREF jni_bluetooth_remote_device_info = NULLVAL;
    jstring jAddressTempString = 0;
    jstring jFriendlyNameTempString = 0;
    jstring jIconTempString = 0;
    jstring jNameTempString = 0;

    if ((NULL != env) && (jBluetoothRemoteDeviceInfoObject != 0) && (NULL != bluetooth_remote_device_info))
    {
        jni_bluetooth_remote_device_info = (JNI_BLUETOOTH_REMOTE_DEVICE_INFO_OBJREF)NAT_GET_OBJREF(env, jBluetoothRemoteDeviceInfoObject);
        if (NULLVAL != jni_bluetooth_remote_device_info)
        {
            NAT_SET_INT(env, jni_bluetooth_remote_device_info, isBlocked, bluetooth_remote_device_info->blocked);
            NAT_SET_INT(env, jni_bluetooth_remote_device_info, isConnected, bluetooth_remote_device_info->connected);
            NAT_SET_INT(env, jni_bluetooth_remote_device_info, isLegacyPairingSupported, bluetooth_remote_device_info->legacy_pairing_supported);
            NAT_SET_INT(env, jni_bluetooth_remote_device_info, isTrusted, bluetooth_remote_device_info->trusted);
            NAT_SET_INT(env, jni_bluetooth_remote_device_info, isPaired, bluetooth_remote_device_info->paired);
            NAT_SET_INT(env, jni_bluetooth_remote_device_info, deviceClass, bluetooth_remote_device_info->device_class);
            NAT_SET_INT(env, jni_bluetooth_remote_device_info, productId, bluetooth_remote_device_info->product_id);
            NAT_SET_INT(env, jni_bluetooth_remote_device_info, vendorId, bluetooth_remote_device_info->vendor_id);
            NAT_SET_INT(env, jni_bluetooth_remote_device_info, vendorSource, bluetooth_remote_device_info->vendor_source);
            NAT_SET_INT(env, jni_bluetooth_remote_device_info, version, bluetooth_remote_device_info->version);

            jAddressTempString = JavaStringFromCByteArray(env, (UBYTE*) bluetooth_remote_device_info->address);
            jFriendlyNameTempString = JavaStringFromCByteArray(env, (UBYTE*) bluetooth_remote_device_info->friendly_name);
            jIconTempString = JavaStringFromCByteArray(env, (UBYTE*) bluetooth_remote_device_info->icon);
            jNameTempString = JavaStringFromCByteArray(env, (UBYTE*) bluetooth_remote_device_info->name);
            jni_bluetooth_remote_device_info = (JNI_BLUETOOTH_REMOTE_DEVICE_INFO_OBJREF)NAT_GET_OBJREF(env, jBluetoothRemoteDeviceInfoObject);

            if (NULLVAL != jni_bluetooth_remote_device_info)
            {
                NAT_SET_OBJECT(env, jni_bluetooth_remote_device_info, address, "Ljava/lang/String;", jAddressTempString);
                NAT_SET_OBJECT(env, jni_bluetooth_remote_device_info, friendlyName, "Ljava/lang/String;", jFriendlyNameTempString);
                NAT_SET_OBJECT(env, jni_bluetooth_remote_device_info, icon, "Ljava/lang/String;", jIconTempString);
                NAT_SET_OBJECT(env, jni_bluetooth_remote_device_info, name, "Ljava/lang/String;", jNameTempString);

                status = OK;
            }
        }
    }
    return status;
}

static STATUS DeSerializeBluetoothRemoteDevice(_in_ NatEnv *env, _in_ jobject jBluetoothRemoteDeviceObject, _out_ BLUETOOTH_REMOTE_DEVICE *bluetooth_remote_device)
{
    STATUS status = ERROR;
    USHORT length = 0;
    JNI_BLUETOOTH_REMOTE_DEVICE_OBJREF jni_bluetooth_remote_device = NULLVAL;

    if ((0 != jBluetoothRemoteDeviceObject) && (NULL != bluetooth_remote_device))
    {
        jni_bluetooth_remote_device = (JNI_BLUETOOTH_REMOTE_DEVICE_OBJREF)NAT_GET_OBJREF(env, jBluetoothRemoteDeviceObject);
        if (NULLVAL != jni_bluetooth_remote_device)
        {
            JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_bluetooth_remote_device, address, "Ljava/lang/String;"), bluetooth_remote_device->address, BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH);
            status = OK;
        }
    }
    return status;
}

static STATUS DeSerializeBluetoothRemoteDeviceInfo(_in_ NatEnv *env, _in_ jobject jBluetoothRemoteDeviceInfoObject, _out_ BLUETOOTH_REMOTE_DEVICE_INFO *bluetooth_remote_device_info)
{
    STATUS status = ERROR;
    USHORT length = 0;
    JNI_BLUETOOTH_REMOTE_DEVICE_INFO_OBJREF jni_bluetooth_remote_device_info = NULLVAL;

    if ((0 != jBluetoothRemoteDeviceInfoObject) && (NULL != bluetooth_remote_device_info))
    {
        jni_bluetooth_remote_device_info = (JNI_BLUETOOTH_REMOTE_DEVICE_INFO_OBJREF)NAT_GET_OBJREF(env, jBluetoothRemoteDeviceInfoObject);
        if (NULLVAL != jni_bluetooth_remote_device_info)
        {
            bluetooth_remote_device_info->blocked = (UBYTE)NAT_GET_INT(env, jni_bluetooth_remote_device_info, isBlocked);
            bluetooth_remote_device_info->connected = (UBYTE)NAT_GET_INT(env, jni_bluetooth_remote_device_info, isConnected);
            bluetooth_remote_device_info->legacy_pairing_supported = (UBYTE)NAT_GET_INT(env, jni_bluetooth_remote_device_info, isLegacyPairingSupported);
            bluetooth_remote_device_info->trusted = (UBYTE)NAT_GET_INT(env, jni_bluetooth_remote_device_info, isTrusted);
            bluetooth_remote_device_info->paired = (UBYTE)NAT_GET_INT(env, jni_bluetooth_remote_device_info, isPaired);
            bluetooth_remote_device_info->device_class = (USHORT)NAT_GET_INT(env, jni_bluetooth_remote_device_info, deviceClass);
            bluetooth_remote_device_info->product_id = (USHORT)NAT_GET_INT(env, jni_bluetooth_remote_device_info, productId);
            bluetooth_remote_device_info->vendor_id = (USHORT)NAT_GET_INT(env, jni_bluetooth_remote_device_info, vendorId);
            bluetooth_remote_device_info->vendor_source = (USHORT)NAT_GET_INT(env, jni_bluetooth_remote_device_info, vendorSource);
            bluetooth_remote_device_info->version = (USHORT)NAT_GET_INT(env, jni_bluetooth_remote_device_info, version);
            JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_bluetooth_remote_device_info, address, "Ljava/lang/String;"), bluetooth_remote_device_info->address, BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH);
            JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_bluetooth_remote_device_info, friendlyName, "Ljava/lang/String;"), bluetooth_remote_device_info->friendly_name, BLUETOOTH_DEVICE_NAME_MAX_LENGTH);
            JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_bluetooth_remote_device_info, icon, "Ljava/lang/String;"), bluetooth_remote_device_info->icon, BLUETOOTH_DEVICE_ICON_MAX_LENGTH);
            JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_bluetooth_remote_device_info, name, "Ljava/lang/String;"), bluetooth_remote_device_info->name, BLUETOOTH_DEVICE_NAME_MAX_LENGTH);
            status = OK;
        }
    }
    return status;
}

static STATUS SerializeAdapterServices(_in_ NatEnv *env, _in_ USHORT bluetooth_adapter_id, _in_out_ jobject jAdapterServicesObject)
{
    STATUS status = ERROR;
    JNI_ADAPTER_SERVICES_OBJREF jni_adapter_services = NULLVAL;

    if ((NULL != env) && (jAdapterServicesObject != 0))
    {
        jni_adapter_services = (JNI_ADAPTER_SERVICES_OBJREF)NAT_GET_OBJREF(env, jAdapterServicesObject);
        if (NULLVAL != jni_adapter_services)
        {
            /*fill adapter services information*/
            NAT_SET_INT(env, jni_adapter_services, id, (jint)bluetooth_adapter_id);
            status = OK;
        }
    }
    return status;
}

static STATUS SerializeAdapterStates(_in_ NatEnv *env, _in_ USHORT bluetooth_adapter_id, _in_ ADAPTER_STATES *adapter_states, _in_out_ jobject jAdapterStatesObject)
{
    STATUS status = ERROR;
    JNI_ADAPTER_STATES_OBJREF jni_adapter_states = NULLVAL;

    if ((NULL != env) && (jAdapterStatesObject != 0) && (NULL != adapter_states))
    {
        jni_adapter_states = (JNI_ADAPTER_STATES_OBJREF)NAT_GET_OBJREF(env, jAdapterStatesObject);
        if (NULLVAL != jni_adapter_states)
        {
            /*fill adapter states information*/
            NAT_SET_INT(env, jni_adapter_states, isDiscoverable, adapter_states->discoverable);
            NAT_SET_INT(env, jni_adapter_states, isDiscovering, adapter_states->discovering);
            NAT_SET_INT(env, jni_adapter_states, isPairable, adapter_states->pairable);
            NAT_SET_INT(env, jni_adapter_states, isPoweredOn, adapter_states->poweredOn);
            NAT_SET_INT(env, jni_adapter_states, id, (jint)bluetooth_adapter_id);
            NAT_SET_INT(env, jni_adapter_states, discoverableTimeout, adapter_states->discoverable_timeout);
            NAT_SET_INT(env, jni_adapter_states, pairableTimeout, adapter_states->pairable_timeout);
            status = OK;
        }
    }
    return status;
}

static STATUS SerializeBluetoothAdapterInfo(_in_ NatEnv *env, _in_ jint jBluetoothAdapterId, _in_ BLUETOOTH_ADAPTER_INFO *bluetooth_adapter_info, _in_out_ jobject jBluetoothAdapterObject)
{
    STATUS status = ERROR;
    JNI_BLUETOOTH_ADAPTER_OBJREF jni_bluetooth_adapter = NULLVAL;
    jobject jBluetoothAdapterServicesObject = 0;
    jobject jBluetoothAdapterStatesObject = 0;
    jstring jAddressTempString = 0;
    jstring jFriendlyNameTempString = 0;
    jobject tempObj = 0;

    if ((NULL != env) && (jBluetoothAdapterObject != 0) && (NULL != bluetooth_adapter_info))
    {
        jni_bluetooth_adapter = (JNI_BLUETOOTH_ADAPTER_OBJREF)NAT_GET_OBJREF(env, jBluetoothAdapterObject);
        if (NULLVAL != jni_bluetooth_adapter)
        {
            NAT_SET_INT(env, jni_bluetooth_adapter, id, jBluetoothAdapterId);
            NAT_SET_INT(env, jni_bluetooth_adapter, deviceClass, bluetooth_adapter_info->device_class);
            jAddressTempString = JavaStringFromCByteArray(env, (UBYTE*) bluetooth_adapter_info->address);
            jFriendlyNameTempString = JavaStringFromCByteArray(env, (UBYTE*) bluetooth_adapter_info->friendly_name);

            jni_bluetooth_adapter = (JNI_BLUETOOTH_ADAPTER_OBJREF)NAT_GET_OBJREF(env, jBluetoothAdapterObject);
            if (NULLVAL != jni_bluetooth_adapter)
            {
                NAT_SET_OBJECT(env, jni_bluetooth_adapter, address, "Ljava/lang/String", jAddressTempString);
                NAT_SET_OBJECT(env, jni_bluetooth_adapter, friendlyName, "Ljava/lang/String", jFriendlyNameTempString);

                jni_bluetooth_adapter = (JNI_BLUETOOTH_ADAPTER_OBJREF)NAT_GET_OBJREF(env, jBluetoothAdapterObject);
                if (NULLVAL != jni_bluetooth_adapter)
                {
                    jBluetoothAdapterServicesObject = NAT_GET_OBJECT(env, jni_bluetooth_adapter, adapterServices, "Lcom/nds/core/bluetooth/AdapterServicesImpl;");
                    if (jBluetoothAdapterServicesObject != 0)
                    {
                        status = SerializeAdapterServices(env, (USHORT)jBluetoothAdapterId, jBluetoothAdapterServicesObject);
                        if (OK != status)
                        {
                            NAT_SET_OBJECT(env, jni_bluetooth_adapter, adapterServices, "Lcom/nds/core/bluetooth/AdapterServicesImpl;", (jobject)0);
                        }
                    }
                }

                jni_bluetooth_adapter = (JNI_BLUETOOTH_ADAPTER_OBJREF)NAT_GET_OBJREF(env, jBluetoothAdapterObject);

                if (NULLVAL != jni_bluetooth_adapter)
                {
                    jBluetoothAdapterStatesObject = NAT_GET_OBJECT(env, jni_bluetooth_adapter, adapterStates, "Lcom/nds/core/bluetooth/AdapterStatesImpl;");
                    if (jBluetoothAdapterStatesObject != 0)
                    {
                        status = SerializeAdapterStates(env, (USHORT)jBluetoothAdapterId, &bluetooth_adapter_info->adapter_states, jBluetoothAdapterStatesObject);
                        if (OK != status)
                        {
                            NAT_SET_OBJECT(env, jni_bluetooth_adapter, adapterStates, "Lcom/nds/core/bluetooth/AdapterStatesImpl;", (jobject)0);
                        }
                    }
                }
            }
        }
    }
    return status;
}

NATEXPORT void NATCALL NATBLUETOOTH_natSetBluetoothPairingStatusCallback(_in_ NatEnv *env ,_in_ jclass thisClass,
            jobject jBluetoothStatusListener)
{
    NAT_CLASSREF clsp;
    int meth_index = 0;

    if ((env == NULL) || (0 == jBluetoothStatusListener))
    {
        ENGAPIBluetoothRegisterPairingStatusHandler(NULL);
        if (f_BluetoothPairingStatusCallBkObj)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_BluetoothPairingStatusCallBkObj);
            f_BluetoothPairingStatusCallBkObj  = 0;
        }
        f_BluetoothPairingStatusCallBkMethod = NULLVAL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jBluetoothStatusListener);
        if (clsp != NULLVAL)
        {
            f_BluetoothPairingStatusCallBkObj = jBluetoothStatusListener;

#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            f_BluetoothPairingStatusCallBkMethod = NAT_GET_METHOD(env, clsp, meth_index, "notifyBluetoothPairingStatus", "(III)V");
            if (f_BluetoothPairingStatusCallBkObj != (jobject)0)
            {
                f_BluetoothPairingStatusCallBkObj= NAT_SET_PERSIST_OBJECT(env, f_BluetoothPairingStatusCallBkObj);
            }
            gEnv = env;
            ENGAPIBluetoothRegisterPairingStatusHandler(NotifyJava_BluetoothPairingStatus);
        }
    }
}


NATEXPORT void NATCALL NATBLUETOOTH_natSetBluetoothPairingConfirmationRequestCallback(_in_ NatEnv *env ,_in_ jclass thisClass,
            jobject jBluetoothStatusListener)
{
    NAT_CLASSREF clsp;
    int meth_index = 0;

    if ((env == NULL) || (0 == jBluetoothStatusListener))
    {
        ENGAPIBluetoothRegisterPairingConfirmationRequestHandler(NULL);
        if (f_BluetoothPairingConfirmationRequestCallBkObj)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_BluetoothPairingConfirmationRequestCallBkObj);
            f_BluetoothPairingConfirmationRequestCallBkObj  = 0;
        }
        f_BluetoothPairingConfirmationRequestCallBkMethod = NULLVAL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jBluetoothStatusListener);
        if (clsp != NULLVAL)
        {
            f_BluetoothPairingConfirmationRequestCallBkObj = jBluetoothStatusListener;

#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            f_BluetoothPairingConfirmationRequestCallBkMethod = NAT_GET_METHOD(env, clsp, meth_index, "notifyBluetoothPairingConfirmationRequest", "(ISIIIS)V");
            if (f_BluetoothPairingConfirmationRequestCallBkObj != (jobject)0)
            {
                f_BluetoothPairingConfirmationRequestCallBkObj= NAT_SET_PERSIST_OBJECT(env, f_BluetoothPairingConfirmationRequestCallBkObj);
            }
            gEnv = env;
            ENGAPIBluetoothRegisterPairingConfirmationRequestHandler(NotifyJava_BluetoothPairingConfirmationRequest);
        }
    }
}



/* Start Bluetooth Adapter */
NATEXPORT jint NATCALL NATBLUETOOTH_natStartBluetoothAdapter(
    NatEnv *env, jclass thisClass, jint jBluetoothAdapterId)
{
    jint jRet = JNI_ERROR;

    if (OK == ENGAPIBluetoothStartBluetoothAdapter(jBluetoothAdapterId))
    {
        jRet = JNI_OK;
    }

    return jRet;
}

/* Get Bluetooth Adapter Info */
NATEXPORT jint NATCALL NATBLUETOOTH_natGetBluetoothAdapterInfo(
    NatEnv *env, jclass thisClass, jint jBluetoothAdapterId, jobject jBluetoothAdapterObject)
{
    jint jRet = JNI_ERROR;
    BLUETOOTH_ADAPTER_INFO bluetooth_adapter_info = {{ 0 }};

    if (jBluetoothAdapterObject != 0)
    {
        if (OK == ENGAPIBluetoothGetBluetoothAdapterInfo(jBluetoothAdapterId, &bluetooth_adapter_info))
        {
            if ( OK == SerializeBluetoothAdapterInfo(env, jBluetoothAdapterId, &bluetooth_adapter_info, jBluetoothAdapterObject))
            {
                jRet = JNI_OK;
            }
        }
    }
    return jRet;
}

/* Set Bluetooth Adapter Info */
NATEXPORT jint NATCALL NATBLUETOOTH_natSetBluetoothAdapterInfo(
    NatEnv *env, jclass thisClass, jint jBluetoothAdapterId, jint jAdapterProperty, jobject jAdapterPropertyDataObject)
{
    jint jRet = JNI_ERROR;
    STATUS status = NOT_OK;
    ADAPTER_PROPERTY_VAL adapter_property_val = { 0 };
    JNI_INTEGER *jni_int_param = NULL;
    NAT_BOOLEAN_OBJREF jni_bool_param = NULLVAL;
    JNI_STRING_RESOURCE_OBJREF jni_string_resource        =   NULLVAL;
    jstring jtempString                = 0;
    UBYTE address[BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH];
    UBYTE friendly_name[BLUETOOTH_DEVICE_NAME_MAX_LENGTH];
    USHORT int_param = 0;
    uint32_t bool_param = 0;

    if (jAdapterPropertyDataObject != 0)
    {
        switch (jAdapterProperty)
        {
        case ADAPTER_PROPERTY_FRIENDLY_NAME:
            JavaStringToDVBCUBYTEArray(env, jAdapterPropertyDataObject, friendly_name, BLUETOOTH_DEVICE_NAME_MAX_LENGTH, CHARSET_ANSI);
            adapter_property_val.val_str = friendly_name;
            status = OK;
            break;
        case ADAPTER_PROPERTY_PAIRABLE_TIMEOUT:
        case ADAPTER_PROPERTY_DISCOVERABLE_TIMEOUT:
            jni_int_param = (JNI_INTEGER *)NAT_GET_OBJREF(env, jAdapterPropertyDataObject);
            if (jni_int_param != NULL)
            {
                int_param = NAT_GET_INT(env, jni_int_param, jValue);
                adapter_property_val.val_word = int_param;
                status = OK;
            }
            break;
        case ADAPTER_PROPERTY_POWERED:
        case ADAPTER_PROPERTY_DISCOVERABLE:
        case ADAPTER_PROPERTY_PAIRABLE:
            jni_bool_param = (NAT_BOOLEAN_OBJREF)NAT_GET_OBJREF(env, jAdapterPropertyDataObject);
            if (jni_bool_param != NULLVAL)
            {
                bool_param = NAT_GET_INT(env, jni_bool_param, value);
                adapter_property_val.val_bool = bool_param;
                status = OK;
            }
            break;
        default:
            status = NOT_OK;
            break;
        }
        if ((OK == status) && (OK == ENGAPIBluetoothSetBluetoothAdapterInfo(jBluetoothAdapterId, jAdapterProperty, &adapter_property_val)))
        {
            jRet = JNI_OK;
        }
    }
    return jRet;
}

/* Start Bluetooth Scanning of Adapter */
NATEXPORT jint NATCALL NATBLUETOOTH_natStartBluetoothScan(
    NatEnv *env, jclass thisClass, jint jBluetoothAdapterId)
{
    jint jRet = JNI_ERROR;

    if (OK == ENGAPIBluetoothStartScan(jBluetoothAdapterId))
    {
        jRet = JNI_OK;
    }

    return jRet;
}

/* Stop Bluetooth Scanning of Adapter */
NATEXPORT jint NATCALL NATBLUETOOTH_natStopBluetoothScan(
    NatEnv *env, jclass thisClass, jint jBluetoothAdapterId)
{
    jint jRet = JNI_ERROR;

    if (OK == ENGAPIBluetoothStopScan(jBluetoothAdapterId))
    {
        jRet = JNI_OK;
    }

    return jRet;
}

/* Stop Bluetooth Scanning of Adapter */
NATEXPORT jint NATCALL NATBLUETOOTH_natCancelBluetoothScan(
    NatEnv *env, jclass thisClass, jint jBluetoothAdapterId)
{
    jint jRet = JNI_ERROR;

    if (OK == ENGAPIBluetoothCancelScan(jBluetoothAdapterId))
    {
        jRet = JNI_OK;
    }

    return jRet;
}

/* Get Num of Bluetooth Scanned Devices */
NATEXPORT jint NATCALL NATBLUETOOTH_natGetNumOfScannedDevices(
    NatEnv *env, jclass thisClass, jint jBluetoothAdapterId)
{
    USHORT count_devices = 0;

    if (OK != ENGAPIBluetoothGetNumOfScannedDevices(jBluetoothAdapterId, &count_devices))
    {
        count_devices = 0;
    }

    return (jint)count_devices;
}

/* Get Bluetooth Scanned Device Info */
NATEXPORT jint NATCALL NATBLUETOOTH_natGetScannedDeviceInfo(
    NatEnv *env, jclass thisClass, jint jBluetoothAdapterId, jint jIdx, jobject jScannedDevInfo)
{
    BLUETOOTH_SCANNED_DEVICE scanned_dev_info = {0};
    jint jRet = JNI_OK;

    if ((NULL != env) && (jScannedDevInfo != 0))
    {
        if (OK != ENGAPIBluetoothGetScannedDeviceInfo(jBluetoothAdapterId, jIdx, &scanned_dev_info))
        {
            jScannedDevInfo = (jobject)0;
            jRet = JNI_ERROR;
        }
        else
        {
            if(OK != SerializeBluetoothScannedDevice(env, &scanned_dev_info, jScannedDevInfo))
            {
                jScannedDevInfo = (jobject)0;
                jRet = JNI_ERROR;
            }
        }
    }

    return jRet;
}

/* Get Bluetooth Scanned Device Info List */
NATEXPORT jint NATCALL NATBLUETOOTH_natGetScannedDeviceInfoList(_in_ NatEnv *env, _in_ jclass thisClass, jint jBluetoothAdapterId, _out_ jobjectArray jScannedDevInfoArray, _in_ jint startIndex, _in_ jint jSize)
{
    jint jRet = JNI_ERROR;
    USHORT list_index = 0;
    BLUETOOTH_SCANNED_DEVICE scanned_dev_info = {0};
    jobject jScannedDevInfo = 0;

    if (jScannedDevInfoArray != 0)
    {
        if (jSize > 0)
        {
            for (list_index = 0; list_index < (USHORT)jSize; list_index++)
            {
                jScannedDevInfo = NAT_GET_OBJECTARRAY_ELEMENT(env, jScannedDevInfoArray, list_index);
                if (OK != ENGAPIBluetoothGetScannedDeviceInfo(jBluetoothAdapterId, list_index, &scanned_dev_info))
                {
                    jScannedDevInfo = (jobject)0;
                    jRet = JNI_ERROR;
                    break;
                }
                else
                {
                    if(OK != SerializeBluetoothScannedDevice(env, &scanned_dev_info, jScannedDevInfo))
                    {
                        jScannedDevInfo = (jobject)0;
                        jRet = JNI_ERROR;
                        break;
                    }
                    else
                    {
                        jRet = JNI_OK;
                    }
                }
            }
        }
    }
    return jRet;
}

/* Stop Bluetooth Adapter */
NATEXPORT jint NATCALL NATBLUETOOTH_natStopBluetoothAdapter(
    NatEnv *env, jclass thisClass, jint jBluetoothAdapterId)
{
    jint jRet = JNI_ERROR;

    if (OK == ENGAPIBluetoothStopBluetoothAdapter(jBluetoothAdapterId))
    {
        jRet = JNI_OK;
    }

    return jRet;
}

/* Start Bluetooth Pairing of Remote Devices */
NATEXPORT jint NATCALL NATBLUETOOTH_natPairRemoteDevice(
    NatEnv *env, jclass thisClass, jint jBluetoothAdapterId, jstring jRemoteDevAddr)
{
    BLUETOOTH_REMOTE_DEVICE remote_dev = {0};
    jint jRet = JNI_ERROR;

    JavaStringToCUBYTEArray(env, jRemoteDevAddr, remote_dev.address, BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH);

    if (OK == ENGAPIBluetoothPairRemoteDevice(jBluetoothAdapterId, &remote_dev))
    {
        jRet = JNI_OK;
    }

    return jRet;
}

/* Cancel Bluetooth Pairing of Remote Devices */
NATEXPORT jint NATCALL NATBLUETOOTH_natCancelRemoteDevicePairing(
    NatEnv *env, jclass thisClass, jint jBluetoothAdapterId, jstring jRemoteDevAddr)
{
    BLUETOOTH_REMOTE_DEVICE remote_dev = {0};
    jint jRet = JNI_ERROR;

    JavaStringToCUBYTEArray(env, jRemoteDevAddr, remote_dev.address, BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH);

    if (OK == ENGAPIBluetoothCancelPairing(jBluetoothAdapterId, &remote_dev))
    {
        jRet = JNI_OK;
    }

    return jRet;
}

/* Remove Paired Bluetooth Remote Devices */
NATEXPORT jint NATCALL NATBLUETOOTH_natRemoveRemoteDevice(
    NatEnv *env, jclass thisClass, jint jBluetoothAdapterId, jstring jRemoteDevAddr)
{
    BLUETOOTH_REMOTE_DEVICE remote_dev = {0};
    jint jRet = JNI_ERROR;

    JavaStringToCUBYTEArray(env, jRemoteDevAddr, remote_dev.address, BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH);

    if (OK == ENGAPIBluetoothRemoveRemoteDevice(jBluetoothAdapterId, &remote_dev))
    {
        jRet = JNI_OK;
    }

    return jRet;
}

/* Set Remote Device Pin */
NATEXPORT jint NATCALL NATBLUETOOTH_natSetRemoteDevicePin(
    NatEnv *env, jclass thisClass, jint jBluetoothAdapterId, jstring jRemoteDevAddr, jstring jPin)
{
    BLUETOOTH_REMOTE_DEVICE remote_dev = {0};
    char pin[BLUETOOTH_MAX_PIN_LENGTH];
    jint jRet = JNI_ERROR;

    JavaStringToCUBYTEArray(env, jRemoteDevAddr, remote_dev.address, BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH);
    JavaStringToCUBYTEArray(env, jPin, pin, BLUETOOTH_MAX_PIN_LENGTH);

    if (OK == ENGAPIBluetoothSetPin(jBluetoothAdapterId, &remote_dev, pin))
    {
        jRet = JNI_OK;
    }

    return jRet;
}


/* Set Pairing pincode */
NATEXPORT jint NATCALL NATBLUETOOTH_natSetPairingPincode(
    NatEnv *env, jclass thisClass, jint jRequestHandle, jstring jPincode)
{
    char pincode[BLUETOOTH_MAX_PIN_LENGTH];
    jint jRet = JNI_ERROR;

    JavaStringToCUBYTEArray(env, jPincode, pincode, BLUETOOTH_MAX_PIN_LENGTH);

    if (OK == ENGAPIBluetoothSendPairingPincode(jRequestHandle, pincode))
    {
        jRet = JNI_OK;
    }

    return jRet;
}

/* Set Pairing passkey */
NATEXPORT jint NATCALL NATBLUETOOTH_natSetPairingPasskey(
    NatEnv *env, jclass thisClass, jint jRequestHandle, jint jPasskey)
{

    jint jRet = JNI_ERROR;

    if (OK == ENGAPIBluetoothSendPairingPasskey(jRequestHandle, jPasskey))
    {
        jRet = JNI_OK;
    }

    return jRet;
}


/* Set Pairing Response */
NATEXPORT jint NATCALL NATBLUETOOTH_natSetPairingResponse(
    NatEnv *env, jclass thisClass, jint jRequestHandle, jint jResponse)
{

    jint jRet = JNI_ERROR;

    if (OK == ENGAPIBluetoothSendPairingResponse(jRequestHandle, jResponse))
    {
        jRet = JNI_OK;
    }

    return jRet;
}


/* Get Num of Bluetooth Paired Devices */
NATEXPORT jint NATCALL NATBLUETOOTH_natGetNumOfPairedDevices(
    NatEnv *env, jclass thisClass, jint jBluetoothAdapterId)
{
    USHORT count_devices = 0;
    BLUETOOTH_REMOTE_DEVICE remote_dev[BLUETOOTH_ADAPTER_MAX_NUM_PAIRED_DEVICES];

    if (OK != ENGAPIBluetoothGetPairedDevices(jBluetoothAdapterId, &remote_dev, &count_devices))
    {
        count_devices = 0;
    }

    return (jint)count_devices;
}

/* Get Bluetooth Remote Device Info */
NATEXPORT jint NATCALL NATBLUETOOTH_natGetRemoteDeviceInfo(
    NatEnv *env, jclass thisClass, jint jBluetoothAdapterId, jstring jRemoteDevAddr, jobject jRemoteDevInfo)
{
    BLUETOOTH_REMOTE_DEVICE_INFO remote_dev_info = {0};
    BLUETOOTH_REMOTE_DEVICE remote_dev = {0};
    jint jRet = JNI_OK;

    if ((NULL != env) && (jRemoteDevInfo != 0))
    {
        JavaStringToCUBYTEArray(env, jRemoteDevAddr, remote_dev.address, BLUETOOTH_DEVICE_ADDRESS_MAX_LENGTH);
        if (OK != ENGAPIBluetoothGetRemoteDeviceInfo(jBluetoothAdapterId, &remote_dev, &remote_dev_info))
        {
            jRemoteDevInfo = (jobject)0;
            jRet = JNI_ERROR;
        }
        else
        {
            if(OK != SerializeBluetoothRemoteDeviceInfo(env, &remote_dev_info, jRemoteDevInfo))
            {
                jRemoteDevInfo = (jobject)0;
                jRet = JNI_ERROR;
            }
        }
    }

    return jRet;
}

/* Get Bluetooth Remote Device Info List */
NATEXPORT jint NATCALL NATBLUETOOTH_natGetRemoteDeviceInfoList(
    _in_ NatEnv *env, _in_ jclass thisClass, jint jBluetoothAdapterId, _out_ jobjectArray jRemoteDevInfoArray, _in_ jint startIndex, _in_ jint jSize)
{
    jint jRet = JNI_ERROR;
    USHORT list_index = 0;
    BLUETOOTH_REMOTE_DEVICE_INFO remote_dev_info = {0};
    BLUETOOTH_REMOTE_DEVICE remote_dev[jSize];
    jobject jRemoteDevInfo = 0;
    USHORT count_devices = 0;

    if (OK != ENGAPIBluetoothGetPairedDevices(jBluetoothAdapterId, &remote_dev, &jSize))
    {
        return jRet;
    }


    if (jRemoteDevInfoArray != 0)
    {
        if (jSize > 0)
        {
            for (list_index = 0; list_index < (USHORT)jSize; list_index++)
            {
                jRemoteDevInfo = NAT_GET_OBJECTARRAY_ELEMENT(env, jRemoteDevInfoArray, list_index);
                if (OK != ENGAPIBluetoothGetRemoteDeviceInfo(jBluetoothAdapterId, &remote_dev, &remote_dev_info))
                {
                    jRemoteDevInfo = (jobject)0;
                    jRet = JNI_ERROR;
                    break;
                }
                else
                {
                    if(OK != SerializeBluetoothRemoteDeviceInfo(env, &remote_dev_info, jRemoteDevInfo))
                    {
                        jRemoteDevInfo = (jobject)0;
                        jRet = JNI_ERROR;
                        break;
                    }
                    else
                    {
                        jRet = JNI_OK;
                    }
                }
            }
        }
    }
    return jRet;
}


