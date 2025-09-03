/*
    Copyright (c) Synamedia Limited 
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef _BTMANAGER_H_
#define _BTMANAGER_H_

/*! \mainpage
 * \section intro_sec Introduction
 *  Bluetooth Manager Interface
 *
 * This Document contains the interfaces of bluetooth Manager component.
 * These interfaces are designed to provide bluetooth services to applications.\n
 * This document is to help the bluetooth manager component developers and the application
 * framework developers.
 * \attention All the interfaces are \b syncronous unless otherwise specified as \b asyncronous.
 *
 */


/*! \file btmanager.h
 *  \brief Bluetooth Manager Component Interface
 *
 * This file contains the interfaces to develop bluetooth manager.
 * These interfaces are designed to abstract evolution middleware from the underlying
 * bluetooth drivers and their dependent components to support bluetooth.\n
 * This document is to help the bluetooth manager component developers and the middleware
 * developers.
 * The interfaces are sub categorised into
 * \attention All the interfaces are \b syncronous unless otherwise specified as \b asyncronous.
 */

/*! \addtogroup Manager_Limits
* Length/size limits of the datastructures or elements of Bluetooth Manager
* @{
*/
#define BTM_DEVICE_ADDRESS_LENGTH           (20)        /*!< Maximum length of a Bluetooth Device Address.\n  \b Example F8:2F:A8:EC:AE:5B  */
#define BTM_DEVICE_NAME_LENGTH              (64)        /*!< Maximum length of Bluetooth Device Name/ Friendly Name. \n  \b Example STB1, Phone1*/
#define BTM_DEVICE_ICON_NAME_LENGTH         (64)        /*!< Maximum length of Bluetooth Device Catagory.\n  \b Example Computer, Telephony, Computer:Laptop,... */
#define BTM_DEVICE_SERVICE_UUIDS_LENGTH     (40)        /*!< Maximum length of Bluetooth Device's Service UUID.\n  \b Example 00001101-0000-1000-8000-00805F9B34FB */
#define BTM_PINCODE_LENGTH                  (16)        /*!< Maximum length of Passkey.\n  \b Example 000123 */
#define BTM_DEVICE_TRANSPORT_LENGTH         (10)        /*!< Maximum length of tranport length.\n  \b Example "auto","bredr","le" */
#define BTM_DEVICE_APPEARANCE_NAME_LENGTH   (64)        /*!< Maximum length of appearance.\n  \b Example "Remote control","audio-card"*/
#define BTM_DEVICE_STORAGE_PATH_LENGTH      (64)        /*!< Maximum length of Bluetooth Storage location. e.g. /mnt/flash/bluetooth >*/
#define BTM_GATT_UUID_PROPERTY_VALUE_LENGTH (10)        /*!< Maximum legth supported for UUID propert Value length; Need to be revisited */


/*! @}*/

/*! \addtogroup Manager_Configuration
* Configurations of Bluetooth Manager.
* \attention Here the default values are shown.\n These values can be configured when building the bluetooth manager component.
*  @{
*/
#ifndef BTM_MAX_ADAPTERS_SUPPORTED
#define BTM_MAX_ADAPTERS_SUPPORTED          1           /*!<  Maximum Number of Bluetooth Adapters to be supported by Bluetooth Manager. */
#endif


#ifndef BTM_MAX_SCAN_DEVICES_PER_ADAPTER
#define BTM_MAX_SCAN_DEVICES_PER_ADAPTER     (25)       /*!<  Maximum Number of remote devices to be cached per adapter in the scan result. */
#endif

#ifndef BTM_MAX_SERVICES_PER_DEVICES
#define BTM_MAX_SERVICES_PER_DEVICES        (50)        /*!<  Maximum Number of services to be cached per remote device in the scan result. */
#endif

#ifndef BTM_MAX_PAIRED_DEVICES_PER_ADAPTER
#define BTM_MAX_PAIRED_DEVICES_PER_ADAPTER  (5)       /*!<  Maximum Number of remote devices to be cached per adapter in the scan result. */
#endif

#ifndef BTM_MAX_CONNECTED_DEVICES_PER_ADAPTER
#define BTM_MAX_CONNECTED_DEVICES_PER_ADAPTER  (5)       /*!<  Maximum Number of remote devices to be cached per adapter in the scan result. */
#endif

#ifndef BTM_MAX_SERVICE_FILTERS
#define BTM_MAX_SERVICE_FILTERS          5           /*!<  Maximum Number of Bluetooth Adapters to be supported by Bluetooth Manager. */
#endif

#define BTM_GATT_UUID_FLAG_BROADCAST              0x0001
#define BTM_GATT_UUID_FLAG_READ                   0x0002
#define BTM_GATT_UUID_FLAG_WRITE_WITHOUT_RESPONSE 0x0004
#define BTM_GATT_UUID_FLAG_WRITE                  0x0008
#define BTM_GATT_UUID_FLAG_NOTIFY                 0x0010
#define BTM_GATT_UUID_FLAG_INDICATE               0x0020
#define BTM_GATT_UUID_FLAG_AUTH_WRITE             0x0040
#define BTM_GATT_UUID_FLAG_RELIABLE_WRITE         0x0080
#define BTM_GATT_UUID_FLAG_WRITABLE_AUX           0x0100
#define BTM_GATT_UUID_FLAG_ENCRIPT_READ           0x0200
#define BTM_GATT_UUID_FLAG_ENCRIPT_WRITE          0x0400
#define BTM_GATT_UUID_FLAG_ENCRIPT_AUTH_READ      0x0800
#define BTM_GATT_UUID_FLAG_ENCRIPT_AUTH_WRITE     0x1000
#define BTM_GATT_UUID_FLAG_SECURE_READ            0x2000
#define BTM_GATT_UUID_FLAG_SECURE_WRTE            0x4000
#define BTM_GATT_UUID_FLAG_AUTHORIZE              0x8000


/*! @}*/

#define BTM_REQUEST_ID_INVALID          (0xFFFFFFFF)
#define BTM_DEVICE_ADDRESS_INVALID      ""
#define BTM_MAX_ACTION_RESPONSE_CALLBACK 3

#define BTM_RCU_APPEARANCE_TYPE "Remote Control"
#define BTM_HEADSET_ICON "audio-card"
#define BTM_UNKNOWN_ICON "Unknown"

/*! \addtogroup Manager_common
* Common data types
*  @{
*/
/*! @}*/

typedef ULONG BTM_REQUEST_HANDLE;
typedef unsigned int UINT;      /* Unsigned  8 bit quantity. We need this for BTM_SCAN_RESULT, but not included in type.h*/

typedef enum btmd_dev_type
{
    BTMD_DEV_TYPE_RCU,
    BTMD_DEV_TYPE_HEADSET,
    BTMD_DEV_TYPE_UNKNOWN
}BTMD_DEV_TYPE;

typedef enum tag_btm_device_type
{
    BTM_DEVICE_TYPE_UNKNOWN,
    BTM_DEVICE_TYPE_PLUGABLE

}BTM_DEVICE_TYPE;

typedef enum tag_btm_gatt_resource_type
{
    BTM_GATT_RESOURCE_TYPE_OTA,
    BTM_GATT_RESOURCE_TYPE_VOICE,
    BTM_GATT_RESOURCE_TYPE_BATTERY_LEVEL,
    BTM_GATT_RESOURCE_TYPE_NONE
}BTM_GATT_RESOURCE_TYPE;

typedef enum tag_btm_gatt_uuid_property_type
{
    BTM_GATT_UUID_PROPERTY_TYPE_STATE_CHANGE = 0x01,
    BTM_GATT_UUID_PROPERTY_TYPE_FLAG = 0x02,
    BTM_GATT_UUID_PROPERTY_TYPE_VALUE = 0x04,
    BTM_GATT_UUID_PROPERTY_TYPE_PRIMARY =0x08
}BTM_GATT_UUID_PROPERTY_TYPE;

/*! \addtogroup Manager_Capabilites
* This section provides the details of Bluetooth Manager capabilities.\n
* This includes constants, data structures, interfaces and events related to
* bluetooth manager capabilites
*  @{
*/
/*!
* Possible Input Output Methods of the system inwhich the bluetooth device is integrated
* Mainly used when pairing bluetooth devices
*/
/*! @}*/

/*! \addtogroup Bluetooth_Adapter
* This section provides the details of Bluetooth Adapter related functionalities.\n
* This includes constants, data structures, interfaces and events related to
* bluetooth adapter
*  @{
*/
/*!
* List of Bluetooth Adapter Properties.
*
* Some of the properties are read only.\n
* Some of them can be overwritten by the application/ user.\n
* some of them are only used by the components in bluetooth application.\n
*/
typedef enum tag_btm_adaptor_property
{
    BTM_ADAPTOR_PROPERTY_ADDRESS,                   /*!< Adapter Device Address. <b> string [readonly] </b> */
    BTM_ADAPTOR_PROPERTY_CLASS,                     /*!< Adapter Device Class. <b> uint32 [readonly] </b> */
    BTM_ADAPTOR_PROPERTY_NAME,                      /*!< Adapter Device Name. <b> string [readonly] </b> */
    BTM_ADAPTOR_PROPERTY_FRIENDLY_NAME,             /*!< Adapter Device Friendly. <b> string [readwrite] </b> */
    BTM_ADAPTOR_PROPERTY_POWERED,                   /*!< Adapter Device Powered. <b> Boolean [readwrite] </b> */
    BTM_ADAPTOR_PROPERTY_DISCOVERABLE,              /*!< Adapter Device Discoverable. <b> Boolean [readwrite] </b> */
    BTM_ADAPTOR_PROPERTY_PAIRABLE,                  /*!< Adapter Device Pairable. <b> Boolean [readwrite] </b> */
    BTM_ADAPTOR_PROPERTY_PAIRABLE_TIMEOUT,          /*!< Adapter Device Pairable Timeout. <b> uint32 [readwrite] </b> */
    BTM_ADAPTOR_PROPERTY_DISCOVERABLE_TIMEOUT,      /*!< Adapter Device Discoverable Timeout. <b> uint32 [readwrite] </b> */
    BTM_ADAPTOR_PROPERTY_DISCOVERING,               /*!< Adapter Device Discovering. <b> Boolean [readonly] </b> */
    BTM_ADAPTOR_PROPERTY_PAIRED_DEVICES,            /*!< Adapter Device Paired Device Addresses. <b> String [] [readonly] </b> */
    BTM_ADAPTOR_PROPERTY_SERVICE_UUIDS              /*!< Adapter Device Services. <b> String [] [readonly] </b> */

} BTM_ADAPTOR_PROPERTY;
/*! @}*/

/*! \addtogroup Remote_Device
* This section provides the details of Bluetooth Remote Devices related functionalities.\n
* This includes constants, data structures, interfaces and events related to
* bluetooth remote devices and services
*  @{
*/

/*!
* List of Bluetooth Remote Device Properties
*
* Some of the properties are read only.\n
* Some of them can be overwritten by the application/ user.\n
* some of them are only used by the components in bluetooth application.\n
*
*/
typedef enum tag_btm_remote_dev_property
{
    BTM_REMOTE_DEV_PROPERTY_ADDRESS,                /*!< Remote Device Address. <b> string [readonly] </b> */
    BTM_REMOTE_DEV_PROPERTY_CLASS,                  /*!< Remote Device Class. <b> uint32 [readonly] </b> */
    BTM_REMOTE_DEV_PROPERTY_NAME,                   /*!< Remote Device Name. <b> string [readonly] </b> */
    BTM_REMOTE_DEV_PROPERTY_FRIENDLY_NAME,          /*!< Remote Device Friendly Name. <b> string [readwrite] </b>*/
    BTM_REMOTE_DEV_PROPERTY_VENDOR,                 /*!< Remote Device Vendor ID. <b> uint16 [readonly] </b> */
    BTM_REMOTE_DEV_PROPERTY_VENDOR_SOURCE,          /*!< Remote Device Vendor Source. <b> uint16 [readonly] </b> */
    BTM_REMOTE_DEV_PROPERTY_PRODUCT,                /*!< Remote Device Product ID. <b> uint16 [readonly] </b> */
    BTM_REMOTE_DEV_PROPERTY_VERSION,                /*!< Remote Device Product Version. <b> uint16 [readonly] </b> */
    BTM_REMOTE_DEV_PROPERTY_ICON,                   /*!< Remote Device Catagory. <b> string [readonly] </b> */
    BTM_REMOTE_DEV_PROPERTY_SERVICE_UUIDS,          /*!< Remote Device Service UUIDs. <b> string [] [readonly] </b> */
    BTM_REMOTE_DEV_PROPERTY_SERVICES,               /*!< Remote Device Service Handles.<b>  string [] [readonly] </b>*/
    BTM_REMOTE_DEV_PROPERTY_PAIRED,                 /*!< Remote Device Paired. <b> boolean [readonly] </b> */
    BTM_REMOTE_DEV_PROPERTY_CONNECTED,              /*!< Remote Device Connected. <b> boolean [readonly] </b> */
    BTM_REMOTE_DEV_PROPERTY_TRUSTED,                /*!< Remote Device Trusted. <b> boolean [readwrite] </b> */
    BTM_REMOTE_DEV_PROPERTY_BLOCKED,                /*!< Remote Device Blocked. <b> boolean [readwrite] </b> */
    BTM_REMOTE_DEV_PROPERTY_NODES,                  /*!< Remote Device Nodes. <b> string[] [readonly] </b>*/
    BTM_REMOTE_DEV_PROPERTY_ADAPTER,                /*!< Adapter assocaited with the Remote Device. <b> string [readonly] </b> */
    BTM_REMOTE_DEV_PROPERTY_LEGECY_PAIRING          /*!< Remote Device supports Legecy Pairing. <b> boolean [readonly] </b> */

}BTM_REMOTE_DEV_PROPERTY;

typedef enum tag_btm_scan_filter_by
{
    BTM_SCAN_FILTER_BY_SERVICE_UUID     = 0x00000001,
    BTM_SCAN_FILTER_BY_RSSI             = 0x00000002,
    BTM_SCAN_FILTER_BY_PATHLOSS         = 0x00000004,
    BTM_SCAN_FILTER_BY_TRANSPORT        = 0x00000008

}BTM_SCAN_FILTER_BY;

typedef enum tag_btm_response
{
    BTM_RESPONSE_OK             = 100,
    BTM_RESPONSE_NOT_OK,
    BTM_RESPONSE_TIMED_OUT,
    BTM_RESPONSE_REQUEST_NOT_PROCESSED
}BTM_RESPONSE;

typedef enum tag_btm_pairing_status
{
    BTM_PAIRING_STATUS_INIT,
    BTM_PAIRING_STATUS_SUCCEED,
    BTM_PAIRING_STATUS_FAILED,
    BTM_PAIRING_TIMEOUT,
    BTM_PAIRING_DEVICE_NOT_FOUND,
    BTM_ALREADY_PAIRED
}BTM_PAIRING_STATUS;

typedef enum tag_btm_device_remove_status
{
    BTM_DEVICE_REMOVE_SUCCEED,
    BTM_DEVICE_REMOVE_FAILED
}BTM_DEVICE_REMOVE_STATUS;

typedef enum tag_btm_device_connection_status
{
    BTM_DEVICE_CONNECTED,
    BTM_DEVICE_CONNECT_TIMEOUT,
    BTM_DEVICE_CONNECT_NOT_PROCESSED,
    BTM_DEVICE_DISCONNECTED,
    BTM_DEVICE_DISCONNECT_TIMEOUT,
    BTM_DEVICE_DISCONNECT_NOT_PROCESSED,

}BTM_DEVICE_CONNECTION_STATUS;

typedef enum tag_btm_device_media_transport_status
{
    BTM_DEVICE_MEDIA_TRANSPORT_STATUS_IDLE,
    BTM_DEVICE_MEDIA_TRANSPORT_STATUS_ACTIVE,
}BTM_DEVICE_MEDIA_TRANSPORT_STATUS;

typedef enum tag_btm_device_gatt_uuid_type
{
    BTM_DEVICE_GATT_UUID_TYPE_SERVICE,
    BTM_DEVICE_GATT_UUID_TYPE_CHARACTERISTIC,
    BTM_DEVICE_GATT_UUID_TYPE_DESCRIPTOR
}BTM_DEVICE_GATT_UUID_TYPE;

typedef enum tag_btm_device_gatt_uuid_state
{
    BTM_DEVICE_GATT_UUID_STATE_ADDED,
    BTM_DEVICE_GATT_UUID_STATE_REMOVED,
    BTM_DEVICE_GATT_UUID_STATE_WRITE_ACQUIRED,
    BTM_DEVICE_GATT_UUID_STATE_STOP_WRITE_ACQUIRED,
    BTM_DEVICE_GATT_UUID_STATE_NOTIFY_ACUIRED,
    BTM_DEVICE_GATT_UUID_STATE_STOP_NOTIFY_ACUIRED,
    BTM_DEVICE_GATT_UUID_STATE_NOTIFYING,
    BTM_DEVICE_GATT_UUID_STATE_STOP_NOTIFY
}BTM_DEVICE_GATT_UUID_STATE;

typedef enum tag_btm_rcu_ota_status 
{
    BTM_RCU_OTA_STATUS_VERSION_AVAILABLE,
    BTM_RCU_OTA_STATUS_STARTED,
    BTM_RCU_OTA_STATUS_STOPPED,
    BTM_RCU_OTA_STATUS_ABORTED,
    BTM_RCU_OTA_STATUS_IN_PROGRESS,
    BTM_RCU_OTA_STATUS_COMPLETED,
    BTM_RCU_OTA_STATUS_FAILED,
    BTM_RCU_OTA_STATUS_BATTERY_LOW,
    BTM_RCU_OTA_STATUS_NOT_CONNECTED,
    BTM_RCU_OTA_STATUS_NONE
} BTM_RCU_OTA_STATUS;

typedef enum tag_btm_scanning_state
{
    BTM_SCANNING_STARTED,
    BTM_SCANNING_STOPPED,
    BTM_SCANNING_TIMEOUT,
    BTM_SCANNING_FAILED,
    BTM_SCANNING_IDLE
}BTM_SCANNING_STATE;

typedef enum tag_btm_pairing_request
{
    BTM_PAIRING_REQUEST_PASSKEY,                    /*!< Request applcation for passkey */
    BTM_PAIRING_REQUEST_PASSKEY_CONFIRMATION,       /*!< Request applcation for passkey Confirmation */
    BTM_PAIRING_REQUEST_PINCODE,                    /*!< Request applcation for pincode */
    BTM_PAIRING_REQUEST_DISPLAY_PASSKEY,            /*!< Request applcation to display passkey */
    BTM_PAIRING_REQUEST_DISPLAY_PINCODE,            /*!< Request applcation to display pincode */
    BTM_PAIRING_REQUEST_CANCELATION,                 /*!< Cancel the application request */
    BTM_PAIRING_REQUEST_INVALID = 0xFF
}BTM_PAIRING_REQUEST;

typedef enum tag_btm_register_action
{
    BTM_REGISTER_ACTION_START_SCAN,
    BTM_REGISTER_ACTION_STOP_SCAN,
    BTM_REGISTER_ACTION_DEVICE_FOUND,
    BTM_REGISTER_ACTION_PAIRING_STATUS,
    BTM_REGISTER_ACTION_REMOVE_DEVICE
}BTM_REGISTER_ACTION;

/*! \addtogroup Manager_Events
* This section provides the details of Bluetooth manager related events.\n
* This includes interfaces and data structures related to event handling
*  @{
*/
/*!
* Bluetooth manager event ids
*/
/*! @}*/
/*! \addtogroup Manager_common
*  @{
*/

typedef USHORT BTM_ADAPTER_ID;                    /*!< Bluetooth Adapter Interface Name.\n \b Example hci0,hci1,...*/
typedef UBYTE BTM_SERVICE_UUID[BTM_DEVICE_SERVICE_UUIDS_LENGTH]; /*!< Bluetooth Device's Service UUID.\n  \b Example 00001101-0000-1000-8000-00805F9B34FB */

/*!
* \b BTM_PROPERTY_VAL
* union of the different data types of a device property
*  \attention This is used only for the properties that can be modified by the application/ user.\n
* Refer the repective property to know its datatype.
*/
typedef union tag_btm_property_val
{
    UINT    val_word;       /*!< Property value is a uint32 */
    UINT    val_bool;       /*!< Property value is a boolean */
    UBYTE    *val_str;       /*!< Property value is a string */

}BTM_PROPERTY_VAL;

typedef struct tag_btm_gatt_uuid_value
{
    uint8_t data[BTM_GATT_UUID_PROPERTY_VALUE_LENGTH];
    uint8_t len;
}BTM_GATT_UUID_VALUE;

typedef struct tag_btm_device_uuid_property_val
{
    uint8_t primary;
    uint32_t flag;
    BTM_DEVICE_GATT_UUID_STATE uuid_state;
    BTM_GATT_UUID_VALUE value;
}BTM_DEVICE_GATT_UUID_PROPERTY_VAL;

/*! @}*/
typedef struct tag_btm_scan_filter
{
    UINT               filter_by;
    BTM_SERVICE_UUID    uuids[BTM_MAX_SERVICE_FILTERS];
    SHORT               rssi;
    USHORT              pathloss;
    UBYTE               transport[BTM_DEVICE_TRANSPORT_LENGTH];

}BTM_SCAN_FILTER;


/*!
* Bluetooth Adapter Information
*/
typedef struct tag_btm_adapter_info
{
    UBYTE   address[BTM_DEVICE_ADDRESS_LENGTH];         /*!< Adapter Device Address */
    UINT   dev_class;                                  /*!< Adapter Device class */
    UBYTE   friendly_name[BTM_DEVICE_NAME_LENGTH];      /*!< Adapter Device Friendly Name */
    UBYTE   discoverable;                               /*!< Adapter Device is discoverable by other Bluetooth Devices or not */
    UBYTE   powered;                                    /*!< Adapter Device is powered or not */
    UBYTE   pairable;                                   /*!< Adapter Device is pairable with other Bluetooth Devices */
    UBYTE   discovering;                                /*!< Adapter Device is currently discovering other Bluetooth Devices */
    UINT   pairable_timeout;                           /*!< Adapter Device's Pairable timeout in seconds */
    UINT   discoverable_timeout;                       /*!< Adapter Device's Discoverable timeout in seconds */

}BTM_ADAPTER_INFO;

/*!
* Bluetooth Remote Device discovery result
*/
typedef struct tag_btm_scan_result
{
    UBYTE   address[BTM_DEVICE_ADDRESS_LENGTH];         /*!< Address of the Remote Bluetooth Device */
    UBYTE   name[BTM_DEVICE_NAME_LENGTH];               /*!< name of the Remote Bluetooth Device */
    UBYTE   friendly_name[BTM_DEVICE_NAME_LENGTH];      /*!< Friendly name of the Remote Bluetooth Device */
    UBYTE   icon[BTM_DEVICE_ICON_NAME_LENGTH];          /*!< Device Catagory of the Remote Bluetooth Device */
    UBYTE   appearance[BTM_DEVICE_APPEARANCE_NAME_LENGTH];
    UINT   dev_class;                                  /*!< Device Class of the Remote Bluetooth Device */
    SHORT   rssi;                                       /*!< Last Known RSSI value of the Remote Bluetooth Device */
    UBYTE   paired;                                     /*!< Remote Bluetooth Device is already paired or not */
    UBYTE   connected;                                  /*!< Remote Bluetooth Device is already connected or not */
    UBYTE   legacy_pairing;                             /*!< Remote Bluetooth Device support legacy pairing or not */
    UBYTE   broadcaster;                                /*!< Remote Bluetooth Device is a Broadcaster or not */
    UBYTE   servicesresolved;                                    /*!< Remote Bluetooth Device's services are resolved or not */
    UBYTE   num_services;                               /*!< Number of services provided by the Remote Device */
    UBYTE   battery_percentage;                         /*!< Battery percentage of  the Remote Device */
    BTM_SERVICE_UUID services[BTM_MAX_SERVICES_PER_DEVICES]; /*!< List of the service UUID */
}BTM_SCAN_RESULT;

/*! @}*/

/*! \addtogroup Remote_Device
*
*  @{
*/

/*!
* Remote Bluetooth Device Identifier
*/
typedef struct tag_btm_remote_device
{
    UBYTE    address[BTM_DEVICE_ADDRESS_LENGTH];         /*!< Address of the Remote Bluetooth Device */

}BTM_REMOTE_DEVICE;

/*!
* Remote Bluetooth Device Information
*/
typedef struct tag_btm_remote_device_info
{
    UBYTE   address[BTM_DEVICE_ADDRESS_LENGTH];         /*!< Address of the Remote Bluetooth Device */
    UBYTE   name[BTM_DEVICE_NAME_LENGTH];               /*!< name of the Remote Bluetooth Device */
    UBYTE   friendly_name[BTM_DEVICE_NAME_LENGTH];      /*!< Friendly name of the Remote Bluetooth Device */
    UBYTE   icon[BTM_DEVICE_ICON_NAME_LENGTH];             /*!< Device Catagory of the Remote Bluetooth Device */
    UBYTE   appearance[BTM_DEVICE_APPEARANCE_NAME_LENGTH];
    UINT   dev_class;                                /*!< Device Class of the Remote Bluetooth Device */
    USHORT  vendor;                                   /*!< Vendor ID of the Remote Bluetooth Device */
    USHORT  vendor_source;                            /*!< Vendor Source of the Remote Bluetooth Device */
    USHORT  product;                                  /*!< Product ID of the Remote Bluetooth Device */
    USHORT  version;                                  /*!< Version of the Remote Bluetooth Device */
    UBYTE   paired;                                     /*!< Remote Bluetooth Device is paired or not */
    UBYTE   connected;                                  /*!< Remote Bluetooth Device is connected or not */
    UBYTE   legacy_pairing;                             /*!< Remote Bluetooth Device supports Legecy Pairing or not */
    UBYTE   trusted;                                    /*!< Remote Bluetooth Device is trusted or not */
    UBYTE   blocked;                                    /*!< Remote Bluetooth Device is Blocked or not */
    UBYTE   servicesresolved;                                    /*!< Remote Bluetooth Device's services are resolved or not */
    UBYTE   num_services;                               /*!< Number of services provided by the Remote Device */
    BTM_SERVICE_UUID services[BTM_MAX_SERVICES_PER_DEVICES]; /*!< List of the service UUID */
}BTM_REMOTE_DEVICE_INFO;
/*! @}*/

typedef struct tag_btm_pl_pairing_status
{
    BTM_ADAPTER_ID      adapter_id;
    BTM_REQUEST_HANDLE  h_request;
    BTM_PAIRING_STATUS  status;
    char address[BTM_DEVICE_ADDRESS_LENGTH];
    BTMD_DEV_TYPE dev_type;
}BTM_PL_PAIRING_STATUS;

typedef struct tag_btm_pl_device_remove_status
{
    BTM_ADAPTER_ID  adapter_id;
    char addr[BTM_DEVICE_ADDRESS_LENGTH];
    BTM_DEVICE_REMOVE_STATUS status;

}BTM_PL_DEVICE_REMOVE_STATUS;

typedef struct tag_btm_pl_scanning_status
{
    BTM_SCANNING_STATE state;
    uint32_t num_scanned_devices;
}BTM_PL_SCANNING_STATUS;

typedef struct tag_btm_pl_connect_status
{
    BTM_DEVICE_CONNECTION_STATUS ev_connect;
    BTM_REQUEST_HANDLE  h_request;
    BTM_REMOTE_DEVICE_INFO device;

}BTM_PL_CONNECT_STATUS;

typedef struct tag_btm_pl_service_resolve_status
{
    UBYTE is_connected;
    UBYTE is_paired;
    UBYTE service_resolved;
    BTMD_DEV_TYPE device_type;
    char addr[BTM_DEVICE_ADDRESS_LENGTH];
}BTM_PL_SERVICE_RESOLVE_STATUS;

typedef struct tag_btm_pl_media_transport_status
{
    BTM_DEVICE_MEDIA_TRANSPORT_STATUS status;
    char    address[BTM_DEVICE_ADDRESS_LENGTH];         /*!< Address of the Remote Bluetooth Device */

}BTM_PL_MEDIA_TRANSPORT_STATUS;

typedef struct tag_btm_pl_device_update
{
    char    address[BTM_DEVICE_ADDRESS_LENGTH];         /*!< Address of the Remote Bluetooth Device */
    char    name[BTM_DEVICE_NAME_LENGTH];               /*!< name of the Remote Bluetooth Device */
    char    friendly_name[BTM_DEVICE_NAME_LENGTH];      /*!< Friendly name of the Remote Bluetooth Device */
    char    icon[BTM_DEVICE_ICON_NAME_LENGTH];          /*!< Device Catagory of the Remote Bluetooth Device */
    char    appearance[BTM_DEVICE_APPEARANCE_NAME_LENGTH];
    uint32_t  dev_class;                                /*!< Device Class of the Remote Bluetooth Device */
    int16_t rssi;                                       /*!< Last Known RSSI value of the Remote Bluetooth Device */
    uint8_t paired;                                     /*!< Remote Bluetooth Device is already paired or not */
    uint8_t connected;                                  /*!< Remote Bluetooth Device is already connected or not */
    uint8_t legacy_pairing;                             /*!< Remote Bluetooth Device support legacy pairing or not */
    uint8_t broadcaster;                                /*!< Remote Bluetooth Device is a Broadcaster or not */
    uint8_t servicesresolved;
    uint8_t num_services;                               /*!< Number of services provided by the Remote Device */
    BTM_SERVICE_UUID services[BTM_MAX_SERVICES_PER_DEVICES];        /*!< List of the service UUID */
}BTM_PL_DISCOVERY_UPDATE_STATUS;

typedef struct tag_btm_pl_passkey_confirmation
{
    ULONG    pass_key;

}BTM_PL_PASSKEY_CONFIRMATION;

typedef struct tag_btm_pl_pincode_confirmation
{
    UBYTE    pincode[BTM_PINCODE_LENGTH];

}BTM_PL_PINCODE_CONFIRMATION;

typedef union tag_btm_pairing_request_info
{
    BTM_PL_PASSKEY_CONFIRMATION passkey;
    BTM_PL_PINCODE_CONFIRMATION pincode;
}BTM_PAIRING_REQUEST_INFO;

typedef struct tag_btm_pl_pairing_confirmation_request
{
    BTM_ADAPTER_ID        adapter_id;
    BTM_REQUEST_HANDLE    h_request;
    char remote_address[BTM_DEVICE_ADDRESS_LENGTH];
    BTM_PAIRING_REQUEST request;
    BTM_PAIRING_REQUEST_INFO    info;

}BTM_PL_PAIRING_CONFIRMATION_REQUEST;


typedef struct tag_btm_pl_action_response_data
{
    BTM_REGISTER_ACTION                               action;
    BTM_ADAPTER_ID        adapter_id;
    char remote_address[BTM_DEVICE_ADDRESS_LENGTH];

}BTM_PL_ACTION_RESPONSE_DATA;

typedef struct tag_btm_pl_remove_all_data
{
    BTM_ADAPTER_ID        adapter_id;
}BTM_PL_REMOVE_ALL_DATA;

typedef struct tag_btm_pl_device_gatt_status
{
    BTMD_DEV_TYPE device_type;
    BTM_GATT_RESOURCE_TYPE resource_type;
    BTM_DEVICE_GATT_UUID_PROPERTY_VAL uuid_prop;
    BTM_DEVICE_GATT_UUID_TYPE uuid_type;
    uint32_t uuid_prop_type; /*It shall hold values of BTM_GATT_UUID_PROPERTY_TYPE*/
    int uuid_fd;
    char uuid[BTM_DEVICE_SERVICE_UUIDS_LENGTH];
    char dev_addr[BTM_DEVICE_ADDRESS_LENGTH];
}BTM_PL_DEVICE_GATT_STATUS;

typedef struct tag_btm_pl_rcu_ota_download_status
{
    ULONG              download_percent;
    BTM_RCU_OTA_STATUS status;
    char               remote_address[BTM_DEVICE_ADDRESS_LENGTH];
} BTM_PL_RCU_OTA_DOWNLOAD_STATUS;

typedef STATUS (*NotificationEventhandler) (ULONG event, void* payload);

typedef void (*NotifyBTMActionCallback)(void* payload);

 /*!
 * \brief  This interface is to initialise the bluetooth manager component.
 *
 * As part of this the bluetooth manager shall initialise it's internal data structures.\n
 * It shall create all the threads needed to operate.
 * Once the interface returns, Middleware can make any other manager interface
 *
 * \param[in] priority - thread priority assigned to bluetooth manager component
 *
 * \return  0 on sucess.\n -1 on failure.
 * \sa BTM_Start, BTM_Terminate
 */
STATUS BTM_Initialise(void);

 /*!
 * \brief  This interface is to start the bluetooth manager component.
 *
 * Middleware should make sure all the underlying drivers are ready before calling this.\n
 * Bluetooth manager shall start accessing the bluetooth devices and it can start sending events to middleware.\n
 * For instance, Bluetooth manager shall start reporting the adapters found in the system to middleware.
 * Bluettoh manager can start accepting connection requests from remote devices, and so on.
 *
 * \param[in] setup - information required for bluetooth manager as part of start up.
 *
 * \return  0 on sucess.\n -1 on failure.
 * \sa BTM_Stop
 */
STATUS BTM_Start(void);

 /*!
 * \brief  This interface is to stop the bluetooth manager component.
 *
 * As part of this the bluetooth manager shall close all the drivers.
 * Blutooth manager shall go back to the state before of start
 *
 *
 * \return  0 on sucess.\n -1 on failure.
 * \sa BTM_Terminate
 */
STATUS BTM_Stop(void);

 /*!
 * \brief  This interface is to terminate the bluetooth manager.
 *
 * As part of this the bluetooth manager shall freeup all the resources.\n
 * Bluetooth manager shall kill all the threads it has created.
 *
 * \return  0 on sucess.\n -1 on failure.
 * \sa BTM_Initialise
 */
STATUS BTM_Terminate(void);

 /*!
 * \brief  This interface is to register event handler.
 *
 * As part of this the bluetooth manager shall register eventhandler.\n
 * Bluetooth manager shall register the event handler to propogate bluetooth events.
 *
 * \return  0 on sucess.\n -1 on failure.
 */
STATUS BTM_RegisterEventHandlerClbk(NotificationEventhandler clbk);
/*! @}*/



/*! \addtogroup Bluetooth_Adapter
*
*  @{
*/

 /*!
 * \brief  This interface is to make the bluetooth adapter ready to use.
 *
 * \param[in] adapter_id - Bluetooth Adapter Interface Name
 * \return  0 on sucess.\n -1 on failure.
 * \sa BTM_StopAdapter
 */
STATUS BTM_StartAdapter(BTM_ADAPTER_ID adapter_id);

 /*!
 * \brief  This interface is to get a given bluetooth adapter properties.
 *
 * \param[in] adapter_id - Bluetooth Adapter Interface Name
 * \param[out] adapter_info - Bluetooth Adapter information.
 * \return  0 on sucess.\n -1 on failure.
 *
 */
STATUS BTM_GetAdapterInfo(BTM_ADAPTER_ID adapter_id,
                           BTM_ADAPTER_INFO *adapter_info);

 /*!
 * \brief  This interface is to change a given adapter property.
 *
 * \param[in] adapter_id - Bluetooth Adapter Interface Name.
 * \param[in] property - property needs to be changed.
 * \param[in] val - property value to be set.
 * \return  0 on sucess.\n -1 on failure.
 *
 */
STATUS BTM_SetAdapterProperty(BTM_ADAPTER_ID adapter_id,
                               BTM_ADAPTOR_PROPERTY property,
                               BTM_PROPERTY_VAL val);

 /*!
 * \brief  This interface is to get list of paired remote bluetooth devices with a given adapter.
 *
 * \param[in] adapter_id - Bluetooth Adapter Interface Name
 * \param[out] remote_devices - list of remote bluetooth device address
 * \param[in,out] num_remote_devices - number of remote bluetooth device.
 * \return  0 on sucess.\n -1 on failure.
 *
 */
STATUS BTM_GetPairedDevices(BTM_ADAPTER_ID adapter_id,
                               BTM_REMOTE_DEVICE *remote_devices,
                               USHORT   *num_remote_devices);

 /*!
 * \brief  This interface is to get list of paired and connected remote bluetooth devices with a given adapter.
 *
 * \param[in] adapter_id - Bluetooth Adapter Interface Name
 * \param[out] remote_devices - list of remote bluetooth device address
 * \param[in,out] num_remote_devices - number of remote bluetooth device.
 * \return  0 on sucess.\n -1 on failure.
 *
 */
 STATUS BTM_GetConnectedDevices(BTM_ADAPTER_ID adapter_id,
                               BTM_REMOTE_DEVICE *remote_devices,
                               USHORT   *num_remote_devices);

 /*!
 * \brief  This interface is to set the discovery filter.
 *
  * \param[in] adapter_id - Bluetooth Adapter Interface Name.
 * \param[in] filter - fillter values to set
 * \return  0 on sucess.\n -1 on failure.
 *
 */
STATUS BTM_SetDiscoveryFilter(BTM_ADAPTER_ID adapter_id, BTM_SCAN_FILTER *filter);

 /*!
 * \brief  This interface is to start remote bluetooth devices discovery.
 *
 * Middleware shall call this function to initiate a remote devices discovery.\n
 * Bluetooth manager shall start scanning for the remote devices and
 * it shall immediately return this callto middleware.\n
 * Bluetooth manager shall start caching the scan results.
 * Bluetooth manager shall manage the scan results as and when
 * a new device is found or already found device disappears.\n
 * Bluetooth manager shall notify middleware (incase middleware subscribed for)
 * whenever scan results gets changed.
 *
 * \attention Bluetooth manager should clear the previous scan results before start discovering. \n
 *
 *
 * \param[in] adapter_id - Bluetooth Adapter Interface Name.
 * \return  0 on sucess.\n -1 on failure.
 *
 */
STATUS BTM_InitiateRemoteDeviceDiscovery(BTM_ADAPTER_ID adapter_id);

 /*!
 * \brief  This interface is to stop an on going remote device discovery.
 *
 * Middleware shall stop the on going remote device discovery.
 * Bluetooth manager shall stop the discovery process immediately.
 * Bluetooth manager shall keep the scan results.
 * \param[in] adapter_id - Bluetooth Adapter Interface Name
 * \return  0 on sucess.\n -1 on failure.
 *
 */
STATUS BTM_StopRemoteDeviceDiscovery(BTM_ADAPTER_ID adapter_id);

 /*!
 * \brief  This interface is to cancel an remote device discovery.
 *
 * Bluetooth manager shall stop the discovery process if it is not stopped before.
 * Bluetooth manager shall clear the scan resutls.
 *
 * \param[in] adapter_id - Bluetooth Adapter Interface Name
 * \return  0 on sucess.\n -1 on failure.
 *
 */
STATUS BTM_CancelRemoteDeviceDiscovery(BTM_ADAPTER_ID adapter_id);

 /*!
 * \brief  This interface is to get the number of devices discovered.
 *
 * \param[in] adapter_id - Bluetooth Adapter Interface Name
 * \param[out] numEntries - number of devices discovered
 * \return  0 on sucess.\n -1 on failure.
 *
 */
STATUS BTM_GetNumberOfDiscoveredDevices(BTM_ADAPTER_ID adapter_id,
                                        USHORT * const num_entries);

 /*!
 * \brief  This interface is to get the number of devices discovered based on the given type of device.
 *
 * \param[in] adapter_id - Bluetooth Adapter Interface Name
 * \param[in] device_type - device type
* \param[out] numEntries - number of devices discovered
 * \return  0 on sucess.\n -1 on failure.
 *
 */
 STATUS BTM_GetNumberOfDiscoveredDevicesByDeviceType(BTM_ADAPTER_ID adapter_id, BTMD_DEV_TYPE device_type,
                                        USHORT * const num_entries);

 /*!
 * \brief  This interface is to get an device information from the scan result.
 *
 * \param[in] adapter_id - Bluetooth Adapter Interface Name
 * \param[in] indx - device index
 * \param[out] scanResult - scan result
 * \return  0 on sucess.\n -1 on failure.
 *
 */
STATUS BTM_GetDiscoveredDeviceInfo(BTM_ADAPTER_ID adapter_id,
                                USHORT indx,
                                BTM_SCAN_RESULT *scan_result);

 /*!
 * \brief  This interface is to stop the adapter from usage.
 *
 *
 * \param[in] adapter_id - Bluetooth Adapter Interface Name
 * \return  0 on sucess.\n -1 on failure.
 * \sa BTM_StartAdapter
 */
STATUS BTM_StopAdapter(BTM_ADAPTER_ID adapter_id);
/*! @}*/

 /*!
 * \brief  This interface is to notify the plugable device state
 *
 *
 * \param[in] adapter_id - Bluetooth Adapter Interface Name
 * \return  0 on sucess.\n -1 on failure.
 * \sa BTM_StartAdapter
 */
void BTM_PlugableDeviceStatus(PL_PNP_DEVICE_STATUS_EX *pnp_dev_status);

STATUS BTM_ConnectRemoteDevice(BTM_ADAPTER_ID adapter_id,
                            char *remote_address);

STATUS BTM_DisConnectRemoteDevice(BTM_ADAPTER_ID adapter_id,
                            char *remote_address);

STATUS BTM_PairRemoteDevice(BTM_ADAPTER_ID adapter_id,
                            char *remote_address);

STATUS BTM_CancelPairing(BTM_ADAPTER_ID adapter_id,
                                char *remote_address);

STATUS BTM_RemoveDevice(BTM_ADAPTER_ID adapter_id,
                                char *remote_address);

STATUS BTM_SetPin(BTM_ADAPTER_ID adapter_id,
                  char *remote_address,
                  char *pin);

STATUS BTM_GetRemoteDeviceInfo(BTM_ADAPTER_ID adapter_id,
                                char *remote_address,
                               BTM_REMOTE_DEVICE_INFO   *device_info);

STATUS BTM_GetRemoteDeviceList(BTM_ADAPTER_ID adapter_id,
                               BTM_REMOTE_DEVICE *remote_devices,
                               USHORT *num_devices);

STATUS BTM_RemoveAll(BTMD_DEV_TYPE dev_type);

STATUS BTM_ResetLastReqHandle(const char* address);
STATUS BTM_GetRemoteSWVersion(_in_ UBYTE *remote_address, _out_ UBYTE* rcu_sw_version);

STATUS BTM_SendResponse(BTM_REQUEST_HANDLE h_id, BTM_RESPONSE response);
STATUS BTM_SendPincode(BTM_REQUEST_HANDLE h_id, char *pincode);
STATUS BTM_SendPasskey(BTM_REQUEST_HANDLE h_id, ULONG passkey);

STATUS BTM_StartRcuOtaUpdate(const uint8_t* pu8_device_addr);
STATUS BTM_ClearStorageInfo(const char * storage_path);
STATUS BTM_RemoteDeviceAcquireGattResource(BTM_PL_DEVICE_GATT_STATUS *gatt_data);
STATUS BTM_RemoteDevicCloseGattResource(BTM_PL_DEVICE_GATT_STATUS *gatt_data);

#endif /*!_BTMANAGER_H_*/

