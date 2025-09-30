/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Referemce API implementation
*  Task/Module Name    : SP MIDDLEWARE
*  File Name           : vwss_sp_middleware.h
*  Author              :
*  Originated          : 29-March-2018
*
*  Description         : This file provides the interfaces needed for internal usage
*
******************************************************************************/

#ifndef __VWSS_SP_MIDDLEWARE_H__
#define __VWSS_SP_MIDDLEWARE_H__

#define MW_REQUEST_API_STARTS_WITH          "middleware"
#define MW_REQUEST_API_DIAGNOSTICS          "diagnostics"
#define MW_REQUEST_API_PING_HOST            "pingHost"
#define MW_REQUEST_API_CLIENT               "client"
#define MW_REQUEST_API_BOOTSTRAP            "bootstrap"
#define MW_REQUEST_API_DBINFO               "dbinfo"
#define MW_REQUEST_API_TIME                 "time"
#define MW_REQUEST_API_PLATFORM             "platform"
#define MW_REQUEST_API_SERVICE_LIST_STATUS  "serviceListUpdateStatus"
#define MW_REQUEST_API_REMOVE_STORAGE_DEVICE "removeStorageDevice"
#define MW_REQUEST_API_DEVICE_MODE          "deviceMode"
#define MW_REQUEST_API_CLOUD_SYNC_STATUS    "cloudSyncStatus"
#define MW_REQUEST_API_DEPLOYMENTMODE       "deploymentMode"
#define MW_REQUEST_API_UI_LANGUAGE          "uiLanguage"
#define MW_REQUEST_API_PARENTAL_RATING_THRESHOLD "parentalRatingThreshold"
#define MW_REQUEST_API_CONFIGURATION        "config"
#define MW_REQUEST_API_UHE_SERVER_LIST      "tenants"
#define MW_REQUEST_API_TRIGGER_DRM_ACTIVATE "triggerDrmActivate"
#define MW_REQUEST_API_TRIGGER_CLOUD_CONNECTIVITY "triggerCloudConnectivity"
#define MW_REQUEST_API_CHECK_CLOUD_SERVER_STATUS  "checkCloudServerStatus"
#define MW_REQUEST_API_HANDLE_IR_KEY        "irRemote"
#define MW_REQUEST_API_REBOOT_STB           "reboot"
#define MW_REQUEST_API_TRIGGER_SWDOWNLOAD   "triggerSwDownload"
#define MW_REQUEST_API_TRIGGER_SERVICE_LIST_UPDATE   "updateServiceList"
#define MW_REQUEST_API_ACTIVATE_DEVICE      "activateDevice"
#define MW_REQUEST_API_TRIGGER_EMM_PULL     "triggerEmmPull"
#define MW_REQUEST_API_AD_REPORTING_XPVR_DIAGNOSTICS          "adReportDiagnostics"
#define MW_REQUEST_API_APP_MODE             "appMode"
#define MW_REQUEST_API_INITIATE_BG_TASK     "initiateBgTask"
#define MW_REQUEST_API_SW_DOWNLOAD_AVAILABLE_STATUS     "swDownloadAvailableStatus"
#ifdef ENABLE_THUMBNAIL_SCRUBBING
#define MW_REQUEST_API_TRICKMODE_DIAGNOSTICS  "trickModeDiagnostics"
#endif
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
#define MW_REQUEST_API_USER_WIFI_SETTINGS   "userWifiSettings"
#endif
#define MW_REQUEST_API_PROFILE_TYPE         "profileType"
#define MW_REQUEST_API_CLOUD_SYNC_FLAGS     "cloudSyncFlags"
#define MW_REQUEST_API_TRIGGER_CLOUD_LOG    "triggerCloudLog"
#define MW_REQUEST_API_CLOUD_LOGGER         "cloudLogger"
#define MW_REQUEST_API_VOICE_ASSISTANT_DIAG "voiceAssistant"


#define JSON_REF_TIME_COMPONENT             "dateTimeInfo"
#define JSON_REF_TIME_MJD                   "mjd"
#define JSON_REF_TIME_SECONDS               "seconds"
#define JSON_REF_TIME_LOCAL_OFFSET          "localOffset"
#define MJD_01JAN1970                       (40587)  /* Modified Julian Date representation */

#define MW_REQUEST_API_DOWNLOAD_PROGRESS                  "downloadInfoList"
#define MW_REQUEST_API_DOWNLOAD_PROGRESS_ID               "downloadId"
#define MW_REQUEST_API_DOWNLOAD_PROGRESS_USERTAG          "usertag"

#define MW_REQUEST_API_TEST                       "test"

#define MW_REQUEST_API_CONNECTION_STATE           "connectionState"
#define MW_REQUEST_API_PERSIST_STATE              "persistState"

#define MW_REQUEST_API_SW_DOWNLOAD_ACTION         "swDownloadAction"
#define MW_API_SW_DOWNLOAD_ACTION                 "action"
#define MW_API_SW_DOWNLOAD_ACTION_TRIGGER_EMM     "triggerEmm"
#define MW_API_SW_DOWNLOAD_ACTION_RESET_EMM       "resetPersistedEmm"
#define MW_API_SW_DOWNLOAD_ACTION_SNOOZE_TIME     "snoozeTime"
#define MW_API_SW_DOWNLOAD_ACTION_SNOOZE_DURATION "snoozeDuration"

#define MW_REQUEST_API_DECODE_THUMBNAIL           "decodeThumbnail"

#define MW_API_CONNECTION_STATE_CONNECTED         "connected"
#define MW_API_CONNECTION_STATE_DISCONNECTED      "disconnected"

#define MW_API_PING_HOST_NAME                     "hostName"
#define MW_API_PING_MAX_RETRIES                   "maxRetries"
#define MW_API_PING_TIMEOUT                       "timeout"
#define MW_API_PING_ROUTER                        "router"
#define MW_API_PING_REQUEST_HANDLE                "pingRequestHandle"
#define MW_API_DISABLE_ALL_IR_KEY                 "disableAllIrKey"
#define MW_API_DISABLE_EXPLICIT_IR_KEY            "disableExplicitIrKey"
#define IR_KEY_LIST_LEN                           32
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
#define MW_API_USER_ACTIVITY_WIFI_SETTINGS        "active"
#endif

#define MW_API_SW_DOWNLOAD_VERSION         "buildVersion"
#define MW_API_SW_DOWNLOAD_TYPE            "downloadType"
#define MW_API_SW_DOWNLOAD_USE_EMM_DATA    "useEmmData"
#define MW_API_SW_DOWNLOAD_SNOOZE_TIME     "snoozeTime"

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
#define MW_API_DBINFO_AVAILABLE_DBS                        "availableDBs"
#define MW_API_DBINFO_DB_NAME                              "dbName"
#define MW_API_DBINFO_DB_STATUS                            "dbStatus"
#define MW_API_DBINFO_DB_TYPE                              "dbType"

#define MW_API_DBINFO_DB_STATUS_ACQUIRED                   "acquired"
#define MW_API_DBINFO_DB_STATUS_DELETED                    "deleted"
#define MW_API_DBINFO_DB_TYPE_BASIC                        "BASIC"
#define MW_API_DBINFO_DB_TYPE_RMD                          "RMD"
#define MW_API_DBINFO_DB_TYPE_SERVICE                      "SERVICE"
#define MW_API_DBINFO_DB_SOURCE_NAME                       "source"
#define MW_API_DBINFO_DB_SOURCE_NIT                        "NIT"
#define MW_API_DBINFO_DB_SOURCE_BAT                        "BAT"
#define MW_API_DBINFO_DB_SOURCE_SDT                        "SDT"

#define MW_API_DBINFO_QUERY_LANGUAGE                       "language"

#define MW_API_DBINFO_MAX_QUERY_LANGUAGE_LENGTH            (4)

#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */

#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) || defined(ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT)
#define MW_API_BOOTSTRAP_MANUFACTURER_ID          "manufacturerId"
#define MW_API_BOOTSTRAP_MODEL_ID                 "modelId"
#define MW_API_BOOTSTRAP_HARDWARE_ID              "hardwareId"
#define MW_API_BOOTSTRAP_DOWNLOAD_MODE            "downloadMode"
#define MW_API_BOOTSTRAP_DOWNLOAD_VERSION         "downloadVersion"
#define MW_API_BOOTSTRAP_DOWNLOAD_TYPE            "downloadType"
#define MW_API_BOOTSTRAP_DOWNLOAD_PROTOCOL        "downloadProtocol"
#define MW_API_BOOTSTRAP_TFTP_DOWNLOAD_PATH       "tftpDownloadPath"

#define MW_API_BOOTSTRAP_DOWNLOAD_MODE_IMMEDIATE         "IMMEDIATE"
#define MW_API_BOOTSTRAP_DOWNLOAD_MODE_NORMAL            "NORMAL"
#define MW_API_BOOTSTRAP_DOWNLOAD_TYPE_SECOND_LOADER     "SECONDARY_LOADER"
#define MW_API_BOOTSTRAP_DOWNLOAD_TYPE_MAIN_SOFTWARE     "MAIN_SOFTWARE"
#define MW_API_BOOTSTRAP_DOWNLOAD_TYPE_RESIDENT_SOFTWARE "RESIDENT_SOFTWARE"
#define MW_API_BOOTSTRAP_DOWNLOAD_TYPE_RUNTIME           "RUNTIME"
#define MW_API_BOOTSTRAP_DOWNLOAD_PROTOCOL               "downloadProtocol"
#define MW_API_BOOTSTRAP_DOWNLOAD_PROTOCOL_TFTP          "tftp"
#define MW_API_BOOTSTRAP_DOWNLOAD_PATH_TFTP              "tftpDownloadPath"

#define RUN_TIME_DOWNLOAD                         0
#define MAX_DOWNLOAD_FILENAME                     12
#endif /* defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) || defined(ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT) */

/*DCSS REPROGRAMM TEST*/
#define MW_API_PLATFORM_LNB_SETTINGS    "settings"
#define MW_API_PLATFORM_LNB_SETTINGS_DCSS_REPROGRAM   "testDcssReprogram"
#define JSON_MW_API_PLATFORM_LNB_SETTINGS_DCSS_TS_SCAN_ACTION   "action"
#define JSON_MW_API_PLATFORM_LNB_SETTINGS_DCSS_TS_SCAN_ACTION_START_STR   "start"
#define JSON_MW_API_PLATFORM_LNB_SETTINGS_DCSS_TS_SCAN_ACTION_STOP_STR   "stop"

/* QR Code generation */
#define MW_REQUEST_API_QR_CODE                           "qrCode"
#define MW_REQUEST_API_DATA_TO_GENERATE_QR_CODE          "qrCodeData"
#define MW_REQUEST_API_URI_DATA_TO_DELETE_QR_CODE        "qrCodeUri"
#define MW_REQUEST_API_QR_IMAGE_DIMENSION                "imageDimension"
#define MW_REQUEST_API_QR_IMAGE_DIMENSION_WIDTH          "width"
#define MW_REQUEST_API_QR_IMAGE_DIMENSION_HEIGHT         "height"

#define VWSS_SP_QR_CODE_MW_REQ_TYPE_EPG_DATA             0x03 /* required for MW QR module */

/* Player thumbnail decode, json response fields */
#define JSON_FIELD_DECODED_FRAME_INFO   "decodedFrameInfo"
#define JSON_FIELD_URL                  "url"
#define JSON_FIELD_POSITION             "position"
#define JSON_FIELD_INDEX                "index"

/* Application file storing and reading */
#define MW_REQUEST_API_APP_DATA_FILE                     "files"
#define MW_REQUEST_API_APP_DATA_FILE_NAME                "fileName"
#define MW_REQUEST_API_APP_DATA_STRING                   "data"
#define MW_REQUEST_API_APP_DATA_ENTRIES_COUNT            "count"
#define MW_REQUEST_API_APP_DATA_ENTRIE_NAME              "Name"
#define MW_REQUEST_API_APP_DATA_FILE_DIR                 "/mnt/flash/applicationData/"

/* BG taks operations */
#define MW_API_BG_ACTION_PARAM                        "actions"
#define MW_API_BG_ACTION_FETCH_TPA_VERSION            "fetchTpaVersion"

#define BG_ACTION_UNDEF_MASK       (0x00)
                /*!< Undefined action */
#define BG_ACTION_FETCH_TPA_VERSION_MASK (1 << 0)
                /*!< TPA version fetch action */

#define MW_REQUEST_API_PROFILE_TYPE_ADULTS            "Adults"
#define MW_REQUEST_API_PROFILE_TYPE_ADULTS_LENGTH     (6)

#define MW_REQUEST_API_PROFILE                        "profile"

#define MW_REQUEST_API_TRIGGER_CLOUD_LOG_SCENARIO_NAME "scenarioName"

#define MW_REQUEST_API_CLOUD_LOGGER_IS_ENABLED                 "isEnabled"
#define MW_REQUEST_API_CLOUD_LOGGER_EMM_DETAILS                "eMMDetails"
#define MW_REQUEST_API_CLOUD_LOGGER_EMM_DETAILS_VALID          "Valid"
#define MW_REQUEST_API_CLOUD_LOGGER_EMM_DETAILS_INVALID        "Invalid"
/* Format of emm details - STR_FORMATTED_DATE_TIME_STORAGE +" / Invalid"  */
#define MW_REQUEST_API_CLOUD_LOGGER_EMM_DETAILS_MAX_LENGTH     (26+11)

/* Voice Assistant diagnostics */
#define MW_REQUEST_API_VA_DIAGNOSTICS_IS_AUTHORIZED             "isAuthorized"
#define MW_REQUEST_API_VA_DIAGNOSTICS_IS_ENABLED                "isEnabled"
#define MW_REQUEST_API_VA_DIAGNOSTICS_IS_MQTT_CONNECTED         "isMqttConnected"
#define MW_REQUEST_API_VA_DIAGNOSTICS_IS_ACL_CONNECTED          "isAclConnected"
#define MW_REQUEST_API_VA_DIAGNOSTICS_IS_APPMODE_CONNECTED      "isAppModeConnected"
#define MW_REQUEST_API_VA_DIAGNOSTICS_IS_AVS_ACTIVE             "isAvsActive"
#define MW_REQUEST_API_VA_DIAGNOSTICS_IS_OTT_APP_ACTIVE         "isOttAppActive"
#define MW_REQUEST_API_VA_DIAGNOSTICS_IS_CA_ERROR_PRESENT       "isCAErrorPresent"
#define MW_REQUEST_API_VA_DIAGNOSTICS_IS_UI_READY               "isUiReady"
#define MW_REQUEST_API_VA_DIAGNOSTICS_IS_RESOURCE_RELEASED      "isAudioResourceReleased"
#define MW_REQUEST_API_VA_DIAGNOSTICS_IS_FFV_AUDIO_PIPE_STARTED "isFfvAudioPipeStarted"
#define MW_REQUEST_API_VA_DIAGNOSTICS_DEVICE_ID                 "deviceId"
#define MW_REQUEST_API_VA_DIAGNOSTICS_VSK_RECEIVED_TIME         "lastVskReceivedTime"
#define MW_REQUEST_API_VA_DIAGNOSTICS_VSK_PAYLOAD               "lastVskPayload"
#define MW_REQUEST_API_VA_DIAGNOSTICS_VSK_STATUS                "videoSkillStatus"
#define MW_REQUEST_API_VA_DIAGNOSTICS_MQTT_STATE                "mqttState"
#define MW_REQUEST_API_VA_DIAGNOSTICS_MQTT_CONNECTION_STATE     "mqttConnectState"
#define MW_REQUEST_API_VA_DIAGNOSTICS_MQTT_ERROR_CODE           "mqttConnectionErrorCode"

#define MW_REQUEST_API_VSK_STATUS_OAUTH_IN_PROGRESS             "oAuthTokenApiInprogress"
#define MW_REQUEST_API_VSK_STATUS_OAUTH_SUCCESS                 "oAuthTokenApiSuccess"
#define MW_REQUEST_API_VSK_STATUS_OAUTH_FAILED                  "oAuthTokenApiFailed"
#define MW_REQUEST_API_VSK_STATUS_ENABLE_SKILL_IN_PROGRESS      "enableSkillApiInprogress"
#define MW_REQUEST_API_VSK_STATUS_ENABLE_SKILL_SUCCESS          "enableSkillApiSuccess"
#define MW_REQUEST_API_VSK_STATUS_ENABLE_SKILL_FAILED           "enableSkillApiFailed"
#define MW_REQUEST_API_VSK_STATUS_DISABLE_SKILL_IN_PROGRESS     "disableSkillApiInprogress"
#define MW_REQUEST_API_VSK_STATUS_DISABLE_SKILL_SUCCESS         "disableSkillApiSuccess"
#define MW_REQUEST_API_VSK_STATUS_DISABLE_SKILL_FAILED          "disableSkillApiFailed"
#define MW_REQUEST_API_VSK_STATUS_NONE                          "notEnabled"

#define MW_REQUEST_API_MQTT_STATE_TOPIC_LIST_READY              "topicListReady"
#define MW_REQUEST_API_MQTT_STATE_TOPIC_LOAD_ERROR              "topicLoadError"
#define MW_REQUEST_API_MQTT_STATE_CRED_DOWNLOAD_SUCCESS         "credentialDownloadSuccess"
#define MW_REQUEST_API_MQTT_STATE_CRED_DOWNLOAD_IN_PROGRESS     "credentialDownloadInprogress"
#define MW_REQUEST_API_MQTT_STATE_CRED_DOWNLOAD_FAILED          "credentialDownloadFailed"
#define MW_REQUEST_API_MQTT_STATE_CRED_MISSING                  "credentialMissing"
#define MW_REQUEST_API_MQTT_STATE_INIT_ERROR                    "initError"
#define MW_REQUEST_API_MQTT_STATE_NONE                          "none"

#define MW_REQUEST_API_MQTT_CONNECT_STATE_CONNECTED             "connected"
#define MW_REQUEST_API_MQTT_CONNECT_STATE_CONNECTED_TO_NETWORK  "connectedToNetwork"
#define MW_REQUEST_API_MQTT_CONNECT_STATE_IN_PROGRESS           "inprogress"
#define MW_REQUEST_API_MQTT_CONNECT_STATE_FAILED                "failed"
#define MW_REQUEST_API_MQTT_CONNECT_STATE_NONE                  "none"
#define MW_REQUEST_API_MQTT_CONNECT_STATE_FAILED_RETRY_IN_PROGRESS  "failedRetryInprogress"

#define MW_REQUEST_API_MQTT_CONNECT_ERROR_NONE                  "connectSuccess"
#define MW_REQUEST_API_MQTT_CONNECT_ERROR_FAILED                "connectFailed"
#define MW_REQUEST_API_MQTT_CONNECT_RETRY_IN_PROGRESS           "retryInprogress"
#define MW_REQUEST_API_MQTT_CONNECT_TOPIC_MISSING               "topicMissing"
#define MW_REQUEST_API_MQTT_CONNECT_CERTIFICATE_DOWNLOAD        "certificateDownloadFailed"
#define MW_REQUEST_API_MQTT_CONNECT_CERTIFICATE_REVOKED         "certificateRevoked"

#define REF_IS_PARAM_PRESENT(src_param, in_param, src_param_len, indicator) \
    (src_param_len == strlen(in_param) \
        && ERR_IS_OK(strncmp_s((const char *)in_param, strlen(in_param), (const char *)src_param, src_param_len, &indicator)) \
        && !indicator)

#define SP_REF_DECODE_THUMBNAIL_PARAMS_COMMAND_MAP_ENTRY_COUNT 4

typedef enum _SP_MIDDLEWARE_REQUEST_TYPE_
{
    MIDDLEWARE_API_REQ_TYPE_INVALID,
#ifdef FEATURE_VOD_DLD_SUPPORT
    MIDDLEWARE_API_REQ_TYPE_DOWNLOAD_PROGRESS,
#endif
#ifdef FEATURE_IP_SUPPORT
    MIDDLEWARE_API_REQ_TYPE_PING_HOST,
#endif /* FEATURE_IP_SUPPORT */
    MIDDLEWARE_API_REQ_TYPE_CONNECTION_STATE,
    MIDDLEWARE_API_REQ_TYPE_SW_DOWNLOAD_ACTION,
    MIDDLEWARE_API_REQ_TYPE_DECODE_THUMBNAIL, /* For Thumbnail scrubbing */
    MIDDLEWARE_API_REQ_TYPE_REMOVE_STORAGE_DEV,
    MIDDLEWARE_API_REQ_TYPE_DCSS_TS_SCAN,
    MIDDLEWARE_API_REQ_TYPE_UHE_SERVER_LIST,
    MIDDLEWARE_API_REQ_TYPE_TRIGGER_DRM_ACTIVATE,
    MIDDLEWARE_API_REQ_TYPE_TRIGGER_CLOUD_CONNECTIVITY,
    MIDDLEWARE_API_REQ_TYPE_CHECK_CLOUD_SERVER_STATUS,
    MIDDLEWARE_API_REQ_TYPE_IR_KEY,
    MIDDLEWARE_API_REQ_TYPE_REBOOT_STB,
    MIDDLEWARE_API_REQ_TYPE_TRIGGER_SWDOWNLOAD,
    MIDDLEWARE_API_REQ_TYPE_TRIGGER_SERVICE_LIST_UPDATE,
    MIDDLEWARE_API_REQ_TYPE_ACTIVATE_DEVICE,
    MIDDLEWARE_API_REQ_TYPE_TRIGGER_EMM_PULL,
    MIDDLEWARE_API_REQ_TYPE_QR_CODE,
    MIDDLEWARE_API_REQ_TYPE_APP_MODE,
    MIDDLEWARE_API_REQ_TYPE_APP_DATA_FILE,
    MIDDLEWARE_API_REQ_TYPE_INITIATE_BG_TASK,
    MIDDLEWARE_API_REQ_TYPE_SW_DOWNLOAD_AVAILABLE_STATUS,
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
    MIDDLEWARE_API_REQ_TYPE_BOOTSTRAP,
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */
#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
    MIDDLEWARE_API_REQ_TYPE_DB_INFO,
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
    MIDDLEWARE_API_REQ_TYPE_TIME,
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT */
    MIDDLEWARE_API_REQ_TYPE_SERVICE_LIST_STATUS,
    MIDDLEWARE_API_REQ_TYPE_DEVICE_MODE,
    MIDDLEWARE_API_REQ_TYPE_CLOUD_SYNC_STATUS,
    MIDDLEWARE_API_REQ_TYPE_XPVR_AD_REPORTING_DIAGNOSTICS,
#ifdef ENABLE_THUMBNAIL_SCRUBBING
    MIDDLEWARE_API_REQ_TYPE_TRICKMODE_DIAGNOSTICS,
#endif /* ENABLE_THUMBNAIL_SCRUBBING */
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    MIDDLEWARE_API_REQ_TYPE_USER_ACTIVITY_WIFI_SETTINGS_STATUS,
#endif
    MIDDLEWARE_API_REQ_TYPE_CLOUD_SYNC_FLAGS,
    MIDDLEWARE_API_REQ_TYPE_TRIGGER_CLOUD_LOG,
    MIDDLEWARE_API_REQ_TYPE_CLOUD_LOGGER,
    MIDDLEWARE_API_REQ_TYPE_VOICE_ASSISTANCE_DIAGNOSTICS,
    MIDDLEWARE_API_REQ_TYPE_LAST = 0xFF /*change if required.*/
}SP_MIDDLEWARE_REQUEST_TYPE;

typedef enum SP_MIDDLEWARE_SYNC_STATUS_
{
    MIDDLEWARE_SYNC_STATUS_NONE,
    MIDDLEWARE_SYNC_STATUS_SUCCESS,
    MIDDLEWARE_SYNC_STATUS_FAILED,
    MIDDLEWARE_SYNC_STATUS_PENDING
}SP_MIDDLEWARE_SYNC_STATUS;

typedef struct _SP_REF_DEVICES_PING_PARAMS_
{
    UBYTE host_name[VWS_TEMP_STRING_LENGTH_64B];
    USHORT max_retries;
    USHORT timeout;
    PING_HANDLE ping_handle;
    PINGFNCLBK ping_callback_fn;
}SP_REF_DEVICES_PING_PARAMS;

#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
typedef struct _SP_REF_DEVICES_BOOTSTRAP_PARAMS_
{
    UBYTE        manufacturer_id;
    UBYTE        model_id;
    UBYTE        hardware_id;
}SP_REF_DEVICES_BOOTSTRAP_PARAMS;
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
typedef struct _SP_REF_DB_INFO_PARAMS_
{
    UBYTE lang_code[MW_API_DBINFO_MAX_QUERY_LANGUAGE_LENGTH];
}SP_REF_DB_INFO_PARAMS;
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */

typedef struct _DOWNLOAD_PROGRESS_PARAMS_OBJ_
{
    uint8_t download_id[VWS_TEMP_STRING_LENGTH_64B];
    uint8_t user_tag[VWS_TEMP_STRING_LENGTH_16B];
}DOWNLOAD_PROGRESS_PARAMS_OBJ;

typedef struct _SP_REF_DOWNLOAD_PROGRESS_PARAMS_
{
    DOWNLOAD_PROGRESS_PARAMS_OBJ *downld_prgrs_params_obj;
    uint8_t num_obj;
}SP_REF_DOWNLOAD_PROGRESS_PARAMS;

typedef struct _SP_REF_MANAGE_CONNECTION_PARAMS_
{
    BOOLEAN enable_connection;
    BOOLEAN persist_state;
}SP_REF_MANAGE_CONNECTION_PARAMS;

typedef struct _SP_REF_PLATFORM_SETTINGS_PARAMS_
{
    UBYTE dcss_ts_scan_action;
}SP_REF_PLATFORM_SETTINGS_PARAMS;

typedef VWSC_SERVER_t  SP_REF_UHE_SERVER_PARAMS;

typedef struct _SP_REF_HANDLE_IR_KEY_PARAMS_
{
    uint8_t disable_all_ir_key;
    uint8_t disable_explicit_ir_key;
    ULONG   disable_explicit_ir_key_list[IR_KEY_LIST_LEN];
}SP_REF_HANDLE_IR_KEY_PARAM;

typedef struct _SP_REF_TTRIGGER_SW_DOWNLOAD_PARAMS_
{
    BOOLEAN default_params;
    ULONG  download_type;
    ULONG  sw_dwld_version;
    BOOLEAN  use_emm_data;
    ULONG  snooze_time;
}SP_REF_TTRIGGER_SW_DOWNLOAD_PARAMS;

typedef enum _SW_DOWNLOAD_ACTION_COMMAND_ {
    SW_DOWNLOAD_ACTION_UNKNOWN = 0,
    SW_DOWNLOAD_ACTION_TRIGGER_EMM,
    SW_DOWNLOAD_ACTION_RESET_EMM,
    SW_DOWNLOAD_ACTION_SNOOZE_TIME
}SW_DOWNLOAD_ACTION_COMMAND;

typedef struct _SP_REF_SW_DOWNLOAD_ACTION_PARAMS_
{
    SW_DOWNLOAD_ACTION_COMMAND download_command;
    ULONG  download_type;
    ULONG  download_version;
    ULONG  snooze_duration;
}SP_REF_SW_DOWNLOAD_ACTION_PARAMS;

typedef enum _SP_REF_DECODE_THUMBNAIL_PARAMS_COMMAND {
        TND_UNKNOWN = 0,
        TND_DECODE,
        TND_CLEANUP,
        TND_DCANDCL, /* Decode and delete command */
} SP_REF_DECODE_THUMBNAIL_PARAMS_COMMAND;

typedef struct {
    SP_REF_DECODE_THUMBNAIL_PARAMS_COMMAND id;
    char *command;
} SP_REF_DECODE_THUMBNAIL_PARAMS_COMMAND_MAP_ENTRY;

extern SP_REF_DECODE_THUMBNAIL_PARAMS_COMMAND_MAP_ENTRY f_decode_thumbnail_command_map[SP_REF_DECODE_THUMBNAIL_PARAMS_COMMAND_MAP_ENTRY_COUNT];

/* Parsed payload and error info for '/middleware/decodeThumbnail' */
typedef struct _SP_REF_DECODE_THUMBNAIL_PARAMS_ {
    SP_REF_DECODE_THUMBNAIL_PARAMS_COMMAND command;
    BOOLEAN is_valid_param;
    char error_param[VWS_TEMP_STRING_LENGTH_64B];
    LONG start_segment;
    LONG segment_count;
    LONG frame_limit;
    LONG del_start_segment;
    LONG del_segment_count;
} SP_REF_DECODE_THUMBNAIL_PARAMS;

/* Parsed QR data payload and its length '/middleware/qrcode' */
typedef struct _SP_REF_GENERATE_QR_CODE_PARAMS_ {
    UBYTE *qr_data;
    USHORT qr_data_length;
    USHORT qr_image_width;
    USHORT qr_image_height;
} SP_REF_GENERATE_QR_CODE_PARAMS;

typedef struct _SP_REF_APP_MODE_PARAMS_
{
    UBYTE app_mode[VWS_TEMP_STRING_LENGTH_16B];
}SP_REF_APP_MODE_PARAMS;

/* This needs to be in sync with CLSYNC_SERVICE_LIST_UPDATE_PARAMS as its sent as event payload*/
typedef struct SP_REF_SERVICE_LIST_UPDATE_PARAMS_
{
    /*If profile type param not sent with request, then use existing profile type itself */
    BOOLEAN use_existing_profile_type;
    BOOLEAN is_adults_profile;
}SP_REF_SERVICE_LIST_UPDATE_PARAMS;

/*This structure will hold information if any user is active in wifi screens*/
typedef struct _SP_REF_USER_ACTVITY_WIFI_SETTINGS_
{
    BOOLEAN is_user_active;
}SP_REF_USER_ACTVITY_WIFI_SETTINGS;

/* App data file payload and its length '/middleware/files' */
typedef struct _SP_REF_GENERATE_APP_DATA_FILE_PARAMS_ {
    UBYTE *app_data_file_name;
    UBYTE *app_data_file;
    ULONG app_data_file_length;
} SP_REF_APP_DATA_FILE_PARAMS;

typedef struct _SP_REF_BG_ACTION_PARAMS_ {
    ULONG bg_actions;
} SP_REF_BG_ACTION_PARAMS;

typedef enum _SP_REF_CLOUD_SYNC_FLAGS
{
    SP_REF_CLOUD_SYNC_FLAGS_INVALID = 0x00,
    SP_REF_CLOUD_SYNC_FLAGS_PROFILE = 0x01
} SP_REF_CLOUD_SYNC_FLAGS;

typedef struct _SP_REF_CLOUD_SYNC_FLAGS_PARAMS{
    SP_REF_CLOUD_SYNC_FLAGS sync_flags_feature;
    BOOLEAN                 profile_flag;
} SP_REF_CLOUD_SYNC_FLAGS_PARAMS;

typedef struct _SP_REF_TRIGGER_CLOUD_LOG_PARAMS
{
    char scenario_name[VWS_TEMP_STRING_LENGTH_32B];
}SP_REF_TRIGGER_CLOUD_LOG_PARAMS;

typedef struct _SP_MIDDLEWARE_API_CONTEXT_
{
    VWSS_SP_REQUEST_PARAMS      *request_params;
    VWS_JSON_Context_t          json_resp;
    SP_MIDDLEWARE_REQUEST_TYPE  ref_mw_req_type;
    SYSTEM_STATUS               status;
    union
    {
#ifdef FEATURE_IP_SUPPORT
        SP_REF_DEVICES_PING_PARAMS        ping_params;
#endif /* FEATURE_IP_SUPPORT */
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
        SP_REF_DEVICES_BOOTSTRAP_PARAMS  bootstrap_params;
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */
#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
        SP_REF_DB_INFO_PARAMS dbinfo_params;
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */
        SP_REF_DOWNLOAD_PROGRESS_PARAMS  dwnldprgrs_params;
        SP_REF_MANAGE_CONNECTION_PARAMS  connection_params;
        SP_REF_PLATFORM_SETTINGS_PARAMS  settings_params;
        SP_REF_UHE_SERVER_PARAMS         server_params;
        SP_REF_HANDLE_IR_KEY_PARAM       ir_key_params;
        SP_REF_TTRIGGER_SW_DOWNLOAD_PARAMS sw_dwld_params;
        SP_REF_SW_DOWNLOAD_ACTION_PARAMS sw_dwld_action_params;
        SP_REF_DECODE_THUMBNAIL_PARAMS   thumbnail_params;
        SP_REF_GENERATE_QR_CODE_PARAMS   qr_code_params;
        SP_REF_APP_MODE_PARAMS           app_mode_params;
        SP_REF_APP_DATA_FILE_PARAMS      app_data_file_params;
        SP_REF_BG_ACTION_PARAMS          bg_action_params;
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
        SP_REF_USER_ACTVITY_WIFI_SETTINGS user_activity_wifi_settings;
#endif
        SP_REF_SERVICE_LIST_UPDATE_PARAMS svc_list_update_params;
        SP_REF_CLOUD_SYNC_FLAGS_PARAMS    cloud_sync_flags_params;
        SP_REF_TRIGGER_CLOUD_LOG_PARAMS   trigger_cloud_log_params;
    } payload_params;
} SP_MIDDLEWARE_API_CONTEXT;

typedef SYSTEM_STATUS (* sp_mw_api_payload_parser_t)(SYSTEMUTIL_JSON_Item json_item, SP_MIDDLEWARE_API_CONTEXT *ctx);
typedef SYSTEM_STATUS (* sp_mw_api_req_handler_t)(SP_MIDDLEWARE_API_CONTEXT *ctx);

typedef struct {
    VWSS_HTTP_METHOD            http_method;
    SP_MIDDLEWARE_REQUEST_TYPE  req_type;
    sp_mw_api_payload_parser_t  payload_parser;
    sp_mw_api_req_handler_t     req_handler;
} SP_MW_API_REQ_TYPE_PAYLOAD_PARSER_MAP;

typedef struct {
    SP_MIDDLEWARE_REQUEST_TYPE  req_type;
    sp_mw_api_payload_parser_t  payload_parser;
    sp_mw_api_req_handler_t     req_handler;
} SP_MW_API_DELETE_REQ_PAYLOAD_PARSER_MAP;

typedef enum _SP_MW_PLATFORM_LNB_SETTINGS_DCSS_REPROGRAM_ACTION_MASK_
{
    MW_API_PLATFORM_LNB_SETTINGS_DCSS_TS_SCAN_ACTION_INVALID,
    MW_API_PLATFORM_LNB_SETTINGS_DCSS_TS_SCAN_ACTION_START,
    MW_API_PLATFORM_LNB_SETTINGS_DCSS_TS_SCAN_ACTION_STOP
}SP_MW_PLATFORM_LNB_SETTINGS_DCSS_REPROGRAM_ACTION_MASK;

extern SP_MW_API_REQ_TYPE_PAYLOAD_PARSER_MAP f_mw_api_req_hander[];

extern SP_MW_API_DELETE_REQ_PAYLOAD_PARSER_MAP f_mw_api_delete_req_hander[];

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params);

SYSTEM_STATUS VWSS_SP_Middlware_API_ExecAndFrameJSONResp(SP_MIDDLEWARE_API_CONTEXT *ctx);

#ifdef FEATURE_IP_SUPPORT
typedef void (*SPPingTMSStatusCallback)(PING_HANDLE handle,
                            ULONG round_trip_time,
                            PING_STATUS ping_status,
                            PING_ERROR_CODE error_code);

SYSTEM_STATUS SP_RegisterTMSPingStatusHandler(SPPingTMSStatusCallback handler);

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessPingHostReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
#endif /* FEATURE_IP_SUPPORT */

#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessBootstrapReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessManageConnectionReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessSwDownloadAction(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessStorageDeviceRemovalReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessDcssTSScanReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessUheServerList(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessTriggerDrmActivateReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessTriggerCloudConnectivityReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessCheckCloudServerStatusReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessIrKeyReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessResetStb(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessTriggerSwDownload(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessTriggerServiceListUpdate(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessActivateDevice(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_DecodeThumbnail(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessTriggerEmmPull(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessGenerateQRCode(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessDeleteQRCode(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessAppMode(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessAppDataFileStoreReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessTriggerBgTask(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessUserActivityWifiSettings(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessCloudSyncFlagsReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessTriggerCloudLog(SP_MIDDLEWARE_API_CONTEXT *ctx);

#endif /* __VWSS_SP_MIDDLEWARE_H__ */

