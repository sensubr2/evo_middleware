/**
* Copyright (c) Synamedia Limited 2019
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
* ==================
* SettingsAndSystemStatusJSONFields.h
* ==================
* @brief This File has key/name strings of Settings and System Status JSON string
*
*/
#ifndef SETTINGS_AND_SYSTEM_STATUS_JSON_FIELD_H
#define SETTINGS_AND_SYSTEM_STATUS_JSON_FIELD_H

#define AFM_RECORD_JSON_CONTENT_ID         "ContentId"

#define AFM_CA_JSON_ID                     "id"
#define AFM_CA_JSON_TXT_MESSAGE            "txtMessage"

#define AFM_CONFLICT_JSON_INITIATOR        "initiator"
#define AFM_CONFLICT_JSON_CONFLICT_ITEMS   "conflictItems"

#define AFM_MEDIA_GATEWAY_CLIENT_DRM_STATUS             "MGW_CLIENT_DRM_STATUS"
#define AFM_MEDIA_GATEWAY_JSON_DRM_ACTIVATION_STATUS    "drmStatus"
#define AFM_MEDIA_GATEWAY_CLIENT_PROXIMITY_STATUS       "MGW_CLIENT_PROXIMITY_STATUS"
#define AFM_MEDIA_GATEWAY_JSON_PROXIMITY_STATUS         "proximityStatus"
#define AFM_MEDIA_GATEWAY_CLIENT_CONNECTEDS             "MGW_CONNECTED"
#define AFM_MEDIA_GATEWAY_CLIENT_DISCONNECTED           "MGW_DISCONNECTED"
#define AFM_MEDIA_GATEWAY_JSON_DEVIE_ID                 "deviceId"
#define AFM_MEDIA_GATEWAY_JSON_DEVIE_DISPLAY_NAME       "deviceDisplayName"

#define AFM_WIFI_JSON_NOTIFICATION_TYPE         "notificationType"
#define AFM_WIFI_JSON_PAYLOAD                   "payload"
#define AFM_WIFI_JSON_WIFI_AP_ID                "id"
#define AFM_WIFI_JSON_WIFI_SSID                 "ssid"
#define AFM_WIFI_JSON_WIFI_CONNECTION_TYPE      "connectionType"
#define AFM_WIFI_JSON_WIFI_PIN                  "pin"

#define AFM_NETWORK_JSON_INTERFACE_ID           "interfaceID"
#define AFM_NETWORK_JSON_STATE                  "state"

#define AFM_NWM_JSON_STATE                  "state"
#define AFM_NWM_JSON_REASON                 "reason"
#define AFM_NWM_JSON_ERROR_DETAIL           "error_detail"

#define AFM_DEVICE_INFO_JSON_TXT_MESSAGE    "txtMessage"
#define AFM_DEVICE_INFO_JSON_HDCP_STATUS    "hdcpStatus"
#define AFM_DEVICE_INFO_JSON_CONTENT_ID     "contentId"
#define AFM_DEVICE_INFO_JSON_CONTENT_TYPE   "contentType"

#define AFM_PING_JSON_PING_HANDLE       "pingHandle"
#define AFM_PING_JSON_ROUND_TRIP_TIME   "roundTripTime"
#define AFM_PING_JSON_PING_STATUS       "pingStatus"
#define AFM_PING_JSON_ERROR_CODE        "errorCode"

#define AFM_AUTO_STANDBY_JSON_STATE     "state"

#define AFM_BLUETOOTH_SUB_TYPE_DEVICE_DETAILS     "DEVICE_DETAILS"
#define AFM_BLUETOOTH_JSON_DEVICE_ID              "id"
#define AFM_BLUETOOTH_JSON_DEVICE_NAME            "name"
#define AFM_BLUETOOTH_JSON_FRIENDLY_NAME          "friendlyName"
#define AFM_BLUETOOTH_JSON_ICON                   "icon"
#define AFM_BLUETOOTH_JSON_PAIRED                 "paired"
#define AFM_BLUETOOTH_JSON_CONNECTED              "connected"
#define AFM_BLUETOOTH_JSON_APPEARANCE_TYPE        "appearance"

#define AFM_BLUETOOTH_SUB_TYPE_SCANNING_STATE     "SCANNING_STATUS"
#define AFM_BLUETOOTH_JSON_SCAN_ID                "scanId"
#define AFM_BLUETOOTH_JSON_SCAN_STATE             "state"
#define AFM_BLUETOOTH_JSON_NUMBER_OF_DEVICES      "numScannedDevices"

#define AFM_BLUETOOTH_SUB_TYPE_PAIRING_STATE      "PAIRING_STATUS"
#define AFM_BLUETOOTH_JSON_HANDLE                 "handle"
#define AFM_BLUETOOTH_JSON_PAIR_STATE             "state"

#define AFM_BLUETOOTH_SUB_TYPE_CONNECTION_STATE     "CONNECTION_STATUS"
#define AFM_BLUETOOTH_SUB_TYPE_DISCONNECTION_STATE  "DISCONNECTION_STATUS"
#define AFM_BLUETOOTH_SUB_TYPE_REMOVE_STATE         "REMOVE_STATUS"
#define AFM_BLUETOOTH_JSON_CONNECTION_DEVICE_ID     "id"
#define AFM_BLUETOOTH_JSON_CONNECTION_STATE         "state"

#define AFM_SIGNAL_QUALITY_JSON_TUNER_ID            "id"
#define AFM_SIGNAL_QUALITY_JSON_BIT_ERROR_RATE      "bitErrorRate"
#define AFM_SIGNAL_QUALITY_JSON_SIGNAL_STRENGTH     "signalStrength"
#define AFM_SIGNAL_QUALITY_JSON_SIGNAL_QUALITY      "signalQuality"
#define AFM_SIGNAL_QUALITY_JSON_CARRIER_NOISE_RATIO "carrierNoiseRatio"

#define AFM_SIGNAL_STATUS_JSON_TUNER_ID      "id"
#define AFM_SIGNAL_STATUS_JSON_LOCK_STATUS   "lockStatus"

#define AFM_DEVICE_THERMAL_JSON_DEVICE_TYPE     "deviceType"
#define AFM_DEVICE_THERMAL_JSON_WARNING_TYPE    "warningType"

#define AFM_CA_SYSTEM_JSON_SMART_CARD_INFO                      "smartCardInfo"
#define AFM_CA_SYSTEM_JSON_CARD_IDENTIFIER                      "id"
#define AFM_CA_SYSTEM_JSON_CARD_ID                              "cardId"
#define AFM_CA_SYSTEM_JSON_CARD_STATUS                          "cardStatus"
#define AFM_CA_SYSTEM_JSON_CARD_AUTHORISATION_STATUS            "smartCardAuthFlag"
#define AFM_CA_SYSTEM_JSON_CARD_PAIRING_STATUS                  "smartCardPairedFlag"
#define AFM_CA_SYSTEM_JSON_PERSONAL_BITS_INFO                   "personalBitsInfo"

#define AFM_CA_CARD_CONFIG_MODIFIED_EVENT_TYPE                  "CA_CARD_CONFIG_MODIFIED"
#define AFM_CA_PERSONAL_BIT_MODIFIED_EVENT_TYPE                 "CA_CARD_PERSONAL_BIT_MODIFIED"
#define AFM_CA_PVR_AUTHORIZATION_MODIFIED_EVENT_TYPE            "PVR_AUTHORIZATION_MODIFIED"

#define AFM_SYSTEM_STATUS_JSON_DEVICE_MODE      "deviceMode"

#define AFM_DEVICE_CONNECTION_JSON_STATE_OBJECT "deviceConnectionState"
#define AFM_DEVICE_CONNECTION_JSON_STATE        "state"
#define AFM_DEVICE_CONNECTION_JSON_STORAGE_TYPE "deviceType"

#define AFM_STORAGE_DEVICE_JSON_DISK_STATUS_ARRAY   "storageDeviceStatus"

#define AFM_REMINDER_EVENT_JSON_TYPE   "type"
#define AFM_REMINDER_EVENT_JSON_CONTENT_ID   "scheduleInstanceId"

#define AFM_PROVISION_JSON_APP_NAME     "appName"
#define AFM_PROVISION_JSON_STATUS       "status"
#define AFM_PROVISION_JSON_ERROR_CODE   "errorCode"

#define AFM_CUSTOMER_INFO_JSON_REG_TEL_NUM           "registeredMobile"
#define AFM_CUSTOMER_INFO_JSON_CUSTOMER_ID           "id"
#define AFM_CUSTOMER_INFO_JSON_RTN_STATUS            "rtnStatus"


#endif /*SETTINGS_AND_SYSTEM_STATUS_JSON_FIELD_H*/
