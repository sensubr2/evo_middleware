/******************************************************************************
*           Copyright (c) 2015       : Cisco                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in Cisco Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Native part of RF4CE                                *
*  File Name           :  natrf4ce.h                                             *
*  Author              :  Pooja S                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with RF4CE Device                 *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
#ifdef FEATURE_RF_RCU_SUPPORT

#ifndef _NAT_RF4CE_H_
#define _NAT_RF4CE_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

typedef struct _JNI_RF4CE_DEVICE
{
    jbyteArray address;
    jint deviceHandle;
    jint supportedProfile;
}JNI_RF4CE_DEVICE;

typedef struct _JNI_RF4CE_DEVICE_DIAGNOSTICS
{
    jintArray   supportedProfiles;
    jint        linkQuality;
    jint        srcNwAddress;
    jint        destNwAddress;
    jint        panID;
    jint        nodeCapabilities;
    jint        logicalChannel;
} JNI_RF4CE_DEVICE_DIAGNOSTICS;

typedef struct _JNI_RF4CE_NETWORK_INFO
{
    jbyteArray  address;
    jint        shortAddress;
    jint        panID;
} JNI_RF4CE_NETWORK_INFO;

typedef struct _JNI_RF4CE_AGILITY_INFO
{
    jobjectArray channels;
    jint         transmitThreshold;
} JNI_RF4CE_AGILITY_INFO;

typedef struct _JNI_RF4CE_CHANNEL_INFO
{
    jint channelNumber;
    jint transmitFailure;
} JNI_RF4CE_CHANNEL_INFO;


#ifndef FEATURE_STANDARD_JNI
typedef JNI_RF4CE_DEVICE* JNI_RF4CE_DEVICE_REF;
typedef JNI_RF4CE_DEVICE_DIAGNOSTICS* JNI_RF4CE_DEVICE_DIAGNOSTICS_REF;
typedef JNI_RF4CE_NETWORK_INFO* JNI_RF4CE_NETWORK_INFO_REF;
typedef JNI_RF4CE_AGILITY_INFO* JNI_RF4CE_AGILITY_INFO_REF;
typedef JNI_RF4CE_CHANNEL_INFO* JNI_RF4CE_CHANNEL_INFO_REF;
#else
typedef jobject JNI_RF4CE_DEVICE_REF;
typedef jobject JNI_RF4CE_DEVICE_DIAGNOSTICS_REF;
typedef jobject JNI_RF4CE_NETWORK_INFO_REF;
typedef jobject JNI_RF4CE_AGILITY_INFO_REF;
typedef jobject JNI_RF4CE_CHANNEL_INFO_REF;
#endif

/*Macros*/
#define MAX_RF4CE_CHANNELS (3)


#define NATRF4CE_natSetRF4CEDeviceStatusListener        \
        Java_com_nds_core_rf4ce_RF4CEDeviceManagerImpl_natSetRF4CEDeviceStatusListener

#define NATRF4CE_natGetRF4CEDevicePairingKeys           \
        Java_com_nds_core_rf4ce_RF4CEDeviceStatusEventImpl_natGetRF4CEDevicePairingKeys

#define NATRF4CE_natGetRF4CEDevicePairingStatus           \
        Java_com_nds_core_rf4ce_RF4CEDeviceStatusEventImpl_natGetRF4CEDevicePairingStatus

#define NATRF4CE_natGetRF4CEBatteryStatus           \
        Java_com_nds_core_rf4ce_RF4CEDeviceStatusEventImpl_natGetRF4CEBatteryStatus

#define NATRF4CE_natGetBatteryLevel           \
        Java_com_nds_core_rf4ce_RF4CEDeviceManagerImpl_natGetBatteryLevel

#define NATRF4CE_natStartScan                           \
        Java_com_nds_core_rf4ce_RF4CEDeviceManagerImpl_natStartScan

#define NATRF4CE_natSetRF4CEDevicePairingStatus           \
        Java_com_nds_core_rf4ce_RF4CEDeviceManagerImpl_natSetRF4CEDevicePairingStatus

#define NATRF4CE_natGetRF4CEDeviceUnPairingStatus           \
        Java_com_nds_core_rf4ce_RF4CEDeviceStatusEventImpl_natGetRF4CEDeviceUnPairingStatus

#define NATRF4CE_natGetNumPairedDevice           \
            Java_com_nds_core_rf4ce_RF4CEDeviceManagerImpl_natGetNumPairedDevice

#define NATRF4CE_natGetPairedDeviceList           \
            Java_com_nds_core_rf4ce_RF4CEDeviceManagerImpl_natGetPairedDeviceList

#define NATRF4CE_natUnPairDevice           \
            Java_com_nds_core_rf4ce_RF4CEDeviceManagerImpl_natUnPairDevice

#define NATRF4CE_natGetRF4CENetworkInfo     \
            Java_com_nds_core_rf4ce_RF4CENetworkInfo_natGetRF4CENetworkInfo

#define NATRF4CE_natGetRF4CEAgilityInfo     \
            Java_com_nds_core_rf4ce_RF4CEAgilityInfo_natGetRF4CEAgilityInfo

#define NATRF4CE_natGetRF4CEDeviceDiagnostics     \
            Java_com_nds_core_rf4ce_RF4CEDeviceImpl_natGetRF4CEDeviceDiagnostics
#define NATRF4CE_natResetNetwork     \
        Java_com_nds_core_rf4ce_RF4CEDeviceManagerImpl_natResetNetwork

#define NATRF4CE_natGetRF4CEResetStatus           \
        Java_com_nds_core_rf4ce_RF4CEDeviceStatusEventImpl_natGetRF4CEResetStatus

#endif /* _NAT_RF4CE_H_ */

#endif /* FEATURE_RF_RCU_SUPPORT */
