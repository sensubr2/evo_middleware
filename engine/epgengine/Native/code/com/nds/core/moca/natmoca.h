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
 *  Task/Module Name    :  Engine interface for MoCA
 *  File Name           :  natmoca.h
 *  Author              :  lshama
 *  Originated          :
 *
 *************************************************************************************/
#ifndef _NAT_MOCA_H_
#define _NAT_MOCA_H_

typedef struct _JNI_MOCA_SETTINGS
{
    jbyteArray mocaPassword;
    jint MoCASettingsMask;
    jint bridgeMode;
    jint encryptionMode;
}JNI_MOCA_SETTINGS;

typedef struct _JNI_MOCA_NETWORK_INFO
{
    jint version;
    jint ncNodeId;
    jint numberOfNodes;
}JNI_MOCA_NETWORK_INFO;

typedef struct _JNI_MOCA_INTERFACE_INFO
{
    jbyteArray guid;
    jbyteArray swVersion;
    jint nodeNC;
    jint chFreqMHz;
    jint encryptionMode;
    jint txPktCount;
    jint rxPktCount;
    jint errPktCount;
}JNI_MOCA_INTERFACE_INFO;

typedef struct _JNI_MOCA_DEVICE_INFO
{
    jbyteArray hwVersion;
    jbyteArray vendorId;
    jint lofFreqMHz;
    jint linkStatus;
    jint versionSupported;
}JNI_MOCA_DEVICE_INFO;


#ifndef FEATURE_STANDARD_JNI
    typedef JNI_MOCA_SETTINGS * JNI_MOCA_SETTINGS_OBJREF;
    typedef JNI_MOCA_NETWORK_INFO * JNI_MOCA_NETWORK_INFO_OBJREF;
    typedef JNI_MOCA_INTERFACE_INFO * JNI_MOCA_INTERFACE_INFO_OBJREF;
    typedef JNI_MOCA_DEVICE_INFO * JNI_MOCA_DEVICE_INFO_OBJREF;
#else
    typedef jobject JNI_MOCA_SETTINGS_OBJREF;
    typedef jobject JNI_MOCA_NETWORK_INFO_OBJREF;
    typedef jobject JNI_MOCA_INTERFACE_INFO_OBJREF;
    typedef jobject JNI_MOCA_DEVICE_INFO_OBJREF;
#endif


/* Native Methods of MoCA Settings package */

#define NATMOCA_natGetSettings        \
        Java_com_nds_core_epg_moca_MoCAManagerImpl_natGetSettings

#define NATMOCA_natSetSettings        \
        Java_com_nds_core_epg_moca_MoCAManagerImpl_natSetSettings

#define NATMOCA_natDisableNetwork          \
        Java_com_nds_core_epg_moca_MoCAManagerImpl_natDisableNetwork

#define NATMOCA_natActivateNetwork          \
        Java_com_nds_core_epg_moca_MoCAManagerImpl_natActivateNetwork

#define NATMOCA_natSetMoCADeviceStatusListener           \
        Java_com_nds_core_epg_moca_MoCAManagerImpl_natSetMoCADeviceStatusListener

#define NATMOCA_natGetActivationStatus           \
        Java_com_nds_core_epg_moca_MoCAManagerImpl_natGetActivationStatus

#define NATMOCA_natResetNetwork           \
        Java_com_nds_core_epg_moca_MoCAManagerImpl_natResetNetwork

/*Native Methods for MoCA Diagnostics package */

#define NATMOCA_natGetMoCANetworkInfo        \
        Java_com_nds_core_epg_moca_diagnostics_MoCANetworkInfoImpl_natGetMoCANetworkInfo

#define NATMOCA_natGetMoCAInterfaceInfo        \
        Java_com_nds_core_epg_moca_diagnostics_MoCAInterfaceInfoImpl_natGetMoCAInterfaceInfo

#define NATMOCA_natGetMoCADeviceInfo        \
        Java_com_nds_core_epg_moca_diagnostics_MoCADeviceInfoImpl_natGetMoCADeviceInfo

#endif /*  _NAT_MOCA_H_ */
