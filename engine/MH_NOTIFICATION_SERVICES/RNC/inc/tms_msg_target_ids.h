/*
Copyright (c) NDS Limited 2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
#ifndef TMS_MSG_TARGET_IDS_H_
#define TMS_MSG_TARGET_IDS_H_

#include <stdint.h>
/* All tms message target ids aka TMS_MSG_TARGET_ID (aka function id,
   aka service id, aka target component ids) are listed in
   section 5.3 for NOS-DSN-004 */

typedef uint16_t TMS_MSG_TARGET_ID;

/* generic section */
#define TMS_MSG_TARGET_ID_NULL                      ((TMS_MSG_TARGET_ID)0x0000)
#define TMS_MSG_TARGET_ID_AMS                       ((TMS_MSG_TARGET_ID)0x0004)
#define TMS_MSG_TARGET_ID_CONTENT_DIRECTORY         ((TMS_MSG_TARGET_ID)0x0005)
#define TMS_MSG_TARGET_ID_SCHEDULED_RECORDING       ((TMS_MSG_TARGET_ID)0x0006)
#define TMS_MSG_TARGET_ID_AVTRANSPORT               ((TMS_MSG_TARGET_ID)0x0007)
#define TMS_MSG_TARGET_ID_RENDERING_CONTROL         ((TMS_MSG_TARGET_ID)0x0008)
#define TMS_MSG_TARGET_ID_PPS_EVENTS                ((TMS_MSG_TARGET_ID)0x0009)
#define TMS_MSG_TARGET_ID_CCS_EVENTS                ((TMS_MSG_TARGET_ID)0x000A)
#define TMS_MSG_TARGET_ID_REAL_TIME_EVENTS          ((TMS_MSG_TARGET_ID)0x000B)
#define TMS_MSG_TARGET_ID_SOFTWARE_UPDATE           ((TMS_MSG_TARGET_ID)0x000C)
#define TMS_MSG_TARGET_ID_PAM                       ((TMS_MSG_TARGET_ID)0x000D) /* Profile Attribute Messages */
#define TMS_MSG_TARGET_ID_ENTITLEMENT_LIST          ((TMS_MSG_TARGET_ID)0x000E)
#define TMS_MSG_TARGET_ID_PANORAMA_AGENT            ((TMS_MSG_TARGET_ID)0x000F)
/* #define TMS_MSG_TARGET_ID_VGC_DRMA           ((TMS_MSG_TARGET_ID)0x0010) */
#define TMS_MSG_TARGET_ID_OPERATOR_MESSAGE          ((TMS_MSG_TARGET_ID)0x0011)
#define TMS_MSG_TARGET_ID_DRMA_ACTIVATION           ((TMS_MSG_TARGET_ID)0x0012)
#define TMS_MSG_TARGET_ID_DRMA_TIME                 ((TMS_MSG_TARGET_ID)0x0013)
#define TMS_MSG_TARGET_ID_DRMA_TIERLIST             ((TMS_MSG_TARGET_ID)0x0014)
#define TMS_MSG_TARGET_ID_DRMA_IDENTITY             ((TMS_MSG_TARGET_ID)0x0015)
#define TMS_MSG_TARGET_ID_ARR                       ((TMS_MSG_TARGET_ID)0x0016)
#define TMS_MSG_TARGET_ID_UPM_EVENTS                ((TMS_MSG_TARGET_ID)0x0017)
#define TMS_MSG_TARGET_ID_PPS_SYNC_EVENTS           ((TMS_MSG_TARGET_ID)0x0018)
#define TMS_MSG_TARGET_ID_PPS_RESULTS               ((TMS_MSG_TARGET_ID)0x0019)
#define TMS_MSG_TARGET_ID_OMS                       ((TMS_MSG_TARGET_ID)0x0020)
#define TMS_MSG_TARGET_ID_LOCAL_SYNCHRONIZATION     ((TMS_MSG_TARGET_ID)0x0021)
#define TMS_MSG_TARGET_ID_DB_INFO                   ((TMS_MSG_TARGET_ID)0x0022)
#define TMS_MSG_TARGET_ID_AUTO_STANDBY_EVENTS       ((TMS_MSG_TARGET_ID)0x0023)
#define TMS_MSG_TARGET_ID_XMPP_CONNECTION_STATUS    ((TMS_MSG_TARGET_ID)0x0024)
#define TMS_MSG_TARGET_ID_DOWNLOAD_SNOOZE_STATUS    ((TMS_MSG_TARGET_ID)0x0025)
#define TMS_MSG_TARGET_ID_CE_SCHEDULE_REBOOT_CONFIRMATION ((TMS_MSG_TARGET_ID)0x0026)
#define TMS_MSG_TARGET_ID_XMPP_SYSTEM_STATE         ((TMS_MSG_TARGET_ID)0x0028)


/*Bluetooth Related event */
#define TMS_MSG_TARGET_ID_BLUETOOTH_PAIRING_STATUS_EVENTS              ((TMS_MSG_TARGET_ID)0x0030)
#define TMS_MSG_TARGET_ID_BLUETOOTH_DEVICE_DISCOVERY_UPDATE_EVENTS     ((TMS_MSG_TARGET_ID)0x0031)
#define TMS_MSG_TARGET_ID_BLUETOOTH_SCANNING_STATUS_EVENTS             ((TMS_MSG_TARGET_ID)0x0032)
#define TMS_MSG_TARGET_ID_BLUETOOTH_CONNECTION_STATUS_EVENTS           ((TMS_MSG_TARGET_ID)0x0033)
#define TMS_MSG_TARGET_ID_BLUETOOTH_DISCONNECTION_STATUS_EVENTS        ((TMS_MSG_TARGET_ID)0x0034)
#define TMS_MSG_TARGET_ID_BLUETOOTH_REMOVE_STATUS_EVENTS               ((TMS_MSG_TARGET_ID)0x0035)
#define TMS_MSG_TARGET_ID_BLUETOOTH_AUTO_CONNECT_REQUEST_EVENTS        ((TMS_MSG_TARGET_ID)0x0036)

/* project-specific section */
#define TMS_MSG_TARGET_ID_EPG                   ((TMS_MSG_TARGET_ID)0x8001)
#define TMS_MSG_TARGET_ID_PREFS                 ((TMS_MSG_TARGET_ID)0x8002)
#define TMS_MSG_TARGET_ID_REMOTE_REMINDER       ((TMS_MSG_TARGET_ID)0x8003)
#define TMS_MSG_TARGET_ID_REMOTE_RECORDING      ((TMS_MSG_TARGET_ID)0x8004)
#define TMS_MSG_TARGET_ID_REMOTE_RECOMMENDATION ((TMS_MSG_TARGET_ID)0x8005)
#define TMS_MSG_TARGET_ID_APP_MSG               ((TMS_MSG_TARGET_ID)0x8006)


/* Evolution Local event list */
#define TMS_MSG_TARGET_ID_SCHEDULE_UPDATE                       ((TMS_MSG_TARGET_ID)0x2001)
#define TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST          ((TMS_MSG_TARGET_ID)0x2002)
#define TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_LTV_PROGRAMS          ((TMS_MSG_TARGET_ID)0x2003)
#define TMS_MSG_TARGET_ID_TOT_UPDATE                            ((TMS_MSG_TARGET_ID)0x2004)
#define TMS_MSG_TARGET_ID_TDT_UPDATE                            ((TMS_MSG_TARGET_ID)0x2005)
#define TMS_MSG_TARGET_ID_IBSI_DB_SCHEDULE_COMPLETED            ((TMS_MSG_TARGET_ID)0x2006)
#define TMS_MSG_TARGET_ID_IBSI_DB_SCHEDULE_FAILED               ((TMS_MSG_TARGET_ID)0x2007)
#define TMS_MSG_TARGET_ID_MHSI_DB_SCHEDULE_COMPLETED            ((TMS_MSG_TARGET_ID)0x2006)
#define TMS_MSG_TARGET_ID_MHSI_DB_SCHEDULE_FAILED               ((TMS_MSG_TARGET_ID)0x2007)
#define TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LOGO          ((TMS_MSG_TARGET_ID)0x2008)
#define TMS_MSG_TARGET_ID_TUNE_TO_BRODCASTER_NETWORK            ((TMS_MSG_TARGET_ID)0x2009)


/* PVR Related events*/
#define TMS_MSG_TARGET_ID_PVR_UPDATE                            ((TMS_MSG_TARGET_ID)0x2100)

#define TMS_MSG_TARGET_ID_CONFLICT_BOOKING_TUNER                ((TMS_MSG_TARGET_ID)0x2101)
#define TMS_MSG_TARGET_ID_CONFLICT_BOOKING_DISK                 ((TMS_MSG_TARGET_ID)0x2102)
#define TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_TUNER               ((TMS_MSG_TARGET_ID)0x2103)
#define TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_DISK                ((TMS_MSG_TARGET_ID)0x2104)
#define TMS_MSG_TARGET_ID_DISK_STATUS                           ((TMS_MSG_TARGET_ID)0x2105)
#define TMS_MSG_TARGET_ID_REMINDER                              ((TMS_MSG_TARGET_ID)0x2106)
#define TMS_MSG_TARGET_ID_RECORD_STARTED                        ((TMS_MSG_TARGET_ID)0x2107)
#define TMS_MSG_TARGET_ID_RECORD_STOPPED                        ((TMS_MSG_TARGET_ID)0x2108)
#define TMS_MSG_TARGET_ID_RECORD_FAILED                         ((TMS_MSG_TARGET_ID)0x2109)

/* UPM Preferences and Settings related events*/
#define TMS_MSG_TARGET_ID_SETTINGS_UPDATE_FAVORITES             ((TMS_MSG_TARGET_ID)0x2201)
#define TMS_MSG_TARGET_ID_SETTINGS_UPDATE_BLOCKED               ((TMS_MSG_TARGET_ID)0x2202)

/* Presentation events */
#define TMS_MSG_TARGET_ID_PRESENTATION_STATUS                   ((TMS_MSG_TARGET_ID)0x2300)

#define TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM       ((TMS_MSG_TARGET_ID)0x2301)
#define TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOST       ((TMS_MSG_TARGET_ID)0x2302)
#define TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK       ((TMS_MSG_TARGET_ID)0x2303)
#define TMS_MSG_TARGET_ID_PRESENTATION_STATUS_LOCKED_RECORDING  ((TMS_MSG_TARGET_ID)0x2304)
#define TMS_MSG_TARGET_ID_PRESENTATION_STATUS_LOCKED_SERVICE    ((TMS_MSG_TARGET_ID)0x2305)
#define TMS_MSG_TARGET_ID_PRESENTATION_STATUS_LOCKED_RATING     ((TMS_MSG_TARGET_ID)0x2306)
#define TMS_MSG_TARGET_ID_PRESENTATION_STATUS_TRANSIENT_SIGNAL_LOST ((TMS_MSG_TARGET_ID)0x2307)

/* System n/w events */
#define TMS_MSG_TARGET_ID_NETWORK_STATUS                        ((TMS_MSG_TARGET_ID)0x2401)
#define TMS_MSG_TARGET_ID_WIFI_STATUS                           ((TMS_MSG_TARGET_ID)0x2402)
#define TMS_MSG_TARGET_ID_NWM_STATE_UPDATE                      ((TMS_MSG_TARGET_ID)0x2403)

/* CMAF related events */
#define TMS_MSG_TARGET_ID_CMAF_ONINTENT                         ((TMS_MSG_TARGET_ID)0x2501)

/* Events group related to CA status */
#define TMS_MSG_TARGET_ID_CA_STATUS                             ((TMS_MSG_TARGET_ID)0x2600)

/* Events group related to Interactive Applications */
#define TMS_MSG_TARGET_ID_INTERACTIVE_APP_AVAILABLE             ((TMS_MSG_TARGET_ID)0x2700)
#define TMS_MSG_TARGET_ID_INTERACTIVE_FILE_AVAILABLE            ((TMS_MSG_TARGET_ID)0x2701)

/* Based on verifier events from CA/DRM, CA Message numbers
 * like CAOSD-XX(04-service unauthorised, etc) being notified in this event.
 * (refer. APP_CA_MSG_XX from videoguard.h for more message numbers)
 */
#define TMS_MSG_TARGET_ID_CA_STATUS_OSD_MESSAGE                         ((TMS_MSG_TARGET_ID)((TMS_MSG_TARGET_ID_CA_STATUS) + 1))
#define TMS_MSG_TARGET_ID_CA_STATUS_DISPLAY_MESSAGE                     ((TMS_MSG_TARGET_ID)((TMS_MSG_TARGET_ID_CA_STATUS) + 2))
#define TMS_MSG_TARGET_ID_CA_SYSTEM_XTV_SUBSCRIPTION_BIT_MODIFIED       ((TMS_MSG_TARGET_ID)((TMS_MSG_TARGET_ID_CA_STATUS) + 3))
#define TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX      ((TMS_MSG_TARGET_ID)((TMS_MSG_TARGET_ID_CA_STATUS) + 4))
#define TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_PERSONAL_BIT_MODIFIED  ((TMS_MSG_TARGET_ID)((TMS_MSG_TARGET_ID_CA_STATUS) + 5))


/* Media Gateway status */
#define TMS_MSG_TARGET_ID_MGW_STATUS                            ((TMS_MSG_TARGET_ID)0x2800)

#define TMS_MSG_TARGET_ID_MGW_STATUS_CONNECTED                  ((TMS_MSG_TARGET_ID)0x2801)
#define TMS_MSG_TARGET_ID_MGW_STATUS_DISCONNECTED               ((TMS_MSG_TARGET_ID)0x2802)
#define TMS_MSG_TARGET_ID_MGW_STATUS_NOT_CONNECTED              ((TMS_MSG_TARGET_ID)0x2803)
#define TMS_MSG_TARGET_ID_MGW_STATUS_NVRAM_RESET                ((TMS_MSG_TARGET_ID)0x2804)
#define TMS_MSG_TARGET_ID_MGW_STATUS_HDD_FORMAT                 ((TMS_MSG_TARGET_ID)0x2805)
#define TMS_MSG_TARGET_ID_MGW_CLIENT_DRM_STATUS                 ((TMS_MSG_TARGET_ID)0x2806)
#define TMS_MSG_TARGET_ID_MGW_CLIENT_PROXIMITY_STATUS           ((TMS_MSG_TARGET_ID)0x2807)
#define TMS_MSG_TARGET_ID_MGW_TOT_UPDATE                        ((TMS_MSG_TARGET_ID)0x2808)

/* Device Information */
#define TMS_MSG_TARGET_ID_DEVICE_INFO                           ((TMS_MSG_TARGET_ID)0x2900)

#define TMS_MSG_TARGET_ID_DEVICE_HDCP_STATUS                    ((TMS_MSG_TARGET_ID)((TMS_MSG_TARGET_ID_DEVICE_INFO) + 1))
#define TMS_MSG_TARGET_ID_DEVICE_PING_STATUS                    ((TMS_MSG_TARGET_ID)((TMS_MSG_TARGET_ID_DEVICE_INFO) + 2))

/* Signal Quality Status */
#define TMS_MSG_TARGET_ID_SIGNAL_QUALITY_STATUS                 ((TMS_MSG_TARGET_ID)0x3000)
#define TMS_MSG_TARGET_ID_SIGNAL_STATUS                         ((TMS_MSG_TARGET_ID)0x3001)

/* dcss LNB reprogram status */
#define TMS_MSG_TARGET_ID_DCSS_REPROGRAM_STATUS                 ((TMS_MSG_TARGET_ID)0x3100)

#define TMS_MSG_TARGET_ID_NETWORK_SCAN_STATE                    ((TMS_MSG_TARGET_ID)0x3200)

/* Data2IRD, DATA2EPG,etc events */
#define TMS_MSG_TARGET_ID_GENERIC_MSG                           ((TMS_MSG_TARGET_ID)0x2B00)

/* System Events */
#define TMS_MSG_TARGET_ID_THERMAL_STATE                         ((TMS_MSG_TARGET_ID)0x2C00)
#define TMS_MSG_TARGET_ID_SYSTEM_STATE                          ((TMS_MSG_TARGET_ID)0x2C01)

/* Device Status.*/
#define TMS_MSG_TARGET_ID_DEVICE_CONNECTION_STATUS              ((TMS_MSG_TARGET_ID)0x2D00)
/* Subscription Status*/
#define TMS_MSG_TARGET_ID_SE_STATUS                             ((TMS_MSG_TARGET_ID)0x2D01)

/*system settings update*/
#define TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT               ((TMS_MSG_TARGET_ID)0x2E00)
#define TMS_MSG_TARGET_ID_SETTINGS_INITIALIZED_NOTIFY_EVENT    ((TMS_MSG_TARGET_ID)0x2E01)

/* Bmail Status */
#define TMS_MSG_TARGET_ID_BMAIL_STATUS                          ((TMS_MSG_TARGET_ID)0x2E02)

/* Customer Info changed for RTN update */
#define TMS_MSG_TARGET_ID_CUSTOMER_INFO_CHANGED                 ((TMS_MSG_TARGET_ID)0x2E03)

#define TMS_MSG_TARGET_ID_PROVISION_STATUS                      ((TMS_MSG_TARGET_ID)0x2E04)

/* Battery Status */
#define TMS_MSG_TARGET_ID_BATTERY_STATUS                        ((TMS_MSG_TARGET_ID)0x2E05)

/*rcu ota info*/
#define TMS_MSG_TARGET_ID_RCU_OTA_STATUS_EVENTS                 ((TMS_MSG_TARGET_ID)0x2E06)

/* QR Code Response status */
#define TMS_MSG_TARGET_ID_QR_CODE_RESPONSE_STATUS               ((TMS_MSG_TARGET_ID)0x2E07)

/* Watermark Event */
#define TMS_MSG_TARGET_ID_WATERMARK_EVENTS                      ((TMS_MSG_TARGET_ID)0x2E08)

/* VWS event */
#define TMS_MSG_TARGET_ID_VWS_EVENT_CHANGED                     ((TMS_MSG_TARGET_ID)0x2E09)

/* Commercial Icon Info event */
#define TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED          ((TMS_MSG_TARGET_ID)0x2E0A)

#endif /* TMS_MSG_TARGET_IDS_H_ */

