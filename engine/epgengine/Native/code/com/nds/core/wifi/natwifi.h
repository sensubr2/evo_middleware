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
*  Task/Module Name    :  Native part of Wifi Module                          *
*  File Name           :  natwifi.h                                           *
*  Author              :  Kartikay                                            *
*  Description         :  Native interface to deal with wifi feature          *
*                      :                                                      *
*******************************************************************************/
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT

#ifndef _NAT_WIFI_H_
#define _NAT_WIFI_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

typedef struct _JNI_WIFI_ENCRYPTION
{
    jint encryption;
    jint groupCiphers;
    jint pairwiseCiphers;
    jint authenticationSuite;
}JNI_WIFI_ENCRYPTION;

typedef struct _JNI_WIFI_ACCESS_POINT_INFO
{
    jobjectArray encryptions;
    jobject wpsInfo;
    jint standards;
    jint operatingMode;
    jint signalStrength;
    jint jChannelNumber;
    jboolean hasWpsInfo;
}JNI_WIFI_ACCESS_POINT_INFO;

typedef struct _JNI_WIFI_WPS_INFO
{
    jbyteArray uuID;
    jint wpsState;
    jint isAPLocked;
    jint isRegistrarActive;
    jint wpsDevicePasswordType;
    jint wpsDeviceConfigMethod;
    jint hasUUID;
    jint rfBands;
}JNI_WIFI_WPS_INFO;

typedef struct _JNI_ACCESS_POINT
{
    jstring apName;
    jbyteArray macAddr;
}JNI_ACCESS_POINT;

typedef struct _JNI_WIFI_CONNECTION_INFO
{
    jobject ap;
    jbyteArray key;
    jint encryptionType;
    jint authenticationAlg;
    jboolean isAscii;
}JNI_WIFI_CONNECTION_INFO;

typedef struct _JNI_WIFI_WPS_REGISTER_INFO
{
    jstring uuid;
    jbyteArray devicePassword;
    jint configMethod;
    jint devicePasswordType;
}JNI_WIFI_WPS_REGISTER_INFO;

typedef struct _JNI_WIFI_PERSISTENT_INFO
{
    jobject connectionInfo;
    jbyteArray connectionType;
    jint operatingMode;
    jint isWifiEnable;
}JNI_WIFI_PERSISTENT_INFO;

typedef struct _JNI_WIFI_AP_FILTER
{
    jint ssidMask;
}JNI_WIFI_AP_FILTER;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_ACCESS_POINT* JNI_WIFI_ACCESS_POINT_OBJREF;
    typedef JNI_WIFI_CONNECTION_INFO * JNI_WIFI_CONNECTION_INFO_OBJREF;
    typedef JNI_WIFI_WPS_REGISTER_INFO* JNI_WIFI_WPS_REG_INFO_OBJREF;
    typedef JNI_WIFI_PERSISTENT_INFO* JNI_WIFI_PERSISTENT_INFO_OBJREF;
    typedef JNI_WIFI_WPS_INFO* JNI_WIFI_WPS_INFO_OBJREF;
    typedef JNI_WIFI_ACCESS_POINT_INFO* JNI_WIFI_AP_INFO_OBJREF;
    typedef JNI_WIFI_ENCRYPTION* JNI_WIFI_ENCRYPTION_OBJREF;
    typedef JNI_WIFI_AP_FILTER* JNI_WIFI_AP_FILTER_OBJREF;
#else
    typedef jobject JNI_WIFI_ACCESS_POINT_OBJREF;
    typedef jobject JNI_WIFI_CONNECTION_INFO_OBJREF;
    typedef jobject JNI_WIFI_WPS_REG_INFO_OBJREF;
    typedef jobject JNI_WIFI_PERSISTENT_INFO_OBJREF;
    typedef jobject JNI_WIFI_WPS_INFO_OBJREF;
    typedef jobject JNI_WIFI_AP_INFO_OBJREF;
    typedef jobject JNI_WIFI_ENCRYPTION_OBJREF;
    typedef jobject JNI_WIFI_AP_FILTER_OBJREF;
#endif

#define NATWIFI_natSetWifiStatusCallback \
    Java_com_nds_core_wifi_WifiManagerImpl_natSetWifiStatusCallback

#define NATWIFI_natConfigureDevice \
    Java_com_nds_core_wifi_WifiManagerImpl_natConfigureDevice

#define NATWIFI_natSetPowerMode \
    Java_com_nds_core_wifi_WifiManagerImpl_natSetPowerMode

#define NATWIFI_natStartScanRequest \
    Java_com_nds_core_wifi_WifiManagerImpl_natStartScanRequest

#define NATWIFI_natAbortScanRequest \
    Java_com_nds_core_wifi_WifiManagerImpl_natAbortScanRequest

#define NATWIFI_natGetWifiAccessPointScanCount \
    Java_com_nds_core_wifi_WifiAccessPointListImpl_natGetWifiAccessPointScanCount

#define NATWIFI_natGetAccessPointInfoList \
    Java_com_nds_core_wifi_WifiAccessPointListImpl_natGetAccessPointInfoList

#define NATWIFI_natConnect \
    Java_com_nds_core_wifi_WifiManagerImpl_natConnect

#define NATWIFI_natDisconnect \
    Java_com_nds_core_wifi_WifiManagerImpl_natDisconnect

#define NATWIFI_natInitiateWpsRegistration \
    Java_com_nds_core_wifi_WifiManagerImpl_natInitiateWpsRegistration

#define NATWIFI_natCancelWpsRegistration \
    Java_com_nds_core_wifi_WifiManagerImpl_natCancelWpsRegistration

#define NATWIFI_natGetWpsGeneratedPasswd \
    Java_com_nds_core_wifi_WifiManagerImpl_natGetWpsGeneratedPasswd

#define NATWIFI_natGetWpsConnectionInfo \
    Java_com_nds_core_wifi_WifiWpsConnectionInfoImpl_natGetWpsConnectionInfo

#define NATWIFI_natGetMaxSignalStrength \
    Java_com_nds_core_wifi_WifiManagerImpl_natGetMaxSignalStrength

#define NATWIFI_natGetMinSignalStrength \
    Java_com_nds_core_wifi_WifiManagerImpl_natGetMinSignalStrength

#define NATWIFI_natGetWifiPersistentInfo \
    Java_com_nds_core_wifi_WifiPersistentInfoImpl_natGetWifiPersistentInfo

#define NATWIFI_natGetAccessPointInformation \
    Java_com_nds_core_wifi_WifiAccessPointImpl_natGetAccessPointInformation

#define NATWIFI_natGetConnectionStatus \
    Java_com_nds_core_wifi_WifiManagerImpl_natGetConnectionStatus

#define NATWIFI_natGetPowerMode \
    Java_com_nds_core_wifi_WifiManagerImpl_natGetPowerMode

#define NATWIFI_natGetWifiTimeOut \
    Java_com_nds_core_wifi_WifiManagerImpl_natGetWifiTimeOut

#define NATWIFI_natGetWifiDeviceHandle \
    Java_com_nds_core_wifi_WifiManagerImpl_natGetWifiDeviceHandle

#define NATWIFI_natGetWifiOperatingMode \
        Java_com_nds_core_wifi_WifiManagerImpl_natGetWifiOperatingMode

#define NATWIFI_natGetWifiRegulatoryDomain \
        Java_com_nds_core_wifi_WifiManagerImpl_natGetWifiRegulatoryDomain

#define NATWIFI_natGetCountryCode \
        Java_com_nds_core_wifi_WifiManagerImpl_natGetCountryCode

#define NATWIFI_natEnableWifi \
    Java_com_nds_core_wifi_WifiManagerImpl_natEnableWifi

#define NATWIFI_natIsWifiEnabled \
    Java_com_nds_core_wifi_WifiManagerImpl_natIsWifiEnabled

#endif /* _NAT_WIFI_H_ */

#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT*/

