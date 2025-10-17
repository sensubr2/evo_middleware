/*************************************************************************
*
*  Project Name        : VMEngine
*  Task/Module Name    : Native part of Genie test
*  File Name           : natgeniesupport.h
*  Author              : Basawaraj P
*  Originated          : 06/05/2014
*
*  Description         : Header file to support Genie test.
*
**************************************************************************/

#ifndef _NAT_GENIESUPPORT_H_
#define _NAT_GENIESUPPORT_H_

#ifdef FEATURE_GENIE_SUPPORT

typedef enum _SELF_POST_EVENT
{
    SELF_POST_ITV_KEY_PRESS = 0x300,
    SELF_POST_ITV_THERMAL_STATE_CHANGE,
    SELF_POST_ITV_FORCE_TUNE,
    SELF_POST_ITV_AUTO_STANDBY_WARNING,
    SELF_POST_ITV_CONFLICT,
    SELF_POST_ITV_REMINDER,
    SELF_POST_ITV_BOOK_FROM_ITV,
    SELF_POST_ITV_HDD_POWER_STATE_CHANGE,
    SELF_POST_ITV_REMINDER_AUTO_TUNE,
    SELF_POST_ITV_RECORDED_EOF_EXIT,
    SELF_POST_ITV_USER_MONITORING_TIMER_EXPIRED,
    SELF_POST_ITV_USER_MONITORING_EMM_RECEIVED,
    SELF_POST_ITV_SI_MONITORING_TIMER_EXPIRED,
    SELF_POST_ITV_DEVICE_ATTACHED,
    SELF_POST_ITV_DEVICE_DETACHED,
    SELF_POST_ITV_STOP_PLAYBACK,
    SELF_POST_ITV_UNKNOWN,
    SELF_POST_ITV_STANDBY,
    SELF_POST_ITV_SIGNAL_LOSS,
    SELF_POST_ITV_OVER_AIR_MESSAGE,
    SELF_POST_ITV_CARD_STATUS,
    SELF_POST_ITV_VIEWING_PROBLEM,
    SELF_POST_ITV_PROFILE_VIEWING_BLOCKED,
    SELF_POST_ITV_REMOTE_ACTION,
    SELF_POST_ITV_ITV_EXIT_REASON_PPC,
    SELF_POST_ITV_TIME_BASED_BLOCKED

}SELF_POST_EVENT;

typedef struct _JNI_GENIE_USERIO_KEY
{
	jint deviceType;
	jint keyValue;
	jint keyType;
} JNI_GENIE_USERIO_KEY;

typedef struct _JNI_GENIE_RF_FRONTEND
{
	jint deviceType;
	jint deviceNo;
	jint tunerMode;
	jint event;
} JNI_GENIE_RF_FRONTEND;


#ifndef FEATURE_STANDARD_JNI
typedef JNI_GENIE_USERIO_KEY * JNI_GENIE_USERIO_KEY_REF;
typedef JNI_GENIE_RF_FRONTEND * JNI_GENIE_RF_FRONTEND_REF;
#else
typedef jobject JNI_GENIE_USERIO_KEY_REF;
typedef jobject JNI_GENIE_RF_FRONTEND_REF;
#endif

typedef struct _JNI_GENIE_MEDIA_CONN_DETAILS
{
    jint frontEndDeviceType;
} JNI_GENIE_MEDIA_CONN_DETAILS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_GENIE_MEDIA_CONN_DETAILS * JNI_GENIE_MEDIA_CONN_DETAILS_REF;
#else
typedef jobject JNI_GENIE_MEDIA_CONN_DETAILS_REF;
#endif


#define NATGENIESUPPORT_natSetEthernetConnectionState   \
        Java_com_nds_core_epg_geniesupport_GenieSupportImpl_natSetEthernetConnectionState

#define NATGENIESUPPORT_natGenieSelfPost    \
        Java_com_nds_core_epg_geniesupport_GenieSupportImpl_natGenieSelfPost

#define NATGENIESUPPORT_natSetUserIOKey \
        Java_com_nds_core_epg_geniesupport_GenieSupportImpl_natSetUserIOKey

#define NATGENIESUPPORT_natBlockUnblockExternalKeys \
        Java_com_nds_core_epg_geniesupport_GenieSupportImpl_natBlockUnblockExternalKeys

#define NATGENIESUPPORT_natSaveCurrentTime \
        Java_com_nds_core_epg_geniesupport_GenieSupportImpl_natSaveCurrentTime


#define NATGENIESUPPORT_natSetRfFrontEnd    \
        Java_com_nds_core_epg_geniesupport_GenieSupportImpl_natSetRfFrontEnd

#define NATGENIESUPPORT_natSetUserQuotaPercentage   \
        Java_com_nds_core_epg_geniesupport_GenieSupportImpl_natSetUserQuotaPercentage

#define NATGENIESUPPORT_natSetHdmiStatus    \
        Java_com_nds_core_epg_geniesupport_GenieSupportImpl_natSetHdmiStatus

#define NATGENIESUPPORT_natSetUsbStatus     \
        Java_com_nds_core_epg_geniesupport_GenieSupportImpl_natSetUsbStatus

#define NATGENIESUPPORT_natSetSmartCardStatus	\
		Java_com_nds_core_epg_geniesupport_GenieSupportImpl_natSetSmartCardStatus
		
#define NATGENIESUPPORT_natRFRemoteSetBatteryLevel	\
		Java_com_nds_core_epg_geniesupport_GenieSupportImpl_natRFRemoteSetBatteryLevel
		
#define NATGENIESUPPORT_natGetMediaConnectionDetails	\
		Java_com_nds_core_epg_geniesupport_GenieSupportImpl_natGetMediaConnectionDetails

#define NATGENIESUPPORT_natgetCmafTestAutomationServerAddress	\
        Java_com_nds_core_epg_geniesupport_GenieSupportImpl_natgetCmafTestAutomationServerAddress

		
#define NATGENIESUPPORT_natgetSubtitleStatus	\
		Java_com_nds_core_epg_geniesupport_GenieSupportImpl_natgetSubtitleStatus
		
#define NATGENIESUPPORT_natsetHousekeepingConfig	\
			Java_com_nds_core_epg_geniesupport_GenieSupportImpl_natsetHousekeepingConfig

#define NATGENIESUPPORT_natgetEnvValue   \
           Java_com_nds_core_epg_geniesupport_GenieSupportImpl_natgetEnvValue

#endif /* FEATURE_GENIE_SUPPORT */

#endif /* _NAT_GENIESUPPORT_H_ */
