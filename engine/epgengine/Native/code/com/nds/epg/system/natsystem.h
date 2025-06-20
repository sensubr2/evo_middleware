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
*  Project Name        :  EPGEngine                                            *
*  Task/Module Name    :  Native part of System Module                        *
*  File Name           :  NatSystem.h                                         *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.10  $$Author:   adityaa  $$Date:   Jun 05 2007 16:23:34  $ *
*                                                                             *
******************************************************************************/

#ifndef _NAT_SYSTEM_H_
#define _NAT_SYSTEM_H_

typedef enum
    _LAST_TUNED_CHANNEL_TYPE
    {
        LAST_TUNED_CHANNEL_TYPE_BROADCASTER = 0,
        LAST_TUNED_CHANNEL_TYPE_ALL   = 1
    } LAST_TUNED_CHANNEL_TYPE;

#ifdef FEATURE_CALLER_ID_SUPPORT
typedef struct
	_JNI_CALLER_ID_DEATAILS
{
    jbyteArray      name;
    jbyteArray      number;
    jint            sessionTag;
    jint	        mesageTime;
    jint	        flags;
} JNI_CALLER_ID_DEATAILS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_CALLER_ID_DEATAILS* JNI_CALLER_ID_DEATAILS_REF;
#else
typedef jobject JNI_CALLER_ID_DEATAILS_REF;
#endif

typedef struct
	_JNI_MODEM_LINE_STATUS_CHANGE
{
    jint    lineStatus;
    jint    sessionTag;
} JNI_MODEM_LINE_STATUS_CHANGE;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_MODEM_LINE_STATUS_CHANGE* JNI_MODEM_LINE_STATUS_CHANGE_REF;
#else
typedef jobject JNI_MODEM_LINE_STATUS_CHANGE_REF;
#endif
#endif /* FEATURE_CALLER_ID_SUPPORT */

typedef struct
	_JNI_CLIENT_PROFILE
{
    jint    invalidChannelNo;
    jint    maxBlockedServices;
    jint    maxFavServices;
    jint    maxOtherNWStoredServices;
    jint    maxOtherNWScannedServices;
    jint    minDeviceCapacity; /* Value of device capcity is in the GB unit. */
    jint    maxNumUserTuners;
    jint    maxParentalRating;
    jint    hddDegradedModeSupported;
    jint    whiteListUpdateEnabled;
    jint    nonCertifiedDeviceAllowedForPVR;
    jint    maxNumUsers;
    jint    nearestDCASearchEnabled;
    jint    maxEPGSrvListInfoCount;
    jint    maxNumOfPasswordRetries;
    jint    frontPanelType;
    jint    appStoreTimeOutValue;
    jint    maxProfileServicesUser0;
    jint    maxProfileServicesUser1;
    jint    maxProfileServicesUser2;
    jint    maxProfileServicesUser3;
    jint    maxProfileServicesUser4;
    jint    defaultLnbMode;
    jint    maxSuppressedServices;
    jint    maxSATCRDevicesSupported;
    jint    terrestrialScanPreference;
    jint    maxWishListSize;
    jint    maxBissWordLength;
    jint    maxUserEditableBissEntries;
    jint    maxSkippedServicesUser0;
    jint    maxSkippedServicesUser1;
    jint    maxSkippedServicesUser2;
    jint    maxSkippedServicesUser3;
    jint    maxSkippedServicesUser4;
    jint    restartLatency;
    jint    superLNBEnabled;
} JNI_CLIENT_PROFILE;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_CLIENT_PROFILE* JNI_CLIENT_PROFILE_REF;
#else
typedef jobject JNI_CLIENT_PROFILE_REF;
#endif
typedef struct
	_JNI_TP_SW_INFO
{
    jint softwareVersion;
    jint softwareReleaseDate;
}JNI_TP_SW_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_TP_SW_INFO* JNI_TP_SW_INFO_REF;
#else
typedef jobject JNI_TP_SW_INFO_REF;
#endif
typedef struct _JNI_EPGPROMO_INFO
{
    jstring epgPromoPortalURL;
    jstring epgPromoPosterPath;
    jint epgPromoIndex;
    jint epgPromoPosterError;
    jbyte epgPromoType;

}JNI_EPGPROMO_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_EPGPROMO_INFO* JNI_EPGPROMO_INFO_REF;
#else
typedef jobject JNI_EPGPROMO_INFO_REF;
#endif

typedef struct _JNI_VIDEO_OUTPUT_GROUP
{
    jint groupId;
    jint groupType;
    jint portsConnected;
    jint aspectRatio;
    jint displayFormat;
    jint transientAspectRatio;
    jint transientDisplayFormat;
    jint transientSettingType;
}JNI_VIDEO_OUTPUT_GROUP;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_VIDEO_OUTPUT_GROUP* JNI_VIDEO_OUTPUT_GROUP_REF;
#else
typedef jobject JNI_VIDEO_OUTPUT_GROUP_REF;
#endif

typedef struct
	_JNI_DEVICE_STATUS_INFO
{
    jint deviceType;
    jint deviceID;
    jint  statusMode;
    jint  currentStatus;
}JNI_DEVICE_STATUS_INFO;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_DEVICE_STATUS_INFO* JNI_DEVICE_STATUS_INFO_REF;
#else
typedef jobject JNI_DEVICE_STATUS_INFO_REF;
#endif

typedef struct
    _JNI_FP_DISPLAY_ITEM_INFO
{
    jobject displayInfo;            /* Payload for item */
    jint        itemType;          /* Type of data */
    jint        itemAlignment; /* Alignment for item */
}JNI_FP_DISPLAY_ITEM_INFO;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_FP_DISPLAY_ITEM_INFO* JNI_FP_DISPLAY_ITEM_INFO_REF;
#else
typedef jobject JNI_FP_DISPLAY_ITEM_INFO_REF;
#endif

typedef struct _JNI_AMS_LOG_DATA
{
    jbyteArray privateData;
    jint dataType;
    jint actionId;
    jint arraySize;
}JNI_AMS_LOG_DATA;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_AMS_LOG_DATA* JNI_AMS_LOG_DATA_OBJREF;
#else
typedef jobject JNI_AMS_LOG_DATA_OBJREF;
#endif

typedef struct
	_JNI_PPC_INFO
{
    jint programId;
    jint ppcState;
} JNI_PPC_INFO;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_PPC_INFO* JNI_PPC_INFO_OBJREF;
#else
typedef jobject JNI_PPC_INFO_OBJREF;
#endif

typedef struct _JNI_PERSONAL_BIT_INFO
{
    jint regionId;
    jint startBitPosition;
    jint endBitPosition;
    jint featureId;
}JNI_PERSONAL_BIT_INFO;
#ifndef FEATURE_STANDARD_JNI
    typedef JNI_PERSONAL_BIT_INFO* JNI_PERSONAL_BIT_INFO_OBJREF;
#else
    typedef jobject JNI_PERSONAL_BIT_INFO_OBJREF;
#endif

typedef struct _JNI_CNR_INFO
{
	jint cnrThresholdValue;
	jint cnrMonitorTimeoutValue;
	jint cnrMaxValue;
	jint cnrMinValue;
}JNI_CNR_INFO;
#ifndef FEATURE_STANDARD_JNI
    typedef JNI_CNR_INFO* JNI_CNR_INFO_OBJREF;
#else
    typedef jobject JNI_CNR_INFO_OBJREF;
#endif

typedef struct _JNI_FRONTEND_CONFIGURATION
{
	jint frontEndType;
	jint maxSR;
    jint numOfActiveTuners;
    jint numOfPassiveTuners;
}JNI_FRONTEND_CONFIGURATION;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_FRONTEND_CONFIGURATION* JNI_FRONTEND_CONFIGURATION_OBJREF;
#else
typedef jobject JNI_FRONTEND_CONFIGURATION_OBJREF;
#endif

typedef struct _JNI_APP_MENU_BLOCK_ITEM
{
    jint menuID;
}JNI_APP_MENU_BLOCK_ITEM;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_APP_MENU_BLOCK_ITEM* JNI_APP_MENU_BLOCK_ITEM_REF;
#else
typedef jobject JNI_APP_MENU_BLOCK_ITEM_REF;
#endif

typedef struct
    _JNI_CUSTOM_SERVICE
    {
        jint jServiceIdentifier;
        jint jPurpose;
        jint jType;
    }JNI_CUSTOM_SERVICE;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_CUSTOM_SERVICE *JNI_CUSTOM_SERVICE_REF;
#else
    typedef jobject JNI_CUSTOM_SERVICE_REF;
#endif

typedef struct
    _JNI_MEDIASERVER_SETTINGS
    {
        jstring udn;
        jstring friendlyName;
        jint type;
        jint serverSettingsMask;
    }JNI_MEDIASERVER_SETTINGS;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_MEDIASERVER_SETTINGS *JNI_MEDIASERVER_SETTINGS_REF;
#else
    typedef jobject JNI_MEDIASERVER_SETTINGS_REF;
#endif

typedef struct
    _JNI_RECOMMENDATION_SETTINGS
    {
        jint enabledStatus;
        jint licenseStatus;
    }JNI_RECOMMENDATION_SETTINGS;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_RECOMMENDATION_SETTINGS *JNI_RECOMMENDATION_SETTINGS_REF;
#else
    typedef jobject JNI_RECOMMENDATION_SETTINGS_REF;
#endif

typedef struct _JNI_TIMER_ITVEXIT_DATA
{
    jlong timer_id;
}JNI_TIMER_ITVEXIT_DATA;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_TIMER_ITVEXIT_DATA * JNI_TIMER_ITVEXIT_DATA_OBJREF;
#else
    typedef jobject JNI_TIMER_ITVEXIT_DATA_OBJREF;
#endif


typedef struct
    _JNI_EULA_SETTINGS
    {
        jint eulaType;
        jint eulaStatus;
    }JNI_EULA_SETTINGS;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_EULA_SETTINGS *JNI_EULA_SETTINGS_REF;
#else
    typedef jobject JNI_EULA_SETTINGS_REF;
#endif

typedef struct _JNI_PRIME_TIME_CONFIG
{
    jintArray channelNumber;
    jint startTime;
    jint duration;
}JNI_PRIME_TIME_CONFIG;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_PRIME_TIME_CONFIG *JNI_PRIME_TIME_CONFIG_REF;
#else
    typedef jobject JNI_PRIME_TIME_CONFIG_REF;
#endif

#define NATSYSTEM_natGetLastTunedChannel			\
		Java_com_nds_core_epg_system_SystemManagerImpl_natGetLastTunedChannel

#define NATSYSTEM_natSetLastTunedChannel			\
		Java_com_nds_core_epg_system_SystemManagerImpl_natSetLastTunedChannel

#define NATSYSTEM_natGetLastITVExitKey              \
        Java_com_nds_core_epg_system_SystemManagerImpl_natGetLastITVExitKey

#define NATSYSTEM_natIsITVExitByError        \
        Java_com_nds_core_epg_system_SystemManagerImpl_natIsITVExitByError

#define NATSYSTEM_natSetITVEPGStatusCallback        \
        Java_com_nds_core_epg_system_SystemManagerImpl_natSetITVEPGStatusCallback

#define NATSYSTEM_natStartITV                       \
        Java_com_nds_core_epg_system_SystemManagerImpl_natStartITV

#define NATSYSTEM_natGetSTBOperatingMode            \
        Java_com_nds_core_epg_system_SystemManagerImpl_natGetSTBOperatingMode

#define NATSYSTEM_natHasITVTransitionOccured        \
        Java_com_nds_core_epg_system_SystemManagerImpl_natHasITVTransitionOccured

#define NATSYSTEM_natResetSTB        \
        Java_com_nds_core_epg_system_SystemManagerImpl_natResetSTB

#define NATSYSTEM_natGetSpendingLimitString         \
        Java_com_nds_core_epg_system_VideoGuardControlImpl_natGetSpendingLimitString

#define NATSYSTEM_natSetSpendingLimitString         \
        Java_com_nds_core_epg_system_VideoGuardControlImpl_natSetSpendingLimitString

#define NATSYSTEM_natChangeVideoState               \
        Java_com_nds_core_epg_system_VideoControlImpl_natChangeVideoState

#define NATSYSTEM_natMoveVideoOutputWindow          \
        Java_com_nds_core_epg_system_VideoControlImpl_natMoveVideoOutputWindow

#define NATSYSTEM_natSetVideoInputWindow            \
        Java_com_nds_core_epg_system_VideoControlImpl_natSetVideoInputWindow

#define NATSYSTEM_natSetVideoOutputWindow           \
        Java_com_nds_core_epg_system_VideoControlImpl_natSetVideoOutputWindow

#define NATSYSTEM_natSetSTBOperatingMode            \
        Java_com_nds_core_epg_system_SystemManagerImpl_natSetSTBOperatingMode

#define NATSYSTEM_natSetStandbyHandlerCallback      \
        Java_com_nds_core_epg_system_SystemManagerImpl_natSetStandbyHandlerCallback

#define NATSYSTEM_natSetEnhancedStandbyHandlerCallback 	\
        Java_com_nds_core_epg_system_SystemManagerImpl_natSetEnhancedStandbyHandlerCallback

#define NATSYSTEM_natSetAutoStandbyHandlerCallback      \
        Java_com_nds_core_epg_system_SystemManagerImpl_natSetAutoStandbyHandlerCallback

#define NATSYSTEM_natIsCurrentTimeInAutoStandbyPeriod	\
        Java_com_nds_core_epg_system_SystemManagerImpl_natIsCurrentTimeInAutoStandbyPeriod

#define NATSYSTEM_natSetMultiKeyListenerCallback    \
        Java_com_nds_core_epg_system_SystemManagerImpl_natSetMultiKeyListenerCallback

#define NATSYSTEM_natSetChannelNumber               \
        Java_com_nds_core_epg_system_LedDisplayControlImpl_natSetChannelNumber

#define NATSYSTEM_natEnableSevenSegmentDisplay               \
        Java_com_nds_core_epg_system_LedDisplayControlImpl_natEnableLedDisplay

#define NATSYSTEM_natIsDolbyDigitalDecoderPresent   \
        Java_com_nds_core_epg_system_AudioControlImpl_natIsDolbyDigitalDecoderPresent

#define NATSYSTEM_natGetAudioDeviceSupport               \
        Java_com_nds_core_epg_system_AudioControlImpl_natGetAudioDeviceSupport

#define NATSYSTEM_natFormatDisk               \
        Java_com_nds_core_epg_system_SystemManagerImpl_natFormatDisk

#define NATSYSTEM_natGetDolbyDigitalOperationalModeSupport  \
        Java_com_nds_core_epg_system_AudioControlImpl_natGetDolbyDigitalOperationalModeSupport

#define NATSYSTEM_natSetFrontPanelIndicator					\
		Java_com_nds_core_epg_system_LedDisplayControlImpl_natSetFrontPanelIndicator

#define NATSYSTEM_natSetChannelNumberFromPseudoChannel					\
	Java_com_nds_core_epg_system_LedDisplayControlImpl_natSetChannelNumberFromPseudoChannel

#define NATSYSTEM_natSetLedAlphaNumericString					\
	Java_com_nds_core_epg_system_LedDisplayControlImpl_natSetAlphanumericTimeoutString

#ifdef FEATURE_HDSUPPORT
#define NATSYSTEM_natSetHDHandlerCallback           \
	Java_com_nds_core_epg_system_SystemManagerImpl_natSetHDHandlerCallback
#endif /* FEATURE_HDSUPPORT */

#define NATSYSTEM_natGetITVExitKeyBuffer           \
	Java_com_nds_core_epg_system_SystemManagerImpl_natGetITVExitKeyBuffer

#define NATSYSTEM_natGetITVExitKeyBufferSize           \
	Java_com_nds_core_epg_system_SystemManagerImpl_natGetITVExitKeyBufferSize

#define NATSYSTEM_natGetInteractiveBookingLocator           \
	Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetInteractiveBookingLocator

#define NATSYSTEM_natGetNotifiedReminderEventLocator           \
	Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetNotifiedReminderEventLocator

#define NATSYSTEM_natSetPrevViewedService           \
	Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natSetPrevViewedService

#define NATSYSTEM_natSetDeviceStatusListenerCallback	\
        Java_com_nds_core_epg_system_SystemManagerImpl_natSetDeviceStatusListenerCallback

#define NATSYSTEM_natGetDeviceStatus	\
        Java_com_nds_core_epg_system_SystemManagerImpl_natGetDeviceStatus

#define NATSYSTEM_natBleep		\
	Java_com_nds_core_epg_system_SystemManagerImpl_natBleep

#define NATSYSTEM_natEnableDisplayTeletext     \
        Java_com_nds_core_epg_system_TeletextControlImpl_natEnableDisplayTeletext

#define NATSYSTEM_natSetTeletextTransparencyLevel      \
        Java_com_nds_core_epg_system_TeletextControlImpl_natSetTeletextTransparencyLevel

#define NATSYSTEM_natSendTeletextKey    \
        Java_com_nds_core_epg_system_TeletextControlImpl_natSendTeletextKey

#define NATSYSTEM_natGetDeviceTemperature	\
        Java_com_nds_core_epg_system_DeviceStatusInfoImpl_natGetDeviceTemperature

#define NATSYSTEM_natGetDiskFailureReason	\
            Java_com_nds_core_epg_system_DeviceStatusInfoImpl_natGetDiskFailureReason
#define NATSYSTEM_natGetITVExitReasonCode	\
	Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetITVExitReasonCode

#define NATSYSTEM_natGetLastITVExitStatusCode	\
	Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetLastITVExitStatusCode

#define NATSYSTEM_natGetITVExitKeyCode	\
	Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetITVExitKeyCode

#define NATSYSTEM_natGetMultiKeyCombination	\
	Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetMultiKeyCombination

#define NATSYSTEM_natInitiateSoftwareDownload		\
	Java_com_nds_core_epg_system_SystemManagerImpl_natInitiateSoftwareDownload

#define NATSYSTEM_natGetITVExitConflictInfo	\
	Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetITVExitConflictInfo

#define NATSYSTEM_natIsITVUrlTriggerPending    \
        Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natIsITVUrlTriggerPending

#define NATSYSTEM_natIsResetEMMReceived    \
        Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natIsResetEMMReceived

#define NATSYSTEM_natSetDigitalMuteStatus    \
        Java_com_nds_core_epg_system_AudioControlImpl_natSetDigitalMuteStatus

#define NATSYSTEM_natGetDigitalMuteStatus    \
        Java_com_nds_core_epg_system_AudioControlImpl_natGetDigitalMuteStatus

#define NATSYSTEM_natSnoozeLowBatteryStatusReminder	\
		Java_com_nds_core_epg_system_RemoteTVControlImpl_natSnoozeLowBatteryStatusReminder

#define NATSYSTEM_natGetCurrentRCUBatteryStatus		\
		Java_com_nds_core_epg_system_RemoteTVControlImpl_natGetCurrentRCUBatteryStatus

#define NATSYSTEM_natSetRCUBatteryStatusCallBack		\
		Java_com_nds_core_epg_system_SystemManagerImpl_natSetRCUBatteryStatusCallBack

#define NATSYSTEM_natSetDefaultHourGlass    \
        Java_com_nds_core_epg_system_DisplayControlImpl_natSetDefaultHourGlass

#define NATSYSTEM_natRestoreAudioMuteStatus		\
		Java_com_nds_core_epg_system_SystemManagerImpl_natRestoreAudioMuteStatus

#define NATSYSTEM_natStoreAudioMuteStatus		\
		Java_com_nds_core_epg_system_SystemManagerImpl_natStoreAudioMuteStatus

#ifdef FEATURE_CALLER_ID_SUPPORT
/* Caller ID */
#define NATSYSTEM_natSetCallerIDDetailsCallback		\
		Java_com_nds_core_epg_system_SystemManagerImpl_natSetCallerIDDetailsCallback

#define NATSYSTEM_natSetModemLineStatusCallback		\
		Java_com_nds_core_epg_system_SystemManagerImpl_natSetModemLineStatusCallback

#define NATSYSTEM_natGetCallerIDDetailsInfo		\
		Java_com_nds_core_epg_system_CallerIDDetailsInfoImpl_natGetCallerIDDetailsInfo

#define NATSYSTEM_natGetModemLineStatusInfo		\
		Java_com_nds_core_epg_system_ModemLineStatusInfoImpl_natGetModemLineStatusInfo
#endif /* FEATURE_CALLER_ID_SUPPORT */
#define NATSYSTEM_natDisplayAlphaNumericString				\
		Java_com_nds_core_epg_system_LedDisplayControlImpl_natDisplayAlphaNumericString

#define NATSYSTEM_natSetTransitionState			\
		Java_com_nds_core_epg_system_LedDisplayControlImpl_natSetTransitionState

#define NATSYSTEM_natDisplayCurrentTime		\
		Java_com_nds_core_epg_system_LedDisplayControlImpl_natDisplayCurrentTime

#define NATSYSTEM_natDisplayBlank 		\
		Java_com_nds_core_epg_system_LedDisplayControlImpl_natDisplayBlank



#define NATSYSTEM_natSetSoftwareDownloadCallback	\
		Java_com_nds_core_epg_system_SystemManagerImpl_natSetSoftwareDownloadCallback

#define NATSYSTEM_natSetSiMonitoringCallback	\
		Java_com_nds_core_epg_system_SystemManagerImpl_natSetSiMonitoringCallback

#define NATSYSTEM_natEnableSiMonitoring  \
		Java_com_nds_core_epg_system_SystemManagerImpl_natEnableSiMonitoring

#define NATSYSTEM_natSetUserMonitoringCallback \
		Java_com_nds_core_epg_system_SystemManagerImpl_natSetUserMonitoringCallback

#define NATSYSTEM_natGetUserMonitoringOperatingMode \
		Java_com_nds_core_epg_system_SystemManagerImpl_natGetUserMonitoringOperatingMode

#define NATSYSTEM_natSetUserMonitoringOperatingMode \
		Java_com_nds_core_epg_system_SystemManagerImpl_natSetUserMonitoringOperatingMode

#define NATSYSTEM_natGetSoftwareVersionOnAir	\
		Java_com_nds_core_epg_system_SystemManagerImpl_natGetSoftwareVersionOnAir

#define NATSYSTEM_natGetClientProfile	\
		Java_com_nds_core_epg_system_ClientProfileImpl_natGetClientProfile

#define NATSYSTEM_natEnableNativeMethodProfiling		\
	Java_com_nds_core_epg_system_SystemManagerImpl_natEnableNativeMethodProfiling

#define NATSYSTEM_natGetThirdPartySWInfo		\
	Java_com_nds_core_epg_system_SystemManagerImpl_natGetThirdPartySWInfo

#define NATSYSTEM_natInitiateThirdPartySWDownload		\
	Java_com_nds_core_epg_system_SystemManagerImpl_natInitiateThirdPartySWDownload

#define NATSYSTEM_natIsThirdPartySWDownloadRequired		\
	Java_com_nds_core_epg_system_SystemManagerImpl_natIsThirdPartySWDownloadRequired

#define NATSYSTEM_natSetFrontPanelAlignmentType		\
		Java_com_nds_core_epg_system_FrontPanelDisplayControlImpl_natSetAlignmentType

#define NATSYSTEM_natSetFrontPanelChannelNumber		\
		Java_com_nds_core_epg_system_FrontPanelDisplayControlImpl_natSetChannelNumber

#define NATSYSTEM_natSetFrontPanelChannelNumberFromPseudoChannel	\
		Java_com_nds_core_epg_system_FrontPanelDisplayControlImpl_natSetChannelNumberFromPseudoChannel

#define NATSYSTEM_natFrontPanelDisplayAlphaNumericString		\
		Java_com_nds_core_epg_system_FrontPanelDisplayControlImpl_natDispalyAlphaNumericString

#define NATSYSTEM_natSetFrontPanelDisplayIndicator		\
		Java_com_nds_core_epg_system_FrontPanelDisplayControlImpl_natSetFrontPanelIndicator

#define NATSYSTEM_natSetFrontPanelTransitionState		\
		Java_com_nds_core_epg_system_FrontPanelDisplayControlImpl_natSetTransitionState

#define NATSYSTEM_natSetFrontPanelAlphanumericTimeoutString		\
		Java_com_nds_core_epg_system_FrontPanelDisplayControlImpl_natSetAlphanumericTimeoutString

#define NATSYSTEM_natFrontPanelDisplayCurrentTime		\
		Java_com_nds_core_epg_system_FrontPanelDisplayControlImpl_natDisplayCurrentTime

#define NATSYSTEM_natFrontPanelDisplayBlank		\
		Java_com_nds_core_epg_system_FrontPanelDisplayControlImpl_natDisplayBlank

#define NATSYSTEM_natFrontPanelDisplayItems \
        Java_com_nds_core_epg_system_FrontPanelDisplayControlImpl_natDisplayItems

#define NATSYSTEM_natGetStandbyDisplay \
        Java_com_nds_core_epg_system_FrontPanelDisplayControlImpl_natGetStandbyDisplay

#define NATSYSTEM_natSetStandbyDisplay  \
        Java_com_nds_core_epg_system_FrontPanelDisplayControlImpl_natSetStandbyDisplay

#define NATSYSTEM_natSetFrontPanelTransitionStateListenerCallback		\
		Java_com_nds_core_epg_system_FrontPanelDisplayControlImpl_natSetFrontPanelTransitionStateListenerHandlerCallback

#define NATSYSTEM_natVerifySecondaryPassword    \
        Java_com_nds_core_epg_system_SecondaryPinControlImpl_natVerifyPassword

#define NATSYSTEM_natIsDefaultSecondaryPassword    \
        Java_com_nds_core_epg_system_SecondaryPinControlImpl_natIsDefaultPassword
#ifdef FEATURE_PASSIVE_STANDBY
#define NATSYSTEM_natGetSTBStartUpCause	\
	Java_com_nds_core_epg_system_SystemManagerImpl_natGetSTBStartUpCause

#endif

#ifdef FEATURE_TELETEXT_MAGAZINE_DECODER
#define NATSYSTEM_natSetTeletextStatusListenerCallback  \
    Java_com_nds_core_epg_system_SystemManagerImpl_natSetTeletextStatusListenerCallback
#endif

#define NATSYSTEM_natStopAppLaunch \
        Java_com_nds_core_epg_system_SystemManagerImpl_natStopAppLaunch

#define NATSYSTEM_natSetAppLaunchConfirmationCallback \
        Java_com_nds_core_epg_system_SystemManagerImpl_natSetAppLaunchConfirmationCallback

#define NATSYSTEM_natSetPmmListenerCallback \
Java_com_nds_core_epg_system_pmm_PmmManagerImpl_natSetPmmListenerCallback

#define NATSYSTEM_natSetPmmListenerReturnValue \
Java_com_nds_core_epg_system_pmm_PmmManagerImpl_natSetPmmListenerReturnValue


#ifdef FEATURE_XTV_TWO_STEP_INIT
#define NATSYSTEM_natSetSystemStateChangeListenerCallback		\
	Java_com_nds_core_epg_system_SystemManagerImpl_natSetSystemStateChangeListenerCallback

#define NATSYSTEM_natGetSystemState		\
	Java_com_nds_core_epg_system_SystemManagerImpl_natGetSystemState
#define NATSYSTEM_natEnablePVRMode		\
	Java_com_nds_core_epg_system_SystemManagerImpl_natEnablePVRMode
#endif /*FEATURE_XTV_TWO_STEP_INIT*/

#define NATSYSTEM_natGetFrontEndConfiguration    \
        Java_com_nds_core_epg_system_SystemManagerImpl_natGetFrontEndConfiguration

#define NATSYSTEM_natSetFrontEndConfiguration    \
        Java_com_nds_core_epg_system_SystemManagerImpl_natSetFrontEndConfiguration

#define NATSYSTEM_natGetCachedTriggerUrl    \
        Java_com_nds_core_epg_system_SystemManagerImpl_natGetCachedTriggerUrl


#define NATSYSTEM_natSetTransientDisplayFormat                             \
        Java_com_nds_core_epg_system_VideoControlImpl_natSetTransientDisplayFormat

#define NATSYSTEM_natGetTransientDisplayFormat                             \
        Java_com_nds_core_epg_system_VideoControlImpl_natGetTransientDisplayFormat

#ifdef FEATURE_PLUGGABLE_DEVICE

#define NATSYSTEM_natGetDeviceType		\
	Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetDeviceType

#define NATSYSTEM_natGetStorageDevice		\
	Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetStorageDevice

#define NATSYSTEM_natGetDevice		\
	Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetDevice
#define NATSYSTEM_natGetWifiDevice      \
    Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetWifiDevice

#endif /* FEATURE_PLUGGABLE_DEVICE */

#define NATSYSTEM_natRequestSystemStatus									\
	Java_com_nds_core_epg_system_SystemManagerImpl_natRequestSystemStatus

#ifdef FEATURE_PROMO_EX_SUPPORT

#define NATSYSTEM_natSetPromoUpdateListenerCallback     \
	Java_com_nds_core_epg_system_promo_PromoManagerImpl_natSetPromoListenerCallback

#define NATSYSTEM_natGetIPortalURL     \
	Java_com_nds_core_epg_system_promo_PromoManagerImpl_natGetIPortalURL

#define NATSYSTEM_natGetServicePromoURL     \
	Java_com_nds_core_epg_system_promo_PromoManagerImpl_natGetServicePromoURL

#define NATSYSTEM_natGetEPGPromoListSize     \
	Java_com_nds_core_epg_system_promo_PromoManagerImpl_natGetEPGPromoListSize

#define NATSYSTEM_natGetEPGPromoAtIndex     \
	Java_com_nds_core_epg_system_promo_EPGPromoListImpl_natGetEPGPromoAtIndex

#define NATSYSTEM_natGetMaxNumberOfPosterPromos    \
    Java_com_nds_core_epg_system_promo_PosterPromoListImpl_natGetMaxNumberOfPosterPromos

#define NATSYSTEM_natGetPosterPath     \
    Java_com_nds_core_epg_system_promo_PosterPromoImpl_natGetPosterPath

#define NATSYSTEM_natGetPortalURL     \
    Java_com_nds_core_epg_system_promo_PosterPromoImpl_natGetPortalURL

#endif /* FEATURE_PROMO_EX_SUPPORT */

#define NATSYSTEM_natStartPinEntryBlockTimer                                \
	Java_com_nds_core_epg_system_SystemManagerImpl_natStartPinEntryBlockTimer

#define NATSYSTEM_natSetPinEntryBlockStatusEventCallback                    \
    Java_com_nds_core_epg_system_SystemManagerImpl_natSetPinEntryBlockStatusEventCallback

#define NATSYSTEM_natGetITVExitDeviceStatusInfo		\
	Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetITVExitDeviceStatusInfo

#define NATSYSTEM_natGetNoOfVideoOutputGroups		\
    Java_com_nds_core_epg_system_VideoControlImpl_natGetNoOfVideoOutputGroups

#define NATSYSTEM_natGetVideoOutputGroups			\
    Java_com_nds_core_epg_system_VideoControlImpl_natGetVideoOutputGroups

#ifdef FEATURE_HDSUPPORT
#define NATSYSTEM_natSetActiveOutputPorts		\
    Java_com_nds_core_epg_system_VideoControlImpl_natSetActiveOutputPorts

#define NATSYSTEM_natGetActiveOutputPorts		\
    Java_com_nds_core_epg_system_VideoControlImpl_natGetActiveOutputPorts
#endif /* FEATURE_HDSUPPORT */
#define NATSYSTEM_natSetPreferredAspectRatioDisplayFormat		\
	Java_com_nds_core_epg_system_VideoOutputGroupImpl_natSetPreferredAspectRatioDisplayFormat

#define NATSYSTEM_natSetTransientAspectRatioDisplayFormat		\
	Java_com_nds_core_epg_system_VideoOutputGroupImpl_natSetTransientAspectRatioDisplayFormat

#define NATSYSTEM_natGetCurrentAspectRatio			\
	Java_com_nds_core_epg_system_VideoOutputGroupImpl_natGetCurrentAspectRatio

#define NATSYSTEM_natStoreVideoOutputGroupSettings		\
	Java_com_nds_core_epg_system_VideoOutputGroupImpl_natStoreVideoOutputGroupSettings

#define NATSYSTEM_natGetCurrentDisplayFormat		\
	Java_com_nds_core_epg_system_VideoOutputGroupImpl_natGetCurrentDisplayFormat

#define NATSYSTEM_natSetFullScreenOSDState  \
    Java_com_nds_core_epg_system_SystemManagerImpl_natSetFullScreenOSDState

#ifdef FEATURE_STEREOSCOPIC_3D_SUPPORT
#define NATSYSTEM_natGetOutputRenderingMode     \
        Java_com_nds_core_epg_system_SystemManagerImpl_natGetOutputRenderingMode

#define NATSYSTEM_natSetOutputRenderingMode     \
        Java_com_nds_core_epg_system_SystemManagerImpl_natSetOutputRenderingMode
#endif /* FEATURE_STEREOSCOPIC_3D_SUPPORT */

#define NATSYSTEM_natGetStorageDevicecapacityforPVR \
    Java_com_nds_core_epg_system_ClientProfileImpl_natGetStorageDevicecapacityforPVR

#define NATSYSTEM_natGetWhiteListedDeviceListSize \
    Java_com_nds_core_epg_system_ClientProfileImpl_natGetWhiteListedDeviceListSize

#define NATSYSTEM_natGetWhiteListedDeviceList \
  Java_com_nds_core_epg_system_ClientProfileImpl_natGetWhiteListedDeviceList


#define NATSYSTEM_natSetSystemConfig   \
    Java_com_nds_core_epg_system_SystemManagerImpl_natSetSystemConfig

#define NATSYSTEM_natSetTimeUpdateCallback \
    Java_com_nds_core_epg_system_SystemManagerImpl_natSetTimeUpdateCallback

#define NATSYSTEM_natIsTimeAvailable \
    Java_com_nds_core_epg_system_SystemManagerImpl_natIsTimeAvailable

#define NATSYSTEM_natSetAMSData  \
    Java_com_nds_core_epg_system_SystemManagerImpl_natSetAMSData

#define NATSYSTEM_natInitiateAMSImmediateCallback  \
    Java_com_nds_core_epg_system_SystemManagerImpl_natInitiateAMSImmediateCallback

#define NATSYSTEM_natGetClientEnhancedKeyConfig   \
    Java_com_nds_core_epg_system_ClientProfileImpl_natGetClientEnhancedKeyConfig

#define NATSYSTEM_natGetClientPersonalBitInfoByFeature   \
    Java_com_nds_core_epg_system_ClientProfileImpl_natGetClientPersonalBitInfoByFeature

#define NATSYSTEM_natGetClientCnrInfo   \
    Java_com_nds_core_epg_system_ClientProfileImpl_natGetClientCnrInfo	
	
#ifdef FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT
#define NATSYSTEM_natGetRemoteActionSourceAndType \
    Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetRemoteActionSourceAndType

#endif /* FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT */

#define NATSYSTEM_natGetPPCInfo  \
    Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetPPCInfo

#define NATSYSTEM_natIsAppLaunchAllowed \
    Java_com_nds_core_epg_system_SystemManagerImpl_natIsAppLaunchAllowed

#define NATSYSTEM_natGetClientMaxNumStoredONS \
    Java_com_nds_core_epg_system_ClientProfileImpl_natGetClientMaxNumStoredONS

#define NATSYSTEM_natGetFrontEndTypes  \
    Java_com_nds_core_epg_system_ClientProfileImpl_natGetFrontEndTypes

#define NATSYSTEM_natGetAppMenuBlockState \
    Java_com_nds_core_epg_system_ApplicationMenuConfigImpl_natGetAppMenuBlockState

#define NATSYSTEM_natSetAppMenuBlockState \
    Java_com_nds_core_epg_system_ApplicationMenuConfigImpl_natSetAppMenuBlockState

#define NATSYSTEM_natGetBlockMenuItemListSize \
    Java_com_nds_core_epg_system_BlockMenuItemListImpl_natGetBlockMenuItemListSize

#define NATSYSTEM_natGetBlockMenuItemList \
    Java_com_nds_core_epg_system_BlockMenuItemListImpl_natGetBlockMenuItemList

#define NATSYSTEM_natSetAppMenuConfigStateCallback \
    Java_com_nds_core_epg_system_SystemManagerImpl_natSetAppMenuConfigStateCallback

#define NATSYSTEM_natResetCumulativeSpendingBalance         \
    Java_com_nds_core_epg_system_VideoGuardControlImpl_natResetCumulativeSpendingBalance

#ifdef FEATURE_OPEN_RG_SUPPORTED

#define NATSYSTEM_natEnableResidentialGateway \
    Java_com_nds_core_epg_system_SystemManagerImpl_natEnableResidentialGateway

#endif /* FEATURE_OPEN_RG_SUPPORTED */

#define NATSYSTEM_natGetDisplayTimeFormat \
    Java_com_nds_core_epg_system_ClientProfileImpl_natGetDisplayTimeFormat

#define NATSYSTEM_natSetCustomService \
    Java_com_nds_core_epg_system_SystemManagerImpl_natSetCustomService

#define NATSYSTEM_natGetCustomService \
    Java_com_nds_core_epg_system_SystemManagerImpl_natGetCustomService

#define NATSYSTEM_natGetLocator \
    Java_com_nds_core_epg_system_CustomServiceImpl_natGetLocator

#define NATSYSTEM_natSetBoxPurchaseMode \
    Java_com_nds_core_epg_system_SystemManagerImpl_natSetBoxPurchaseMode

#define NATSYSTEM_natGetBoxPurchaseMode \
    Java_com_nds_core_epg_system_SystemManagerImpl_natGetBoxPurchaseMode

#define NATSYSTEM_natGetMaxSatCrDevices \
	Java_com_nds_core_epg_system_ClientProfileImpl_natGetMaxSatCrDevices

#define NATSYSTEM_natGetNetworkInformationListSize \
	Java_com_nds_core_epg_system_ClientProfileImpl_natGetNetworkInformationListSize

#define NATSYSTEM_natSetPassiveStandbyStateCallback \
    Java_com_nds_core_epg_system_SystemManagerImpl_natSetPassiveStandbyStateCallback


#define NATSYSTEM_natGetNetworkInformationList \
	Java_com_nds_core_epg_system_ClientProfileImpl_natGetNetworkInformationList
#define NATSYSTEM_natGetLnbConfigArray \
        Java_com_nds_core_epg_system_ClientProfileImpl_natGetLnbConfigArray

#define NATSYSTEM_natGetClientBouquetOffsetForHybrid \
	Java_com_nds_core_epg_system_ClientProfileImpl_natGetClientBouquetOffsetForHybrid

#define NATSYSTEM_natSetMediaServerSettings \
    Java_com_nds_core_epg_system_SystemManagerImpl_natSetMediaServerSetting

#define NATSYSTEM_natGetMediaServerSettings \
    Java_com_nds_core_epg_system_SystemManagerImpl_natGetMediaServerSetting

#define NATSYSTEM_natSetRecommendationSettings \
    Java_com_nds_core_epg_system_SystemManagerImpl_natSetRecommendationSettings

#define NATSYSTEM_natGetRecommendationSettings \
    Java_com_nds_core_epg_system_SystemManagerImpl_natGetRecommendationSettings

#define NATSYSTEM_natGetDefaultPrimeTimeConfig \
    Java_com_nds_core_epg_system_SystemManagerImpl_natGetDefaultPrimeTimeConfig

#define NATSYSTEM_natConnectToMediaGateway \
    Java_com_nds_core_epg_system_SystemManagerImpl_natConnectToMediaGateway

#define NATSYSTEM_natGetEngineType \
    Java_com_nds_core_epg_system_SystemManagerImpl_natGetEngineType

#define NATSYSTEM_natGetUPNPStatus \
    Java_com_nds_core_epg_system_SystemManagerImpl_natGetUPNPStatus

#define NATSYSTEM_natSetUPNPStatusCallback \
    Java_com_nds_core_epg_system_SystemManagerImpl_natSetUPNPStatusCallback

#define NATSYSTEM_natEnableAudioSync     \
    Java_com_nds_core_epg_system_SystemManagerImpl_natEnableAudioSync

#define NATSYSTEM_natCompressZlib        \
    Java_com_nds_core_epg_system_SystemManagerImpl_natCompressZlib


#define NATSYSTEM_natSetStartupServEnableStatus   \
    Java_com_nds_core_epg_system_SystemManagerImpl_natSetStartupServEnableStatus

#define NATSYSTEM_natGetStartupServEnableStatus   \
    Java_com_nds_core_epg_system_SystemManagerImpl_natGetStartupServEnableStatus

#define NATSYSTEM_natGetSourceConnFrontEndType \
    Java_com_nds_core_epg_system_ClientProfileImpl_natGetSourceConnFrontEndType

#define NATSYSTEM_natGetBootUpOSDResolution \
    Java_com_nds_core_epg_system_ClientProfileImpl_natGetBootUpOSDResolution

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
#define NATSYSTEM_natResetSourceConnFrontEndType \
    Java_com_nds_core_epg_system_SystemManagerImpl_natResetSourceConnFrontEndType
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */

#define NATSYSTEM_natEnablePrimeTimeFeature     \
        Java_com_nds_core_epg_system_SystemManagerImpl_natEnablePrimeTimeFeature

#define NATSYSTEM_natIsPrimeTimeFeatureEnabled     \
        Java_com_nds_core_epg_system_SystemManagerImpl_natIsPrimeTimeFeatureEnabled

#define NATSYSTEM_natEnablePIPAutoLaunch  \
        Java_com_nds_core_epg_system_SystemManagerImpl_natEnablePIPAutoLaunch


#define NATSYSTEM_natIsPIPAutoLaunchEnabled     \
        Java_com_nds_core_epg_system_SystemManagerImpl_natIsPIPAutoLaunchEnabled


#define NATSYSTEM_natGetItvExitTimerInfo \
    Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetItvExitTimerInfo

#define NATSYSTEM_natDeleteSTBCache \
    Java_com_nds_core_epg_system_SystemManagerImpl_natDeleteSTBCache

#define NATSYSTEM_natGetSupportedSATCRDevicesId  \
    Java_com_nds_core_epg_system_ClientProfileImpl_natGetSupportedSATCRDevicesId

#define NATSYSTEM_natSetEulaSettings \
    Java_com_nds_core_epg_system_SystemManagerImpl_natSetEulaSettings

#define NATSYSTEM_natGetEulaSettings \
    Java_com_nds_core_epg_system_SystemManagerImpl_natGetEulaSettings
    
#ifdef FEATURE_TIME_BASED_BLOCK
#define NATSYSTEM_natGetTimeBasedMasterLockState \
    Java_com_nds_core_epg_system_SystemManagerImpl_natGetTimeBasedMasterLockState
#endif    

#ifdef FEATURE_PERIODIC_REBOOT
#define NATSYSTEM_natSetPeriodicRebootCallback \
   Java_com_nds_core_epg_system_SystemManagerImpl_natSetPeriodicRebootCallback

#define NATSYSTEM_natSetPeriodicRebootControlStatus               \
        Java_com_nds_core_epg_system_SystemManagerImpl_natSetPeriodicRebootControlStatus
#endif /*FEATURE_PERIODIC_REBOOT*/

#endif /*_NAT_SYSTEM_H_*/

