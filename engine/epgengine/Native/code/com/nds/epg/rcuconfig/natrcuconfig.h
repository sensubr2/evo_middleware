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
 *  Task/Module Name    :  Engine Native interface for RCU config Module
 *  File Name           :  natrcuconfig.h
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
#ifndef _NAT_RCU_CONFIG_H_
#define _NAT_RCU_CONFIG_H_

/* JNI mappings */
typedef struct _JNI_RCU_CONFIG_PROVIDER
{
    jobject     requestInfo;
    jobject     responseHandler;
    jlong       sessionHandle;
} JNI_RCU_CONFIG_PROVIDER;

typedef struct _JNI_RCU_CONFIG_REQUEST_INFO
{
    jbyteArray  remoteAddress;
    jbyteArray  edidInfo;
    jint        remoteType;
    jint        deviceType;
} JNI_RCU_CONFIG_REQUEST_INFO;

typedef struct _JNI_RCU_CONFIG_FILTER_INFO
{
    jstring     filterString;
    jint        brandListType;
    jint        startOffset;
    jint        count;
} JNI_RCU_CONFIG_FILTER_INFO;

typedef struct _JNI_RCU_CONFIG_DEVICE_INFO
{
    jstring     deviceName;
    jint        deviceType;
    jint        identifier;
} JNI_RCU_CONFIG_DEVICE_INFO;

typedef struct _JNI_RCU_CONFIG_BRAND_INFO
{
    jstring     brandName;
    jint        identifier;
} JNI_RCU_CONFIG_BRAND_INFO;

typedef struct _JNI_RCU_CONFIG_WAKEUP_INFO
{
    jobjectArray    wakeupKey;
    jstring         keyInfo;
    jint            wakeupReason;
} JNI_RCU_CONFIG_WAKEUP_INFO;

typedef struct _JNI_RCU_CONFIG_CONFIG_STATUS
{
    jobject         rcuConfigError;
    jint            status;
    jint            restoreStatus;
} JNI_RCU_CONFIG_CONFIG_STATUS;

typedef struct _JNI_RCU_CONFIG_KEY_VALIDATION_INFO
{
    jstring         key;
    jstring         codeSet;
    jint            totalCodeSet;
    jint            currentCodeSet;
    jint            validationStatus;
} JNI_RCU_CONFIG_KEY_VALIDATION_INFO;

typedef struct _JNI_RCU_CONFIG_ERROR
{
    jint errorSource;
    jint errorId;
}JNI_RCU_CONFIG_ERROR;

typedef struct _JNI_RCU_CONFIG_DIAGNOSTICS
{
    jstring vendorInfo;
}JNI_RCU_CONFIG_DIAGNOSTICS;
typedef struct _JNI_RCU_CONFIG_GET_RCU_PROPERTIES
{
    jstring volumeLockedDevice;
    jstring tvCodesetName;
    jstring ampCodesetName;
}JNI_RCU_CONFIG_GET_RCU_PROPERTIES;
/* JNI mapping for the Java class */
#ifndef FEATURE_STANDARD_JNI
    typedef JNI_RCU_CONFIG_PROVIDER             *JNI_RCU_CONFIG_PROVIDER_REF;
    typedef JNI_RCU_CONFIG_REQUEST_INFO         *JNI_RCU_CONFIG_REQUEST_INFO_REF;
    typedef JNI_RCU_CONFIG_FILTER_INFO          *JNI_RCU_CONFIG_FILTER_INFO_REF;
    typedef JNI_RCU_CONFIG_DEVICE_INFO          *JNI_RCU_CONFIG_DEVICE_INFO_REF;
    typedef JNI_RCU_CONFIG_BRAND_INFO           *JNI_RCU_CONFIG_BRAND_INFO_REF;
    typedef JNI_RCU_CONFIG_WAKEUP_INFO          *JNI_RCU_CONFIG_WAKEUP_INFO_REF;
    typedef JNI_RCU_CONFIG_CONFIG_STATUS        *JNI_RCU_CONFIG_CONFIG_STATUS_REF;
    typedef JNI_RCU_CONFIG_KEY_VALIDATION_INFO  *JNI_RCU_CONFIG_KEY_VALIDATION_INFO_REF;
    typedef JNI_RCU_CONFIG_ERROR                *JNI_RCU_CONFIG_ERROR_REF;
    typedef JNI_RCU_CONFIG_DIAGNOSTICS          *JNI_RCU_CONFIG_DIAGNOSTICS_REF;
    typedef JNI_RCU_CONFIG_GET_RCU_PROPERTIES   *JNI_RCU_CONFIG_GET_RCU_PROPERTIES_REF;
#else
    typedef jobject JNI_RCU_CONFIG_PROVIDER_REF;
    typedef jobject JNI_RCU_CONFIG_REQUEST_INFO_REF;
    typedef jobject JNI_RCU_CONFIG_FILTER_INFO;
    typedef jobject JNI_RCU_CONFIG_DEVICE_INFO;
    typedef jobject JNI_RCU_CONFIG_BRAND_INFO_REF;
    typedef jobject JNI_RCU_CONFIG_WAKEUP_INFO_REF;
    typedef jobject JNI_RCU_CONFIG_CONFIG_STATUS_REF;
    typedef jobject JNI_RCU_CONFIG_KEY_VALIDATION_INFO_REF;
    typedef jobject JNI_RCU_CONFIG_ERROR_REF;
    typedef jobject JNI_RCU_CONFIG_DIAGNOSTICS_REF;
    typedef jobject JNI_RCU_CONFIG_GET_RCU_PROPERTIES_REF;
#endif /* FEATURE_STANDARD_JNI */

/* Native Methods of rcuconfig package */
#define NATRCUCONFIG_natStart                   \
        Java_com_nds_core_epg_rcuconfig_RCUConfigProviderImpl_natStart

#define NATRCUCONFIG_natStop                    \
        Java_com_nds_core_epg_rcuconfig_RCUConfigProviderImpl_natStop

#define NATRCUCONFIG_natRestore                 \
        Java_com_nds_core_epg_rcuconfig_RCUConfigProviderImpl_natRestore

#define NATRCUCONFIG_natGetDeviceInfoCount      \
        Java_com_nds_core_epg_rcuconfig_RCUConfigProviderImpl_natGetDeviceInfoCount

#define NATRCUCONFIG_natGetDeviceInfo           \
        Java_com_nds_core_epg_rcuconfig_RCUConfigProviderImpl_natGetDeviceInfo

#define NATRCUCONFIG_natSelectDevice            \
        Java_com_nds_core_epg_rcuconfig_RCUConfigProviderImpl_natSelectDevice

#define NATRCUCONFIG_natPrepareBrandInfo        \
        Java_com_nds_core_epg_rcuconfig_RCUConfigProviderImpl_natPrepareBrandInfo

#define NATRCUCONFIG_natGetBrandInfoCount       \
        Java_com_nds_core_epg_rcuconfig_RCUConfigProviderImpl_natGetBrandInfoCount

#define NATRCUCONFIG_natGetBrandInfo            \
        Java_com_nds_core_epg_rcuconfig_RCUConfigProviderImpl_natGetBrandInfo

#define NATRCUCONFIG_natSelectBrand             \
        Java_com_nds_core_epg_rcuconfig_RCUConfigProviderImpl_natSelectBrand

#define NATRCUCONFIG_natConfirmWakeup           \
        Java_com_nds_core_epg_rcuconfig_RCUConfigProviderImpl_natConfirmWakeup

#define NATRCUCONFIG_natValidationResult        \
        Java_com_nds_core_epg_rcuconfig_RCUConfigProviderImpl_natValidationResult

#define NATRCUCONFIG_natGetWakeupInfo           \
        Java_com_nds_core_epg_rcuconfig_RCUConfigProviderImpl_natGetWakeupInfo

#define NATRCUCONFIG_natGetKeyValidationInfo    \
        Java_com_nds_core_epg_rcuconfig_RCUConfigProviderImpl_natGetKeyValidationInfo

#define NATRCUCONFIG_natGetConfigStatus         \
        Java_com_nds_core_epg_rcuconfig_RCUConfigProviderImpl_natGetConfigStatus

#define NATRCUCONFIG_natgetVendorInfo           \
        Java_com_nds_core_epg_diagnostics_RCUConfigDiagnosticsImpl_natgetVendorInfo

#define NATRCUCONFIG_natTriggerRCUProperties    \
        Java_com_nds_core_epg_rcuconfig_RCUConfigManagerImpl_natTriggerRCUProperties

#define NATRCUCONFIG_natGetRCUProperties        \
        Java_com_nds_core_epg_diagnostics_RCUConfigDiagnosticsImpl_natGetRCUProperties

#define NATRCUCONFIG_natResetRCUProperties        \
        Java_com_nds_core_epg_rcuconfig_RCUConfigManagerImpl_natResetRCUProperties

#endif /* _NAT_RCU_CONFIG_H_ */

