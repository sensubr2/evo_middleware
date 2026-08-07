/*******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file client_cfg.h
 *  \brief Middleware configuration header file.
 *
 *  Interface to deal with common middleware client configuration.
 *  The Components which needs access to the M/W client configuration are:
 *  1. Middleware Services components which are Non Common Middleware Services
 *     components like SDBM, Storageutil, LPS...
 *  2. Core Modules
 *
 *  \author Shrinivas Kamath M
 *
 */

#ifndef _CLIENT_CFG_H_
#define _CLIENT_CFG_H_

#include "apidbm.h"
#include "apievent.h"
#include "apiusrio.h"

#define INVALID_SERVICE_TYPE        0

#define COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH (512)
#define COMMERCIAL_ICON_MAX_ICON_FILE_PATH_LENGTH (64)
#define COMMERCIAL_ICON_MAX_ICON_FILE_NAME_LENGTH (64)

typedef enum _EIT_SOURCE{
EIT_SOURCE_BAT       = 0x01,
EIT_SOURCE_FLASH     = 0x02
}EIT_SOURCE;

typedef struct Multicast_Host_Name_Port
{
    UBYTE *multicast_host_name;
    USHORT port;
}MULTICAST_HOST_NAME_PORT;

typedef struct SatCR_Device_Mode_Port
{
    USHORT satcr_device_mode;
    USHORT satcr_device_port_no;
}SATCR_DEVICE_MODE_PORT;

/* Used to specify persistent storage used for ONS in Client.h */
#define ONS_IN_NVRAM    (1)
#define ONS_IN_FLASH    (2)
#define SAFE_ARRAY_SIZE(array_size) ((array_size > 0)? array_size : 1)

/*! \brief Maximum size of the manufacturer property value that can be used with
           UPNP_DEVICE_PROPERTY_MANUFACTURER */

#define UPNP_CLIENT_DESCRIPTION_INFO_MAX_SIZE (256u)
#define UPNP_CLIENT_DESCRIPTION_INFO_MAX_NUMBER (5)     /*!< @brief Maximum number of info */

#define MAX_LEN_DHCP_VENDOR_CLASS_ID_LEN        (64)
#define MAX_NUM_COEXISTING_NW_INTERFACES        (2)

/* Personal and Region Area block index (origin : videoguard.h) */
#define CARD_PERSONAL_AREA_A            (0)
#define CARD_PERSONAL_AREA_B            (1)

/* Max Auto hardware test settings file path or file text string length */
#define AUTO_HW_TEST_SETTINGS_STR_LENGTH        (64)

/* String length of file mode.
The file can be opened in read 'r', write 'w', append 'a' and read/write 'r+' modes. */
#define AUTO_HW_TEST_SETTINGS_MODE_STR_LENGTH    (2)

#define MAX_SE_SUPPRESSED_SERVICES                  (15)
#define MAX_SE_SUPPRESSED_GENRES                    (5)
#define MAX_SE_SUPPRESSED_SERVICE_TYPES             (5)
#define MAX_SE_SUBGENRES                            (20)

#define MAX_WHITELIST_URL (10)

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
/*OTTAPPS_NAME_LENGTH_MAX should be in sync with XAPP_NAME_SIZE in xapp_helper.h*/
#define OTTAPPS_NAME_LENGTH_MAX                   (64)
/*Maximum supported app names this should be >= CLIENT_SUPPORTED_OTT_APPS
    mentioned in client config.
 at present, this is not actual number of apps listed in project*/
#define OTTAPPS_MAX_SUPPORTED_APP_NAMES 6
#endif /*FEATURE_PRE_INTEGRATED_OTT_APPS*/

/* Parental rating migration defines */
#define MAX_PARENTAL_MIGRATION_MAPPING_TABLE_SIZE     (3)

/********* Function prototypes defined in JavaEpg\Client.c************/

typedef enum _PLAYER_FD_CONFIGURATION
{
    PLAYER_CLEARMODE_SUPPORT,
    PLAYER_FD_MAX
} PLAYER_FD_CONFIGURATION;

typedef enum _PLAYER_CLEAR_MODE
{
    PLAYER_CLEAR_MODE_DISABLE,
    PLAYER_CLEAR_MODE_ENABLE,
    PLAYER_CLEAR_MODE_MAX
} PLAYER_CLEAR_MODE;

typedef struct _CLIENT_PLAYER_FD_INFO {
    UBYTE   feature_id;
    ULONG   feature_state;
} CLIENT_PLAYER_FD_INFO;

typedef enum _CA_EXPIRY_DATE_TYPES
{
    CA_EXPIRY_DATE_TYPE_MED = 0x0001,
    CA_EXPIRY_DATE_TYPE_FED = 0x0002
}CA_EXPIRY_DATE_TYPES;

/* CEC Enable configuration structure */
typedef struct _HDMI_CEC_CONFIG
{
    BOOLEAN hdmi_cec_enable;                /* Master CEC on/off */
    BOOLEAN hdmi_cec_on_bootup_enable;      /* Send active-source on boot-up */
    BOOLEAN hdmi_cec_one_touch_play_enable; /* Enable One-Touch Play */
} HDMI_CEC_CONFIG;

#ifndef CLIENT_HDMI_CEC_DEFAULT_CONFIG
/* Default values - if absent, CLIENT_GetHdmiCecConfig() returns ERROR */
#define CLIENT_HDMI_CEC_DEFAULT_CONFIG { TRUE, TRUE, TRUE }
#endif /* CLIENT_HDMI_CEC_DEFAULT_CONFIG */

/*
   Return Path Configuration Structure

   Return Path ENUM values:
   -----------------------
        RPATH_MASK_RS232        (0x01)
        RPATH_MASK_CABLE        (0x02)
        RPATH_MASK_EXT_PSTN     (0x04)
        RPATH_MASK_INT_PSTN     (0x08)
        RPATH_MASK_ETHERNET     (0x10)

   Parameter 1: 'return_path_type' defines the types of the return path that needs to be configured
   ----------------------------------------------------------------------------------------------------------
   | Bit-7 | Bit-6 | Bit-5 | Bit-4          | Bit-3          | Bit-2          | Bit-1       | Bit-0         |
   ----------------------------------------------------------------------------------------------------------
   | NA    | NA    | NA    | ETHERNET       | INT_PSTN       | EXT_PSTN       | CABLE       | RS232         |
   ----------------------------------------------------------------------------------------------------------
*/
typedef struct _RETURN_PATH_CFG_STRUCT
{
    UBYTE               return_path_type;
    UBYTE               remote_dial_num[PSTN_MODEM_DIAL_STRING_MAXSIZE];
    UBYTE               retries;
    UBYTE               retry_delay;
    UBYTE               inactivity_timeout;
    CABLE_ACCESS_MODE   access_mode;
    ULONG               ip_bandwidth;
    CABLE_STANDARD      cable_standard;
    ULONG               fdc_frequency;
    CABLE_FDC_RATE      symbol_rate;
    USHORT              baudrate;
    PPP_IF_CFG          ppp;
} RETURN_PATH_CFG_STRUCT;

typedef struct _CLIENT_FEATURE_IN_CARD_LESS
{
    FEATURE_ID feature;
    BOOLEAN    is_supported;
} CLIENT_FEATURE_IN_CARD_LESS;

typedef struct _CARD_BYTE_INDEX
{
    UBYTE   length;
    UBYTE   byte_index[EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES];
} CARD_BYTE_INDEX;

typedef struct _CLIENT_WIFI_CONNECTION_CONFIG
{
    ULONG time_out;
    UBYTE retries;
} CLIENT_WIFI_CONNECTION_CONFIG;

typedef struct _CLIENT_SUBTITLE_RENDERING_CONFG
{
    BOOLEAN is_atomic_rendering;
    USHORT time_out;
} CLIENT_SUBTITLE_RENDERING_CONFG;


typedef struct _CLIENT_UPNP_CLIENT_DESCRIPTION_INFO
{
    UBYTE client_info[UPNP_CLIENT_DESCRIPTION_INFO_MAX_NUMBER][UPNP_CLIENT_DESCRIPTION_INFO_MAX_SIZE];
    UBYTE no_client_info;
}CLIENT_UPNP_CLIENT_DESCRIPTION_INFO;

/**********Access Point Data structure**********/
/* Max SSID Length definitions. */
#define CLIENT_WIFI_MAX_SSID_LENGTH    (33U)
#define CLIENT_WIFI_WEP64_KEY_LENGTH  (5U)
#define CLIENT_WIFI_WEP104_KEY_LENGTH    (13U)
#define CLIENT_WIFI_MAX_NUM_WEP_KEYS  (4U)
#define CLIENT_WIFI_WPA_KEY_LENGTH    (32U)
#define CLIENT_WIFI_WPA_ASCII_KEY_LENGTH    (64U)
#define CLIENT_WIFI_UUID_LENGTH    (16U)
#define CLIENT_WIFI_WPS_MAX_DEVICE_PWD_LENGTH    (8U)


typedef struct _ClientWifiEncryption
{
    UBYTE  encryptionType;
    UBYTE  groupCiphers;
    UBYTE  pairwiseCiphers;
    UBYTE  authenticationSuite;
} ClientWifiEncryption;

typedef struct _ClientWiFiWPAPassphrase
{
    UBYTE           length;
    UBYTE *   key;
} ClientWiFiWPAPassphrase;



typedef struct _ClientWifiConnect
{
    UBYTE  encryptionType;
    union
    {
        struct
        {
            UBYTE        authAlg;
            UBYTE        defaultKeyIndex;
            UBYTE *   key[CLIENT_WIFI_MAX_NUM_WEP_KEYS];
        } WEP64;

        struct
        {
            UBYTE  isAscii;
            union
            {
                ClientWiFiWPAPassphrase  passphrase;
                UBYTE *          PSK;
            } u;
        } WPA;

        struct
        {
            UBYTE         authAlg;
            UBYTE         defaultKeyIndex;
            UBYTE *   key[CLIENT_WIFI_MAX_NUM_WEP_KEYS];
        } WEP128;
    } u;
} ClientWifiConnect;


typedef struct _ClientWifiAPWPSConfig
{
    ULONG        wpsConfigMethods;
    USHORT        wpsState;
    UBYTE         isAPLocked;
    UBYTE *       UUID;
    UBYTE *          deviceName;
    UBYTE *   apPin;
    UBYTE         apPinLength;
} ClientWifiAPWPSConfig;

typedef struct _CLIENT_WIFI_AP_CONFIG_PARAMS
{
    USHORT            apStandard;
    UBYTE *           apSSID;
    ULONG             apChannel;
    UBYTE             apBroadcastSSID;
    ClientWifiEncryption   apEncryption;
    ClientWifiConnect      apConnectionKey;
    ClientWifiAPWPSConfig  apWPSConfig;
}CLIENT_WIFI_AP_CONFIG_PARAMS;

typedef struct _CLIENT_WIFI_AP_PREFERENCE
{
    UBYTE            interface;
    UBYTE            power_state;
}CLIENT_WIFI_AP_PREFERENCE;


/**************************************/
typedef struct _CLIENT_UPNP_MEDIASERVER_PROPERTIES
{
    UBYTE *manufacturer_name;
    UBYTE *model_desc;
    UBYTE *model_name;
    UBYTE *model_number;
    UBYTE *server_header;
    CLIENT_UPNP_CLIENT_DESCRIPTION_INFO upnp_client_info;
} CLIENT_UPNP_MEDIASERVER_PROPERTIES;

typedef enum _CLIENT_UPNP_DEVICE_MODEL_DESC_SUFFIX_
{
    UPNP_DEVICE_MODEL_DESC_SUFFIX_STB_ID,
    UPNP_DEVICE_MODEL_DESC_SUFFIX_STB_SERIAL_NUMBER,
    UPNP_DEVICE_MODEL_DESC_SUFFIX_MAX_ID
}CLIENT_UPNP_DEVICE_MODEL_DESC_SUFFIX_TYPE;

typedef struct _CLIENT_SESSION_SETTINGS
{
    ULONG start_type;
    ULONG queue_option;
    ULONG max_active_transcode_session;
    ULONG max_active_transfer_session;
}CLIENT_SESSION_SETTINGS;

typedef struct _CLIENT_WIFI_TIMEOUT_CONFIG
{
    UBYTE timeout_type;
    ULONG timeout;
} CLIENT_WIFI_TIMEOUT_CONFIG;

typedef struct _FRONTEND_TUNERS_INFO {
    FRONTEND_TYPE frontend_type;
    UBYTE max_tuners;
} FRONTEND_TUNERS_INFO;

typedef struct _DHCP_VENDOR_CLASS_ID_INFO {
    INSTALLATION_MODE installationMode;
    UBYTE  nw_iface_name[MAX_NUM_COEXISTING_NW_INTERFACES][MAX_IFACE_NAME_LENGTH];
    UBYTE dhcp_Vendor_class_id[MAX_NUM_COEXISTING_NW_INTERFACES][MAX_LEN_DHCP_VENDOR_CLASS_ID_LEN];
} DHCP_VENDOR_CLASS_ID_INFO;

/*Configuration setting of each front end type {#FRONTEND_TYPE} */
typedef struct _FRONTEND_CONFIGURATION {
    FRONTEND_TUNERS_INFO tuner_info;
    UBYTE num_active_tuners;
    UBYTE num_recordings;
    UBYTE num_passive_tuners;   /*Not used in current scope. Will be used in furture */
    UBYTE is_live_tuner_reserved;
} FRONTEND_CONFIGURATION;

typedef struct _CLIENT_SWITCH_MODES
{
    USHORT network_index;
    USHORT port_index;
    UBYTE connection_type;
}CLIENT_SWITCH_MODES;

typedef struct _SYSTEMSTATE_FRONTEND_TUNERS_INFO
{
    USHORT system_state;
    FRONTEND_TUNERS_INFO frontend_tuner_info;
} SYSTEMSTATE_FRONTEND_TUNERS_INFO;


typedef struct _APP_MENU_BLOCK_DEFAULT_CONFIG {
    UBYTE block_state;
    UBYTE block_menu_item_count;
    ULONG block_menu_item_id[SAFE_ARRAY_SIZE(EPGE_MAX_STATIC_BLOCK_MENU_ITEM_COUNT)];
} APP_MENU_BLOCK_DEFAULT_CONFIG;

typedef struct _SATCR_DEVICE_INFO
{
    UBYTE   maximum_user_band;
    LONG    user_band_freq[MAX_USERBAND];
    USHORT  freq_to_tuner_map[MAX_USERBAND];
    USHORT  client_network_idx;
} SATCR_DEVICE_INFO;

typedef struct _SATCR_DEVICE_CONFIG
{
    UBYTE   maximum_user_band;
    LONG    user_band_freq[MAX_USERBAND];
    USHORT  freq_to_tuner_map[MAX_USERBAND];
}SATCR_DEVICE_CONFIG;

/* dependancy form ts for CLIENT_NETWORK_INFO (onsim) */
typedef struct _TRANSPORT_STREAM
{
    UBYTE           ts_name[EPGE_NV_MAX_SATELLITE_NAME];
    DELIVERY_DESC   ts_delivery_descriptor;
    UBYTE           ts_extra_info;
    USHORT          ts_tid;
    USHORT          ts_nid;
} TRANSPORT_STREAM;

/* To read project default configuration details of prepaid service expiration */
typedef struct _CLIENT_DEFAULT_PS_CONFIG
{
    ULONG start_date;   /* Date and time on which the notification feature has to be started */
    UBYTE threshold_days; /* Number of days from the current date to the expiration  date */
    UBYTE timeout;    /* Number of seconds to keep the OSD after the information banner has disappeared */
    UBYTE periodicity; /* Days to wait before again displaying the on-screen notification */
} CLIENT_DEFAULT_PS_CONFIG;

typedef struct _AUTOFAV_SUPPRESSED_SVC_TYPES
{
    UBYTE        num_svc_types;
    SERVICE_TYPE svc_types[EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES];
} AUTOFAV_SUPPRESSED_SVC_TYPES;

typedef struct _STAT_ENG_CHANNEL_CHANGE_WEIGHTAGE
{
    UBYTE weightage_mask;
    UBYTE weightage_of_duration;
    UBYTE weightage_of_hit;
    UBYTE weightage_of_start_time;
} STAT_ENG_CHANNEL_CHANGE_WEIGHTAGE;

typedef struct _STAT_ENG_WEEK_IMPORTANCE
{
    UBYTE size;
    UBYTE week_importance[EPGE_NV_MAX_AUTO_FAV_WEEKS];
} STAT_ENG_WEEK_IMPORTANCE;

typedef struct _STAT_ENG_CONFIG_PARAMS
{
    USHORT autofav_list_size;
    ULONG min_threshold_time;
    ULONG idle_time;
    UBYTE  data_overwrite_duration;
    STAT_ENG_CHANNEL_CHANGE_WEIGHTAGE channel_change_weightage;
    STAT_ENG_WEEK_IMPORTANCE stat_eng_week_imp;
    UBYTE min_persist_duration;
} STAT_ENG_CONFIG_PARAMS;

typedef struct _STAT_ENG_SERVICE_SUPPRESSION_LIST
{
    UBYTE size;
    SERVICE_REF se_service_ref[MAX_SE_SUPPRESSED_SERVICES];
}STAT_ENG_SERVICE_SUPPRESSION_LIST;

typedef struct _STAT_ENG_GENRE_SUPPRESSION_LIST
{
    UBYTE size;
    UBYTE genre[MAX_SE_SUPPRESSED_GENRES];
}STAT_ENG_GENRE_SUPPRESSION_LIST;

typedef struct _STAT_ENG_SERVICE_TYPE_SUPPRESSION_LIST
{
    UBYTE size;
    SERVICE_TYPE service_type[MAX_SE_SUPPRESSED_SERVICE_TYPES];
}STAT_ENG_SERVICE_TYPE_SUPPRESSION_LIST;

typedef struct _STAT_ENG_GENRE_COMBOS
{
    UBYTE main_genre;                   /*Value of main genre*/
    UBYTE no_of_subgenres;              /*No of subgenres for main_genre*/
    UBYTE subgenres[MAX_SE_SUBGENRES];  /*Value of all subgenres for main_genre*/
}STAT_ENG_GENRE_COMBOS;

typedef enum _AUTO_FAVOURITE_CH_VIEWING_DATA_MASK
{
 /* These constants reflect values defined in Statistics Engine. */
    AF_CH_VIEWING_DATA_MASK_NONE        = 0x00,
    AF_CH_VIEWING_DATA_MASK_DURATION    = 0x01,
    AF_CH_VIEWING_DATA_MASK_HIT         = 0x02,
    AF_CH_VIEWING_DATA_MASK_START_TIME  = 0x04,
    AF_CH_VIEWING_DATA_MASK_ALL         = 0x07
} AUTO_FAVOURITE_CH_VIEWING_DATA_MASK;

typedef struct _ONS_CLIENT_PCN_ORDERING_RANGE_
{
    ULONG type_mask;/*Service type mask OR Delivery type mask*/
    UBYTE  valid_bit;
    USHORT start_PCN;
    USHORT end_PCN;
} ONS_CLIENT_PCN_ORDERING_RANGE;

typedef enum _ONS_CLIENT_PCN_ORDERING_TYPE_
{
    ONS_CLIENT_PCN_ORDERING_TYPE_NONE,
    ONS_CLIENT_PCN_ORDERING_TYPE_SERVICE_TYPE,
    ONS_CLIENT_PCN_ORDERING_TYPE_DELIVERY_TYPE
}ONS_CLIENT_PCN_ORDERING_TYPE;

/* Flash File Content Tag - Valid if storage is ONS_STORAGE_TYPE_FLASH
   Each content tag corresponds to a strcuture, reading and writing on the files
   should be done via those strcutures, conversion needs to be done to cache
   format */
typedef enum _ONS_CONTENT_TAG
{
    ONS_CONTENT_TAG_1,  /* Corresponds to STORED_SERVICE_INFO_TAG_1 struct */
    ONS_CONTENT_TAG_2   /* Corresponds to STORED_SERVICE_INFO_TAG_2 struct */
} ONS_CONTENT_TAG;

typedef struct _CLIENT_NETWORK_CONFIG
{
    DELIVERY_DESC tuning_data;
    USHORT network_info_index;
} CLIENT_NETWORK_CONFIG;

typedef struct _CLIENT_NETWORK_INFO
{
    UBYTE               network_name[EPGE_NV_MAX_SATELLITE_NAME];
    USHORT              num_transponder;
    USHORT              network_id;
    DELIVERY_DESC       tuning_data;
    TRANSPORT_STREAM    *ts_list;
} CLIENT_NETWORK_INFO;

typedef enum _PUSH_GROUP_NAME_SOURCE
{
    PUSH_GROUP_NAME_SOURCE_EMM = 0,
    PUSH_GROUP_NAME_SOURCE_SI  = 1
} PUSH_GROUP_NAME_SOURCE;

typedef struct _CLIENT_PPC_PARAMS_SET
{
    ULONG min_resident_duration;
    ULONG min_future_duration;
    ULONG min_download_duration;
} CLIENT_PPC_PARAMS_SET;

typedef struct _CLIENT_PPCCONFIG_CONTROL
{
    UBYTE ppc_target_set;
    CLIENT_PPC_PARAMS_SET  ppc_params[CLIENT_PPC_TARGET_SET];
} CLIENT_PPCCONFIG_CONTROL;

/* IP Configuration Info */
typedef struct _CLIENT_IPCONFIG_CONTROL
{
    UBYTE       source;
    UBYTE       version;
    UBYTE       ip_address[MAX_IP_ADDR_LEN];
    UBYTE       subnet[MAX_IP_ADDR_LEN];
    UBYTE       gateway[MAX_IP_ADDR_LEN];
    UBYTE       pri_dns[MAX_IP_ADDR_LEN];
    UBYTE       sec_dns[MAX_IP_ADDR_LEN];
    UBYTE       device_type;
} CLIENT_IPCONFIG_CONTROL;

/* To read project default configuration details of subscription expiration (low balance info) */
typedef struct _CLIENT_DEFAULT_SE_CONFIG
{
    UBYTE feature_active;       /* Low balance feature active state. 1 == ACTIVE; 0 == INACTIVE.*/
    USHORT min_recharge_amount;
    UBYTE threshold_format;     /* 1 == Days;  2 == Balance amount*/
    USHORT warning_threshold;
    USHORT critical_threshold;
    USHORT time_of_day;          /* Time of day to show OSD. Format is 0800 for 8AM, 2000 for 8 PM*/
    USHORT periodicity;          /* Periodicity between OSDs. In minutes */
} CLIENT_DEFAULT_SE_CONFIG;

typedef struct _USER_PRIVATE_DATA_COLLECTION_CONFIG
{
    /* Gives the time out value, as the cycle
    time for the private data collection varies from project to project */
    ULONG PDTTimeOut;
    /* Gives the TableId value for collectio of
            private radio channel data */
    UBYTE TableId;
    /* Gives the stream type value pointing the
        PMT PID of private radio channel data */
    UBYTE StreamType;
}USER_PRIVATE_DATA_COLLECTION_CONFIG;

typedef struct _SERIES_DELIMITERS
{
    ULONG group_name;
    ULONG chapter_number;
    ULONG episode_name;
}SERIES_DELIMITERS;

/* Configuration parameter for service tune block */
typedef struct _SERVICE_TUNE_BLOCK_PARAMS{
    USHORT  region_block_index;
    USHORT  personal_bit_value;
    ULONG  service_cache_type_mask;
    ULONG  service_type_mask;
} SERVICE_TUNE_BLOCK_PARAMS;

typedef enum _SI_EVENT_MASK_
{
    SI_EVENT_MASK_UNDEF                         = 0x0000,
    SI_EVENT_MASK_BAT                           = 0x0001,
    SI_EVENT_MASK_SDT                           = 0x0002,
    SI_EVENT_MASK_NIT                           = 0x0004,
    SI_EVENT_MASK_EIT_PF                        = 0x0008,
    SI_EVENT_MASK_EIT_SCH                       = 0x0010,
    SI_EVENT_MASK_PDT                           = 0x0020,
    SI_EVENT_MASK_EIT_REF                       = 0x0040,
    SI_EVENT_MASK_AZ_LIST_SEARCH_RESULT_READY   = 0x0080,
    SI_EVENT_MASK_TDT                           = 0x0100,
    SI_EVENT_MASK_NIT_SUB_TABLE_SIGN_FAILED     = 0x0200,
    SI_EVENT_MASK_TOT                           = 0x0400
} SI_EVENT_MASK;

typedef enum _TABLE_TYPE_LINKAGE_DESC
{
    TABLE_TYPE_BAT = 1,
    TABLE_TYPE_NIT = 2
} TABLE_TYPE_LINKAGE_DESC;

typedef enum _PPV_TYPE
{
    PPV_TYPE_UNKNOWN= 0,
    PPV_TYPE_IPPV   = 1,
    PPV_TYPE_OPPV   = 2,
    PPV_TYPE_MIPPV  = 3,
    PPV_TYPE_MOPPV  = 4,
    PPV_TYPE_TPPV   = 5
} PPV_TYPE;

typedef enum _SIGNING_TABLE_TYPE
{
    NIT_TABLE_SIGNING   = 0x01,
    BAT_TABLE_SIGNING   = 0x02
} SIGNING_TABLE_TYPE;

typedef enum _LNB_CONNECTION_TYPE
{
    CONNECTION_TYPE_DIRECT,
    CONNECTION_TYPE_DISEQC,
    CONNECTION_TYPE_MULTISWITCH
}LNB_CONNECTION_TYPE;

typedef enum _AD_DATA_SOURCE{
    AD_DATA_SOURCE_MHC,
    AD_DATA_SOURCE_IP
}AD_DATA_SOURCE;

typedef enum _PVR_CAPABILITY_SUPPORTED_MASK_
{
    PVR_CAPABILITY_SUPPORTED_MASK_SCHEDULE_RECORD                           = 0x0001,
    PVR_CAPABILITY_SUPPORTED_MASK_MANUAL_RECORD                           = 0x0002,
    PVR_CAPABILITY_SUPPORTED_MASK_SCHEDULE_SERIES                           = 0x0004,
    PVR_CAPABILITY_SUPPORTED_MASK_CONTENT_DOWNLOAD                       = 0x0008,
    PVR_CAPABILITY_SUPPORTED_MASK_VOD                       = 0x0010,
    PVR_CAPABILITY_SUPPORTED_MASK_ALL                           = 0xFFFF
} PVR_CAPABILITY_SUPPORTED_MASK;

typedef enum _SERVICE_LIST_SOURCE_TYPE
{
    SERVICE_LIST_SOURCE_TYPE_FAVOURITE = 2,
    SERVICE_LIST_SOURCE_TYPE_PROFILE_SERVICE = 3
} SERVICE_LIST_SOURCE_TYPE;

typedef enum _SERVICE_CACHE_TYPE_MASK
{
    SERVICE_CACHE_TYPE_MASK_UNKNOWN            =(0x00000000),
    SERVICE_CACHE_TYPE_MASK_BROADCASTER        =(0x00000001),
    SERVICE_CACHE_TYPE_MASK_FTA                =(0x00000002),
    SERVICE_CACHE_TYPE_MASK_ALL                =(0x0fffffff)
} SERVICE_CACHE_TYPE_MASK;

typedef enum _EIT_ACQUISITION_SOURCE
{
    EIT_ACQUISTION_SOURCE_UNDEF            = 0,
    EIT_ACQUISTION_SOURCE_BROADCAST        = 1,
    EIT_ACQUISTION_SOURCE_IP               = 2,
    EIT_ACQUISTION_SOURCE_BROADCAST_AND_IP = 3
} EIT_ACQUISITION_SOURCE;

/*DB refresh and defragment info */
typedef struct _DB_REFRESH_INFO
{
    SERVICE_LIST_SOURCE_TYPE list_source_type; /*Source type for which refresh
                                                is required i.e., Profile or Favourites*/
    BOOLEAN defragment; /*Defragment of servicelist
                                    is require on BAT Update or not*/
}DB_REFRESH_INFO;

/* Enumeration containing Feature Authorization Types.*/
typedef enum _FEATURE_AUTHORIZATION_TYPE
{
    FEATURE_AUTHORIZATION_TYPE_NONE = 0x00,             /*<! No authorization required */
    FEATURE_AUTHORIZATION_TYPE_CA_PERSONAL_BITS = 0x01, /*<! Authorize based on CA Personal bits */
    FEATURE_AUTHORIZATION_TYPE_CA_SERVICE_ID = 0x02,    /*<! Authorize based on CA service id */
    /* Any new Authorization has to be added here */
    FEATURE_AUTHORIZATION_TYPE_INVALID = 0x04           /*<! Invalid Authorization type */
} FEATURE_AUTHORIZATION_TYPE;

/* structure containing CA personal bit info. */
typedef struct _CA_PERSONAL_BIT_INFO
{
    USHORT    region_id;
    USHORT   bit_position;
    /* This auth bit flag value tells, whether the Feature has to be authorized
       on bit set or reset status */
    BOOLEAN  authorization_flag;
} CA_PERSONAL_BIT_INFO ;

/* structure containing CA service info. */
typedef struct _CA_SERVICE_INFO
{
    USHORT ca_service_id;
} CA_SERVICE_INFO;

/* Structure for Feature Authorization Information */
typedef struct _FEATURE_AUTHORIZATION_INFO
{
    FEATURE_ID feature_id;                          /*<! Feature to authorize */
    FEATURE_AUTHORIZATION_TYPE authorization_type;  /*<! Authorization type / meathodology */
    union
    {
        CA_PERSONAL_BIT_INFO  ca_per_bit_info;
        CA_SERVICE_INFO       ca_service_info;
    } data;
} FEATURE_AUTHORIZATION_INFO;

/* Structure for Feature Personal Bit Information */
typedef struct _FEATURE_PERSONAL_BIT_INFO
{
    UBYTE region_id;
    USHORT start_bit_position;
    USHORT end_bit_position;
    FEATURE_ID feature_id;
}FEATURE_PERSONAL_BIT_INFO;

/* Device ID type */
typedef enum
{
    DEVICE_ID_TYPE_NONE,
    DEVICE_ID_TYPE_STB,
    DEVICE_ID_TYPE_CHIP,
    DEVICE_ID_TYPE_CARD
} DEVICE_ID_TYPE;

typedef struct _PRIMETIME_CONFIGURATION
{
    USHORT start_time;  /* Format of hh:mm example: 1230 =>(12hh:30mm))*/
    USHORT duration;    /* in seconds */
    USHORT start_guard_duration; /* in seconds */
    USHORT end_guard_duration;  /* in seconds */
    USHORT prime_channels[EPGE_MAX_NUM_PRIMETIME_COLLECTION_SIGNUP]; /* Pseudo Channel numbers. */
    UBYTE  enable_state; /* Would be used on NVRAM reset*/
}PRIMETIME_CONFIGURATION;

typedef struct _CONNECTION_MANAGER_CONFIG
{
    UBYTE retries;  /*Retries value for Connection Manager server*/
    UBYTE timeout;  /*Timeout value for Connection Manager server*/
}CONNECTION_MANAGER_CONFIG;

/* Enumeration defines parental rating type when parental rating is not handle by CA
*/
typedef enum _PARENTAL_HANDLE_MASK
{
    PARENTAL_HANDLE_MASK_NONE = 0x00,             /*<! CA Based parental rating*/
    PARENTAL_HANDLE_MASK_SI = 0x01,               /*<! SI parental based (Legacy)  */
    PARENTAL_HANDLE_MASK_MW = 0x02                /*<! Middleware parental based  */
} PARENTAL_HANDLE_MASK;

typedef struct _AUTO_HW_TEST_SETTINGS
{
    UBYTE file_path[AUTO_HW_TEST_SETTINGS_STR_LENGTH];      /* Path to create the file */
    UBYTE file_text[AUTO_HW_TEST_SETTINGS_STR_LENGTH];      /* String which will be written into the file */
    UBYTE mode[AUTO_HW_TEST_SETTINGS_MODE_STR_LENGTH];      /* Mode in which file has to be opened */
    USHORT delay;                                           /* Delay in milliseconds before reboot */
} AUTO_HW_TEST_SETTINGS;

/*All Applications who want to use SEED and KEY pair must be added here */
typedef enum _CRYPTO_SEED_KEY_PAIR_TYPE
{
    CRYPTO_SEED_KEY_PAIR_TYPE_NONE = 0x0,
    CRYPTO_SEED_KEY_PAIR_TYPE_MOCA
}CRYPTO_SEED_KEY_PAIR_TYPE;

/* SEED and KEY PAIR struct to be hold client defined values */
typedef struct _CLIENT_CRYPTO_SEED_KEY_PAIR
{
    CRYPTO_SEED_KEY_PAIR_TYPE type;
    ULONG seed_length;
    UBYTE *seed_data;
    ULONG key_length;
    UBYTE *key_data;
}CLIENT_CRYPTO_SEED_KEY_PAIR;

#define DLDMGWMHC_MAX_APP_NAME_LEN         32
#define DLDMGWMHC_MAX_FILE_DIR_LEN         64

/* IPC software download application container info */
typedef struct _DLDMGWMHC_APP_CONT_CONFIG
{
    char                        app_name[DLDMGWMHC_MAX_APP_NAME_LEN];
    UBYTE                       app_id;
    USHORT                      app_root_pid;
    UBYTE                       max_open_files;
}DLDMGWMHC_APP_CONT_CONFIG;

typedef struct _DLDMGWMHC_CONFIG
{
    DLDMGWMHC_APP_CONT_CONFIG   mhc_ac_info;
    UBYTE                       linkage_desc_type;
    char                        file_download_dir[DLDMGWMHC_MAX_FILE_DIR_LEN];
}DLDMGWMHC_CONFIG;

typedef struct AUTO_STANDBY_REBOOT_CONFIG_
{
    /* min_stb_run_time: this variable config is
            This variable value says, After how many hours of STB run, we need to reboot STB.
            example: defined as 10 hours means, STB will try to reboot after 10 hours when it goes to standby */
    ULONG   min_stb_run_time;                   /* in sec */

    /* min_wait_time_in_user_standby: this variable config is
            If user gone to standby and STB will wait for "min_wait_time_in_user_standby" time in standby to reboot.
            immediately, we should not reboot as user may goes back to AV immediately.So, we need to wait for some time
            which can be defined in "min_wait_time_in_user_standby"
    */
    ULONG   min_wait_time_in_user_standby;      /* in sec */

    /* min_guard_time_in_standby_reboot: this variable config is for recording/download
            This guard time value is used check before STB reboot any recording/download 's start with in "min_guard_time_in_standby_reboot"
            This will avoid any recording/download failure.

            Example : min_guard_time_in_standby_reboot = 600 ( 10 mins)
            11.00 PM                           6 AM
            |----------------------------------|
                    11.30 - 11.45
                       |
                       ------------- Recording Scheduled
                now box met all condition to reboot at 11.22, then box checks any recording start wih in define value of "min_guard_time_in_standby_reboot"
                If starts, box will not reboot and it wait for download/recording completion.
    */
    ULONG   min_guard_time_in_standby_reboot;      /* in sec */

    /* min_stb_run_time_CE: this variable config specifies the time in seconds after which STB should reboot in CE mode
            This variable value says, After how many hours of STB run in CE mode, we need to reboot STB.
            example: defined as 72 hours (259200 seconds) means, STB will try to reboot after 72 hours when it goes to standby in CE mode
            Default: 72 hours = 259200 seconds
    */
    ULONG   min_stb_run_time_CE;                   /* in sec */

    /* reboot_confirmation_timeout: this variable config specifies the timeout in seconds for reboot confirmation
            This timeout value is used to wait for reboot confirmation from the system.
            If confirmation is not received within this timeout, the reboot process will proceed.
            Default: 1 minute = 60 seconds
    */
    ULONG   reboot_confirmation_timeout;           /* in sec */
}AUTO_STANDBY_REBOOT_CONFIG;

typedef struct CLIENT_CURRENCY_CODE_
{
    UBYTE currency[CURRENCY_CODE_STR_LEN];
}CLIENT_CURRENCY_CODE;

typedef enum _CLOUD_SYNC_FEATURE_
{
    CLOUD_SYNC_FEATURE_MASK_NONE     = 0x00,
    CLOUD_SYNC_FEATURE_MASK_ALL      = 0xFF
} CLOUD_SYNC_FEATURE_MASK;

/* Structrue for client based DEVICE info */
typedef struct
    _CLIENT_USB_DEVICE_INFORMATION
    {
        ULONG   vendor_id;
        ULONG   product_id;
    }CLIENT_USB_DEVICE_INFORMATION;

typedef struct
    _CLIENT_DEVICE_INFORMATION
    {
        USHORT list_size;
        CLIENT_USB_DEVICE_INFORMATION *usb_device_info;
    }CLIENT_DEVICE_INFORMATION;

/* Structure for DCSS reporgramming configuration */
typedef struct _DCSS_REPROGRAMMING_CONFIGURATION
{
    ULONG scan_range;
    ULONG scan_resolution;
    UBYTE dynamic_dcss_flag;
    UBYTE inverto_frame_format;
    ULONG delay_for_test_scan;
    ULONG ts_scan_in_standby;
    UBYTE inverto_lnb_type;
}DCSS_REPROGRAMMING_CONFIGURATION;

typedef struct _KEY_MAPPING_INFO
{
    ULONG key_event;                    /* Key like EV_IR_KEY_PRIVATE_004 */
    UBYTE key_value;                    /* value of e_HOT_KEY like EXIT */
}KEY_MAPPING_INFO;

#ifdef WIN32
    #ifdef EXTERN_CLIENT_API
        /* For compiling as dll in Windows platform */
        #ifdef CLIENTDLL_EXPORTS
            #define CLIENTDLL_API __declspec(dllexport)
        #else
            #define CLIENTDLL_API __declspec(dllimport) /* Not used */
        #endif
    #else
        /* Windows Platform for Simulation */
        #include "client_cfg_win32.h"
    #endif
#else
    /* For STB build */
    #ifndef EXTERN_CLIENT_API
    #define EXTERN_CLIENT_API
    #endif
    /* empty definition for STB */
    #define CLIENTDLL_API
#endif

/* Client config value for boot on suspend launch criteria */
typedef enum _app_booton_suspend_criteria_type
{
    APP_BOOTON_SUSPEND_CRITERIA_TYPE_PROVISION_STATUS       = 0,
    APP_BOOTON_SUSPEND_CRITERIA_TYPE_SYSTEM_TIME_STATUS     = 1,
    APP_BOOTON_SUSPEND_CRITERIA_TYPE_MAX                    = 2
} APP_BOOTON_SUSPEND_CRITERIA_TYPE;

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
typedef enum ott_app_name_comparision_type
{
    OTT_APP_NAME_COMPARISION_INVALID = -1,
    FULL_APP_NAME_COMPARISION = 0,
    SUB_APP_NAME_COMPARISION = 1,
    OTT_APP_NAME_COMPARISION_MAX
} OTT_APP_NAME_COMPARISION_TYPE;

typedef struct _PREINTOTTAPPS_SUPPORTED_APP_INFO
{
    UBYTE supported_app_Name[OTTAPPS_NAME_LENGTH_MAX];
    OTT_APP_NAME_COMPARISION_TYPE app_name_comparision_type;
}PREINTOTTAPPS_SUPPORTED_APP_INFO;
#endif /*FEATURE_PRE_INTEGRATED_OTT_APPS*/

#define TIMEZONE_ISO3166_ALPHA3_MAX           3
#define TIMEZONE_SOFTLINK_LENGTH_MAX          64
#define TIMEZONE_PREFIX_LENGTH_MAX            64
#define TIMEZONE_LENGTH_MAX                   64
#define TIMEZONE_OFFSET_LENGTH_MAX            6

typedef struct _TIME_ZONE_COUNTRY_DATA
{
    UBYTE country_code[TIMEZONE_ISO3166_ALPHA3_MAX+1];             /* Country code in ISO_3166-1_alpha-3*/
    UBYTE time_zone_value[TIMEZONE_LENGTH_MAX+1];                   /* Timezone value  */
    UBYTE time_zone_offset[TIMEZONE_OFFSET_LENGTH_MAX+1];           /* Timezone offset */
} TIME_ZONE_COUNTRY_DATA;

/* data structure defined for bluetooth storage configuration*/
#define BLUETOOTH_STORAGE_PATH_LENGTH            (64) /*!< Maximum length of Bluetooth Storage location. e.g. /mnt/flash/bluetooth >*/

typedef struct _BLUETOOTH_CONFIG
{
    uint32_t bluez_scan_start_delay; /*In Milisecond*/
    BOOLEAN storage_deletion_enabled;
    UBYTE storage_path[BLUETOOTH_STORAGE_PATH_LENGTH];
}BLUETOOTH_CONFIG;

typedef enum _LINKAGE_DESC_DATA
{
    LINKAGE_DESC_DATA_HOPPING_TRANSPONDER = 0x01,
    LINKAGE_DESC_DATA_DCSSLNBREPROGRAMSCAN,
    LINKAGE_DESC_DATA_ON_SCREEN_LANGUAGE_ENABLE,
    LINKAGE_DESC_DATA_NO_SIGNAL,
    LINKAGE_DESC_DATA_PERIODICREBOOT,
    LINKAGE_DESC_DATA_FP_MONITOR
}LINKAGE_DESC_DATA;

typedef struct  _PERIODIC_REBOOT_SETTINGS
{
    ULONG periodic_reboot_start_time; /*Start time in HHMM as Local Time of day (0000) to check periodic reboot. 00 means Midnight*/
    ULONG periodic_reboot_end_time;   /*End time in HHMM as Local time of day to check periodic reboot. 500 means 5A.M. in the morning*/
    ULONG minimun_periodic_reboot_time; /*Number of days after which periodic reboot occurs*/
    ULONG threshold_reboot_time;               /*Additional number of days after minimum period reboot time to check for periodic reboot*/
    ULONG inactivity_period;                       /* STB inactivity in hours in Normal mode after which periodic reboot occur */
}PERIODIC_REBOOT_SETTINGS;

typedef struct _FALLBACK_TS_SCAN_INDEX_RANGE
{
    UBYTE start_index; /* Start index from the list of TPs in client.h to perform Fallback TS scan */
    UBYTE end_index;   /* End index from the list of TPs in client.h to perform Fallback TS scan */
}FALLBACK_TS_SCAN_INDEX_RANGE;

/* Holds the commerical icon client config data */
typedef struct _CLIENT_COMMERCIAL_ICON_INFO_
{
    ULONG refresh_interval; /* in minutes */
    USHORT max_retry_count;
    USHORT retry_interval; /* in minutes */
    UBYTE linkage_type;
    UBYTE rule_file_url[COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH];
    UBYTE icon_file_path[COMMERCIAL_ICON_MAX_ICON_FILE_PATH_LENGTH];
    UBYTE icon_file_name[COMMERCIAL_ICON_MAX_ICON_FILE_NAME_LENGTH];
}CLIENT_COMMERCIAL_ICON_INFO;

/* Holds TPLIST PAIT Application Type and App ID configuration */
typedef struct _TPLIST_PAIT_APP_INFO
{
    UBYTE app_type;
    UBYTE app_id;
} TPLIST_PAIT_APP_INFO;

#ifdef EXTERN_CLIENT_API

/********************************************************************
    Client API declarations for exporting the functions as DLL
    for the simulator build.
 ********************************************************************/
extern CLIENTDLL_API STATUS CLIENT_GetDeafultAutoHWTestSettings(AUTO_HW_TEST_SETTINGS* auto_hw_test_settings);

extern CLIENTDLL_API STATUS CLIENT_InitialiseDefaultFolders(
    void **folder);

extern CLIENTDLL_API USHORT CLIENT_GetPrimaryBroadcasterNetworkId(void);

extern CLIENTDLL_API STATUS CLIENT_GetBroadcasterNetworkIdList(
    _out_ USHORT **nw_ids, _out_ UBYTE *no_of_nw_ids);

extern CLIENTDLL_API USHORT   CLIENT_EntryPointType(void);

extern CLIENTDLL_API UBYTE*   CLIENT_DefaultEntryPointName(
    USHORT entry_point_index);

extern CLIENTDLL_API USHORT    CLIENT_DefaultStartupEntryPointIndex(void) ;

extern CLIENTDLL_API USHORT   CLIENT_DefaultRegionId(void);

extern CLIENTDLL_API SHORT    CLIENT_DefaultLocalTimeOffsetMins(void);

extern CLIENTDLL_API USHORT   CLIENT_DefaultBannerTimeoutSecs(void);

extern CLIENTDLL_API USHORT   CLIENT_DefaultBookedProgramAlertTime (void);

extern CLIENTDLL_API UBYTE    CLIENT_DefaultAutoTuneOption(void);

extern CLIENTDLL_API UBYTE    CLIENT_DefaultNoSubtitlesOnSameAudioOption (void);

extern CLIENTDLL_API UBYTE    CLIENT_DefaultUrgentMailOn(void);

extern CLIENTDLL_API BYTE     CLIENT_DefaultPercentageVolLevel(void);

extern CLIENTDLL_API UBYTE    CLIENT_DefaultUHFChannel(void);

extern CLIENTDLL_API USHORT   CLIENT_NumClientFonts(void);

extern CLIENTDLL_API STATUS   CLIENT_GetClientFont(USHORT font_index,
    CLIENT_FONT_EX* client_font);

extern CLIENTDLL_API USHORT CLIENT_GetEMMRebootWaitTime(void);

extern CLIENTDLL_API SUBTITLE_FONTS*            CLIENT_GetDynamicFontList(void);

extern CLIENTDLL_API USHORT                     CLIENT_GetNumDynamicFontsInList(void);

extern CLIENTDLL_API USHORT CLIENT_NumITVClientFonts(void);

extern CLIENTDLL_API STATUS  CLIENT_GetITVClientFont(USHORT font_index,
    CLIENT_FONT_EX* client_font);

extern CLIENTDLL_API STATUS   CLIENT_getDefaultTuningData(
    USHORT entry_point_index, DELIVERY_DESC* delivery_desc);

extern CLIENTDLL_API STATUS   CLIENT_getDefaultAudioPrefLang (ISO639* audio_pref_lang);

extern CLIENTDLL_API STATUS   CLIENT_getDefaultSubtitlePrefLang (ISO639* subtitle_pref_lang);

extern CLIENTDLL_API STATUS   CLIENT_getDefaultBoxLang (ISO639* def_box_long);

extern CLIENTDLL_API STATUS   CLIENT_getDefaultLnbConfig (LNB_CONFIG* lnb_config);

extern CLIENTDLL_API TV_ASPECT_RATIOS     CLIENT_DefaultAspectRatio (void);

extern CLIENTDLL_API CHANNEL_MODE         CLIENT_DefaultUHFBandPlan (void);

extern CLIENTDLL_API DEF_LINE_STD         CLIENT_DefaultLineStd(void);

/* XTV related client default settings */
extern CLIENTDLL_API LONG     CLIENT_GetDeletionMode(void);
extern CLIENTDLL_API LONG     CLIENT_GetReviewBufferDuration(void);
extern CLIENTDLL_API LONG     CLIENT_GetStartRecordGuardTime (void);
extern CLIENTDLL_API LONG     CLIENT_GetEndRecordGuardTime (void);
extern CLIENTDLL_API USHORT   CLIENT_GetRBStartTime(void);
extern CLIENTDLL_API LONG     CLIENT_GetRecordAllowedLatency (void);

/* Booking priority related client default settings */
extern CLIENTDLL_API ULONG    CLIENT_GetUserExplicitEventBookingPriority (void);
extern CLIENTDLL_API USHORT   CLIENT_GetTunerConflictTimeout (void);
extern CLIENTDLL_API USHORT   CLIENT_GetDiskConflictManualModeTimeout (void);
extern CLIENTDLL_API USHORT   CLIENT_GetDiskConflictWarningModeTimeout (void);
extern CLIENTDLL_API BOOLEAN CLIENT_Multi_Digital_Audio_Ports_Supported(void);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultIEC958OutputPref(void);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultHDMIOutputPref(void);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultDolbydigitalEnableStatus(void);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultDolbydigitalOutputmode(void);

extern CLIENTDLL_API UBYTE* CLIENT_GetDefaultEpgBuffer(void);

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
extern CLIENTDLL_API void CLIENT_GetNVRAMMapperDetails(UBYTE *mapper_elements,
    void **nvram_mapper);

extern CLIENTDLL_API STATUS CLIENT_GetNVRAMIdOrder(USHORT *no_of_itemids,
    void **nvram_item_id);

extern CLIENTDLL_API UBYTE CLIENT_GetNvramUpdateParamsVersion(void);
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

extern CLIENTDLL_API STATUS CLIENT_GetXTVEventPrivateDataItemOrder(
    USHORT *num_of_item, USHORT **xtv_private_item_id);

extern CLIENTDLL_API STATUS CLIENT_GetClientLnbConfigByIndex (
    _in_ USHORT client_index, _out_ LNB_CONFIG_EX* lnb_config);

extern CLIENTDLL_API STATUS CLIENT_GetClientNetworkInfo(_in_ USHORT network_id,
    _out_ CLIENT_NETWORK_INFO *info);

extern CLIENTDLL_API STATUS CLIENT_GetClientNetworkInfoByIndex(
    _in_ USHORT client_index, _out_ CLIENT_NETWORK_INFO *info);

extern CLIENTDLL_API STATUS CLIENT_GetClientNetworkInfoByNetworkID(
    _in_ USHORT network_id, _out_ CLIENT_NETWORK_INFO *info);

extern CLIENTDLL_API STATUS CLIENT_GetClientDefaultScartScreenFormat(
    SCART_PIN8_LEVELS *vcr_pin8_level, SCART_PIN8_LEVELS *tv_pin8_level);

extern CLIENTDLL_API STATUS CLIENT_GetClientDefaultScartVideoFormat(
    SCART_VIDEO_FORMATS *vcr_video_format,
    SCART_VIDEO_FORMATS *tv_video_format);

extern CLIENTDLL_API BOOLEAN
    CLIENT_NdsCardRequiredForCam(void);

extern CLIENTDLL_API VIDEO_STANDARDS CLIENT_DefaultVideoStandardType(void);

extern CLIENTDLL_API ULONG CLIENT_GetTeletextDefaultTransparencyLevel(void);

extern CLIENTDLL_API VIDEO_STOP_MODES CLIENT_GetVideoStopMode(void);

extern CLIENTDLL_API USHORT CLIENT_GetActiveHDPort(void);

extern CLIENTDLL_API UBYTE CLIENT_GetHdAspectRatio(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsWaitForFastLoadCompleteOnBootUp(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsNotifyFastLoadCompleteOnBootUp(void);

extern CLIENTDLL_API STATUS CLIENT_FastLoadCompleteDays(EIT_SCHED_DAYS *fast_load_days);

extern CLIENTDLL_API UBYTE CLIENT_GetHdDisplayFormat(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsHDSupported(void);

extern CLIENTDLL_API void CLIENT_GetScreenOffset(_out_ USHORT *vertical_offset,
    _out_ USHORT *horizontal_offset);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultVideoMode(void);

extern CLIENTDLL_API LONG CLIENT_GetLivePriority(void);

extern CLIENTDLL_API ULONG
    CLIENT_GetDownloadSpoofing_OUI_SSU_ProviderValue(void);

extern CLIENTDLL_API TABLE_TYPE_LINKAGE_DESC
    CLIENT_GetDownloadSpoofing_OUI_SSU_Table_Type(void);

extern CLIENTDLL_API STATUS CLIENT_GetClientNetworkConfigByIndex(
    _in_ USHORT client_index,
    _out_ CLIENT_NETWORK_CONFIG* client_network_config);

extern CLIENTDLL_API USHORT CLIENT_GetClientDiseqCModeByIndex(
    _in_ USHORT client_index, _out_ DISEQC_MODE* diseqc_mode);

extern CLIENTDLL_API USHORT CLIENT_GetFTABaseChannelNumber(void);

extern CLIENTDLL_API STATUS CLIENT_getPPVPasswordStatus(
    _out_ UBYTE *PPV_password_on);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultPinStatus(
    _out_ UBYTE *default_pin_status);

extern CLIENTDLL_API  BOOLEAN
    CLIENT_GetDefaultIRReceiverControlStatus(void);

extern CLIENTDLL_API  BOOLEAN CLIENT_IsAudioTypePrefOverLanguage(void);

extern CLIENTDLL_API  SAT_GENERIC_TUNING_MODE
    CLIENT_GetSatelliteTuningMode(void);

extern CLIENTDLL_API  void CLIENT_IsSubtitleEnabledStatus(BOOLEAN *subtitle);

extern CLIENTDLL_API  STATUS CLIENT_GetDefaultSiLanguagePref(
    _out_ ISO639* arg_default_si_lang);

extern CLIENTDLL_API  UBYTE CLIENT_GetIEC958AudioDelay(void);

extern CLIENTDLL_API  UBYTE CLIENT_GetHDMIAudioDelay(void);

extern CLIENTDLL_API  UBYTE CLIENT_GetDefaultIRUnitProtocol(void);

extern CLIENTDLL_API void* CLIENT_GetBissWord(USHORT biss_word_index);

extern CLIENTDLL_API BOOLEAN CLIENT_IsFirstTimeInstallationNeeded(void);

extern CLIENTDLL_API STATUS  CLIENT_getDefaultCALanguage(
    ISO639 *ca_lang);

extern CLIENTDLL_API BOOLEAN  CLIENT_IsMultipleGoForSubtitleEnabled (void);

extern CLIENTDLL_API STATUS CLIENT_DefaultIPConfig(
    CLIENT_IPCONFIG_CONTROL* ip_config);

extern CLIENTDLL_API BOOLEAN CLIENT_IsIPConfigSupportEnabled (void);

extern CLIENTDLL_API ULONG CLIENT_GetDefaultRecurringBookingPriority(void);

extern CLIENTDLL_API STATUS CLIENT_GetReturnpathDetails(
    RETURN_PATH_CFG_STRUCT *cfg);

extern CLIENTDLL_API STATUS CLIENT_GetReturnpathAvailabilityDetails(
    RETURN_PATH_CFG_STRUCT *cfg);

extern CLIENTDLL_API ULONG CLIENT_GetDefaultTtxtSubtitleTransparency (void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsUpdateAudioControlSettingsRequired(void);

extern CLIENTDLL_API STATUS CLIENT_GetCountryCodeMapperData(
    USHORT client_index, COUNTRY_CODE **mapper_table);

extern CLIENTDLL_API BOOLEAN CLIENT_IsAutoScanOnStartupEnabled(void);

extern CLIENTDLL_API ULONG CLIENT_GetDefaultExpirationTime(void);

extern CLIENTDLL_API ULONG CLIENT_GetDefaultPPVPushExpirationTime(void);

extern CLIENTDLL_API LONG CLIENT_GetHDDSpinDownDeviceID (void);

extern CLIENTDLL_API STATUS CLIENT_GetOCTConfigParam(
    OOB_CONFIG_PARAM *oob_config_param );

/* PDL Changes */
extern CLIENTDLL_API BOOLEAN CLIENT_IsPPCConfigSupportEnabled (void);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultPPCConfig (
    CLIENT_PPCCONFIG_CONTROL* ppc_config);
/* PDL Changes - END */

extern CLIENTDLL_API ULONG CLIENT_GetDefaultPPVExpirationDuration(void);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultAutoStandbySettings(
    _out_ void *settings);

extern CLIENTDLL_API LONG CLIENT_GetOtherNetworkServicesStorage(void);

extern CLIENTDLL_API USHORT CLIENT_GetFlashRecordWriteThreshold(void);

extern CLIENTDLL_API UBYTE CLIENT_GetFFSFTAFileVersion(void);

extern CLIENTDLL_API STATUS CLIENT_GetInteractiveExitKey(
    _out_ ULONG **itv_exit_event_list, _out_ USHORT *itv_exit_key_count);

extern CLIENTDLL_API STATUS CLIENT_GetITVExitMultikey(
    _out_ ULONG **itv_exit_multikey_list,
    _out_ USHORT *itv_exit_multikey_count);

extern CLIENTDLL_API USHORT CLIENT_GetNITCableVODotherNetworkId(void);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultFavUserName(USHORT user_index,
    UBYTE *user_name);

extern CLIENTDLL_API BOOLEAN CLIENT_IsAutoFECEnabled(void);

extern CLIENTDLL_API BOOLEAN CLIENT_XTV_General_Settings_Supported(void);

extern CLIENTDLL_API BOOLEAN CLIENT_Dolby_Digital_Settings_Supported(void);

extern CLIENTDLL_API BOOLEAN CLIENT_HD_Settings_Supported(void);

extern CLIENTDLL_API BOOLEAN CLIENT_Audio_Control_Supported(void);

extern CLIENTDLL_API BOOLEAN CLIENT_SCART_Settings_Supported(void);

extern CLIENTDLL_API ULONG CLIENT_GetMaxAllowedBookmarks (void);

/* MDU support */
extern CLIENTDLL_API BOOLEAN CLIENT_MDUSateliteDeliveryForFTAEnabled(void);

extern CLIENTDLL_API USHORT CLIENT_MDUDefaultSateliteDeliveryRegionID(void);

extern CLIENTDLL_API BOOLEAN CLIENT_NDSHybridModulaionForDVBS2Enabled(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsSignedNITEnable(void);

extern CLIENTDLL_API USHORT  CLIENT_GetDefaultVideoDisplayMode(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsRegionIdFromCardSupported(void);

extern CLIENTDLL_API ULONG CLIENT_GetMaxAllowedNumPushEvents(void);

extern CLIENTDLL_API STATUS CLIENT_GetTestNetworkId(USHORT *test_network_id);

extern CLIENTDLL_API BOOLEAN CLIENT_IsVolumeCompensationEnabled(void);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultCallerIDDisplayDuration(void);

extern CLIENTDLL_API STATUS CLIENT_GetSatelliteName(
    _in_ DELIVERY_DESC tuning_data, _out_ UBYTE* satellite_name);

extern CLIENTDLL_API BOOLEAN CLIENT_DisableSubtitlesInDefaultLanguage(void);

extern CLIENTDLL_API ULONG CLIENT_GetSoftwareDownloadStandbyWaitTime(void);

extern CLIENTDLL_API ULONG CLIENT_GetXTVSuppressionExpiryTimeInSecs(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsBoxInfoEnabled(void);

extern  CLIENTDLL_API UBYTE CLIENT_GetDefaultLNBMode(void);

extern  CLIENTDLL_API STATUS CLIENT_GetUserNvramResetItemList(
    void *reset_item_list);

extern CLIENTDLL_API ULONG CLIENT_MonitorSITableLoadStatusWhileScanning(void);

extern CLIENTDLL_API USHORT CLIENT_GetInvalidPseudoChannelNumber(void);

extern CLIENTDLL_API  BOOLEAN  CLIENT_IsPostProcessingRequiredForCableScan(void);

extern CLIENTDLL_API  BOOLEAN CLIENT_IsDynamicUpdationOfHomeTSRefEnabled(void);

extern CLIENTDLL_API  BOOLEAN CLIENT_IsSIAcquisitionSupportedForOtherNetwork(void);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultPinControl(
    _out_ UBYTE *triesleft, _out_ UBYTE *timeleft);

extern  CLIENTDLL_API BOOLEAN CLIENT_IsBATServicesSubsetOfOtherNetwork(void);

extern  CLIENTDLL_API STATUS CLIENT_GetBroadcasterHiddenLCN(
    _out_ USHORT *lcn);

extern CLIENTDLL_API BOOLEAN CLIENT_IsUserMonitoringEnabled(void);

extern CLIENTDLL_API STATUS CLIENT_GetSecondaryPinControlItemOrder(
    _out_ USHORT *no_of_itemids, _out_  void **item_id);

extern CLIENTDLL_API STATUS CLIENT_GetPinControlTypeOrder(
    _out_ USHORT *no_of_items, _out_  void **item_type);

extern CLIENTDLL_API BOOLEAN CLIENT_IsXtvSupportReqInCardlessOp(void);

extern CLIENTDLL_API STATUS CLIENT_GetOtherNetworkServicesPCNOrderingRange(
    _in_ USHORT range_idx, _out_ ONS_CLIENT_PCN_ORDERING_RANGE **pcn_range,
    _out_ ONS_CLIENT_PCN_ORDERING_TYPE *type);

extern CLIENTDLL_API STATUS CLIENT_GetOCTServerClientIndex(
    LONG oct_server_type, UBYTE *client_server_index);

extern CLIENTDLL_API STATUS CLIENT_GetServerPortOffset (
    _in_ OCT_SERVER_TYPE oct_server_type, _out_ USHORT *offset);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultOCTServerInfo(
    LONG oct_server_type,void *serverInfo);

extern CLIENTDLL_API BOOLEAN CLIENT_IsSoftwareDownloadNotificationReq(void);

extern CLIENTDLL_API ONS_CONTENT_TAG CLIENT_GetONSFlashStorageContentTag(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsStorageDeviceInfoEnabled(void);

extern CLIENTDLL_API ULONG CLIENT_GetActiveToPassiveStandbyDuration(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsPassiveStandbyEnabled(void);

extern CLIENTDLL_API void CLIENT_GetDefaultScreenSaverSettings(
    APPMGR_SCREENSAVER_SETTINGS *scr_saver_settings);

extern CLIENTDLL_API USHORT CLIENT_getNumOfDefaultMulticastAddress(void);

extern CLIENTDLL_API STATUS CLIENT_getDefaultMuticastAddressList(
    _in_ USHORT multicast_info_index,_out_ USHORT *prov_info_type,
    _out_ PROVISION_INFORMATION *prov_info );

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultValidationMode(void);

extern CLIENTDLL_API void CLIENT_GetDefaultFrontEndType(
    _out_ UBYTE *num_front_end, _out_ ULONG **default_front_end_type);

extern CLIENTDLL_API USHORT CLIENT_GetDefaultInstallationMode(void);

extern CLIENTDLL_API void CLIENT_GetDhcpVendorClassId(
    _out_ DHCP_VENDOR_CLASS_ID_INFO *dhcpVendorClassId,_in_ USHORT installation_mode);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultFETypeBasedOnConnectionType(
    _in_ SOURCE_CONNECTION_TYPE source_connection, _out_ FRONTEND_TYPE* front_end_source);

extern CLIENTDLL_API BOOLEAN CLIENT_IsFavouriteLCNSupportEnabled(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsDynamicNITSigningEnabled(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsDynamicBATSigningEnabled(void);

extern CLIENTDLL_API STATUS CLIENT_GetNITPassphraseByteIndexOfCard(
    _in_out_ UBYTE *num_of_list, _out_ CARD_BYTE_INDEX *card_byte_index);

extern CLIENTDLL_API STATUS CLIENT_GetBATPassphraseByteIndexOfCard(
    _in_out_ UBYTE *num_of_list, _out_ CARD_BYTE_INDEX *card_byte_index);

extern CLIENTDLL_API STATUS CLIENT_GetDVBCharSetPrefix(_out_ UBYTE *char_set);

extern CLIENTDLL_API STATUS CLIENT_GetCommonServiceGenreValue(_out_ ULONG *genre_value);

extern CLIENTDLL_API UBYTE CLIENT_GetGenreDescriptorTag(void);

extern  CLIENTDLL_API STATUS CLIENT_GetSEConfigParams(
    STAT_ENG_CONFIG_PARAMS *se_config_params);

extern CLIENTDLL_API STATUS CLIENT_GetSEServiceSuppressionList(
    STAT_ENG_SERVICE_SUPPRESSION_LIST *se_service_suppression_list);

extern CLIENTDLL_API STATUS CLIENT_GetSEGenreSuppressionList(
    STAT_ENG_GENRE_SUPPRESSION_LIST *se_service_suppression_list);

extern CLIENTDLL_API STATUS CLIENT_GetSEServiceTypeSuppressionList(
    STAT_ENG_SERVICE_TYPE_SUPPRESSION_LIST *se_service_type_suppression_list);

extern CLIENTDLL_API STATUS CLIENT_GetSEAllGenreCombinations(
    STAT_ENG_GENRE_COMBOS *se_all_genre_combos, UBYTE *size);

extern CLIENTDLL_API ULONG CLIENT_GetAllSDTAcquisitionTimeout(void);

extern  CLIENTDLL_API STATUS CLIENT_GetAutoFavSuppressedServiceTypes(
    AUTOFAV_SUPPRESSED_SVC_TYPES *supp_svc_types);

extern CLIENTDLL_API SUBTITLE_TYPE_PREF CLIENT_GetSubtitleTypePreference(void);

extern CLIENTDLL_API STATUS CLIENT_DefaultReturnPathConfiguration (
    _out_ void* rpath_config);

extern CLIENTDLL_API STATUS CLIENT_GetGracePeriodDuration(
    ULONG *ippv_grace_period, ULONG *oppv_grace_period);

extern CLIENTDLL_API BOOLEAN CLIENT_IsEITScheduleNotificationDisabled(void);

extern CLIENTDLL_API void CLIENT_GetDefaultBackgroundColour(
    _out_ OSDYUVCOLOUR* colour_config);

extern CLIENTDLL_API BOOLEAN CLIENT_IsKeepDisplayFormatInPIGWindow(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsOverrideCardRegionID(void);

extern CLIENTDLL_API STATUS CLIENT_GetCountryCode(_in_ COUNTRY_CODE *country_code);

extern CLIENTDLL_API USHORT CLIENT_GetOverriddenRegionId(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsUserProfileEnabled(void);

extern CLIENTDLL_API STATUS CLIENT_GetUserPropertyList(UBYTE *num_user_property,
    void** user_profile);

extern CLIENTDLL_API STATUS CLIENT_GetUserMaxServiceBoundary(_in_out_ UBYTE *num_user_list,
    _in_out_ USER_NVRAM_MAX_SERVICE_BOUNDARY **user_service_boundary);

extern CLIENTDLL_API void CLIENT_GetStaticRecordedProgramCatalogInfo(
    _out_ int *filter_type, _out_ int *sort_type);

extern CLIENTDLL_API USHORT CLIENT_GetDefaultVODAssetEncodingType(void);

extern CLIENTDLL_API PUSH_GROUP_NAME_SOURCE CLIENT_GetTargetedPushGroupNameSource(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsPinProtectedForInteractiveXpush(void);

extern CLIENTDLL_API BOOLEAN CLIENT_DisablePrivateDataSpecifier(void);

extern CLIENTDLL_API UBYTE CLIENT_EMMBasedBouquetOffset(void);

extern CLIENTDLL_API ULONG CLIENT_GetPsuedoPFSchedulingMode(void);

extern CLIENTDLL_API STATUS CLIENT_GetFrontEndsConfiguration(
    _out_ FRONTEND_CONFIGURATION **frontend_config,
    _out_ USHORT *total_frontends);

extern CLIENTDLL_API STATUS CLIENT_GetLiveTunerReservedLnbModes(_out_ uint32_t *total_lnb_modes,
    _out_ uint32_t **live_tuner_reserved_lnb_modes);

extern CLIENTDLL_API BOOLEAN ClientDisableLiveStreamingFor2TunerMode(void);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultSlideShowDelay(void);

extern CLIENTDLL_API USHORT CLIENT_GetBootUpAdIframeZoneID(void);

extern CLIENTDLL_API USHORT CLIENT_GetBootUpAdVideoZoneID(void);

extern CLIENTDLL_API void CLIENT_GetDefaultEPGServiceListInfo(
    _out_ void *srv_list_info);

extern CLIENTDLL_API SERVICE_CHANNEL_NUM CLIENT_GetDefaultStartupService(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsSearchHistoryStoredInNVRAM(void);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultSubscriptionExpirationConfig(
    _out_ CLIENT_DEFAULT_SE_CONFIG *expiration_config);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultAudioRouting(void);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultTVType(void);

extern CLIENTDLL_API STATUS CLIENT_GetWifiConnectionRetriesConfiguration(
    _out_ CLIENT_WIFI_CONNECTION_CONFIG * wifi_connection_config);

extern CLIENTDLL_API STATUS CLIENT_GetWifiTimeOutValues(
    _in_out_ CLIENT_WIFI_TIMEOUT_CONFIG *timeout_config);

extern CLIENTDLL_API STATUS CLIENT_GetWifiAPConfigParams(
       _out_ CLIENT_WIFI_AP_CONFIG_PARAMS *wifi_ap_config_params);

extern CLIENTDLL_API STATUS CLIENT_GetWifiAPPreference(_out_ CLIENT_WIFI_AP_PREFERENCE *ap_pref);


extern CLIENTDLL_API STATUS CLIENT_GetDefaultPrepaidServiceExpirationConfig(
    _out_ CLIENT_DEFAULT_PS_CONFIG *expiration_config);

extern CLIENTDLL_API STATUS CLIENT_GetSATCRDevicesInfo(
    _out_ SATCR_DEVICE_INFO** satcr_info, _out_ USHORT* size);

extern CLIENTDLL_API STATUS CLIENT_GetSubtitlePreferenceOrder(
    _out_ SUBTITLE_STANDARD **lang_std, _out_ USHORT *num_item);

extern CLIENTDLL_API STATUS CLIENT_GetClosedCaptionFonts(
    _out_ CLIENT_FONT_EX **cc_fonts, _out_ USHORT *num_fonts);

extern CLIENTDLL_API ULONG CLIENT_GetDefaultUserSubtitlePreference(void);

extern CLIENTDLL_API void CLIENT_GetFDCAPreferredDeliveryTag(_out_ UBYTE *pref_delivery_tag);

extern CLIENTDLL_API STATUS CLIENT_GetPlayerFDConfiguration(_in_ UBYTE fd_id,
    _out_ ULONG *fd_state);

extern CLIENTDLL_API USHORT  CLIENT_getDefaultTuningDataListSize (USHORT  tag);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultPDLPlaybackSetting(void);

extern CLIENTDLL_API STATUS CLIENT_GetUpnpMediaServerConfigInfo(
    _out_ CLIENT_UPNP_MEDIASERVER_PROPERTIES *props_data);

extern  CLIENTDLL_API STATUS CLIENT_GetMRDVRDeviceSTBFeatureList(_out_ UBYTE** feature_list);

extern CLIENTDLL_API STATUS CLIENT_GetUpnpDeviceModelDescSuffix(
    _out_ CLIENT_UPNP_DEVICE_MODEL_DESC_SUFFIX_TYPE *suffix_id);

extern CLIENTDLL_API STATUS CLIENT_GetONSPCNOrderingRangeEx(
    _out_ ONS_CLIENT_PCN_ORDERING_RANGE **pcn_range, _out_ UBYTE *arr_size,
    _out_ ONS_CLIENT_PCN_ORDERING_TYPE *type);

extern CLIENTDLL_API USHORT CLIENT_GetNetworkConfigListSize(void);

extern CLIENTDLL_API STATUS CLIENT_GetNetworkInfoConfig(CLIENT_NETWORK_INFO **info,
    USHORT *no_of_configs);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultServerURLConfig(
    _out_ void **server_url_config, _out_ USHORT * config_size);

extern CLIENTDLL_API BOOLEAN CLIENT_IsEITEnabledForThirdPartyServicesInBouquet (void);

extern CLIENTDLL_API ULONG CLIENT_GetUnsubscribedTableInformation(void);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultCustomOSDSettings(
    _out_ ISO639* default_lang);

extern CLIENTDLL_API STATUS CLIENT_GetApplicationMenuConfig(
    _out_ APP_MENU_BLOCK_DEFAULT_CONFIG *menu_config);

extern CLIENTDLL_API void CLIENT_GetActiveOutputPortConfig(
    _out_ USHORT *default_active_ports);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultLNBConnectionConfig(
    _out_ void* connection_config);

extern CLIENTDLL_API STATUS CLIENT_GetClosedCaptionConfigParams(
                                _out_ void *cc_params);

extern CLIENTDLL_API BOOLEAN CLIENT_isCCInsertionOnVBIEnabled(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsADAcquisitionRequiredOnBootUp(void);

extern CLIENTDLL_API UBYTE CLIENT_GetFrontPanelDisplaySetting(void);

extern CLIENTDLL_API ULONG CLIENT_GetUserInactiveTime(void);

extern CLIENTDLL_API ULONG CLIENT_GetStandbyLuminosity(void);

extern CLIENTDLL_API void* CLIENT_GetCustomService(UBYTE indx);

extern CLIENTDLL_API UBYTE CLIENT_GetBoxPurchaseMode(void);

extern CLIENTDLL_API UBYTE CLIENT_GetServListAcqstnTimeout(void);

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
extern CLIENTDLL_API ULONG CLIENT_GetStreamAuxPrivateDataTimeout(void);

extern CLIENTDLL_API UBYTE CLIENT_GetStreamAuxPrivateDataTableId(void);

extern CLIENTDLL_API UBYTE CLIENT_GetAuxPrivateDataStreamType(void);
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

extern CLIENTDLL_API UBYTE CLIENT_GetResetFavoriteUserID(void);

extern CLIENTDLL_API AD_DATA_SOURCE CLIENT_GetAdDataSource(void);

extern CLIENTDLL_API USHORT CLIENT_GetBouquetOffsetForHybrid (void);

extern CLIENTDLL_API BOOLEAN CLIENT_UseBouquetOffsetForIPMode (void);

extern CLIENTDLL_API USHORT CLIENT_GetBouquetOffsetForIPMCOTTMode (void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsOpenBATFilteringEnabled(void);

extern CLIENTDLL_API void CLIENT_GetDefaultReminderAttributes(
    _out_ void *reminder_attributes);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultTimeBasedMasterBlockConfig(
    _out_ void *time_based_block_config);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultTimeBasedServiceBlockConfig(
    _out_ void *time_based_block_config);

extern CLIENTDLL_API STATUS CLIENT_GetSeriesDelimeter(
      _out_ SERIES_DELIMITERS *delimiters);

extern CLIENTDLL_API USHORT CLIENT_GetCountForServiceRemoval(void);

/* Booking priority related client default settings */
extern CLIENTDLL_API ULONG CLIENT_GetSoftwareDownloadBookingPriority (void);

extern CLIENTDLL_API ULONG CLIENT_GetReviewBufferPriority (void);

extern CLIENTDLL_API ULONG CLIENT_GetRemoteBookingPriority (void);

extern CLIENTDLL_API ULONG CLIENT_GetSupportedPVRCapabalities(void);


extern CLIENTDLL_API STATUS CLIENT_GetSecondaryPinControl(_in_ USHORT nv_index,
            _out_ void *client_pin_info);

extern CLIENTDLL_API UBYTE CLIENT_GetContentTransferThreshold(void);

extern CLIENTDLL_API ULONG CLIENT_GetDefaultEnabledUpnpServices(void);

extern CLIENTDLL_API STATUS CLIENT_GetOCTServerClientOrder(void **oct_server_order);

extern CLIENTDLL_API USHORT CLIENT_GetDefaultJumpOffsetDuration(void);

extern CLIENTDLL_API USHORT CLIENT_GetDefaultTrickplayBannerTimeout(void);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultSessionSettings (
    _out_ CLIENT_SESSION_SETTINGS *settings);

extern CLIENTDLL_API STATUS CLIENT_GetDbRefreshInfoOnBraodcasterUpdate(
    _out_ DB_REFRESH_INFO **db_refresh_info, _out_ USHORT *num_elements);

extern CLIENTDLL_API EIT_SOURCE CLIENT_GetEITSource(void);

extern CLIENTDLL_API STATUS CLIENT_GetDRMASAC4ListenerPortNumber(USHORT *port_num);/*ULive01945009*/

extern CLIENTDLL_API STATUS CLIENT_GetDefaultPDLSettings(_out_ void *pdl_settings);

extern CLIENTDLL_API SERVICE_CHANNEL_NUM CLIENT_GetPushPsuedoChannelNumber(void);

extern CLIENTDLL_API  STATUS CLIENT_GetServiceTuneBlockParam(SERVICE_TUNE_BLOCK_PARAMS *serv_tune_block_param);

extern CLIENTDLL_API UBYTE CLIENT_GetServiceTypeOfDataService(void);

extern CLIENTDLL_API STATUS CLIENT_GetFeatureAuthorizationInfo(
    _in_out_ FEATURE_AUTHORIZATION_INFO *authorization_info);

extern CLIENTDLL_API SERVICE_TYPE_MASK CLIENT_GetPushBlockedServiceTypeMask(void);

extern CLIENTDLL_API ULONG CLIENT_GetJitWindow(void) ;

extern CLIENTDLL_API ULONG CLIENT_GetQuickSearchDuration(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsXPUSHStartTimeBasedDeletionSupported(void);

extern CLIENTDLL_API STATUS CLIENT_GetCAExpiryDateTypesSupported(ULONG *expiry_dates_types);

extern CLIENTDLL_API STATUS CLIENT_GetCardlessOpFeatureSupportList(CLIENT_FEATURE_IN_CARD_LESS **feature_list,
                                                USHORT *no_of_configs );
extern CLIENTDLL_API STATUS CLIENT_GetDefaultSwitchModes(_out_ CLIENT_SWITCH_MODES **modes, _out_ USHORT *total_modes);

extern CLIENTDLL_API STATUS CLIENT_GetUnicastDefaultSwdldCtrlFilePath(_out_ UBYTE **dld_url);

extern CLIENTDLL_API STATUS CLIENT_GetUnicastDefaultSwdldVersion(_out_ USHORT   *version);

extern CLIENTDLL_API STATUS CLIENT_GetDownloadTuningData(_in_ USHORT entry_point_index,
                                _out_ DELIVERY_DESC *delivery_desc);

extern CLIENTDLL_API UBYTE CLIENT_GetEDIDDefaultAudioPreference(void);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultDDOutputPreferred(void);

extern CLIENTDLL_API STATUS CLIENT_GetEdidAudioPreference(_out_ UBYTE *pref_list);

extern CLIENTDLL_API UBYTE CLIENT_GetEdidAudioPrefListSize(void);

extern CLIENTDLL_API UBYTE CLIENT_GetEDIDResolutionPreferenceList(_out_ void *preference_list);

extern CLIENTDLL_API UBYTE CLIENT_GetEDIDRefreshRatePreferenceList(_out_ void *rf_rate_preference_list);
extern CLIENTDLL_API UBYTE CLIENT_GetEDIDDefaultVideoPreference(void);

extern CLIENTDLL_API STATUS CLIENT_GetNetworkDevicePriorityList(NW_DEV_PRIORITY_LIST **nw_device_priority,USHORT *priority_array_size);


extern CLIENTDLL_API STATUS CLIENT_GetDefaultEPGPrefLang(_out_ ISO639 *default_epg_pref_lang, _in_out_ UBYTE* no_of_pref_lang);

extern CLIENTDLL_API STATUS CLIENT_GetDeviceIDTypeForHECommunication(DEVICE_ID_TYPE *device_id_type);

extern CLIENTDLL_API STATUS CLIENT_GetDeviceIDTypeForRNCCPEIDConfig(DEVICE_ID_TYPE *device_id_type);

extern CLIENTDLL_API STATUS CLIENT_GetLongKeyPressConfig(LONG_KEY_ACTION_INFO** action_info, ULONG* count);

extern CLIENTDLL_API STATUS CLIENT_GetLongKeyPressDuration(ULONG* duration);

extern CLIENTDLL_API STATUS CLIENT_GetCountryNameFromDVBCountryCode(_in_ COUNTRY_CODE *country_code, _out_ UBYTE *country_name);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultPRMServerInfo(OCT_SERVER_INFO *serverInfo);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultMDRMServerInfo(void *serverInfo);

extern CLIENTDLL_API UBYTE CLIENT_GetSkipChannelStartBitOnCardRegion(void);

extern CLIENTDLL_API UBYTE CLIENT_GetTotalNumOfSkipBitsOnCardRegion(void);

extern CLIENTDLL_API STATUS CLIENT_GetIptvCommonTableList(USHORT **table_array_ptr, USHORT *table_array_size);

extern CLIENTDLL_API STATUS CLIENT_GetIptvNewTsNullConsumerTableList(USHORT **table_array_ptr, USHORT *table_array_size);

extern CLIENTDLL_API UBYTE CLIENT_GetMaxNumOfEditableEntryPointSlots(void);

extern CLIENTDLL_API UBYTE *CLIENT_GetEditableEntryPointIndexList(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsListPostionUpdateRequireOnBootup(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsStartupServStoredAsTriplet(void);

BOOLEAN CLIENT_IsEITAcquisitionEnabledFromSource(EIT_ACQUISITION_SOURCE eit_source);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultStartUpServEnableStatus(void);

extern CLIENTDLL_API STATUS CLIENT_IsHEVCServiceAllowed(BOOLEAN *hevc4kAllowed, BOOLEAN *hevcHDAllowed);

extern CLIENTDLL_API STATUS CLIENT_GetPrimeTimeDefaultConfiguration(PRIMETIME_CONFIGURATION *primetime_config);

extern CLIENTDLL_API BOOLEAN CLIENT_GetIsPPVRecordFromCDAllowed (void);

extern CLIENTDLL_API BOOLEAN CLIENT_GetIsPPVReminderFromCDAllowed (void);

extern CLIENTDLL_API UBYTE CLIENT_GetClientDefaultEDIDMode(void);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultBootupAdDuration(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsPPVHistoryAllowedForSeriesId(USHORT series_id);

extern CLIENTDLL_API BOOLEAN CLIENT_GetIsReadDeviceDescSuffixFromBCA (void);

extern CLIENTDLL_API STATUS CLIENT_GetLinearEventsExpiryDateTypesSupported(ULONG *expiry_dates_types);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultConnectionManagerConfig(CONNECTION_MANAGER_CONFIG* config);

extern CLIENTDLL_API STATUS CLIENT_GetNVRAMAreaTypeRemoveList(
                                                        _out_ USHORT *no_of_items,
                                                        _out_ void **remove_list);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultParentalRating(void);

extern CLIENTDLL_API STATUS CLIENT_GetSATCRActualUserBandSequence(_out_ ULONG *actualUBSequence);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultSatCrUBConfigSet(void);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultNoSignalDescData(UBYTE *default_len,
                                                                      UBYTE *default_desc_data);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultRecommendationSettings(_out_ STORAGE_RECOMMENDATION_SETTINGS *recommendation_settings);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultEULASettings(_in_ USHORT client_index, _out_ EULA_STATUS *eula_status);

extern CLIENTDLL_API STATUS CLIENT_GetEULASettingsIndex(_in_ EULA_TYPE eula_type, _out_ USHORT *client_index);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultMOCASettings(_out_ STORAGE_MOCA_SETTINGS *moca_settings);

extern CLIENTDLL_API STATUS CLIENT_GetCryptoSeedKeyPair(_in_out_ CLIENT_CRYPTO_SEED_KEY_PAIR *moca_seed_key_pair);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultNUANCESettings(_out_ STORAGE_NUANCE_SETTINGS *nuance_settings);

extern CLIENTDLL_API UBYTE CLIENT_GetWatermarkUniqueIdentifier(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsEditableEntryPoint(USHORT entry_point_index);

extern CLIENTDLL_API BOOLEAN CLIENT_IsRollBackBackupInFFSRequired (void);

extern CLIENTDLL_API BOOLEAN ClientEnableFavouriteListAMSLoggingOnBootup(void);

extern CLIENTDLL_API STATUS Client_GetDefaultMulticastHosts(_out_ MULTICAST_HOST_NAME_PORT *multicastHostNameAndPortInfo);

extern CLIENTDLL_API STATUS Client_GetDefaultSATCRDeviceInfo(_in_ USHORT satcr_device_mode, _out_ USHORT *satcr_device_port_no);

extern CLIENTDLL_API STATUS CLIENT_GetIpcSwDownloadConfig(_out_ DLDMGWMHC_CONFIG *ipc_sw_dld_config);

extern CLIENTDLL_API STATUS CLIENT_GetSwUpgradeSourceInfo(_out_ void *upgrade_src_info);

extern CLIENTDLL_API USHORT CLIENT_GetDefaultDeliveryRegionId(LNB_DEVICE lnb_mode);

extern CLIENTDLL_API ULONG CLIENT_GetDefaultBSLCOMMTableId();

extern CLIENTDLL_API BOOLEAN CLIENT_GetForceSyncConfig (void);

extern CLIENTDLL_API BOOLEAN CLIENT_GetGreenFactoryConfig(void);

extern CLIENTDLL_API CLOUD_SYNC_FEATURE_MASK CLIENT_GetCloudSyncFeatureMask (void);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultNwIfaceStatusList(_out_ void **iface_config,_out_ USHORT *num_of_iface);

extern STATUS CLIENT_GetDefaultMGWStaticIPNWParams(NETWORK_PARAMETERS *net_param);

extern CLIENTDLL_API ULONG CLIENT_GetDigitalLnbValues(ULONG signal_frequency,UBYTE lnb_type,UBYTE polarisation);

extern CLIENTDLL_API STATUS Client_AutoStandRebootConfig(AUTO_STANDBY_REBOOT_CONFIG *standbyConfigInfo);

extern CLIENTDLL_API uint32_t Client_GetTimeOffsetForIpOperatingMode(void);

extern CLIENTDLL_API void CLIENT_GetConfiguredNetworkInterfacesForHBM(_out_ UBYTE *no_of_interfaces, _out_ UBYTE ***interfaceList);

extern CLIENTDLL_API UBYTE CLIENT_GetLocalPVREnabledStatus(void);

extern CLIENTDLL_API STATUS CLIENT_IsStaticPVRWhiteListEnabled(_out_ UBYTE *is_whitelist_enabled);

extern  CLIENTDLL_API  STATUS  CLIENT_getDefaultDCSSTuningData(USHORT entry_point_index,DELIVERY_DESC *delivery_desc);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultEPGTransparencyLevel(void);

extern CLIENTDLL_API USHORT CLIENT_GetDefaultHomeScreenTimeout(void);

extern CLIENTDLL_API STATUS CLIENT_getActionDelayDuration(_in_ CLIENT_ID_FOR_RANDOM_DELAY client_id, _out_ uint32_t *client_config_delay_duration);

extern CLIENTDLL_API STATUS CLIENT_GetIvpParentalMappingTable(_out_ USHORT *ivp_pr_value, _out_ USHORT *card_pr_value, _in_out_ USHORT* size);

extern CLIENTDLL_API BOOLEAN CLIENT_ExitInteractiveForUnhandledViewingProblem(void);

extern CLIENTDLL_API ULONG CLIENT_GetInteractiveExitViewingProblems(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsReminderAcceptByDefaultEnabled(void);

extern CLIENTDLL_API STATUS CLIENT_getDefaultDCSSReProgramStageVersion(_out_ STORAGE_ODU_REPROGRAM_INFO *dcss_reprog_stage_info);

extern CLIENTDLL_API uint32_t CLIENT_GetSubstitutionTriggerDelay(void);
#endif

#ifdef ENABLE_LP64_SUPPORT
ULONG CLIENT_GetStandbyModeLuminosity(void);
ULONG CLIENT_GetInactiveModeLuminosity(void);
ULONG CLIENT_GetActiveModeLuminosity(void);
STATUS CLIENT_GetDefaultBTAdapterFriendlyName(_out_ UBYTE *friendly_name);
BOOLEAN CLIENT_GetDefaultBTAutoConnectStatus(void);
void CLIENT_GetDNSResolverAddress(_out_ UBYTE *no_of_items, _out_ void **dns_address);
ULONG CLIENT_GetTimerDelayForPullEmm(void);
#endif /* ENABLE_LP64_SUPPORT */
extern CLIENTDLL_API ULONG CLIENT_GetNumInvalidTranspondersInNIT(void);
extern CLIENTDLL_API UBYTE CLIENT_GetNVRAMInitRetryCount(void);
extern CLIENTDLL_API BOOLEAN CLIENT_IsSkipChannelByAuthStatusFromMasterSource(void);
extern CLIENTDLL_API BOOLEAN CLIENT_IsSecureVideoPipelineEnabled(void);
extern CLIENTDLL_API BOOLEAN CLIENT_IsUserAgentWithSTBIdentityEnabled(void);
extern CLIENTDLL_API STATUS CLIENT_GetDefaultCurrencyCode(_out_ CLIENT_CURRENCY_CODE *currency_code);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultSubscriberUri(_out_ UBYTE *uri_str, _in_ ULONG uri_length);
extern CLIENTDLL_API STATUS CLIENT_GetDefaultStbId(_out_ UBYTE *stb_id, _in_ ULONG length);
extern CLIENTDLL_API STATUS CLIENT_GetAccountBalanceBitPositions(
    _out_ UBYTE *display_bit_pos, _out_ UBYTE *calculate_bit_pos);

extern CLIENTDLL_API BOOLEAN CLIENT_IsNDSCasWhiteListEnabled(void);
extern CLIENTDLL_API STATUS CLIENT_GetNDSCasWhiteList(_out_ USHORT *nds_cas_white_list, _in_out_ USHORT* size);
extern CLIENTDLL_API BOOLEAN CLIENT_ControlNdsGFXClients(void);
extern CLIENTDLL_API BOOLEAN CLIENT_IsNativeSystemUIEnabled(void);

extern CLIENTDLL_API STATUS CLIENT_GetKeyEventMappingForEPG(KEY_MAPPING_INFO** key_mapping_info, UBYTE* count);
extern CLIENTDLL_API STATUS CLIENT_GetVirtualKeyEventList(ULONG** virtual_key_event_list, UBYTE* count);

extern CLIENTDLL_API USHORT Client_MaxDigitInChannelNumber(void);
extern CLIENTDLL_API STATUS CLIENT_GetAppBootonSuspendValidationList(
                            _in_out_ UBYTE                      *num_criteria,
                            _out_    APP_BOOTON_SUSPEND_CRITERIA_TYPE   *launch_criteria);
extern CLIENTDLL_API BOOLEAN CLIENT_IsRcuSWUpdateSupported(void);
extern CLIENTDLL_API uint32_t CLIENT_GetBTDiscoveryTimeout(void);
extern CLIENTDLL_API int32_t CLIENT_IsServicesFoundNotificationEnabledPerTS(void);
extern CLIENTDLL_API BOOLEAN CLIENT_DCSSLNBReprogramScanRequired(void);
extern CLIENTDLL_API BOOLEAN CLIENT_IsConnectedBlockedChannelImplEnabled(void);
extern CLIENTDLL_API BOOLEAN CLIENT_GetDolbyDigitalEnableStatusFromMW(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsSwDownloadEMMFromPersistenceEnabled(void);
extern CLIENTDLL_API STATUS CLIENT_GetSwDownloadEMMExpiryDuration (_out_ ULONG *emm_expiry_duration);
extern CLIENTDLL_API BOOLEAN CLIENT_IsSwDownloadEMMFromRAMEnabled(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsParentalMigrationSupported(void);
extern CLIENTDLL_API STATUS CLIENT_GetParentalMigrationMappingTable(_out_ UBYTE *old_threshold_values, _out_ UBYTE *new_threshold_values, _out_ UBYTE* count);

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
extern CLIENTDLL_API STATUS CLIENT_GetSupportedAppList( _out_ UBYTE *num_apps,
                        _out_ PREINTOTTAPPS_SUPPORTED_APP_INFO supported_app_Name_list[OTTAPPS_MAX_SUPPORTED_APP_NAMES]);
extern CLIENTDLL_API STATUS CLIENT_GetAppVersionRetryCount( _out_ USHORT *num_retry);
extern CLIENTDLL_API STATUS CLIENT_GetAppVersionRetryInterval( _out_ USHORT *retry_interval);
extern CLIENTDLL_API STATUS CLIENT_GetAppVersionCacheInterval( _out_ USHORT *cache_interval_min);
extern CLIENTDLL_API STATUS CLIENT_GetWebHostedAppPrefix(_out_ UBYTE **web_hosted_app_prefix);
#endif
extern CLIENTDLL_API void Client_GetOffsetValuesForCovertFP(_in_out_ COVERTFP_OFFSET *offsetvalue);
BOOLEAN Client_GetDefaultWifiAPBssidCheckAllowedStatus(void);
BOOLEAN Client_GetWifiAPInfoWithoutMacDependency(void);
extern CLIENTDLL_API STATUS CLIENT_GetDefaultSATCRDeviceInfoIndex(_in_ USHORT satcr_nvram_index, _out_ USHORT *satcr_default_client_info_index);
extern STATUS CLIENTDLL_API CLIENT_GetTimeZoneInfo(_out_ UBYTE **tz_softlink_path, _out_ UBYTE **tz_prefix_path, _out_ TIME_ZONE_COUNTRY_DATA **timeZone_data, _out_ ULONG *max_country);
extern CLIENTDLL_API BOOLEAN CLIENT_IsTSBasedServiceFilteringEnabled(void);
extern CLIENTDLL_API STATUS CLIENT_GetDefaultOnScreenLangEnable(_out_ UBYTE *lang_enabled);
extern CLIENTDLL_API STATUS CLIENT_GetLinkageTypePerFeature(_in_ TABLE_TYPE_LINKAGE_DESC table_type,
                                                              _in_ LINKAGE_DESC_DATA linkage_data, 
                                                              _out_ UBYTE *linkage_type);
extern int32_t Client_GetLoaderVersionForWiFiMeshRoamingSuport(void);
extern CLIENTDLL_API ULONG CLIENT_GetWifiAutoSwitchDelayDuration(void);
extern CLIENTDLL_API ULONG CLIENT_GetDefaultCloudSyncFlag(void);
extern CLIENTDLL_API BOOLEAN CLIENT_IsRcuSwVersionVendorIdIgnored(void);
extern CLIENTDLL_API BOOLEAN Client_GetProvisiongUpdateFlag(void);
extern CLIENTDLL_API STATUS CLIENT_GetDefaultPeriodicRebootSettings(_out_ PERIODIC_REBOOT_SETTINGS *settings);
extern CLIENTDLL_API STATUS CLIENT_GetFallbackTSScanIndexRange(_out_ UBYTE *start_index,_out_ UBYTE *end_index);
extern CLIENTDLL_API BOOLEAN CLIENT_IsFallbackTSScanEnabled(void);
extern CLIENTDLL_API STATUS CLIENT_GetModemConfigParam(_out_ MODEM_PARAMS *modem_param);
extern CLIENTDLL_API STATUS CLIENT_GetCommercialIconInfo(_out_ CLIENT_COMMERCIAL_ICON_INFO *commercial_icon_cfg);
extern CLIENTDLL_API BOOLEAN CLIENT_IsTransientSignalLockStatusEnabled(void);
extern CLIENTDLL_API STATUS CLIENT_GetTPListAppInfo(
    _out_ TPLIST_PAIT_APP_INFO *app_info);

extern CLIENTDLL_API STATUS CLIENT_GetHdmiCecConfig(
    _out_ HDMI_CEC_CONFIG *cec_config);

extern CLIENTDLL_API STATUS CLIENT_GetFPMonitorCAOSDExemptionList(
    _out_ ULONG **ca_msg_num_list, _out_ UBYTE *list_size);

#ifdef FEATURE_APPSTORE
/* Test helper functions for resetting PAIT cache state */
extern CLIENTDLL_API void CLIENT_SetPaitEpNamesRead(BOOLEAN value);
extern CLIENTDLL_API void CLIENT_SetPaitTuningDataRead(BOOLEAN value);
extern CLIENTDLL_API void CLIENT_SetAcmEpReadStatus(STATUS value);
extern CLIENTDLL_API void CLIENT_SetAcmTuningDataReadStatus(STATUS value);
/* Resets all PAIT/ACM cache read flags and statuses to their initial state */
extern CLIENTDLL_API void CLIENT_ResetPaitTransponderListFetchState(void);
#endif /* FEATURE_APPSTORE */

#endif /* _CLIENT_CFG_H_ */
