/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : App Engine TMS message
*  Task/Module Name    :
*  File Name           : appeng_tms.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  Author:     Date:   Jan 07 2014 16:26:10  $
*
******************************************************************************/
/*****************************************************************************
 Includes
 ****************************************************************************/
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>

/* Core specefic */
#include "type.h"
#include "hditype.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apidev.h"
#include "apidld.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apicagen.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine Specefic */
#include "appbase.h"
#include "dvbsim.h"
#include "appevent.h"
#include "transportstream.h"
#include "networksearch.h"
#include "dvbsim.h"
#include "blocked.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "parental.h"
#include "videoguard.h"
#include "data2ird.h"
#include "mgwclient.h"
#include "system.h"
#include "storage.h"

#if defined(FEATURE_PRE_INTEGRATED_OTT_APPS)
#include "preintottapp.h"
#endif

#ifdef FEATURE_WIFI_CLIENT_SUPPORT
#include "wifi.h"
#endif

#if defined(FEATURE_AUTO_STANDBY) && defined(FEATURE_INFINITE_UX_SUPPORT)
#include "autostandby.h"
#endif /* FEATURE_AUTO_STANDBY && FEATURE_INFINITE_UX_SUPPORT */

#ifdef FEATURE_AUTO_STANDBY_REBOOT
#include "pmm.h"
#endif /* FEATURE_AUTO_STANDBY_REBOOT */

#if defined(FEATURE_BLUETOOTH)
#include "bluetooth.h"
#endif /* FEATURE_BLUETOOTH */

/* RNC */
#include "ip_xmpp_adpt.h"
#include "system_common.h"
#include "rnc_msg.h"
#include "asn1_enc_plugin.h"
#include "tms_msg_target_ids.h"

#include "vws_common.h"
#include "vws_json.h"
#include "vwss_sp.h"
#include "vwss_sp_common.h"
#include "systemutil_json.h"
#include "vwss_sp_ref_devices.h"
#include "vwss_sp_middleware_api.h"
#include "vwss_api_types.h"
#if defined(FEATURE_CLIENT_TIME_UPDATE) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
#include "vwss_api_types.h"
#include "vwss_private_api.h"
#endif

#ifdef ENABLE_RNC_REF_SCHEMA_SUPPORT
#include "vwss_api_types.h"
#include "ref_notifications.h"
#include "locator.h"
#include "streamstate.h"
#endif

#ifdef ALIGN_WITH_OVP
#include "nwm.h"
#endif
#include "appeng_tms.h"

/* For Logging */
#include "applog.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#ifdef FEATURE_DCSS_REPROGRAMMING
#include "dcssprgm.h"
#endif /*FEATURE_DCSS_REPROGRAMMING*/
#include "networksearch.h"

#if defined(ENABLE_GENERIC_QR_CODE_ENCODE) && defined(FEATURE_REF_API_SUPPORT)
#include "qrcode.h"
#endif/* #if defined(ENABLE_GENERIC_QR_CODE_ENCODE) && defined(FEATURE_REF_API_SUPPORT) */

#if (defined (FEATURE_CMAF_2_0) && defined (ENABLED_WATER_MARKING_SUPPORT) && defined (CIVOL_WATER_MARKING_USED))
#include "wm_api.h"
#endif

#ifndef ENABLE_SAFEC_LIB_SUPPORT
#define strnlen_s(s, max) strnlen(s, max)
#endif

#ifdef FEATURE_BMAIL
/* Bmail status */
#include "bmail.h"
#define BMAIL_MAX_STRING_SIZE 50
#define BMAIL_STATUS_NO_CHANGE_STRING "BMAIL_STATUS_NO_CHANGE"
#define BMAIL_STATUS_NEW_STRING "BMAIL_STATUS_NEW"
#define BMAIL_STATUS_DELETE_STRING "BMAIL_STATUS_DELETE"
#define BMAIL_STATUS_READ_STRiNG "BMAIL_STATUS_READ"
#define BMAIL_STATUS_CHANGED_STRING "BMAIL_STATUS_CHANGED"
#define BMAIL_STATUS_PROPERTY "bmailStatus"
#define BMAIL_NUM_UNREAD_PROPERTY "bmailNumUnread"
#define BMAIL_NUM_UNREAD_URGENT_PROPERTY "bmailNumUnreadUrgent"
#define BMAIL_NUM_TOTAL_PROPERTY "bmailNumTotal"
#endif

/*****************************************************************************
 Defines
 ****************************************************************************/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  printf("[AppEng TMS] : "); printf params; printf("\n")//TODO :: correct me
#else
    #define EPGE_DBG(params)
#endif

#ifdef IVP_TMS_NOTIFICATION_DEBUG_WITH_PRINTF
#define EPGE_DBG(params) printf("[AppEng TMS :: %s %d] %s ==> ", __FILE__, __LINE__, __func__); printf params; printf("\n")
#define EPGE_ERROR_DBG(params) printf("[AppEng TMS :: %s %d] %s ==> ", __FILE__, __LINE__, __func__); printf params; printf("\n")
#endif /* IVP_TMS_NOTIFICATION_DEBUG_WITH_PRINTF */

#define NOTIFY_MSG_JSON_FIELD_TXT_MESSAGE   "txtMessage"
#define NOTIFY_MSG_JSON_FIELD_ID            "id"
#define NOTIFY_MSG_JSON_CONTEXT_ID          "contextId"
#define NOTIFY_MSG_JSON_FIELD_HDCP_STATUS   "hdcpStatus"
#define NOTIFY_MSG_JSON_FIELD_CONTENT_ID    "contentId"
#define NOTIFY_MSG_JSON_FIELD_CONTENT_TYPE  "contentType"
#define NOTIFY_MSG_JSON_FIELD_MSG_ACTION             "msgAction"
#define NOTIFY_MSG_JSON_FIELD_PAYLOAD_STR            "payload"
#define NOTIFY_MSG_JSON_FIELD_CHANNEL_ID_STR         "channelId"
#define NOTIFY_MSG_JSON_FIELD_BLOCK_ALL_SERVICE_STR  "blockAllServices"

#define NOTIFY_MSG_JSON_FIELD_PING_HANDLE      "pingHandle"
#define NOTIFY_MSG_JSON_FIELD_PING_ROUND_TIME  "roundTripTime"
#define NOTIFY_MSG_JSON_FIELD_PING_STATUS      "pingStatus"
#define NOTIFY_MSG_JSON_FIELD_PING_ERROR       "errorCode"
#if defined(FEATURE_CLIENT_TIME_UPDATE) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
#define RNC_MSG_NS_NAME                        "ns:tms"
#define RNC_MSG_NS_URL                         "http://tms.cisco.com/1.1"
#define RNC_MSG_TIME_NODE_NAME                 "time-events"
#define RNC_MSG_TIME_ITEM_ID_NAME              "timeNotification"
#endif
#if defined(FEATURE_BLUETOOTH)
#define NOTIFY_MSG_JSON_ADAPTER_ID             "adapterId"
#define NOTIFY_MSG_JSON_HANDLE                 "handle"
#define NOTIFY_MSG_JSON_STATE                  "state"
#define NOTIFY_MSG_JSON_DEVICE_ID              "id"
#define NOTIFY_MSG_JSON_DEVICE_NAME            "name"
#define NOTIFY_MSG_JSON_FRIENDLY_NAME          "friendlyName"
#define NOTIFY_MSG_JSON_ICON                   "icon"
#define NOTIFY_MSG_JSON_PAIRED                 "paired"
#define NOTIFY_MSG_JSON_CONNECTED                 "connected"
#define NOTIFY_MSG_JSON_SCAN_ID                "scanId"
#define NOTIFY_MSG_JSON_NUMBER_OF_DEVICES      "numScannedDevices"
#define NOTIFY_MSG_JSON_APPEARANCE_TYPE          "appearance"
#define NOTIFY_MSG_JSON_RCU_OTA_DOWNLOAD_PERCENT   "percent"
#define NOTIFY_MSG_JSON_RCU_OTA_STATUS             "status"
#endif

#ifdef FEATURE_AUTO_STANDBY_REBOOT
#define NOTIFY_MSG_JSON_CE_SCHEDULE_REBOOT                    "ceScheduleReboot"
#define NOTIFY_MSG_JSON_STR_CE_SCHEDULE_REBOOT_AWAITING_CONFIRMATION   "awaitingConfirmation"
#define NOTIFY_MSG_JSON_STR_CE_SCHEDULE_REBOOT_UNKNOWN        "unknown"
#endif

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
#define NOTIFY_MSG_JSON_STR_INITIATED                               "INITIATED"
#define NOTIFY_MSG_JSON_STR_PROXIMITY_AUTHORISED                    "AUTHORISED"
#define NOTIFY_MSG_JSON_STR_PROXIMITY_ERROR                         "ERROR"
#define NOTIFY_MSG_JSON_STR_PROXIMITY_STATUS                        "proximityStatus"
#define NOTIFY_MSG_JSON_STR_PROXIMITY_USER_CREDENTIALS_ERROR        "USER_CREDENTIALS_ERROR"
#define NOTIFY_MSG_JSON_STR_PROXIMITY_COMMUNICATION_ERROR           "COMMUNICATION_ERROR"
#define NOTIFY_MSG_JSON_STR_PROXIMITY_INVALID_CREDENTIALS_ERROR     "INVALID_CREDENTIALS_ERROR"
#define NOTIFY_MSG_JSON_STR_PROXIMITY_SEC_DEVICE_ERROR              "SEC_DEVICE_ERROR"
#define NOTIFY_MSG_JSON_STR_PROXIMITY_DEVICE_PROBLEM_ERROR          "DEVICE_PROBLEM_ERROR"
#define NOTIFY_MSG_JSON_STR_PROXIMITY_NUM_OF_DEVICES_EXCEED_ERROR   "NUM_OF_DEVICES_EXCEED_ERROR"
#define NOTIFY_MSG_JSON_STR_PROXIMITY_SECURITY_ERROR                "SECURITY_ERROR"
#define NOTIFY_MSG_JSON_STR_PROXIMITY_TIMEOUT_ERROR                 "TIMEOUT_ERROR"
#define NOTIFY_MSG_JSON_STR_PROXIMITY_SERVER_ERROR                  "SERVER_ERROR"
#define NOTIFY_MSG_JSON_STR_PROXIMITY_OUT_OF_RESOURCE               "OUT_OF_RESOURCE"
#define NOTIFY_MSG_JSON_STR_PROXIMITY_SERVER_BUSY                   "SERVER_BUSY"
#define NOTIFY_MSG_JSON_STR_PROXIMITY_UNKNOWN_ERROR                 "UNKNOWN_ERROR"
#endif

#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
#define MGWTMS_MSG_NS_NAME                          "ns:tms"
#define MGWTMS_MSG_NS_URL                           "http://tms.cisco.com/1.1"
#define MGWTMS_MSG_SYSTEM_STATE_NODE_NAME           "sysstate-events"
#define MGWTMS_MSG_SYSTEM_STATE_ITEM_ID             "sysstate-notification"
#endif /*ENABLE_NOTIFICATION_SERVER_SUPPORT*/

#ifdef ENABLE_THERMAL_SHUTDOWN
#define DEVICE_TYPE_STRING_HDD                      "HDD"
#define DEVICE_TYPE_STRING_CPU                      "CPU"
#define THERMAL_WARNING_TYPE_STRING_ON              "ON"
#define THERMAL_WARNING_TYPE_STRING_OFF             "OFF"
#define THERMAL_WARNING_TYPE_STRING_SHUTDOWN        "SHUTDOWN"
#endif

#if defined(FEATURE_PLUGGABLE_DEVICE) && defined(FEATURE_USB_XTVLITE)
#define NOTIFY_MSG_JSON_STORAGE_DEV_STATE           "deviceConnectionState"
#define DEVICE_CONNECTION_STATUS                    "state"
#define DEVICE_CONNECTION_STATUS_CONNECTED          "attached"
#define DEVICE_CONNECTION_STATUS_DISCONNECTED       "detached"
#define NOTIFY_MSG_JSON_STORAGE_SUB_TYPE            "deviceType"
#define PNP_DEVICE_TYPE_CDC                         "cdc"
#define PNP_DEVICE_TYPE_MASS                        "massStorage"
#define PNP_DEVICE_TYPE_WIFI                        "wifi"
#define PNP_DEVICE_TYPE_HID                         "hid"
#endif

#ifdef ALIGN_WITH_OVP
#define APPENG_TMS_CLIENT "TMS"
#define APPENG_TMS_WIFI_AUTO_CONNECT_APPLICABLE     "wifiAutoConnectApplicable"
#define APPENG_TMS_MAX_BACKOFF_TIME_REACHED         "max_backoff_time_reached"
#endif

#ifdef FEATURE_NETWORK_SCAN
#define SCAN_STATE                                  "scanState"
#define SCAN_DATA                                   "data"
#define SCAN_STATE_START                            "started"
#define SCAN_STATE_PROGRESS                         "progress"
#define SCAN_STATE_END                              "stopped"
#define SCAN_STATE_SIGNAL_STATUS                    "signalStatus"
#define SCAN_STATE_SERVICES_FOUND_ON_TS             "servicesFoundOnTs"

#define TSID                                        "tsId"
#define LOCKED                                      "locked"
#define SIGNAL_STRENGTH                             "signalStrength"
#define SIGNAL_QUALITY                              "signalQuality"
#define CNR                                         "carrierNoiseRatio"
#define BER                                         "bitErrorRate"
#endif

#define  TMS_APP_NAME                                    "appName"
#define  TMS_PROVISION_STATUS                            "status"
#define  TMS_PROVISION_ERROR_CODE                        "errorCode"
#define SERVICE_LIST_STATUS_LENGTH                   20

#if defined(ENABLE_GENERIC_QR_CODE_ENCODE) && defined(FEATURE_REF_API_SUPPORT)
#define NOTIFY_MSG_JSON_STR_QR_CODE_RESPONSE_STATUS          "QRCodeResponseStatus"
#define NOTIFY_MSG_JSON_STR_QR_CODE_RESPONSE_OK              "OK"
#define NOTIFY_MSG_JSON_STR_QR_CODE_RESPONSE_ERROR           "ERROR"
#define NOTIFY_MSG_JSON_STR_QR_CODE_RESPONSE_URI             "QR_Code_URI"
#endif /* #if defined(ENABLE_GENERIC_QR_CODE_ENCODE) && defined(FEATURE_REF_API_SUPPORT) */

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
#define AUTO_SWITCH_NOTIFICATION_STRING_STATE           "state"
#define AUTO_SWITCH_NOTIFICATION_STRING_STARTED         "started"
#define AUTO_SWITCH_NOTIFICATION_STRING_STOPPED         "stopped"
#define AUTO_SWITCH_NOTIFICATION_STRING_STATUS          "status"
#define AUTO_SWITCH_NOTIFICATION_STRING_SUCCESS         "success"
#define AUTO_SWITCH_NOTIFICATION_STRING_FAILURE         "failure"
#endif

#if (defined (FEATURE_CMAF_2_0) && defined (ENABLED_WATER_MARKING_SUPPORT) && defined (CIVOL_WATER_MARKING_USED))
#define NOTIFY_MSG_JSON_WATERMARK_TYPE              "wmType"
#define NOTIFY_MSG_JSON_WATERMARK_API_ID            "wmApiId"
#define NOTIFY_MSG_JSON_WATERMARK_ERROR_CODE        "wmErrorCode"
#endif

#define NOTIFY_MSG_JSON_STR_STATE                       "state"
#define NOTIFY_MSG_JSON_STR_COMMERCIAL_ICON_INFO        "COMMERCIAL_ICON_INFO"

/** Length of a string for a time formatted as
 * %04u-%02u-%02uT%02u:%02u:%02u%c%02u:%02u */
#define STR_FORMATTED_DATE_TIME_STORAGE (26) /* 25 + 1 */

/* Download snooze status max length */
#define DOWNLOAD_SNOOZE_STATUS_MAX_LENGTH (8) /* 7 + 1 */

/*****************************************************************************
 Structure and Union
 ****************************************************************************/
typedef struct
{
    APPENG_TMS_LISTENER listener;
    uintptr_t            prvdata;
}APPENG_TMS_CONTEXT;

typedef enum
{
    NW_INTERFACE_CABLE_PLUGGED_ID,
    NW_INTERFACE_CABLE_UNPLUGGED_ID,
    NW_INTERFACE_ACTIVE_ID,
    NW_INTERFACE_FAILURE_ID
}NW_INTERFACE_ID_ENUM;

typedef enum
{
    DISK_STATUS_OK,
    DISK_STATUS_ERROR,
    DISK_STATUS_NOT_READY,
}DISK_STATUS_ENUM;

/*****************************************************************************
 Global static variable
 ****************************************************************************/
static APPENG_TMS_CONTEXT *this;

static char *NetworkStatus[] =
{
    "CABLE_PLUGGED",
    "CABLE_UNPLUGGED",
    "ACTIVE",
    "FAILURE"
};

static char *DiskStatus[] =
{
    "OK",
    "ERROR",
    "NOT_READY"
};

static char *ServiceListStatus[] =
{
    "NOT_AVAILABLE",
    "SUCCESS",
    "TIME_OUT",
    "TIME_OUT_SAC_FAILURE",
    "UPDATE"
};

static char *msg_actions[] =
{
    "forceTune",
    "serviceBlocking",
    "stbReset",
};

#ifdef FEATURE_XTV_TWO_STEP_INIT
static char *system_state[] =
{
    "NONE",
    "LIVE",
    "PVR"
};
#endif

#ifdef FEATURE_WIFI_CLIENT_SUPPORT

/*! \brief   Parameters for Wifi status handler */
typedef struct _WIFI_STATUS_HANDLE
{
    ULONG event_type;
    ULONG event_status;
    UBYTE *notification_str;
} WIFI_STATUS_HANDLE;

static WIFI_STATUS_HANDLE wifi_status_handle[] = {

    {WIFI_EV_SCAN,              WIFI_EVENT_DESC_DEV_SCAN_COMPLETED,                 (UBYTE *)"scanCompleted"},
    {WIFI_EV_SCAN,              WIFI_EVENT_DESC_DEV_SCAN_TIMEOUT,                   (UBYTE *)"scanTimeout"},
    {WIFI_EV_CONNECTION,        WIFI_EVENT_DESC_AP_CONNECT_ESTABLISHED,             (UBYTE *)"connectionEstablished"},
    {WIFI_EV_CONNECTION,        WIFI_EVENT_DESC_AP_CONNECT_DROPPED,                 (UBYTE *)"connectionDropped"},
    {WIFI_EV_CONNECTION,        WIFI_EVENT_DESC_AP_CONNECT_TIMEOUT,                 (UBYTE *)"connectionTimeout"},
    {WIFI_EV_WPS_REGISTRATION,  WIFI_EVENT_DESC_WPS_REGISTRATION_SUCCESS,           (UBYTE *)"wpsRegistrationSuccess"},
    {WIFI_EV_WPS_REGISTRATION,  WIFI_EVENT_DESC_WPS_REGISTRATION_FAILED,            (UBYTE *)"wpsRegistrationFailed"},
    {WIFI_EV_WPS_REGISTRATION,  WIFI_EVENT_DESC_WPS_MULTIPLE_PBC_SESSIONS_DETECTED, (UBYTE *)"wpsMultiplePbcSessionDetected"},
    {WIFI_EV_WPS_REGISTRATION,  WIFI_EVENT_DESC_WPS_INVALID_PIN,                    (UBYTE *)"wpsInvalidPin"},
    {WIFI_EV_WPS_REGISTRATION,  WIFI_EVENT_DESC_WPS_REGISTRATION_TIMEOUT,           (UBYTE *)"wpsRegistrationTimeout"},
#ifdef  FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    {WIFI_EV_AUTO_SWITCH,       WIFI_EVENT_DESC_AUTO_SWITCH_STARTED,                (UBYTE *)"autoSwitchState"},
    {WIFI_EV_AUTO_SWITCH,       WIFI_EVENT_DESC_AUTO_SWITCH_COMPLETED_SUCCESSFULLY, (UBYTE *)"autoSwitchState"},
    {WIFI_EV_AUTO_SWITCH,       WIFI_EVENT_DESC_AUTO_SWITCH_COMPLETED_WITH_FAILURE, (UBYTE *)"autoSwitchState"},
#endif
    {WIFI_EV_INVALID,           0,                                                  NULL}
};
#endif

/*****************************************************************************
 Local function prototype
 ****************************************************************************/
static void AppengTMSServiceListUpdateHandler(USHORT source, USHORT status , USHORT table_mask);
static void AppengTMSServiceLogoUpdateHandler(USHORT status);
static void AppengTMSScheduleUpdateHandler(void);

static void AppengTMSTOTUpdateHandler(LONG offset);
static void AppengTMSTDTUpdateHandler(ULONG time);
#if defined(FEATURE_CLIENT_TIME_UPDATE) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
static SYSTEM_STATUS SendTimeEventToServer(uint16_t functionID, USHORT mjd,
                                                ULONG seconds,LONG offset);
#endif

#if defined(FEATURE_PLUGGABLE_DEVICE) && defined(FEATURE_USB_XTVLITE)
static void AppengTMSStorageDeviceStatusHandler( _in_ ULONG device_handle,
                                    _in_ ULONG device_status );
static void AppengTMSDeviceConnectionHandler(_in_ UBYTE device_state,
                                    _in_ ULONG device_handle, _in_ UBYTE sub_device_type);

#endif /* (FEATURE_PLUGGABLE_DEVICE) && (FEATURE_USB_XTVLITE) */
static void AppengTMSSignalLockCallback(_in_ USHORT tuner_id,
                                    _in_ USHORT is_locked);
#ifndef ENABLE_RNC_REF_SCHEMA_SUPPORT
static void AppengTMSSignalLockExCallback(SIGNAL_LOCK_INFO *signal_lock_info);
static void SignalLockJsonResponseCB(uint16_t function_id, USHORT context_id);
#endif

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
static void AppengTMSMgwConnectCallback(_in_ GATEWAY_STATUS event,
                    _in_ MGW_DEVICE_INFO *mgw_device_info);
static void AppengTMSMgwSysStateCallback(_in_ MGW_SYSTEM_STATE mgw_sys_state);
static void AppengTMSMgwClientAuthenticationStatusCallback(_in_ MGW_CLIENT_AUTHENTICATION_STATUS auth_status);
static void SendMgwClientDrmStatus(_in_ MGW_CLIENT_AUTHENTICATION_STATUS auth_status);
static void SendMgwClientProximityStatus(_in_ MGW_CLIENT_AUTHENTICATION_STATUS auth_status);
#endif /* FEATURE_MEDIA_GATEWAY_CLIENT */
static void AppengTMSOfsNetworkStatusCallback( ULONG event, void *payload,
                                    UBYTE payload_size);
static void NetworkStatusJsonResponseCB(uint32_t intf_id, char *intf_status );
static STATUS SendTMSEvent(uint16_t functionID, uint8_t *msg, uint32_t msg_size);

static void AppengTMSCAStatusCallback(_in_ USHORT context_id, _in_ ULONG msgnumber);
static void AppengTMSCAMsgResponse(uint16_t functionID, _in_ USHORT context_id, _in_ ULONG msgnumber);
static void AppengTMSCASystemCallback(VG_STATUS_EVENT_TYPE event_type, USHORT notification_event, const void* payload);

#ifdef FEATURE_HDSUPPORT
static void AppengTMSHdcpStatusCallback(ULONG msgnumber, UBYTE *content_id, UBYTE *content_type);
#endif /* FEATURE_HDSUPPORT */

static STATUS AppengTMSInteractiveStatusCallback(_in_ uint8_t* app_url);

#if defined(FEATURE_AUTO_STANDBY) && defined(FEATURE_INFINITE_UX_SUPPORT)
static STATUS AppengTMSAutoStandbyEventCallback(UBYTE auto_stand_by_action);
#endif /* FEATURE_AUTO_STANDBY && FEATURE_INFINITE_UX_SUPPORT */

#ifdef FEATURE_AUTO_STANDBY_REBOOT
/* Schedule reboot confirmation notification TMS handler */
static STATUS AppengTMSCEScheduleRebootEventCallback(CE_SCHEDULE_REBOOT_EVENT reboot_state);
#endif /* FEATURE_AUTO_STANDBY_REBOOT */

/* Software download EMM persistence snooze timer status notification */
static STATUS AppengTMSDownloadSnoozeStatusCallback(UBYTE *snooze_status);

#if defined(FEATURE_BLUETOOTH)
static void AppengTMSBluetoothPairingStatusCallback(USHORT adapter_id, ULONG request_handle, ULONG pairing_status);
static void AppengTMSBluetoothDiscoveryUpdateCallback(BTM_PL_DISCOVERY_UPDATE_STATUS *updateData);
static void AppengTMSBluetoothScanningStatusCallback(ULONG scan_id, ULONG scanning_status, ULONG num_scanned_devices);
static void AppengTMSBluetoothConnectStatusCallback(UBYTE *device_address, ULONG connect_status);
static void AppengTMSBluetoothAutoConnectRequestCallback(BTM_REMOTE_DEVICE_INFO *device_info);
static void AppengTMSBluetoothDisconnectStatusCallback(UBYTE *device_address, ULONG connect_status);
static void AppengTMSBluetoothRemoveStatusCallback(UBYTE *device_address, ULONG remove_status);
static void AppengTMSRCUOtaStatusCallback(UBYTE *device_address,ULONG download_percent,RCU_OTA_STATUS rcu_ota_status);
#endif

#ifdef FEATURE_WIFI_CLIENT_SUPPORT
static void ConvertByteArrayToHexString(const UBYTE *byte_array, UBYTE *hex_string);
static void AppengTMSWifiStatusHandler(_in_ ULONG device_handle, _in_ ULONG event_type, _in_ ULONG event_status, ENG_WIFI_CONNECTION_INFO wifi_ap);
#endif /* FEATURE_WIFI_CLIENT_SUPPORT */

#ifdef ALIGN_WITH_OVP
static void VWSNWMStateUpdateCB( VWS_NWM_CONN_STATUS status, VWS_NWM_CONN_ERROR_INFO * error_info);
static void VWSNWMConnectToCloudNotificationCB(void);
#endif /* ALIGN_WITH_OVP */

#if defined(FEATURE_IP_SUPPORT) && defined(FEATURE_REF_API_SUPPORT)
static void SPTMSPingStatusCallback(PING_HANDLE handle,
        ULONG round_trip_time, PING_STATUS ping_status, PING_ERROR_CODE error_code);
#endif /* FEATURE_IP_SUPPORT && FEATURE_REF_API_SUPPORT*/
static void AppengTMSSignalQualityCallback(_in_ USHORT tuner_id,
                                                    _in_ uint32_t bit_error_rate,
                                                    _in_ UBYTE signal_strength,
                                                    _in_ UBYTE signal_quality,
                                                    _in_ USHORT carrier_noise_ratio,
                                                    _in_ USHORT transport_stream_id);

static SYSTEM_STATUS AppengTMSSignalLockMapTunerStatus(USHORT tuning_stat, UBYTE* tuning_stat_str);
static void AppengTMSData2IRDCallback(_in_ UBYTE act_item);
static STATUS AppengTMSUserMonitoringCallback(_in_ UBYTE act_item);

#ifdef ENABLE_THERMAL_SHUTDOWN
static STATUS AppengTMSDeviceThermalStatusCallback(_in_ UBYTE device_type,_in_ UBYTE device_id,_in_ UBYTE status_mode,_in_ ULONG current_status);
#endif /* ENABLE_THERMAL_SHUTDOWN */

#ifdef FEATURE_XTV_TWO_STEP_INIT
static STATUS AppengTMSSystemStateChangedCallback(_in_ LONG state);
#endif
static void AppengTMSSEStatusCallback(void);
#ifdef FEATURE_BMAIL
/* Bmail Status */
static void AppengTMSBmailStatusCallback(_in_ UBYTE bmail_status);
#endif

#ifdef FEATURE_DCSS_REPROGRAMMING
static void AppengTMSdCSSReprogramStatusCallback(_in_ UBYTE reprogram_status);
static void AppengTMSdCSSTestStatusCallback(_in_ UBYTE test_status);
#endif /*FEATURE_DCSS_REPROGRAMMING*/

#ifdef FEATURE_NETWORK_SCAN
static void AppengTMSNetworkScanCallback(_in_ NETWORK_SEARCH_APP_RESULT* search_result);
static SYSTEM_STATUS AppengTMSFillScanSignalStatus(VWS_JSON_Context_t *json_resp, NETWORK_SEARCH_APP_RESULT* search_result);
#endif /*FEATURE_NETWORK_SCAN*/

static void AppengTMSProvisionStatusCallback(uint8_t* app_name, uint8_t* status, uint8_t* error_code);

static void AppengTMSRTNUpdateHandler(_in_ UBYTE *customer_id, _in_ UBYTE *rtn, _in_ RTN_ACTION action);

static STATUS AppengTMSBatteryStatus(_in_ BOOLEAN battery_status);

static void AppengTMSHandlerBroadcasterNetworkTuneHandler(void);

#if defined(ENABLE_GENERIC_QR_CODE_ENCODE) && defined(FEATURE_REF_API_SUPPORT)
/* Notification for QR-Code Bmp image creation request */
static STATUS AppengTMSQRCodeBmpResponseHandler(USHORT ret_status, USHORT request_type, UBYTE* bmp_file_uri);
#endif /* #if defined(ENABLE_GENERIC_QR_CODE_ENCODE) && defined(FEATURE_REF_API_SUPPORT) */

#if (defined (FEATURE_CMAF_2_0) && defined (ENABLED_WATER_MARKING_SUPPORT) && defined (CIVOL_WATER_MARKING_USED))
static void AppengTMSWatermarkEventHandler(ULONG wm_api, ULONG wm_error);
#endif

static void VWSCEventChanged(uint32_t vwsId, char *url, char *status, uint32_t http_code);
static STATUS AppengTMSCommercialIconInfoChanged(void);
static void AppengTransientSignalLockCallback(_in_ USHORT tuner_id, _in_ USHORT is_locked);

/*****************************************************************************
 Function definction
 ****************************************************************************/
/* For fixing Warning Type  */
#ifdef  ENABLE_LP64_SUPPORT
SYSTEM_STATUS APPENGINE_TMS_Init(APPENG_TMS_LISTENER handler, uintptr_t usertag)
#else
SYSTEM_STATUS APPENGINE_TMS_Init(APPENG_TMS_LISTENER handler, uint32_t usertag)
#endif /* ENABLE_LP64_SUPPORT */
{
    SYSTEM_STATUS   retstatus = SYSTEM_STATUS_OK;
    static APPENG_TMS_CONTEXT appeng_tms_ctx;

    EPGE_ENTRY_DBG(("APPENGINE_TMS_Init"));
    EPGE_DBG(("APPENGINE_TMS_Init : Initialize appengine tms"));
    this = &appeng_tms_ctx;

    this->listener = handler;
    this->prvdata  = usertag;

    /* Register handler to get Signal Lock and Lost event */
    ENGAPITransportStreamRegisterTMSSignalLockHandler(AppengTMSSignalLockCallback);
#ifndef ENABLE_RNC_REF_SCHEMA_SUPPORT
    ENGAPITransportStreamRegisterTMSSignalLockExHandler(AppengTMSSignalLockExCallback);
#endif

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
    /* Register handler to get MGW client connect and disconnect event */
    ENGAPIRegisterTMSMgwConnectHandler(AppengTMSMgwConnectCallback);
    /* Register handler to get MGW system state about (like- HDD format, NVRAM reset) */
    ENGAPIRegisterTMSMgwSysStateHandler(AppengTMSMgwSysStateCallback);
    /* Register handler to get MGW client status event when connecting*/
    ENGAPIRegisterTMSMgwClientAuthenticationStatusHandler(AppengTMSMgwClientAuthenticationStatusCallback);
#endif /* FEATURE_MEDIA_GATEWAY_CLIENT */

    /* Register handler to get DISK status event */
#if defined(FEATURE_PLUGGABLE_DEVICE) && defined(FEATURE_USB_XTVLITE)
    /* Register handler to get PNP Device Connection Status*/
    ENGAPIPluggableDeviceRegisterTMSConnectiontHandler(AppengTMSDeviceConnectionHandler);
    /* Register handler to get Storage Device Status*/
    ENGAPIPluggableDeviceRegisterTMSStorageDeviceStatusHandler(AppengTMSStorageDeviceStatusHandler);
#endif /* (FEATURE_PLUGGABLE_DEVICE) && (FEATURE_USB_XTVLITE) */

    /* to get service list update notification */
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
    /*For MGW Client service db download and service db update notification shall happen through mgwclient.c*/
    ENGAPIRegisterTMSServiceDBUpdateHandler(AppengTMSServiceListUpdateHandler);
#else
    ENGAPIDvbSimRegisterTMSServiceListUpdateHandler(AppengTMSServiceListUpdateHandler);
    ENGAPIDvbSimRegisterTMSServiceLogoUpdateHandler(AppengTMSServiceLogoUpdateHandler);
#endif

    /* to get event list update notification */
    ENGAPIDvbSimRegisterTMSScheduleUpdateHandler(AppengTMSScheduleUpdateHandler);

    /* to get tot update notification */
    ENGAPIDvbSimRegisterTMSTOTUpdateHandler(AppengTMSTOTUpdateHandler);

    /* to get tdt update notification */
    ENGAPIDvbSimRegisterTMSTDTUpdateHandler(AppengTMSTDTUpdateHandler);

#if defined(FEATURE_HMC_NWMGR_SUPPORTED)
    /* Register a client with Network Manager to get network status */
    ENGAPIRegisterTMSHmcCarrierStatusHandler(AppengTMSOfsNetworkStatusCallback);
#else
    /* Register a client with OFS to get network status */
    APIOfsRegisterNetworkStatus(IP_IF_ETHERNET, AppengTMSOfsNetworkStatusCallback);
#endif
#if defined(FEATURE_PRE_INTEGRATED_OTT_APPS)
    ENGAPIPREINTOTTAPPRegisterTMSProvStatusHandler(AppengTMSProvisionStatusCallback);
#endif
#ifdef ALIGN_WITH_OVP
    NWM_CONNECTION_STATUS_CLIENT nwm_handler;

    nwm_handler.callback = VWSNWMStateUpdateCB;
    nwm_handler.notify_retry_status = TRUE;

    #ifdef ENABLE_SAFEC_LIB_SUPPORT
    errno_t safec_status = EOK;

    safec_status = memset_s(nwm_handler.client_name, sizeof(nwm_handler.client_name),
        '\0', sizeof(nwm_handler.client_name));
    if (safec_status == EOK)
    {
        safec_status = strncpy_s(nwm_handler.client_name, sizeof(nwm_handler.client_name),
            APPENG_TMS_CLIENT, strnlen_s(APPENG_TMS_CLIENT,
            (size_t)(VWS_NWM_CLIENT_NAME_MAX_SIZE - 1)));
        if (safec_status != EOK)
        {
            EPGE_ERROR_DBG(("APPENGINE_TMS_Init failed in strncpy_s,.status:0x%08X", safec_status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("APPENGINE_TMS_Init failed in memset_s,.status:0x%08X", safec_status));
    }
    #else
    memset(nwm_handler.client_name, '\0', sizeof(nwm_handler.client_name));
    strncpy(nwm_handler.client_name, APPENG_TMS_CLIENT,
        (size_t)(VWS_NWM_CLIENT_NAME_MAX_SIZE - 1));
    #endif

    VWS_NWM_RegisterConnectionStatusHandler(nwm_handler);
    /* Register with NWM to get ConnectToCloud Notification */
    VWS_NWM_RegisterTMSConnectToCloudNotification(VWSNWMConnectToCloudNotificationCB);
#endif /* ALIGN_WITH_OVP */

#if defined(FEATURE_IP_SUPPORT) && defined(FEATURE_REF_API_SUPPORT)
    SP_RegisterTMSPingStatusHandler(SPTMSPingStatusCallback);
#endif /* FEATURE_IP_SUPPORT && FEATURE_REF_API_SUPPORT */

    /* Register a handler to get CA message numbers */
    ENGAPIVideoguardRegisterTMSCAStatusHandler(AppengTMSCAStatusCallback);
    ENGAPISystemRegisterData2IRDHandler(AppengTMSData2IRDCallback);
    ENGAPIUserMonitoringRegisterCallbackHandler(AppengTMSUserMonitoringCallback);
    ENGAPIVideoguardRegisterTMSCASystemHandler(AppengTMSCASystemCallback);

#ifdef FEATURE_HDSUPPORT
    /* Register a handler to get HDCP message numbers */
    ENGAPIHdtvRegisterTMSHdcpStatusHandler(AppengTMSHdcpStatusCallback);
#endif /* FEATURE_HDSUPPORT */

    /* Register a handler to get the itv load Notifications*/
    ENGAPISystemRegisterItvLoadStartHandler(AppengTMSInteractiveStatusCallback);

#ifdef FEATURE_WIFI_CLIENT_SUPPORT
        /* Register a handler to get Wifi status */
        ENGAPIWifiRegisterTMSStatusHandler(AppengTMSWifiStatusHandler);
#endif /* FEATURE_WIFI_CLIENT_SUPPORT */

#if defined(FEATURE_AUTO_STANDBY) && defined(FEATURE_INFINITE_UX_SUPPORT)
    /* Register handler for AutoStandby Events */
    ENGAPIAutoStandbyRegisterTMSAutoStandbyHandler(AppengTMSAutoStandbyEventCallback);
#endif /* FEATURE_AUTO_STANDBY && FEATURE_INFINITE_UX_SUPPORT */

#ifdef FEATURE_AUTO_STANDBY_REBOOT
    /* Register handler for Schedule Reboot Confirmation */
    ENGAPIPMMRegisterCEScheduleRebootHandler(AppengTMSCEScheduleRebootEventCallback);
#endif /* FEATURE_AUTO_STANDBY_REBOOT */

    APIRegisterDownloadSnoozeStatusHandler(AppengTMSDownloadSnoozeStatusCallback);

/*Register handler for bluetooth events*/
#if defined(FEATURE_BLUETOOTH)
/* Register handler for Bluetooth Events */
    ENGAPIRegisterTMSBluetoothPairingStatusHandler(AppengTMSBluetoothPairingStatusCallback);
    ENGAPIRegisterTMSBluetoothDeviceDiscoveryUpdateHandler(AppengTMSBluetoothDiscoveryUpdateCallback);
    ENGAPIRegisterTMSBluetoothScanningStatusHandler(AppengTMSBluetoothScanningStatusCallback);
    ENGAPIBluetoothRegisterTMSConnectStatusHandler(AppengTMSBluetoothConnectStatusCallback);
    ENGAPIBluetoothRegisterTMSDisconnectStatusHandler(AppengTMSBluetoothDisconnectStatusCallback);
    ENGAPIBluetoothRegisterTMSRemoveStatusHandler(AppengTMSBluetoothRemoveStatusCallback);
    ENGAPIBluetoothRegisterTMSAutoConnectRequestHandler(AppengTMSBluetoothAutoConnectRequestCallback);
    ENGAPIRegisterTMSRCUOTAStatusHandler(AppengTMSRCUOtaStatusCallback);
#endif /* FEATURE_BLUETOOTH */

#ifdef ENABLE_THERMAL_SHUTDOWN
/* Register handler for Thermal State Events */
   ENGAPISystemRegisterDeviceStatusHandler(AppengTMSDeviceThermalStatusCallback);
#endif /* ENABLE_THERMAL_SHUTDOWN */

    /* Register handler to get Signal Quality Update event */
    ENGAPITransportStreamRegisterTMSSignalQualityExHandler(AppengTMSSignalQualityCallback);

#ifdef FEATURE_XTV_TWO_STEP_INIT
    ENGAPISystemRegisterTMSStateChangeHandler(AppengTMSSystemStateChangedCallback);
#endif /* FEATURE_XTV_TWO_STEP_INIT */

#ifdef FEATURE_OPEN_APP_SUPPORT
    /* Register handler to get Subscription Expiry event notification */
    ENGAPISystemRegisterTMSSEHandler(AppengTMSSEStatusCallback);
#endif

#ifdef FEATURE_BMAIL
    /* Register handler to get Bmail Status Event */
    ENGAPIBmailRegisterBmailStatusHandler(AppengTMSBmailStatusCallback);
#endif

#ifdef FEATURE_DCSS_REPROGRAMMING
    /*Register for reprogram and TS Scan (dcss test) status*/
    ENGAPIDCSSRegisterTMSReProgrammingNotificationHandler (AppengTMSdCSSReprogramStatusCallback);
    ENGAPINetworkSearchTMSRegisterSearchHandler (AppengTMSdCSSTestStatusCallback);
#endif /*FEATURE_DCSS_REPROGRAMMING*/

#ifdef FEATURE_NETWORK_SCAN
    /* Register handler for network scan */
    ENGAPINetworkSearchTMSRegisterNetworkScanHandler (AppengTMSNetworkScanCallback);
#endif /*FEATURE_NETWORK_SCAN*/

    ENGAPIVideoGuardRegisterRtnUpdateHandler(AppengTMSRTNUpdateHandler);

    ENGAPISystemRegisterTMSBatteryStatusHandler(AppengTMSBatteryStatus);

    ENGAPIDvbSimRegisterTMSBroadcasterNetworkTuneHandler(AppengTMSHandlerBroadcasterNetworkTuneHandler);

#if defined(ENABLE_GENERIC_QR_CODE_ENCODE) && defined(FEATURE_REF_API_SUPPORT)
    ENGAPIRegisterQRCodeBmpTMSResponseHandler(AppengTMSQRCodeBmpResponseHandler,VWSS_SP_QR_CODE_MW_REQ_TYPE_EPG_DATA);
#endif /* #if defined(ENABLE_GENERIC_QR_CODE_ENCODE) && defined(FEATURE_REF_API_SUPPORT) */

#if (defined (FEATURE_CMAF_2_0) && defined (ENABLED_WATER_MARKING_SUPPORT) && defined (CIVOL_WATER_MARKING_USED))
    ENGAPIVideoguardRegisterWatermarkEvent(AppengTMSWatermarkEventHandler);
#endif

    VWSC_API_RegisterTMSEventStatusHandler(VWSCEventChanged);

    ENGAPISystemRegisterCommercialIconInfoHandler(AppengTMSCommercialIconInfoChanged);

    ENGAPITransportStreamRegisterTransientSignalLockHandler(AppengTransientSignalLockCallback);

    EPGE_EXIT_DBG(("APPENGINE_TMS_Init"));

    return retstatus;
}

SYSTEM_STATUS APPENGINE_TMS_Term(void)
{
    EPGE_ENTRY_DBG(("APPENGINE_TMS_Term"));

    EPGE_EXIT_DBG(("APPENGINE_TMS_Term"));
    return SYSTEM_STATUS_OK;
}


SYSTEM_STATUS APPENGINE_TMS_XmppConnectionStatusUpdate( BOOLEAN connected)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS  ret_status = SYSTEM_STATUS_OK;

    EPGE_ENTRY_DBG(("APPENGINE_XmppConnectionStatusUpdate"));

    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_ERROR_DBG(("APPENGINE_XmppConnectionStatusUpdate : VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_ERROR_DBG(("APPENGINE_XmppConnectionStatusUpdate : VWS_JSON_StartObject -> Failed"));
            break;
        }

        if(connected)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, JSON_RESULT_FIELD_EVENT_STATE, "CONNECTED" );
        }
        else
        {
           VWS_Format_String_Property_To_JSON(&json_resp, JSON_RESULT_FIELD_EVENT_STATE, "DISCONNECTED" );
        }

        VWS_JSON_EndObject(&json_resp);

        EPGE_DBG(("APPENGINE_XmppConnectionStatusUpdate : JSON Output : => [%s]\n", json_resp.buffer));

        if( ret_status == VWS_STATUS_OK )
        {
            SendTMSEvent(TMS_MSG_TARGET_ID_XMPP_CONNECTION_STATUS,
                    (uint8_t *)json_resp.buffer, json_resp.offset );
        }

    }while(0);

    VWS_JSON_Context_Term(&json_resp);

    return ret_status;
}

#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
void APPENGINE_TMS_SendMGWSystemState(const char *prop_name, const char *str)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    VWS_JSON_Context_t json_resp = {0};

    EPGE_ENTRY_DBG(("APPENGINE_TMS_SendMGWSystemState"));

    do
    {
        if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_ERROR_DBG(("APPENGINE_TMS_SendMGWSystemState", "VWS_JSON_Context_Init Failed"));
            break;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_resp)))
        {
            EPGE_ERROR_DBG(("APPENGINE_TMS_SendMGWSystemState",
                "VWS_JSON_StartObject for system state info Failed"));
            break;
        }
        else if(!SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(&json_resp,
                                        prop_name, str)))
        {
            EPGE_ERROR_DBG(("APPENGINE_TMS_SendMGWSystemState", " Adding sys_state Failed"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_resp)))
        {
            EPGE_ERROR_DBG(("APPENGINE_TMS_SendMGWSystemState", " VWS_JSON_EndObject Failed [0x%x]",status));
            break;
        }
        EPGE_DBG(("APPENGINE_TMS_SendMGWSystemState", "JSON Buffer info :: %s", json_resp.buffer));

        if (RNC_MSG_STATUS_OK != RNC_XMPP_ADPT_PublishnodeWithASNEncoding(
                        MGWTMS_MSG_SYSTEM_STATE_NODE_NAME, MGWTMS_MSG_NS_NAME,
                        MGWTMS_MSG_NS_URL, MGWTMS_MSG_SYSTEM_STATE_ITEM_ID,
                        json_resp.buffer, TMS_MSG_TARGET_ID_XMPP_SYSTEM_STATE))
        {
            EPGE_ERROR_DBG(("APPENGINE_TMS_SendMGWSystemState", \
                "RNC_XMPP_ADPT_PublishnodeWithASNEncoding Failed"));
        }
    }while(0);

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_resp))
    {
        EPGE_ERROR_DBG(("APPENGINE_TMS_SendMGWSystemState", "VWS_JSON_Context_Term Failed"));
    }

    EPGE_EXIT_DBG(("APPENGINE_TMS_SendMGWSystemState"));
    return;
}
#endif /*ENABLE_NOTIFICATION_SERVER_SUPPORT*/

static void AppengTMSServiceListUpdateHandler(USHORT source, USHORT status , USHORT table_mask)
{
    EPGE_DBG(("AppengTMSServiceListUpdateHandler : source 0x%x status 0x%x table_mask 0x%x", source, status, table_mask));
    if( ((source == SOURCE_HOME_NETWORK) || (source == SOURCE_OTHER_NETWORK)) &&
        ((STATUS_SUCCESS == status ) || (STATUS_TIME_OUT == status) ||
         (STATUS_TIME_OUT_SAC_FAILURE == status))  )
    {
        /* For fixing Warning Type - [[-Wpointer-sign]] */
        #ifdef  ENABLE_LP64_SUPPORT
          SendTMSEvent( TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST,
                (uint8_t *)ServiceListStatus[status], strlen(ServiceListStatus[status])+1 );
        #else
          SendTMSEvent( TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST,
                ServiceListStatus[status], strlen(ServiceListStatus[status])+1 );
        #endif /* ENABLE_LP64_SUPPORT */
    }
    return;
}

static void AppengTMSServiceLogoUpdateHandler(USHORT status)
{
    if(STATUS_SUCCESS == status)
    {
        SendTMSEvent( TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LOGO,
            (uint8_t *)ServiceListStatus[status], strnlen_s( ServiceListStatus[status], (size_t) SERVICE_LIST_STATUS_LENGTH ) + 1 );
    }
    return;
}

static void AppengTMSScheduleUpdateHandler(void)
{
    EPGE_ENTRY_DBG(("AppengTMSScheduleUpdateHandler"));

    SendTMSEvent( TMS_MSG_TARGET_ID_IBSI_DB_SCHEDULE_COMPLETED,
            NULL, 0 );
}

static void AppengTMSTOTUpdateHandler(LONG offset)
{
#if defined(FEATURE_CLIENT_TIME_UPDATE) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
    USHORT mjd = 0;
    ULONG seconds = 0;
    NDS_TIME nds_time = {0};

    /*Send current time with TOT notification*/
    TIMEUTIL_GetUtcNdsCurrentTime(&nds_time);
    mjd = nds_time.mjd;
    seconds = nds_time.mutc;

    SendTimeEventToServer(TMS_MSG_TARGET_ID_MGW_TOT_UPDATE, mjd, seconds, offset);
#endif
    SendTMSEvent( TMS_MSG_TARGET_ID_TOT_UPDATE, &offset, sizeof(offset) );
}

static void AppengTMSTDTUpdateHandler(ULONG time)
{
    SendTMSEvent( TMS_MSG_TARGET_ID_TDT_UPDATE, &time, sizeof(time) );
}

#if defined(FEATURE_CLIENT_TIME_UPDATE) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
static SYSTEM_STATUS SendTimeEventToServer(uint16_t functionID, USHORT new_mjd,
                                                    ULONG new_secs, LONG new_offset)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWS_JSON_Context_t json_resp;

    EPGE_ENTRY_DBG(("SendTimeEventToServer"));

    do
    {
        if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init Failed"));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_resp)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject for date and time update Failed"));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&json_resp,
                                         JSON_REF_PRIVATE_TIME_COMPONENT)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_AddItem for date and time update failed"));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_resp)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject for date and time update failed"));
            break;
        }
        else
        {
            VWS_Format_Uint32_Property_To_JSON(&json_resp, JSON_REF_PRIVATE_TIME_MJD, new_mjd);

            VWS_Format_Uint32_Property_To_JSON(&json_resp, JSON_REF_PRIVATE_TIME_SECONDS,
                 new_secs);

            VWS_Format_Uint32_Property_To_JSON(&json_resp, JSON_REF_PRIVATE_TIME_LOCAL_OFFSET,
                new_offset);

            EPGE_DBG(("VWS_JSON_StartObject Success MJD<%d> seconds<%u> Offset<%u>"
                                    , new_mjd, new_secs, new_offset ));

            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_resp)))
            {
                EPGE_ERROR_DBG(("VWS_JSON_EndObject for date and time update failed"));
            }
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_resp)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_EndObject for date and time update Failed"));
            break;
        }

        EPGE_DBG(("datetimeinfo JSON Buffer value <%s>", json_resp.buffer));
        if (RNC_MSG_STATUS_OK != RNC_XMPP_ADPT_PublishnodeWithASNEncoding(
                        RNC_MSG_TIME_NODE_NAME, RNC_MSG_NS_NAME, RNC_MSG_NS_URL,
                        RNC_MSG_TIME_ITEM_ID_NAME, json_resp.buffer, functionID))
        {
            EPGE_ERROR_DBG(("RNC_XMPP_ADPT_PublishnodeWithASNEncoding Failed"));
        }
    }while(0);

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_resp))
    {
        EPGE_ERROR_DBG(("VWS_JSON_Context_Term Failed"));
    }

    EPGE_EXIT_DBG(("SendTimeEventToServer"));

    return status;
}
#endif

#ifdef FEATURE_WIFI_CLIENT_SUPPORT
/* Converts byte array string "?????????" to hexadecimal string "EB6C4179C0A7C82CC2828C1E63" */
static void ConvertByteArrayToHexString(const UBYTE *byte_array, UBYTE *hex_string)
{
    UBYTE index = 0;

    EPGE_ENTRY_DBG(("ConvertByteArrayToHexString"));

    for (index = 0; *(byte_array+index) != '\0'; index++)
    {
        sprintf((char *)hex_string+(index*2), "%02X", (const char *)*(byte_array+index));
    }

    EPGE_EXIT_DBG(("ConvertByteArrayToHexString"));
}

static void AppengTMSWifiStatusHandler(_in_ ULONG device_handle, _in_ ULONG event_type,
                _in_ ULONG event_status, _in_ ENG_WIFI_CONNECTION_INFO wifi_ap)
{
    char wifi_notification_str[MAX_WIFI_STATUS_STR_LEN] = { 0 };
    WIFI_STATUS_HANDLE *handle = wifi_status_handle;
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS   ret_status;
    UBYTE str_mac[WIFI_AP_ID_STR_MAX] = {0};
    UBYTE connection_type[MAX_WIFI_STATUS_STR_LEN] = {0};
    UBYTE encryption_type = 0x0;
    UBYTE byte_array[MAX_WIFI_STATUS_STR_LEN] = {0};
    UBYTE password_pin[MAX_WIFI_STATUS_STR_LEN] = {0};

    EPGE_ENTRY_DBG(("AppengTMSWifiStatusHandler"));

    /* form JSON with AP details*/
    ret_status = VWS_JSON_Context_Init(&json_resp);
    if( ret_status != VWS_STATUS_OK )
    {
        EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
    }
    ret_status = VWS_JSON_StartObject(&json_resp);
    if( ret_status != VWS_STATUS_OK )
    {
        EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
    }

    if (event_type == WIFI_EV_CONNECTION)
    {
        /*AP id*/
        sprintf((char *)str_mac, "%02x:%02x:%02x:%02x:%02x:%02x",
                    wifi_ap.connection_info.wifi_ap.mac_address[0],
                    wifi_ap.connection_info.wifi_ap.mac_address[1],
                    wifi_ap.connection_info.wifi_ap.mac_address[2],
                    wifi_ap.connection_info.wifi_ap.mac_address[3],
                    wifi_ap.connection_info.wifi_ap.mac_address[4],
                    wifi_ap.connection_info.wifi_ap.mac_address[5]);

        /*AP connection type*/
        switch (wifi_ap.connection_type)
        {
        case WIFI_CONNECTION_TYPE_MANUAL:
            strcpy_s((char *)connection_type, MAX_WIFI_STATUS_STR_LEN, WIFI_CONNECTION_TYPE_MANUAL_STR);
            break;
        case WIFI_CONNECTION_TYPE_NETWORK:
            strcpy_s((char *)connection_type, MAX_WIFI_STATUS_STR_LEN, WIFI_CONNECTION_TYPE_NETWORK_STR);
            break;
        case WIFI_CONNECTION_TYPE_WPS_PIN_BASED:
            strcpy_s((char *)connection_type, MAX_WIFI_STATUS_STR_LEN, WIFI_CONNECTION_TYPE_WPS_PIN_BASED_STR);
            break;
        case WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON:
            strcpy_s((char *)connection_type, MAX_WIFI_STATUS_STR_LEN, WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON_STR);
            break;
        default:
            EPGE_ERROR_DBG(("AppengTMSWifiStatusHandler failed to receive connection type"));
            break;
        }

        /*AP encryption type and password*/
        encryption_type = wifi_ap.connection_info.encryption_info.encryption_type;
        switch(encryption_type)
        {
        case WIFI_ENCRYPTION_WEP64:
            strcpy_s((char *)byte_array, MAX_WIFI_STATUS_STR_LEN,
                (char *)wifi_ap.connection_info.encryption_info.encryption.wifi_wep64.key);
            /* Convert string to Hexadecimal string password while sending notification to QML */
            ConvertByteArrayToHexString(byte_array,(UBYTE *)&password_pin);
            break;
        case WIFI_ENCRYPTION_WEP128:
            strcpy_s((char *)byte_array, MAX_WIFI_STATUS_STR_LEN,
                (char *)wifi_ap.connection_info.encryption_info.encryption.wifi_wep128.key);
            /* Convert string to Hexadecimal string password while sending notification to QML */
            ConvertByteArrayToHexString(byte_array,(UBYTE *)&password_pin);
            break;

        case WIFI_ENCRYPTION_WPA:
        case WIFI_ENCRYPTION_WPA2:
            if (wifi_ap.connection_info.encryption_info.encryption.wifi_wpa.is_ascii)
            {
                strcpy_s((char *)password_pin, MAX_WIFI_STATUS_STR_LEN,
                    (char *)wifi_ap.connection_info.encryption_info.encryption.wifi_wpa.wpa_select.pass_phrase.pass_phrase);
            }
            else
            {
                strcpy_s((char *)byte_array, MAX_WIFI_STATUS_STR_LEN,
                    (char *)wifi_ap.connection_info.encryption_info.encryption.wifi_wpa.wpa_select.pass_phrase.pass_phrase);
                /* Convert string to Hexadecimal string password while sending notification to QML */
                ConvertByteArrayToHexString(byte_array,(UBYTE *)&password_pin);
            }
            break;

        case WIFI_ENCRYPTION_UNDEF:
        case WIFI_ENCRYPTION_NONE:
        case WIFI_ENCRYPTION_UNSUPPORTED:
        default:
            EPGE_DBG(("AppengTMSWifiStatusHandler: Not password protected or unsuported encryption"));
            break;
        }
    }


    while(handle->notification_str)
    {
        if((handle->event_type == event_type) && (handle->event_status == event_status))
        {
            if(EOK == strcpy_s((char *)wifi_notification_str,MAX_WIFI_STATUS_STR_LEN,(const char *)handle->notification_str))
            {

                VWS_Format_String_Property_To_JSON(&json_resp,
                            WIFI_NOTIFICATION_TYPE_STR, (const char*) wifi_notification_str);

                if (event_type == WIFI_EV_CONNECTION)
                {
                    VWS_JSON_AddItem(&json_resp, WIFI_NOTIFICATION_PAYLOAD_STR);
                    VWS_JSON_StartObject(&json_resp);
                    VWS_Format_String_Property_To_JSON(&json_resp,
                                JSON_REF_DEVICE_WIFI_AP_ID, (const char*) str_mac);

                    VWS_Format_String_Property_To_JSON(&json_resp, JSON_REF_DEVICE_WIFI_SSID,
                        (const char*) wifi_ap.connection_info.wifi_ap.access_point_name);

                    VWS_Format_String_Property_To_JSON(&json_resp,
                            JSON_REF_DEVICE_WIFI_CONNECTION_TYPE, (const char *)connection_type);


                    if ((WIFI_ENCRYPTION_WEP64 == encryption_type) || (WIFI_ENCRYPTION_WEP128 == encryption_type) ||
                        (WIFI_ENCRYPTION_WPA == encryption_type) || (WIFI_ENCRYPTION_WPA2 == encryption_type))
                    {
                        VWS_Format_String_Property_To_JSON(&json_resp,
                                JSON_REF_DEVICE_WIFI_PIN, (const char *)password_pin);
                    }
                    else
                    {
                        VWS_Format_String_Property_To_JSON(&json_resp,
                                JSON_REF_DEVICE_WIFI_PIN, WIFI_ENCRYPTION_NONE_STR);
                    }
                    VWS_JSON_EndObject(&json_resp);
                }
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
                else if (WIFI_EV_AUTO_SWITCH == event_type)
                {
                    VWS_JSON_AddItem(&json_resp, WIFI_NOTIFICATION_PAYLOAD_STR);

                    VWS_JSON_StartObject(&json_resp);

                    if (WIFI_EVENT_DESC_AUTO_SWITCH_STARTED == event_status)
                    {

                        VWS_Format_String_Property_To_JSON(&json_resp,AUTO_SWITCH_NOTIFICATION_STRING_STATE,
                                                           (const char*) AUTO_SWITCH_NOTIFICATION_STRING_STARTED);
                    }
                    else
                    {

                        VWS_Format_String_Property_To_JSON(&json_resp, AUTO_SWITCH_NOTIFICATION_STRING_STATE,
                                                           (const char*) AUTO_SWITCH_NOTIFICATION_STRING_STOPPED);

                        if (WIFI_EVENT_DESC_AUTO_SWITCH_COMPLETED_SUCCESSFULLY == event_status)
                        {
                            VWS_Format_String_Property_To_JSON(&json_resp, AUTO_SWITCH_NOTIFICATION_STRING_STATUS,
                                                               (const char*) AUTO_SWITCH_NOTIFICATION_STRING_SUCCESS);
                        }
                        else if (WIFI_EVENT_DESC_AUTO_SWITCH_COMPLETED_WITH_FAILURE == event_status)
                        {
                            VWS_Format_String_Property_To_JSON(&json_resp, AUTO_SWITCH_NOTIFICATION_STRING_STATUS,
                                                               (const char*) AUTO_SWITCH_NOTIFICATION_STRING_FAILURE);
                        }
                    }

                    VWS_JSON_EndObject(&json_resp);
                }
#endif
                VWS_JSON_EndObject(&json_resp);

                EPGE_DBG(("AppengTMSWifiStatusHandler() : json_resp.buffer=%s\n", json_resp.buffer));
                SendTMSEvent( TMS_MSG_TARGET_ID_WIFI_STATUS,(uint8_t *)json_resp.buffer, json_resp.offset);
            }
            else
            {
                EPGE_ERROR_DBG(("strcpy_s failed for wifi_notification_str!!"));
            }
            break;/* from while loop */
        }
        handle++;/* try next handler */
    }

    VWS_JSON_Context_Term(&json_resp);
    EPGE_EXIT_DBG(("AppengTMSWifiStatusHandler"));

    return;
}
#endif /* FEATURE_WIFI_CLIENT_SUPPORT */


#if defined(FEATURE_PLUGGABLE_DEVICE) && defined(FEATURE_USB_XTVLITE)
static void AppengTMSDeviceConnectionHandler(_in_ UBYTE device_state,
                                _in_ ULONG device_handle, _in_ UBYTE sub_device_type)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS status = VWS_STATUS_OK;

    EPGE_ENTRY_DBG(("AppengTMSDeviceConnectionHandler"));

    if (sub_device_type == PNP_DEVICE_MASS)
    {
        do
        {
            if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_resp)))
            {
                EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
                break;
            }
            else if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_resp)))
            {
                EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
                break;
            }
            else if ( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&json_resp, NOTIFY_MSG_JSON_STORAGE_DEV_STATE)))
            {
                EPGE_ERROR_DBG(("VWS_JSON_AddItem Failed for deviceConnectionState"));
                break;
            }
            else if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_resp)))
            {
                EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
                break;
            }
            if (device_state == PLUGGABLE_DEVICE_ATTACH)
            {
                if ( !SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_resp, DEVICE_CONNECTION_STATUS,
                                                                                        DEVICE_CONNECTION_STATUS_CONNECTED)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add deviceState"));
                }
            }
            else if (device_state == PLUGGABLE_DEVICE_DETACH)
            {
                if( !SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_resp, DEVICE_CONNECTION_STATUS,
                                                                                        DEVICE_CONNECTION_STATUS_DISCONNECTED)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add deviceState"));
                }
            }
            if( !SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STORAGE_SUB_TYPE,
                                                                                    PNP_DEVICE_TYPE_MASS )))
            {
                EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add sub_device_type"));
            }
            VWS_JSON_EndObject(&json_resp);
            VWS_JSON_EndObject(&json_resp);
        }while(0);

        EPGE_DBG(("AppengTMSDeviceConnectionHandler : JSON Output : => [%s]\n", json_resp.buffer));
        if( status == VWS_STATUS_OK)
        {
            SendTMSEvent( TMS_MSG_TARGET_ID_DEVICE_CONNECTION_STATUS,
                            (uint8_t *)json_resp.buffer, json_resp.offset );
        }
        VWS_JSON_Context_Term(&json_resp);
    }
    else
    {
        EPGE_DBG(("AppengTMSDeviceConnectionHandler : This Device Type is Not Handled: %d",sub_device_type));
    }
    return;
}

static void AppengTMSStorageDeviceStatusHandler( _in_ ULONG device_handle,
                                        _in_ ULONG device_status )
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS   status = VWS_STATUS_OK;
    UBYTE device_status_str[VWS_TEMP_STRING_LENGTH_32B] = {0};

    EPGE_ENTRY_DBG(("AppengTMSStorageDeviceStatusHandler"));

    do
    {
        status = VWS_JSON_Context_Init(&json_resp);
        if( status != VWS_STATUS_OK )
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        status = VWS_JSON_StartObject(&json_resp);
        if( status != VWS_STATUS_OK )
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }
#ifdef FEATURE_REF_API_SUPPORT
        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = VWSS_SP_Ref_Devices_FrameStorageDevStatusJson(device_status,&json_resp);
        }
#endif
        VWS_JSON_EndObject(&json_resp);
    }while(0);

    EPGE_DBG(("AppengTMSStorageDeviceStatusHandler : JSON Output : => [%s]\n", json_resp.buffer));

    if( status == VWS_STATUS_OK )
    {
        SendTMSEvent( TMS_MSG_TARGET_ID_DISK_STATUS,
                        (uint8_t *)json_resp.buffer, json_resp.offset );
    }

    VWS_JSON_Context_Term(&json_resp);

    return;
}
#endif /* (FEATURE_PLUGGABLE_DEVICE) && (FEATURE_USB_XTVLITE) */

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
static void AppengTMSMgwConnectCallback(_in_ GATEWAY_STATUS event,
                    _in_ MGW_DEVICE_INFO *mgw_device_info)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS   ret_status = SYSTEM_STATUS_OK;
    TMS_MSG_TARGET_ID tms_target_id = TMS_MSG_TARGET_ID_NULL;

    EPGE_ENTRY_DBG(("AppengTMSMgwConnectCallback"));

    if(mgw_device_info == NULL)
    {
        ret_status = SYSTEM_STATUS_INVALID_PARAMETER;
        EPGE_EXIT_DBG(("AppengTMSMgwConnectCallback exit: status[%d] ",ret_status));
        return;
    }

    do
    {
        EPGE_DBG(("AppengTMSMgwConnectCallback : event [%d], device_id [%s] name[%s] ",
            event, mgw_device_info->drm_device_id, mgw_device_info->friendly_name));

        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        ret_status = VWS_Format_String_Property_To_JSON(&json_resp, "deviceId",
            (const char *)mgw_device_info->drm_device_id);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed"));
            break;
        }

        ret_status = VWS_Format_String_Property_To_JSON(&json_resp, "deviceDisplayName",
            (const char *)mgw_device_info->friendly_name);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed"));
            break;
        }

        ret_status = VWS_JSON_EndObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        EPGE_DBG(("AppengTMSMgwConnectCallback : JSON Output : => [%s]\n", json_resp.buffer));

        if( event == GATEWAY_STATUS_AVAILABLE )
        {
            EPGE_DBG(("AppengTMSMgwConnectCallback : MGW connected"));
            tms_target_id = TMS_MSG_TARGET_ID_MGW_STATUS_CONNECTED;
        }
        else
        {
            EPGE_DBG(("AppengTMSMgwConnectCallback : MGW Disconnected"));
            tms_target_id = TMS_MSG_TARGET_ID_MGW_STATUS_DISCONNECTED;
        }

        if (tms_target_id != TMS_MSG_TARGET_ID_NULL)
        {
            EPGE_DBG(("AppengTMSMgwConnectCallback : tms_target_id[%d] json_buffer[%s] \n", tms_target_id, json_resp.buffer));
            SendTMSEvent(tms_target_id, (uint8_t *)json_resp.buffer, json_resp.offset);
        }
    }while (FALSE);

    VWS_JSON_Context_Term(&json_resp);

    EPGE_EXIT_DBG(("AppengTMSMgwConnectCallback"));
    return;
}

static void AppengTMSMgwClientAuthenticationStatusCallback(_in_ MGW_CLIENT_AUTHENTICATION_STATUS auth_status)
{
    EPGE_ENTRY_DBG(("AppengTMSMgwClientAuthenticationStatusCallback"));
    EPGE_DBG(("AppengTMSMgwClientAuthenticationStatusCallback : notification type [%d]",auth_status.notification_type));
    switch(auth_status.notification_type)
    {
        case MGW_CLIENT_NOTIFICATION_TYPE_PROXIMITY_STATUS:
            SendMgwClientProximityStatus(auth_status);
            break;

        case MGW_CLIENT_NOTIFICATION_TYPE_DRM_STATUS:
        case MGW_CLIENT_NOTIFICATION_TYPE_DRM_INIT_STATUS:
            SendMgwClientDrmStatus(auth_status);
            break;

       default :
            EPGE_ERROR_DBG(("Invalid notification type"));
            break;
    }

    EPGE_EXIT_DBG(("AppengTMSMgwClientAuthenticationStatusCallback"));
    return;
}

/*Frame JSON buffer and send TMS event for MGW Client DRM status*/
static void SendMgwClientDrmStatus(_in_ MGW_CLIENT_AUTHENTICATION_STATUS auth_status)
{
    VWS_JSON_Context_t json_resp = {0};
    const char  *current_drm_status_str = NULL;

    EPGE_ENTRY_DBG(("SendMgwClientDrmStatus"));

    do
    {
        if(VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        if(VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        if(auth_status.notification_type == MGW_CLIENT_NOTIFICATION_TYPE_DRM_INIT_STATUS)
        {
            current_drm_status_str = NOTIFY_MSG_JSON_STR_INITIATED;
        }
        else
        {
            if(auth_status.status.drm_status & VGDRM_DRMA_STATUS_ACTIVATED)
            {
                current_drm_status_str = JSON_REF_DEVICE_DRM_ACTIVATION_ACTIVATED_STR;
            }
            else if(auth_status.status.drm_status & VGDRM_DRMA_STATUS_NOT_ACTIVE)
            {
                current_drm_status_str = JSON_REF_DEVICE_DRM_ACTIVATION_NOT_ACTIVE_STR;
            }
            else if(auth_status.status.drm_status & VGDRM_DRMA_STATUS_ONLINE_REQUIRED)
            {
                current_drm_status_str = JSON_REF_DEVICE_DRM_ACTIVATION_ONLINE_REQ_STR;
            }
            else if(auth_status.status.drm_status & VGDRM_DRMA_STATUS_SERVER_ERROR)
            {
                current_drm_status_str = JSON_REF_DEVICE_DRM_ACTIVATION_SERVER_ERR_STR;
            }
            else if(auth_status.status.drm_status & VGDRM_DRMA_STATUS_OK)
            {
                current_drm_status_str = JSON_REF_DEVICE_DRM_ACTIVATION_OK_STR;
            }
            else
            {
                current_drm_status_str = JSON_REF_DEVICE_DRM_ACTIVATION_ERROR_STR;
            }
        }

        if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                                                    JSON_REF_DEVICE_DRM_ACTIVATION_STATUS,
                                                    current_drm_status_str))
        {
            EPGE_DBG(("VWS_Format_String_Property_To_JSON -> Failed"));
            break;
        }

        if(VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        EPGE_DBG(("SendMgwClientDrmStatus : TMS_MSG_TARGET_ID_MGW_CLIENT_DRM_STATUS json_buffer[%s]",
                    json_resp.buffer));
        SendTMSEvent(TMS_MSG_TARGET_ID_MGW_CLIENT_DRM_STATUS, (uint8_t *)json_resp.buffer, json_resp.offset);

    }while(0);

    VWS_JSON_Context_Term(&json_resp);

    EPGE_EXIT_DBG(("SendMgwClientDrmStatus"));
    return;
}

/*Frame JSON buffer and send TMS event for MGW Client Proximity status*/
static void SendMgwClientProximityStatus(_in_ MGW_CLIENT_AUTHENTICATION_STATUS auth_status)
{
    VWS_JSON_Context_t json_resp = {0};
    const char  *current_drm_status_str = NULL;

    EPGE_ENTRY_DBG(("SendMgwClientProximityStatus"));

    do
    {
        if(VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        if(VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        switch(auth_status.status.proximity_status)
        {
            case MGW_CLIENT_PROXIMITY_STATUS_INITIATED:
                current_drm_status_str = NOTIFY_MSG_JSON_STR_INITIATED;
                break;
            case MGW_CLIENT_PROXIMITY_STATUS_AUTHORISED:
                current_drm_status_str = NOTIFY_MSG_JSON_STR_PROXIMITY_AUTHORISED;
                break;
            case MGW_CLIENT_PROXIMITY_STATUS_ERROR:
                current_drm_status_str = NOTIFY_MSG_JSON_STR_PROXIMITY_ERROR;
                break;
            case MGW_CLIENT_PROXIMITY_STATUS_USER_CREDENTIALS_ERROR:
                current_drm_status_str = NOTIFY_MSG_JSON_STR_PROXIMITY_USER_CREDENTIALS_ERROR;
                break;
            case MGW_CLIENT_PROXIMITY_STATUS_COMMUNICATION_ERROR:
                current_drm_status_str = NOTIFY_MSG_JSON_STR_PROXIMITY_COMMUNICATION_ERROR;
                break;
            case MGW_CLIENT_PROXIMITY_STATUS_INVALID_CREDENTIALS_ERROR:
                current_drm_status_str = NOTIFY_MSG_JSON_STR_PROXIMITY_INVALID_CREDENTIALS_ERROR;
                break;
            case MGW_CLIENT_PROXIMITY_STATUS_SEC_DEVICE_ERROR:
                current_drm_status_str = NOTIFY_MSG_JSON_STR_PROXIMITY_SEC_DEVICE_ERROR;
                break;
            case MGW_CLIENT_PROXIMITY_STATUS_DEVICE_PROBLEM_ERROR:
                current_drm_status_str = NOTIFY_MSG_JSON_STR_PROXIMITY_DEVICE_PROBLEM_ERROR;
                break;
            case MGW_CLIENT_PROXIMITY_STATUS_NUM_OF_DEVICES_EXCEED_ERROR:
                current_drm_status_str = NOTIFY_MSG_JSON_STR_PROXIMITY_NUM_OF_DEVICES_EXCEED_ERROR;
                break;
            case MGW_CLIENT_PROXIMITY_STATUS_SECURITY_ERROR:
                current_drm_status_str = NOTIFY_MSG_JSON_STR_PROXIMITY_SECURITY_ERROR;
                break;
            case MGW_CLIENT_PROXIMITY_STATUS_TIMEOUT_ERROR:
                current_drm_status_str = NOTIFY_MSG_JSON_STR_PROXIMITY_TIMEOUT_ERROR;
                break;
            case MGW_CLIENT_PROXIMITY_STATUS_SERVER_ERROR:
                current_drm_status_str = NOTIFY_MSG_JSON_STR_PROXIMITY_SERVER_ERROR;
                break;
            case MGW_CLIENT_PROXIMITY_STATUS_OUT_OF_RESOURCE:
                current_drm_status_str = NOTIFY_MSG_JSON_STR_PROXIMITY_OUT_OF_RESOURCE;
                break;
            case MGW_CLIENT_PROXIMITY_STATUS_SERVER_BUSY:
                current_drm_status_str = NOTIFY_MSG_JSON_STR_PROXIMITY_SERVER_BUSY;
                break;
            case MGW_CLIENT_PROXIMITY_STATUS_UNKNOWN_ERROR:
            default:
                current_drm_status_str = NOTIFY_MSG_JSON_STR_PROXIMITY_UNKNOWN_ERROR;
                break;
        }

        if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                                                            NOTIFY_MSG_JSON_STR_PROXIMITY_STATUS,
                                                            current_drm_status_str))
        {
            EPGE_DBG(("VWS_Format_String_Property_To_JSON -> Failed"));
            break;
        }

        if(VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        EPGE_DBG(("SendMgwClientProximityStatus : TMS_MSG_TARGET_ID_MGW_CLIENT_PROXIMITY_STATUS json_buffer[%s]",
                            json_resp.buffer));
        SendTMSEvent(TMS_MSG_TARGET_ID_MGW_CLIENT_PROXIMITY_STATUS, (uint8_t *)json_resp.buffer, json_resp.offset);

    }while(0);

    VWS_JSON_Context_Term(&json_resp);

    EPGE_EXIT_DBG(("SendMgwClientProximityStatus"));
    return;
}
static void AppengTMSMgwSysStateCallback(_in_ MGW_SYSTEM_STATE mgw_sys_state)
{
    EPGE_ENTRY_DBG(("AppengTMSMgwSysStateCallback"));

    switch (mgw_sys_state)
    {
        case MGW_SYSTEM_STATE_NVRAM_RESET:
            EPGE_DBG(("AppengTMSMgwSysStateCallback : NVRAM reset"));
            /* No detail event structure for NVRAM reset event */
            SendTMSEvent(TMS_MSG_TARGET_ID_MGW_STATUS_NVRAM_RESET, NULL, 0);
        break;

        case MGW_SYSTEM_STATE_HDD_FORMAT:
            EPGE_DBG(("AppengTMSMgwSysStateCallback : HDD format"));
            /* No detail event structure for HDD format event */
            SendTMSEvent(TMS_MSG_TARGET_ID_MGW_STATUS_HDD_FORMAT, NULL, 0);
        break;

        default:
        break;
    }
    EPGE_EXIT_DBG(("AppengTMSMgwSysStateCallback"));
    return;
}

#endif /* FEATURE_MEDIA_GATEWAY_CLIENT */

#ifdef ENABLE_RNC_REF_SCHEMA_SUPPORT
void AppEng_TMS_NotifyStreamState(ULONG stream_notification,STREAM_TYPE stream_type,LOCATOR *loc,ULONG speed, ULONG pos,UBYTE delivery_type,UBYTE delivery_sub_type)
{
     STATUS status = OK;
     char resp_buffer[JSON_RESP_BUFFER_SIZE]={0};


    switch(stream_notification)
    {
        case E_XPVR_NOTIFY_REACHED_END:/*EOF*/
        case E_XPVR_NOTIFY_REACHED_BEGIN:/*BOF*/
        case E_XPVR_NOTIFY_START_LIVE :

             status=Ref_Notification_FrameNotificationJSONResp(&resp_buffer);
             if(status == OK)
             {
                 SendTMSEvent( TMS_MSG_TARGET_ID_PRESENTATION_STATUS,
                                (uint8_t *)resp_buffer, (uint32_t) strlen(resp_buffer) );
             }

        break;
        default:
        break;
    }

    return ;
}
/* REF Schema support for Signal status notification to the client.*/
static void AppengTMSSignalLockCallback(_in_ USHORT tuner_id,
        _in_ USHORT is_locked)
{
    char resp_buffer[JSON_RESP_BUFFER_SIZE]={0};
    VWS_JSON_Context_t json_resp = {0};
    UBYTE tuner_id_str[VWS_TEMP_STRING_LENGTH_8B] = {0};
    UBYTE tuning_stat_str[VWS_TEMP_STRING_LENGTH_16B] = {0};
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    EPGE_ENTRY_DBG(("AppengTMSSignalLockCallback"));

    EPGE_DBG(("AppengTMSSignalLockCallback : Tuner ID [%d], Locked Status [%d] ", tuner_id, is_locked));

    if( SYSTEM_STATUS_IS_OK(ret_status = Ref_Notification_FrameNotificationJSONResp(&resp_buffer)))
    {
        if( is_locked == TUNING_STATUS_LOCKED )
        {
            EPGE_DBG(("AppengTMSSignalLockCallback : Signal Locked"));
            /* No detail event structure for SIGNAL LOCK event */
            SendTMSEvent( TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK,
                        (uint8_t *)resp_buffer, (uint32_t) strlen(resp_buffer) );
        }
        else if( is_locked == TUNING_STATUS_NOT_LOCKED )
        {
            EPGE_DBG(("AppengTMSSignalLockCallback : No Signal"));
            /* No detail event structure for SIGNAL LOST event */
            SendTMSEvent( TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOST,
                        (uint8_t *)resp_buffer, (uint32_t) strlen(resp_buffer) );
        }

        snprintf((char *)tuner_id_str, VWS_TEMP_STRING_LENGTH_8B, "%u", tuner_id);

        if (!SYSTEM_STATUS_IS_OK(AppengTMSSignalLockMapTunerStatus(is_locked, tuning_stat_str)))
        {
             EPGE_ERROR_DBG(("AppengTMSSignalLockMapTunerStatus failed"));
        }
        else
        {
            do
            {
                if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
                {
                    EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
                    break;
                }

                if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
                {
                    EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
                    break;
                }

                if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                    "id", (const char*) tuner_id_str))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add id"));
                    break;
                }

                if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                    "lockStatus", tuning_stat_str))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add lockStatus"));
                    break;
                }

                if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
                {
                    EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
                    break;
                }

                EPGE_DBG(("AppengTMSSignalLockCallback : JSON Output : => [%s]\n", json_resp.buffer));

                SendTMSEvent( TMS_MSG_TARGET_ID_SIGNAL_STATUS,
                            (uint8_t *)json_resp.buffer, json_resp.offset);
            }while(0);

            VWS_JSON_Context_Term(&json_resp);
        }
    }
    else
    {
         EPGE_ERROR_DBG(("Ref_Notification_FrameNotificationJSONResp  -> Failed"));
    }
    EPGE_EXIT_DBG(("AppengTMSSignalLockCallback"));

    return;
}
#else
static void AppengTMSSignalLockCallback(_in_ USHORT tuner_id,
        _in_ USHORT is_locked)
{
    VWS_JSON_Context_t json_resp = {0};
    UBYTE tuner_id_str[VWS_TEMP_STRING_LENGTH_8B] = {0};
    UBYTE tuning_stat_str[VWS_TEMP_STRING_LENGTH_16B] = {0};

    EPGE_ENTRY_DBG(("AppengTMSSignalLockCallback"));

    EPGE_DBG(("AppengTMSSignalLockCallback : Tuner ID [%d], Locked Status [%d] ", tuner_id, is_locked));

    snprintf((char *)tuner_id_str, VWS_TEMP_STRING_LENGTH_8B, "%u", tuner_id);
    if (!SYSTEM_STATUS_IS_OK(AppengTMSSignalLockMapTunerStatus(is_locked, tuning_stat_str)))
    {
         EPGE_ERROR_DBG(("AppengTMSSignalLockMapTunerStatus failed"));
    }
    else
    {
        do
        {
            if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
            {
                EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
                break;
            }

            if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
            {
                EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
                break;
            }

            if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                "id", (const char*) tuner_id_str))
            {
                EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add id"));
                break;
            }

            if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                "lockStatus", tuning_stat_str))
            {
                EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add lockStatus"));
                break;
            }

            if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
            {
                EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
                break;
            }

            EPGE_DBG(("AppengTMSSignalLockCallback : JSON Output : => [%s]\n", json_resp.buffer));

            SendTMSEvent( TMS_MSG_TARGET_ID_SIGNAL_STATUS,
                        (uint8_t *)json_resp.buffer, json_resp.offset);
        }while(0);

        VWS_JSON_Context_Term(&json_resp);
    }
    EPGE_EXIT_DBG(("AppengTMSSignalLockCallback"));

    return;
}

static void SignalLockJsonResponseCB(uint16_t function_id, USHORT context_id)
{
    VWS_JSON_Context_t json_resp = {0};

    EPGE_ENTRY_DBG(("SignalLockJsonResponseCB"));

    EPGE_DBG(("SignalLockJsonResponseCB : function_id [%d], context_id [%d] ", function_id, context_id));
    do
    {
        if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(&json_resp,
                NOTIFY_MSG_JSON_CONTEXT_ID, context_id))
        {
            EPGE_ERROR_DBG(("VWS_Format_Uint32_Property_To_JSON -> Failed to Add context_id"));
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
        {
            EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        EPGE_DBG(("SignalLockJsonResponseCB : JSON Output : => [%s]\n", json_resp.buffer));

        SendTMSEvent(function_id, (uint8_t *)json_resp.buffer, json_resp.offset);

    }while(0);

    VWS_JSON_Context_Term(&json_resp);
}

static void AppengTMSSignalLockExCallback(SIGNAL_LOCK_INFO * signal_lock_info)
{

    EPGE_ENTRY_DBG(("AppengTMSSignalLockExCallback"));

    if (signal_lock_info != NULL)
    {
        EPGE_DBG(("AppengTMSSignalLockExCallback : tuning_status [%d], context_id [%d]",
                            signal_lock_info->tuning_status, signal_lock_info->context_id));

        if (signal_lock_info->tuning_status == TUNING_STATUS_LOCKED)
        {
            EPGE_DBG(("AppengTMSSignalLockExCallback : Signal Locked"));
            SignalLockJsonResponseCB(TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK, signal_lock_info->context_id);
        }
        else if (signal_lock_info->tuning_status == TUNING_STATUS_NOT_LOCKED)
        {
            EPGE_DBG(("AppengTMSSignalLockExCallback : Signal Not Locked"));
            SignalLockJsonResponseCB(TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOST, signal_lock_info->context_id);
        }
        else
        {
            EPGE_ERROR_DBG(("AppengTMSSignalLockExCallback -> FAIL un-supported tuning_status"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("AppengTMSSignalLockExCallback -> FAIL signal_lock_info NULL"));
    }
    EPGE_EXIT_DBG(("AppengTMSSignalLockExCallback"));
}

#endif

static void AppengTMSOfsNetworkStatusCallback( ULONG event, void *payload, UBYTE payload_size)
{
    PL_OFS_COMM_LINK_STATUS *pl = (PL_OFS_COMM_LINK_STATUS*)payload;

    EPGE_ENTRY_DBG(("AppengTMSOfsNetworkStatusCallback"));
    EPGE_DBG(("AppengTMSOfsNetworkStatusCallback : Event [%d]", event));

    switch(event)
    {
        case EV_OFS_COMM_LINK_STATUS:
        {
            EPGE_DBG(("AppengTMSOfsNetworkStatusCallback -> Link status event received"));

            if (pl->conx_state==MODEM_IS_CONNECTED)
            {
                NetworkStatusJsonResponseCB(IP_IF_ETHERNET, NetworkStatus[NW_INTERFACE_CABLE_PLUGGED_ID]);
                EPGE_DBG(("AppengTMSOfsNetworkStatusCallback -> MODEM_IS_CONNECTED"));
            }
            else if (pl->conx_state==MODEM_NOT_CONNECTED)
            {
                /* CABLE UNPLUGGED status */
                NetworkStatusJsonResponseCB(IP_IF_ETHERNET, NetworkStatus[NW_INTERFACE_CABLE_UNPLUGGED_ID]);
                EPGE_DBG(("AppengTMSOfsNetworkStatusCallback -> MODEM_NOT_CONNECTED"));
            }
            else
            {
                /* ERROR */
                NetworkStatusJsonResponseCB(IP_IF_ETHERNET, NetworkStatus[NW_INTERFACE_FAILURE_ID]);
                EPGE_DBG(("AppengTMSOfsNetworkStatusCallback -> MODEM_ERROR"));
            }
        }
        break;

        default:
        {
            EPGE_ERROR_DBG(("AppengTMSOfsNetworkStatusCallback -> Event not found"));
        }
        break;
    }

    EPGE_EXIT_DBG(("AppengTMSOfsNetworkStatusCallback"));

    return;
}

#ifdef ALIGN_WITH_OVP
static void VWSNWMStateUpdateCB( VWS_NWM_CONN_STATUS status, VWS_NWM_CONN_ERROR_INFO * error_info)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS  ret_status = VWS_STATUS_OK;
#ifdef FEATURE_WIFI_CLIENT_SUPPORT
    WIFI_GET_AP_INFO_EX wifi_ap_info = {{ 0 }};
    WIFI_AP             connected_ap_info = {{0}};
    UBYTE device_handle = INVALID_WIFI_DEVICE_HANDLE;
#endif
    STATUS wifi_status = ERROR;
    char signal_buf[16]={0};

    EPGE_ENTRY_DBG(("VWSNWMStateUpdateCB"));

    EPGE_DBG(("VWSNWMStateUpdateCB: connection status[%d]", status));

    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

#ifdef FEATURE_WIFI_CLIENT_SUPPORT
        if(ENGAPIWifiIsConnected() == TRUE)
        {
            device_handle = ENGAPIWifiGetWifiDeviceHandle();
            if(device_handle != INVALID_WIFI_DEVICE_HANDLE)
            {
                if ((Client_GetWifiAPInfoWithoutMacDependency() == FALSE) &&
                    (OK == ENGAPIWifiGetConnectedAPInfo(device_handle, &connected_ap_info)))
                {
                    memcpy_s((UBYTE *)wifi_ap_info.mac_addr,WIFI_MAC_ADDR_MAX_LENGTH, connected_ap_info.mac_address, sizeof(connected_ap_info.mac_address));
                }

                wifi_status = ENGAPIWifiGetAccessPointInfo(device_handle, &wifi_ap_info);
                EPGE_DBG(("ENGAPIWifiGetCurrentAccessPointInfo wifi_status:%d",wifi_status));
            }

            EPGE_DBG(("current wifi strength:%d uuid:%s wifi_status:%d ",wifi_ap_info.ap_info_ex.rx_signal_strength, wifi_ap_info.ap_info_ex.wps_info.wps_registrar.uuid, wifi_status));
        }


        if(wifi_status == OK)
        {
            sprintf(signal_buf,"%d",wifi_ap_info.ap_info_ex.rx_signal_strength);
            VWS_Format_String_Property_To_JSON(&json_resp, "signal",(const char*)signal_buf);
        }
        else
        {
            VWS_Format_String_Property_To_JSON(&json_resp, "signal",(const char*)"none");
        }

#endif

        if(status == VWS_NWM_CONN_STATUS_CONNECTED)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, "state", "CONNECTED" );

            if(NULL != error_info)
            {
                if(error_info->is_wrm_exit == TRUE)
                {
                    VWS_Format_String_Property_To_JSON(&json_resp, "from_waiting_room", "true");
                }
                else
                {
                    VWS_Format_String_Property_To_JSON(&json_resp, "from_waiting_room", "false");
                }
            }
        }
        else if(status == VWS_NWM_CONN_STATUS_CONNECTION_POSSIBLE)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, "state", "CONNECTION_POSSIBLE");
        }
        else
        {
            VWS_Format_String_Property_To_JSON(&json_resp, "state", "DISCONNECTED" );
            if(NULL != error_info)
            {
                VWS_Format_String_Property_To_JSON(&json_resp, "reason",(const char*)error_info->error_code);
                VWS_Format_String_Property_To_JSON(&json_resp, "error_detail",(const char*)error_info->error_detail);
                VWS_Format_String_Property_To_JSON(&json_resp, "url",(const char*)error_info->urlbuf);
                if(error_info->error_id > 0)
                {
                    VWS_Format_Uint32_Property_To_JSON(&json_resp, "error_id",error_info->error_id);
                }

                if(error_info->nw_error_update == TRUE)
                {
                    VWS_Format_String_Property_To_JSON(&json_resp, "error_update", "true");
                }
                else
                {
                    VWS_Format_String_Property_To_JSON(&json_resp, "error_update", "false");
                }

                if(error_info->is_wifi_auto_connect_applicable == TRUE)
                {
                    VWS_Format_String_Property_To_JSON(&json_resp, APPENG_TMS_WIFI_AUTO_CONNECT_APPLICABLE, "true");
                }
                else
                {
                    VWS_Format_String_Property_To_JSON(&json_resp, APPENG_TMS_WIFI_AUTO_CONNECT_APPLICABLE, "false");
                }

                if (error_info->max_backoff_time_reached == TRUE)
                {
                    VWS_Format_String_Property_To_JSON(&json_resp, APPENG_TMS_MAX_BACKOFF_TIME_REACHED, "true");
                }
                else
                {
                    VWS_Format_String_Property_To_JSON(&json_resp, APPENG_TMS_MAX_BACKOFF_TIME_REACHED, "false");
                }

                if(error_info->in_waiting_room == TRUE)
                {
                    VWS_Format_Uint32_Property_To_JSON(&json_resp, "waiting_room_timeout", error_info->retry_timeout);
                    VWS_Format_String_Property_To_JSON(&json_resp, "in_waiting_room", "true");

                    if (error_info->waiting_room_precheck == TRUE)
                    {
                        VWS_Format_String_Property_To_JSON(&json_resp, "waiting_room_precheck", "true");
                    }
                }
                else
                {
                    VWS_Format_Uint32_Property_To_JSON(&json_resp, "retry_timeout", error_info->retry_timeout);
                    VWS_Format_String_Property_To_JSON(&json_resp, "in_waiting_room", "false");
                }
            }
        }
        VWS_JSON_EndObject(&json_resp);

        EPGE_DBG(("NetworkStatusJsonResponseCB : JSON Output : => [%s]\n", json_resp.buffer));

        if( ret_status == VWS_STATUS_OK )
        {
            SendTMSEvent( TMS_MSG_TARGET_ID_NWM_STATE_UPDATE,
                    (uint8_t *)json_resp.buffer, json_resp.offset );
        }

    }while(0);

    VWS_JSON_Context_Term(&json_resp);

    return;
}

/* The VWSNWMConnectToCloudNotificationCB is to remind user to move to connected mode for better viewing experience
   The notification will be sent as per the frequency set in the configuration file. */
static void VWSNWMConnectToCloudNotificationCB(void)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS  ret_status = VWS_STATUS_OK;

    EPGE_ENTRY_DBG(("VWSNWMConnectToCloudNotificationCB"));

    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        VWS_Format_String_Property_To_JSON(&json_resp, "state", "CTC_NOTIFICATION" );

        VWS_JSON_EndObject(&json_resp);

        EPGE_DBG(("VWSNWMConnectToCloudNotificationCB : JSON Output : => [%s]\n", json_resp.buffer));

        if( ret_status == VWS_STATUS_OK )
        {
            SendTMSEvent( TMS_MSG_TARGET_ID_NWM_STATE_UPDATE,
                    (uint8_t *)json_resp.buffer, json_resp.offset );
        }
    }while(0);

    VWS_JSON_Context_Term(&json_resp);

    return;
}
#endif /* ALIGN_WITH_OVP */

static void NetworkStatusJsonResponseCB(uint32_t intf_id, char *intf_status )
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS   ret_status;

    EPGE_ENTRY_DBG(("NetworkStatusJsonResponseCB"));
    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        VWS_Format_Uint32_Property_To_JSON(&json_resp, "interfaceID", intf_id);
        VWS_Format_String_Property_To_JSON(&json_resp, "state", intf_status );
        VWS_JSON_EndObject(&json_resp);
    }while(0);

    EPGE_DBG(("NetworkStatusJsonResponseCB : JSON Output : => [%s]\n", json_resp.buffer));

    if( ret_status == VWS_STATUS_OK )
    {
        /* For fixing Warning Type - [[-Wpointer-sign]] */
#ifdef  ENABLE_LP64_SUPPORT
        SendTMSEvent( TMS_MSG_TARGET_ID_NETWORK_STATUS,
                        (uint8_t *)json_resp.buffer, json_resp.offset );
        #else
        SendTMSEvent( TMS_MSG_TARGET_ID_NETWORK_STATUS,
                        json_resp.buffer, json_resp.offset );
#endif /* ENABLE_LP64_SUPPORT */
    }

    VWS_JSON_Context_Term(&json_resp);
    /* For fixing Warning Type - [[-Wreturn-type]] */
     #ifdef  ENABLE_LP64_SUPPORT
        return ret_status;
     #else
       return;
     #endif /* ENABLE_LP64_SUPPORT */
}

static void AppengTMSData2IRDCallback(_in_ UBYTE act_item)
{
    SYSTEM_STATUS   ret_status = VWS_STATUS_OK;
    ULONG           action = (ULONG)act_item;
    VWS_JSON_Context_t json_resp = {0};
    LOCATOR service_loc = {0};
    STATUS status = ERROR;
    UBYTE  temp_str[VWS_TEMP_STRING_LENGTH_256B] = {0};

    EPGE_ENTRY_DBG(("AppengTMSData2IRDCallback"));

    do
    {
        if(act_item >= (sizeof(msg_actions)/sizeof(msg_actions[0])))
        {
            EPGE_ERROR_DBG(("parameter invaild"));
            break;
        }

        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_FIELD_MSG_ACTION, msg_actions[act_item]);
        if (act_item == DATA2IRD_NCP_FORCE_TUNE)
        {
            VWS_JSON_AddItem(&json_resp, NOTIFY_MSG_JSON_FIELD_PAYLOAD_STR);
            ret_status = VWS_JSON_StartObject(&json_resp);
            if( ret_status != VWS_STATUS_OK )
            {
                EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
                break;
            }
            VWS_JSON_AddItem(&json_resp, NOTIFY_MSG_JSON_FIELD_CHANNEL_ID_STR);


            status = ENGForceTune_GetForceTuneLocator(&service_loc);
            if(status != OK)
            {
                EPGE_ERROR_DBG(("ENGForceTune_GetForceTuneLocator -> Failed"));
                break;
            }
            sprintf((char*)temp_str, "dvb://%x.%x.%x", service_loc.loc.srv_ref.original_network_id,
                service_loc.loc.srv_ref.transport_stream_id,
                service_loc.loc.srv_ref.service_id);
            VWS_JSON_AddString(&json_resp, temp_str);
            /*Clear force tune service locator*/
            ENGForceTune_ClearForceTuneLocator();

            VWS_JSON_EndObject(&json_resp);
        }

        VWS_JSON_EndObject(&json_resp);
    }while(0);

    if( ret_status == VWS_STATUS_OK )
    {
        EPGE_DBG((" DATA2IRD in JSON [%s] \n", json_resp.buffer));

        SendTMSEvent(TMS_MSG_TARGET_ID_GENERIC_MSG, (uint8_t *)json_resp.buffer, json_resp.offset);
    }

    VWS_JSON_Context_Term(&json_resp);
    EPGE_EXIT_DBG(("AppengTMSData2IRDCallback"));
    return;
}

static STATUS AppengTMSUserMonitoringCallback(_in_ UBYTE act_item)
{
    SYSTEM_STATUS   ret_status = VWS_STATUS_OK;
    ULONG           action = (ULONG)act_item;
    VWS_JSON_Context_t json_resp = {0};
    BOOLEAN         blockAllServices = (1 == act_item)?1:0;

    EPGE_ENTRY_DBG(("AppengTMSUserMonitoringCallback"));

    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_FIELD_MSG_ACTION, msg_actions[1]);
        VWS_JSON_AddItem(&json_resp, NOTIFY_MSG_JSON_FIELD_PAYLOAD_STR);

        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        VWS_JSON_AddItem(&json_resp, NOTIFY_MSG_JSON_FIELD_BLOCK_ALL_SERVICE_STR);

        VWS_JSON_AddBool(&json_resp, blockAllServices);
        VWS_JSON_EndObject(&json_resp);

        VWS_JSON_EndObject(&json_resp);
    }while(0);

    if( ret_status == VWS_STATUS_OK )
    {
        EPGE_DBG((" AppengTMSUserMonitoringCallback in JSON [%s] \n", json_resp.buffer));

        SendTMSEvent(TMS_MSG_TARGET_ID_GENERIC_MSG, (uint8_t *)json_resp.buffer, json_resp.offset);
    }

    VWS_JSON_Context_Term(&json_resp);
    EPGE_EXIT_DBG(("AppengTMSUserMonitoringCallback"));
    return ret_status;
}


#ifdef ENABLE_RNC_REF_SCHEMA_SUPPORT
/* REF Schema support for CA status notification to the client.*/
static void AppengTMSCAStatusCallback(_in_ USHORT context_id, _in_ ULONG msgnumber)
{
    EPGE_ENTRY_DBG(("AppengTMSCAStatusCallback"));

    EPGE_DBG(("AppengTMSCAStatusCallback : context_id[%d] msgnumber [%ld] \n",
        context_id, msgnumber));

    if ( APP_CA_MSG_OVER_AIR_OSD == msgnumber )
    {
         AppengTMSCAMsgResponse(TMS_MSG_TARGET_ID_CA_STATUS_DISPLAY_MESSAGE, context_id, msgnumber);
    }
    else
    {
        char resp_buffer[JSON_RESP_BUFFER_SIZE]={0};
        SYSTEM_STATUS ret_status = VWS_STATUS_OK;
        if( SYSTEM_STATUS_IS_OK(ret_status = Ref_Notification_FrameNotificationJSONResp(&resp_buffer)))
        {
            EPGE_DBG((" CA msg in JSON [%s] \n", resp_buffer));
            SendTMSEvent( TMS_MSG_TARGET_ID_CA_STATUS_OSD_MESSAGE,
                  (uint8_t *)resp_buffer,(uint32_t)strlen(resp_buffer));
        }
        else
        {
            EPGE_DBG(("Ref_Notification_FrameNotificationJSONResp  -> Failed"));
        }
    }

    EPGE_EXIT_DBG(("AppengTMSCAStatusCallback"));
    return;
}

#else
static void AppengTMSCAStatusCallback(_in_ USHORT context_id, _in_ ULONG msgnumber)
{
    DEPLOYMENT_MODE deployment_mode = DEPLOYMENT_MODE_INVALID;

    EPGE_ENTRY_DBG(("AppengTMSCAStatusCallback"));

    deployment_mode = ENGAPIStorageGetDeploymentMode();
    EPGE_DBG(("AppengTMSCAStatusCallback : deployment_mode %d, msgnumber: %d", deployment_mode, msgnumber));

    if((deployment_mode == DEPLOYMENT_MODE_UNICAST) &&
        (msgnumber != APP_CA_MSG_INSERT_CARD &&
         msgnumber != APP_CA_MSG_CARD_INVALID &&
         msgnumber != APP_CA_MSG_CLEAR))
    {
        EPGE_DBG(("AppengTMSCAStatusCallback : Not sending CA OSD notification for msgnumber %d", msgnumber));
    }
    else
    {
        AppengTMSCAMsgResponse(TMS_MSG_TARGET_ID_CA_STATUS_OSD_MESSAGE, context_id, msgnumber);
    }

    EPGE_EXIT_DBG(("AppengTMSCAStatusCallback"));
    return;
}

#endif

static void AppengTMSCASystemCallback(VG_STATUS_EVENT_TYPE event_type, USHORT notification_event, const void* payload)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    VWS_JSON_Context_t json_resp = {0};
    BOOLEAN         is_authorized = FALSE;
    const PL_CA_CARD_CONFIG_EX* card_config_payload = NULL;
    bool is_card_paired = true;
    TMS_MSG_TARGET_ID tms_target_id = TMS_MSG_TARGET_ID_NULL;
    EPGE_ENTRY_DBG(("AppengTMSCASystemCallback"));

    EPGE_DBG(("AppengTMSCASystemCallback : event_type = %d notification_event = %d\n", event_type, notification_event));

#ifdef FEATURE_REF_API_SUPPORT
    do
    {
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_resp)))
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_resp)))
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }
        switch(notification_event)
        {
            case CA_SYSTEM_NOTIFICATION_XTV_SUBSCRIPTION_BIT_MODIFIED:
                tms_target_id = TMS_MSG_TARGET_ID_CA_SYSTEM_XTV_SUBSCRIPTION_BIT_MODIFIED;
                if(!SYSTEM_STATUS_IS_OK(status = VWSS_Ref_Devices_GetSmartCardInfo(&json_resp)))
                {
                    EPGE_DBG(("VWSS_Ref_Devices_GetSmartCardInfo -> Failed"));
                    break;
                }
                break;

            case CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX:
                tms_target_id = TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX;
                if(OK == ENGAPIVideoguardGetCardAuthorisationStatus((UBYTE*)&is_authorized))
                {
                    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(&json_resp,
                                             JSON_REF_DEVICE_STATUS_CARD_AUTH_FLAG, is_authorized)))
                    {
                        EPGE_ERROR_DBG(("VWS_Format_Bool_Property_To_JSON for smartCardAuthFlag failed.."));
                    }
                }

                /* Parse Card Pairing Info from Card Config data and notify */
                if(NULL != payload)
                {
                    card_config_payload = (const PL_CA_CARD_CONFIG_EX *)payload;
                    /* 0x00 - card not paired, Otherwise card paired */
                    if(CA_CARD_NOT_PAIRED == card_config_payload->card_config.card_info.card_paired)
                    {
                        is_card_paired = false;
                    }
                    if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(&json_resp,
                                             JSON_REF_DEVICE_STATUS_CARD_PAIRED_FLAG, is_card_paired)))
                    {
                        EPGE_ERROR_DBG(("VWS_Format_Bool_Property_To_JSON for smartCardPairedFlag failed.."));
                    }
                }
                break;
           case CA_SYSTEM_NOTIFICATION_PERSONAL_BIT_MODIFIED:
                tms_target_id = TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_PERSONAL_BIT_MODIFIED;
                EPGE_DBG(("TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_PERSONAL_BIT_MODIFIED"));
                if(!SYSTEM_STATUS_IS_OK(status = VWSS_Ref_Devices_GetCaPersonalBitsInfo(&json_resp)))
                {
                    EPGE_DBG(("VWSS_Ref_Devices_GetCaPersonalBitsInfo -> Failed"));
                    break;
                }
                break;
            default:
                EPGE_ERROR_DBG(("Invalid notification_event [%d]!!!", notification_event));
                break;
        }
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_resp)))
        {
            EPGE_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }
    }while(0);
#endif

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        EPGE_DBG(("AppengTMSCASystemCallback : Framing JSON Response Failed status = %d\n", status));
    }
    else if (event_type == VG_EVENT_TYPE_CA_SYSTEM_STATUS)
    {
        EPGE_DBG(("AppengTMSCASystemCallback : JSON Output : => [%s]\n", json_resp.buffer));
        if (tms_target_id != TMS_MSG_TARGET_ID_NULL)
        {
            EPGE_DBG(("AppengTMSCASystemCallback : calling SendTMSEvent for tms_target_id[0x%x]", tms_target_id));
            SendTMSEvent(tms_target_id, (uint8_t *)json_resp.buffer, json_resp.offset);
        }
    }
    VWS_JSON_Context_Term(&json_resp);

    EPGE_EXIT_DBG(("AppengTMSCASystemCallback"));
    return;
}

static void AppengTMSCAMsgResponse(uint16_t functionID, _in_ USHORT context_id, _in_ ULONG msgnumber)
{
    VWS_JSON_Context_t json_resp = {0};
    char ca_txt_message[APP_CA_EXTENDED_MSG_TEXT_MAX_SIZE] = {0};
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;

    EPGE_ENTRY_DBG(("AppengTMSCAMsgResponse"));

    EPGE_DBG(("AppengTMSCAMsgResponse : context_id[%d] msgnumber [%ld] \n",
        context_id, msgnumber));

    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_FIELD_ID, msgnumber);
        if (APP_CA_MSG_OVER_AIR_OSD == msgnumber)
        {
            ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber(
                            APP_CA_MSG_OVER_AIR_OSD,
                            (UBYTE *)ca_txt_message);
        }

        VWS_Format_DvbString_Property_To_JSON_Ex(&json_resp, NOTIFY_MSG_JSON_FIELD_TXT_MESSAGE, ca_txt_message);

        ret_status = VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_CONTEXT_ID, context_id);
        if(ret_status != VWS_STATUS_OK)
        {
            EPGE_DBG(("VWS_Format_Uint32_Property_To_JSON -> Failed to Add context_id"));
            break;
        }
        VWS_JSON_EndObject(&json_resp);
    }while(0);

    if( ret_status == VWS_STATUS_OK )
    {
        EPGE_DBG((" CA msg in JSON [%s] \n", json_resp.buffer));

        SendTMSEvent(functionID, (uint8_t *)json_resp.buffer, json_resp.offset);
    }

    VWS_JSON_Context_Term(&json_resp);
    EPGE_EXIT_DBG(("AppengTMSCAMsgResponse"));
    return;
}

#if defined(FEATURE_IP_SUPPORT) && defined(FEATURE_REF_API_SUPPORT)
static void SPTMSPingStatusCallback(PING_HANDLE handle,
                            ULONG round_trip_time,
                            PING_STATUS ping_status,
                            PING_ERROR_CODE error_code)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;

    EPGE_ENTRY_DBG(("SPTMSPingStatusCallback"));
    EPGE_DBG(("SPTMSPingStatusCallback : handle [%ld] \n", handle));

    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);

        ret_status |= VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_FIELD_PING_HANDLE, handle);
        ret_status |= VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_FIELD_PING_ROUND_TIME, round_trip_time);
        ret_status |= VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_FIELD_PING_STATUS, ping_status);
        ret_status |= VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_FIELD_PING_ERROR, error_code);

        ret_status |= VWS_JSON_EndObject(&json_resp);
    }while(0);

    if( ret_status == VWS_STATUS_OK )
    {
        EPGE_DBG(("SPTMSPingStatusCallback: PING STATUS msg in JSON [%s] \n", json_resp.buffer));
        SendTMSEvent( TMS_MSG_TARGET_ID_DEVICE_PING_STATUS,
                        (uint8_t *)json_resp.buffer, json_resp.offset );
    }

    VWS_JSON_Context_Term(&json_resp);
    EPGE_EXIT_DBG(("SPTMSPingStatusCallback"));
    return;

}
#endif /* FEATURE_IP_SUPPORT && FEATURE_REF_API_SUPPORT */

#ifdef FEATURE_HDSUPPORT
static void AppengTMSHdcpStatusCallback(ULONG msgnumber, UBYTE *content_id, UBYTE *content_type)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;

    EPGE_ENTRY_DBG(("AppengTMSHdcpStatusCallback"));
    EPGE_DBG(("AppengTMSHdcpStatusCallback : msgnumber [%ld] \n", msgnumber));

    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_FIELD_HDCP_STATUS, msgnumber);

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_FIELD_TXT_MESSAGE, "HDCP OSD Message");

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_FIELD_CONTENT_ID, (const char*)content_id);

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_FIELD_CONTENT_TYPE, (const char*)content_type);

        VWS_JSON_EndObject(&json_resp);
    }while(0);

    if( ret_status == VWS_STATUS_OK )
    {
        EPGE_DBG((" HDCP msg in JSON [%s] \n", json_resp.buffer));

        SendTMSEvent( TMS_MSG_TARGET_ID_DEVICE_HDCP_STATUS,
                        (uint8_t *)json_resp.buffer, json_resp.offset );
    }

    VWS_JSON_Context_Term(&json_resp);
    EPGE_EXIT_DBG(("AppengTMSHdcpStatusCallback"));
    return;
}
#endif /* FEATURE_HDSUPPORT */

static STATUS  AppengTMSInteractiveStatusCallback(_in_ uint8_t* app_url)
{
    EPGE_ENTRY_DBG(("AppengTMSCAStatusCallback"));

    EPGE_DBG(("AppengTMSCAStatusCallback : application URL %s ",app_url));

    SendTMSEvent(TMS_MSG_TARGET_ID_INTERACTIVE_APP_AVAILABLE,(uint8_t*)app_url,(strlen((char*)app_url)+1));
    return OK;
}

#if defined(FEATURE_AUTO_STANDBY) && defined(FEATURE_INFINITE_UX_SUPPORT)
static STATUS AppengTMSAutoStandbyEventCallback(UBYTE auto_stand_by_action)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS  ret_status = VWS_STATUS_OK;
    STATUS status = OK;

    EPGE_ENTRY_DBG(("AppengTMSAutoStandbyEventCallback"));

    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        if(auto_stand_by_action == DISPLAY_WARNING)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, "state", "DISPLAY_WARNING" );
        }
        else if(auto_stand_by_action == SWITCH_TO_STANDBY)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, "state", "SWITCH_TO_STANDBY" );
        }
        else if(auto_stand_by_action == REMOVE_WARNING)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, "state", "REMOVE_WARNING" );
        }
        VWS_JSON_EndObject(&json_resp);

        EPGE_DBG(("AppengTMSAutoStandbyEventCallback : JSON Output : => [%s]\n", json_resp.buffer));

        if( ret_status == VWS_STATUS_OK )
        {
            SendTMSEvent( TMS_MSG_TARGET_ID_AUTO_STANDBY_EVENTS,
            (uint8_t *)json_resp.buffer, json_resp.offset );
        }

    }while(0);

    VWS_JSON_Context_Term(&json_resp);

    if( ret_status != VWS_STATUS_OK )
    {
        status = NOT_OK;
    }

    return status;
}
#endif /* FEATURE_AUTO_STANDBY && FEATURE_INFINITE_UX_SUPPORT */

#ifdef FEATURE_AUTO_STANDBY_REBOOT
/*********************************************************************
 *
 *  Function Name : AppengTMSCEScheduleRebootEventCallback
 *
 *  Description   : Callback function to handle schedule reboot confirmation
 *                  notification and send TMS event
 *
 *  Parameters    : reboot_state - Current state of reboot process
 *
 *  Returns       : STATUS - OK on success, ERROR on failure
 ********************************************************************/
static STATUS AppengTMSCEScheduleRebootEventCallback(CE_SCHEDULE_REBOOT_EVENT reboot_state)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;
    STATUS status = OK;
    const char *reboot_state_str = NULL;

    EPGE_ENTRY_DBG(("AppengTMSCEScheduleRebootEventCallback"));

    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if (ret_status != VWS_STATUS_OK)
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if (ret_status != VWS_STATUS_OK)
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        /* Convert reboot_state to string */
        if (reboot_state == CE_SCHEDULE_REBOOT_EVENT_AWAITING_CONFIRMATION)
        {
            reboot_state_str = NOTIFY_MSG_JSON_STR_CE_SCHEDULE_REBOOT_AWAITING_CONFIRMATION;
        }
        else
        {
            reboot_state_str = NOTIFY_MSG_JSON_STR_CE_SCHEDULE_REBOOT_UNKNOWN;
        }

        /* Add CEScheduleReboot to JSON */
        ret_status = VWS_Format_String_Property_To_JSON(&json_resp, 
                                          NOTIFY_MSG_JSON_CE_SCHEDULE_REBOOT, 
                                          reboot_state_str);
        if (ret_status != VWS_STATUS_OK)
        {
            EPGE_DBG(("VWS_Format_String_Property_To_JSON -> Failed"));
            break;
        }

        ret_status = VWS_JSON_EndObject(&json_resp);
        if (ret_status != VWS_STATUS_OK)
        {
            EPGE_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        EPGE_DBG(("AppengTMSCEScheduleRebootEventCallback: JSON => [%s]",
                  json_resp.buffer));

        status = SendTMSEvent(TMS_MSG_TARGET_ID_CE_SCHEDULE_REBOOT_CONFIRMATION,
                    (uint8_t *)json_resp.buffer, json_resp.offset);
        if (status != OK)
        {
            EPGE_DBG(("SendTMSEvent -> Failed"));
        }

    } while (0);

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_resp))
    {
        EPGE_ERROR_DBG(("VWS_JSON_Context_Term Failed"));
    }

    if (ret_status != VWS_STATUS_OK)
    {
        status = ERROR;
    }

    EPGE_EXIT_DBG(("AppengTMSCEScheduleRebootEventCallback"));
    return status;
}
#endif /* FEATURE_AUTO_STANDBY_REBOOT */

static STATUS AppengTMSDownloadSnoozeStatusCallback(UBYTE *snooze_status)
{
    EPGE_ENTRY_DBG(("AppengTMSDownloadSnoozeStatusCallback"));

    EPGE_DBG(("AppengTMSDownloadSnoozeStatusCallback : status %s ", snooze_status));

    SendTMSEvent(TMS_MSG_TARGET_ID_DOWNLOAD_SNOOZE_STATUS,(uint8_t*)snooze_status, (strnlen_s((const char*)snooze_status, (size_t)DOWNLOAD_SNOOZE_STATUS_MAX_LENGTH)+1));
    return OK;
}

#if defined(FEATURE_BLUETOOTH)
static void AppengTMSBluetoothPairingStatusCallback(USHORT adapter_id, ULONG request_handle, ULONG pairing_status)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS  ret_status = VWS_STATUS_OK;

    EPGE_ENTRY_DBG(("AppengTMSBluetoothPairingStatusCallback"));

    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_HANDLE, request_handle);

        if(pairing_status == PAIRING_RESPONSE_OK)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "PAIRING_RESPONSE_OK" );
        }
        else if(pairing_status == PAIRING_RESPONSE_NOT_OK)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "PAIRING_RESPONSE_NOT_OK" );
        }
        else if(pairing_status == PAIRING_RESPONSE_TIMED_OUT)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "PAIRING_RESPONSE_TIMED_OUT" );
        }
        else if(pairing_status == PAIRING_RESPONSE_REQUEST_NOT_PROCESSED)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "PAIRING_RESPONSE_REQUEST_NOT_PROCESSED" );
        }

        VWS_JSON_EndObject(&json_resp);

        EPGE_DBG(("AppengTMSBluetoothPairingStatusCallback : JSON Output : => [%s]\n", json_resp.buffer));

        if( ret_status == VWS_STATUS_OK )
        {
            SendTMSEvent( TMS_MSG_TARGET_ID_BLUETOOTH_PAIRING_STATUS_EVENTS,
            (uint8_t *)json_resp.buffer, json_resp.offset );
        }

    }while(0);

    VWS_JSON_Context_Term(&json_resp);

    return;
}

static void AppengTMSBluetoothRemoveStatusCallback(UBYTE *device_address, ULONG remove_status)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS  ret_status = VWS_STATUS_OK;

    EPGE_ENTRY_DBG(("AppengTMSBluetoothRemoveStatusCallback"));
    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }
        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_DEVICE_ID,(const char*)device_address);

        if(remove_status == RESPONSE_OK)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "OK" );
        }
        else if(remove_status == RESPONSE_NOT_OK)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "NOT_OK" );
        }
        else if(remove_status == RESPONSE_TIMED_OUT)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "TIMED_OUT" );
        }
        else if(remove_status == RESPONSE_REQUEST_NOT_PROCESSED)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "REQUEST_NOT_PROCESSED" );
        }

        VWS_JSON_EndObject(&json_resp);

        EPGE_DBG(("AppengTMSBluetoothRemoveStatusCallback : JSON Output : => [%s]\n", json_resp.buffer));

        if( ret_status == VWS_STATUS_OK )
        {
            SendTMSEvent( TMS_MSG_TARGET_ID_BLUETOOTH_REMOVE_STATUS_EVENTS,(uint8_t *)json_resp.buffer, json_resp.offset );
        }
    }while(0);

    VWS_JSON_Context_Term(&json_resp);

    return;
}

static void AppengTMSBluetoothAutoConnectRequestCallback(BTM_REMOTE_DEVICE_INFO *device_info)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS  ret_status = VWS_STATUS_OK;

    EPGE_ENTRY_DBG(("AppengTMSBluetoothAutoConnectRequestCallback"));
    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_DEVICE_ID, (const char*)device_info->address);

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_DEVICE_NAME, (const char*)device_info->name);

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_FRIENDLY_NAME, (const char*)device_info->friendly_name);

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_ICON, (const char*)device_info->icon);

        VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_PAIRED, device_info->paired);

        VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_CONNECTED, device_info->connected);

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_APPEARANCE_TYPE, (const char*)device_info->appearance);

        VWS_JSON_EndObject(&json_resp);

        EPGE_DBG(("AppengTMSBluetoothAutoConnectRequestCallback : JSON Output : => [%s]\n", json_resp.buffer));

       if(ret_status == VWS_STATUS_OK )
        {
            SendTMSEvent( TMS_MSG_TARGET_ID_BLUETOOTH_AUTO_CONNECT_REQUEST_EVENTS,(uint8_t *)json_resp.buffer, json_resp.offset );
        }
    }while(0);
    VWS_JSON_Context_Term(&json_resp);
    return;
}

static void AppengTMSBluetoothConnectStatusCallback(UBYTE *device_address, ULONG connect_status)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS  ret_status = VWS_STATUS_OK;

    EPGE_ENTRY_DBG(("AppengTMSBluetoothConnectStatusCallback"));
    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }
        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_DEVICE_ID,(const char*)device_address);

        if(connect_status == RESPONSE_OK)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "OK" );
        }
        else if(connect_status == RESPONSE_NOT_OK)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "NOT_OK" );
        }
        else if(connect_status == RESPONSE_TIMED_OUT)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "TIMED_OUT" );
        }
        else if(connect_status == RESPONSE_REQUEST_NOT_PROCESSED)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "REQUEST_NOT_PROCESSED" );
        }

        VWS_JSON_EndObject(&json_resp);

        EPGE_DBG(("AppengTMSBluetoothConnectStatusCallback : JSON Output : => [%s]\n", json_resp.buffer));

        if( ret_status == VWS_STATUS_OK )
        {
            SendTMSEvent( TMS_MSG_TARGET_ID_BLUETOOTH_CONNECTION_STATUS_EVENTS,(uint8_t *)json_resp.buffer, json_resp.offset );
        }

    }while(0);
    VWS_JSON_Context_Term(&json_resp);

    return;
}

static void AppengTMSBluetoothDisconnectStatusCallback(UBYTE *device_address, ULONG connect_status)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS  ret_status = VWS_STATUS_OK;

    EPGE_ENTRY_DBG(("AppengTMSBluetoothDisconnectStatusCallback"));
    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }
        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_DEVICE_ID,(const char*)device_address);

        if(connect_status == RESPONSE_OK)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "OK" );
        }
        else if(connect_status == RESPONSE_NOT_OK)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "NOT_OK" );
        }
        else if(connect_status == RESPONSE_TIMED_OUT)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "TIMED_OUT" );
        }
        else if(connect_status == RESPONSE_REQUEST_NOT_PROCESSED)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "REQUEST_NOT_PROCESSED" );
        }

        VWS_JSON_EndObject(&json_resp);

        EPGE_DBG(("AppengTMSBluetoothDisconnectStatusCallback : JSON Output : => [%s]\n", json_resp.buffer));

        if( ret_status == VWS_STATUS_OK )
        {
            SendTMSEvent( TMS_MSG_TARGET_ID_BLUETOOTH_DISCONNECTION_STATUS_EVENTS,(uint8_t *)json_resp.buffer, json_resp.offset );
        }
    }while(0);
    VWS_JSON_Context_Term(&json_resp);

    return;
}


static void AppengTMSBluetoothDiscoveryUpdateCallback(BTM_PL_DISCOVERY_UPDATE_STATUS *updateData)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS  ret_status = VWS_STATUS_OK;

    EPGE_ENTRY_DBG(("AppengTMSBluetoothDiscoveryUpdateCallback"));

    EPGE_DBG(("[%s]... Address = %s\n name = %s\n friendly_name = %s\n icon = %s\n Paired = %d\n Connected = %d\n",
                     updateData->address, updateData->name, updateData->friendly_name, updateData->icon, updateData->paired, updateData->connected));

    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_DEVICE_ID, (const char*)updateData->address);

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_DEVICE_NAME, (const char*)updateData->name);

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_FRIENDLY_NAME, (const char*)updateData->friendly_name);

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_ICON, (const char*)updateData->icon);

        VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_PAIRED, updateData->paired);

        VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_CONNECTED, updateData->connected);

        VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_APPEARANCE_TYPE, (const char*)updateData->appearance);

        VWS_JSON_EndObject(&json_resp);

        EPGE_DBG(("AppengTMSBluetoothDiscoveryUpdateCallback : JSON Output : => [%s]\n", json_resp.buffer));

        if( ret_status == VWS_STATUS_OK )
        {
            SendTMSEvent( TMS_MSG_TARGET_ID_BLUETOOTH_DEVICE_DISCOVERY_UPDATE_EVENTS,
                     (uint8_t *)json_resp.buffer, json_resp.offset );
        }
    }while(0);

    VWS_JSON_Context_Term(&json_resp);

    return;

}

static void AppengTMSBluetoothScanningStatusCallback(ULONG scan_id, ULONG scanning_status, ULONG num_scanned_devices)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS  ret_status = VWS_STATUS_OK;

    EPGE_ENTRY_DBG(("AppengTMSBluetoothScanningStatusCallback"));

    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_SCAN_ID, scan_id);

        if(scanning_status == SCAN_STARTED)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "SCAN_STARTED" );
        }
        else if(scanning_status == SCAN_STOPPED)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "SCAN_STOPPED" );
        }
        else if(scanning_status == SCAN_TIMED_OUT)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "SCAN_TIMED_OUT" );
        }
        else if(scanning_status == SCAN_FAILED)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "SCAN_FAILED" );
        }
        else if(scanning_status == SCAN_IDLE)
        {
            VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STATE, "SCAN_IDLE" );
        }

        VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_NUMBER_OF_DEVICES, num_scanned_devices);

        VWS_JSON_EndObject(&json_resp);

        EPGE_DBG(("AppengTMSBluetoothScanningStatusCallback : JSON Output : => [%s]\n", json_resp.buffer));

        if( ret_status == VWS_STATUS_OK )
        {
            SendTMSEvent( TMS_MSG_TARGET_ID_BLUETOOTH_SCANNING_STATUS_EVENTS,
                    (uint8_t *)json_resp.buffer, json_resp.offset );
        }
}while(0);

    VWS_JSON_Context_Term(&json_resp);

    return;

}

static void AppengTMSRCUOtaStatusCallback(UBYTE *device_address,ULONG download_percent,RCU_OTA_STATUS rcu_ota_status)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS  ret_status = VWS_STATUS_OK;

    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if(ret_status != VWS_STATUS_OK)
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if(ret_status != VWS_STATUS_OK)
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,NOTIFY_MSG_JSON_DEVICE_ID,(const char*)device_address))
        {
            EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON device_address-> Failed"));
            break;
        }

        switch(rcu_ota_status)
        {
            case RCU_OTA_STATUS_STARTED:
                if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,NOTIFY_MSG_JSON_RCU_OTA_STATUS,"RCU_OTA_STARTED"))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON RCU_OTA_STARTED-> Failed"));
                }
                break;
            case RCU_OTA_STATUS_STOPPED:
                if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,NOTIFY_MSG_JSON_RCU_OTA_STATUS,"RCU_OTA_STOPPED"))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON RCU_OTA_STOPPED-> Failed"));
                }
                break;
            case RCU_OTA_STATUS_FAILED:
                if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,NOTIFY_MSG_JSON_RCU_OTA_STATUS,"RCU_OTA_FAILED"))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON RCU_OTA_FAILED-> Failed"));
                }
                break;
            case RCU_OTA_STATUS_ABORTED:
                if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,NOTIFY_MSG_JSON_RCU_OTA_STATUS,"RCU_OTA_ABORTED"))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON RCU_OTA_ABORTED-> Failed"));
                }
                break;
            case RCU_OTA_STATUS_INPROGRESS:
                if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,NOTIFY_MSG_JSON_RCU_OTA_STATUS,"RCU_OTA_INPROGRESS"))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON RCU_OTA_INPROGRESS-> Failed"));
                }
                break;
            case RCU_OTA_STATUS_COMPLETED:
                if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,NOTIFY_MSG_JSON_RCU_OTA_STATUS,"RCU_OTA_COMPLETED"))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON RCU_OTA_COMPLETED-> Failed"));
                }
                break;
            default:
                EPGE_ERROR_DBG(("rcu_ota_status %d doestn't match",rcu_ota_status));
                break;
        }

        if(VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(&json_resp,NOTIFY_MSG_JSON_RCU_OTA_DOWNLOAD_PERCENT,download_percent))
        {
            EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON download_percent-> Failed"));
            break;
        }

        ret_status = VWS_JSON_EndObject(&json_resp);
        if(ret_status != VWS_STATUS_OK)
        {
            EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        EPGE_DBG(("AppengTMSRCUOtaStatusCallback : JSON Output : => [%s]", json_resp.buffer));

        if(ret_status == VWS_STATUS_OK)
        {
            SendTMSEvent(TMS_MSG_TARGET_ID_RCU_OTA_STATUS_EVENTS,
                    (uint8_t *)json_resp.buffer,json_resp.offset);
        }
    }while(0);
    VWS_JSON_Context_Term(&json_resp);
    return;
}
#endif /* FEATURE_BLUETOOTH */


static void AppengTMSSignalQualityCallback(_in_ USHORT tuner_id,
                                                    _in_ uint32_t bit_error_rate,
                                                    _in_ UBYTE signal_strength,
                                                    _in_ UBYTE signal_quality,
                                                    _in_ USHORT carrier_noise_ratio,
                                                    _in_ USHORT transport_stream_id)
{
    UBYTE tuner_id_str[VWS_TEMP_STRING_LENGTH_8B] = {0};
    VWS_JSON_Context_t json_resp = {0};

    EPGE_ENTRY_DBG(("AppengTMSSignalQualityCallback"));

    EPGE_DBG(("AppengTMSSignalQualityCallback : tuner_id [%d], bit_error_rate [%lu] signal_strength [%d] signal_quality [%d] cnr [%d]", tuner_id, bit_error_rate, signal_strength, signal_quality, carrier_noise_ratio));

    do
    {
        if(VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        if(VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        /* Tuner Id */
        snprintf((char *)tuner_id_str, VWS_TEMP_STRING_LENGTH_8B, "%u", tuner_id);

        if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp, "id", (const char*) tuner_id_str))
        {
            EPGE_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add id"));
            break;
        }

        if(VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(&json_resp, "bitErrorRate", bit_error_rate))
        {
            EPGE_ERROR_DBG(("VWS_Format_Uint32_Property_To_JSON -> Failed to Add bitErrorRate"));
            break;
        }

        if(VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(&json_resp, "signalStrength", signal_strength ))
        {
            EPGE_ERROR_DBG(("VWS_Format_Bool_Property_To_JSON -> Failed to Add signalStrength"));
            break;
        }

        if(VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(&json_resp, "signalQuality", signal_quality))
        {
            EPGE_DBG(("VWS_Format_Bool_Property_To_JSON -> Failed to Add signalQuality"));
            break;
        }

        if(VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(&json_resp, "carrierNoiseRatio", carrier_noise_ratio ))
        {
            EPGE_DBG(("VWS_Format_Bool_Property_To_JSON -> Failed to Add carrierNoiseRatio"));
            break;
        }

        if(VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        EPGE_DBG(("AppengTMSSignalQualityCallback : JSON Output : => [%s]\n", json_resp.buffer));

        SendTMSEvent( TMS_MSG_TARGET_ID_SIGNAL_QUALITY_STATUS,
                    (uint8_t *)json_resp.buffer, json_resp.offset);
    }while(0);

    VWS_JSON_Context_Term(&json_resp);

    EPGE_EXIT_DBG(("AppengTMSSignalQualityCallback"));

    return;
}

static STATUS SendTMSEvent(uint16_t functionID, uint8_t *msg, uint32_t msg_size)
{
    STATUS ret_status = OK;

    RNC_MSG_STAT rnc_status = RNC_MSG_STATUS_FAILURE;
    RNC_ASN1_ENC_PLUGIN asn1_enc_plugin = {0};
    EPGE_ENTRY_DBG(("SendTMSEvent"));

    EPGE_DBG(("SendTMSEvent : Encode the given Payload and get TMS message buffer"));

    rnc_status = RNC_ASN1_PLUGIN_Encode( &asn1_enc_plugin,
                        functionID, 0, msg, msg_size );

    if( rnc_status == RNC_MSG_STATUS_OK )
    {
        EPGE_DBG(("SendTMSEvent : Msg Encoding Success...Send the event to RNC: functionID:0x%X",functionID));
        if(this && this->listener)
            this->listener(asn1_enc_plugin.buffer,asn1_enc_plugin.size, this->prvdata);
        RNC_ASN1_PLUGIN_Encode_Free(&asn1_enc_plugin);
    }
    else
    {
        EPGE_DBG(("SendTMSEvent : Msg Encoding Failed"));
        ret_status = NOT_OK;
    }

    return ret_status;
}

static SYSTEM_STATUS AppengTMSSignalLockMapTunerStatus(USHORT tuning_stat, UBYTE* tuning_stat_str)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    const char* temp_string = NULL;

    EPGE_ENTRY_DBG(("AppengTMSSignalLockMapTunerStatus"));
    switch (tuning_stat)
    {
        case TUNING_STATUS_LOCKED:
            temp_string = TUNER_LOCKED_STR;
            break;

        case TUNING_STATUS_NOT_LOCKED:
            temp_string = TUNER_NOT_LOCKED_STR;
            break;

        default:
            status = VWS_STATUS_ERROR;
            EPGE_ERROR_DBG(("Invalid tuning lock status %d", tuning_stat));
            break;
    }

    if (SYSTEM_STATUS_IS_OK(status) && (temp_string))
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)tuning_stat_str,
                 VWS_TEMP_STRING_LENGTH_16B, temp_string)))?
                 VWS_STATUS_ERROR : VWS_STATUS_OK;
    }

    EPGE_EXIT_DBG(("AppengTMSSignalLockMapTunerStatus"));
    return status;
}

#ifdef ENABLE_THERMAL_SHUTDOWN
STATUS AppengTMSDeviceThermalStatusCallback(_in_ UBYTE device_type,_in_ UBYTE device_id,_in_ UBYTE status_mode,_in_ ULONG warning_type)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS   ret_status = VWS_STATUS_OK;
    char *ptr_string = NULL;
    STATUS status = OK;

    EPGE_ENTRY_DBG(("AppengTMSDeviceThermalStatusCallback"));
    if(status_mode != DEVICE_STATUS_MODE_THERMAL_STATE)
    {
        EPGE_ERROR_DBG(("AppengTMSDeviceThermalStatusCallback : Invalid status event"));
        return NOT_OK;
    }

    do
    {
        ret_status = VWS_JSON_Context_Init(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        ret_status = VWS_JSON_StartObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        if( device_type==DEVICE_BOARD )
        {
           ptr_string = DEVICE_TYPE_STRING_CPU;
        }
        else if( device_type==DEVICE_HARD_DISK_DRIVE )
        {
           ptr_string = DEVICE_TYPE_STRING_HDD;
        }
        else
        {
           EPGE_ERROR_DBG(("Not Supported device type : %d",device_type));
           break;
        }
        ret_status = VWS_Format_String_Property_To_JSON(&json_resp, "deviceType",
            (const char *)(ptr_string));
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_Format_String_Property_To_JSON -> Failed"));
            break;
        }
        if( warning_type == TEMP_WARNING_ON )
        {
           ptr_string = THERMAL_WARNING_TYPE_STRING_ON;
        }
        else if( warning_type == TEMP_WARNING_OFF )
        {
           ptr_string = THERMAL_WARNING_TYPE_STRING_OFF;
        }
        else if( warning_type == TEMP_SHUTDOWN )
        {
           ptr_string = THERMAL_WARNING_TYPE_STRING_SHUTDOWN;
        }
        else
        {
           EPGE_ERROR_DBG(("Not Supported warning type : %d",warning_type));
           break;
        }

        ret_status = VWS_Format_String_Property_To_JSON(&json_resp, "warningType",
            (const char *)(ptr_string));
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_Format_String_Property_To_JSON -> Failed"));
            break;
        }

        ret_status = VWS_JSON_EndObject(&json_resp);
        if( ret_status != VWS_STATUS_OK )
        {
            EPGE_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        EPGE_DBG(("\n\n AppengTMSMgwConnectCallback : JSON Output : => [%s]\n", json_resp.buffer));
        SendTMSEvent(TMS_MSG_TARGET_ID_THERMAL_STATE,(uint8_t *)json_resp.buffer, json_resp.offset);
    }while (FALSE);

    VWS_JSON_Context_Term(&json_resp);
    if( ret_status != VWS_STATUS_OK )
    {
        status = NOT_OK;
    }

    EPGE_EXIT_DBG(("AppengTMSMgwConnectCallback"));
    return status;
}
#endif /* ENABLE_THERMAL_SHUTDOWN */

#ifdef FEATURE_XTV_TWO_STEP_INIT
static STATUS AppengTMSSystemStateChangedCallback(_in_ LONG state)
{
    STATUS status = OK;
    VWS_JSON_Context_t json_resp = {0};
    ENGINE_SYSTEM_STATE system_mode = ENGINE_SYSTEM_STATE_NONE;

    EPGE_ENTRY_DBG(("AppengTMSSystemStateChangedCallback"));

    EPGE_DBG(("AppengTMSSystemStateChangedCallback state [%ld]", state));

    /* state variable will have the values from the enum {XINIT_STATE} and
       f_engine_system_state global variable will be updated based on {XINIT_STATE}
       states to enum {ENGINE_SYSTEM_STATE} states (NONE/LIVE/PVR) in AppEngine
       itself.So, using SYSTEM_GetEngineState API to form JSON response and send notification */
    system_mode = SYSTEM_GetEngineState();

    /*This is required -As No RF case will be notified with LIVE_INITIALIZED or PVR_INITIALIZED from XINIT*/
    if ((state == E_XINIT_STATE_LIVE_INITIALIZED) || (state == E_XINIT_STATE_PVR_INITIALIZED))
    {
        do
        {
            if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
            {
                EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
                break;
            }

            if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
            {
                EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
                break;
            }

            if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                           "deviceMode",
                           (const char *)system_state[system_mode]))
            {
                EPGE_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add deviceMode"));
                break;
            }

            if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
            {
                EPGE_DBG(("VWS_JSON_EndObject -> Failed"));
                break;
            }

            EPGE_DBG(("AppengTMSSystemStateChangedCallback : JSON Output : => [%s]\n", json_resp.buffer));

            /* Send device mode state (LIVE/PVR) change notification */
            SendTMSEvent( TMS_MSG_TARGET_ID_SYSTEM_STATE,
                        (uint8_t *)json_resp.buffer, json_resp.offset);
        }while(0);

        VWS_JSON_Context_Term(&json_resp);
    }

    EPGE_EXIT_DBG(("AppengTMSSystemStateChangedCallback"));
    return status;
}
#endif /* FEATURE_XTV_TWO_STEP_INIT */

static void AppengTMSSEStatusCallback(void)
{
    VWS_JSON_Context_t json_resp = {0};
    SUBSCRIPTION_EXPIRATION_INFO se_info = {0};
    STATUS status = OK;
    UBYTE *temp_string = NULL;

    EPGE_ENTRY_DBG(("AppengTMSSEStatusCallback"));

    status = ENGAPIVideoguardGetSubscriptionExpiryInfo(&se_info);
    EPGE_DBG(("AppengTMSSEStatusCallback: ENGAPIVideoguardGetSubscriptionExpiryInfo: "
                "status[%d] feature_active[%d] ", status, se_info.feature_active));
    /* Sending the notification to Application only if Subscription Expiration Info feature is Active */
    if ((status == OK) && (se_info.feature_active == FEATURE_ACTIVE))
    {
        do
        {
            if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
            {
                EPGE_DBG(("AppengTMSSEStatusCallback VWS_JSON_Context_Init -> Failed"));
                break;
            }

            if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
            {
                EPGE_DBG(("AppengTMSSEStatusCallback VWS_JSON_StartObject -> Failed"));
                break;
            }

            switch (se_info.threshold_type)
            {
                case THRESHOLD_TYPE_SAFE:
                    temp_string = JSON_REF_DEVICE_SUB_INFO_THRESHHOLD_TYPE_SAFE;
                    break;

                case THRESHOLD_TYPE_WARNING:
                    temp_string = JSON_REF_DEVICE_SUB_INFO_THRESHHOLD_TYPE_WARNING;
                    break;

                case THRESHOLD_TYPE_CRITICAL:
                   temp_string = JSON_REF_DEVICE_SUB_INFO_THRESHHOLD_TYPE_CRITICAL;
                   break;

               case THRESHOLD_TYPE_ELAPSED:
                    temp_string = JSON_REF_DEVICE_SUB_INFO_THRESHHOLD_TYPE_ELAPSED;
                    break;

                default :
                    temp_string = JSON_REF_DEVICE_SUB_INFO_INVALID;
                    break;
            }
            if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                           JSON_REF_DEVICE_SUB_INFO_THRESHOLD_TYPE, (UBYTE *)temp_string))
            {
                EPGE_DBG(("AppengTMSSEStatusCallback VWS_Format_String_Property_To_JSON -> Failed to Add threshold type"));
                break;
            }
            if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
            {
                EPGE_DBG(("AppengTMSSEStatusCallback VWS_JSON_EndObject -> Failed"));
                break;
            }
            EPGE_DBG(("AppengTMSSEStatusCallback: temp_string[%s] JSON Output[%s]", temp_string, json_resp.buffer));
            SendTMSEvent(TMS_MSG_TARGET_ID_SE_STATUS,
                        (uint8_t *)json_resp.buffer, json_resp.offset);

        }while(0);
        VWS_JSON_Context_Term(&json_resp);
    }
    EPGE_EXIT_DBG(("AppengTMSSEStatusCallback"));
}

#ifdef FEATURE_BMAIL
static void AppengTMSBmailStatusCallback(_in_ UBYTE bmail_status)
{
    STATUS status = OK;
    VWS_JSON_Context_t json_resp = {0};
    char bmail_status_string[BMAIL_MAX_STRING_SIZE] = {0};
    BMAIL_STATUS_IMPL bmail_statistics = {0};


    EPGE_DBG(("AppengTMSBmailStatusCallback bmail_status [%d]", bmail_status));

    /* bmail_status variable will have the values from the enum BMAIL_STATUS_CHANGE
       map them and send the appropriate bmail status string
    */
    do
    {
        if (bmail_status == BMAIL_STATUS_NO_CHANGE)
        {
            snprintf((char *)bmail_status_string, BMAIL_MAX_STRING_SIZE, "%s", BMAIL_STATUS_NO_CHANGE_STRING);
        }
        else if (bmail_status == BMAIL_STATUS_NEW)
        {
            snprintf((char *)bmail_status_string, BMAIL_MAX_STRING_SIZE, "%s", BMAIL_STATUS_NEW_STRING);
        }
        else if (bmail_status == BMAIL_STATUS_DELETE)
        {
            snprintf((char *)bmail_status_string, BMAIL_MAX_STRING_SIZE, "%s", BMAIL_STATUS_DELETE_STRING);
        }
        else if ( bmail_status == BMAIL_STATUS_READ)
        {
            snprintf((char *)bmail_status_string, BMAIL_MAX_STRING_SIZE, "%s", BMAIL_STATUS_READ_STRiNG);
        }
        else if (bmail_status == BMAIL_STATUS_CHANGED)
        {
            snprintf((char *)bmail_status_string, BMAIL_MAX_STRING_SIZE, "%s", BMAIL_STATUS_CHANGED_STRING);
        }
        else
        {
            EPGE_DBG(("Wrong bmail_status %d",bmail_status));
            break;
        }

        status = ENGAPIBmailGetCurrentBmailStatus(&bmail_statistics);
        if(status != OK)
        {
            EPGE_DBG(("ENGAPIBmailGetCurrentBmailStatus failed status %d",status));
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                       BMAIL_STATUS_PROPERTY,
                       (const char *)bmail_status_string))
        {
            EPGE_DBG(("VWS_Format_String_Property_To_JSON ->  Failed to Add bmail_status"));
            break;
        }

        if(VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(&json_resp, BMAIL_NUM_UNREAD_PROPERTY, bmail_statistics.Num_Unread_Bmails))
        {
            EPGE_DBG(("VWS_Format_Uint32_Property_To_JSON -> Failed to Add Num_Unread_Bmails"));
            break;
        }

        if(VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(&json_resp, BMAIL_NUM_UNREAD_URGENT_PROPERTY, bmail_statistics.Num_Unread_Urgent_Bmails))
        {
            EPGE_DBG(("VWS_Format_Uint32_Property_To_JSON -> Failed to Add Num_Unread_Urgent_Bmails"));
            break;
        }

        if(VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(&json_resp, BMAIL_NUM_TOTAL_PROPERTY, bmail_statistics.Total_Num_Bmails))
        {
            EPGE_DBG(("VWS_Format_Uint32_Property_To_JSON -> Failed to Add Total_Num_Bmails"));
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        EPGE_DBG(("AppengTMSBmailStatusCallback : JSON Output : => [%s]", json_resp.buffer));

        /* Send device mode state (LIVE/PVR) change notification */
        SendTMSEvent( TMS_MSG_TARGET_ID_BMAIL_STATUS,
                    (uint8_t *)json_resp.buffer, json_resp.offset);
    }while(0);

    VWS_JSON_Context_Term(&json_resp);

    EPGE_EXIT_DBG(("AppengTMSBmailStatusCallback"));
}
#endif

#ifdef FEATURE_DCSS_REPROGRAMMING
static void AppengTMSdCSSReprogramStatusCallback(_in_ UBYTE reprogram_status)
{
    STATUS status = OK;
    VWS_JSON_Context_t json_resp = {0};
    char reprogram_status_string[VWS_TEMP_STRING_LENGTH_32B] = {0};


    EPGE_DBG(("AppengTMSdCSSReprogramStatusCallback reprogram_status [%d]", reprogram_status));

    do
    {
        /*Map the event to status string*/
        if (reprogram_status == DCSS_REPROGRAMMING_STATUS_IN_PROGRESS)
        {
            snprintf((char *)reprogram_status_string, VWS_TEMP_STRING_LENGTH_32B, "%s", DCSS_LNB_DEVICE_REPROGRAM_STATUS_STARTED);
        }
        else if (reprogram_status == DCSS_REPROGRAMMING_STATUS_SUCCESS)
        {
            snprintf((char *)reprogram_status_string, VWS_TEMP_STRING_LENGTH_32B, "%s", DCSS_LNB_DEVICE_REPROGRAM_STATUS_SUCCESS);
        }
        else if (reprogram_status == DCSS_REPROGRAMMING_STATUS_FAILURE)
        {
            snprintf((char *)reprogram_status_string, VWS_TEMP_STRING_LENGTH_32B, "%s", DCSS_LNB_DEVICE_REPROGRAM_STATUS_FAILURE);
        }
        else
        {
            EPGE_DBG(("Wrong reprogram_status %d",reprogram_status));
            break;
        }

        /*Frame the JSON with reprogram status string value*/
        if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                       DCSS_LNB_DEVICE_REPROGRAM_STATUS,
                       (const char *)reprogram_status_string))
        {
            EPGE_DBG(("VWS_Format_String_Property_To_JSON ->  Failed to Add reprogram_status"));
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        EPGE_DBG(("AppengTMSdCSSReprogramStatusCallback : JSON Output : => [%s]", json_resp.buffer));

        /* Send REPORGAM status change notification */
        if (OK != SendTMSEvent( TMS_MSG_TARGET_ID_DCSS_REPROGRAM_STATUS,
                    (uint8_t *)json_resp.buffer, json_resp.offset))
        {
            EPGE_ERROR_DBG(("SendTMSEvent for REPRGRAM status -> Failed"));
        }
    }while(0);

    VWS_JSON_Context_Term(&json_resp);

    EPGE_EXIT_DBG(("AppengTMSdCSSReprogramStatusCallback"));
}

static void AppengTMSdCSSTestStatusCallback(_in_ UBYTE test_status)
{
    STATUS status = OK;
    VWS_JSON_Context_t json_resp = {0};
    char test_status_string[VWS_TEMP_STRING_LENGTH_32B] = {0};


    EPGE_DBG(("AppengTMSdCSSTestStatusCallback test_status [%d]", test_status));

    do
    {
        /*Map the event to status string*/
        if (test_status == DCSS_TEST_STATUS_IN_PROGRESS)
        {
            snprintf((char *)test_status_string, VWS_TEMP_STRING_LENGTH_32B, "%s", DCSS_LNB_DEVICE_TEST_STATUS_STARTED);
        }
        else if (test_status == DCSS_TEST_STATUS_SUCCESS)
        {
            snprintf((char *)test_status_string, VWS_TEMP_STRING_LENGTH_32B, "%s", DCSS_LNB_DEVICE_TEST_STATUS_SUCCESS);
        }
        else if (test_status == DCSS_TEST_STATUS_FAILURE)
        {
            snprintf((char *)test_status_string, VWS_TEMP_STRING_LENGTH_32B, "%s", DCSS_LNB_DEVICE_TEST_STATUS_FAILURE);
        }
        else
        {
            EPGE_DBG(("Wrong test_status %d",test_status));
            break;
        }

        /*Frame the JSON with DCSS TEST status string value*/
        if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                       DCSS_LNB_DEVICE_REPROGRAM_STATUS,
                       (const char *)test_status_string))
        {
            EPGE_DBG(("VWS_Format_String_Property_To_JSON ->  Failed to Add test_status"));
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
        {
            EPGE_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        EPGE_DBG(("AppengTMSdCSSTestStatusCallback : JSON Output : => [%s]", json_resp.buffer));

        /* Send REPORGAM status change notification */
        if (OK != SendTMSEvent( TMS_MSG_TARGET_ID_DCSS_REPROGRAM_STATUS,
                    (uint8_t *)json_resp.buffer, json_resp.offset))
        {
            EPGE_ERROR_DBG(("SendTMSEvent for REPRGRAM status -> Failed"));
        }
    }while(0);

    VWS_JSON_Context_Term(&json_resp);

    EPGE_EXIT_DBG(("AppengTMSdCSSTestStatusCallback"));
}
#endif /*FEATURE_DCSS_REPROGRAMMING*/

#ifdef FEATURE_NETWORK_SCAN
static void AppengTMSNetworkScanCallback(_in_ NETWORK_SEARCH_APP_RESULT* search_result)
{
    BOOLEAN send_event = TRUE;
    VWS_JSON_Context_t json_resp = {0};
    char state_string[VWS_TEMP_STRING_LENGTH_32B] = {0};
    BOOLEAN signal_locked = FALSE;

    EPGE_ENTRY_DBG(("AppengTMSNetworkScanCallback"));

    if(search_result != NULL)
    {
        if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
        }
        else
        {
            do
            {
                /*Map the event to status string*/
                switch(search_result->search_status)
                {
                    case NETWORK_SEARCH_STATE_START:
                        snprintf((char *)state_string, VWS_TEMP_STRING_LENGTH_32B, "%s", SCAN_STATE_START);
                        break;

                    case NETWORK_SEARCH_STATE_PROGRESS:
                        snprintf((char *)state_string, VWS_TEMP_STRING_LENGTH_32B, "%s", SCAN_STATE_PROGRESS);
                        break;

                    case NETWORK_SEARCH_STATE_STOP:
                        snprintf((char *)state_string, VWS_TEMP_STRING_LENGTH_32B, "%s", SCAN_STATE_END);
                        break;

                    case NETWORK_SEARCH_STATE_TS_SIGNAL_INFORMATION:
                        snprintf((char *)state_string, VWS_TEMP_STRING_LENGTH_32B, "%s", SCAN_STATE_SIGNAL_STATUS);
                        break;

                    case NETWORK_SEARCH_STATE_FOUND_SERVICE_TYPE_OTHER_ON_TS:
                        snprintf((char *)state_string, VWS_TEMP_STRING_LENGTH_32B, "%s", SCAN_STATE_SERVICES_FOUND_ON_TS);
                        break;

                    default:
                        send_event = FALSE;
                        EPGE_DBG(("State [%d] is not populated",search_result->search_status));
                        break;
                }

                if(send_event == TRUE)
                {
                    /*Frame the JSON with scan state string value*/
                    if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
                    {
                        EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
                        break;
                    }

                    if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                                   SCAN_STATE,
                                   (const char *)state_string))
                    {
                        EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON ->  Failed to Add scanState"));
                        break;
                    }

                    if(VWS_STATUS_OK != VWS_JSON_AddItem(&json_resp, SCAN_DATA))
                    {
                        EPGE_ERROR_DBG(("VWS_JSON_AddItem -> Failed"));
                        break;
                    }

                    if(VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
                    {
                        EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
                        break;
                    }

                    if(search_result->search_status == NETWORK_SEARCH_STATE_TS_SIGNAL_INFORMATION)
                    {
                        if(VWS_STATUS_OK != AppengTMSFillScanSignalStatus(&json_resp,search_result))
                        {
                            EPGE_ERROR_DBG(("AppengTMSFillScanSignalStatus() -> Failed"));
                            break;
                        }
                    }

                    /*End sub object 'data'*/
                    if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
                    {
                        EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
                        break;
                    }

                    /*End main object*/
                    if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
                    {
                        EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
                        break;
                    }

                    /* Send NETWORK SCAN STATE notification */
                    if (OK != SendTMSEvent( TMS_MSG_TARGET_ID_NETWORK_SCAN_STATE,
                                (uint8_t *)json_resp.buffer, json_resp.offset))
                    {
                        EPGE_ERROR_DBG(("SendTMSEvent for NETWORK SCAN STATE -> Failed"));
                    }

                    EPGE_DBG(("AppengTMSNetworkScanCallback() NETWORK SCAN STATE : JSON Output : => [%s]", json_resp.buffer));
                }
            }while(0);

            VWS_JSON_Context_Term(&json_resp);
        }
    }
    EPGE_EXIT_DBG(("AppengTMSNetworkScanStateCallback"));
}

static SYSTEM_STATUS AppengTMSFillScanSignalStatus(VWS_JSON_Context_t *json_resp, NETWORK_SEARCH_APP_RESULT* search_result)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    BOOLEAN signal_locked = FALSE;

    EPGE_ENTRY_DBG(("AppengTMSFillScanSignalStatus"));

    do
    {
        signal_locked = (search_result->ts_information.lock_status == TUNER_LOCKED);

        if(VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp, TSID, search_result->loc->loc.srv_ref.transport_stream_id))
        {
            EPGE_DBG(("VWS_Format_Uint32_Property_To_JSON -> Failed to Add TSID"));
            break;
        }

        if(VWS_STATUS_OK != VWS_Format_Bool_Property_To_JSON(json_resp, LOCKED, signal_locked))
        {
            EPGE_ERROR_DBG(("VWS_Format_Bool_Property_To_JSON -> failed for LOCKED"));
            break;
        }

        if(VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp, SIGNAL_STRENGTH, search_result->ts_information.signal_information.signalStrength))
        {
            EPGE_DBG(("VWS_Format_Uint32_Property_To_JSON -> Failed to Add SIGNAL_STRENGTH"));
            break;
        }

        if(VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp, SIGNAL_QUALITY, search_result->ts_information.signal_information.signalQuality))
        {
            EPGE_DBG(("VWS_Format_Uint32_Property_To_JSON -> Failed to Add SIGNAL_QUALITY"));
            break;
        }

        if(VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp, CNR, search_result->ts_information.signal_information.carrierNoiseRatio))
        {
            EPGE_DBG(("VWS_Format_Uint32_Property_To_JSON -> Failed to Add CNR"));
            break;
        }

        if(VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp, BER, search_result->ts_information.signal_information.bitErrorRate))
        {
            EPGE_DBG(("VWS_Format_Uint32_Property_To_JSON -> Failed to Add BER"));
            break;
        }

        status = VWS_STATUS_OK;
    }while(0);

    EPGE_EXIT_DBG(("AppengTMSFillScanSignalStatus"));
    return status;
}

#endif /*FEATURE_NETWORK_SCAN*/

static void AppengTMSProvisionStatusCallback(uint8_t* app_name, uint8_t* status, uint8_t* error_code)
{
    VWS_JSON_Context_t json_resp = {0};
    EPGE_ENTRY_DBG(("AppengTMSOfsNetworkStatusCallback"));

    do
    {
        if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
        }
        else
        {
            if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
            {
                EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
                break;
            }
            if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                           TMS_APP_NAME,
                           (const char *)app_name))
            {
                EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON ->  Failed to Add app_name"));
                break;
            }
            if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                           TMS_PROVISION_STATUS,
                           (const char *)status))
            {
                EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON ->  Failed to Add provision status"));
                break;
            }
            if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                           TMS_PROVISION_ERROR_CODE,
                           (const char *)error_code))
            {
                EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON ->  Failed to Add provision error code"));
                break;
            }
            if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
            {
                EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
                break;
            }

            EPGE_DBG(("json buffer ->  %s ",json_resp.buffer));

            if (OK != SendTMSEvent( TMS_MSG_TARGET_ID_PROVISION_STATUS,
                        (uint8_t *)json_resp.buffer, json_resp.offset))
            {
                EPGE_ERROR_DBG(("SendTMSEvent for NETWORK SCAN STATE -> Failed"));
            }
        }
    }while(0);

    VWS_JSON_Context_Term(&json_resp);
    EPGE_EXIT_DBG(("AppengTMSOfsNetworkStatusCallback"));
    return;
}

static void AppengTMSRTNUpdateHandler(_in_ UBYTE        *customer_id,
                                      _in_ UBYTE        *rtn,
                                      _in_ RTN_ACTION   action)
{
    VWS_JSON_Context_t  json_resp = {0};
    const char          *temp_string = NULL;

    EPGE_DBG(("AppengTMSRTNUpdateHandler: customer_id[%s] rtn[%s] action[%d]",
                customer_id, rtn, action));

    do
    {
        if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_ERROR_DBG(("AppengTMSRTNUpdateHandler: VWS_JSON_Context_Init -> Failed"));
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
        {
            EPGE_ERROR_DBG(("AppengTMSRTNUpdateHandler: VWS_JSON_StartObject -> Failed"));
            break;
        }

        if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                JSON_REF_DEVICE_CUSTOMER_INFO_REG_TEL_NUM, (const char *)rtn))
        {
            EPGE_ERROR_DBG(("AppengTMSRTNUpdateHandler: Error while setting "
                            "JSON_REF_DEVICE_CUSTOMER_INFO_REG_TEL_NUM !!"));
            break;
        }

        if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                JSON_REF_DEVICE_CUSTOMER_INFO_CUSTOMER_ID, (const char *)customer_id))
        {
            EPGE_ERROR_DBG(("AppengTMSRTNUpdateHandler: Error while setting "
                                "JSON_REF_DEVICE_CUSTOMER_INFO_CUSTOMER_ID !!"));
            break;
        }

        switch (action)
        {
            case RTN_ACTION_NEW:
                temp_string = JSON_REF_DEVICE_CUSTOMER_INFO_RTN_STATUS_NEW;
                break;

            case RTN_ACTION_CHANGED:
                temp_string = JSON_REF_DEVICE_CUSTOMER_INFO_RTN_STATUS_CHANGED;
                break;

            default:
                temp_string = JSON_REF_DEVICE_CUSTOMER_INFO_RTN_STATUS_EXISTING;
                break;
        }
        if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                JSON_REF_DEVICE_CUSTOMER_INFO_RTN_STATUS, (UBYTE *)temp_string))
        {
            EPGE_ERROR_DBG(("AppengTMSRTNUpdateHandler: VWS_Format_String_Property_To_JSON "
                        "-> Failed to Add RTN status"));
            break;
        }
        if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
        {
            EPGE_ERROR_DBG(("AppengTMSRTNUpdateHandler: VWS_JSON_EndObject -> Failed"));
            break;
        }

        EPGE_DBG(("AppengTMSRTNUpdateHandler: JSON[%s]", json_resp.buffer));

        if (OK != SendTMSEvent(TMS_MSG_TARGET_ID_CUSTOMER_INFO_CHANGED,
                        (uint8_t *)json_resp.buffer, json_resp.offset))
        {
            EPGE_ERROR_DBG(("SendTMSEvent for RTN STATUS -> Failed"));
        }
    } while (0);

    VWS_JSON_Context_Term(&json_resp);
}

/* Notification goes for LOW/FULL battery. SNOOZE is internal status */
static STATUS AppengTMSBatteryStatus(_in_ BOOLEAN battery_status)
{
    STATUS              status = ERROR;
    VWS_JSON_Context_t  json_resp = {0};

    EPGE_DBG(("AppengTMSBatteryStatus: battery_status[%d]", battery_status));

    do
    {
        if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_ERROR_DBG(("AppengTMSBatteryStatus: VWS_JSON_Context_Init -> Failed"));
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
        {
            EPGE_ERROR_DBG(("AppengTMSBatteryStatus: VWS_JSON_StartObject -> Failed"));
            break;
        }

        if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                    REF_DEVICES_DEVICE_STATUS_REMOTE_BS, (battery_status) ?
                    (UBYTE *)REF_DEVICES_DEVICE_STATUS_REMOTE_BS_LOW :
                    (UBYTE *)REF_DEVICES_DEVICE_STATUS_REMOTE_BS_FULL))
        {
            EPGE_ERROR_DBG(("AppengTMSBatteryStatus: VWS_Format_String_Property_To_JSON "
                        "-> Failed to Add BATTERY_STATUS"));
            break;
        }
        if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
        {
            EPGE_ERROR_DBG(("AppengTMSBatteryStatus: VWS_JSON_EndObject -> Failed"));
            break;
        }

        EPGE_DBG(("AppengTMSBatteryStatus: JSON[%s]", json_resp.buffer));

        if (OK != SendTMSEvent(TMS_MSG_TARGET_ID_BATTERY_STATUS,
                        (uint8_t *)json_resp.buffer, json_resp.offset))
        {
            EPGE_ERROR_DBG(("SendTMSEvent for TMS_MSG_TARGET_ID_BATTERY_STATUS -> Failed"));
        }
        else
        {
            status = OK;
            EPGE_DBG(("AppengTMSBatteryStatus: Notified battery status"));

            /* Snoozing the low battery notification once notified */
            if (TRUE == battery_status)
            {
                (void) ENGAPISystemSnoozeLowBatteryStatusReminder();
            }
        }
    } while (0);

    VWS_JSON_Context_Term(&json_resp);
    return status;
}

static void AppengTMSHandlerBroadcasterNetworkTuneHandler(void)
{
    EPGE_ENTRY_DBG(("AppengTMSHandlerBroadcasterNetworkTuneHandler"));

    SendTMSEvent(TMS_MSG_TARGET_ID_TUNE_TO_BRODCASTER_NETWORK, NULL, 0 );
}


#if defined(ENABLE_GENERIC_QR_CODE_ENCODE) && defined(FEATURE_REF_API_SUPPORT)
/* Notification for QR-Code Bmp image creation request */
static STATUS AppengTMSQRCodeBmpResponseHandler(USHORT ret_status, USHORT request_type, UBYTE* bmp_file_uri)
{
    STATUS              status = ERROR;
    VWS_JSON_Context_t  json_resp = {0};

    EPGE_DBG(("AppengTMSQRCodeBmpResponseHandler: QR-Code ret_status [%d]", ret_status));

    do
    {
        if (VWSS_SP_QR_CODE_MW_REQ_TYPE_EPG_DATA != request_type )
        {
            EPGE_ERROR_DBG(("AppengTMSQRCodeBmpResponseHandler: Unknown Request Type [%d]",request_type));
            break;
        }
        if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_ERROR_DBG(("AppengTMSQRCodeBmpResponseHandler: VWS_JSON_Context_Init -> Failed"));
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
        {
            EPGE_ERROR_DBG(("AppengTMSQRCodeBmpResponseHandler: VWS_JSON_StartObject -> Failed"));
            break;
        }

        /* check the return status and update the response */
        if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                    NOTIFY_MSG_JSON_STR_QR_CODE_RESPONSE_STATUS, (ret_status == OK) ?
                    (UBYTE *)NOTIFY_MSG_JSON_STR_QR_CODE_RESPONSE_OK :
                    (UBYTE *)NOTIFY_MSG_JSON_STR_QR_CODE_RESPONSE_ERROR))
        {
            EPGE_ERROR_DBG(("AppengTMSQRCodeBmpResponseHandler: VWS_Format_String_Property_To_JSON "
                        "-> Failed to update QR-Code Response STATUS...!"));
            break;
        }
        if ( ret_status == OK)/* Update the QR-Code URI in the response */
        {
            if( (bmp_file_uri != NULL) &&
                (VWS_STATUS_OK == VWS_Format_String_Property_To_JSON(&json_resp,
                    NOTIFY_MSG_JSON_STR_QR_CODE_RESPONSE_URI, (UBYTE *)bmp_file_uri)))
            {
                EPGE_DBG(("AppengTMSQRCodeBmpResponseHandler: VWS_Format_String_Property_To_JSON "
                            "-> Added URI Info in response [%s]",bmp_file_uri));
            }
            else
            {
                EPGE_ERROR_DBG(("AppengTMSQRCodeBmpResponseHandler: VWS_Format_String_Property_To_JSON "
                            "-> Failed to Add URI Info"));
                break;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("AppengTMSQRCodeBmpResponseHandler: "
                        "-> Recieved Error response For QR-Code Generate Request...!"));
        }
        if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
        {
            EPGE_ERROR_DBG(("AppengTMSQRCodeBmpResponseHandler: VWS_JSON_EndObject -> Failed"));
            break;
        }

        EPGE_DBG(("AppengTMSQRCodeBmpResponseHandler: JSON[%s]", json_resp.buffer));

        if (OK != SendTMSEvent(TMS_MSG_TARGET_ID_QR_CODE_RESPONSE_STATUS,
                        (uint8_t *)json_resp.buffer, json_resp.offset))
        {
            EPGE_ERROR_DBG(("AppengTMSQRCodeBmpResponseHandler: SendTMSEvent for TMS_MSG_TARGET_ID_QR_CODE_RESPONSE_STATUS -> Failed"));
        }
        else
        {
            status = OK;
            EPGE_DBG(("AppengTMSQRCodeBmpResponseHandler: Notified QR-Code Response status to APP"));
        }
    } while (0);

    VWS_JSON_Context_Term(&json_resp);
    return status;
}
#endif /* #if defined(ENABLE_GENERIC_QR_CODE_ENCODE) && defined(FEATURE_REF_API_SUPPORT) */

#if (defined (FEATURE_CMAF_2_0) && defined (ENABLED_WATER_MARKING_SUPPORT) && defined (CIVOL_WATER_MARKING_USED))
static void AppengTMSWatermarkEventHandler(ULONG wm_api, ULONG wm_error)
{
    VWS_JSON_Context_t json_resp = {0};
    ULONG              card_id   = 0;
    STATUS             status    = ERROR;

    EPGE_DBG(("AppengTMSWatermarkEventHandler: wm_api[%ld] wm_error[%ld]", wm_api, wm_error));

    do
    {
        if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_ERROR_DBG(("AppengTMSWatermarkEventHandler: VWS_JSON_Context_Init() failed"));
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
        {
            EPGE_ERROR_DBG(("AppengTMSWatermarkEventHandler: VWS_JSON_StartObject() failed"));
            break;
        }

        if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_WATERMARK_TYPE, WM_MODE_CIVOL))
        {
            EPGE_ERROR_DBG(("AppengTMSWatermarkEventHandler: VWS_Format_Uint32_Property_To_JSON() failed, NOTIFY_MSG_JSON_WATERMARK_TYPE"));
            break;
        }

        if (OK == (status = VIDEOGUARD_GetSmartCardID(&card_id)))
        {
            if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(&json_resp, JSON_REF_DEVICE_STATUS_CARD_ID, card_id))
            {
                EPGE_ERROR_DBG(("AppengTMSWatermarkEventHandler: VWS_Format_Uint32_Property_To_JSON() failed, JSON_REF_DEVICE_STATUS_CARD_ID"));
                break;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("AppengTMSWatermarkEventHandler: VIDEOGUARD_GetSmartCardID() failed, status[%d]", status));
            break;
        }

        if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_WATERMARK_API_ID, wm_api))
        {
            EPGE_ERROR_DBG(("AppengTMSWatermarkEventHandler: VWS_Format_Uint32_Property_To_JSON() failed, NOTIFY_MSG_JSON_WATERMARK_API_ID"));
            break;
        }

        if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_WATERMARK_ERROR_CODE, wm_error))
        {
            EPGE_ERROR_DBG(("AppengTMSWatermarkEventHandler: VWS_Format_Uint32_Property_To_JSON() failed, NOTIFY_MSG_JSON_WATERMARK_ERROR_CODE"));
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
        {
            EPGE_ERROR_DBG(("AppengTMSWatermarkEventHandler: VWS_JSON_EndObject() failed"));
            break;
        }

        EPGE_DBG(("AppengTMSWatermarkEventHandler: json_resp.buffer[%s]", json_resp.buffer));

        if (OK != SendTMSEvent(TMS_MSG_TARGET_ID_WATERMARK_EVENTS, (uint8_t*)json_resp.buffer, json_resp.offset))
        {
            EPGE_ERROR_DBG(("AppengTMSWatermarkEventHandler: SendTMSEvent() failed, TMS_MSG_TARGET_ID_WATERMARK_EVENTS"));
            break;
        }
    } while (0);

    if (VWS_STATUS_OK != VWS_JSON_Context_Term(&json_resp))
    {
        EPGE_ERROR_DBG(("AppengTMSWatermarkEventHandler: VWS_JSON_Context_Term() failed"));
    }
}
#endif

static void VWSCEventChanged(uint32_t vwsId, char *url, char *status, uint32_t http_code)
{
    SYSTEM_STATUS       sys_status = VWS_STATUS_OK;
    VWS_JSON_Context_t  json_resp = {};
    ULONG               ansi_time = 0;
    uint8_t             time_str[STR_FORMATTED_DATE_TIME_STORAGE] = {0};

    do
    {
        if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_Context_Init(&json_resp)))
        {
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
        {
            EPGE_ERROR_DBG(("VWSCEventChanged: VWS_JSON_StartObject -> Failed"));
            break;
        }

        if (VWS_STATUS_OK != VWS_Format_Int32_Property_To_JSON(&json_resp, "id", vwsId))
        {
            EPGE_ERROR_DBG(("VWSCEventChanged: VWS_Format_Int32_Property_To_JSON "
                        "-> Failed to Add id"));
            break;
        }

        if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp, "url", url ? url : ""))
        {
            EPGE_ERROR_DBG(("VWSCEventChanged: VWS_Format_String_Property_To_JSON "
                        "-> Failed to Add url"));
            break;
        }

        if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp, "status", status))
        {
            EPGE_ERROR_DBG(("VWSCEventChanged: VWS_Format_String_Property_To_JSON "
                        "-> Failed to Add status"));
            break;
        }

        if (VWS_STATUS_OK != VWS_Format_Int32_Property_To_JSON(&json_resp, "httpCode", http_code))
        {
            EPGE_ERROR_DBG(("VWSCEventChanged: VWS_Format_Int32_Property_To_JSON "
                        "-> Failed to Add http_code"));
            break;
        }

        if (OK == ENGAPIAppBaseGetCurrentUTCTimeAsLong(&ansi_time))
        {
            status = VWSS_formatUtcTime(ansi_time, time_str);
            if ((status == VWS_STATUS_OK) && (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp, "time", time_str)))
            {
                EPGE_ERROR_DBG(("VWSCEventChanged: VWS_Format_String_Property_To_JSON "
                            "-> Failed to Add time"));
                break;
            }
        }

        if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
        {
            EPGE_ERROR_DBG(("VWSCEventChanged: VWS_JSON_EndObject -> Failed"));
            break;
        }

        EPGE_DBG(("VWSCEventChanged: JSON[%s]", json_resp.buffer));
        if (OK != SendTMSEvent(TMS_MSG_TARGET_ID_VWS_EVENT_CHANGED,
                        (uint8_t *)json_resp.buffer, json_resp.offset))
        {
            EPGE_ERROR_DBG(("SendTMSEvent for TMS_MSG_TARGET_ID_VWS_EVENT_CHANGED -> Failed"));
        }
        else
        {
            EPGE_DBG(("VWSCEventChanged: Notified VWS event status"));
        }
    }  while (0);

    if (VWS_STATUS_OK != VWS_JSON_Context_Term(&json_resp))
    {
        EPGE_ERROR_DBG(("VWSCEventChanged: VWS_JSON_Context_Term() failed"));
    }
}

static STATUS AppengTMSCommercialIconInfoChanged(void)
{
    STATUS              status = ERROR;
    VWS_JSON_Context_t  json_resp = {};

    EPGE_ENTRY_DBG(("AppengTMSCommercialIconInfoChanged"));

    do
    {
        if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_ERROR_DBG(("AppengTMSCommercialIconInfoChanged: VWS_JSON_Context_Init -> Failed"));
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
        {
            EPGE_ERROR_DBG(("AppengTMSCommercialIconInfoChanged: VWS_JSON_StartObject -> Failed"));
            break;
        }

        if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_STR_STATE,
            NOTIFY_MSG_JSON_STR_COMMERCIAL_ICON_INFO))
        {
            EPGE_ERROR_DBG(("AppengTMSCommercialIconInfoChanged: VWS_Format_String_Property_To_JSON "
                        "-> Failed to Add state"));
            break;
        }

        if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
        {
            EPGE_ERROR_DBG(("AppengTMSCommercialIconInfoChanged: VWS_JSON_EndObject -> Failed"));
            break;
        }

        EPGE_DBG(("AppengTMSCommercialIconInfoChanged: JSON[%s]", json_resp.buffer));
        if (OK != SendTMSEvent(TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED,
                        (uint8_t *)json_resp.buffer, json_resp.offset))
        {
            EPGE_ERROR_DBG(("SendTMSEvent for TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED -> Failed"));
        }
        else
        {
            status = OK;
            EPGE_DBG(("AppengTMSCommercialIconInfoChanged: Notified VWS event status"));
        }
    } while (0);

    if (VWS_STATUS_OK != VWS_JSON_Context_Term(&json_resp))
    {
        EPGE_ERROR_DBG(("AppengTMSCommercialIconInfoChanged: VWS_JSON_Context_Term() failed"));
    }
    return status;
}

static void AppengTransientSignalLockCallback(_in_ USHORT tuner_id,
        _in_ USHORT is_locked)
{
    VWS_JSON_Context_t json_resp = {0};
    UBYTE tuner_id_str[VWS_TEMP_STRING_LENGTH_8B] = {0};
    UBYTE tuning_stat_str[VWS_TEMP_STRING_LENGTH_16B] = {0};

    EPGE_ENTRY_DBG(("AppengTransientSignalLockCallback"));

    EPGE_DBG(("AppengTransientSignalLockCallback : Tuner ID [%d], Locked Status [%d] ", tuner_id, is_locked));

    snprintf((char *)tuner_id_str, VWS_TEMP_STRING_LENGTH_8B, "%u", tuner_id);

    if (!SYSTEM_STATUS_IS_OK(AppengTMSSignalLockMapTunerStatus(is_locked, tuning_stat_str)))
    {
         EPGE_ERROR_DBG(("AppengTMSSignalLockMapTunerStatus failed"));
    }
    else
    {
        do
        {
            if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
            {
                EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
                break;
            }

            if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
            {
                EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
                break;
            }

            if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                "id", (const char*) tuner_id_str))
            {
                EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add id"));
                break;
            }

            if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                "lockStatus", tuning_stat_str))
            {
                EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add lockStatus"));
                break;
            }

            if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp,
                "type", "transient"))
            {
                EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add type"));
                break;
            }

            if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
            {
                EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
                break;
            }

            EPGE_DBG(("AppengTransientSignalLockCallback : JSON Output : => [%s]\n", json_resp.buffer));

            SendTMSEvent( TMS_MSG_TARGET_ID_PRESENTATION_STATUS_TRANSIENT_SIGNAL_LOST,
                        (uint8_t *)json_resp.buffer, json_resp.offset);
        }while(0);

        VWS_JSON_Context_Term(&json_resp);
    }
    EPGE_EXIT_DBG(("AppengTransientSignalLockCallback"));
}

