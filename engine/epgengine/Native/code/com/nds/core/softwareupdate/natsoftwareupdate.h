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
 *  Task/Module Name    :  Engine interface for softwareupdate Module
 *  File Name           :  natsoftwareupdate.h
 *  Author              :  
 *  Originated          :
 *
 *************************************************************************************/
#ifndef _NAT_SOFTWAREUPDATE_H_
#define _NAT_SOFTWAREUPDATE_H_

typedef enum _UPDATE_DEVICE_TYPE
{
    JNI_DEVICE_TYPE_INVALID = 0,
    JNI_DEVICE_TYPE_RF4CE = 1
}UPDATE_DEVICE_TYPE;

typedef struct _JNI_DEV_SWUPDATE_IDENTIFIER
{
    jstring   availableVersion;
    jint   updateAvailable;
    jint   reasoncode;
}JNI_DEV_SWUPDATE_IDENTIFIER;

typedef struct _JNI_DEV_SWUPDATE_ERROR_INFO
{
    jstring errorDescription;
    jint errorReason;
    jint errorId;
}JNI_DEV_SWUPDATE_ERROR_INFO;
typedef struct _JNI_DEV_SWUPDATE_STATUS
{
    jobject swUpdateErrorInfo;
    jint   percentage;
    jint   status;
    jint state;
}JNI_DEV_SWUPDATE_STATUS;

typedef struct _JNI_DEV_SWUPDATE_DEVICE
{
    jbyteArray address;
    jint   deviceType;
}JNI_DEV_SWUPDATE_DEVICE;

typedef struct _JNI_DEV_SWUPDATE_REQUEST_INFO
{
    jobject swUpdateDevice;
}JNI_DEV_SWUPDATE_REQUEST_INFO;

typedef struct _JNI_DEV_SWUPDATE_PROVIDER
{
    jobject requestInfo;
    jstring deviceSoftwareVersion;
    jint   sessionId;
} JNI_DEV_SWUPDATE_PROVIDER;

typedef struct _JNI_DEV_SWUPDATE_PARAMS
{
    jint mode;
}JNI_DEV_SWUPDATE_PARAMS;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_DEV_SWUPDATE_PROVIDER *JNI_DEV_SWUPDATE_PROVIDER_REF;
    typedef JNI_DEV_SWUPDATE_REQUEST_INFO *JNI_DEV_SWUPDATE_REQUEST_INFO_REF;
    typedef JNI_DEV_SWUPDATE_PARAMS *JNI_DEV_SWUPDATE_PARAMS_REF;
    typedef JNI_DEV_SWUPDATE_DEVICE *JNI_DEV_SWUPDATE_DEVICE_REF;
    typedef JNI_DEV_SWUPDATE_STATUS *JNI_DEV_SWUPDATE_STATUS_REF;
    typedef JNI_DEV_SWUPDATE_IDENTIFIER *JNI_DEV_SWUPDATE_IDENTIFIER_REF;
    typedef JNI_DEV_SWUPDATE_ERROR_INFO *JNI_DEV_SWUPDATE_ERROR_INFO_REF;
#else
    typedef jobject JNI_DEV_SWUPDATE_PROVIDER_REF;
    typedef jobject JNI_DEV_SWUPDATE_REQUEST_INFO_REF;
    typedef jobject JNI_DEV_SWUPDATE_PARAMS_REF;
    typedef jobject JNI_DEV_SWUPDATE_DEVICE_REF;
    typedef jobject JNI_DEV_SWUPDATE_STATUS_REF;
    typedef jobject JNI_DEV_SWUPDATE_IDENTIFIER_REF;
    typedef jobject JNI_DEV_SWUPDATE_ERROR_INFO_REF;
#endif /* FEATURE_STANDARD_JNI */

/* Native Methods of softwareupdate package */
#define NATSOFTWAREUPDATE_natCreateSession				\
        Java_com_nds_core_softwareupdate_SoftwareUpdateProviderImpl_natCreateSession

#define NATSOFTWAREUPDATE_natStop						\
        Java_com_nds_core_softwareupdate_SoftwareUpdateProviderImpl_natStop

#define NATSOFTWAREUPDATE_natDestroySession				\
        Java_com_nds_core_softwareupdate_SoftwareUpdateProviderImpl_natDestroySession

#define NATSOFTWAREUPDATE_natCheckSoftwareUpdate		\
        Java_com_nds_core_softwareupdate_SoftwareUpdateProviderImpl_natCheckSoftwareUpdate

#define NATSOFTWAREUPDATE_natStart				\
        Java_com_nds_core_softwareupdate_SoftwareUpdateProviderImpl_natStart

#define NATSOFTWAREUPDATE_natGetStatus					\
        Java_com_nds_core_softwareupdate_SoftwareUpdateProviderImpl_natGetStatus

#define NATSOFTWAREUPDATE_natGetDeviceSoftwareVersion	\
        Java_com_nds_core_softwareupdate_SoftwareUpdateProviderImpl_natGetDeviceSoftwareVersion

#endif /*  _NAT_SOFTWAREUPDATE_H_ */
