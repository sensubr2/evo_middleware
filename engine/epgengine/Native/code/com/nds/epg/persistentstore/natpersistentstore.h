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
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of Persistent Store Module              *
*  File Name           :  NatPersistentStore.h                                *
*  Author              :  Raghu G                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with various EPG module           *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.19  $$Author:   pramodk  $$Date:   Jul 05 2007 21:22:04  $ *
*                                                                             *
******************************************************************************/

#ifndef _NAT_PERSISTENCESTORE_H_
#define _NAT_PERSISTENCESTORE_H_

/* Pesistent Store Exception IDs */
#define JNI_NVRAM_GET_FAILED                                            (1)
#define JNI_NVRAM_SET_FAILED                                            (2)
#define JNI_NVRAM_INVALID_DATA                                          (3)
#define JNI_OPERATION_FAILED                                            (4)
#define JNI_NVRAM_UNDEFINED                                             (5)
#define JNI_IP_OPERATION_FAILED_INTERFACE_NOT_OPEN                      (6)
#define JNI_IP_OPERATION_FAILED_FEATURE_NOT_SUPPORTED_FOR_INTERFACE     (7)
#define JNI_IP_OPERATION_FAILED_NO_NETWORK_PARAMETERS                   (8)
#define JNI_IP_OPERATION_FAILED_INVALID_IP_ADDRESS					(9)
#define JNI_IP_OPERATION_FAILED_INVALID_SUBNET_MASK					(10)
#define JNI_IP_OPERATION_FAILED_INVALID_GATEWAY						(11)

/* JNI Structures corresponding to the Java Objects */

/* AudioControl object  */
typedef struct _JNI_AUDIO_CONTROL
{
    jobjectArray    prefAudioLang;     /* String that represents the preferred audio language */
    jint            commitMask;        /* Commit Mask */
    jint            muteEnabled;       /* Mute enabled or disabled */
    jint            volume;            /* Volume level in RAM */
	jint            defaultDelay;      /* Default audiodelay */
    jint            defaultVolume;     /* Default volume level in NVRAM */
	jint            audioRouting;      /*audio routing value in NVRAM */
    jint            audioDeviceType;     /* Default volume level in NVRAM */
	jint			inputAudioPreference;	/* input audio preference in NVRAM */
} JNI_AUDIO_CONTROL;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_AUDIO_CONTROL* JNI_AUDIO_CONTROL_REF;
#else
typedef jobject JNI_AUDIO_CONTROL_REF;
#endif

typedef struct _JNI_LNB_CONNECTION_CONFIG
{
    jint lnbConnectionType;
    jboolean areTunersLoopedThrough;
}JNI_LNB_CONNECTION_CONFIG;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_LNB_CONNECTION_CONFIG* JNI_LNB_CONNECTION_CONFIG_REF;
#else
typedef jobject JNI_LNB_CONNECTION_CONFIG_REF;
#endif


#ifdef FEATURE_AUTO_STANDBY
/* AustStandbyControl object  */
typedef struct _JNI_AUTO_STANDBY_CONTROL
{
	jstring	operatingStartTime;	/* Auto standby operating period start time     */
	jstring	operatingEndTime;	/* Auto standby operating period end time */
	jint		autoStandbyMode;	/* Auto standby enabled or disabled */
	jint		warningPeriod;	/* Auto standby warning period */
	jint		inactivePeriod;	/* Auto standby inactive period */

} JNI_AUTO_STANDBY_CONTROL;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_AUTO_STANDBY_CONTROL* JNI_AUTO_STANDBY_CONTROL_REF;
#else
typedef jobject JNI_AUTO_STANDBY_CONTROL_REF;
#endif
#endif /* FEATURE_AUTO_STANDBY */

/* LocaleControl object */
typedef struct _JNI_LOCALE_CONTROL
{
    jstring boxLanguage;    /* Default Box Language */
    jint    timeZoneOffset;    /* Local Time zone  */
    jint    regionID;          /* The region ID    */
} JNI_LOCALE_CONTROL;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_LOCALE_CONTROL* JNI_LOCALE_CONTROL_REF;
#else
typedef jobject JNI_LOCALE_CONTROL_REF;
#endif

#ifdef FEATURE_PSTN_CALLBACK
/* ModemControl object  */
typedef struct _JNI_MODEM_CONTROL
{
    jbyteArray  prefix;			/* Character entered as the number to send before the telephone number   */
    jbyteArray  phoneNumber;		/* Modem Phone Number */
    jint        waitTime;          /* Wait time        */
    jint        lossTime;          /* Loss time        */
    jint        detectTime;        /* Detect time      */
    jint        modemSupported;    /* Is there a modem in the device  */
    jint        dialToneMode;      /* Type of dial tone - Pulse or tone or auto */
} JNI_MODEM_CONTROL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_MODEM_CONTROL* JNI_MODEM_CONTROL_REF;
#else
typedef jobject JNI_MODEM_CONTROL_REF;
#endif
#endif /* FEATURE_PSTN_CALLBACK */

/* OSD control */
typedef struct jni_osd_control
{
    jobject     recArea;
    jobjectArray     preferredDisplayLanguage;
    jstring     displayLanguage;
    jstring     caLanguage;
    jstring     customOSDLanguage;
    jint        commitMask;
    jint        channelBannerTimeSecs;
    jint        eventReminderNotificationTime;    
    jint        onScreenLanguages;
}   JNI_OSD_CONTROL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_OSD_CONTROL* JNI_OSD_CONTROL_REF;
#else
typedef jobject JNI_OSD_CONTROL_REF;
#endif
/* Screensaver control */
typedef struct jni_screensaver_settings
{
    jint isEnabled;
    jint timeoutDuration;
    jint screenSaverType;
    jint commitMask;
} JNI_SCREENSAVER_SETTINGS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SCREENSAVER_SETTINGS* JNI_SCREENSAVER_SETTINGS_REF;
#else
typedef jobject JNI_SCREENSAVER_SETTINGS_REF;
#endif

typedef struct _JNI_SD_OSD_AREA
{
    jint x;
    jint y;
    jint width;
    jint height;
}JNI_SD_OSD_AREA;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SD_OSD_AREA* JNI_SD_OSD_AREA_OBJREF;
#else
typedef jobject JNI_SD_OSD_AREA_OBJREF;
#endif

/* Video Control */

typedef struct _JNI_VIDEO_CONTROL
{
    jobjectArray    subtitleLang;                   /* Subtitle Language */
    jint            commitMask;                     /*Commit Mask*/
    jint            autoTuneBookedProgram;          /* Auto tune booked prog option     */
    jint            compositeVideoChannelMode;      /* channel-mode of the composite Video Output */
    jint            compositeVideoChannelNumber;    /* channel-number on which the composite Video Output */
    jint            compositeVideoSupported;        /* Value that determines if subtitle is required for same language audio */
    jint            urgentMailEnable;               /* Enable/Disable Urgent mail */
    jint            subtitleOnSameInputEnable;      /* Composite video ouput is supported or not    */
    jint            videoStandardType;				 /* For storing and getting Video Standard		*/
    jint            tvType;                         /*For Storing and Getting TVType*/
}   JNI_VIDEO_CONTROL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_VIDEO_CONTROL* JNI_VIDEO_CONTROL_REF;
#else
typedef jobject JNI_VIDEO_CONTROL_REF;
#endif
/* spending limit object */
typedef struct _JNI_SPENDING_LIMIT
{
    jstring     SpendingLimit; /* For storing spending limit string */
    jint        mantissa;      /* For storing mantissa */
    jint        exponent;      /* for storing the exponent */
}   JNI_SPENDING_LIMIT;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SPENDING_LIMIT* JNI_SPENDING_LIMIT_REF;
#else
typedef jobject JNI_SPENDING_LIMIT_REF;
#endif
/* VideoGuard Control */
typedef struct _JNI_VIDEOGUARD_CONTROL
{
    jobjectArray spendingLmt;     /* Spending Limit */
    jobject     timeBasedBlockConfig;
    jint        commitMask;
    jint        parentalRating;    /* Parental Rating */
    jint        passwordStatus;    /* Password Status */
}   JNI_VIDEOGUARD_CONTROL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_VIDEOGUARD_CONTROL* JNI_VIDEOGUARD_CONTROL_REF;
#else
typedef jobject JNI_VIDEOGUARD_CONTROL_REF;
#endif
/* user structure represents User Object*/
typedef struct _JNI_USER
{
    jobjectArray wishList;
    jstring userName;
    jobject favServiceList;
    jobject viewingTimeInfo;
    jint    userID;
    jint    surfMode;
	jint 	commitMask;
    jint    parentalRating;
}   JNI_USER;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_USER* JNI_USER_REF;
#else
typedef jobject JNI_USER_REF;
#endif

typedef struct _JNI_TIME_BASED_BLOCK_CONFIG
{
    jint  enabled;
    jint  blockMode;
    jint  recurrenceMode;
    jint  repeatDays;
    jint  startTime;
    jint  endTime;	
}JNI_TIME_BASED_BLOCK_CONFIG;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_TIME_BASED_BLOCK_CONFIG* JNI_TIME_BASED_BLOCK_CONFIG_REF;
#else
typedef jobject JNI_TIME_BASED_BLOCK_CONFIG_REF;
#endif

typedef struct _JNI_VIEWING_TIME_INFO
{
    jstring  startTime;
    jint  duration;
}JNI_VIEWING_TIME_INFO;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_VIEWING_TIME_INFO* JNI_VIEWING_TIME_INFO_REF;
#else
typedef jobject JNI_VIEWING_TIME_INFO_REF;
#endif

typedef struct _JNI_FAVLIST_LOCATOR
{
    jint channelNum;
    jint userID;
}JNI_FAVLIST_LOCATOR;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_FAVLIST_LOCATOR* JNI_FAVLIST_LOCATOR_REF;
#else
typedef jobject JNI_FAVLIST_LOCATOR_REF;
#endif

/* WISH LIST ITEM STRUCTURE */
typedef struct _JNI_WISH_LIST_ITEM
{
    /* locator object contains content and instance id */
    jobject locator;
}   JNI_WISH_LIST_ITEM;
/* WISH LIST ITEM REF */
#ifndef FEATURE_STANDARD_JNI
typedef JNI_WISH_LIST_ITEM* JNI_WISH_LIST_ITEM_REF;
#else
typedef jobject JNI_WISH_LIST_ITEM_REF;
#endif

/* jni structure for XtvControl Java Object */
typedef struct _JNI_XTV_CONTROL
{
    jobjectArray    pvrSubtitleLang;
    jobjectArray    pvrAudioLang;
    jint            commitMask;
    jint            rbDuration;
    jint            rbStartTime;
    jint            ledMode;
    jint            pvrAvgBitRate;
    jint            pvrCcEnabled;
    jint            numTuners;
    jint            pvrAllowedLatency;
    jint            pvrStartRecordGuardTime;
    jint            pvrEndRecordGuardTime;
}   JNI_XTV_CONTROL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_XTV_CONTROL* JNI_XTV_CONTROL_REF;
#else
typedef jobject JNI_XTV_CONTROL_REF;
#endif

/* jni structure for XtvDiskControl Java Object */
typedef struct _JNI_XTV_DISK_CONTROL
{
    jint            commitMask;
    jint            diskDelMode;
    jint            diskEventConflictNotifyTime;
}   JNI_XTV_DISK_CONTROL;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_XTV_DISK_CONTROL* JNI_XTV_DISK_CONTROL_REF;
#else
typedef jobject JNI_XTV_DISK_CONTROL_REF;
#endif

/* jni structure for PlaybackControl Java Object */
typedef struct _JNI_PLAYBACK_CONTROL
{
    jint    commitMask;
    jint    jumpOffsetDuration;
    jint    trickplayBannerTimeout;
}JNI_PLAYBACK_CONTROL;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_PLAYBACK_CONTROL* JNI_PLAYBACK_CONTROL_REF;
#else
typedef jobject JNI_PLAYBACK_CONTROL_REF;
#endif

/* jni structure for userbandConfig Object*/
typedef struct _JNI_USERBAND_CONFIG
{
    jint     userbandNumber;
    jint     userFrequency;
}JNI_USERBAND_CONFIG;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_USERBAND_CONFIG* JNI_USERBAND_CONFIG_REF;
#else
typedef jobject JNI_USERBAND_CONFIG_REF;
#endif
/* jni structure for Pin Control Object*/
typedef struct _JNI_PIN_CONTROL
{
    jint     defaultTriesLeft;
    jint     defaultTimeLeft;
    jint     triesLeft;
    jint     timeLeft;
    jbyte  commitMask;
}JNI_PIN_CONTROL;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_PIN_CONTROL* JNI_PIN_CONTROL_REF;
#else
typedef jobject JNI_PIN_CONTROL_REF;
#endif

typedef enum
	_JNI_SCART_STATUS {
		JNI_SCART_NVRAM_SET_FAILED = -20,
		JNI_SCART_UNSUPPORTED_OPERATION = -21,
		JNI_SCART_ILLEGAL_PARAMETER = -22
	}JNI_SCART_STATUS;

/* IPCONFIG Control */

typedef struct _JNI_IPCONFIG_CONTROL
{
    jbyteArray  address;         /* IP Address */
    jbyteArray  subnet;            /* Subnet Mask */
    jbyteArray  gateway;           /* Default Gateway */
    jbyteArray  priDNS;            /* DNS Server - Primary */
    jbyteArray  secDNS;            /* DNS Server - Secondary */
    jint        source;            /* IP Source */
    jint        ipVersion;           /* IP Version */
    jint        devType;           /* DeviceType */
}   JNI_IPCONFIG_CONTROL;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_IPCONFIG_CONTROL* JNI_IPCONFIG_CONTROL_REF;
#else
typedef jobject JNI_IPCONFIG_CONTROL_REF;
#endif

#if defined(FEATURE_SELECT_NETWORK_INTERFACE) || defined(FEATURE_DYNAMIC_RETURNPATH) || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
/* Returnpath configuration */
typedef struct _JNI_RETURNPATH_CONFIG
{
    jint        portIndex;           /* PortIndex*/
	jbyte       networkDeviceType;		  /* Device Type */
}   JNI_RETURNPATH_CONFIG;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_RETURNPATH_CONFIG* JNI_RETURNPATH_CONFIG_REF;
#else
typedef jobject JNI_RETURNPATH_CONFIG_REF;
#endif
#endif /* defined(FEATURE_SELECT_NETWORK_INTERFACE) || defined(FEATURE_DYNAMIC_RETURNPATH) || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)*/
/* NVRAM Version Info */
typedef struct _JNI_NVRAM_VERSION_INFO
{
    jint  prevFormatVersion;
    jint  prevUpdateVersion;
    jint  formatVersion;
    jint  updateVersion;
} JNI_NVRAM_VERSION_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_NVRAM_VERSION_INFO* JNI_NVRAM_VERSION_INFO_REF;
#else
typedef jobject JNI_NVRAM_VERSION_INFO_REF;
#endif
 typedef struct
    _JNI_OTHER_NETWORK_SERVICE_LIST_
    {
        /* For Vector */
        jint            capacityIncrement;
        jint            elementCount;
        jobjectArray    elementData;
        /* For ListIteratorImpl */
        jint            listIndex;
        jint            lastRet;
        /* For OtherNetworkServicesListImpl */
        jobject         filter;
        jint            userServiceListType;
        jint            listType;
        jint            size;
        jint            jListIndex;
        jint            jLastRet;
        jint            setFlag;
    }JNI_OTHER_NETWORK_SERVICE_LIST;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_OTHER_NETWORK_SERVICE_LIST* JNI_OTHER_NETWORK_SERVICE_LIST_REF;
#else
typedef jobject JNI_OTHER_NETWORK_SERVICE_LIST_REF;
#endif

typedef struct
    _JNI_SCART_CONTROL
    {
        jint        vcrScreenFormat;
        jint        tvScreenFormat;
        jint        vcrVideoFormat;
        jint        tvVideoFormat;
		jint 		commitMode;/*Commit Mask*/
    } JNI_SCART_CONTROL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SCART_CONTROL* JNI_SCART_CONTROL_REF;
#else
typedef jobject JNI_SCART_CONTROL_REF;
#endif
#ifdef FEATURE_IP_PDL
typedef struct
	_JNI_OCT_SERVER_INFORMATION
	{
		jstring serverName;
		jstring portNumber;
	}JNI_OCT_SERVER_INFORMATION;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_OCT_SERVER_INFORMATION* JNI_OCT_SERVER_INFORMATION_REF;
#else
typedef jobject JNI_OCT_SERVER_INFORMATION_REF;
#endif

#endif
#ifdef FEATURE_GIRGIT_1_0
typedef struct _JNI_THEME_INFO
{
    jint currentThemeID;
}JNI_THEME_INFO;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_THEME_INFO* JNI_THEME_INFO_REF;
#else
typedef jobject JNI_THEME_INFO_REF;
#endif

#endif
#ifdef FEATURE_PASSIVE_STANDBY
/* PassiveStandbyControl object  */
typedef struct _JNI_PSB_CONTROL
{
    jint passiveStandbyEnabled;
    jint duration; /* active to passive standby duration */
} JNI_PSB_CONTROL;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_PSB_CONTROL* JNI_PSB_CONTROL_REF;
#else
typedef jobject JNI_PSB_CONTROL_REF;
#endif
#endif /* FEATURE_PASSIVE_STANDBY */

typedef struct _JNI_MEDIA_CONTROL
{
    jint commitMask;
    jbyte delay;
} JNI_MEDIA_CONTROL;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_MEDIA_CONTROL* JNI_MEDIA_CONTROL_REF;
#else
typedef jobject JNI_MEDIA_CONTROL_REF;
#endif

typedef struct _JNI_EPG_SERVICE_LIST_INFO
{
    jobject criteria;
    jint	surfMode;
}JNI_EPG_SERVICE_LIST_INFO;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_EPG_SERVICE_LIST_INFO* JNI_EPG_SERVICE_LIST_INFO_REF;
#else
typedef jobject JNI_EPG_SERVICE_LIST_INFO_REF;
#endif
typedef enum _JNI_FRONTEND_CONFIG_TYPE
{
    JNI_FRONTEND_CONFIG_TYPE_STORED = 1,
    JNI_FRONTEND_CONFIG_TYPE_UPDATED = 2
} JNI_FRONTEND_CONFIG_TYPE;

typedef struct _JNI_UPNP_DEVICE_SETTINGS
{
    jstring friendlyName;
    jint enabledServices;
    jint commitMask;
    jboolean isFriendlyNameSetByUser;
}JNI_UPNP_DEVICE_SETTINGS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_UPNP_DEVICE_SETTINGS* JNI_UPNP_DEVICE_SETTINGS_REF;
#else
typedef jobject JNI_UPNP_DEVICE_SETTINGS_REF;
#endif

typedef struct _JNI_BLUETOOTH_ADAPTER_PERSISTENCE
{
	jstring address;
	jstring friendlyName;
    jint commitMask;
}JNI_BLUETOOTH_ADAPTER_PERSISTENCE;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_BLUETOOTH_ADAPTER_PERSISTENCE* JNI_BLUETOOTH_ADAPTER_PERSISTENCE_REF;
#else
typedef jobject JNI_BLUETOOTH_ADAPTER_PERSISTENCE_REF;
#endif


#ifdef FEATURE_MRDVR_SRS_CLIENT

typedef struct _JNI_UPNP_BOOKING_SERVER_SETTINGS
{
    jstring friendlyName;
    jstring udn;
}JNI_UPNP_BOOKING_SERVER_SETTINGS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_UPNP_BOOKING_SERVER_SETTINGS* JNI_UPNP_BOOKING_SERVER_SETTINGS_REF;
#else
typedef jobject JNI_UPNP_BOOKING_SERVER_SETTINGS_REF;
#endif

#endif /* FEATURE_MRDVR_SRS_CLIENT */
typedef struct _JNI_EPG_ADS_CONFIG
{
    jboolean acquisitionRequired;
    jint adDuration;
    jint commitMask;
    
}JNI_EPG_ADS_CONFIG;
#ifdef FEATURE_EPG_ADS
typedef JNI_EPG_ADS_CONFIG*  JNI_EPG_ADS_CONFIG_REF;
#else
typedef jobject JNI_EPG_ADS_CONFIG_REF;
#endif

typedef struct _JNI_HOUSEHOLD_INFO
{
    jstring domainId;
    jstring householdId;
}JNI_HOUSEHOLD_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_HOUSEHOLD_INFO * JNI_HOUSEHOLD_INFO_REF;
#else
typedef jobject JNI_HOUSEHOLD_INFO_REF;
#endif

#ifdef FEATURE_PERIODIC_REBOOT

typedef struct _JNI_PERIODIC_REBOOT_INFO
{
    jint featureStatus;
    jint rebootReason;
    jint lastMuteStatus;
    jint lastAudioOutputLevel;
    jint lastTunedChannel;
    jint lastRebootTime;
}JNI_PERIODIC_REBOOT_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_PERIODIC_REBOOT_INFO * JNI_PERIODIC_REBOOT_INFO_REF;
#else
typedef jobject JNI_PERIODIC_REBOOT_INFO_REF;
#endif
#endif /*FEATURE_PERIODIC_REBOOT*/

#define NATPERSISTENTSTORE_natSetupDone      \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetupDone

#define NATPERSISTENTSTORE_natIsSetupDone    \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natIsSetupDone

#define NATPERSISTENTSTORE_natResetSettings \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natResetSettings

#define NATPERSISTENTSTORE_natGetAudioControl           \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetAudioControl

#define NATPERSISTENTSTORE_natSetAudioControl           \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetAudioControl

#define NATPERSISTENTSTORE_natGetLocaleControl          \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetLocaleControl

#define NATPERSISTENTSTORE_natSetLocaleControl          \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetLocaleControl

#ifdef FEATURE_PSTN_CALLBACK
#define NATPERSISTENTSTORE_natGetModemControl           \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetModemControl

#define NATPERSISTENTSTORE_natSetModemControl           \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetModemControl
#endif /* FEATURE_PSTN_CALLBCK */

#define NATPERSISTENTSTORE_natGetOSDControl             \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetOSDControl

#define NATPERSISTENTSTORE_natSetOSDControl             \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetOSDControl

#define NATPERSISTENTSTORE_natGetScreenSaverSettings      \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetScreenSaverSettings

#define NATPERSISTENTSTORE_natSetScreenSaverSettings      \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetScreenSaverSettings

#define NATPERSISTENTSTORE_natGetVideoControl           \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetVideoControl

#define NATPERSISTENTSTORE_natSetVideoControl           \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetVideoControl

#define NATPERSISTENTSTORE_natGetVideoGuardControl      \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetVideoGuardControl

#define NATPERSISTENTSTORE_natSetVideoGuardControl      \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetVideoGuardControl

#define NATPERSISTENTSTORE_natSetPassword               \
        Java_com_nds_core_epg_system_VideoGuardControlImpl_natSetPassword

#define NATPERSISTENTSTORE_natGetTotalLNBSettings       \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetTotalLNBSettings

#define NATPERSISTENTSTORE_natSetLNBSettings            \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetLNBSettings

#define NATPERSISTENTSTORE_natGetLNBSettings            \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetLNBSettings

#define NATPERSISTENTSTORE_natGetTotalTransportStream   \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetTotalTransportStream

#define NATPERSISTENTSTORE_natSetTransportStream        \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetTransportStream

#define NATPERSISTENTSTORE_natGetTransportStream        \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetTransportStream

#define NATPERSISTENTSTORE_natGetDeliveryDescriptor     \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetDeliveryDescriptor

#define NATPERSISTENTSTORE_natGetTransportStreamType    \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetTransportStreamType

#define NATPERSISTENTSTORE_natGetStratupEntryPointIndex \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetStratupEntryPointIndex

#define NATPERSISTENTSTORE_natSetStartupEntryPointIndex \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetStartupEntryPointIndex

/* User Package */

#define NATPERSISTENTSTORE_natGetUser                   \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetUser

#define NATPERSISTENTSTORE_natSetUser                   \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetUser

#define NATPERSISTENTSTORE_natGetFavouriteServiceList   \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetFavouriteServiceList

#define NATPERSISTENTSTORE_natGetActiveUser             \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetActiveUser

#define NATPERSISTENTSTORE_natSetActiveUser             \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetActiveUser

#define NATPERSISTENTSTORE_natCloneUser                 \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natCloneUser

#define NATPERSISTENTSTORE_natRemoveUserAtIndex         \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natRemoveUserAtIndex

/****************** VideoGuard Package - Blocked Services **********************/

#define NATPERSISTENTSTORE_natSetBlockedServiceList     \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetBlockedServiceList

#define NATPERSISTENTSTORE_natGetBlockedServiceList     \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetBlockedServiceList

#define NATPERSISTENTSTORE_natRemoveBlockedChannelAtIndex   \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natRemoveBlockedChannelAtIndex

#define NATPERSISTENTSTORE_natRemoveAllBlockedService       \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natRemoveAllBlockedService

#define NATPERSISTENTSTORE_natSetBlockedServiceCategoryList    \
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetBlockedServiceCategoryList

#define NATPERSISTENTSTORE_natGetBlockedServiceCategoryList    \
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetBlockedServiceCategoryList

#define NATPERSISTENTSTORE_natGetXTVControl                 \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetXTVControl

#define NATPERSISTENTSTORE_natSetXTVControl                 \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetXTVControl

#define NATPERSISTENTSTORE_natGetXTVDiskControl             \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetXTVDiskControl

#define NATPERSISTENTSTORE_natSetXTVDiskControl             \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetXTVDiskControl

#define NATPERSISTENTSTORE_natGetPlaybackControl            \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetPlaybackControl

#define NATPERSISTENTSTORE_natSetPlaybackControl            \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetPlaybackControl

#define NATPERSISTENTSTORE_natGetScartScreenFormat         \
        Java_com_nds_core_epg_system_ScartControlImpl_natGetScartScreenFormat

#define NATPERSISTENTSTORE_natGetScartVideoFormat         \
        Java_com_nds_core_epg_system_ScartControlImpl_natGetScartVideoFormat

#define NATPERSISTENTSTORE_natSetScartScreenFormat         \
        Java_com_nds_core_epg_system_ScartControlImpl_natSetScartScreenFormat

#define NATPERSISTENTSTORE_natSetScartVideoFormat          \
        Java_com_nds_core_epg_system_ScartControlImpl_natSetScartVideoFormat


#define NATPERSISTENTSTORE_natSetAudioDeviceOutputMode             \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetAudioDeviceOutputMode

#define NATPERSISTENTSTORE_natSetDolbyDigitalOutputMode             \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetDolbyDigitalOutputMode

#define NATPERSISTENTSTORE_natSetDolbyDigitalPreferenceStatus             \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetDolbyDigitalPreferenceStatus

#define NATPERSISTENTSTORE_natGetAudioDeviceOutputMode          \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetAudioDeviceOutputMode

#define NATPERSISTENTSTORE_natGetDolbyDigitalOutputMode          \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetDolbyDigitalOutputMode

#define NATPERSISTENTSTORE_natGetDolbyDigitalPreferenceStatus          \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetDolbyDigitalPreferenceStatus

#define NATPERSISTENTSTORE_natGetEPGBuffer              \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetEPGBuffer

#define NATPERSISTENTSTORE_natSetEPGBuffer              \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetEPGBuffer

/**********************Diseqc and FTA Service************************************/

#define NATPERSISTENTSTORE_natGetTotalNetworkInfoSettings       \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetTotalNetworkInfoSettings

#define NATPERSISTENTSTORE_natGetNetworkInfoSettings            \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetNetworkInfoSettings

#define NATPERSISTENTSTORE_natSetNetworkInfoSettings            \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetNetworkInfoSettings

#define NATPERSISTENTSTORE_natGetTotalNetworkConfigSettings     \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetTotalNetworkConfigSettings

#define NATPERSISTENTSTORE_natGetNetworkConfigSettings          \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetNetworkConfigSettings

#define NATPERSISTENTSTORE_natSetNetworkConfigSettings          \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetNetworkConfigSettings

#define NATPERSISTENTSTORE_natSetOtherNetworkServiceList        \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetOtherNetworkServiceList

#define NATPERSISTENTSTORE_natSetOtherNetworkServiceAtIndex     \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetOtherNetworkServiceAtIndex

#define NATPERSISTENTSTORE_natRemoveOtherNetworkServiceAtIndex  \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natRemoveOtherNetworkServiceAtIndex

#define NATPERSISTENTSTORE_natRemoveAllOtherNetworkService      \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natRemoveAllOtherNetworkService


/********************* Broadcaster's network ID *********************************/

#define NATPERSISTENTSTORE_natGetBroadcasterNetworkId  \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetBroadcasterNetworkId

#define NATPERSISTENTSTORE_natSetBroadcasterNetworkId  \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetBroadcasterNetworkId

/********************* ServiceList Mode *****************************************/

#define NATPERSISTENTSTORE_natGetServiceListMode  \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetServiceListMode

#define NATPERSISTENTSTORE_natSetServiceListMode  \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetServiceListMode

#define NATPERSISTENTSTORE_natGetEDIDConfig              \
    Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetEDIDConfig
#define NATPERSISTENTSTORE_natSetEDIDConfig                    \
    Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetEDIDConfig

#define NATPERSISTENTSTORE_natGetCountryCode \
    Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetCountryCode

#ifdef FEATURE_HDSUPPORT
/********************** HD ************************************/

#define NATPERSISTENTSTORE_natGetHDControl						\
	Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetHDControl

#define NATPERSISTENTSTORE_natSetHDControl						\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetHDControl

#define NATPERSISTENTSTORE_natSaveHDPortSettings				\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSaveHDPortSettings

#define NATPERSISTENTSTORE_natLoadHDPortSettings				\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natLoadHDPortSettings

#define NATPERSISTENTSTORE_natSetPbitDCRes			\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetPbitDCRes
		
#define NATPERSISTENTSTORE_natGetPbitDCRes			\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetPbitDCRes	
#endif /* FEATURE_HDSUPPORT*/

#define NATPERSISTENTSTORE_natSetLNBModeTYPE     			       \
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetLNBModeType

 #define NATPERSISTENTSTORE_natGetLNBModeTYPE				\
 		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetLNBModeType

 #define NATPERSISTENTSTORE_natSetSatCrUBConfigSet                     \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetSatCrUBConfigSet

 #define NATPERSISTENTSTORE_natGetSatCrUBConfigSet                \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetSatCrUBConfigSet

 #define NATPERSISTENTSTORE_natSetUserbandConfigList 			 \
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetUserbandConfigList

#define NATPERSISTENTSTORE_natGetUserbandConfigList				  \
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetUserbandConfigList

#define NATPERSISTENTSTORE_natGetPinControlInfo             \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetPinControlInfo

#define NATPERSISTENTSTORE_natSetPinControlInfo             \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetPinControlInfo

#define NATPERSISTENTSTORE_natGetActiveUserbandInfo				\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetActiveUserbandInfo

#define NATPERSISTENTSTORE_natSetActiveUserbandInfo				\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetActiveUserbandInfo

#define NATPERSISTENTSTORE_natGetSatCrConfig				\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetSatCrConfig

#define NATPERSISTENTSTORE_natSetSatCrConfig				\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetSatCrConfig

#define NATPERSISTENTSTORE_natSetActiveNumOfLnbs				\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetActiveNumOfLnbs

#define NATPERSISTENTSTORE_natGetActiveNumOfLnbs				\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetActiveNumOfLnbs

#define NATPERSISTENTSTORE_natSetActiveIRUnitProtocol			\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetActiveIRUnitProtocol
#define NATPERSISTENTSTORE_natGetActiveIRUnitProtocol			\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetActiveIRUnitProtocol

#define NATPERSISTENTSTORE_natEnableRemoteTVControl				\
		Java_com_nds_core_epg_system_RemoteTVControlImpl_natEnableRemoteTVControl

#define NATPERSISTENTSTORE_natIsRemoteTVControlEnabled				\
		Java_com_nds_core_epg_system_RemoteTVControlImpl_natIsRemoteTVControlEnabled

#define NATPERSISTENTSTORE_natGetIPConfigControl           \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetIPConfigControl

#define NATPERSISTENTSTORE_natSetIPConfigControl           \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetIPConfigControl

#define NATPERSISTENTSTORE_natGetIPParameter           \
        Java_com_nds_core_epg_system_IPConfigControlImpl_natGetIPParameter

#define NATPERSISTENTSTORE_natCreateUserListCache	\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natCreateUserListCache

#define NATPERSISTENTSTORE_natGetUserList	\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetUserList

#define NATPERSISTENTSTORE_natSetAutoStandbyControl           \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetAutoStandbyControl

#ifdef FEATURE_AUTO_STANDBY
#define NATPERSISTENTSTORE_natGetAutoStandbyControl           \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetAutoStandbyControl
#endif /* FEATURE_AUTO_STANDBY */

#define NATPERSISTENTSTORE_natRollbackOtherNetworkServiceList   \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natRollbackOtherNetworkServiceList

#define NATPERSISTENTSTORE_natGetNvramVersionInfo \
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetNvramVersionInfo

#ifdef FEATURE_CALLER_ID_SUPPORT
#define NATPERSISTENTSTORE_natGetCallerIDDisplayDuration	\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetCallerIDDisplayDuration

#define NATPERSISTENTSTORE_natSetCallerIDDisplayDuration \
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetCallerIDDisplayDuration
#endif /* FEATURE_CALLER_ID_SUPPORT */

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
#define NATPERSISTENTSTORE_natCommitEPGServiceList			\
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natCommitEPGServiceList__I

#define NATPERSISTENTSTORE_natCommitEPGServiceListEx        \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natCommitEPGServiceList__Lcom_nds_epg_servicequery_EPGServiceList_2I

#define NATPERSISTENTSTORE_natRollBackEPGServiceList			\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natRollBackEPGServiceList
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

#define NATPERSISTENTSTORE_natCheckSecondaryPinControlStatus    \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natCheckSecondaryPinControlStatus

#define NATPERSISTENTSTORE_natSetSecondaryPassword    \
        Java_com_nds_core_epg_system_SecondaryPinControlImpl_natSetPassword

#define NATPERSISTENTSTORE_natSetSecondaryPinControlState    \
        Java_com_nds_core_epg_system_SecondaryPinControlImpl_natSetPinControlState

#define NATPERSISTENTSTORE_natGetSecondaryPinControlState    \
        Java_com_nds_core_epg_system_SecondaryPinControlImpl_natGetPinControlState

#define NATPERSISTENTSTORE_natGetScartControl						\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetScartControl

#define NATPERSISTENTSTORE_natSetScartControl						\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetScartControl

#ifdef FEATURE_IP_PDL
#define NATPERSISTENTSTORE_natGetOCTServerInfo \
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetOCTServerInfo

#endif /* FEATURE_IP_PDL */

#ifdef FEATURE_GIRGIT_1_0
#define NATPERSISTENTSTORE_natGetThemeInfo						\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetThemeInfo

#define NATPERSISTENTSTORE_natSetThemeInfo						\
                Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetThemeInfo
#endif

#define NATPERSISTENTSTORE_natGetSelectedFrontEndTypes          \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetSelectedFrontEndTypes

#define NATPERSISTENTSTORE_natSetSelectedFrontEndTypes             \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetSelectedFrontEndTypes

#define NATPERSISTENTSTORE_natGetInstallationMode					\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetInstallationMode

#define NATPERSISTENTSTORE_natSetInstallationMode					\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetInstallationMode

#ifdef FEATURE_PASSIVE_STANDBY
#define NATPERSISTENTSTORE_natGetPassiveStandbyControl						\
		Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetPassiveStandbyControl

#define NATPERSISTENTSTORE_natSetPassiveStandbyControl						\
                Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetPassiveStandbyControl
#endif /* FEATURE_PASSIVE_STANDBY */

#define NATPERSISTENTSTORE_natGetAutoFavSupressionServiceListSize \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetAutoFavSupressionServiceListSize

#define NATPERSISTENTSTORE_natGetAutoFavSupressionServiceList \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetAutoFavSupressionServiceList

#define NATPERSISTENTSTORE_natSetAutoFavSupressionServiceList \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetAutoFavSupressionServiceList

#define NATPERSISTENTSTORE_natGetAutoFavGenreSupressionList \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetAutoFavGenreSupressionList

#define NATPERSISTENTSTORE_natSetAutoFavGenreSupressionList \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetAutoFavGenreSupressionList

#if defined(FEATURE_SELECT_NETWORK_INTERFACE) || defined(FEATURE_DYNAMIC_RETURNPATH) || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
#define NATPERSISTENTSTORE_natGetReturnPathConfiguration \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetReturnPathConfiguration
#endif /* defined(FEATURE_SELECT_NETWORK_INTERFACE) || defined(FEATURE_DYNAMIC_RETURNPATH) || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)*/

#if defined(FEATURE_SELECT_NETWORK_INTERFACE) || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
#define NATPERSISTENTSTORE_natSetReturnPathConfiguration \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetReturnPathConfiguration
#endif /* # defined(FEATURE_SELECT_NETWORK_INTERFACE) || || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)*/

#define NATPERSISTENTSTORE_natGetMediaControl \
Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetMediaControl

#define NATPERSISTENTSTORE_natSetMediaControl \
Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetMediaControl

#define NATPERSISTENTSTORE_natGetEPGServiceListInfo \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetEPGServiceListInfo

#define NATPERSISTENTSTORE_natSetEPGServiceListInfo\
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetEPGServiceListInfo

#define NATPERSISTENTSTORE_natGetStartUpChannelNum \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetStartUpChannelNum

#define NATPERSISTENTSTORE_natIsValidUserProfileProperty \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natIsValidUserProfileProperty

#define NATPERSISTENTSTORE_natSetViewingTimeStatusCallback \
        Java_com_nds_core_epg_user_UserManagerImpl_natSetViewingTimeStatusCallback

#define NATPERSISTENTSTORE_natGetViewingTimeStatus \
        Java_com_nds_core_epg_user_UserManagerImpl_natGetViewingTimeStatus

#define NATPERSISTENTSTORE_natRefreshServiceList    \
        Java_com_nds_core_epg_user_UserManagerImpl_natRefreshServiceList

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
#define NATPERSISTENTSTORE_natSetUpnpDeviceSettings \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetUpnpDeviceSettings

#define NATPERSISTENTSTORE_natGetUpnpDeviceSettings \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetUpnpDeviceSettings
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#ifdef FEATURE_BLUETOOTH
#define NATPERSISTENTSTORE_natSetBluetoothAdapterPersistence \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetBluetoothAdapterPersistence

#define NATPERSISTENTSTORE_natGetBluetoothAdapterPersistence \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetBluetoothAdapterPersistence
#endif    /* FEATURE_BLUETOOTH */

#define NATPERSISTENTSTORE_natGetSubtitlePreference \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetSubtitlePreference

#define NATPERSISTENTSTORE_natSetSubtitlePreference \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetSubtitlePreference

#define NATPERSISTENTSTORE_natGetSubtitleTypePreference \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetSubtitleTypePreference

#define NATPERSISTENTSTORE_natSetSubtitleTypePreference \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetSubtitleTypePreference

#define NATPERSISTENTSTORE_natGetDeliveryTagAtIndex \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetDeliveryTagAtIndex

#define NATPERSISTENTSTORE_natGetCUGGroupId \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetCUGGroupId

#ifdef FEATURE_WISHLIST
#define NATPERSISTENTSTORE_natGetWishListSize                   \
			Java_com_nds_core_epg_user_WishListImpl_natGetWishListSize

#define NATPERSISTENTSTORE_natSetWishList                   \
			Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetWishList

#define NATPERSISTENTSTORE_natGetWishList                   \
			Java_com_nds_core_epg_user_WishListImpl_natGetWishList

#define NATPERSISTENTSTORE_natGetWishListLocatorTypes                   \
        Java_com_nds_core_epg_user_WishListImpl_natGetWishListLocatorTypes
#endif /* FEATURE_WISHLIST */

#define NATPERSISTENTSTORE_natSetServerUrl \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetServerUrl

#define NATPERSISTENTSTORE_natGetServerUrl \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetServerUrl

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
#define NATPERSISTENTSTORE_natSetQrcodeUrl \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetQrcodeUrl

#define NATPERSISTENTSTORE_natGetQrcodeUrl \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetQrcodeUrl
#endif

#ifdef FEATURE_BISS
#define NATPERSISTENTSTORE_natCommitBISSConfigList \
    Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natCommitBISSConfigList
#endif /* FEATURE_BISS */

#define NATPERSISTENTSTORE_natLNBConnectionConfig \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natLNBConnectionConfig

#ifdef FEATURE_EPG_ADS
#define NATPERSISTENTSTORE_natGetAdConfig    \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetAdConfig

#define NATPERSISTENTSTORE_natSetAdConfig	\
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetAdConfig
#endif

#define NATPERSISTENTSTORE_natGetSwitchModes    \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetSwitchModes

#define NATPERSISTENTSTORE_natSetSwitchModes    \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetSwitchModes

#ifdef FEATURE_TIME_BASED_BLOCK
#define NATPERSISTENTSTORE_natGetTimeBasedServiceBlockConfig    \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetTimeBasedServiceBlockConfig

#define NATPERSISTENTSTORE_natSetTimeBasedServiceBlockConfig    \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetTimeBasedServiceBlockConfig
#endif

#define NATPERSISTENTSTORE_natGetHouseholdInfo \
        Java_com_nds_core_epg_diagnostics_VideoGuardDiagnosticsImpl_natGetHouseholdInfo

#define NATPERSISTENTSTORE_natGetEPGTransparencyLevel \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetEPGTransparencyLevel

#define NATPERSISTENTSTORE_natSetEPGTransparencyLevel \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetEPGTransparencyLevel

#define NATPERSISTENTSTORE_natSetDCSSNITPID \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetDCSSNITPID

#define NATPERSISTENTSTORE_natGetDCSSNITPID \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetDCSSNITPID

#define NATPERSISTENTSTORE_natSetDCSSMigrationID \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetDCSSMigrationID

#define NATPERSISTENTSTORE_natGetDCSSMigrationID \
        Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetDCSSMigrationID

#ifdef FEATURE_PERIODIC_REBOOT
#define NATPERSISTENTSTORE_natSetPeriodicRebootFeatureStatus \
         Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natSetPeriodicRebootFeatureStatus

#define NATPERSISTENTSTORE_natGetPeriodicRebootInfo \
         Java_com_nds_core_epg_system_persistentstore_PersistentStoreManagerImpl_natGetPeriodicRebootInfo
#endif /*FEATURE_PERIODIC_REBOOT*/

#endif /* _NAT_PERSISTENCESTORE_H_ */

