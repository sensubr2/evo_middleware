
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
*  Task/Module Name    : SP REF DEVICES
*  File Name           : vwss_sp_ref_devices.h
*  Author              : Anil Chatty
*  Originated          : 27-June-2016
*
*  Description         : This file provides the interfaces to interact
*                        with the REF DEVICES module
*
******************************************************************************/

#ifndef __VWSS_SP_REF_DEVICES_H__
#define __VWSS_SP_REF_DEVICES_H__

#define REF_REQ_PATH_DEVICES            "/devices"
#define REF_REQ_PERIPHERALS             "peripherals"

#define REF_DEVICES                      "devices"
#define REF_DEVICES_PLAYOUT              "playout"
#define REF_DEVICES_PLAYOUT_MAIN         "main"
#define REF_DEVICES_APPLICATIONS         "applications"
#define REF_DEVICES_PLAY_SESSIONS        "playsessions"
#define REF_DEVICES_KEY                  "key"
#define REF_DEVICES_UI                   "ui"
#define REF_DEVICES_UI_DIALOGUE          "dialogue"
#define REF_DEVICES_FRONTPANEL           "frontpanelDisplay"
#define REF_DEVICES_SETTINGS             "settings"
#define REF_DEVICES_SETTINGS_FTI_SETUP   "ftiSetupDone"
#define REF_DEVICES_SETTINGS_LNB_MODE    "activeLNBMode"
#define REF_DEVICES_SETTINGS_LNB         "LNBs"
#define REF_DEVICES_SETTINGS_DCSS_LNB   "dcssLNB"
#define REF_DEVICES_SETTINGS_RF_CONNECTION_TYPE     "rfConnectionType"
#define REF_DEVICES_SETTINGS_PVR_SETTINGS           "pvrSettings"
#define REF_DEVICES_SETTINGS_LOCAL_PVR_SETTINGS     "localPVREnableStatus"
#define REF_DEVICES_SETTINGS_VIDEO_OUTPUT_SETTINGS  "videoOutputSettings"
#define REF_DEVICES_SETTINGS_VIDEO_RESOLUTION       "videoResolution"
#define REF_DEVICES_SETTINGS_VIDEO_OUTPUT           "videoOutput"
#define REF_DEVICES_SETTINGS_VIDEO_ASPECT_RATIO     "videoAspectRatio"
#define REF_DEVICES_SETTINGS_VIDEO_TV_FORMAT        "videoTvFormat"
#define REF_DEVICES_SETTINGS_VIDEO_REFRESH_RATE     "videoRefreshRate"

#define REF_DEVICES_SETTINGS_STB_DISPLAY_NAME       "displayName"
#define REF_DEVICES_SETTINGS_ENABLE_ADULT_FILTERING "adultFilteringEnabled"
#define REF_DEVICES_SETTINGS_TUNERS                 "tuners"
#define REF_DEVICES_SETTINGS_TUNER_SIGNAL_STATUS    "signalStatus"
#define REF_DEVICES_SETTINGS_BROADCAST_NETWORKS     "broadcastNetworks"
#define REF_DEVICES_SETTINGS_ENTRY_POINTS           "broadcastEntryPoints"
#define REF_DEVICES_SETTINGS_NETWORKS_INFO          "networksInfo"
#define REF_DEVICES_SETTINGS_WIFI                   "wifi"
#define REF_DEVICES_SETTINGS_WIFI_CONNECT           "connection"
#define REF_DEVICES_SETTINGS_WIFI_WPS_REGISTRATION  "wpsRegistration"

#define REF_DEVICES_SETTINGS_NETWORK_WIFI_AP                    "accessPoints"
#define REF_DEVICES_SETTINGS_WIFI_ACCESS_POINTS                 "wifiAccessPoints"
#define REF_DEVICES_SETTINGS_WIFI_CONNECTED_ACCESS_POINT        "wifiAccessPoint"
#define REF_DEVICES_SETTINGS_WIFI_ALLOW_DUPLICATE_SSIDS         "allowDuplicateSSIDs"
#define REF_DEVICES_SETTINGS_WIFI_NETWORKS_INFO_SOURCE          "source"
#define REF_DEVICES_SETTINGS_WIFI_NETWORKS_INFO_SOURCE_SCAN     "scan"
#define REF_DEVICES_SETTINGS_WIFI_NETWORKS_INFO_SOURCE_STORAGE  "storage"
#define REF_DEVICES_SETTINGS_WIFI_INCLUDE_WIFI_INFO             "includeWifiInfo"


#define REF_DEVICES_SETTINGS_TUNE_BROADCAST_ENTRYPOINT            "tuneToBroadcastEntryPoint"

#define REF_DEVICES_SETTINGS_WIFI                          "wifi"
#define REF_DEVICES_SETTINGS_WIFI_OPERATING_STATUS         "operatingStatus"
#define REF_DEVICES_SETTINGS_WIFI_ACCESS_POINT             "accessPoint"
#define REF_DEVICES_SETTINGS_WIFI_SCANNING                 "scanning"

#define REF_DEVICES_SETTINGS_DHCP_SERVER                   "dhcpServer"

#define REF_DEVICES_SETTINGS_ROAMING_STATUS                "roamingStatus"

#ifdef FEATURE_WIFI_AP_SUPPORT
#define REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT                  "wifiGWAccessPoint"
#define REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIGURE        "configuration"
#define REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_OPERATING_STATUS "operatingStatus"
#endif

#define REF_DEVICES_SETTINGS_NETWORK                "network"
#define REF_DEVICES_SETTINGS_ETHERNET               "ethernet"
#define REF_DEVICES_SETTINGS_PREFERENCE             "preference"
#define REF_DEVICES_SETTINGS_NETWORK_PREFERENCE     "networkPreference"

/*related to operation mode of STB */
#define REF_DEVICES_SETTINGS_DEPLOYMENT_MODE     "deploymentMode"
#define DEPLOYMENT_MODE_DTH_STR                   "dth"
#define DEPLOYMENT_MODE_IPMDU_STR                 "ipMDU"
#define DEPLOYMENT_MODE_IPTVUNICAST_STR           "iptvUnicast"
#define DEPLOYMENT_MODE_IPTVMULTICAST_STR         "iptvMulticast"

#define JSON_REF_DEVICE_DEPLOYMENT_MODE           "depMode"
#define MAX_DEPLOYMENT_MODE_SETTINGS               MAX_SUPPORTED_FRONT_ENDS

#define REF_DEVICES_DEVICE_STATUS                   "deviceStatus"
/* Device Status - OTT App Info */
#define REF_DEVICES_DEVICE_STATUS_OTT_APPS          "apps"
#define REF_DEVICES_DEVICE_STATUS_APPS_DOWNLOADED_INFO          "appDownloadInfo"
/* Device Status - caDiagnostics  */
#define REF_DEVICES_DEVICE_STATUS_CA_DIAGNOSTICS    "caDiagnostics"
#define REF_DEVICES_DEVICE_STATUS_RTN_STATUS        "rtnStatus"

#define REF_DEVICES_FRONTEND_CONFIGURATION          "frontendConfiguration"

/* Device Status - remote */
#define REF_DEVICES_DEVICE_STATUS_REMOTE                "remote"
#define REF_DEVICES_DEVICE_STATUS_REMOTE_BS             "batteryStatus"
#define REF_DEVICES_DEVICE_STATUS_REMOTE_BS_LOW         "low"
#define REF_DEVICES_DEVICE_STATUS_REMOTE_BS_LOW_SNOOZED "lowSnoozed"
#define REF_DEVICES_DEVICE_STATUS_REMOTE_BS_FULL        "full"

#define REF_DEVICES_DEVICE_STATUS_AD_DIAGNOSTICS                "linearAdDiagnostics"
#define REF_DEVICES_DEVICE_STATUS_AD_DIAGNOSTICS_TYPE                "type"

/* Device Status - reportNetworkStatus (last ReportNetworkStatus() call diagnostics) */
#ifdef FEATURE_REPORT_STB_PUBLIC_IP
#define REF_DEVICES_DEVICE_STATUS_REPORT_NETWORK_STATUS           "reportNetworkStatus"
#define JSON_REF_DEVICE_STATUS_REPORT_NW_LAST_REPORT_TIME         "lastReportTime"
#define JSON_REF_DEVICE_STATUS_REPORT_NW_LAST_REPORT_STATUS       "lastReportStatus"
#define JSON_REF_DEVICE_STATUS_REPORT_NW_LAST_ERROR_CODE          "lastReportErrorCode"
#endif /* FEATURE_REPORT_STB_PUBLIC_IP */

/* Device Status - siDiagnostics */
#define REF_DEVICES_DEVICE_STATUS_SI_DIAGNOSTICS                "siDiagnostics"

#define REF_DEVICES_DEVICE_STATUS_REMOTE_BATTERY_PERCENTAGE      "batteryPercentage"
#define REF_DEVICES_DEVICE_STATUS_REMOTE_RCUSW_VERSION          "rcuSoftwareVersion"

#define REF_DEVICES_DEVICE_QUOTA                    "deviceQuota"
#define REF_DEVICES_SETTINGS_USERBAND               "userBands"
#define REF_DEVICES_SETTINGS_SATCR_DEVICES          "satcrDevices"
#define REF_DEVICES_SETTINGS_SATCR_DEVICE           "satcrDevice"
#define REF_DEVICES_SETTINGS_RF_PORTS               "rfPorts"
#define REF_DEVICES_SETTINGS_RF_PORT_NUMBER         "portNumber"
#define REF_DEVICES_SETTINGS_SATCR_INDEX            "deviceId"
#define REF_DEVICES_SETTINGS_USERBAND_UPDATE        "userBandSettings"
#define REF_DEVICES_BOUQUET_VERSION                 "bouquetVersion"

#define REF_DEVICES_DEVICE_UP_TIME                  "deviceUpTime"
#define REF_DEVICES_HARD_DISK_POWER_STATUS          "hardDiskPowerStatus"
#define REF_DEVICES_STATE_POWER_ON                  "PoweredOn"
#define REF_DEVICES_STATE_POWER_TURNING_ON          "PowerTurningOn"
#define REF_DEVICES_STATE_POWER_OFF                 "PoweredOff"
#define REF_DEVICES_STATE_POWER_TURNING_OFF         "PowerTurningOff"
#define REF_DEVICES_STATE_POWER_UNKNOWN             "PowerStatusUnknown"

#define REF_DEVICES_STORAGE_DISK_STATUS                         "storageDeviceStatus"
#define REF_DEVICES_STORAGE_DISK_STATUS_UNKNOWN                 "unknown"
#define REF_DEVICES_STORAGE_DISK_STATUS_MOUNTING_START          "mountingStart"
#define REF_DEVICES_STORAGE_DISK_STATUS_MOUNTING_SUCCESS        "mountingSuccess"
#define REF_DEVICES_STORAGE_DISK_STATUS_MOUNTING_FAILED         "mountingFailed"
#define REF_DEVICES_STORAGE_DISK_STATUS_UNMOUNTING_START        "unmountingStart"
#define REF_DEVICES_STORAGE_DISK_STATUS_UNMOUNTING_SUCCESS      "unmountingSuccess"
#define REF_DEVICES_STORAGE_DISK_STATUS_UNMOUNTING_FAILED       "unmountingStart"
#define REF_DEVICES_STORAGE_DISK_STATUS_FORMAT_START            "formatStart"
#define REF_DEVICES_STORAGE_DISK_STATUS_FORMAT_SUCCESS          "formatSuccess"
#define REF_DEVICES_STORAGE_DISK_STATUS_FORMAT_FAILED           "formatStart"
#define REF_DEVICES_STORAGE_DISK_STATUS_ACTIVATED               "activated"
#define REF_DEVICES_STORAGE_DISK_STATUS_ACTIVATION_FAILED       "activationFailed"
#define REF_DEVICES_STORAGE_DISK_STATUS_ACTIVATION_DISABLED     "activationDisabled"
#define REF_DEVICES_STORAGE_DISK_STATUS_DEACTIVATED             "deactivated"
#define REF_DEVICES_STORAGE_DISK_STATUS_DEACTIVATION_FAILED     "deactivationFailed"
#define REF_DEVICES_STORAGE_DISK_STATUS_UNORDERLY_DEACTIVATED   "unorderlyDeactivated"
#define REF_DEVICES_STORAGE_DISK_STATUS_NOT_COMPATIBLE          "notCompatible"

#define REF_DEVICES_STORAGE_DISK_STATUS_AUTHORIZED                 "authorized"
#define REF_DEVICES_STORAGE_DISK_STATUS_NOT_AUTHORIZED          "notAuthorized"

#define REF_DEVICES_HDD_FORMAT_STATUS               "hddFormatStatus"
#define REF_DEVICES_HDD_FORMAT_INPROGRESS           "inProgress"
#define REF_DEVICES_HDD_FORMAT_NOT_INPROGRESS       "notInProgress"

#define REF_DEVICES_NVRAM_RESET_STATUS              "nvramResetStatus"
#define REF_DEVICES_NVRAM_RESET_INPROGRESS          "resetInProgress"
#define REF_DEVICES_NVRAM_NOT_RESETED               "idle"

#define REF_DEVICES_BMAIL                           "bmailMessages"
#define JSON_REF_DEVICES_PLAYOUT_MAIN_PUT_PARAMS_INSTANCEID     "id"
#define JSON_REF_DEVICES_PLAYOUT_MAIN_PUT_PARAMS_POSITION       "position"

#define REF_DEVICES_PLAYOUT_CONTROL                "control"
#define REF_DEVICES_PLAYOUT_SPEED                  "speed"
#define REF_DEVICES_PLAYOUT_POSITION               "position"
#define REF_DEVICES_PLAYOUT_VOLUME                 "volume"
#define REF_DEVICES_PLAYOUT_AUDIO_TRACK_CHANGE     "audioTrackChange"
#define REF_DEVICES_PLAYOUT_TEXT_TRACK_CHANGE      "textTrackChange"

#define REF_DEVICES_PLAYSESSION_KEEPALIVE           "keepAlive"

#define REF_DEVICES_INTERNAL_ERROR_MSG              "internal server error"
#define REF_DEVICES_INVALID_PARAM_MSG               "invalid parameter"
#define REF_DEVICES_MANDATORY_PARAM_MSG             "mandatory parameter missing"
#define REF_DEVICES_DATA_UNAVAILABLE_MSG            "data unavailable"
#define REF_DEVICES_SERVICE_UNAVAILABLE_MSG         "service unavailable"
#define REF_DEVICES_METHOD_NOT_ALLOWED              "Method not allowed"


#define VWSS_REF_DEVICES_INPUT_OBJECT_NUMENTRY                      "NUMBERENTRY"
#define VWSS_REF_DEVICES_ERROR_OBJECT_CA                            "ERROR_CA"
#define VWSS_REF_DEVICES_ERROR_OBJECT_SIGNAL_LOSS                   "ERROR_NO_SIGNAL"
#define VWSS_REF_DEVICES_ERROR_OBJECT_SIGNAL                        "ERROR_SIGNAL"
#define VWSS_REF_DEVICES_ERROR_OBJECT_NO_PLAYOUT                    "ERROR_NO_PLAYOUT"

#define REF_DEVICES_PLAY_SESSION_QUERY_PARAM_CHANNEL_ID             "channelId"
#define REF_DEVICES_PLAY_SESSION_QUERY_PARAM_INSTANCE_ID            "instanceId"
#define REF_DEVICES_PLAY_SESSION_QUERY_PARAM_START_POSITION         "startingPosition"
#define REF_DEVICES_PLAY_SESSION_QUERY_PARAM_AUDIO_LANGUAGES        "audioLanguages"
#define REF_DEVICES_PLAY_SESSION_QUERY_PARAM_SUBTITLE_LANGUAGES     "subtitleLanguages"
#define REF_DEVICES_PLAY_SESSION_QUERY_PARAM_NETWORK_TYPE           "networkType"
#define REF_DEVICES_PLAY_SESSION_QUERY_PARAM_IS_IN_HOME             "isInHome"
#define REF_DEVICES_PLAY_SESSION_QUERY_PARAM_TRANSCODE_PROFILE      "transcodeProfile"
#define REF_DEVICES_PLAY_SESSION_QUERY_PARAM_LAST_PLAYED_POSITION   "playPosition"

#define REF_DEVICES_SETTINGS_DEVICEMODE                             "deviceMode"
#define REF_DEVICES_SETTINGS_SIGNAL_MONITOR                         "signalMonitor"
#define REF_DEVICES_SETTINGS_STANDBY_SETTINGS                       "standbySettings"
#define REF_DEVICES_SETTINGS_ABR_DIAGNOSTICS                        "AbrDiagnostics"

#define REF_DEVICES_SETTINGS_REMINDER                               "reminderSettings"

#define REF_DEVICES_SETTINGS_UI_SETTINGS                            "uiSettings"
#define REF_DEVICES_DVB_CONTENT_PREFIX      "dvb://"
#define REF_DEVICES_PVR_CONTEXT_PREFIX      "PVR"
#define REF_DEVICES_ME                      "me"
/*request/response JSON payload strings*/
#define JSON_STRING_VOLUMELEVEL                   "volumeLevel"

#define REF_DEVICES_SETTINGS_BLUETOOTH                          "bluetooth"
#define REF_DEVICES_BLUETOOTH_OPERATING_STATUS                  "operatingStatus"
#define REF_DEVICES_SETTINGS_BLUETOOTH_SCANNING                 "scan"
#define REF_DEVICES_SETTINGS_BLUETOOTH_CONNECT                  "connect"
#define REF_DEVICES_SETTINGS_BLUETOOTH_PAIR                     "pair"
#define REF_DEVICES_SETTINGS_BLUETOOTH_FORGET_DEVICE            "forgetDevice"
#define REF_DEVICES_SETTINGS_BLUETOOTH_BT_DEVICES               "btDevices"
#define REF_DEVICES_SETTINGS_BLUETOOTH_SCAN_FILTER_ALL          "all"
#define REF_DEVICES_SETTINGS_BLUETOOTH_SCAN_FILTER_RCU          "rcu"
#define REF_DEVICES_SETTINGS_BLUETOOTH_SCAN_FILTER_HEADSET      "headset"
#define REF_DEVICES_SETTINGS_BLUETOOTH_AUTOCONNECT      "autoConnect"

#define REF_DEVICES_SETTINGS_SATCR_CONFIGURATION                "satcrConfiguration"

#define REF_DEVICES_SETTINGS_PARAM_TRUE    "true"
#define REF_DEVICES_SETTINGS_PARAM_FALSE   "false"

/*DCSS REPROGRAMMING*/
#define REF_DEVICES_LNB_SETTINGS    "lnbSettings"
#define REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM   "dCSSReprogram"
#define JSON_REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM_ACTION   "action"
#define JSON_REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM_ACTION_START_STR   "start"
#define JSON_REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM_ACTION_STOP_STR   "stop"

#define REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN                       "broadcastNetworkScan"
#define JSON_REF_DEVICES_SETTINGS_USER_BROADCAST_ENTRY_POINT            "userBroadcastEntryPointInfo"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_STR                 "action"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SEARCH_TYPE_STR            "searchType"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE_STR                   "scanType"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_STR                 "broadcastSource"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_STR                   "scanMode"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_NETWORK_ID_STR             "networkId"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_IS_SIGNAL_MONITORING_STR   "isSignalMonitorReq"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_IS_MULTIPLE_SATELLITE_SCAN_STR   "isMultipleSatelliteScan"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_START_STR                 "start"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_STOP_STR                  "stop"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SEARCH_TYPE_HOME_STR             "home"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SEARCH_TYPE_SERVICE_STR          "service"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE_AUTO_STR                    "auto"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE_SINGLE_STR                  "single"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_APP_STR                   "app"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_NIT_STR                   "nit"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_FTA_STR                     "fta"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_CAS_STR                     "cas"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_ALL_STR                     "all"

#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ID                     "id"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_STATUS                 "networkScanStatus"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_STOP_SCAN              "stopScan"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_STATUS_SCANNING        "scanning"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_STATUS_SCAN_FINISHED   "scanFinished"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_COUNT                       "totalNetworkCount"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_TS_COUNT                    "totalTSCount"

#define REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE                            "broadcastNetworkStore"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION                "action"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_ADD_STR        "add"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_ADD_ALL_STR    "addAll"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_DELETE_STR     "delete"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_DELETE_ALL_STR "deleteAll"
#define JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_CHANNELS              "channels"
#define REF_DEVICES_SETTINGS_OTTAPP_PROVISION_START                             "startProvision"

#define REF_DEVICES_SETTINGS_ACTIVE_USERPROFILE                 "activeUserProfile"

/* Personal Bit Info */
#define REF_DEVICES_PERSONAL_BITS                               "personalBitsInfo"
#define REF_DEVICES_PERSONAL_BIT_COMMERICAL                     "isCommercial"
#define REF_DEVICES_PERSONAL_BIT_PARTIAL_DISCONNECT             "isPartialDisconnect"

#define BLUETOOTH_MAC_ADDR_MAX_LENGTH                6
#define BLUETOOTH_ADDR_STR_MAX_LENGTH                20

#define WIFI_AP_SSID_MAX_LENGTH                      33
#define WIFI_AP_WPA_ASCII_KEY_MAX_LENGTH             64


#define SP_REF_DEVICES_MAX_SNAPSHOT_FORMAT_LEN  (6)

#define REF_DEVICES_MAX_VOLUMELEVEL  (100)
#define REF_DEVICES_MIN_VOLUMELEVEL  (0)

#define PLAY_SESSIONS_POST_PARAMS_MAX_NETWORK_TYPE_LENGTH           (10)
#define PLAY_SESSIONS_POST_PARAMS_MAX_AUDIO_LANGUAGES_LENGTH        (16)
#define PLAY_SESSIONS_POST_PARAMS_MAX_SUBTITLE_LANGUAGES_LENGTH     (16)

#define REF_INVALID_REQUEST_ID              (-1)

#define IsRefDeviceRequestTypePrimary(x) 	((x >= REF_DEVICES_REQ_TYPE_MAIN_PLAYOUT && x <= REF_DEVICES_REQ_TYPE_UI_DIALOG))

#define TOKEN_INDICATOR_UNDER_SCORE         '_'

#define MAX_ITEMS_IN_TRANSCODE_PROFILE     10

#define TOTAL_TV_TYPE                           2
#define REF_TV_TYPE_SD                          0
#define REF_TV_TYPE_HD                          1
#define REF_SD_VIDEO_OUTPUT_GROUP_ID            1
#define REF_HD_VIDEO_OUTPUT_GROUP_ID            2
#define REF_WIFI_SCAN_TIMEOUT                   9000
#define REF_BT_SCAN_ID                          0xFFFF


#define JSON_REF_DEVICE_DEVICES                 "devices"
#define JSON_REF_DEVICE_TYPE                    "type"
#define JSON_REF_DEVICE_FTI_SETUP               "ftiSetupDone"
#define JSON_REF_DEVICE_VIDEO_OUTPUT_SETTINGS   "videoOutputSettings"
#define JSON_REF_DEVICE_VIDEO_RESOLUTION        "videoResolution"
#define JSON_REF_DEVICE_VIDEO_OUTPUT            "videoOutput"
#define JSON_REF_DEVICE_VIDEO_ASPECT_RATIO      "videoAspectRatio"
#define JSON_REF_DEVICE_VIDEO_TV_FORMAT         "videoTvFormat"
#define JSON_REF_DEVICE_VIDEO_REFRESH_RATE      "videoRefreshRate"

#define JSON_REF_DEVICE_SUPPORTED_RESOLUTIONS   "supportedResolutions"
#define JSON_REF_DEVICE_PREFERRED_RESOLUTIONS   "preferredHDResolution"

#define JSON_REF_DEVICE_AUDIO_OUTPUT_SETTINGS   "audioOutputSettings"
#define JSON_REF_DEVICE_AUDIO_HDMI_DELAY        "hdmiAudioDelay"
#define JSON_REF_DEVICE_AUDIO_SPDIF_DELAY       "spdifAudioDelay"
#define JSON_REF_DEVICE_AUDIO_HDMI_PREFERENCE   "hdmiAudioOutput"
#define JSON_REF_DEVICE_AUDIO_SPDIF_PREFERENCE  "spdifAudioOutput"
#define JSON_REF_DEVICE_AUDIO_PREFERENCE_PCM    "pcm"
#define JSON_REF_DEVICE_AUDIO_PREFERNECE_AUTO   "auto"

#define JSON_REF_DEVICE_HDMI_STATUS             "hdmiStatus"
#define JSON_REF_DEVICE_HDMI_CONNECTION_STATE   "hdmiConnectionState"
#define JSON_REF_DEVICE_HDCP_STATE              "hdcpState"
#define JSON_REF_DEVICE_HDMI_MANUFACTURER_NAME  "manufacturerName"
#define JSON_REF_DEVICE_HDMI_MODEL_NAME         "modelName"
#define JSON_REF_DEVICE_SERIAL_NO               "serialNumber"

#define JSON_REF_DEVICE_CUSTOMER_INFO                       "customerInfo"
#define JSON_REF_DEVICE_CUSTOMER_INFO_REG_TEL_NUM           "registeredMobile"
#define JSON_REF_DEVICE_CUSTOMER_INFO_CUSTOMER_ID           "id"
#define JSON_REF_DEVICE_CUSTOMER_INFO_RTN_STATUS            "rtnStatus"
#define JSON_REF_DEVICE_CUSTOMER_INFO_RTN_STATUS_NEW        "new"
#define JSON_REF_DEVICE_CUSTOMER_INFO_RTN_STATUS_CHANGED    "changed"
#define JSON_REF_DEVICE_CUSTOMER_INFO_RTN_STATUS_EXISTING   "existing"

#define JSON_REF_DEVICE_ACCOUNT_INFO                        "accountInfo"
#define JSON_REF_DEVICE_ACCOUNT_INFO_BAL_GEN_DATE           "balanceGenerationDate"
#define JSON_REF_DEVICE_ACCOUNT_INFO_PREV_RECHARGE_DATE     "previousRechargeDate"
#define JSON_REF_DEVICE_ACCOUNT_INFO_NEXT_RECHARGE_DATE     "nextRechargeDate"
#define JSON_REF_DEVICE_ACCOUNT_INFO_ORIGINAL_BAL           "originalBalance"
#define JSON_REF_DEVICE_ACCOUNT_INFO_CURRENT_BAL            "currentBalance"
#define JSON_REF_DEVICE_ACCOUNT_INFO_DAILY_BURN_RATE        "dailyBurnRate"
#define JSON_REF_DEVICE_ACCOUNT_INFO_PREV_RECHARGE_AMT      "previousRechargeAmount"
#define JSON_REF_DEVICE_ACCOUNT_INFO_MONTHLY_RENTAL         "monthlyRent"
#define JSON_REF_DEVICE_CURRENCY_SYMBOL                     "currencySymbol"

#define JSON_REF_DEVICE_SUB_INFO                           "subscriptionInfo"
#define JSON_REF_DEVICE_SUB_INFO_THRESHOLD_TYPE            "thresholdType"
#define JSON_REF_DEVICE_SUB_INFO_DAYS_REMAINING            "daysRemaining"
#define JSON_REF_DEVICE_SUB_INFO_MIN_RECHARGE_AMOUNT       "minRechargeAmount"
#define JSON_REF_DEVICE_SUB_INFO_INVALID                   "invalid"
#define JSON_REF_DEVICE_SUB_INFO_THRESHHOLD_TYPE_SAFE      "safe"
#define JSON_REF_DEVICE_SUB_INFO_THRESHHOLD_TYPE_WARNING   "warning"
#define JSON_REF_DEVICE_SUB_INFO_THRESHHOLD_TYPE_CRITICAL  "critical"
#define JSON_REF_DEVICE_SUB_INFO_THRESHHOLD_TYPE_ELAPSED   "elapsed"

#define JSON_REF_DEVICE_DIAGNOSTICS_INFO                   "diagnostics"
#define JSON_REF_DEVICE_CA_DIAGNOSTICS_INFO                "caDiagnosticsInfo"
#define JSON_REF_DEVICE_SI_DIAGNOSTICS_INFO                "siDiagnosticsInfo"

#define JSON_REF_DEVICE_SETTINGS            "settings"
#define JSON_REF_DEVICE_DISPLAY_NAME        "displayName"
#define JSON_REF_DEVICE_LAST_CHANNEL        "lastChannel"
#define JSON_REF_DEVICE_AUDIO_LANGUAGE      "audioLanguage"
#define JSON_REF_DEVICE_SUBTITLE_LANGUAGE   "subtitleLanguage"
#define JSON_REF_DEVICE_MANUFACTURER_NAME   "manufacturer"
#define JSON_REF_DEVICE_MODEL_NAME          "model"
#define JSON_REF_DEVICE_OS_NAME             "operatingSystemName"
#define JSON_REF_DEVICE_OS_VERSION          "operatingSystemVersion"
#define JSON_REF_DEVICE_APP_VERSION         "applicationVersion"
#define JSON_REF_DEVICE_DEFAULT_GATEAWAY    "defaultSTBGateway"
#define JSON_REF_GATEWAY_DISPLAY_NAME       "deviceDisplayName"
#define JSON_REF_DEVICE_DEVICE_ID           "deviceId"
#define JSON_REF_DEVICE_IS_ADULT_FILTERING_ENABLED  "adultFilteringEnabled"
#define JSON_REF_DEVICE_CPU_TEMPERATURE     "cpuTemperature"
#define JSON_REF_DEVICE_HDD_TEMPERATURE     "hardDiskTemperature"

/* Device Status - General Info */
#define JSON_REF_DEVICE_MANAGED_DEV_INFO    "managedDeviceInfo"
#define JSON_REF_DEVICE_STB_SERIAL_NUM      "stbSerialNumber"
#define JSON_REF_DEVICE_MANUFACTURE_ID      "manufactureId"
#define JSON_REF_DEVICE_MODEL_ID            "modelId"
#define JSON_REF_DEVICE_STB_HARDWARE_ID     "hardwareRevision"
#define JSON_REF_DEVICE_CA_STB_ID           "caSTBID"
#define JSON_REF_DEVICE_CHIP_ID             "chipId"
#define JSON_REF_DEVICE_BOUQUET_ID          "bouquetId"
#define JSON_REF_DEVICE_BL3_DWNLD_STATUS     "bootloader3DownloadStatus"
#define JSON_REF_DEVICE_LC_DWNLD_STATUS     "loaderConfigDownloadStatus"
#define JSON_REF_DEVICE_BL_DWNLD_STATUS     "bootloaderDownloadStatus"
#define JSON_REF_DEVICE_SW_DWNLD_STATUS     "swDownloadStatus"
#define JSON_REF_DEVICE_SW_COMPO            "swComponent"
#define JSON_REF_DEVICE_SW_COMPO_VERSIONS   "swVersions"
#define JSON_REF_DEVICE_SW_COMPO_VERSION    "swVersion"
#define JSON_REF_DEVICE_SW_COMPO_DRIVERS    "drivers"
#define JSON_REF_DEVICE_SW_COMPO_BOOTLOADER "bootLoader"
#define JSON_REF_DEVICE_SW_COMPO_LOADERCONFIG "loaderConfig"
#define JSON_REF_DEVICE_SW_COMPO_BOOTLOADER3 "bootLoader3"
#define JSON_REF_DEVICE_SW_COMPO_SW_STACK   "swStackVersion"
#define JSON_REF_DEVICE_DEVICE_MODE         "deviceMode"
#define JSON_REF_DEVICE_SW_COMPO_SW_SIGNING "swSigningVersion"
#define JSON_REF_DEVICE_SW_COMPO_VERIFIER   "verifier"
#define JSON_REF_DEVICE_SW_COMPO_VGV        "vgv"
#define JSON_REF_DEVICE_SW_COMPO_DRMA       "drmAgent"
#define JSON_REF_DEVICE_SW_COMPO_CURL       "curl"
#define JSON_REF_DEVICE_SW_COMPO_SSL        "ssl"
#define JSON_REF_DEVICE_COUNTRY_CODE        "countryCode"

/* Device Status - Broadcast Entry point Info */
#define JSON_REF_DEVICE_STATUS_ENTRY_POINT_INFO  "broadCastEntryPointInfo"
#define JSON_REF_DEVICE_BOOT_LOADER_ENTRY_POINT         "bootLoaderEntryPoint"
#define JSON_REF_DEVICE_BOOT_LOADER_ENTRY_POINT_FLAG    "bootLoaderEntryPointFlag"

/* Device Status - Smart Card Info */
#define JSON_REF_DEVICE_STATUS_CARD_INFO       "smartCardInfo"
#define JSON_REF_DEVICE_STATUS_CARD_IDENTIFIER "id"
#define JSON_REF_DEVICE_STATUS_CARD_STATUS     "cardStatus"
#define JSON_REF_DEVICE_STATUS_CARD_ID         "cardId"
#define JSON_REF_DEVICE_STATUS_CARD_FLAGS         "smartCardFlags"
#define JSON_REF_DEVICE_STATUS_CARD_AUTH_FLAG   "smartCardAuthFlag"
#define JSON_REF_DEVICE_STATUS_CARD_PVR_AUTH_FLAG "pvrAuthorization"
#define JSON_REF_DEVICE_STATUS_CARD_AUTH_FLAG_VALUE "value"
#define JSON_REF_DEVICE_STATUS_CARD_FLAG_ENABLED "enabled"
#define JSON_REF_DEVICE_STATUS_CARD_FLAG_DISABLED "disabled"
#define JSON_REF_DEVICE_STATUS_CARD_PAIRED_FLAG   "smartCardPairedFlag"

/* Device Status - OTT App Info */
#define JSON_REF_DEVICE_STATUS_OTT_APP_INFO         "appInfo"
#define JSON_REF_DEVICE_STATUS_OTT_APP_NAME         "appName"
#define JSON_REF_DEVICE_STATUS_OTT_APP_VERSION      "version"

/* Device Status - OTT App Auxillary Info */
#define JSON_REF_DEVICE_STATUS_OTT_APP_AUX_INFO            "appAuxInfo"
#define JSON_REF_DEVICE_STATUS_OTT_APP_AUX_ITEM_KEY        "itemKey"
#define JSON_REF_DEVICE_STATUS_OTT_APP_AUX_ITEM_VALUE      "itemValue"

/* Device Status - caDiagnostics */
#define JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_STB_LABEL             "caStbLabel"
#define JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_EMM_PROCESSING_DATA   "emmProcessingData"
#define JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_ECM_PROCESSING_DATA   "ecmProcessingData"
#define JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_LKCT                  "lkCT"
#define JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_ZIPCODE               "zipCode"
#define JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_BOUQUET_ID            "bouquetID"
#define JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_SERVICEBLOCK          "serviceBlock"
#define JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_OPPVTABLE             "oppvTable"
#define JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_PPVSERVICE            "ppvService"
#define JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_AREA_ABC              "areaABC"

/* Device Status - OTT App Info */
#define JSON_REF_DEVICE_STATUS_APPS_DOWNLOAD_INFO         "packageInfo"
#define JSON_REF_DEVICE_STATUS_APPS_DOWNLOAD_NAME         "packageName"
#define JSON_REF_DEVICE_STATUS_APPS_DOWNLOAD_VERSION      "packageVersion"

#define JSON_REF_DEVICE_STATUS_AD_TYPE_ATTRIBUTE            "attributes"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_EXPRESSION           "expression"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_CAMPAIGN             "campaign"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_TARGET_STATS         "targetStats"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_ASSET_STATUS         "assetStats"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_RULE                 "rule"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_SPLICE               "splice"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_SA_SELECTION         "saSelection"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_REPORTING            "reportStats"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_THREADS              "threadStates"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_MPL_PROFILE          "mplProfiles"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_THREADS_STACK_INFO   "threadsStack"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_MEMPOOL_INFO         "memoryPool"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_PROCFS               "procInfo"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_THREAD_EVENTS        "threadEvents"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_SESSION_STATES       "sessionStates"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_D1_INFO              "d1Info"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_D2_INFO              "d2Info"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_SCD_STATS            "scdStats"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_PARTIAL_ASSET_STATS  "partialStats"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_FAILED_ASSET_STATS   "failedStats"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_PROCESS_INFO         "processInfo"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_CWT_CHANNELS         "cwtChannels"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_WHITE_LIST           "whiteList"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_IP_REPORTING         "ipReporting"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_IP_IRIS_STAT         "ipIrisStat"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_IP_DISCOVERY         "ipDiscovery"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_IP_CHANNELS          "ipChannels"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_IP_PREFETCH_LIST     "ipPrefetchList"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_IP_ASSET_STAT        "ipAssetStats"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_IP_SPLICE            "ipSplice"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_IP_DECISION          "ipDecision"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_IP_SA_SELECTION      "ipSaSelection"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_IP_NW_INFO           "ipNwInfo"
#define JSON_REF_DEVICE_STATUS_AD_TYPE_IP_TRACE_INFO        "ipTraceInfo"
#define JSON_REF_DEVICE_STATUS_IRIS_OPMODE                  "irisOpMode"

#define JSON_REF_DEVICE_ITEM_IP_ADDRESSES   "IPAddresses"
#define JSON_REF_DEVICE_ITEM_IP_TUNED_MULTICAST_ADDRESSES_STR   "tunedServiceMulticastAddress"
#define JSON_REF_DEVICE_ITEM_IP_SI_MULTICAST_ADDRESSES_STR   "siMulticastAddress"
#define JSON_REF_DEVICE_ITEM_IP_EMM_MULTICAST_ADDRESSES_STR   "emmMulticastMembershipList"

#define JSON_REF_DEVICE_ITEM_SI_MULTICAST_STATUS     "siMulticastStatus"
#define JSON_REF_DEVICE_ITEM_AV_MULTICAST_STATUS     "avMulticastStatus"

#define JSON_REF_DEVICE_ITEM_MULTICAST_CONNECTED     "connected"
#define JSON_REF_DEVICE_ITEM_MULTICAST_DISCONNECTED  "disconnected"
#define JSON_REF_DEVICE_ITEM_MULTICAST_UNAVAILABLE   "unavailable"

#define JSON_REF_DEVICE_IP_ADDRESS          "address"
#define JSON_REF_DEVICE_IP_TYPE             "type"

#define JSON_REF_DEVICE_QUOTA_INFO                     "deviceQuota"
#define JSON_REF_DEVICE_QUOTA_PERCENTAGE_AVAILABLE     "percentageAvailable"
#define JSON_REF_DEVICE_QUOTA_PERCENTAGE_USED          "percentageUsed"

#define JSON_REF_DEVICE_DRM_TYPE                "drmType"
#define JSON_REF_DEVICE_DRM_PROPERTIES          "drmProperties"
#define JSON_REF_DEVICE_USER_PROFILE_ID         "userProfileId"
#define JSON_REF_DEVICE_DRM_ACTIVATION_TYPE     "drmActivationType"
#define JSON_REF_DEVICE_DRM_ACTIVATION_TIME     "drmActivationTime"
#define JSON_REF_DEVICE_DRM_ACTIVATION_STATUS   "drmStatus"
#define JSON_REF_DEVICE_DRM_DEVICEID            "drmDeviceID"
#define JSON_REF_DEVICE_DRM_DOMAINID            "drmDomainID"

#define JSON_REF_DEVICE_DRM_TYPE_INVALID_STR               "INVALID"
#define JSON_REF_DEVICE_DRM_TYPE_ONE_WAY_STR               "ONE_WAY"
#define JSON_REF_DEVICE_DRM_TYPE_TWO_WAY_STR               "TWO_WAY"
#define JSON_REF_DEVICE_DRM_TYPE_SELF_ACT_STR              "SELF_ACTIVATION"

#define JSON_REF_DEVICE_DRM_ACTIVATION_ERROR_STR           "ERROR"
#define JSON_REF_DEVICE_DRM_ACTIVATION_OK_STR              "OK"
#define JSON_REF_DEVICE_DRM_ACTIVATION_ACTIVATED_STR       "ACTIVATED"
#define JSON_REF_DEVICE_DRM_ACTIVATION_ONLINE_REQ_STR      "ONLINE_REQUIRED"
#define JSON_REF_DEVICE_DRM_ACTIVATION_SERVER_ERR_STR      "SERVER_ERROR"
#define JSON_REF_DEVICE_DRM_ACTIVATION_NOT_ACTIVE_STR      "NOT_ACTIVE"

#define JSON_REF_DEVICE_CSDS_URL                           "csdsUrl"
#define JSON_REF_DEVICE_SAC_STATUS                         "sacStatus"
#define JSON_REF_DEVICE_CONNECTIVITY_REQUEST_STATUS        "connectivityRequestStatus"

#define JSON_REF_DEVICE_SAC_STATUS_OK_STR                           "OK"
#define JSON_REF_DEVICE_SAC_STATUS_USER_CREDENTIALS_ERROR_STR       "USER_CREDENTIALS_ERROR"
#define JSON_REF_DEVICE_SAC_STATUS_COMMUNICATION_ERROR_STR          "COMMUNICATION_ERROR"
#define JSON_REF_DEVICE_SAC_STATUS_INVALID_CREDENTIALS_ERROR_STR    "INVALID_CREDENTIALS_ERROR"
#define JSON_REF_DEVICE_SAC_STATUS_SECURITY_ERROR_STR               "SECURITY_ERROR"
#define JSON_REF_DEVICE_SAC_STATUS_DEVICE_PROBLEM_ERROR_STR         "DEVICE_PROBLEM_ERROR"
#define JSON_REF_DEVICE_SAC_STATUS_NUM_OF_DEVICES_EXCEED_ERROR_STR  "NUM_OF_DEVICES_EXCEED_ERROR"
#define JSON_REF_DEVICE_SAC_STATUS_SERVER_ERROR_STR                 "SERVER_ERROR"
#define JSON_REF_DEVICE_SAC_STATUS_SEC_DEVICE_ERROR_STR             "SEC_DEVICE_ERROR"
#define JSON_REF_DEVICE_SAC_STATUS_TIMEOUT_ERROR_STR                "TIMEOUT_ERROR"
#define JSON_REF_DEVICE_SAC_STATUS_OUT_OF_RESOURCES_ERROR_STR       "OUT_OF_RESOURCES"
#define JSON_REF_DEVICE_SAC_STATUS_SERVER_BUSY_ERROR_STR            "SERVER_BUSY"
#define JSON_REF_DEVICE_SAC_STATUS_CHECK_ACTIVATION_ERROR_STR       "CHECK_ACTIVATION"
#define JSON_REF_DEVICE_SAC_STATUS_DOWN_ERROR_STR                   "DOWN"
#define JSON_REF_DEVICE_SAC_STATUS_UNKNOWN_ERROR_STR                "UNKNOWN_ERROR"

#define JSON_REF_DEVICE_CONNECTIVITY_0                     "serverConnectionFailed"
#define JSON_REF_DEVICE_CONNECTIVITY_200                   "ok"
#define JSON_REF_DEVICE_CONNECTIVITY_401                   "unauthorized"
#define JSON_REF_DEVICE_CONNECTIVITY_408                   "requestTimeout"
#define JSON_REF_DEVICE_CONNECTIVITY_700                   "serverNotReachable"
#define JSON_REF_DEVICE_CONNECTIVITY_800                   "noNetworkAvailable"
#define JSON_REF_DEVICE_CONNECTIVITY_951                   "inWaitingRoom"
#define JSON_REF_DEVICE_CONNECTIVITY_UNKNOWN_ERROR         "unknownError"

#define JSON_REF_DEVICE_NO_OF_CD_ALLOWED                   "noOfCDAllowed"
#define JSON_REF_DEVICE_NO_OF_CD_CONNECTED                 "noOfCDConnected"
#define JSON_REF_DEVICE_NO_OF_IP_CLIENT_CONNECTED          "noOfIPClientConnected"

#define JSON_REF_DEVICE_PROXIMITY_INFO                     "proximityInfo"
#define JSON_REF_DEVICE_PROXIMITY_RTT_STATUS               "rttStatus"
#define JSON_REF_DEVICE_PROXIMITY_LAST_RETRY_TIME          "lastRetryTime"
#define JSON_REF_DEVICE_PROXIMITY_RTT_TIME                 "rttTime"

#define JSON_REF_DEVICE_RTT_STATUS_INVALID                 "invalid"
#define JSON_REF_DEVICE_RTT_STATUS_VALID                   "valid"
#define JSON_REF_DEVICE_RTT_STATUS_COMMUNICATION_ERROR     "communicationError"

#define JSON_REF_DEVICE_MOCA_INFO                           "mocaInfo"
#define JSON_REF_DEVICE_MOCA_HW_VERSION                     "hardwareVersion"
#define JSON_REF_DEVICE_MOCA_INTERFACE_STATE                "interfaceState"
#define JSON_REF_DEVICE_MOCA_NC_STATUS                      "deviceNCStatus"
#define JSON_REF_DEVICE_MOCA_CURR_FREQUENCY                 "currentFrequency"
#define JSON_REF_DEVICE_MOCA_PRIVACY_ENABLED                "privacyEnabled"
#define JSON_REF_DEVICE_MOCA_TX_PACKET_COUNT                "txPktCnt"
#define JSON_REF_DEVICE_MOCA_RX_PACKET_COUNT                "rxPktCnt"
#define JSON_REF_DEVICE_MOCA_ERR_PACKET_COUNT               "errPktCnt"
#define JSON_REF_DEVICE_MOCA_VERSION                        "mocaVersion"
#define JSON_REF_DEVICE_MOCA_NC_NODE_ID                     "ncNodeId"
#define JSON_REF_DEVICE_MOCA_NO_OF_CONNECTED_NODES          "numConnectedNodes"

#define JSON_REF_DEVICE_MOCA_LINK_UP                        "LINK_UP"
#define JSON_REF_DEVICE_MOCA_LINK_DOWN                      "LINK_DOWN"
#define JSON_REF_DEVICE_MOCA_LINK_SEARCHING                 "LINK_SEARCHING"
#define JSON_REF_DEVICE_MOCA_LINK_CLOSING                   "LINK_CLOSING"
#define JSON_REF_DEVICE_MOCA_LINK_IDLE                      "LINK_IDLE"
#define JSON_REF_DEVICE_MOCA_LINK_RESETTING                 "LINK_RESETTING"
#define JSON_REF_DEVICE_MOCA_LINK_SLEEP                     "LINK_SLEEP"
#define JSON_REF_DEVICE_MOCA_LINK_STANDBY                   "LINK_STANDBY"

#define JSON_REF_DEVICE_MOCA_VERSION_1_0                    "1_0"
#define JSON_REF_DEVICE_MOCA_VERSION_1_1                    "1_1"
#define JSON_REF_DEVICE_MOCA_VERSION_2_0                    "2_0"

#define JSON_REF_DEVICE_MOCA_NC_STATUS_YES                  "Yes"
#define JSON_REF_DEVICE_MOCA_NC_STATUS_NO                   "No"

#define JSON_REF_DEVICE_MOCA_PRIVACY_ENABLED_ENABLE         "enabled"
#define JSON_REF_DEVICE_MOCA_PRIVACY_ENABLED_DISABLE        "disabled"

#define JSON_REF_DEVICE_TRANSCODE_PROFILES                  "transcodeProfiles"
#define JSON_REF_DEVICE_TRANSCODE_VIDEO_FORMAT              "videoFormat"
#define JSON_REF_DEVICE_TRANSCODE_VIDEO_ENCODE_PROFILE      "videoEncodingProfile"
#define JSON_REF_DEVICE_TRANSCODE_VIDEO_ENCODE_LEVEL        "videoEncodingProfileLevel"
#define JSON_REF_DEVICE_TRANSCODE_AUDIO_FORMAT              "audioFormat"
#define JSON_REF_DEVICE_TRANSCODE_AUDIO_ENCODE_PROFILE      "audioEncodingProfile"
#define JSON_REF_DEVICE_TRANSCODE_AUDIO_ENCODE_LEVEL        "audioEncodingProfileLevel"
#define JSON_REF_DEVICE_TRANSCODE_RESOLUTION                "videoResolution"
#define JSON_REF_DEVICE_TRANSCODE_FRAME_RATE                "frameRate"
#define JSON_REF_DEVICE_TRANSCODE_ASPECT_RATIO              "videoAspectRatio"
#define JSON_REF_DEVICE_TRANSCODE_BIT_RATE                  "bitRate"

#define JSON_REF_DEVICE_PLAYOUT_INSTANCE                    "playoutInstance"
#define JSON_REF_DEVICE_INSTANCE                            "instance"

#define JSON_REF_DEVICE_ITEM_KIND                           "kind"
#define JSON_REF_DEVICE_ITEM_LABEL                          "label"
#define JSON_REF_DEVICE_ITEM_LANGUAGE                       "language"
#define JSON_REF_DEVICE_ITEM_ENABLED                        "enabled"
#define JSON_REF_DEVICE_ITEM_MODE                           "mode"
#define JSON_REF_DEVICE_ITEM_TYPE                           "itemType"

#define JSON_REF_DEVICE_AUDIO_MAIN                          "main"
#define JSON_REF_DEVICE_AUDIO_ALTERNATIVE                   "alternative"

#define JSON_REF_DEVICE_AUDIO_TRACKS                        "audioTracks"
#define JSON_REF_DEVICE_AUDIO_TYPE                          "audioType"

#define JSON_REF_DEVICE_AUDIO_AAC                           "aac"
#define JSON_REF_DEVICE_AUDIO_HE_AAC                        "he-aac"
#define JSON_REF_DEVICE_AUDIO_DOLBY                         "dolby"
#define JSON_REF_DEVICE_AUDIO_DOLBY_PLUS                    "dolby-plus"
#define JSON_REF_DEVICE_AUDIO_MPEG                          "mpeg"

#define JSON_REF_DEVICE_SUBTITLE_TRACKS                     "textTracks"

#define JSON_REF_DEVICE_TEXT_SUBTITLES                      "subtitles"
#define JSON_REF_DEVICE_TEXT_CAPTIONS                       "captions"
#define JSON_REF_DEVICE_TEXT_DESCRIPTIONS                   "descriptions"
#define JSON_REF_DEVICE_TEXT_CHAPTERS                       "chapters"
#define JSON_REF_DEVICE_TEXT_METADATA                       "metadata"

#define JSON_REF_DEVICE_SUBTITLE_SHOWING                    "SHOWING"
#define JSON_REF_DEVICE_SUBTITLE_HIDDEN                     "HIDDEN"
#define JSON_REF_DEVICE_SUBTITLE_DISABLED                   "DISABLED"

#define JSON_REF_DEVICE_SUBTITLE_READINESS_STATE            "readinessState"

#define JSON_REF_DEVICE_SUBTITLE_LOADED                     "LOADED"
#define JSON_REF_DEVICE_SUBTITLE_NOT_LOADED                 "NOT LOADED"

#define JSON_REF_DEVICE_SETTINGS_LNB_MODE                   "activeLNBMode"
#define JSON_REF_DEVICE_SETTINGS_LNB_ID                     "id"
#define JSON_REF_DEVICE_SETTINGS_LNB_TYPE                   "lnbType"
#define JSON_REF_DEVICE_SETTINGS_LNB_POLARISATION_MODE      "polarisationMode"
#define JSON_REF_DEVICE_SETTINGS_LNB_LOW_FREQ               "loFrequency"
#define JSON_REF_DEVICE_SETTINGS_LNB_HIGH_FREQ              "hiFrequency"
#define JSON_REF_DEVICE_SETTINGS_LNB_SWITCH_POINT           "switchPoint"
#define JSON_REF_DEVICE_SETTINGS_LNB_INVERT                 "invertModulation"
#define JSON_REF_DEVICE_SETTINGS_LNB_ORBITAL_POS            "orbitalPosition"
#define JSON_REF_DEVICE_SETTINGS_LNB_WE_FLAG                "westEastFlag"
#define JSON_REF_DEVICE_SETTINGS_LNB_DISEQC_PORT            "diSEqCPort"
#define JSON_REF_DEVICE_SETTINGS_LNB_SATCR_NO               "satCRNumber"
#define JSON_REF_DEVICE_SETTINGS_LNB_22KHZ_TONE             "enable22KhzTone"
#define JSON_REF_DEVICE_SETTINGS_LNB_NETWORK_ID             "networkId"

#define JSON_REF_DEVICE_SETTINGS_TUNER_ID                   "id"
#define JSON_REF_DEVICE_SETTINGS_TUNER_TYPE                 "tunerType"
#define JSON_REF_DEVICE_SETTINGS_TUNER_LOCK_STATUS          "lockStatus"
#define JSON_REF_DEVICE_SETTINGS_TUNER_BIT_ERROR_RATE       "bitErrorRate"
#define JSON_REF_DEVICE_SETTINGS_TUNER_SIGNAL_STRENGTH      "signalStrength"
#define JSON_REF_DEVICE_SETTINGS_TUNER_SIGNAL_QUALITY       "signalQuality"
#define JSON_REF_DEVICE_FRONTPANEL_DISPLAY_TYPE             "type"
#define JSON_REF_DEVICE_FRONTPANEL_DISPLAY_MODE             "displayType"
#define JSON_REF_DEVICE_FRONTPANEL_DISPLAY_COUNT            "count"
#define JSON_REF_DEVICE_FRONTPANEL_DISPLAY_ALIGNMENT        "alignment"
#define JSON_REF_DEVICE_FRONTPANEL_DISPLAY_TIME_FORMAT      "timeFormat"
#define JSON_REF_DEVICE_FRONTPANEL_DISPLAY_TEXT             "text"
#define JSON_REF_DEVICE_FRONTPANEL_DISPLAY_TIMEOUT          "timeout"
#define JSON_REF_DEVICES_SETTINGS_BLUETOOTH_OPERATING_STATUS         "bluetoothOperatingStatus"
#define JSON_REF_DEVICES_SETTINGS_DHCP_SERVER_STATUS        "status"

#define JSON_REF_DEVICES_SETTINGS_HOME_SCREEN_TIMEOUT       "hubDisplayTimeout"
#define JSON_REF_DEVICES_SETTINGS_REMINDER_ALERT_TIME                "alertTime"
#define JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE                 "autoTuneType"
#define JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_REMIND_STR      "remind"
#define JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_AUTO_STR        "autoTune"
#define JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_WAKEUP_STR      "wakeUp"
#define JSON_REF_DEVICES_SETTINGS_PROVISION_START_APP_NAME           "appName"

#define LNB_MODE_UNIVERSAL_STR                              "lnb"
#define LNB_MODE_SATCR_DEVICE_1_STR                         "satcrDevice1"
#define LNB_MODE_SATCR_DEVICE_2_STR                         "satcrDevice2"
#define LNB_MODE_DISEQC_STR                                 "diseqc"
#define LNB_MODE_SUPER_LNB_DEVICE_STR                       "dcssLnb"
#define LNB_MODE_SUPER_SATCR_DEVICE_STR                     "superSatcr"
#define LNB_MODE_NODE_STR                                   "none"

#define RF_CONNECTOR_ID                                     "rfConnectorId"
#define RF_CONNECTION_TYPES                                 "rfConnectionTypes"
#define RF_CONNECTION_SATELLITE_NAME                        "satelliteName"
#define RF_CONNECTION_HOME_SATELLITE                        "homeSatellite"
#define RF_CONNECTED_LNB_TYPE                               "lnbType"
#define RF_LNB_TYPE_UNIVERSAL_STR                           "universal"
#define RF_LNB_TYPE_SATCR_DEVICE_1_STR                      "satcrDevice1"
#define RF_LNB_TYPE_SATCR_DEVICE_2_STR                      "satcrDevice2"
#define RF_LNB_TYPE_DISEQC_STR                              "diseqc"
#define RF_LNB_TYPE_SUPER_LNB_DEVICE_STR                    "dcssLnb"
#define RF_LNB_TYPE_SUPER_SATCR_DEVICE_STR                  "superSatcr"
#define RF_LNB_TYPE_NOT_CONNECTED_STR                       "none"

#define LNB_TYPE_UNIVERSAL_STR                              "universal"
#define LNB_TYPE_NORTH_STR                                  "north"
#define LNB_TYPE_SOUTH_STR                                  "south"
#define LNB_TYPE_VH_STR                                     "vh"
#define LNB_TYPE_C_BAND_STR                                 "cband"

#define POLARISATION_VOLTAGE_STR                            "voltage"
#define POLARISATION_PULSE_STR                              "pulse"
#define POLARISATION_CURRENT_STR                            "current"
#define NO_POLARISATION_CONTROL_STR                         "none"

#define LNB_WEST_DIRECTION_STR                              "west"
#define LNB_EAST_DIRECTION_STR                              "east"

#define DISEQC_MODE_A_STR                                   "DiSEqC A"
#define DISEQC_MODE_B_STR                                   "DiSEqC B"
#define DISEQC_MODE_C_STR                                   "DiSEqC C"
#define DISEQC_MODE_D_STR                                   "DiSEqC D"
#define DISEQC_MODE_NONE_STR                                "none"

#define LNB_22KHZ_TONE_ON_STR                               "on"
#define LNB_22KHZ_TONE_OFF_STR                              "off"
#define LNB_22KHZ_TONE_INVALID_STR                          "invalid"

#define TUNER_TYPE_SATELLITE_STR                            "satellite"
#define TUNER_TYPE_CABLE_STR                                "cable"
#define TUNER_TYPE_IP_STR                                   "ip"
#define TUNER_TYPE_TERRESTRIAL_STR                          "terrestrial"
#define TUNER_TYPE_NWF_STR                                  "network"
#define TUNER_TYPE_NONE_STR                                 "none"

#define TUNER_LOCKED_STR                                    "locked"
#define TUNER_NOT_LOCKED_STR                                "not locked"
#define TUNER_SERVICE_UNAVAILABLE_STR                       "service unavailable"
#define TUNER_SERVICE_RUNNING_STR                           "service running"
#define TUNER_NOT_CONFIGURED_STR                            "not configured"
#define TUNER_TS_ID_MISMATCH_STR                            "ts id mismatch"
#define TUNER_TUNING_ALT_FREQ_STR                           "tuning alt freq"
#define TUNER_DELIVERY_NOT_FOUND_IN_NIT_STR                 "delivery not found in nit"
#define TUNER_PMT_PID_UNAVAILABLE_STR                       "pmt pid unavailable"
#define TUNER_NON_EXISTENT_STR                              "non existent"

#define LNB_TYPE_STRING_MAX_LEN                             12
#define POLARISATION_STRING_MAX_LEN                         10
#define WEST_EAST_STRING_MAX_LEN                            10
#define DISEQC_STRING_MAX_LEN                               10
#define POLARISATION_TYPE_STRING_MAX_LEN                    12
#define FEC_INNER_RATE_STRING_MAX_LEN                       16

#define JSON_REF_DEVICE_VIDEO_RESOLUTION_1080P              "1080p"
#define JSON_REF_DEVICE_VIDEO_RESOLUTION_1080I              "1080i"
#define JSON_REF_DEVICE_VIDEO_RESOLUTION_720P               "720p"
#define JSON_REF_DEVICE_VIDEO_RESOLUTION_576P               "576p"
#define JSON_REF_DEVICE_VIDEO_RESOLUTION_576I               "576i"
#define JSON_REF_DEVICE_VIDEO_RESOLUTION_480P               "480p"
#define JSON_REF_DEVICE_VIDEO_RESOLUTION_AUTO               "auto"
#define JSON_REF_DEVICE_VIDEO_RESOLUTION_TV_PREFERRED       "tv_preferred"
#define JSON_REF_DEVICE_VIDEO_RESOLUTION_640X480P           "640x480p"
#define JSON_REF_DEVICE_VIDEO_RESOLUTION_480I               "480i"
#define JSON_REF_DEVICE_VIDEO_RESOLUTION_720X480P           "720x480p"
#define JSON_REF_DEVICE_VIDEO_RESOLUTION_2160P              "2160p"

#define JSON_REF_DEVICE_VIDEO_OUTPUT_HDMI                   "hdmi"
#define JSON_REF_DEVICE_VIDEO_OUTPUT_COMPOSITE              "composite"
#define JSON_REF_DEVICE_VIDEO_OUTPUT_AUTO                   "auto"

#define JSON_REF_DEVICE_VIDEO_ASPECT_RATIO_16X9             "16x9"
#define JSON_REF_DEVICE_VIDEO_ASPECT_RATIO_4X3              "4x3"
#define JSON_REF_DEVICE_VIDEO_ASPECT_RATIO_ALL              "ALL_RATIOS"

#define JSON_REF_DEVICE_VIDEO_REFRESH_RATE_TV_PREFERRED     "tv_preferred"
#define JSON_REF_DEVICE_VIDEO_REFRESH_RATE_AUTO             "auto"
#define JSON_REF_DEVICE_VIDEO_REFRESH_RATE_23_976HZ         "23.976hz"
#define JSON_REF_DEVICE_VIDEO_REFRESH_RATE_24HZ             "24hz"
#define JSON_REF_DEVICE_VIDEO_REFRESH_RATE_25HZ             "25hz"
#define JSON_REF_DEVICE_VIDEO_REFRESH_RATE_29_97HZ          "29.97hz"
#define JSON_REF_DEVICE_VIDEO_REFRESH_RATE_30HZ             "30hz"
#define JSON_REF_DEVICE_VIDEO_REFRESH_RATE_50HZ             "50hz"
#define JSON_REF_DEVICE_VIDEO_REFRESH_RATE_59_9HZ           "59.94hz"
#define JSON_REF_DEVICE_VIDEO_REFRESH_RATE_60HZ             "60hz"


#define JSON_REF_DEVICE_VIDEO_TV_FORMAT_PAN_SCAN                  "pan_scan"
#define JSON_REF_DEVICE_VIDEO_TV_FORMAT_LETTER_BOX                "letter_box"
#define JSON_REF_DEVICE_VIDEO_TV_FORMAT_PILLAR_BOX                "pillar_box"
#define JSON_REF_DEVICE_VIDEO_TV_FORMAT_FULL_SCREEN               "full_screen"
#define JSON_REF_DEVICE_VIDEO_TV_FORMAT_CUT_TOP_AND_BOTTOM        "cut_top_and_bottom"
#define JSON_REF_DEVICE_VIDEO_TV_FORMAT_CNTR_CUT_6_25_PER         "center_cut_6_25"
#define JSON_REF_DEVICE_VIDEO_TV_FORMAT_CNTR_CUT_3_125_PER        "center_cut_3_125"
#define JSON_REF_DEVICE_VIDEO_TV_FORMAT_CNTR_CUT_14_9_BLK_BARS    "center_cut_14_9"

#define JSON_REF_DEVICE_START_GUARD_TIME                          "startGuardTime"
#define JSON_REF_DEVICE_END_GUARD_TIME                            "endGuardTime"

#define JSON_REF_DEVICE_IS_LOCAL_PVR_ENABLED                      "localPVREnableStatus"

#define JSON_REF_DEVICE_STANDBY_MODE                              "enableAutoStandby"
#define JSON_REF_DEVICE_STANDBY_START_TIME                        "autoStandbyStartTime"
#define JSON_REF_DEVICE_STANDBY_END_TIME                          "autoStandbyEndTime"
#define JSON_REF_DEVICE_STANDBY_INACTIVE_PERIOD                   "autoStandbyInactivePeriod"
#define JSON_REF_DEVICE_STANDBY_WARNING_PERIOD                    "autoStandbyWarningPeriod"

#define JSON_REF_DEVICE_NETWORK_ID                           "id"
#define JSON_REF_DEVICE_NETWORK_NAME                         "name"
#define JSON_REF_DEVICE_ENTRY_POINT_ID                       "id"
#define JSON_REF_DEVICE_TS_TYPE                              "transportStreamType"
#define JSON_REF_DEVICE_ENTRY_POINT_NAME                     "broadcastEntryPointName"
#define JSON_REF_DEVICE_ENTRY_POINT_FLAGS                    "broadcastEntryPointFlag"
#define JSON_REF_DEVICE_ENTRY_POINT_IS_READ_ONLY             "readOnlyEntryPoint"
#define JSON_REF_DEVICE_ENTRY_POINT_IS_DEFAULT               "defaultEntryPoint"
#define JSON_REF_DEVICE_TS                                   "tsDeliveryParameters"
#define JSON_REF_DEVICE_MOD_TYPE                             "modulationType"
#define JSON_REF_DEVICE_MOD_SYSTEM                           "modulationSystem"
#define JSON_REF_DEVICE_FREQ                                 "frequency"
#define JSON_REF_DEVICE_SYMBOL_RATE                          "symbolRate"
#define JSON_REF_DEVICE_POLARISATION                         "polarisation"
#define JSON_REF_DEVICE_WEST_EAST_FLAG                       "westEastFlag"
#define JSON_REF_DEVICE_ORBITAL_POS                          "orbitalPosition"
#define JSON_REF_DEVICE_ROLL_OF_FACTOR                       "rollOfFactor"
#define JSON_REF_DEVICE_FEC_INNER_RATE                       "fecInner"
#define JSON_REF_DEVICE_SETTINGS_COUNT                       "count"
#define JSON_REF_DEVICE_SETTINGS_TOTAL_COUNT                 "total"
#define JSON_REF_DEVICE_NETWORK_CONNECTION_STATE             "connectionState"
#define JSON_REF_DEVICE_NETWORK_CONNECTED                    "connected"
#define JSON_REF_DEVICE_NETWORK_DISCONNECTED                 "disconnected"
#define JSON_REF_DEVICE_ACQUIRING_IP                         "acquiringIp"

#define JSON_REF_DEVICE_IP_DELIVERY_PARAM_STR                "ipDeliveryParameters"
#define JSON_REF_DEVICE_PORT_STR                             "port"
#define JSON_REF_DEVICE_STREAM_TYPE_STR                      "streamType"
#define JSON_REF_DEVICE_ADDRESS_TYPE_STR                     "addressType"
#define JSON_REF_DEVICE_HOST_NAME_STR                        "hostName"
#define JSON_REF_DEVICE_IP_ADDRESS_TYPE_STR                  "ipAddress"
#define JSON_REF_DEVICE_BROADCAST_NETWORK_EDITABLE_TS        "broadcastNetworkTsDeliveryParameters"
#define WIFI_AP_ID_STR_MAX                                    (32)
#define WIFI_CONNECTION_TYPE_MANUAL_STR                       "manual"
#define WIFI_CONNECTION_TYPE_NETWORK_STR                      "network"
#define WIFI_CONNECTION_TYPE_WPS_PIN_BASED_STR                "wps-pin"
#define WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON_STR              "wps-pushbutton"
#define WIFI_ENCRYPTION_NONE_STR                              "none"
#define WIFI_ENCRYPTION_WEP64_STR                             "WEP64"
#define WIFI_ENCRYPTION_WEP128_STR                            "WEP128"
#define WIFI_ENCRYPTION_WPA_STR                               "WPA"
#define WIFI_ENCRYPTION_WPA2_STR                              "WPA2"
#define WIFI_ENCRYPTION_WPA2_MIXED_STR                        "WPA/WPA2"
#define WIFI_NOTIFICATION_TYPE_STR                            "notificationType"
#define WIFI_NOTIFICATION_PAYLOAD_STR                         "payload"

#ifdef FEATURE_WIFI_AP_SUPPORT
#define WIFI_FREQ_BAND_5GHZ                                   "5"
#define WIFI_FREQ_BAND_2_4GHZ                                 "2.4"
#endif

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#define JSON_REF_DHCP_STATE_ON                                  "on"
#define JSON_REF_DHCP_STATE_OFF                                 "off"
#define JSON_REF_DHCP_STATE_UNDEF                               "none"
#endif
#define JSON_REF_DEVICE_WIFI_AP_ID                           "id"
#define JSON_REF_DEVICE_WIFI_CONNECTION_TYPE                 "connectionType"
#define JSON_REF_DEVICE_WIFI_ENCRYPTION_TYPE                 "encryptionType"
#define JSON_REF_DEVICE_WIFI_SSID                            "ssid"
#define JSON_REF_DEVICE_WIFI_PIN                             "pin"
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
#define JSON_REF_DEVICE_WIFI_AUTO_CONNECT                    "isAutoConnect"
#define WIFI_RF_BAND_2_4GHZ_STR                               "2.4Ghz"
#define WIFI_RF_BAND_5GHZ_STR                                 "5Ghz"
#define JSONR_REF_DEVICE_WIFI_NETWORK_BAND                    "networkBand"
#endif

#define JSON_REF_DEVICE_BMAIL_ID                             "id"
#define JSON_REF_DEVICE_BMAIL_DESTINATIONS                   "destinations"
#define JSON_REF_DEVICE_BMAIL_HEADER                         "bmailHeader"
#define JSON_REF_DEVICE_BMAIL_BODY                           "bmailBody"
#define JSON_REF_DEVICE_BMAIL_IS_READ                        "isRead"
#define JSON_REF_DEVICE_BMAIL_IS_DELETABLE                   "isDeletable"
#define JSON_REF_DEVICE_BMAIL_IS_URGENT                      "isUrgent"
#define JSON_REF_DEVICE_BMAIL_IS_UNICODE                     "isUnicode"
#define JSON_REF_DEVICE_BMAIL_MESSAGE_PROP                   "bmailMessageProperties"

#define JSON_REF_DEVICE_WIFI_INTERFACE                       "wifiInterface"
#define JSON_REF_DEVICE_WIFI_INTERFACE_ENABLED               "enabled"
#define JSON_REF_DEVICE_WIFI_INTERFACE_DISABLED              "disabled"
#define JSON_REF_DEVICE_WIFI_OPERATION_TYPE                  "operationType"
#define JSON_REF_DEVICE_WIFI_OPERATION_TYPE_SCAN             "scan"
#define JSON_REF_DEVICE_WIFI_OPERATION_TYPE_JOIN             "join"
#define JSON_REF_DEVICE_WIFI_OPERATION_TYPE_PIN              "WPS-PIN"
#define JSON_REF_DEVICE_WIFI_OPERATION_TYPE_PUSH             "WPS-PUSH"
#define JSON_REF_DEVICE_WIFI_STOP_SCAN                       "stopScan"
#define JSON_REF_DEVICE_WIFI_STOP_JOIN                       "stopJoin"
#define JSON_REF_DEVICE_WIFI_CANCEL_WPS_REGISTRATION         "cancelWPSRegistration"
#define JSON_REF_DEVICE_ROAMING_ENABLED                      "enabled"
#define JSON_REF_DEVICE_MESH_ROAMING_STATUS                  "isRoamingEnabled"


#define JSON_REF_DEVICE_WIFI_AP_ID                           "id"
#define JSON_REF_DEVICE_WIFI_AP_SSID                         "ssid"
#define JSON_REF_DEVICE_WIFI_AP_SIGNAL_STRENGTH              "signalStrength"
#define JSON_REF_DEVICE_WIFI_AP_ENCRYPTION_TYPE              "encryptionType"
#define JSON_REF_DEVICE_WIFI_AP_STANDARD                     "wifiStandard"
#define JSON_REF_DEVICE_WIFI_AP_PASSWORD_PROTECTED           "passwordProtected"
#define JSON_REF_DEVICE_WIFI_AP_IS_PERSISTED                 "isPersisted"
#define JSON_REF_DEVICE_WIFI_AP_IS_ACTIVE                    "isActive"
#define JSON_REF_DEVICE_WIFI_AP_INCLUDE_WIFI_INFO_TRUE       "true"
#define JSON_REF_DEVICE_WIFI_AP_INCLUDE_WIFI_INFO_FALSE      "false"

#ifdef FEATURE_WIFI_AP_SUPPORT
#define JSON_REF_DEVICE_WIFI_GW_ACCESSPOINT_SSID                     "networkName"
#define JSON_REF_DEVICE_WIFI_GW_ACCESSPOINT_KEY                      "password"
#define JSON_REF_DEVICE_WIFI_GW_ACCESSPOINT_FREQ_BAND                "frequencyBand"
#define JSON_REF_DEVICE_WIFI_GW_ACCESSPOINT_CHANNEL                  "channel"
#define JSON_REF_DEVICE_WIFI_GW_ACCESSPOINT_OPERATING_STATUS         "operatingStatus"
#endif

#define VWSS_SP_REF_WIFI_STANDARD_802_11_A  "802.11a"
#define VWSS_SP_REF_WIFI_STANDARD_802_11_B  "802.11b"
#define VWSS_SP_REF_WIFI_STANDARD_802_11_G  "802.11g"
#define VWSS_SP_REF_WIFI_STANDARD_802_11_N  "802.11n"

/* Software download status */
#define VWSS_SP_REF_SW_DWNLD_STATUS_IDLE      "download_idle"
#define VWSS_SP_REF_SW_DWNLD_STATUS_RUNNING   "download_running"
#define VWSS_SP_REF_SW_DWNLD_STATUS_ABORTED   "download_aborted"
#define VWSS_SP_REF_SW_DWNLD_STATUS_WAIT_USER "download_wait_user"

/* Smard Card status */
#define VWSS_SP_REF_CARD_STATUS_REMOVED         "Removed"
#define VWSS_SP_REF_CARD_STATUS_READY           "Ready"
#define VWSS_SP_REF_CARD_STATUS_FAILURE         "Failure"
#define VWSS_SP_REF_CARD_STATUS_INVALID         "Invalid"
#define VWSS_SP_REF_CARD_STATUS_CLOSED          "Closed"
#define VWSS_SP_REF_CARD_STATUS_IN_TRANSITION   "In-transition"
#define VWSS_SP_REF_CARD_STATUS_INSERTED        "Inserted"

#define JSON_REF_NETWORK_INTERFACE_NAME          "interfaceName"
#define JSON_REF_NETWORK_INTERFACE_TYPE          "interfaceType"
#define JSON_REF_NETWORK_DHCP_ENABLED            "dhcpEnabled"
#define JSON_REF_NETWORK_IP_SUBNET_MASK          "subnetMask"
#define JSON_REF_NETWORK_IP_DEFAULT_GATEWAY      "defaultGateway"
#define JSON_REF_NETWORK_IP_DNS_SERVER           "dnsServer"
#define JSON_REF_NETWORK_IP_DHCP_SERVER          "dhcpServer"
#define JSON_REF_NETWORK_MAC_ADDRESS             "macAddress"
#define JSON_REF_IPV4_STRING                     "IPv4"
#define JSON_REF_IPV6_STRING                     "IPv6"
#define JSON_REF_NETWORK_INTERFACE_ETHERNET      "eth0"
#define JSON_REF_NETWORK_INTERFACE_ETHERNET_1    "eth1"
#define JSON_REF_NETWORK_INTERFACE_ETHERNET_2    "gphy"
#define JSON_REF_NETWORK_INTERFACE_WIFI          "wlan0"
#define JSON_REF_NETWORK_INTERFACE_WIFI_1        "wlan1"
#define JSON_REF_DEVICE_STATUS_WIFI_INTERFACE    "wifiInterface"
#define JSON_REF_DEVICE_STATUS_ETH_INTERFACE     "ethernetInterface"
#define JSON_REF_NETWORK_INTERNET_STATUS         "internetConnectionState"
#define JSON_REF_NETWORK_INTERFACE_TYPE_WIFI     "wifi"

#ifdef FEATURE_BLUETOOTH
/* bluetooth status*/
#define JSON_REF_DEVICE_BLUETOOTH_PAIRED                  "paired"
#define JSON_REF_DEVICE_BLUETOOTH_ADDRESS                  "address"
#define JSON_REF_DEVICE_BLUETOOTH_FRIENDLY_NAME           "friendlyName"
#define JSON_REF_DEVICE_BLUETOOTH_ICON_NAME               "iconName"
#define JSON_REF_DEVICE_BLUETOOTH_NAME                     "name"
#define JSON_REF_DEVICE_BLUETOOTH_SCAN_ID                  "scanId"
#define JSON_REF_DEVICE_BLUETOOTH_DEVICES                  "bluetoothDevices"
#define JSON_REF_DEVICE_BLUETOOTH_APPEARANCE               "appearance"
#define JSON_REF_DEVICE_BLUETOOTH_NUM_OF_DEVICES_FOUND     "numberOfDevicesFound"
#define JSON_REF_DEVICE_BLUETOOTH_STATUS                   "status"
#define JSON_REF_DEVICE_BLUETOOTH_GET_DEVICE_LIST          "getDeviceList"
#define JSON_REF_DEVICE_BLUETOOTH_REMOVE                   "remove"
#define JSON_REF_DEVICE_BLUETOOTH_BATTERY                  "batteryPercentage"


#define FORM_BLUETOOTH_CONNECT_URL(href, device_id, str, device_address) sprintf((char *)href, "/devices/%s/settings/network/bluetooth/%s/%s",\
                                                                            (const char*)device_id,(const char*)str, (const char*)device_address)
#define FORM_BLUETOOTH_DEVICES_URL(self_ref, device_id) sprintf((char *)self_ref, "/devices/%s/settings/network/bluetooth/devices", (const char*)device_id)
#define FORM_BLUETOOTH_SCAN_URL(self_ref, device_id,scan_id) sprintf((char *)self_ref, "/devices/%s/settings/network/bluetooth/scan/%s", (const char*)device_id,(const char*)scan_id)
#define FORM_BLUETOOTH_REMOVE_DEVICE_URL(remove_url, device_id, device_address) sprintf((char *)remove_url, "/devices/%s/settings/network/bluetooth/connect/%s?forgetDevice=true", \
                                                                            (const char*)device_id,(const char*)device_address)
#endif

#define FORM_COMMA_SEPERATED_WIFI_STANDARDS(wifi_standards, value)   {\
                                    if (0 == strnlen_s((char*) wifi_standards, VWS_TEMP_STRING_LENGTH_256B))\
                                     {\
                                    strcpy_s((char*) wifi_standards, VWS_TEMP_STRING_LENGTH_256B, (char*)value);\
                                     }\
                                    else\
                                    {\
                                    strncat_s((char*) wifi_standards, VWS_TEMP_STRING_LENGTH_256B, ",", sizeof(","));\
                                    strncat_s((char*) wifi_standards, VWS_TEMP_STRING_LENGTH_256B, (char*) value, sizeof(value));\
                                    }\
                                    }

/*TO-DO Need to get the default network info for below delivery type from cfg*/
#define VWSS_SP_REF_DEVICES_CABLE_DEFAULT_NW_NAME            "NETWORK_CABLE_0"
#define VWSS_SP_REF_DEVICES_IP_DEFAULT_NW_NAME               "NETWORK_IP_0"
#define VWSS_SP_REF_DEVICES_TERRESTRIAL_NW_NAME              "NETWORK_TERRESTRIAL_0"
#define VWSS_SP_REF_DEVICES_NWF_DEFAULT_NW_NAME              "NETWORK_NWF_0"

#define VWSS_SP_REF_DEVICES_CABLE_DEFAULT_NW_ID              1
#define VWSS_SP_REF_DEVICES_IP_DEFAULT_NW_ID                 1
#define VWSS_SP_REF_DEVICES_TERRESTRIAL_NW_ID                1
#define VWSS_SP_REF_DEVICES_NWF_DEFAULT_NW_ID                1

#define VWSS_SP_REF_DEVICES_CABLE_DEFAULT_NW_COUNT           1
#define VWSS_SP_REF_DEVICES_IP_DEFAULT_NW_COUNT              1
#define VWSS_SP_REF_DEVICES_TERRESTRIAL_NW_COUNT             1
#define VWSS_SP_REF_DEVICES_NWF_DEFAULT_NW_COUNT             1

#define VWSS_SP_REF_DEVICES_NW_ROLLOFF_FACTOR_35             "roll_of_0_35"
#define VWSS_SP_REF_DEVICES_NW_ROLLOFF_FACTOR_25             "roll_of_0_25"
#define VWSS_SP_REF_DEVICES_NW_ROLLOFF_FACTOR_20             "roll_of_0_20"
#define VWSS_SP_REF_DEVICES_NW_ROLLOFF_FACTOR_AUTO           "roll_of_auto"


#define VWSS_SP_REF_DEVICES_NW_MODULATION_SYSTEM_DVBS        "dvb_s"
#define VWSS_SP_REF_DEVICES_NW_MODULATION_SYSTEM_DVBS2       "dvb_s2"

#define VWSS_SP_REF_DEVICES_NW_MODULATION_TYPE_AUTO           "auto"
#define VWSS_SP_REF_DEVICES_NW_MODULATION_TYPE_QPSK           "qpsk"
#define VWSS_SP_REF_DEVICES_NW_MODULATION_TYPE_8PSK           "8psk"
#define VWSS_SP_REF_DEVICES_NW_MODULATION_TYPE_16QAM          "16qam"

#define ROLLOFF_FACTOR_STRING_SIZE                             14
#define MODULATION_TYPE_STRING_SIZE                            8
#define MODULATION_SYSTEM_STRING_SIZE                          8

#define POLARISATION_VERTICAL_STR                             "vertical"
#define POLARISATION_HORIZONTAL_STR                           "horizontal"
#define POLARISATION_LHCP_STR                                 "circular_left"
#define POLARISATION_RHCP_STR                                 "circular_right"

#define FEC_1_2_STR                                           "fec_inner_1_2"
#define FEC_2_3_STR                                           "fec_inner_2_3"
#define FEC_3_4_STR                                           "fec_inner_3_4"
#define FEC_5_6_STR                                           "fec_inner_5_6"
#define FEC_7_8_STR                                           "fec_inner_7_8"
#define FEC_1_3_STR                                           "fec_inner_1_3"
#define FEC_1_4_STR                                           "fec_inner_1_4"
#define FEC_2_4_STR                                           "fec_inner_2_4"
#define FEC_2_5_STR                                           "fec_inner_2_5"
#define FEC_3_5_STR                                           "fec_inner_3_5"
#define FEC_4_5_STR                                           "fec_inner_4_5"
#define FEC_8_9_STR                                           "fec_inner_8_9"
#define FEC_9_10_STR                                          "fec_inner_9_10"
#define FEC_AUTO_STR                                          "fec_inner_auto"
#define FEC_NONE_STR                                          "fec_inner_none"

#define TRANSPORT_STREAM_TYPE_NONE_STR                        "none"
#define TRANSPORT_STREAM_TYPE_SAT_DVB_S_STR                   "satellite_dvb_s"
#define TRANSPORT_STREAM_TYPE_SAT_DVB_S2_STR                  "satellite_dvb_s2"
#define TRANSPORT_STREAM_TYPE_CAB_ANNEX_A_STR                 "cable_annex_a"
#define TRANSPORT_STREAM_TYPE_CAB_ANNEX_B_STR                 "cable_annex_b"
#define TRANSPORT_STREAM_TYPE_CAB_ANNEX_C_STR                 "cable_annex_c"
#define TRANSPORT_STREAM_TYPE_CAB_ANNEX_D_STR                 "cable_annex_d"
#define TRANSPORT_STREAM_TYPE_CAB_ANALOG_STR                  "cable_analog"
#define TRANSPORT_STREAM_TYPE_CAB_DVB_C2_STR                  "cable_dvb_c2"
#define TRANSPORT_STREAM_TYPE_TER_DVB_T_STR                   "terrestrial_dvb_t"
#define TRANSPORT_STREAM_TYPE_TER_ANALOG_STR                  "terrestrial_analog"
#define TRANSPORT_STREAM_TYPE_TER_DVB_T2_STR                  "terrestrial_dvb_t2"
#define TRANSPORT_STREAM_TYPE_TER_ISDB_T_STR                  "terrestrial_isdb_t"
#define TRANSPORT_STREAM_TYPE_TER_ATSC_STR                    "terrestrial_atsc"
#define TRANSPORT_STREAM_TYPE_IP_STR                          "ip"

#define FRONTEND_TYPE_SATELLITE_STR                            "satellite"
#define FRONTEND_TYPE_CABLE_STR                                "cable"
#define FRONTEND_TYPE_IP_STR                                   "ip"
#define FRONTEND_TYPE_TERRESTRIAL_STR                          "terrestrial"
#define FRONTEND_TYPE_NWF_STR                                  "network"
#define FRONTEND_TYPE_OTT_STR                                  "ott"
#define FRONTEND_TYPE_INVALID_STR                              "invalid"

#define SATELLITE_DELIVERY_TAG_NAME                           "satellite"
#define CABLE_DELIVERY_TAG_NAME                               "cable"

#define DVB_SYSTEM_DVB_S_STR                                  "dvb_s"
#define DVB_SYSTEM_DVB_S2_STR                                 "dvb_s2"

#define JSON_REF_DEVICE_SETTINGS_USERBAND_ID                  "id"
#define JSON_REF_DEVICE_SETTINGS_USERBAND_FREQ                "frequency"
#define JSON_REF_DEVICE_SETTINGS_USERBAND_TUNER               "tunerId"

#define VWSS_SP_REF_DEVICES_SETTINGS_PVR_MODE                 "PVR"
#define VWSS_SP_REF_DEVICES_SETTINGS_LIVE_MODE                "Live"
#define VWSS_SP_REF_DEVICES_SETTINGS_ENABLE_PVR                TRUE
#define VWSS_SP_REF_DEVICES_SETTINGS_DISABLE_PVR               FALSE
#define VWSS_SP_REF_DEVICES_ENABLE_FILTER_DUPLICATE_SSID       "true"
#define VWSS_SP_REF_DEVICES_DISABLE_FILTER_DUPLICATE_SSID      "false"

#define JSON_REF_DEVICE_SIGNAL_MONITOR_TUNER_ID               "id"
#define JSON_REF_DEVICE_SIGNAL_MONITOR_TUNER_TYPE             "tunerType"
#define JSON_REF_DEVICE_SIGNAL_MONITOR_IS_PLUGGABLE           "isPluggable"
#define JSON_REF_DEVICE_SIGNAL_MONITOR_STATUS                 "monitorStatus"
#define JSON_FIELD_LINK_STOP_SIGNAL_MONITOR                   "stopMonitor"
#define JSON_REF_DEVICE_SIGNAL_MONITOR_START                  "signalScanStarted"

#define VWSS_SP_REF_DEVICES_FP_DISPLAY_TYPE_LED_SEG_STR        "LED_SEGMENT"
#define VWSS_SP_REF_DEVICES_FP_DISPLAY_TYPE_VFD_STR            "VFD"
#define VWSS_SP_REF_DEVICES_FP_DISPLAY_TYPE_LED_STR            "LED"

#define VWSS_SP_REF_DEVICES_FP_DISPLAY_MODE_CURRENTTIME_STR    "currentTime"
#define VWSS_SP_REF_DEVICES_FP_DISPLAY_MODE_ALPHANUMERIC_STR   "alphaNumeric"
#define VWSS_SP_REF_DEVICES_FP_DISPLAY_MODE_BLANK_STR          "blank"
#define VWSS_SP_REF_DEVICES_FP_DISPLAY_MODE_PULSE_STR          "pulse"
#define VWSS_SP_REF_DEVICES_FP_DISPLAY_MODE_BLINK_STR          "blink"


#define VWSS_SP_REF_DEVICES_FP_DISPLAY_TIME_FORMAT_12_STR      "12Hr"
#define VWSS_SP_REF_DEVICES_FP_DISPLAY_TIME_FORMAT_24_STR      "24Hr"

#define VWSS_SP_REF_DEVICES_FP_ALIGNMENMT_LEFT_STR     "left"
#define VWSS_SP_REF_DEVICES_FP_ALIGNMENMT_CENTRE_STR   "centre"
#define VWSS_SP_REF_DEVICES_FP_ALIGNMENMT_RIGHT_STR    "right"

#define JSON_REF_DEVICE_SETTINGS_CA_CALLBACK_INFO         "caCallbackInfo"
#define JSON_REF_DEVICE_SETTINGS_LAST_REPORTBACK_TIME     "lastReportBackTime"
#define JSON_REF_DEVICE_SETTINGS_REPORTBACK_STATUS        "lastReportBackStatus"

#define JSON_STRING_ABR_ASSET_TYPE_INVALID          "invalid"
#define JSON_STRING_ABR_ASSET_TYPE_LIVE             "live"
#define JSON_STRING_ABR_ASSET_TYPE_VOD              "vod"
#define JSON_STRING_ABR_ASSET_TYPE_GROWING_VOD      "growingVod"

#define JSON_STRING_AVCU_CONTENT_TYPE_UNDEFINED     "UNDEFINED"
#define JSON_STRING_AVCU_CONTENT_TYPE_DASH          "DASH"
#define JSON_STRING_AVCU_CONTENT_TYPE_HLS           "HLS"
#define JSON_STRING_AVCU_CONTENT_HLS_TYPE_NONE      "NONE"
#define JSON_STRING_AVCU_CONTENT_HLS_TYPE_FMP4      "FMP4"
#define JSON_STRING_AVCU_CONTENT_HLS_TYPE_TS        "TS"
#define JSON_STRING_AVCU_DRM_TYPE_INVALID           "INVALID"
#define JSON_STRING_AVCU_DRM_TYPE_NONE              "NONE"
#define JSON_STRING_AVCU_DRM_TYPE_WIDEVINE          "WIDEVINE"
#define JSON_STRING_AVCU_DRM_TYPE_PLAYREADY         "PLAYREADY"
#define JSON_STRING_AVCU_DRM_TYPE_CLEARKEY          "CLEARKEY"

#define JSON_STRING_MS_DECODER_BUFFER_STATUS_INVALID   "INVALID"

#define JSON_STRING_MS_BUFFER_PUMP_STATE_INVALID                                "INVALID"
#define JSON_STRING_MS_BUFFER_PUMP_STATE_HALTED                                 "HALTED"
#define JSON_STRING_MS_BUFFER_PUMP_STATE_ON_WAIT_FOR_DATA                       "WAITFORDATA"
#define JSON_STRING_MS_BUFFER_PUMP_STATE_ON_WAIT_DATA_WAS_READ                  "DATAWASREAD"
#define JSON_STRING_MS_BUFFER_PUMP_STATE_ON_STEPPING_WAIT_STEP_COMPLETE         "STEPCOMPLETE"
#define JSON_STRING_MS_BUFFER_PUMP_STATE_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA        "WAITFORDATA_AFTEREOF"
#define JSON_STRING_MS_BUFFER_PUMP_STATE_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ   "DATAWASREAD_AFTEREOF"
#define JSON_STRING_MS_BUFFER_PUMP_STATE_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA        "UNDERFLOW_WAITFORDATA"
#define JSON_STRING_MS_BUFFER_PUMP_STATE_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ   "UNDERFLOW_DATAWASREAD"
#define JSON_STRING_MS_BUFFER_PUMP_STATE_HALTING                                "HALTING"
#define JSON_STRING_MS_BUFFER_PUMP_STATE_ERROR                                  "ERROR"
#define JSON_STRING_MS_BUFFER_PUMP_STATE_IGNORE_UNDERFLOWS_WAIT_FOR_DATA        "IGNOREUNDERFLOW_WAITFORDATA"
#define JSON_STRING_MS_BUFFER_PUMP_STATE_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ  "COP_WDWR"
#define JSON_STRING_MS_BUFFER_PUMP_STATE_DASH_PERIOD_CHANGE_HALTING             "COP_HALTING"
#define JSON_STRING_MS_BUFFER_PUMP_STATE_DASH_PERIOD_CHANGE_HALTED              "COP_HALTED"
#define JSON_STRING_MS_BUFFER_PUMP_STATE_LAST                                   "LAST"

#define JSON_STRING_MS_BUFFER_BUFFERING_STATE_INVALID                           "INVALID"
#define JSON_STRING_MS_BUFFER_BUFFERING_STATE_HALTED                            "HALTED"
#define JSON_STRING_MS_BUFFER_BUFFERING_STATE_WAITING_READ_DONE                 "WAITINGREADDONE"
#define JSON_STRING_MS_BUFFER_BUFFERING_STATE_BUFFER_FILLED                     "BUFFERFILLED"
#define JSON_STRING_MS_BUFFER_BUFFERING_STATE_MORE_THAN_ONE_DASH_PERIOD_HALTED  "COP_HALTED"
#define JSON_STRING_MS_BUFFER_BUFFERING_STATE_HALTING                           "HALTING"
#define JSON_STRING_MS_BUFFER_BUFFERING_STATE_EDGE_OF_FILE_SEEN                 "EOF"
#define JSON_STRING_MS_BUFFER_BUFFERING_STATE_EDGE_OF_FILE_SEEN_TRY_READ        "EOFTRYREAD"
#define JSON_STRING_MS_BUFFER_BUFFERING_STATE_ERROR                             "ERROR"
#define JSON_STRING_MS_BUFFER_BUFFERING_STATE_ERROR_AFTER_EDGE_OF_FILE_SEEN     "ERRORAFTEREOF"
#define JSON_STRING_MS_BUFFER_BUFFERING_STATE_LAST                              "LAST"

#define JSON_REF_DEVICES_FRONTEND_CONFIGURATION                   "frontendConfiguration"
#define JSON_REF_DEVICE_FRONTEND_TYPE                             "frontendType"
#define JSON_REF_DEVICE_FRONTEND_MAX_TUNERS                       "maxTuners"
#define JSON_REF_DEVICE_FRONTEND_NUM_ACTIVE_TUNERS                "numActiveTuners"
#define JSON_REF_DEVICE_FRONTEND_NUM_RECORDINGS                   "numRecordings"
#define JSON_REF_DEVICE_FRONTEND_NUM_PASSIVE_TUNERS               "numPassiveTuners"
#define JSON_REF_DEVICE_FRONTEND_LIVE_TUNER_RESERVED              "isLiveTunerReserved"

#define JSON_REF_DEVICES_SATCR_CONFIGURATION                      "satcrConfiguration"
#define JSON_REF_DEVICE_SATCR_USERBAND_GROUP_ID                   "userbandGroupId"

#define GET_ENTRY_POINT_ID(X,Y)                               ((X << 16) | Y)
#define GET_ENTRY_POINT_INDEX(X)                              ((X & 0x0000FFFF) - 1)
#define GET_NETWORK_ID(X)                                     ((X >> 16) & 0x0000FFFF)

#define MOD_TYPE_AUTO                                         0
#define MOD_TYPE_QPSK                                         1
#define MOD_TYPE_8PSK                                         2
#define MOD_TYPE_16QAM                                        3

/* WiFi */
#define WIFI_CONNECTION_TYPE_INVALID                          0xFF
#define WIFI_CONNECTION_TIMEOUT_VALUE                         30000
#define WIFI_WPS_REGISTRATION_TIMEOUT_VALUE                   170000

#define TUNER_INVALID_STR                                     "none"
#define INVALID_TUNER_ID                                       0xFF

#define SET_BIT(num, pos)                                     num |= 1 << pos
#define IS_BIT_SET(num, pos)                                  (num >> pos) & 1

#define TUNER_MASK                                            0x000F0000
#define TUNER_ID_MASK                                         0x0F

/*dCSS LNB reprogram status*/
#define DCSS_LNB_DEVICE_STATUS_NONE "none"
#define DCSS_LNB_DEVICE_REPROGRAM_STATUS_STARTED "programStarted"
#define DCSS_LNB_DEVICE_REPROGRAM_STATUS_SUCCESS "programSuccess"
#define DCSS_LNB_DEVICE_REPROGRAM_STATUS_FAILURE "programFailed"
#define DCSS_LNB_DEVICE_TEST_STATUS_STARTED "testStarted"
#define DCSS_LNB_DEVICE_TEST_STATUS_SUCCESS "testSuccess"
#define DCSS_LNB_DEVICE_TEST_STATUS_FAILURE "testFailed"
#define DCSS_LNB_DEVICE_REPROGRAM_STATUS "dcssReprogramStatus"

#define REF_DEVICES_SETTINGS_ENTRY_POINTS_SOURCE            "source"
#define REF_DEVICES_SETTINGS_ENTRY_POINTS_SOURCE_NIT        "nit"
#define REF_DEVICES_SETTINGS_ENTRY_POINTS_SOURCE_STORAGE    "storage"

typedef enum _JSON_REF_DEVICE_WIFI_PARAM_
{
    JSON_REF_DEVICE_WIFI_PARAM_ID = 0,
    JSON_REF_DEVICE_WIFI_PARAM_SSID,
    JSON_REF_DEVICE_WIFI_PARAM_ENCRYPTION_TYPE,
    JSON_REF_DEVICE_WIFI_PARAM_PIN
}JSON_REF_DEVICE_WIFI_PARAM;

/*playback speeds as defined in playerSpeed schema.
 *
https://github3.cisco.com/spvss-api/client_reference/blob/master/\
api_definition/workspace/raml/schemas/playerSpeed.schema
 *
 *Keep this upto date with the playerSpeed schema.
 */
#define ALLOWED_PLAYBACK_SPEEDS ":0:1:2:4:8:16:30:32:1/2:1/4:1/8:1/10:-1:-2:-4:-8:-16:-30:-32:-1/2:-1/4:-1/8:-1/10:"

/*playback speeds supported for trick play modes for the compiled target are defined in this file.
 *Location : code/projects/<PROJECT>/<TARGET>/vwss.cfg
 */
#define VWSS_SP_REF_DEVICES_PLAYBACK_CONFIG_FILE     "vwss.cfg"
#define VWSS_SP_REF_DEVICES_PLAYBACK_CONFIG_SECTION  "VWSS_SP_REF_DEVICES_PLAYOUT"
#define VWSS_SP_REF_DEVICES_PLAYBACK_CONFIG_NAME     "SUPPORTED_PLAYBACK_SPEEDS"

#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
#define VWSS_REF_DEVICES_NAMESPACE     "ns:playout"
#define VWSS_REF_DEVICES_NAMESPACE_URL "http://www.cisco.com/playout"
#define VWSS_REF_DEVICES_NODE_NAME     "playout-events"
#endif

/*Whenever a new request type added means, add the same type in
* f_ref_handle_put_req (file:vwss_sp_ref_devices_req.c). If payload
* is not applicable means add NULL*/
typedef enum _SP_REF_DEVICES_REQUEST_TYPE_
{
    REF_DEVICES_REQ_TYPE_INVALID = 0x0,

    /* IMP: playout/main starts from here */
    REF_DEVICES_REQ_TYPE_MAIN_PLAYOUT,
    REF_DEVICES_REQ_TYPE_MAIN_SPEED,
    REF_DEVICES_REQ_TYPE_MAIN_POSITION,
    REF_DEVICES_REQ_TYPE_MAIN_VOLUME,
    REF_DEVICES_REQ_TYPE_MAIN_AUDIO_TRACK_CHANGE,
    REF_DEVICES_REQ_TYPE_MAIN_TEXT_TRACK_CHANGE,
    REF_DEVICES_REQ_TYPE_MAIN_SNAPSHOT,
    /* IMP: playout/main ends from here.
       In case of any change update IsRefDeviceRequestTypePrimary() MACRO */

    REF_DEVICES_REQ_TYPE_UI_DIALOG,
    REF_DEVICES_REQ_TYPE_SECONDARY_PLAYOUT,
 /* It covers both Speed and Position Req Type For Secondary Context*/
    REF_DEVICES_REQ_TYPE_SECONDARY_PLAYBACK,
    REF_DEVICES_REQ_TYPE_SECONDARY_VOLUME,
    REF_DEVICES_REQ_TYPE_CONTROL_KEY,
 /* Platform APIs */
    REF_DEVICES_REQ_TYPE_PLATFORM_FTI_SETUP,

/* DEVICE Info */
    REF_DEVICES_REQ_TYPE_ALL_DEVICE_INFO,
    REF_DEVICES_REQ_TYPE_SPECIFIC_DEVICE_INFO,

    REF_DEVICES_REQ_TYPE_SETTINGS,
    REF_DEVICES_REQ_TYPE_SETTINGS_FTI_SETUP,
    REF_DEVICES_REQ_TYPE_SETTINGS_VIDEO_OUTPUT_SETTINGS,
    REF_DEVICES_REQ_TYPE_SETTINGS_AUDIO_OUTPUT_SETTINGS,

    REF_DEVICES_REQ_TYPE_SETTINGS_LNB_MODE,
    REF_DEVICES_REQ_TYPE_SETTINGS_LNB,
    REF_DEVICES_REQ_TYPE_SETTINGS_LNB_ID,
    REF_DEVICES_REQ_TYPE_SETTINGS_DCSS_LNB,
    REF_DEVICES_REQ_TYPE_SETTINGS_DISPLAY_NAME,
    REF_DEVICES_REQ_TYPE_SETTINGS_ENABLE_ADULT_FILTERING,
    REF_DEVICES_REQ_TYPE_SETTINGS_BROADCAST_NETWORKS,
    REF_DEVICES_REQ_TYPE_SETTINGS_ENTRY_POINTS,
    REF_DEVICES_REQ_TYPE_SETTINGS_ENTRY_POINT_ID,
    REF_DEVICES_REQ_TYPE_SETTINGS_TUNERS,
    REF_DEVICES_REQ_TYPE_SETTINGS_TUNER_ID,
    REF_DEVICES_REQ_TYPE_SETTINGS_TUNE_BROADCAST_ENTRYPOINT,
    REF_DEVICES_REQ_TYPE_SETTINGS_DEFAULT_GATEWAY,
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
    REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_OPERATING_STATUS,
    REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_SCANNING,
    REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_CONNECT,
    REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_WPS_REGISTRATION,
    REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINTS,
    REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI,
    REF_DEVICES_REQ_TYPE_SETTINGS_ROAMING_STATUS,
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINT,
#endif
#endif /* FEATURE_WIFI_USB_CLIENT_SUPPORT */
    REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK,
    REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_ETHERNET,
#ifdef FEATURE_DYNAMIC_RETURNPATH
    REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_PREFERENCE,
#endif /*FEATURE_DYNAMIC_RETURNPATH */
    REF_DEVICES_REQ_TYPE_SETTINGS_USERBAND,
    REF_DEVICES_REQ_TYPE_SETTINGS_USERBAND_UPDATE,
    REF_DEVICES_REQ_TYPE_SETTINGS_DEVICEMODE,
    REF_DEVICES_REQ_TYPE_SETTINGS_SIGNAL_MONITOR_START,
    REF_DEVICES_REQ_TYPE_SETTINGS_SIGNAL_MONITOR_STOP,
    /* Pvr Settings */
    REF_DEVICES_REQ_TYPE_SETTINGS_PVR_SETTINGS,
    REF_DEVICES_REQ_TYPE_SETTINGS_LOCAL_PVR_SETTINGS,
    /* StandBy Settings */
    REF_DEVICES_REQ_TYPE_SETTINGS_STANDBY_SETTINGS,

/* Play Sessions */
    REF_DEVICES_REQ_TYPE_PLAY_SESSIONS,
    REF_DEVICES_REQ_TYPE_SPECIFIC_PLAY_SESSION,
    REF_DEVICES_REQ_TYPE_PLAY_SESSION_KEEPALIVE,

/* Device Status */
    REF_DEVICES_REQ_TYPE_DEVICE_STATUS,
/* Device Status - OTT App Info */
    REF_DEVICES_REQ_TYPE_DEVICE_STATUS_OTT_APPS,

/* Device Status -  caDiagnostics */
    REF_DEVICES_REQ_TYPE_DEVICE_STATUS_CA_DIAGNOSTICS,
    REF_DEVICES_REQ_TYPE_DEVICE_STATUS_APP_DOWNLOADED_INFO,

/* Device Status - rtnStatus */
    REF_DEVICES_REQ_TYPE_DEVICE_STATUS_RTN_STATUS,

/* Device Status - remote */
    REF_DEVICES_REQ_TYPE_DEVICE_STATUS_REMOTE,

/* Device Status - siDiagnostics */
    REF_DEVICES_REQ_TYPE_DEVICE_STATUS_SI_DIAGNOSTICS,

    REF_DEVICES_REQ_TYPE_DEVICE_QUOTA,

/* Bmail */
#ifdef FEATURE_BMAIL
    REF_DEVICES_REQ_TYPE_SET_BMAIL_READ,
    REF_DEVICES_REQ_TYPE_BMAIL,
    REF_DEVICES_REQ_TYPE_BMAIL_DELETE,
#endif
    REF_DEVICES_REQ_TYPE_FRONT_PANEL,
#ifdef FEATURE_BLUETOOTH
    REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_OPERATING_STATUS,
    REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_SCANNING,
    REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_DEVICES,
    REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_CONNECT,
    REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_PAIR,
    REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_BLUETOOTH,
#endif /* FEATURE_BLUETOOTH */

    /* ABR Diagnostics */
    REF_DEVICES_REQ_TYPE_SETTINGS_ABR_DIAGNOSTICS,
    /* Device Status ABR Diagnostics */
    REF_DEVICES_REQ_TYPE_DEVICE_STATUS_ABR_DIAGNOSTICS,
#ifdef FEATURE_WIFI_AP_SUPPORT
    REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_GWACCESSPOINT_CONFIGURE,
    REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_GWACCESSPOINT_OPERATING_STATUS,
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
    REF_DEVICES_REQ_TYPE_SETTINGS_DHCP_SERVER,
#endif
    /*STRB deployment mode if satellite or IP or hybrid*/
    REF_DEVICES_REQ_TYPE_SETTINGS_DEPLOYMENT_MODE,
    REF_DEVICES_REQ_TYPE_LNB_SETTINGS_DCSS_REPROGRAM,

    REF_DEVICES_REQ_TYPE_SETTINGS_REMINDER,
    REF_DEVICES_REQ_TYPE_SETTINGS_UI_SETTINGS,
    REF_DEVICES_REQ_TYPE_SETTINGS_BROADCAST_NETWORK_SCAN,
    REF_DEVICES_REQ_TYPE_SETTINGS_BROADCAST_NETWORK_STORE,
    REF_DEVICES_REQ_TYPE_SETTINGS_OTTAPP_PROVISION_START, /* 68 */

    /* Device Status Ad(IRIS) Diagnostics */
    REF_DEVICES_REQ_TYPE_AD_DIAGNOSTICS,

    REF_DEVICES_REQ_TYPE_FRONTEND_CONFIGURATION,
    REF_DEVICES_REQ_TYPE_SETTINGS_RF_CONNECTION_TYPE,
    REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_DEVICES,
    REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_DEVICES_UPDATE,
    REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_CONFIGURATION,
    REF_DEVICES_REQ_TYPE_SETTINGS_RF_PORTS,
    REF_DEVICES_REQ_TYPE_SETTINGS_RF_PORTS_UPDATE,
    REF_DEVICES_REQ_TYPE_SETTINGS_ACTIVE_USER_PROFILE,
    REF_DEVICES_REQ_TYPE_LAST_VALUE = 0xFFFF /*change if required.*/
} REF_DEVICES_REQUEST_TYPE;

typedef enum _SP_REF_DEVICES_RESPONSE_RETURN_TYPE_
{
    REF_DEVICES_RESPONSE_RETURN_TYPE_INVALID,
    REF_DEVICES_RESPONSE_RETURN_TYPE_SYNC,
    REF_DEVICES_RESPONSE_RETURN_TYPE_ASYNC,

} SP_REF_DEVICES_RESPONSE_RETURN_TYPE;

typedef enum _SP_REF_DEVICES_PLAY_SESSION_REQUEST_TYPE_
{
    PLAY_SESSION_REQUEST_TYPE_INVALID,
    PLAY_SESSION_REQUEST_TYPE_LIVE_STREAMING,
    PLAY_SESSION_REQUEST_TYPE_RECORDED_CONTENT_STREAMING,
    PLAY_SESSION_REQUEST_TYPE_TRANSFER
} SP_REF_DEVICES_PLAY_SESSION_REQUEST_TYPE;

/*This enum defines mask for various fields of request params*/
typedef enum _SP_REF_DEVICES_SETTINGS_MASK_
{
    REF_DEVICES_SETTINGS_VIDEO_RESOLUTION_MASK                     = 0x00000001,
    REF_DEVICES_SETTINGS_VIDEO_OUTPUT_MASK                         = 0x00000002,
    REF_DEVICES_SETTINGS_VIDEO_ASPECT_RATIO_MASK                   = 0x00000004,
    REF_DEVICES_SETTINGS_VIDEO_TV_FORMAT_MASK                      = 0x00000008,
    REF_DEVICES_SETTINGS_STB_DISPLAY_NAME_MASK                     = 0x00000010,
    REF_DEVICES_SETTINGS_VIDEO_REFRESH_RATE_MASK                   = 0x00000020,
}SP_REF_DEVICES_SETTINGS_MASK;

typedef enum _SP_REF_DEVICES_AUDIO_SETTINGS_MASK_
{
    REF_DEVICES_SETTINGS_AUDIO_HDMI_DELAY_MASK                    = 0x00000001,
    REF_DEVICES_SETTINGS_AUDIO_HDMI_OUTPUT_MASK                   = 0x00000002,
    REF_DEVICES_SETTINGS_AUDIO_SPDIF_DELAY_MASK                   = 0x00000004,
    REF_DEVICES_SETTINGS_AUDIO_SPDIF_OUTPUT_MASK                  = 0x00000008,
}SP_REF_DEVICES_AUDIO_SETTINGS_MASK;

typedef enum _SP_REF_DEVICES_PVR_SETTINGS_MASK_
{
    REF_DEVICES_SETTINGS_PVR_START_GUARD_TIME_MASK                = 0x00000001,
    REF_DEVICES_SETTINGS_PVR_END_GUARD_TIME_MASK                  = 0x00000002,
}SP_REF_DEVICES_PVR_SETTINGS_MASK;

typedef enum _SP_REF_DEVICES_STANDBY_SETTINGS_MASK_
{
    REF_DEVICES_SETTINGS_STANDBY_MODE_MASK                        = 0x00000001,
    REF_DEVICES_SETTINGS_STANDBY_STRAT_TIME_MASK                  = 0x00000002,
    REF_DEVICES_SETTINGS_STANDBY_END_TIME_MASK                    = 0x00000004,
    REF_DEVICES_SETTINGS_STANDBY_INACTIVE_PERIOD_MASK             = 0x00000008,
    REF_DEVICES_SETTINGS_STANDBY_WARNING_PERIOD_MASK              = 0x00000010
}SP_REF_DEVICES_STANDBY_SETTINGS_MASK;

typedef enum _SP_REF_DEVICES_DEPLOYMENT_MODE_SETTINGS_MASK_
{
    REF_DEVICES_DEPLOYMENT_MODE_INVALID                = 0x00,
    REF_DEVICES_DEPLOYMENT_MODE_DTH                    = 0x01,
    REF_DEVICES_DEPLOYMENT_MODE_IPMDU                  = 0x02,
    REF_DEVICES_DEPLOYMENT_MODE_IPTV_UNICAST           = 0x04,
    REF_DEVICES_DEPLOYMENT_MODE_IPTV_MULTICAST         = 0x08
}SP_REF_DEVICES_DEPLOYMENT_MODE_SETTINGS_MASK;

typedef enum _SP_REF_DEVICES_ADDRESS_TYPE_MASK_
{
    REF_DEVICES_ADDRESS_TYPE_IP_ADDRESS             = 0x00,
    REF_DEVICES_ADDRESS_TYPE_HOST_NAME              = 0x01,
}SP_REF_DEVICES_DEPLOYMENT_ADDRESS_TYPE_MASK;

typedef enum _SP_REF_DEVICES_IP_ADDRESS_TYPE_MASK_
{
    REF_DEVICES_ADDRESS_TYPE_IP_ADDRESS_IPV4             = 0x00,
    REF_DEVICES_ADDRESS_TYPE_IP_ADDRESS_IPV6             = 0x01,
}SP_REF_DEVICES_DEPLOYMENT_IP_ADDRESS_TYPE_MASK;

typedef enum _SP_REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM_ACTION_MASK_
{
    REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM_ACTION_INVALID,
    REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM_ACTION_START ,
    REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM_ACTION_STOP
}SP_REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM_ACTION_MASK;

typedef enum _SP_REF_DEVICES_SETTINGS_FIELD_MASK_
{
    REF_DEVICES_SETTINGS_REMINDER_ALERT_TIME_MASK                 = 0x00000001,
    REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_MASK                  = 0x00000002,
    REF_DEVICES_SETTINGS_HOME_SCREEN_TIMEOUT_MASK                 = 0x00000004,
}SP_REF_DEVICES_SETTINGS_FIELD_MASK;

/* ENABLE_RCE_SUPPORT */
typedef struct _SP_REF_DEVICES_SNAPSHOT_PARAMS_
{
    USHORT width;
    USHORT height;
    char format[SP_REF_DEVICES_MAX_SNAPSHOT_FORMAT_LEN];
}SP_REF_DEVICES_SNAPSHOT_PARAMS;
/* ENABLE_RCE_SUPPORT */

typedef struct _SP_REF_DEFAULT_GATEWAY_PARAMS_
{
    char id[MAX_DEVICE_LENGTH];
    char displayName[EPGE_NV_MAX_FRIENDLY_NAME_SIZE];
}SP_REF_DEFAULT_GATEWAY_PARAMS;
/* ENABLE_RCE_SUPPORT */

typedef struct _SP_REF_DEVICES_CONTROL_KEY_PARAMS_
{
  UBYTE message_type;
  UBYTE down_flag;
  uint32_t key_val;

}SP_REF_DEVICES_CONTROL_KEY_PARAMS;

typedef struct _SP_REF_DEVICES_PLAYOUT_MAIN_PUT_PARAMS_
{
    LONG    position;
    LONG    volume_level;
    UBYTE   instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    LONG    speed;/*speed in decimal form*/
    BOOLEAN mute;
    ULONG   audio_track_id;
    BOOLEAN enabled;
    ULONG   text_track_id;
    char    *text_track_mode;
}SP_REF_DEVICES_PLAYOUT_MAIN_PUT_PARAMS;

typedef struct _SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS_
{
    SP_REF_DEVICES_PLAY_SESSION_REQUEST_TYPE req_type;
    LONG start_position;
    BOOLEAN is_in_home;
    UBYTE network_type[PLAY_SESSIONS_POST_PARAMS_MAX_NETWORK_TYPE_LENGTH];
    UBYTE channel_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    UBYTE instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    UBYTE audio_langs[PLAY_SESSIONS_POST_PARAMS_MAX_AUDIO_LANGUAGES_LENGTH];
    UBYTE subtitle_langs[PLAY_SESSIONS_POST_PARAMS_MAX_SUBTITLE_LANGUAGES_LENGTH];
    UBYTE transcode_profile[VWS_MAX_URI_LEN];
}SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS;

typedef struct _SP_REF_DEVICES_SPECIFIC_PLAY_SESSIONS_DELETE_PARAMS_
{
    BOOLEAN is_valid_play_position;
    LONG play_position;
}SP_REF_DEVICES_SPECIFIC_PLAY_SESSIONS_DELETE_PARAMS;

typedef enum _SP_REF_DEVICES_SPECIFIC_WIFI_NETWORK_INFO_SOURCE_
{
    REF_DEVICES_SPECIFIC_WIFI_NETWORK_INFO_SOURCE_SCAN,
    REF_DEVICES_SPECIFIC_WIFI_NETWORK_INFO_SOURCE_STORAGE
}SP_REF_DEVICES_SPECIFIC_WIFI_NETWORK_INFO_SOURCE;

typedef struct _SP_REF_DEVICES_SPECIFIC_WIFI_PARAMS_
{
    BOOLEAN allow_duplicate_SSIDs;
    BOOLEAN include_wifi_info; /*Include wifi additional info in response.*/
    SP_REF_DEVICES_SPECIFIC_WIFI_NETWORK_INFO_SOURCE wifi_network_info_source;
}SP_REF_DEVICES_SPECIFIC_WIFI_PARAMS;

typedef enum _SP_REF_DEVICES_ENTRYPOINTS_SOURCE_
{
    REF_DEVICES_ENTRYPOINTS_SOURCE_STORAGE,
    REF_DEVICES_ENTRYPOINTS_SOURCE_NIT
}SP_REF_DEVICES_ENTRYPOINTS_SOURCE;

typedef struct _SP_REF_DEVICES_ENTRYPOINTS_PARAMS_
{
    SP_REF_DEVICES_ENTRYPOINTS_SOURCE retrieval_source;
}SP_REF_DEVICES_ENTRYPOINTS_PARAMS;

/*Dont change the enum order. Should be matched with "DAI_SDK_DIAGNOSTICS_TYPE" Enum in Appengine*/
typedef enum _SP_REF_DEVICES_AD_DIAGNOSTICS_TYPE
{
    REF_DAI_SDK_DIAGNOSTICS_TYPE_ATTRIBUTE = 0U, /* Retrieve the Latest version of Stored Attributes Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_EXPRESSION,     /* Retrieve the Latest version of Stored Target Profile Expression Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_CAMPAIGN,       /* Retrieve the Latest version of Stored Campaigns Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_TARGET_STATS,   /* Retrieve the history of all target events*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_ASSET_STATUS,   /* Retrieve the Ad Asset status Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_RULE,           /* Retrieve the Latest version of Stored Rule Payload Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_SPLICE,         /* Retrieve the Latest version of Stored Splice Message Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_SA_SELECTION,   /* Retrieve the Stored SA selection Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_REPORTING,      /* Retrieve the Stored Reporting Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_THREADS,        /* Retrieve the Stored DAI Components Thread Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_MPL_PROFILE,    /* Retrieve the MPL states Information */
    REF_DAI_SDK_DIAGNOSTICS_TYPE_THREADS_STACK_INFO,  /* Retrieve the Thread stack Information */
    REF_DAI_SDK_DIAGNOSTICS_TYPE_MEMPOOL_INFO,        /* Retrieve the Stored DAI Components Memory Pool Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_PROCFS,              /* Retrieve the proc fs Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_THREAD_EVENTS,       /* Retrieve the Thread events Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_SESSION_STATES,      /* Retrieve the session states Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_D1_INFO,             /* Retrieve the Stored D1 descriptors information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_D2_INFO,             /* Retrieve the Stored D2 descriptors information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_SCD_STATS,           /* Retrieve the SCD stats Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_PARTIAL_ASSET_STATS, /* Retrieve the partial assests stats Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_FAILED_ASSET_STATS,  /* Retrieve the failed assests stats Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_PROCESS_INFO,        /* Retrieve the process Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_CWT_CHANNEL_LIST,    /* Retrieve the CWT channel list Information */
    REF_DAI_SDK_DIAGNOSTICS_TYPE_WHITE_LIST,          /* Retrieve the white list Information */
    REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_IRIS_STAT,        /* Retrieve and display IRIS Stat Info for IP Mode*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_DISCOVERY,        /* Retrieve and display discovery Info for IP Mode*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_CHANNELS,         /* Retrieve and display channels Info for IP Mode*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_PREFETCH_LIST,    /* Retrieve and display prefetch list Info for IP Mode*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_DECISION,         /* Retrieve and display decision Info for IP Mode*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_NW_TRANSACTION,   /* Retrieve and display NW transactions for IP Mode*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_TRACE_INFO,       /* Retrieve and display trace Info for IP Mode*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_REPORTING,        /* Retrieve the Stored Reporting Information for IP Mode*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_ASSET_STATUS,     /* Retrieve the Ad Asset status Information for IP Mode*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_SPLICE,           /* Retrieve the Latest version of Stored Splice Message Information*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_SA_SELECTION,     /* Retrieve the Stored SA selection Information for IP Mode*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_IRIS_OPMODE,         /* Retrieve the IRIS operating Mode*/
    REF_DAI_SDK_DIAGNOSTICS_TYPE_LAST                 /* Not to be used by client, It's only to validate the user input */
}SP_REF_DEVICES_AD_DIAGNOSTICS_TYPE;
typedef struct _SP_REF_DEVICES_AD_DIAGNOSTICS_PARAMS_
{
    SP_REF_DEVICES_AD_DIAGNOSTICS_TYPE type;
    UBYTE type_string[VWS_TEMP_STRING_LENGTH_32B];
}SP_REF_DEVICES_AD_DIAGNOSTICS_PARAMS;

typedef struct _SP_REF_DEVICES_FRONTEND_TYPE_PARAMS_
{
    UBYTE frontend_type_string[VWS_TEMP_STRING_LENGTH_16B];
}SP_REF_DEVICES_FRONTEND_TYPE_PARAMS;

typedef enum _SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SEARCH_TYPE_
{
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SEARCH_TYPE_HOME,
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SEARCH_TYPE_OTHER
}SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SEARCH_TYPE;

typedef enum _SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE_
{
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE_AUTO,
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE_SINGLE
}SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE;

typedef enum _SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_
{
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_NIT,
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_APP,
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_CLIENT,
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_STOREAGE
}SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE;

typedef enum _SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_
{
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_FTA,
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_CAS,
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_ALL
}SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE;

typedef enum _SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_
{
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_INVAILD,
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_START,
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_STOP
}SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION;

typedef struct _SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_PARAMS_
{
    SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION scan_action;
    SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SEARCH_TYPE search_type;
    SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE scan_type;
    SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE scan_source;
    SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE scan_mode;
    BOOLEAN is_signal_monitor_required;
    BOOLEAN is_multiple_satellite_scan;
    USHORT network_id;
}SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_PARAMS;

typedef enum _SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_
{
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_INVAILD,
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_ADD,
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_ADD_ALL,
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_DELETE,
    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_DELETE_ALL
}SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION;

typedef struct _SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_PARAMS_
{
    SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION store_action;
    USHORT nb_services;
    LOCATOR *services;
}SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_PARAMS;

typedef struct _SP_REF_DEVICES_PLAYOUT_MAIN_NOTIFICATION_PARAMS_
{
    LOCATOR locator;
    LONG speed;
    LONG position;
    ULONG viewing_problem;
    ULONG pin_status;
    ULONG notification;
    ULONG stream_type;
    UBYTE tuning_status;
    UBYTE event_type[VWSS_MAX_PLAYERSTATE_ITEM_LENGHT];
}SP_REF_DEVICES_PLAYOUT_MAIN_NOTIFICATION_PARAMS;

typedef struct _SP_REF_DEVICES_VIDEO_SETTINGS_PARAMS_
{
    UBYTE video_resolution[VWS_TEMP_STRING_LENGTH_32B];
    UBYTE video_output[VWS_TEMP_STRING_LENGTH_32B];
    UBYTE video_aspect_ratio[VWS_TEMP_STRING_LENGTH_32B];
    UBYTE video_tv_format[VWS_TEMP_STRING_LENGTH_32B];
    UBYTE video_refresh_rate[VWS_TEMP_STRING_LENGTH_32B];
}SP_REF_DEVICES_VIDEO_SETTINGS_PARAMS;

typedef struct _SP_REF_DEVICES_SIGNAL_MONITOR_PARAMS_
{
    UBYTE tuner_number;
    UBYTE front_end_type;
}SP_REF_DEVICES_SIGNAL_MONITOR_PARAMS;

typedef struct _SP_REF_DEVICES_FRONTPANEL_PARAMS_
{
    USHORT fp_type;
    USHORT fp_display_type;
    UBYTE fp_type_value[VWS_TEMP_STRING_LENGTH_16B];
    UBYTE fp_display_char[VWS_TEMP_STRING_LENGTH_16B];
    USHORT fp_display_timeFormat;
    UBYTE alignment;
    UBYTE blink_count; /*No of times the LED Blink*/
}SP_REF_DEVICES_FRONTPANEL_PARAMS;

typedef struct _SP_REF_DEVICES_PVR_SETTINGS_PARAMS_
{
    ULONG start_guard_time;
    ULONG end_guard_time;
}SP_REF_DEVICES_PVR_SETTINGS_PARAMS;

typedef struct _SP_REF_DEVICES_STANDBY_SETTINGS_PARAMS_
{
    UBYTE  standby_mode;
    UBYTE  warning_period;
    USHORT start_time;
    USHORT end_time;
    USHORT inactive_period;
}SP_REF_DEVICES_STANDBY_SETTINGS_PARAMS;

typedef struct _SP_REF_DEVICES_FRONTEND_CONFIGURATION_PARAMS_
{
    UBYTE num_active_tuners;
    UBYTE num_recordings;
    UBYTE is_live_tuner_reserved;
}SP_REF_DEVICES_FRONTEND_CONFIGURATION_PARAMS;

typedef struct _SP_REF_DEVICES_SATCR_CONFIGURATION_PARAMS_
{
    UBYTE userband_group_id;
}SP_REF_DEVICES_SATCR_CONFIGURATION_PARAMS;

/* Bluetooth scan start filer type */
typedef enum _SP_REF_BLUETOOTH_DEVICE_SCAN_FILTER_
{
    BT_SCAN_FILTER_MASK_NONE            = 0x0000,
    BT_SCAN_FILTER_MASK_RCU             = 0x0001,
    BT_SCAN_FILTER_MASK_HEADSET         = 0x0002,


    BT_SCAN_FILTER_MASK_ALL             = 0x00FF,
} SP_REF_BLUETOOTH_DEVICE_SCAN_FILTER;

/* Bluetooth Remote Device */
typedef struct _SP_REF_BLUETOOTH_REMOTE_DEVICE
{
    UBYTE address[BLUETOOTH_ADDR_STR_MAX_LENGTH];
} SP_REF_BLUETOOTH_REMOTE_DEVICE;

#ifdef FEATURE_WIFI_AP_SUPPORT
/* WIFI Gateway Accespoint Params */
typedef struct SP_REF_WIFI_AP_CONFIG_PARAMS
{
   UBYTE ap_ssid[WIFI_AP_SSID_MAX_LENGTH];
   UBYTE key[WIFI_AP_WPA_ASCII_KEY_MAX_LENGTH];
   UBYTE frequency_band;
   ULONG ap_channel;
} SP_REF_WIFI_AP_CONFIG_PARAMS;

/* WIFI Gateway Operating Status param */
typedef enum SP_REF_WIFI_AP_OPERATING_STATUS
{
    WIFI_GW_ACCESS_POINT_DISABLE,
    WIFI_GW_ACCESS_POINT_ENABLE
} SP_REF_WIFI_AP_OPERATING_STATUS;

#endif

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
typedef enum SP_REF_HMC_NWMGR_STATE
{
    NWMGR_STATE_UNDEFINED,
    NWMGR_STATE_ONLINE,
    NWMGR_STATE_OFFLINE,
} SP_REF_HMC_NWMGR_STATE;
#endif

/* Reminder Settings */
typedef struct _SP_REF_REMINDER_SETTINGS_
{
   ULONG alert_time;
   UBYTE auto_tune_type[VWS_TEMP_STRING_LENGTH_16B];
} SP_REF_REMINDER_SETTINGS;

typedef struct _SP_REF_UI_SETTINGS_PARAMS_
{
   USHORT home_screen_timeout;
} SP_REF_UI_SETTINGS_PARAMS;

typedef struct _SP_REF_LNB_SETTINGS_PARAMS_
{
   LNB_CONFIG_EX lnb_config;
   USHORT network_id;
} SP_REF_LNB_SETTINGS_PARAMS;

typedef struct _SP_REF_DEVICES_OTTAPP_PROVISION_PARAMS_
{
    UBYTE app_name[VWS_TEMP_STRING_LENGTH_32B];
}SP_REF_DEVICES_OTTAPP_PROVISION_PARAMS;

typedef struct _SP_REF_DEVICES_RF_CONNECTION_SETTINGS_PARAMS_
{
    USHORT rf_connector_id;
    USHORT lnb_type;
}SP_REF_DEVICES_RF_CONNECTION_SETTINGS_PARAMS;


#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
typedef struct _SP_REF_DEVICES_WIFI_AP_SETTINGS_INFO_PARAMS
{
    UBYTE mac_address[WIFI_MAC_ADDR_MAX_LENGTH];                 /*!< mac address */
    UBYTE access_point_name[WIFI_ACCESS_POINT_NAME_MAX_LENGTH];  /*!< access point name */
    UBYTE encryption_type;                                       /*!< Encryption type */
    UBYTE connection_type;                                       /*!< 0x00: network scan, 0x01: WPS PIN Based, 0x02: WPS PUSH.based, 0x03: Manual Scan*/
    BOOLEAN is_auto_connect;                                     /*!< User preference for choosing the Access point for auto connect*/
}SP_REF_DEVICES_WIFI_AP_SETTINGS_INFO_PARAMS;
#endif

typedef struct _SP_REF_DEVICES_SETTINGS_PARAMS_
{
    ULONG commit_mask;
    UBYTE stb_display_name[EPGE_NV_MAX_FRIENDLY_NAME_SIZE];
    SP_REF_DEVICES_VIDEO_SETTINGS_PARAMS video_settings[TOTAL_TV_TYPE];
    SP_REF_LNB_SETTINGS_PARAMS lnb_settings[EPGE_NV_MAX_LNB_CONFIG];
    TRANSPORT_STREAM transport_stream;
    SP_REF_DEFAULT_GATEWAY_PARAMS default_gateway;
    WIFI_CONNECTION_INFO wifi_connection_info;
    SP_REF_BLUETOOTH_REMOTE_DEVICE remote_dev;
    SP_REF_DEVICES_FRONTPANEL_PARAMS frontpanel_params;
    SP_REF_DEVICES_PVR_SETTINGS_PARAMS pvrsettings_params;
    SP_REF_DEVICES_STANDBY_SETTINGS_PARAMS standby_settings_params;
    ULONG entry_point_id;
    USHORT network_id;
    UBYTE wifi_configure[VWS_TEMP_STRING_LENGTH_16B];
    UBYTE bt_configure[VWS_TEMP_STRING_LENGTH_16B];
    UBYTE lnb_id[EPGE_NV_MAX_LNB_CONFIG];
    UBYTE lnb_count;
    UBYTE is_adult_filtering_enabled;
    uint8_t is_default_entry_point;
    UBYTE wifi_connection_type;
    uint8_t fti_setup_done;
    UBYTE is_local_pvr_enabled;
    USHORT audio_hdmi_delay;
    UBYTE audio_hdmi_output[VWS_TEMP_STRING_LENGTH_32B];
    USHORT audio_spdif_delay;
    UBYTE audio_spdif_output[VWS_TEMP_STRING_LENGTH_32B];
    SATCR_CONFIG userband_config[EPGE_NV_SATCR_CONFIG];
    USHORT satcr_device_index;
    UBYTE rf_port_count;
    USHORT rf_port_index[EPGE_NV_MAX_PORT];
    UBYTE total_video_output;
    BOOLEAN device_mode;
    USHORT bt_scan_filter;
    BOOLEAN bt_forget_device;
    BOOLEAN is_auto_connect_enabled;
    SP_REF_DEVICES_SIGNAL_MONITOR_PARAMS signal_monitor;
#ifdef FEATURE_WIFI_AP_SUPPORT
    SP_REF_WIFI_AP_CONFIG_PARAMS wifi_ap_config;
    SP_REF_WIFI_AP_OPERATING_STATUS wifi_ap_opstatus;
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
    PERSISTENT_RETURNPATH_CONFIG return_path;
    SP_REF_HMC_NWMGR_STATE  dhcp_server_configure;
#endif
    SP_REF_DEVICES_DEPLOYMENT_MODE_SETTINGS_MASK deployment_mode;
    UBYTE dcss_lnb_reprogram_action;
    SP_REF_REMINDER_SETTINGS reminder_config;
    SP_REF_UI_SETTINGS_PARAMS ui_settings_params;
    SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_PARAMS broadcast_network_scan_params;
    SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_PARAMS broadcast_network_store_params;
    SP_REF_DEVICES_OTTAPP_PROVISION_PARAMS prov_app_info;
    SP_REF_DEVICES_FRONTEND_CONFIGURATION_PARAMS frontend_configuration;
    SP_REF_DEVICES_RF_CONNECTION_SETTINGS_PARAMS rf_settings[EPGE_NV_MAX_PORT];
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    SP_REF_DEVICES_WIFI_AP_SETTINGS_INFO_PARAMS wifi_auto_connect_info;
#endif
    SP_REF_DEVICES_SATCR_CONFIGURATION_PARAMS satcr_configuration;
    UBYTE lnb_mode;
    BOOLEAN is_mesh_roaming_enabled;
    USHORT user_profile_id;
}SP_REF_DEVICES_SETTINGS_PARAMS;

#ifdef FEATURE_BMAIL
typedef struct _SP_REF_DEVICES_BMAIL_PARAMS_
{
    USHORT bmail_id;
    uint8_t is_read;
}SP_REF_DEVICES_BMAIL_PARAMS;
#endif

typedef struct _SP_REF_DEVICES_CONTEXT_
{
    VWSS_SP_REQUEST_PARAMS      *request_params;
    VWS_JSON_Context_t          json_resp;
    REF_DEVICES_REQUEST_TYPE         ref_devices_req_type;
    CONTEXT_ID                  context_id;
    SYSTEM_STATUS               status;
    SP_REF_DEVICES_RESPONSE_RETURN_TYPE resp_ret_type;
    UBYTE                       device_id[MAX_DEVICE_LENGTH];
    UBYTE                       error_param[MAX_ERR_LENGTH];
    union
    {
        SP_REF_DEVICES_PLAYOUT_MAIN_PUT_PARAMS  playout_main_put_param;
        SP_REF_DEVICES_PLAYOUT_MAIN_NOTIFICATION_PARAMS ref_devices_notifcation_params;
        SP_REF_DEVICES_SNAPSHOT_PARAMS snapshot;
        SP_REF_DEVICES_CONTROL_KEY_PARAMS control_key;
        SP_REF_DEVICES_SETTINGS_PARAMS settings_params;
#ifdef FEATURE_BMAIL
        SP_REF_DEVICES_BMAIL_PARAMS bmail_params;
#endif
    }payload_params;
    union
    {
        SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS play_session_post_param;
        SP_REF_DEVICES_SPECIFIC_PLAY_SESSIONS_DELETE_PARAMS specific_play_session_delete_param;
        SP_REF_DEVICES_SPECIFIC_WIFI_PARAMS wifi_params;
        SP_REF_DEVICES_ENTRYPOINTS_PARAMS entry_points_params;
        SP_REF_DEVICES_AD_DIAGNOSTICS_PARAMS ad_diag_params;
        SP_REF_DEVICES_FRONTEND_TYPE_PARAMS frontend_type_params;
    }query_params;
    ULONG play_session_handle;
    DEVICE_NO tuner_id;
} SP_REF_DEVICES_CONTEXT;


typedef SYSTEM_STATUS (* vwss_ref_put_payload_parser_t)(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
typedef SYSTEM_STATUS (* vwss_ref_put_req_handler_t)(SP_REF_DEVICES_CONTEXT *ctx);

typedef struct {
    REF_DEVICES_REQUEST_TYPE      req_type;
    vwss_ref_put_payload_parser_t payload_parser;
    vwss_ref_put_req_handler_t    req_handler;
} VWSS_SP_REF_DEVICE_REQ_TYPE_PAYLOAD_PARSER_MAP;

extern VWSS_SP_REF_DEVICE_REQ_TYPE_PAYLOAD_PARSER_MAP f_ref_handle_put_req[];

typedef SYSTEM_STATUS (* vwss_ref_patch_payload_parser_t)(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
typedef SYSTEM_STATUS (* vwss_ref_patch_req_handler_t)(SP_REF_DEVICES_CONTEXT *ctx);

typedef struct {
    REF_DEVICES_REQUEST_TYPE        req_type;
    vwss_ref_patch_payload_parser_t payload_parser;
    vwss_ref_patch_req_handler_t    req_handler;
} VWSS_SP_REF_DEVICE_REQ_TYPE_PAYLOAD_PARSER_MAP_PATCH;

extern VWSS_SP_REF_DEVICE_REQ_TYPE_PAYLOAD_PARSER_MAP_PATCH f_ref_handle_patch_req[];

typedef void (*DeviceSettingsChangeTMSCallback)(ULONG settings_type, void* payload);

/******************************************************************************
 *  Function Name : VWSS_SP_Ref_Devices_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process '/devices/' pattern requests.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_Devices_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params);


/******************************************************************************
 *  Function Name : VWSS_SP_Ref_Devices_ExecReqAndFrameJSONResp
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_Devices_ExecReqAndFrameJSONResp(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Ref_Devices_FrameNotificationJSONResp(SP_REF_DEVICES_PLAYOUT_MAIN_NOTIFICATION_PARAMS *notification);
SYSTEM_STATUS VWSS_SP_Ref_Devices_FrameInputObjectJSONResponse(SP_REF_DEVICES_CONTEXT *ctx);

SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetSpeedRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetPositionRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetVolumeAndMuteRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetAudioTrackRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetTextTrackRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS  VWSS_Ref_Devices_ProcessStartPlayoutRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS  VWSS_Ref_Devices_ProcessPlayoutMainEventNotification(void *input);
SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetLNBSettingsRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetDcssLNBSettingsRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessTunerLockRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetSettingsRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetAudioSettingsRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS  VWSS_SP_Ref_Devices_GetNetworkDetails(UBYTE nw_index,
                                                    ULONG front_end_type,
                                                    void *net_config);
int VWSS_SP_Ref_Devices_GetNetworkCount(ULONG front_end_type);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetEntryPointRequest(SP_REF_DEVICES_CONTEXT *ctx);
BOOLEAN VWSS_SP_Ref_Devices_CheckFrontEndType(ULONG front_end_type);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetDisplayNameRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessEnableAdultFilteringRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetDefaultGatewayRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_VWSSFifoWrite(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessFtiSetup(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_UpdateFtiSetupDone(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessFPDisplay(SP_REF_DEVICES_CONTEXT *ctx);
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
SYSTEM_STATUS VWSS_Ref_Devices_ProcessDHCPServerRequest(SP_REF_DEVICES_CONTEXT *ctx);
#endif
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
SYSTEM_STATUS VWSS_Ref_Devices_ProcessWifiPutRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessWifiDeleteRequest(SP_REF_DEVICES_CONTEXT *ctx);
void VWSS_Ref_Devices_WifiStatusHandler(_in_ ULONG device_handle, _in_ ULONG event_type,
    _in_ ULONG event_status, _in_ WIFI_AP wifi_ap);
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */
#ifdef FEATURE_BMAIL
SYSTEM_STATUS VWSS_Ref_Devices_ProcessBmailPutRequest(SP_REF_DEVICES_CONTEXT *ctx);
#endif
#ifdef FEATURE_BLUETOOTH
SYSTEM_STATUS VWSS_Ref_Devices_ProcessBluetoothPutRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessBluetoothDeleteRequest(SP_REF_DEVICES_CONTEXT *ctx);
#endif /*FEATURE_BLUETOOTH */

#ifdef FEATURE_WIFI_AP_SUPPORT
SYSTEM_STATUS VWSS_Ref_Devices_ProcessWifiGWAccessPointPutRequest(SP_REF_DEVICES_CONTEXT *ctx);
#endif /*FEATURE_WIFI_AP_SUPPORT */
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
SYSTEM_STATUS VWSS_Ref_Devices_ProcessNetworkPreferencePutRequest(SP_REF_DEVICES_CONTEXT *ctx);
#endif
#ifdef BUILD_UNIT_TEST
void vwss_sp_ref_devices_req_reset_Cached_playback_speeds(void);
#endif
SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetUserBandInfoRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetSatCrDevicesInfoRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessRFPortsPutRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetDeviceMode(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessStartSignalMonitorRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessStopSignalMonitorRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessPvrSettingsPutRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessStandBySettingsPutRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_GetSmartCardInfo(VWS_JSON_Context_t *json_resp);
SYSTEM_STATUS VWSS_Ref_Devices_GetCaPersonalBitsInfo(VWS_JSON_Context_t *json_resp);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessLocalPvrSettingsPutRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_GetChipIDAndFrameJson(VWS_JSON_Context_t *json_resp);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessDeploymentModePutRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Ref_Devices_FrameStorageDevStatusJson(ULONG device_status,VWS_JSON_Context_t *json_resp);
SYSTEM_STATUS VWSS_SP_Ref_Devices_ProcessDCSSLnbReprogramming(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessReminderPutRequest(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessPatchRequest(SP_REF_DEVICES_CONTEXT *ctx);
void VWSS_Ref_Devices_RegisterTMSSettingsChangedCB(DeviceSettingsChangeTMSCallback callback);
SYSTEM_STATUS VWSS_SP_Ref_Devices_GetBroadcastNetworksAndTSCount(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Ref_Devices_ProcessBroadcastNetworkScan(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Ref_Devices_ProcessBroadcastNetworkStore(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Ref_Devices_ProcessOttAppProvsionStart(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ResetRtnStatus(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessFrontendConfiguration(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Ref_Devices_ProcessRfConnectionType(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessSatcrConfiguration(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessLNBMode(SP_REF_DEVICES_CONTEXT *ctx);
SYSTEM_STATUS VWSS_Ref_Devices_ProcessActiveUserProfile(SP_REF_DEVICES_CONTEXT *ctx);
#endif /* __VWSS_SP_REF_DEVICES_H__ */
