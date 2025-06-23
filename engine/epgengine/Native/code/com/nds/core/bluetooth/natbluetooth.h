/******************************************************************************
*           Copyright (c) 2011       : NDS -                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  EPGEngine                                           *
*  Task/Module Name    :  Native part of Bluetooth Module                     *
*  File Name           :  natbluetooth.h                                      *
*  Author              :  ritesh                                              *
*  Description         :  Native interface to deal with bluetooth feature     *
*                      :                                                      *
*******************************************************************************/
#ifndef _NAT_BLUETOOTH_H_
#define _NAT_BLUETOOTH_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/* Bluetooth Remote Device */
typedef struct jni_bluetooth_remote_device
{
    jstring address;
} JNI_BLUETOOTH_REMOTE_DEVICE;

/* Bluetooth Remote Device Info */
typedef struct jni_bluetooth_remote_device_info
{
    jstring address;
    jstring friendlyName;
    jstring icon;
    jstring name;
    jint deviceClass;
    jint productId;
    jint vendorId;
    jint vendorSource;
    jint version;
    jint isBlocked;
    jint isConnected;
    jint isLegacyPairingSupported;
    jint isTrusted;
    jint isPaired;
} JNI_BLUETOOTH_REMOTE_DEVICE_INFO;

/* Bluetooth Scanned Device */
typedef struct jni_bluetooth_scanned_device
{
    jstring address;
    jstring friendlyName;
    jstring icon;
    jstring name;
    jint numServices;
    jint deviceClass;
    jint rssi;
    jint isBroadcaster;
    jint isLegacyPairingSupported;
    jint isPaired;
} JNI_BLUETOOTH_SCANNED_DEVICE;

/* Adapter Services */
typedef struct jni_adapter_services
{
    jint id;
} JNI_ADAPTER_SERVICES;

/* Adapter States */
typedef struct jni_adapter_states
{
    jint id;
    jint discoverableTimeout;
    jint pairableTimeout;
    jint isDiscoverable;
    jint isDiscovering;
    jint isPairable;
    jint isPoweredOn;
} JNI_ADAPTER_STATES;

/* Bluetooth Adapter */
typedef struct jni_bluetooth_adapter
{
    jobject adapterServices;
    jobject adapterStates;
    jstring address;
    jstring friendlyName;
    jint id;
    jint deviceClass;
} JNI_BLUETOOTH_ADAPTER;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_BLUETOOTH_REMOTE_DEVICE* JNI_BLUETOOTH_REMOTE_DEVICE_OBJREF;
#else
typedef jobject JNI_BLUETOOTH_REMOTE_DEVICE_OBJREF;
#endif

#ifndef FEATURE_STANDARD_JNI
typedef JNI_BLUETOOTH_REMOTE_DEVICE_INFO* JNI_BLUETOOTH_REMOTE_DEVICE_INFO_OBJREF;
#else
typedef jobject JNI_BLUETOOTH_REMOTE_DEVICE_INFO_OBJREF;
#endif

#ifndef FEATURE_STANDARD_JNI
typedef JNI_BLUETOOTH_SCANNED_DEVICE* JNI_BLUETOOTH_SCANNED_DEVICE_OBJREF;
#else
typedef jobject JNI_BLUETOOTH_SCANNED_DEVICE_OBJREF;
#endif

#ifndef FEATURE_STANDARD_JNI
typedef JNI_ADAPTER_SERVICES* JNI_ADAPTER_SERVICES_OBJREF;
#else
typedef jobject JNI_ADAPTER_SERVICES_OBJREF;
#endif

#ifndef FEATURE_STANDARD_JNI
typedef JNI_ADAPTER_STATES* JNI_ADAPTER_STATES_OBJREF;
#else
typedef jobject JNI_ADAPTER_STATES_OBJREF;
#endif

#ifndef FEATURE_STANDARD_JNI
typedef JNI_BLUETOOTH_ADAPTER* JNI_BLUETOOTH_ADAPTER_OBJREF;
#else
typedef jobject JNI_BLUETOOTH_ADAPTER_OBJREF;
#endif


#define NATBLUETOOTH_natSetBluetoothPairingStatusCallback                   \
        Java_com_nds_core_bluetooth_BluetoothManagerImpl_natSetBluetoothPairingStatusCallback

#define NATBLUETOOTH_natSetBluetoothPairingConfirmationRequestCallback                   \
        Java_com_nds_core_bluetooth_BluetoothManagerImpl_natSetBluetoothPairingConfirmationRequestCallback

#define NATBLUETOOTH_natGetScannedDeviceInfoList                   \
        Java_com_nds_core_bluetooth_BluetoothScannedDevicesListImpl_natGetScannedDeviceInfoList

#define NATBLUETOOTH_natGetScannedDeviceInfo                   \
        Java_com_nds_core_bluetooth_BluetoothScannedDevicesListImpl_natGetScannedDeviceInfo

#define NATBLUETOOTH_natGetNumOfScannedDevices                   \
        Java_com_nds_core_bluetooth_BluetoothScannedDevicesListImpl_natGetNumOfScannedDevices

#define NATBLUETOOTH_natGetBluetoothAdapterInfo                  \
        Java_com_nds_core_bluetooth_BluetoothManagerImpl_natGetBluetoothAdapterInfo

#define NATBLUETOOTH_natSetBluetoothAdapterInfo                   \
        Java_com_nds_core_bluetooth_BluetoothManagerImpl_natSetBluetoothAdapterInfo

#define NATBLUETOOTH_natStopBluetoothAdapter                   \
        Java_com_nds_core_bluetooth_AdapterStatesImpl_natStopBluetoothAdapter

#define NATBLUETOOTH_natStartBluetoothAdapter                   \
        Java_com_nds_core_bluetooth_AdapterStatesImpl_natStartBluetoothAdapter

#define NATBLUETOOTH_natStopBluetoothScan                   \
        Java_com_nds_core_bluetooth_AdapterServicesImpl_natStopBluetoothScan

#define NATBLUETOOTH_natStartBluetoothScan                   \
        Java_com_nds_core_bluetooth_AdapterServicesImpl_natStartBluetoothScan

#define NATBLUETOOTH_natCancelBluetoothScan                   \
        Java_com_nds_core_bluetooth_AdapterServicesImpl_natCancelBluetoothScan

#define NATBLUETOOTH_natPairRemoteDevice                   \
        Java_com_nds_core_bluetooth_AdapterServicesImpl_natPairRemoteDevice

#define NATBLUETOOTH_natSetRemoteDevicePin                   \
        Java_com_nds_core_bluetooth_AdapterServicesImpl_natSetRemoteDevicePin

#define NATBLUETOOTH_natSetPairingPincode                   \
        Java_com_nds_core_bluetooth_AdapterServicesImpl_natSetPairingPincode

#define NATBLUETOOTH_natSetPairingPasskey                   \
        Java_com_nds_core_bluetooth_AdapterServicesImpl_natSetPairingPasskey

#define NATBLUETOOTH_natSetPairingResponse                   \
        Java_com_nds_core_bluetooth_AdapterServicesImpl_natSetPairingResponse

#define NATBLUETOOTH_natCancelRemoteDevicePairing                   \
        Java_com_nds_core_bluetooth_AdapterServicesImpl_natCancelRemoteDevicePairing

#define NATBLUETOOTH_natRemoveRemoteDevice                   \
        Java_com_nds_core_bluetooth_AdapterServicesImpl_natRemoveRemoteDevice

#define NATBLUETOOTH_natGetNumOfPairedDevices                   \
        Java_com_nds_core_bluetooth_BluetoothPairedRemoteDevicesListImpl_natGetNumOfPairedDevices

#define NATBLUETOOTH_natGetRemoteDeviceInfo                   \
        Java_com_nds_core_bluetooth_AdapterServicesImpl_natGetRemoteDeviceInfo

#define NATBLUETOOTH_natGetRemoteDeviceInfoList                   \
        Java_com_nds_core_bluetooth_BluetoothPairedRemoteDevicesListImpl_natGetRemoteDeviceInfoList

#endif    /* _NAT_BLUETOOTH_H_ */
