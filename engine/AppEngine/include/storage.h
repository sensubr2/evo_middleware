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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  EPG Engine Storage module                           *
*  File Name           :  Storage.h                                          *
*  Author              :  Nitin Soni                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with NVRAM                        *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:      $$Author:                     $$Date:                      *
*                                                                             *
******************************************************************************/

#ifndef _STORAGE_H_
#define _STORAGE_H_

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "xtv1_037.h"

#include "type.h"
#include "device.h"
#include "xt_t048.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apimodem.h"
#include "api_ffs.h"

#include "memcfg.h"
#include "appmgr.h"
#include "psclite_nvram.h"
#include "locator.h"
#include "storage_api.h"

#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"

/******** NVRAM related configs & default data *********/

#define PORT_ENABLE                             1

#define RESOLUTION_MASK                         0xF0
#define REFRESH_RATE_MASK                       0x0F

#define MAX_VIDEO_PREF_LANG                     (3)
#define MAX_PREFIX_LEN                          (2)

#define SCART_DEVICE_TYPE_VCR                   (0)
#define SCART_DEVICE_TYPE_TV                    (1)

#define SHIFT_BY_4                (4)

#define MAX_AVATAR_MEDIA_URI_LEN                (64)
#define AVATAR_MEDIA_URI_BASE_PATH              ("/mnt/flash/")
#define AVATAR_MEDIA_URI_FOLDER_PATH            ("poster/avatarMedia/")
#define AVATAR_MEDIA_URI_FOLDER_PATH_LEN        (19)

/* Return status */
#define PERSISTENTSTORE_DATA_NOT_AVAILABLE      ((STATUS)NOT_OK)
/* IP Diagnostics Error */
#define PERSISTENTSTORE_UNABLE_TO_GET_IP_DIAGNOSTICS    (400)

/* IP Source Type (should match with the IPConfigControl Interface's parameters) */
typedef enum _IP_SOURCE
{
    IP_SOURCE_DHCP = 0,
    IP_SOURCE_USER = 1
} IP_SOURCE;

/* IP Address Version */
typedef enum _IP_VERSION
{
    IP_VERSION_NONE = 0,
    IP_VERSION_IPV4 = 1,
    IP_VERSION_IPV6 = 2
} IP_VERSION;

/* IP Parameter (should match with the IPConfigControlImpl's parameters) */
typedef enum _IP_PARAMETER
{
    IP_PARAMETER_ADDRESS = 0,       /* IP Address */
    IP_PARAMETER_SUBNET_MASK,       /* Subnet Mask */
    IP_PARAMETER_DEFAULT_GATEWAY,   /* Default Gateway */
    IP_PARAMETER_PRI_DNS_SERVER,    /* DNS Server - Primary */
    IP_PARAMETER_SEC_DNS_SERVER     /* DNS Server - Secondary */
} IP_PARAMETER;

/* Masks for update the Persistent Store related structures for user object.*/
typedef enum _USER_COMMIT_MASK
{
    COMMIT_USER_NONE_MASK                        = 0x0000,
    COMMIT_USER_FAV_MASK                         = 0x0001,
    COMMIT_USER_DATA_MASK                        = 0x0002,
    COMMIT_PROFILE_SURFMODE_MASK                 = 0x0004,
    COMMIT_PROFILE_PARENTAL_RATING_MASK          = 0x0008,
    COMMIT_PROFILE_VIEWING_TIME_MASK             = 0x0010,
        /* 0x0020 is reserved for Wish list */
    COMMIT_HOH_SUBTITLE_FLAG_MASK                = 0x0040,
    COMMIT_SUBTITLE_LANGUAGE_MASK                = 0x0080,
    COMMIT_SUBTITLE_DISPLAY_FLAG_MASK            = 0x0100,
    COMMIT_BANNER_DISPLAY_TIMEOUT_MASK           = 0x0200,
    COMMIT_REMINDER_NOTIFICATION_TIME_MASK       = 0x0400,
    COMMIT_TRICKMODE_JUMP_DURATION_MASK          = 0x0800,
    COMMIT_USER_DATA_RESET_MASK                  = 0x1000
} USER_COMMIT_MASK;

/* Masks for resetting the Persistent Store related structures for OSD control.*/
typedef enum _OSD_CONTROL_COMMIT_MASK
{
    COMMIT_DISPLAY_LANGUAGE_MASK                 = 0x0001,
    COMMIT_CA_LANGUAGE_MASK                      = 0x0002,
    COMMIT_CHANNEL_BANNER_TIME_MASK              = 0x0004,
    COMMIT_EVENT_REMINDER_NOTIFICATION_TIME_MASK = 0x0008,
    COMMIT_CUSTOM_OSD_LANGUAGE_MASK              = 0x0010,
    COMMIT_SD_OSD_SAFE_AREA_MASK                 = 0x0020,
    COMMIT_PREFERRED_DISPLAY_LANGUAGE_MASK       = 0x0040
} OSD_CONTROL_COMMIT_MASK;

/* Masks for resetting the Persistent Store related structures for AUDIO control.*/
typedef enum _AUDIO_CONTROL_COMMIT_MASK
{
    COMMIT_MUTE_ENABLED_MASK                     = 0x0001,
    COMMIT_VOLUME_MASK                           = 0x0002,
    COMMIT_DEFAULT_DELAY_MASK                    = 0x0004,
    COMMIT_DEFAULT_VOLUME_MASK                   = 0x0008,
    COMMIT_PREF_AUDIO_LANG_MASK                  = 0x0010,
    COMMIT_AUDIO_ROUTING_MASK                    = 0x0020,
    COMMIT_INPUT_AUDIO_PREFERENCE_MASK           = 0x0040
} AUDIO_CONTROL_COMMIT_MASK;

/* Masks for resetting the Persistent Store related structures for VIDEO control.*/
typedef enum _VIDEO_CONTROL_COMMIT_MASK
{
    COMMIT_SUBTITLE_LANG_MASK                    = 0x0001,
    COMMIT_TV_ASPECT_RATIO_MASK                  = 0x0002,
    COMMIT_AUTO_TUNE_BOOKED_PROGRAM_MASK         = 0x0004,
    COMMIT_URGENT_MAIL_ENABLE_MASK               = 0x0008,
    COMMIT_SUBTITLE_ON_SAME_INPUT_ENABLE_MASK    = 0x0010,
    COMMIT_VIDEO_STANDARD_TYPE_MASK              = 0x0020,
    COMMIT_DISPLAY_MODE_TYPE_MASK                = 0x0040,
    COMMIT_COMPOSITE_VIDEO_CHANNEL_MODE_MASK     = 0x0080,
    COMMIT_COMPOSITE_VIDEO_CHANNEL_NUMBER_MASK   = 0x0100,
    COMMIT_TV_TYPE_MASK                          = 0x0200
} VIDEO_CONTROL_COMMIT_MASK;

/* Masks for resetting the Persistent Store related structures for VIDEOGUARD control.*/
typedef enum _VIDEOGUARD_CONTROL_COMMIT_MASK
{
    COMMIT_SPENDING_LIMIT_MASK                   = 0x0001,
    COMMIT_PARENTAL_RATING_MASK                  = 0x0002,
    COMMIT_PASSWORD_STATUS_MASK                  = 0x0004,
    COMMIT_CUMULATIVE_SPENDING_LIMIT_MASK        = 0x0008,
    COMMIT_TIME_BASED_BLOCK_MASK                 = 0x0010
} VIDEOGUARD_CONTROL_COMMIT_MASK;

/* Masks for resetting the Persistent Store related structures for XTV DISK control.*/
typedef enum _XTV_DISK_CONTROL_COMMIT_MASK
{
    COMMIT_DISK_DEL_MODE_MASK                    = 0x0001,
    COMMIT_DISK_EVENT_CONFLICT_NOTIFY_TIME_MASK  = 0x0002
} XTV_DISK_CONTROL_COMMIT_MASK;

/* Masks for resetting the Persistent Store related structures for XTV control.*/
typedef enum _XTV_CONTROL_COMMIT_MASK
{
    COMMIT_RB_DURATION_MASK                      = 0x0001,
    COMMIT_RB_START_TIME_MASK                    = 0x0002,
    COMMIT_LED_MODE_MASK                         = 0x0004,
    COMMIT_PVR_AVG_BIT_RATE_MASK                 = 0x0008,
    COMMIT_PVR_CLOSED_CAPTION_ENABLED_MASK       = 0x0010,
    COMMIT_PVR_SUBTITLE_LANG_MASK                = 0x0020,
    COMMIT_PVR_AUDIO_LANG_MASK                   = 0x0040,
    COMMIT_PVR_NUM_TUNERS_MASK                   = 0x0080,
    COMMIT_PVR_ALLOWED_LATENCY_MASK              = 0x0100,
    COMMIT_PVR_START_RECORD_GUARD_TIME_MASK      = 0x0200,
    COMMIT_PVR_END_RECORD_GUARD_TIME_MASK        = 0x0400
} XTV_CONTROL_COMMIT_MASK;

/* Masks for resetting the Persistent Store related structures for Pin control */
typedef enum _PARENTAL_CONFIG_COMMIT_MASK
{
    COMMIT_TRIES_LEFT_MASK                       = 0x0001,
    COMMIT_TIME_LEFT_MASK                        = 0x0002
} PARENTAL_CONFIG_COMMIT_MASK;

/* Masks for setting the Persistent Store related structures for Screen Saver Settings. */
typedef enum _SCREENSAVER_SETTINGS_COMMIT_MASK
{
    COMMIT_SCREENSAVER_ENABLE_MASK               = 0x0001,
    COMMIT_TIMEOUT_MASK                          = 0x0002,
    COMMIT_SCREENSAVER_TYPE_MASK                 = 0x0004
} SCREENSAVER_SETTINGS_COMMIT_MASK;

typedef enum _MEDIA_CONTROL_COMMIT_MASK
{
    COMMIT_SLIDE_SHOW_DELAY                      = 0x0001
} MEDIA_CONTROL_COMMIT_MASK;

/* Videoguard control */
typedef enum _SPENDING_LIMIT_TYPE
{
    INDIVIDUAL ,
    CUMULATIVE ,
    MAX_SPENDING_LIMIT_TYPE
} SPENDING_LIMIT_TYPE;

typedef enum _UPNP_DEVICE_SETTINGS_COMMIT_MASK
{   COMMIT_NONE= 0,
    COMMIT_ENABLED_SERVICES = 1,
    COMMIT_FRIENDLY_NAME = 2
}UPNP_DEVICE_SETTINGS_COMMIT_MASK;

#ifdef FEATURE_BLUETOOTH
typedef enum _BT_ADAPTER_DEVICE_SETTINGS_COMMIT_MASK
{
    COMMIT_BT_ADAPTER_NONE = 0,
    COMMIT_BT_ADAPTER_ADDRESS = 1,
    COMMIT_BT_ADAPTER_FRIENDLY_NAME = 2,
    COMMIT_BT_ADAPTER_AUTO_CONNECT = 4
}ADAPTER_DEVICE_SETTINGS_COMMIT_MASK;
#endif  /* FEATURE_BLUETOOTH */

typedef enum _PLAYBACK_CONTROL_COMMIT_MASK
{
    COMMIT_JUMP_OFFSET_DURATION_MASK = 0x0001,
    COMMIT_TRICKPLAY_BANNER_TIMEOUT_MASK = 0x0002
}PLAYBACK_CONTROL_COMMIT_MASK;

/* enumeration of EPG transparency level. */
typedef enum _EPG_TRANSPARENCY_LEVEL
{
    EPG_TRANSPARENCY_LEVEL_NONE = 0,/*NONE Transparency*/
    EPG_TRANSPARENCY_LEVEL_LOW = 1,/*Low Transparency*/
    EPG_TRANSPARENCY_LEVEL_MEDIUM = 2,
    EPG_TRANSPARENCY_LEVEL_HIGH = 3
}EPG_TRANSPARENCY_LEVEL;

/* Audio control */
typedef struct _PERSISTENT_AUDIO_CONTROL
{
    ISO639      prefAudioLang[MAX_AUDIO_PREF_LANG];
    UBYTE       commitMask;
    UBYTE       muteEnabled;
    USHORT      volumeLevel;        /*volume level of RAM*/
    USHORT      defaultDelay;
    USHORT      defaultVolumeLevel; /*volume level of NVRAM*/
    UBYTE       audioRouting;
    DIGITAL_AUDIO_DEVICE        audioDeviceType;
	UBYTE		inputAudioPreference;
} PERSISTENT_AUDIO_CONTROL;

/* Locale control */
typedef struct _PERSISTENT_LOCALE_CONTROL
{
    SHORT       timeZoneOffset;
    USHORT      regionID;
    ISO639      boxLanguage;
} PERSISTENT_LOCALE_CONTROL;

#ifdef FEATURE_PSTN_CALLBACK
/* Modem Control */
typedef struct _PERSISTENT_MODEM_CONTROL
{
    BOOLEAN     modemSupported;
    USHORT      dialToneMode;
    UBYTE       waitTime;
    UBYTE       detectTime;
    UBYTE       lossTime;
    UBYTE       prefix[MAX_PREFIX_LEN];
    UBYTE       telephoneNumber[TELEPHONE_NUMBER_SIZE];
} PERSISTENT_MODEM_CONTROL;
#endif

/* OSD control  */
typedef struct _PERSISTENT_OSD_CONTROL
{
    ISO639      preferredDisplayLanguage[SAFE_ARRAY_SIZE(EPGE_NV_MAX_EPG_PREF_LANG)];
    ISO639      displayLanguage;
    ISO639      caLanguage;
    ISO639      customOSDLanguage;
    UBYTE       commitMask;
    USHORT      channelBannerTimeSecs;
    USHORT      eventReminderNotificationTimeSecs;
    STORAGE_SD_OSD_SAFE_AREA osd_area;
    USHORT      epgsafeAreaPercentage;
    UBYTE       onScreenLanguages;
} PERSISTENT_OSD_CONTROL;

/* Video Control */
typedef struct _PERSISTENT_VIDEO_CONTROL
{
    ISO639              subtitleLang[MAX_AUDIO_PREF_LANG];  /* Subtitle Language */
    USHORT              commitMask;                         /* Commit Mask */
    TV_ASPECT_RATIOS    tvAspectRatio;                      /* Aspect Ratio TV_ASPECT_RATIO_4_3 or TV_ASPECT_RATIO_16_9  */
    UBYTE               autoTuneBookedProgram;              /* Auto tune booked prog option     */
    CHANNEL_MODE        compositeVideoChannelMode;          /* channel-mode of the composite Video Output */
    UBYTE               compositeVideoChannelNumber;        /* channel-number on which the composite Video Output */
    UBYTE               compositeVideoSupported;            /* Composite video ouput is supported or not    */
    UBYTE               urgentMailEnable;                   /* Enable/Disable Urgent mail */
    UBYTE               subtitleOnSameInputEnable;          /* Value that determines if subtitle is required for same language audio */
    VIDEO_STANDARDS     videoStandardType;                  /* VIDEO_STANDARDS */
    ULONG               displayModeType;                    /* DISPLAY_MODE */
    UBYTE               tv_type;                            /* Tv Type SD/HD */
} PERSISTENT_VIDEO_CONTROL;

typedef struct _SPENDING_LIMIT
{
    UBYTE       spendingLimitstring[EPGE_MAX_PRICE_STRING_LENGTH];
    ULONG       spendingLimitMantissa;
    BYTE        spendingLimitExponent;
} SPENDING_LIMIT;

typedef struct _PERSISTENT_VIDEO_OUTPUT_GROUP_SETTINGS
{
    int display_format;
    USHORT aspect_ratio;
} PERSISTENT_VIDEO_OUTPUT_GROUP_SETTINGS;

typedef struct _PERSISTENT_VIDEOGUARD_CONTROL
{
    SPENDING_LIMIT  spendingLimit[MAX_SPENDING_LIMIT_TYPE];
    STORAGE_TIME_BASED_BLOCK_CONFIG time_based_block_config;
    UBYTE commitMask;
    UBYTE parentalRating;
    UBYTE passwordStatus;
} PERSISTENT_VIDEOGUARD_CONTROL;

/*  UserBand Config settings*/
typedef struct _USERBAND_CONFIG
{
    ULONG userbandnumber;
    ULONG frequency;
} USERBAND_CONFIG;

/*  Pin Control settings*/
typedef struct _PIN_CONTROL
{
    UBYTE   default_tries_left;
    UBYTE   default_time_left;
    UBYTE   triesleft;
    UBYTE   timeleft;
    UBYTE   commit;
} PIN_CONTROL;

typedef struct _VIEWING_TIME_INFO
{
    USHORT    start_time;
    USHORT    duration;
} VIEWING_TIME_INFO;

typedef struct _UPM_PROFILE_PREF
{
    USHORT banner_display_Timeout;
    USHORT reminder_notification_time;
    USHORT trick_mode_jump_time;
    UBYTE hoh_subtitle_flag;
    UBYTE subtitle_display_flag;
    ISO639 subtitle_lang;
}UPM_PROFILE_PREF;

/* Structure to store / retrive the favourite channel */
typedef struct _USER
{
    USHORT      userID;                          /* user id */
    UBYTE       userName[EPGE_NV_MAX_USER_NAME + 1]; /* user name*/
    UBYTE       cloud_profile_id[SAFE_ARRAY_SIZE(EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE)]; /* cloud profile id */
    UBYTE       avatar_id[SAFE_ARRAY_SIZE(EPGE_NV_MAX_AVATAR_ID)]; /* Avatar id */
    UBYTE       avatar_url[MAX_AVATAR_MEDIA_URI_LEN]; /* media url */
    SURF_MODE   surf_mode;
    ULONG       commit_mask;
    UBYTE      parental_rating;
    VIEWING_TIME_INFO viewing_time_info;
    UPM_PROFILE_PREF *prof_pref;
} USER;

/* IPCONFIG Control */
typedef struct _PERSISTENT_IPCONFIG_CONTROL
{
    UBYTE       source;
    UBYTE       version;
    UBYTE       ip_address[MAX_IP_ADDR_LEN];
    UBYTE       subnet[MAX_IP_ADDR_LEN];
    UBYTE       gateway[MAX_IP_ADDR_LEN];
    UBYTE       pri_dns[MAX_IP_ADDR_LEN];
    UBYTE       sec_dns[MAX_IP_ADDR_LEN];
    UBYTE       device_type;
} PERSISTENT_IPCONFIG_CONTROL;

typedef struct _PERSISTENT_MEDIA_CONTROL
{
    USHORT commit_mask;
    UBYTE slideshow_delay;
} PERSISTENT_MEDIA_CONTROL;

/* XTV disk control settings*/
typedef struct _PERSISTENT_XTV_DISK_CONTROL
{
    UBYTE   commitMask;
    UBYTE   diskDelMode;
    USHORT  diskEventConflictNotifyTime;
} PERSISTENT_XTV_DISK_CONTROL;

/* Playback control settings*/
typedef struct _PERSISTENT_PLAYBACK_CONTROL
{
    UBYTE     commitMask;
    USHORT    jump_offset_duration;/*Stored in secs.*/
    USHORT    trickplay_banner_timeout;/*Stored in secs.*/
} PERSISTENT_PLAYBACK_CONTROL;

/* XTV control settings*/
typedef struct _PERSISTENT_XTV_CONTROL
{
    ISO639      pvrSubtitleLangs[MAX_SUBTITLE_PREF_LANG];
    ISO639      pvrAudioLangs[MAX_AUDIO_PREF_LANG];
    USHORT      commitMask;
    LONG        rbDuration;
    USHORT      rbStartTime;
    USHORT      ledMode;
    ULONG       pvrAvgBitRate;
    BOOLEAN     pvrCcEnabled;
    ULONG       numTuners;
    ULONG       pvrAllowedLatency;
    ULONG       pvrStartRecordGuardTime;
    ULONG       pvrEndRecordGuardTime;
    USHORT      subtiltleLangsLength;
    USHORT      audioLangsLength;
} PERSISTENT_XTV_CONTROL;

/* Passive standby control */
typedef struct _PERSISTENT_PSB_CONTROL
{
    UBYTE psb_enabled;
    ULONG active_to_passive_stdby_dur;
} PERSISTENT_PSB_CONTROL;

typedef struct _PERSISTENT_SCART_CONTROL
{
    USHORT    vcr_screen_format;
    USHORT    tv_screen_format;
    USHORT    vcr_video_format;
    USHORT    tv_video_format;
    USHORT    commit_mask;/* Commit Mask */
} PERSISTENT_SCART_CONTROL;

typedef struct _AUTO_FAVOURITE_SUPPRESSED_SERVICES
{
    UBYTE size;
    SERVICE_REF *svc_list;
} AUTO_FAVOURITE_SUPPRESSED_SERVICES;

typedef struct _AUTO_FAVOURITE_SUPPRESSED_GENRES
{
    UBYTE size;
    UBYTE *genre_list;
} AUTO_FAVOURITE_SUPPRESSED_GENRES;
typedef struct _STORAGE_UPNP_DEVICE_SETTINGS
{
    ULONG enabled_services;
    USHORT commit_mask;
    BOOLEAN is_user_set_friendly_name;
    UBYTE friendly_name[EPGE_NV_MAX_FRIENDLY_NAME_SIZE];
}STORAGE_UPNP_DEVICE_SETTINGS;

#ifdef FEATURE_BLUETOOTH
typedef struct _STORAGE_BT_ADAPTER_DEVICE_SETTINGS
{
    USHORT commit_mask;
    UBYTE auto_connect;
    UBYTE address[EPGE_NV_BT_ADAPTER_DEVICE_ADDRESS_LENGTH];
    UBYTE friendly_name[EPGE_NV_MAX_FRIENDLY_NAME_SIZE];
}STORAGE_BT_ADAPTER_DEVICE_SETTINGS;
#endif  /* FEATURE_BLUETOOTH */


#ifdef FEATURE_WIFI_AP_SUPPORT


#define STORAGE_WIFI_MAX_SSID_LENGTH    (33U)
#define STORAGE_WIFI_WEP64_KEY_LENGTH  (5U)
#define STORAGE_WIFI_WEP104_KEY_LENGTH    (13U)
#define STORAGE_WIFI_MAX_NUM_WEP_KEYS  (4U)
#define STORAGE_WIFI_WPA_KEY_LENGTH    (32U)
#define STORAGE_WIFI_WPA_ASCII_KEY_LENGTH    (64U)
#define STORAGE_WIFI_UUID_LENGTH    (16U)
#define STORAGE_WIFI_WPS_MAX_DEVICE_PWD_LENGTH    (8U)
#define STORAGE_WIFI_AP_DEVICE_NAME_LENGHT    (32U)

typedef UBYTE StorageWifiSSID[STORAGE_WIFI_MAX_SSID_LENGTH];
typedef UBYTE StorageWifiWEP64Key[STORAGE_WIFI_WEP64_KEY_LENGTH];
typedef UBYTE StorageWifiWEP128Key[STORAGE_WIFI_WEP104_KEY_LENGTH];
typedef UBYTE StorageWifiWPAKey[STORAGE_WIFI_WPA_KEY_LENGTH];
typedef UBYTE StorageWifiWPAAsciiKey[STORAGE_WIFI_WPA_ASCII_KEY_LENGTH];
typedef UBYTE StorageWifiUUID[STORAGE_WIFI_UUID_LENGTH];
typedef UBYTE StorageWifiDevicePwd[STORAGE_WIFI_WPS_MAX_DEVICE_PWD_LENGTH];

typedef struct _StorageWifiEncryption
{
    UBYTE encryptionType;
    UBYTE groupCiphers;
    UBYTE pairwiseCiphers;
    UBYTE authenticationSuite;
} StorageWifiEncryption;

typedef struct _StorageWiFiWPAPassphrase
{
    UBYTE length;
    StorageWifiWPAAsciiKey key;
} StorageWiFiWPAPassphrase;

typedef struct _StorageWifiConnect
{
    UBYTE encryptionType;
    union
    {
        struct
        {
            UBYTE authAlg;
            UBYTE defaultKeyIndex;
            StorageWifiWEP64Key key[STORAGE_WIFI_MAX_NUM_WEP_KEYS];
        } WEP64;
        struct
        {
            UBYTE authAlg;
            UBYTE defaultKeyIndex;
            StorageWifiWEP128Key key[STORAGE_WIFI_MAX_NUM_WEP_KEYS];
        } WEP128;
        struct
        {
            UBYTE isAscii;
            union
            {
                StorageWifiWPAKey PSK;
                StorageWiFiWPAPassphrase passphrase;
            } u;
        } WPA;
    } u;
} StorageWifiConnect;


typedef struct _StorageWifiAPWPSConfig
{
    ULONG wpsConfigMethods;
    USHORT wpsState;
    UBYTE isAPLocked;
    StorageWifiUUID UUID;
    UBYTE deviceName[STORAGE_WIFI_AP_DEVICE_NAME_LENGHT];
    StorageWifiDevicePwd apPin;
    UBYTE apPinLength;
} StorageWifiAPWPSConfig;

typedef struct _STORAGE_WIFI_AP_CONFIG_PARAMS
{
    UBYTE ap_enable;
    USHORT apStandard;
    StorageWifiSSID apSSID;
    ULONG apChannel;
    UBYTE apBroadcastSSID;
    StorageWifiEncryption apEncryption;
    StorageWifiConnect apConnectionKey;
    StorageWifiAPWPSConfig apWPSConfig;
}STORAGE_WIFI_AP_CONFIG_PARAMS;
#endif


#ifdef FEATURE_MRDVR_SRS_CLIENT
typedef struct
{
    UBYTE udn[EPGE_NV_MAX_UDN_SIZE];
    UBYTE friendly_name[EPGE_NV_MAX_FRIENDLY_NAME_SIZE];
}STORAGE_UPNP_BOOKING_SERVER_SETTINGS;

#endif  /* FEATURE_MRDVR_SRS_CLIENT */

/* Application menu block configuration. */
typedef struct _APP_MENU_BLOCK_CONFIG
{
    UBYTE block_menu_item_count;
    ULONG block_menu_item_id[SAFE_ARRAY_SIZE(EPGE_MAX_BLOCKED_MENU_ITEM_COUNT)];
} APP_MENU_BLOCK_CONFIG;

typedef struct _STORAGE_CUSTOM_SERVICE
{
    UBYTE purpose;
    UBYTE id_type;
    union
    {
        USHORT service_id;
        USHORT pseudo_ch_num;
    }service_identifier;
    LOCATOR locator;
}STORAGE_CUSTOM_SERVICE;

/* Used for getting the EPG_NVRAM_BUFFER offset and number of bytes to be read
    starting from that offset*/
typedef struct _EPG_NVRAM_BUFFER_INFO
{
    USHORT  nvram_buffer_offset; /* Contains the offset startign with 0 as index */
    USHORT  number_of_bytes; /* Number of bytes to be processed */
}EPG_NVRAM_BUFFER_INFO;

typedef void (*StorageSettingsChangeTMSCallback)(ULONG settings_type, void* payload);

#ifdef FEATURE_ANALYTICS_LOGGER
typedef void (*StorageSettingsDepModeCallback)();
#endif /* FEATURE_ANALYTICS_LOGGER */

#ifdef FEATURE_MRDVR_SRS_CLIENT
STATUS ENGAPIStorageGetUpnpBookingServerSettings(_out_ MEDIASERVER_SETTINGS *booking_server_settings);
STATUS ENGAPIStorageSetUpnpBookingServerSettings(_in_ MEDIASERVER_SETTINGS *upnp_settings,BOOLEAN called_from_epg);
#endif

BOOLEAN ENGAPIStorageIsSetupDone(void);
STATUS ENGAPIStorageSetupDone(_in_ BOOLEAN update_setup);
STATUS ENGAPIStorageGetNvramVersionInfo(_out_ NVRAM_HEADER_INFO *prev_nv_hdr,
    _out_ NVRAM_HEADER_INFO *current_nv_hdr);
STATUS ENGAPIStorageResetSettingsAsync(void);
STATUS ENGAPIStorageResetSettings(_in_ NVRAM_RESET_SETTINGS *reset_item_list);
STATUS ENGAPIStorageGetDisasterRecoveryItemList(_out_ LONG* recovery_item , _in_ USHORT length);

/* 1 General settings */
STATUS ENGAPIStorageGetStartupEntryPointIndex(_in_ USHORT* entry_point_index, _in_ ULONG front_end_type);
STATUS ENGAPIStorageSetStartupEntryPointIndex(_in_ USHORT entry_point_index, _in_ ULONG front_end_type);
STATUS ENGAPIStorageGetLocaleControl(_out_ PERSISTENT_LOCALE_CONTROL* localeControl);
STATUS ENGAPIStorageSetLocaleControl(_in_ PERSISTENT_LOCALE_CONTROL* localeControl);
STATUS ENGAPIStorageGetOSDControl(_out_ PERSISTENT_OSD_CONTROL* osd_control);
STATUS ENGAPIStorageSetOSDControl(_in_ PERSISTENT_OSD_CONTROL* osd_control);
STATUS ENGAPIStorageGetNetworkId(_out_ USHORT *broadcaster_network_id);
STATUS ENGAPIStorageSetNetworkId(_in_ USHORT broadcaster_network_id);
STATUS ENGAPIStorageGetServiceListMode(_out_ UBYTE *service_list_mode);
STATUS ENGAPIStorageSetServiceListMode(_in_ UBYTE service_list_mode);
STATUS ENGAPIStorageGetVideoControl(_out_ PERSISTENT_VIDEO_CONTROL* video_control);
STATUS ENGAPIStorageSetVideoControl(_in_ PERSISTENT_VIDEO_CONTROL* video_control);
STATUS ENGAPIStorageGetVideoOutputGroupSettings(_in_ VIDEO_OUTPUT_TYPE video_output_type,
    _out_ PERSISTENT_VIDEO_OUTPUT_GROUP_SETTINGS *pvideo_output_group_settings);
STATUS ENGAPIStorageSetVideoOutputGroupSettings(_in_ VIDEO_OUTPUT_TYPE video_output_type,
    _in_ PERSISTENT_VIDEO_OUTPUT_GROUP_SETTINGS video_output_group_settings);
STATUS ENGAPIStorageGetVideoGuardControl (_out_ PERSISTENT_VIDEOGUARD_CONTROL* video_guard_control);
STATUS ENGAPIStorageSetVideoGuardControl (_in_ PERSISTENT_VIDEOGUARD_CONTROL* video_guard_control);
STATUS ENGAPIStorageGetLNBConnectionConfig(_out_ STORAGE_LNB_CONNECTION_CONFIG_INFO* lnb_connection_config);
STATUS ENGAPIStorageSetLNBConnectionConfig(_in_ STORAGE_LNB_CONNECTION_CONFIG_INFO* lnb_connection_config);
STATUS ENGAPIStorageGetLNBMode(_out_ UBYTE* lnb_mode);
STATUS ENGAPIStorageGetSwitchModes(_out_ USHORT* lnb_mode);
STATUS ENGAPIStorageSetLNBMode(_in_ UBYTE lnb_mode);
STATUS ENGAPIStorageSetSwitchModes(_in_ USHORT *lnb_mode);
STATUS ENGAPIStorageGetActiveNumOfLNBConfig(_out_ USHORT *num_of_lnb_config);
STATUS ENGAPIStorageSetActiveNumOfLNBConfig(_in_ USHORT num_of_lnb_config);
STATUS ENGAPIStorageGetActiveIRUnitProtocol(_out_ UBYTE *ir_unit);
STATUS ENGAPIStorageSetActiveIRUnitProtocol(_in_ UBYTE ir_unit);
STATUS ENGAPIStorageIsRemoteTVControlEnabled(_out_ BOOLEAN *remote_tv_control);
STATUS ENGAPIStorageEnableRemoteTVControl(_in_ BOOLEAN enabled);
STATUS ENGAPIStorageGetAudioRouting(_out_ UBYTE* routing_value);
STATUS ENGAPIStorageSetAudioRouting(_in_ UBYTE routing_value);

/* 2 Active User */
STATUS ENGAPIStorageGetActiveUser(_out_ USHORT* userID);
STATUS ENGAPIStorageSetActiveUser(_in_ USHORT userID);

/* 3 XTV General Settings */
STATUS ENGAPIStorageGetXTVControl(_out_ PERSISTENT_XTV_CONTROL *xtv_control);
STATUS ENGAPIStorageSetXTVControl(_in_ PERSISTENT_XTV_CONTROL *xtv_control);
STATUS ENGAPIStorageGetXTVDiskControl(_out_ PERSISTENT_XTV_DISK_CONTROL *xtv_disk_control);
STATUS ENGAPIStorageSetXTVDiskControl(_in_ PERSISTENT_XTV_DISK_CONTROL *xtv_disk_control);


/* 4 Dolby Digital Settings */
STATUS ENGAPIStorageGetDolbyEnableStatus(_out_ DOLBYDIGITAL_STATUS* dolbyStatus);
STATUS ENGAPIStorageSetDolbyEnableStatus(_in_ DOLBYDIGITAL_STATUS dolbyStatus);
STATUS ENGAPIStorageGetDolbyOpMode(_out_ DOLBYDIGITAL_OPMODE *dolbyOpMode);
STATUS ENGAPIStorageSetDolbyOpMode(_in_ DOLBYDIGITAL_OPMODE dolbyOpMode);
STATUS ENGAPIStorageGetAudioDeviceOutputPref(_in_ DIGITAL_AUDIO_DEVICE audioDeviceType,
    _out_ DIGITAL_AUDIO_FORMAT_PREFERNCE* audioFormatPref);
STATUS ENGAPIStorageSetAudioDeviceOutputPref(_in_ DIGITAL_AUDIO_DEVICE audioDeviceType,
    _in_ DIGITAL_AUDIO_FORMAT_PREFERNCE audioFormatPref);
STATUS ENGAPIStorageGetDolbySupportInfo(_out_ BOOLEAN *isDolbyDecoderPresent,
    _out_ DIGITAL_AUDIO_OUTPUT_FORMAT *iec958Support, _out_ DIGITAL_AUDIO_OUTPUT_FORMAT *hdmiSupport,
    _out_ OPMODE_SUPPORT *opModeSwitching);

/* 5 Last Tuned Channel */
STATUS ENGAPIStorageGetLastTunedChannel(_out_ SERVICE_CHANNEL_NUM *last_tuned_channel);
STATUS ENGAPIStorageSetLastTunedChannel(_in_ SERVICE_CHANNEL_NUM last_tuned_channel);
STATUS ENGAPIStorageGetLastTunedBroadcasterNetworkChannel(
        _out_ SERVICE_CHANNEL_NUM *last_tuned_channel);
STATUS ENGAPIStorageSetLastTunedBroadcasterNetworkChannel(
        _in_ SERVICE_CHANNEL_NUM last_tuned_channel);

/* 6 Entry Point */
STATUS ENGAPIStorageGetTransportStream (_in_ USHORT nvram_index,
    _out_ TRANSPORT_STREAM* transport_stream, _in_ ULONG front_end_type);
STATUS ENGAPIStorageSetTransportStream (_in_ USHORT nvram_index,
    _in_ TRANSPORT_STREAM* transport_stream);
STATUS ENGAPIStorageGetTotalTransportStream(_out_ USHORT *num_transport_stream);
STATUS ENGAPIStorageGetDeliveryDescriptor(_in_ USHORT nvram_index,
    _out_ DELIVERY_DESC *delivery_descriptor, _in_ ULONG front_end_type);

/* 8 Favourite Channel */
STATUS ENGAPIStorageRemoveUser(_in_ USHORT nvram_index, _in_ USHORT userID);

/* 9 User */
STATUS ENGAPIStorageGetUser (_in_ USHORT nvram_index, _out_ USER* user);
STATUS ENGAPIStorageSetUser (_in_ USHORT nvram_index, _in_ USER* user);

/* 12 EPG Buffer */
STATUS ENGAPIStorageGetEpgBuffer ( _out_ UBYTE *epg_buffer, _in_ USHORT start_index,
    _in_ USHORT length);
STATUS ENGAPIStorageSetEpgBuffer (_in_ UBYTE *epg_buffer, _in_ USHORT start_index,
    _in_ USHORT buffer_length);

/* 13 LNB Config */
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
STATUS ENGAPIStorageGetLNBConfig(_in_ USHORT nvram_index, _out_ LNB_CONFIG_EX *lnb_config);
STATUS ENGAPIStorageSetLNBConfig(_in_ USHORT nvram_index, _in_ LNB_CONFIG_EX *lnb_config);
#else
STATUS ENGAPIStorageGetLNBConfig(_in_ USHORT nvram_index, _out_ LNB_CONFIG_EX *lnb_config_ex);
STATUS ENGAPIStorageSetLNBConfig(_in_ USHORT nvram_index, _in_ LNB_CONFIG_EX *lnb_config_ex);
#endif
STATUS ENGAPIStorageGetTotalLNBConfig(_out_ USHORT *num_of_lnb_config);
STATUS ENGAPIStorageIs22KHzToneSet(_out_ BOOLEAN *tone_enabled );
STATUS ENGAPIStorageSet22KHzTone (_in_ BOOLEAN tone_enabled);


/* 14 Network Config */
STATUS ENGAPIStorageGetNetworkConfig(_in_ USHORT nvram_index, _out_ NETWORK_CONFIG* net_config);
STATUS ENGAPIStorageSetNetworkConfig(_in_ USHORT nvram_index, _in_ NETWORK_CONFIG* net_config);

/* 15 Network Info */
STATUS ENGAPIStorageGetNetworkInfo(_in_ USHORT nvram_index, _out_ NETWORK_INFO* net_info);
STATUS ENGAPIStorageSetNetworkInfo(_in_ USHORT nvram_index, _in_ NETWORK_INFO* net_info);
STATUS ENGAPIStorageGetTotalNetworkInfo(_out_ USHORT *num_of_network_info, _in_ USHORT nw_info_type);

/* 17 Scart Settings */
STATUS ENGAPIStorageGetScartControl(_out_ PERSISTENT_SCART_CONTROL *scart_control);
STATUS ENGAPIStorageSetScartControl(_in_ PERSISTENT_SCART_CONTROL *scart_control);
STATUS ENGAPIStorageGetScartScreenFormat(_in_  USHORT device_type,
    _out_ SCART_PIN8_LEVELS* screen_format);
STATUS ENGAPIStorageSetScartScreenFormat(_in_ USHORT device_type,
    _in_ SCART_PIN8_LEVELS screen_format);
STATUS ENGAPIStorageGetScartVideoFormat(_in_   USHORT device_type,
    _out_ SCART_VIDEO_FORMATS* video_format);
STATUS ENGAPIStorageSetScartVideoFormat(_in_ USHORT device_type,
    _in_ SCART_VIDEO_FORMATS video_format);

/* 18 HD Settings */
#ifdef FEATURE_HDSUPPORT
STATUS ENGAPIStorageGetHDControl(_out_ PERSISTENT_HD_CONTROL *hd_control);
STATUS ENGAPIStorageSetHDControl(_in_ PERSISTENT_HD_CONTROL *persistent_hd_control);
STATUS ENGAPIStorageGetHDPort(_out_ PERSISTENT_HD_PORT *hd_port);
STATUS ENGAPIStorageSetHDPort(_in_ PERSISTENT_HD_PORT *hd_port);
STATUS ENGAPIStorageSetActiveVideoOutputPorts(USHORT video_port_mask);
STATUS ENGAPIStorageGetActiveVideoOutputPorts(USHORT *video_port_mask);
STATUS ENAPIStoragePutPbitDCVideoMode(_in_ UBYTE video_mode);
STATUS ENAPIStorageGetPbitDCVideoMode(_out_ UBYTE *video_mode);
#endif

/* 19 SatCR Config */

STATUS ENGAPIStorageGetUserbandConfigList(_in_ SATCR_CONFIG* userband_config,
                                          _in_ UBYTE lnb_mode, _in_ USHORT satcr_idx);
STATUS ENGAPIStorageSetUserbandConfigList(_in_ SATCR_CONFIG* userband_config,
                                          _in_ USHORT satcr_idx);
STATUS ENGAPIStorageGetActiveUserbandInfo(_in_ UBYTE tuner_id,
    _in_ USERBAND_CONFIG* userband_config, _in_ USHORT satcr_idx);
STATUS ENGAPIStorageSetActiveUserbandConfigList(_in_ UBYTE tuner_id,
    _in_ USERBAND_CONFIG* userband_config, _in_ USHORT satcr_idx);
STATUS ENGAPIStorageGetSatCrConfig(_in_ USHORT nv_index, _out_ NETWORK_CONFIG *info);
STATUS ENGAPIStorageSetSatCrConfig(_in_ USHORT nv_index, _in_ NETWORK_CONFIG *info);

/* 20 Audio Control */
STATUS ENGAPIStorageGetAudioControl(_out_ PERSISTENT_AUDIO_CONTROL* audio_control);
STATUS ENGAPIStorageSetAudioControl(_in_ PERSISTENT_AUDIO_CONTROL* audio_control);

/* 21 IP Config */
STATUS ENGAPIStorageGetIPConfigControl(_out_ PERSISTENT_IPCONFIG_CONTROL* ip_config_control);
STATUS ENGAPIStorageSetIPConfigControl(_in_ PERSISTENT_IPCONFIG_CONTROL* ip_config_control);
#ifdef FEATURE_MULTI_IF_COEXISTENCE_SUPPORT
STATUS ENGAPIStorageGetIPConfigControlEx(_in_out_ PERSISTENT_IPCONFIG_CONTROL* ip_config_control);
STATUS ENGAPIStorageSetIPConfigControlEx(_in_ PERSISTENT_IPCONFIG_CONTROL* ip_config_control);
#endif
STATUS ENGAPIStorageGetIPParameter(_in_ IP_PARAMETER ip_parameter,
    _out_ UBYTE* address, _out_ IP_VERSION* ip_version);

/* 22 Auto Stand By */
STATUS ENGAPIStorageGetAutoStandbyControl(_out_ PERSISTENT_AUTO_STANDBY_CONTROL*   auto_standby_control);
STATUS ENGAPIStorageSetAutoStandbyControl(_in_ PERSISTENT_AUTO_STANDBY_CONTROL*   auto_standby_control);

/* 28 Caller ID */
#ifdef FEATURE_CALLER_ID_SUPPORT
STATUS ENGAPIStorageGetCallerIDDuration(_out_ UBYTE *caller_id_duration);
STATUS ENGAPIStorageSetCallerIDDuration(_in_ UBYTE caller_id_duration);
#endif

/* 33 Pin Control */
STATUS ENGAPIStorageGetPinControl(_in_ PIN_CONTROL_TYPE pin_type, _out_ PIN_CONTROL* pin_control);
STATUS ENGAPIStorageSetPinControl(_in_ PIN_CONTROL_TYPE pin_type, _in_ PIN_CONTROL* pin_control);

/* 34 Secondary PIN Control */
STATUS ENGAPIStorageCheckSecondaryPinControlStatus(_in_ PIN_CONTROL_ITEM_ID pin_item_id);
STATUS ENGAPIStorageGetSecondaryPinControlState(_in_ PIN_CONTROL_ITEM_ID pin_item_id,
    _out_ UBYTE *pin_control_state);
STATUS ENGAPIStorageSetSecondaryPinControlState(_in_ PIN_CONTROL_ITEM_ID pin_item_id,
    _in_ UBYTE state );
STATUS ENGAPIStorageSetSecondaryPassword(_in_ PIN_CONTROL_ITEM_ID pin_item_id,
    _in_ UBYTE *password, _in_ UBYTE password_len);

#ifdef FEATURE_IP_SUPPORT
/* 35 OCT Server Info */
STATUS ENGAPIStorageGetOCTServerInfo(OCT_SERVER_TYPE serverType,OCT_SERVER_INFO *oct_server_info);
#endif

/* 37 Theme Info */
#if ((defined FEATURE_GIRGIT_1_0) || (defined FEATURE_GIRGIT_MANAGER))
STATUS ENGAPIStorageSetThemeInfo(NVRAM_THEME_INFO *theme_info);
STATUS ENGAPIStorageGetThemeInfo(NVRAM_THEME_INFO *theme_info);
#endif

/* 38 Screen Saver Settings */
STATUS ENGAPIStorageGetScreenSaverSettings(_out_ APPMGR_SCREENSAVER_SETTINGS *screensaver_settings);
STATUS ENGAPIStorageSetScreenSaverSettings(_in_ APPMGR_SCREENSAVER_SETTINGS *screensaver_settings);

/* 39. Deployment mode */
DEPLOYMENT_MODE ENGAPIStorageGetDeploymentMode(void);

/* 40 Front End Type */
STATUS ENGAPIStorageGetFrontEndTypes(_out_ ULONG *front_end_types,
    _out_ USHORT *num_of_front_end);
STATUS ENGAPIStorageSetFrontEndTypes(_in_ ULONG *front_end_types,
    _in_ USHORT num_of_front_end);


/* 41 PSB Settings */
STATUS ENGAPIStorageGetPassiveStandbyControl(_out_ PERSISTENT_PSB_CONTROL *psb_control);
STATUS ENGAPIStorageSetPassiveStandbyControl (_in_ PERSISTENT_PSB_CONTROL *psb_control);


/* 46 Return Path Config */
#if defined(FEATURE_SELECT_NETWORK_INTERFACE) || defined(FEATURE_DYNAMIC_RETURNPATH)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
STATUS ENGAPIStorageGetReturnPathConfiguration(_out_ PERSISTENT_RETURNPATH_CONFIG* retpath_config);
#endif /* defined(FEATURE_SELECT_NETWORK_INTERFACE) || defined(FEATURE_DYNAMIC_RETURNPATH)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT) */
#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
STATUS ENGAPIStorageSetReturnPathConfiguration(_in_ PERSISTENT_RETURNPATH_CONFIG* retpath_config);
#endif

/* 49 Startup Service */
STATUS ENGAPIStorageGetStartupService(_out_ SERVICE_CHANNEL_NUM *channel_num);

/* 50 MEDIA Control */
STATUS ENGAPIStorageGetMediaControl(_out_ PERSISTENT_MEDIA_CONTROL *media_control);
STATUS ENGAPIStorageSetMediaControl(_in_ PERSISTENT_MEDIA_CONTROL *media_control);


/* 51 EPG Service List Info */
STATUS ENGAPIStorageGetEPGServiceListInfo(_in_ UBYTE list_index,
    _out_ EPG_SERVICE_LIST_INFO* list_info);
STATUS ENGAPIStorageSetEPGServiceListInfo(_in_ UBYTE list_index,
    _in_ EPG_SERVICE_LIST_INFO* list_info);

/* 55 Function to check for valid user profile property. */
BOOLEAN ENGAPIStorageIsValidUserProfileProperty(_in_ ULONG commit_mask);

/* Exposed API other than Setter and Getter API for NvRAM Items */

STATUS ENGAPIStorageGetSpendingLimitString(_out_ UBYTE* spending_limit);
STATUS ENGAPIStorageSetSpendingLimitString(_in_ UBYTE* spending_limit);
STATUS ENGAPIStorageSetPassword(_in_ UBYTE user_id, _in_ UBYTE *password, _in_ UBYTE password_length);
STATUS ENGAPIStorageSetPasswordWithMasterPin(_in_ UBYTE user_id, _in_ UBYTE *password, _in_ UBYTE password_length);

STATUS ENGAPIStorageSetAudVolBasedOnCurrentVol(_in_ USHORT  volume, _in_ BOOLEAN force_unmute);

/*  Gets the audio volume level in percentage from NvRAM */
STATUS ENGAPIStorageGetAudioVolume(_out_ USHORT *percentage_level);
STATUS ENGAPIStorageSetAudioVolume(_in_ USHORT  value,
    _in_ BOOLEAN force_unmute);

#ifdef FEATURE_PSTN_CALLBACK
STATUS ENGAPIStorageGetModemControl(_out_ PERSISTENT_MODEM_CONTROL *modem_ctrl);
STATUS ENGAPIStorageSetModemControl(_in_ PERSISTENT_MODEM_CONTROL *modem_ctrl);
#endif

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
/* 57 Gets/Sets the UPNP device settings data from/into NVRAM */
STATUS ENGAPIStorageGetUpnpDeviceSettings(
    _out_ STORAGE_UPNP_DEVICE_SETTINGS *upnp_settings);
STATUS ENGAPIStorageSetUpnpDeviceSettings(
    _in_ STORAGE_UPNP_DEVICE_SETTINGS *upnp_settings);
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#ifdef FEATURE_BLUETOOTH
STATUS ENGAPIStorageGetBTAdapterDeviceSettings(
    _out_ STORAGE_BT_ADAPTER_DEVICE_SETTINGS *bt_adapter_device_settings);
STATUS ENGAPIStorageSetBTAdapterDeviceSettings(
    _in_ STORAGE_BT_ADAPTER_DEVICE_SETTINGS *bt_adapter_device_settings);
#endif /* FEATURE_BLUETOOTH */

STATUS ENGAPIStorageGetNvramCorruptionInfo(NVRAM_CORRUPTION_INFO *corruption_info);

STATUS ENGAPIStorageGetSubtitlePreference(_out_ SUBTITLE_USER_PREF *subtPref);
STATUS ENGAPIStorageSetSubtitlePreference(_in_ SUBTITLE_USER_PREF subtPref);
STATUS ENGAPIStorageGetSubtitleTypePreference(_out_ SUBTITLE_TYPE_PREF *subtTypePref);
STATUS ENGAPIStorageSetSubtitleTypePreference(_in_ SUBTITLE_TYPE_PREF subtTypePref);
STATUS ENGAPIStorageGetCUGGroupInfo(_out_ UBYTE *buffer);
/*64- Get/Set the server URL information from/into NVRAM.*/
STATUS ENGAPIStorageGetServerURL(_in_ STORAGE_SERVER_TYPE server_type, _out_ UBYTE * url);
STATUS ENGAPIStorageSetServerURL(_in_ STORAGE_SERVER_TYPE server_type, _in_ UBYTE * url);

STATUS ENGAPIStorageGetDeliveryTagAtIndex(_in_ USHORT nvram_index, _out_ UBYTE* entry_point_tag);
STATUS ENGAPIStorageGetAppMenuConfigInfo(APP_MENU_BLOCK_CONFIG *config_info);
/* 69 PlaybackControl Settings */
STATUS ENGAPIStorageGetPlaybackControl(_out_ PERSISTENT_PLAYBACK_CONTROL* playback_control);
STATUS ENGAPIStorageSetPlaybackControl(_in_ PERSISTENT_PLAYBACK_CONTROL *playback_control);
/* 74 System settings */
STATUS ENGAPIStorageGetDefaultLineStandard(_out_ DEF_LINE_STD *line_standard);

#ifdef FEATURE_EPG_ADS
/* 75 Epg ads config */
STATUS ENGAPIStorageGetEpgAdsConfig(_out_ STORAGE_EPG_ADS_CONFIG *epgAdsConfig);
STATUS ENGAPIStorageSetEpgAdsConfig(_in_ STORAGE_EPG_ADS_CONFIG *epg_ads_config);
#endif

/*Custom Services*/
STATUS ENGAPIStorageSetCustomService(_in_ STORAGE_CUSTOM_SERVICE *custom_service);
STATUS ENGAPIStorageGetCustomService(_in_ UBYTE purpose, _out_ STORAGE_CUSTOM_SERVICE *custom_service);
/*Box Purchase Mode*/
STATUS ENGAPIStorageSetBoxPurchaseMode(_in_ UBYTE purchase_mode);
STATUS ENGAPIStorageGetBoxPurchaseMode(_out_ UBYTE* purchase_mode);

#ifdef ENABLE_ADV_REMIND_SUPPORT
STATUS ENGAPIStorageGetReminderAttributes(
                _out_ STORAGE_NVRAM_REMINDER_ATTRIBUTES *rem_attributes);
STATUS ENGAPIStorageSetReminderAttributes(
                _in_ STORAGE_NVRAM_REMINDER_ATTRIBUTES *rem_attributes);
#endif /* ENABLE_ADV_REMIND_SUPPORT */

STATUS ENGAPIStorageGetBookedProgramAlertTime( _out_ USHORT* booked_program_alert_time);
STATUS ENGAPIStorageSetBookedProgramAlertTime( _in_ USHORT booked_program_alert_time);
STATUS ENGAPIStorageGetPreferenceLanguage(_in_ LANG_TYPE langType, _in_ LANG_PREF lang_pref, _out_ ISO639* lang);
STATUS ENGAPIStorageSetPreferenceLanguage(_in_ LANG_TYPE langType, _in_ LANG_PREF lang_pref, _out_ ISO639* lang);

STATUS ENGAPIStorageResetCSB(void);

STATUS STORAGE_GetPPVConfiguration(_out_ STORAGE_PPV_CONFIGURATION *ppv_config);
STATUS STORAGE_PutPPVConfiguration(_in_ STORAGE_PPV_CONFIGURATION *ppv_config);

/**** Flash realted functionslity *******/

FFS_ERROR ENGAPIStorageDeleteFile(_in_ UBYTE* file_name);
FFS_ERROR ENGAPIStorageGetFileSize(_in_ ULONG file_id, _out_ ULONG* file_size);
FFS_ERROR ENGAPIStorageGetFileInfo(_in_ UBYTE *file_name, _out_ ULONG *file_id, _out_ ULONG *file_size);
FFS_ERROR ENGAPIStorageReadFile(_in_ ULONG file_id, _in_ ULONG offset, _out_ UBYTE *data, _in_ ULONG* size);
FFS_ERROR ENGAPIStorageWriteFile(_in_ ULONG file_id, _in_ ULONG offset, _in_ UBYTE *data, _in_ ULONG size);
FFS_ERROR ENGAPIStorageGetFile(_in_ UBYTE *file_name, _in_ OPEN_MODE file_open_mode, _in_ ULONG file_size,
    _in_ BOOLEAN create, _out_ ULONG* file_id);
UBYTE* ENGAPIStorageGetFileData(_in_ UBYTE *file_name, _out_ ULONG* size);
FFS_ERROR ENGAPIStorageCloseFile(_in_ ULONG file_id);
FFS_ERROR ENGAPIStorageCreateDirectory(_in_ UBYTE *directory_name);
FFS_ERROR ENGAPIStorageDeleteDirectory(_in_ UBYTE *directory_name);
ULONG ENGAPIStorageGetNumOfFiles(_in_ UBYTE *directory_name);
FFS_ERROR ENGAPIStorageGetFileNames(_in_ UBYTE *directory_name,
                                    _in_out_ FFS_ACTIVE_FILES_INFO *active_file_info);

/**** End Flash realted functionslity *******/

/**** Live Streaming realted functionality *******/
STATUS ENGAPIStorageSetMediaServerSettings(_in_ MEDIASERVER_SETTINGS *media_server_settings);
STATUS ENGAPIStorageGetMediaServerSettings(_out_ MEDIASERVER_SETTINGS *media_server_settings);
/**** Live Streaming realted functionality *******/

/**** Recommendation related functionality *******/
STATUS ENGAPIStorageSetRecommendationSettings(_in_ STORAGE_RECOMMENDATION_SETTINGS *recommendation_settings);
STATUS ENGAPIStorageGetRecommendationSettings(_out_ STORAGE_RECOMMENDATION_SETTINGS *recommendation_settings);

/**** EULA (End User License Agreement) related functionality *******/
STATUS ENGAPIStorageSetEULASettings(_in_ STORAGE_EULA_SETTINGS *eula_settings);
STATUS ENGAPIStorageGetEULASettings(_in_out_ STORAGE_EULA_SETTINGS *eula_settings);

/****** Voice Recognition APP Info Releated *******/
STATUS ENGAPIStorageGetVRAppInfoSettings(_out_ STORAGE_NUANCE_SETTINGS *nuance_settings);

/* Startup Service Related */
STATUS ENGAPIStorageSetStartupServEnableStatus(UBYTE enable_status);
STATUS ENGAPIStorageGetStartupServEnableStatus(UBYTE* enable_status);

/* Prime Time Feature Related */
STATUS ENGAPIStorageSetPrimeTimeFeatureStatus(_in_ UBYTE enable_status);
STATUS ENGAPIStorageGetPrimeTimeFeatureStatus(_out_ UBYTE* enable_status);

STATUS ENGAPIStorageSetPIPAutoLaunchStatus(_in_ UBYTE enable_status);
STATUS ENGAPIStorageGetPIPAutoLaunchStatus(_out_ UBYTE* enable_status);

STATUS ENGAPIStorageGetEDIDConfig(_out_ UBYTE *mode);
STATUS ENGAPIStorageSetEDIDConfig(_in_ UBYTE mode);

STATUS ENGAPIStorageGetCountryCode(_out_ COUNTRY_CODE *country_code);

/* SatCR UB Config Set Related*/
STATUS ENGAPIStorageSetSatCrUBConfigSet(_in_ UBYTE satcr_ub_config_set);
STATUS ENGAPIStorageGetSatCrUBConfigSet(_out_ UBYTE* satcr_ub_config_set);

STATUS ENGAPIStorageSetInstallationMode(_in_ USHORT installation_mode );
STATUS ENGAPIStorageGetInstallationMode(_out_ USHORT *installation_mode );

STATUS ENGAPIStorageSetAudioPreference(_in_ AUDIO_PREFERENCE audio_preference);
STATUS ENGAPIStorageGetAudioPreference(_out_ AUDIO_PREFERENCE *audio_preference);

STATUS ENGAPIStorageGetAdultFilterSetting(_out_ STORAGE_ADULT_FILTER_SETTINGS *settings);
STATUS ENGAPIStorageSetAdultFilterSetting(_in_ STORAGE_ADULT_FILTER_SETTINGS *settings);

STATUS ENGAPIStorageGetDeviceAndSATCRIdFromLNBMode(_in_ UBYTE lnb_mode,
_out_ UBYTE *device_id, _out_ UBYTE *satcr_index, _out_ BOOLEAN *is_satcr);

STATUS ENGAPIStorageGetTimeBasedBlockConfig(_out_ STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config, UBYTE block_mode);
STATUS ENGAPIStorageSetTimeBasedBlockConfig(_in_ STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config, UBYTE block_mode);

#ifdef FEATURE_WIFI_AP_SUPPORT
STATUS ENGAPIStorageGetWifiAPConfigParams(_out_ STORAGE_WIFI_AP_CONFIG_PARAMS *wifi_ap_config_params);
STATUS ENGAPIStorageSetWifiAPConfigParams(_in_ STORAGE_WIFI_AP_CONFIG_PARAMS *wifi_ap_config_params);

STATUS ENGAPIStorageGetWifiAPPreference(_out_ UBYTE *wifi_ap_pref);
STATUS ENGAPIStorageSetWifiAPPreference(_in_ UBYTE *wifi_ap_pref);

STATUS ENGAPIStorageGetWifiAPPowerStatus(_out_ UBYTE *wifi_ap_power);
STATUS ENGAPIStorageSetWifiAPPowerStatus(_in_ UBYTE *wifi_ap_power);
#endif

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
/*119- Get/Set the Qrcode URL information from/into NVRAM.*/
STATUS ENGAPIStorageGetQrcodeURL(_out_ UBYTE * url);
STATUS ENGAPIStorageSetQrcodeURL(_in_ UBYTE * url);
#endif

STATUS ENGAPIStorageGetHouseholdInfo(_out_ STORAGE_HOUSEHOLD_INFO *hh_info);

void ENGAPIStorageRegisterTMSSettingsChangeHandler(_in_ StorageSettingsChangeTMSCallback callback);

#ifdef FEATURE_ANALYTICS_LOGGER
/* Register/Deregister Callback for Logging Deployment Mode event */
STATUS ENGAPIStorageSettingsRegisterDepModeHandler(_in_ StorageSettingsDepModeCallback callback);
#endif /* FEATURE_ANALYTICS_LOGGER */

STATUS ENGAPIStorageGetEPGTransparencyLevel(_out_ EPG_TRANSPARENCY_LEVEL *epg_transp_level);
STATUS ENGAPIStorageSetEPGTransparencyLevel(_in_ EPG_TRANSPARENCY_LEVEL epg_transp_level);

STATUS ENGAPIStorageGetDCSSNITPID(_out_ USHORT *nit_pid);
STATUS ENGAPIStoragePutDCSSNITPID(_in_ USHORT nit_pid);

STATUS ENGAPIStoragePutDCSSMigrationId(_in_ USHORT migration_id);
STATUS ENGAPIStorageGetDCSSMigrationId(_out_ UBYTE *migration_id);

STATUS ENGAPIStorageGetDCSSDataVersion(_out_ UBYTE *dcss_version);
STATUS ENGAPIStorageSetDCSSDataVersion(_in_ UBYTE dcss_version);

STATUS ENGAPIStorageGetODUReprogramInfo(_out_ STORAGE_ODU_REPROGRAM_INFO *odu_reprogram_info);

#ifdef FEATURE_PERIODIC_REBOOT
STATUS ENGAPIStorageSetPeriodicRebootFeatureStatus(_in_ UBYTE feature_onoff);
STATUS ENGAPIStorageGetPeriodicRebootFeatureInfo(_out_ STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info);
#endif

#ifdef FEATURE_HDMI_CEC_SUPPORT
STATUS ENGAPIStorageGetHDMICECSettings(
    _out_ STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings);
STATUS ENGAPIStorageSetHDMICECSettings(
    _in_ const STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings);
#endif /* FEATURE_HDMI_CEC_SUPPORT */

#endif /* _STORAGE_H_ */

