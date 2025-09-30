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

/* Used to specify persistent storage used for ONS in Client.h */
#define ONS_IN_NVRAM    (1)
#define ONS_IN_FLASH    (2)
#define SAFE_ARRAY_SIZE(array_size) ((array_size > 0)? array_size : 1)

/*! \brief Maximum size of the manufacturer property value that can be used with
           UPNP_DEVICE_PROPERTY_MANUFACTURER */

#define UPNP_CLIENT_DESCRIPTION_INFO_MAX_SIZE (256u)
#define UPNP_CLIENT_DESCRIPTION_INFO_MAX_NUMBER (5)     /*!< @brief Maximum number of info */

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

typedef struct _CLIENT_UPNP_CLIENT_DESCRIPTION_INFO
{
    UBYTE client_info[UPNP_CLIENT_DESCRIPTION_INFO_MAX_NUMBER][UPNP_CLIENT_DESCRIPTION_INFO_MAX_SIZE];
    UBYTE no_client_info;
}CLIENT_UPNP_CLIENT_DESCRIPTION_INFO;

typedef struct _CLIENT_UPNP_MEDIASERVER_PROPERTIES
{
    UBYTE *manufacturer_name;
    UBYTE *model_desc;
    UBYTE *model_name;
    UBYTE *model_number;
    UBYTE *server_header;
    CLIENT_UPNP_CLIENT_DESCRIPTION_INFO upnp_client_info;
} CLIENT_UPNP_MEDIASERVER_PROPERTIES;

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

/*Configuration setting of each front end type {#FRONTEND_TYPE} */
typedef struct _FRONTEND_CONFIGURATION {
    FRONTEND_TUNERS_INFO tuner_info;
    UBYTE num_active_tuners;
    UBYTE num_recordings;
    UBYTE num_passive_tuners;   /*Not used in current scope. Will be used in furture */
} FRONTEND_CONFIGURATION;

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
} SATCR_DEVICE_INFO;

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
} STAT_ENG_CONFIG_PARAMS;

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

/*DB refresh and defragment info */
typedef struct _DB_REFRESH_INFO
{
    SERVICE_LIST_SOURCE_TYPE list_source_type; /*Source type for which refresh
                                                is required i.e., Profile or Favourites*/
    BOOLEAN defragment; /*Defragment of servicelist
                                    is require on BAT Update or not*/
}DB_REFRESH_INFO;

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

#ifdef EXTERN_CLIENT_API

/********************************************************************
    Client API declarations for exporting the functions as DLL
    for the simulator build.
 ********************************************************************/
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
    _in_ USHORT client_index, _out_ LNB_CONFIG* lnb_config);

extern CLIENTDLL_API STATUS CLIENT_GetClientNetworkInfo(_in_ USHORT network_id,
    _out_ CLIENT_NETWORK_INFO *info);

extern CLIENTDLL_API STATUS CLIENT_GetClientNetworkInfoByIndex(
    _in_ USHORT client_index, _out_ CLIENT_NETWORK_INFO *info);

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

extern CLIENTDLL_API BOOLEAN CLIENT_IsFavouriteLCNSupportEnabled(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsDynamicNITSigningEnabled(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsDynamicBATSigningEnabled(void);

extern CLIENTDLL_API STATUS CLIENT_GetNITPassphraseByteIndexOfCard(
    _in_out_ UBYTE *num_of_list, _out_ CARD_BYTE_INDEX *card_byte_index);

extern CLIENTDLL_API STATUS CLIENT_GetBATPassphraseByteIndexOfCard(
    _in_out_ UBYTE *num_of_list, _out_ CARD_BYTE_INDEX *card_byte_index);

extern CLIENTDLL_API STATUS CLIENT_GetDVBCharSetPrefix(_out_ UBYTE *char_set);

extern CLIENTDLL_API ULONG CLIENT_GetCommonServiceGenreValue(void);

extern CLIENTDLL_API UBYTE CLIENT_GetGenreDescriptorTag(void);

extern  CLIENTDLL_API STATUS CLIENT_GetSEConfigParams(
    STAT_ENG_CONFIG_PARAMS *se_config_params);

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

extern CLIENTDLL_API STATUS CLIENT_GetONSPCNOrderingRangeEx(
    _out_ ONS_CLIENT_PCN_ORDERING_RANGE **pcn_range, _out_ UBYTE *arr_size,
    _out_ ONS_CLIENT_PCN_ORDERING_TYPE *type);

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

extern CLIENTDLL_API BOOLEAN CLIENT_IsOpenBATFilteringEnabled(void);

extern CLIENTDLL_API void CLIENT_GetDefaultReminderAttributes(
    _out_ void *reminder_attributes);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultTimeBasedBlockConfig(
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

extern CLIENTDLL_API BOOLEAN CLIENT_IsNDSCasWhiteListEnabled(void);
extern CLIENTDLL_API STATUS CLIENT_GetNDSCasWhiteList(
                                    _out_ USHORT *nds_cas_white_list,
                                    _in_out_ USHORT* size);

#endif
#endif /* _CLIENT_CFG_H_ */

