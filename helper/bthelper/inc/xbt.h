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

#ifndef _X_BLUETOOTH_H_
#define _X_BLUETOOTH_H_

/*! \mainpage
 * \section intro_sec Introduction
 *  Bluetooth Helper Interface
 *
 * This Document contains the interfaces of bluetooth helper component.
 * These interfaces are designed to abstract evolution middleware from the underlying
 * bluetooth drivers and their dependent components to support bluetooth.\n
 * This document is to help the bluetooth helper component developers and the middleware
 * developers.
 * The interfaces are sub categorised into
 * 1. Bluetooth helper common set of interfaces
 * 2. Bluetooth Adapter related interfaces
 * 3. Bluetooth Remote Devices related interfaces
 * \attention All the interfaces are \b syncronous unless otherwise specified as \b asyncronous.
 *
 */


/*! \file xbt.h
 *  \brief Bluetooth Helper Component Interface
 *
 * This file contains the interfaces to develop bluetooth helper.
 * These interfaces are designed to abstract evolution middleware from the underlying
 * bluetooth drivers and their dependent components to support bluetooth.\n
 * This document is to help the bluetooth helper component developers and the middleware
 * developers.
 * The interfaces are sub categorised into
 * 1. Bluetooth helper common set of interfaces
 * 2. Bluetooth Adapter related interfaces
 * 3. Bluetooth Remote Devices related interfaces
 * \attention All the interfaces are \b syncronous unless otherwise specified as \b asyncronous.
 */

/*! \addtogroup Helper_Limits
* Length/size limits of the datastructures or elements of Bluetooth Helper
* @{
*/
#define XBT_DEVICE_INTERFACE_NAME_LENGTH            (8)         /*!< Maximum length of Bluetooth Interface name.\n  \b Example hci0,hci1, ...*/
#define XBT_DEVICE_ADDRESS_LENGTH                   (20)        /*!<  Maximum length of a Bluetooth Device Address.\n  \b Example F8:2F:A8:EC:AE:5B  */
#define XBT_DEVICE_NAME_LENGTH                      (64)       /*!<  Maximum length of Bluetooth Device Name/ Friendly Name. \n  \b Example STB1, Phone1*/
#define XBT_DEVICE_ICON_NAME_LENGTH                 (64)       /*!<  Maximum length of Bluetooth Device Catagory.\n  \b Example Computer, Telephony, Computer:Laptop,... */
#define XBT_DEVICE_SERVICE_UUIDS_LENGTH             (40)        /*!<  Maximum length of Bluetooth Device's Service UUID.\n  \b Example 00001101-0000-1000-8000-00805F9B34FB */
#define XBT_PINCODE_LENGTH                          (16)        /*!< Maximum length of Passkey.\n  \b Example 000123 */
#define XBT_DEVICE_URI_LENGTH                       (64)        /*!< Maximum length of Bluetooth Device's URI.\n  \b Example /dev/spptty0, /socket02 */
#define XBT_DEVICE_TRANSPORT_LENGTH                 (10)        /*!< Maximum length of tranport length.\n  \b Example "auto","bredr","le" */
#define XBT_MEDIA_TRANSPORT_PROFILE_STATE_LENGTH    (8)         /*!< Maximum length of media transport profile state Example "idle","pending","active"*/
#define XBT_RCU_SOFTWARE_VERSION_LENGTH             (20)        /*!< Maximum legth of rcu software version */
#define XBT_RCU_SOFTWARE_FILE_NAME_LENGTH           (64)        /*!< Maximum legth of rcu software version */
#define XBT_GATT_UUID_PROPERTY_VALUE_LENGTH         (10)        /*!< Maximum legth supported for UUID propert Value length; Need to be revisited */
/*! @}*/

/*! \addtogroup Helper_Configuration
* Configurations of Bluetooth Helper.
* \attention Here the default values are shown.\n These values can be configured when building the bluetooth helper component.
*  @{
*/
#ifndef XBT_MAX_ADAPTERS_SUPPORTED
#define XBT_MAX_ADAPTERS_SUPPORTED          1           /*!<  Maximum Number of Bluetooth Adapters to be supported by Bluetooth Helper. */
#endif


#ifndef XBT_MAX_SCAN_DEVICES_PER_ADAPTER
#define XBT_MAX_SCAN_DEVICES_PER_ADAPTER     (25)       /*!<  Maximum Number of remote devices to be cached per adapter in the scan result. */
#endif

#ifndef XBT_MAX_SERVICES_PER_DEVICES
#define XBT_MAX_SERVICES_PER_DEVICES        (50)        /*!<  Maximum Number of services to be cached per remote device in the scan result. */
#endif

#ifndef XBT_MAX_PAIRED_DEVICES_PER_ADAPTER
#define XBT_MAX_PAIRED_DEVICES_PER_ADAPTER  (5)       /*!<  Maximum Number of remote devices to be cached per adapter in the scan result. */
#endif

#ifndef XBT_MAX_CONNECTED_DEVICES_PER_ADAPTER
#define XBT_MAX_CONNECTED_DEVICES_PER_ADAPTER  (5)       /*!<  Maximum Number of remote devices to be cached per adapter in the scan result. */
#endif

#ifndef XBT_MAX_SERVICE_FILTERS
#define XBT_MAX_SERVICE_FILTERS              5           /*!<  Maximum Number of Bluetooth flters to be supported by Bluetooth Manager. */
#endif

/*! @}*/

#define XBT_REQUEST_ID_INVALID          (0xFFFFFFFF)
#define XBT_DEVICE_ADDRESS_INVALID      ""

#define XBT_GATT_UUID_FLAG_BROADCAST              0x0001
#define XBT_GATT_UUID_FLAG_READ                   0x0002
#define XBT_GATT_UUID_FLAG_WRITE_WITHOUT_RESPONSE 0x0004
#define XBT_GATT_UUID_FLAG_WRITE                  0x0008
#define XBT_GATT_UUID_FLAG_NOTIFY                 0x0010
#define XBT_GATT_UUID_FLAG_INDICATE               0x0020
#define XBT_GATT_UUID_FLAG_AUTH_WRITE             0x0040
#define XBT_GATT_UUID_FLAG_RELIABLE_WRITE         0x0080
#define XBT_GATT_UUID_FLAG_WRITABLE_AUX           0x0100
#define XBT_GATT_UUID_FLAG_ENCRIPT_READ           0x0200
#define XBT_GATT_UUID_FLAG_ENCRIPT_WRITE          0x0400
#define XBT_GATT_UUID_FLAG_ENCRIPT_AUTH_READ      0x0800
#define XBT_GATT_UUID_FLAG_ENCRIPT_AUTH_WRITE     0x1000
#define XBT_GATT_UUID_FLAG_SECURE_READ            0x2000
#define XBT_GATT_UUID_FLAG_SECURE_WRTE            0x4000
#define XBT_GATT_UUID_FLAG_AUTHORIZE              0x8000

/*! \addtogroup Helper_common
* Common data types
*  @{
*/
/*! @}*/


/*! \addtogroup Helper_Capabilites
* This section provides the details of Bluetooth Helper capabilities.\n
* This includes constants, data structures, interfaces and events related to
* bluetooth helper capabilites
*  @{
*/
/*!
* Possible Input Output Methods of the system inwhich the bluetooth device is integrated
* Mainly used when pairing bluetooth devices
*/
typedef enum tag_xbt_io_caps
{
    XBT_IO_CAPS_DISPLAY_ONLY        = 0x00000001,   /*!< Device Can Only Display and Can't take Input */
    XBT_IO_CAPS_DISPLAY_YES_NO      = 0x00000002,   /*!< Device Can Display YES or NO and Can respond to that */
    XBT_IO_CAPS_KEYBOARD_ONLY       = 0x00000004,   /*!< Device is a keyboard and can't display */
    XBT_IO_CAPS_NO_INPUT_NO_OUTPUT  = 0x00000008,   /*!< Device has no Input/Output */
    XBT_IO_CAPS_KEYBOARD_DISPLAY    = 0x00000010    /*!< Device has Input and Output */

}XBT_IO_CAPS;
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
typedef enum tag_xbt_adaptor_property
{
    XBT_ADAPTOR_PROPERTY_ADDRESS,                   /*!< Adapter Device Address. <b> string [readonly] </b> */
    XBT_ADAPTOR_PROPERTY_CLASS,                     /*!< Adapter Device Class. <b> uint32 [readonly] </b> */
    XBT_ADAPTOR_PROPERTY_NAME,                      /*!< Adapter Device Name. <b> string [readonly] </b> */
    XBT_ADAPTOR_PROPERTY_FRIENDLY_NAME,             /*!< Adapter Device Friendly. <b> string [readwrite] </b> */
    XBT_ADAPTOR_PROPERTY_POWERED,                   /*!< Adapter Device Powered. <b> Boolean [readwrite] </b> */
    XBT_ADAPTOR_PROPERTY_DISCOVERABLE,              /*!< Adapter Device Discoverable. <b> Boolean [readwrite] </b> */
    XBT_ADAPTOR_PROPERTY_PAIRABLE,                  /*!< Adapter Device Pairable. <b> Boolean [readwrite] </b> */
    XBT_ADAPTOR_PROPERTY_PAIRABLE_TIMEOUT,          /*!< Adapter Device Pairable Timeout. <b> uint32 [readwrite] </b> */
    XBT_ADAPTOR_PROPERTY_DISCOVERABLE_TIMEOUT,      /*!< Adapter Device Discoverable Timeout. <b> uint32 [readwrite] </b> */
    XBT_ADAPTOR_PROPERTY_DISCOVERING,               /*!< Adapter Device Discovering. <b> Boolean [readonly] </b> */
    XBT_ADAPTOR_PROPERTY_PAIRED_DEVICES,            /*!< Adapter Device Paired Device Addresses. <b> String [] [readonly] </b> */
    XBT_ADAPTOR_PROPERTY_SERVICE_UUIDS              /*!< Adapter Device Services. <b> String [] [readonly] </b> */

} XBT_ADAPTOR_PROPERTY;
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
typedef enum tag_xbt_remote_dev_property
{
    XBT_REMOTE_DEV_PROPERTY_ADDRESS,                /*!< Remote Device Address. <b> string [readonly] </b> */
    XBT_REMOTE_DEV_PROPERTY_CLASS,                  /*!< Remote Device Class. <b> uint32 [readonly] </b> */
    XBT_REMOTE_DEV_PROPERTY_NAME,                   /*!< Remote Device Name. <b> string [readonly] </b> */
    XBT_REMOTE_DEV_PROPERTY_FRIENDLY_NAME,          /*!< Remote Device Friendly Name. <b> string [readwrite] </b>*/
    XBT_REMOTE_DEV_PROPERTY_VENDOR,                 /*!< Remote Device Vendor ID. <b> uint16 [readonly] </b> */
    XBT_REMOTE_DEV_PROPERTY_VENDOR_SOURCE,          /*!< Remote Device Vendor Source. <b> uint16 [readonly] </b> */
    XBT_REMOTE_DEV_PROPERTY_PRODUCT,                /*!< Remote Device Product ID. <b> uint16 [readonly] </b> */
    XBT_REMOTE_DEV_PROPERTY_VERSION,                /*!< Remote Device Product Version. <b> uint16 [readonly] </b> */
    XBT_REMOTE_DEV_PROPERTY_ICON,                   /*!< Remote Device Catagory. <b> string [readonly] </b> */
    XBT_REMOTE_DEV_PROPERTY_SERVICE_UUIDS,          /*!< Remote Device Service UUIDs. <b> string [] [readonly] </b> */
    XBT_REMOTE_DEV_PROPERTY_SERVICES,               /*!< Remote Device Service Handles.<b>  string [] [readonly] </b>*/
    XBT_REMOTE_DEV_PROPERTY_PAIRED,                 /*!< Remote Device Paired. <b> boolean [readonly] </b> */
    XBT_REMOTE_DEV_PROPERTY_CONNECTED,              /*!< Remote Device Connected. <b> boolean [readonly] </b> */
    XBT_REMOTE_DEV_PROPERTY_TRUSTED,                /*!< Remote Device Trusted. <b> boolean [readwrite] </b> */
    XBT_REMOTE_DEV_PROPERTY_BLOCKED,                /*!< Remote Device Blocked. <b> boolean [readwrite] </b> */
    XBT_REMOTE_DEV_PROPERTY_NODES,                  /*!< Remote Device Nodes. <b> string[] [readonly] </b>*/
    XBT_REMOTE_DEV_PROPERTY_ADAPTER,                /*!< Adapter assocaited with the Remote Device. <b> string [readonly] </b> */
    XBT_REMOTE_DEV_PROPERTY_LEGECY_PAIRING,          /*!< Remote Device supports Legecy Pairing. <b> boolean [readonly] </b> */

}XBT_REMOTE_DEV_PROPERTY;

typedef enum tag_xbt_media_transport_property
{
    XBT_MEDIA_TRANSPORT_PROPERTY_DEVICE,
    XBT_MEDIA_TRANSPORT_PROPERTY_UUID,
    XBT_MEDIA_TRANSPORT_PROPERTY_CODEC,
    XBT_MEDIA_TRANSPORT_PROPERTY_CONFIGURATION,
    XBT_MEDIA_TRANSPORT_PROPERTY_STATE,
    XBT_MEDIA_TRANSPORT_PROPERTY_DELAY,
    XBT_MEDIA_TRANSPORT_PROPERTY_VOLUME,
}XBT_MEDIA_TRANSPORT_PROPERTY;

typedef enum tag_xbt_gatt_resource_for
{
    XBT_GATT_RESOURCE_FOR_OTA,
    XBT_GATT_RESOURCE_FOR_VOICE,
    XBT_GATT_RESOURCE_FOR_BATTERY_LEVEL,
    XBT_GATT_RESOURCE_FOR_NONE
}XBT_GATT_RESOURCE_FOR;

typedef enum tag_xbt_gatt_uuid_type
{
    XBT_GATT_UUID_TYPE_SERVICE,
    XBT_GATT_UUID_TYPE_CHARACTERISTIC,
    XBT_GATT_UUID_TYPE_DESCRIPTOR
}XBT_GATT_UUID_TYPE;
typedef enum ta_xbt_gatt_uuid_state
{
    XBT_GATT_UUID_STATE_ADDED,
    XBT_GATT_UUID_STATE_REMOVED,
    XBT_GATT_UUID_STATE_WRITE_ACQUIRED,
    XBT_GATT_UUID_STATE_STOP_WRITE_ACQUIRED,
    XBT_GATT_UUID_STATE_NOTIFY_ACUIRED,
    XBT_GATT_UUID_STATE_STOP_NOTIFY_ACUIRED,
    XBT_GATT_UUID_STATE_NOTIFYING,
    XBT_GATT_UUID_STATE_STOP_NOTIFY
}XBT_GATT_UUID_STATE;
/*!
* List of Bluetooth User Requests
*
*
*/
typedef enum tag_xbt_request
{
    XBT_REQUEST_PASSKEY,                    /*!< Request applcation for passkey */
    XBT_REQUEST_PASSKEY_CONFIRMATION,       /*!< Request applcation for passkey Confirmation */
    XBT_REQUEST_PINCODE,                    /*!< Request applcation for pincode */
    XBT_REQUEST_DISPLAY_PASSKEY,            /*!< Request applcation to display passkey */
    XBT_REQUEST_DISPLAY_PINCODE,            /*!< Request applcation to display pincode */
    XBT_REQUEST_CONNECTION_AUTHORIZATION,   /*!< Request applcation to authorize connection request */
    XBT_REQUEST_MODE_CHANGE_CONFIRMATION,   /*!< Request applcation for mode change confirmation  */
    XBT_REQUEST_CANCELATION                 /*!< Cancel the application request */

}XBT_REQUEST;

typedef enum tag_xbt_response
{
    XBT_RESPONSE_OK             = 100,
    XBT_RESPONSE_NOT_OK,
    XBT_RESPONSE_TIMED_OUT,
    XBT_RESPONSE_REQUEST_NOT_PROCESSED

}XBT_RESPONSE;


typedef enum tag_xbt_device_connection_status
{
    XBT_CONNECTION_STATUS_CONNECTED,
    XBT_CONNECTION_STATUS_CONNECT_TIMED_OUT,
    XBT_CONNECTION_STATUS_CONNECT_NOT_PROCESSED,
    XBT_CONNECTION_STATUS_DISCONNECTED,
    XBT_CONNECTION_STATUS_DISCONNECT_TIMED_OUT,
    XBT_CONNECTION_STATUS_DISCONNECT_NOT_PROCESSED

}XBT_CONNECTION_STATUS;


/*! @}*/

/*! \addtogroup Helper_Events
* This section provides the details of Bluetooth helper related events.\n
* This includes interfaces and data structures related to event handling
*  @{
*/
/*!
* Bluetooth helper event ids
*/
typedef enum tag_xbt_event_id
{
    XBT_EVENT_ADAPTER_CONNECTION_STATUS = 0x00000001,               /*!< Adapter Connection Status. Adapter up/ down.  */
    XBT_EVENT_DEVICE_DISCOVERY_STATUS = 0x00000002,                 /*!< Scan Status. */
    XBT_EVENT_DEVICE_DISCOVERY_DEVICE_APPEARED      = 0x00000004,                 /*!< device Appear. */
    XBT_EVENT_DEVICE_DISCOVERY_DEVICE_DISAPPEARED   = 0x00000008,                 /*!< Device Disappear. */
    XBT_EVENT_DEVICE_DISCOVERY_DEVICE_UPDATE       = 0x00000010,                 /*!< Device info Update. */
    XBT_EVENT_ADAPTER_PROPERTY_CHANGED              = 0x00000020,                 /*!< Adapter property changed. */
    XBT_EVENT_DEVICE_PAIRING_CONFIRMATION_REQUEST   = 0x00001000,     /*!< Pairing Confirmation required from user. */
    XBT_EVENT_DEVICE_PAIRING_STATUS                 = 0x00002000,     /*!< Pairing Status */
    XBT_EVENT_DEVICE_PROPERTY_STATUS				= 0x00004000, /*!< Paired */
    XBT_EVENT_DEVICE_CONNECTION_AUTHORISATION_REQUEST = 0x00010000, /*!< Remote Device Connection authorisation required from user. */
    XBT_EVENT_MEDIA_TRANSPORT_PROPERTY_STATUS         = 0x00020000,  /*!< Reomte Device Media Transport Property changed>*/
    XBT_EVENT_DEVICE_BATTERY_STATUS                   = 0x00040000,  /*!<Remote Device Battery Status Change>*/
    XBT_EVENT_RCU_OTA_DOWNLOAD_STATUS                 = 0x00080000,  /*!<Remote Device OTA Progress>*/
    XBT_EVENT_DEVICE_GATT_PROPERTY_STATUS           = 0x00100000    /*!< Reomte Device GATT Property Status>*/
}XBT_EVENT_ID;

typedef enum tag_xbt_scan_filter_by
{
    XBT_SCAN_FILTER_BY_SERVICE_UUID     = 0x00000001,
    XBT_SCAN_FILTER_BY_RSSI             = 0x00000002,
    XBT_SCAN_FILTER_BY_PATHLOSS         = 0x00000004,
    XBT_SCAN_FILTER_BY_TRANSPORT        = 0x00000008

}XBT_SCAN_FILTER_BY;

/*! @}*/
/*! \addtogroup Helper_common
*  @{
*/

typedef char *XBT_ADAPTER_IFACE;                    /*!< Bluetooth Adapter Interface Name.\n \b Example hci0,hci1,...*/
typedef void *XBT_SERIAL_HANDLE;
typedef char XBT_SERVICE_UUID[XBT_DEVICE_SERVICE_UUIDS_LENGTH]; /*!< Bluetooth Device's Service UUID.\n  \b Example 00001101-0000-1000-8000-00805F9B34FB */

/*!
* \b XBT_PROPERTY_VAL
* union of the different data types of a device property
*  \attention This is used only for the properties that can be modified by the application/ user.\n
* Refer the repective property to know its datatype.
*/
typedef union tag_xbt_property_val
{
    uint32_t    val_word;       /*!< Property value is a uint32 */
    uint32_t    val_bool;       /*!< Property value is a boolean */
    char        *val_str;       /*!< Property value is a string */

}XBT_PROPERTY_VAL;

/*! @}*/

/*! \addtogroup Helper_Capabilites
*
*  @{
*/
/*!
* Bluetooth Helper Capabilities
*/
typedef struct tag_xbt_capabilities
{
    uint32_t    io_caps;    /*!< Supported Input Output Methods by the Bluetooth Helper. Mask value of XBT_IO_CAPS \sa XBT_IO_CAPS */
    uint32_t    default_io; /*!< Default Input Output Method of Bluetooth Helper. Any one of XBT_IO_CAPS \sa XBT_IO_CAPS */

}XBT_CAPABILITIES;
/*! @}*/

/*! \addtogroup Bluetooth_Adapter
*
*  @{
*/

/*!
* Bluetooth helper Setup
*/
typedef struct tag_xbt_setup
{
    uint32_t    io_method;      /*!< Input Ouput Method of the Host. Any one of XBT_IO_CAPS \sa XBT_IO_CAPS */

}XBT_SETUP;


/*!
* Bluetooth Adapter Information
*/
typedef struct tag_xbt_adapter_info
{
    char    address[XBT_DEVICE_ADDRESS_LENGTH];         /*!< Adapter Device Address */
    uint32_t  dev_class;                                /*!< Adapter Device class */
    char    friendly_name[XBT_DEVICE_NAME_LENGTH];      /*!< Adapter Device Friendly Name */
    uint8_t discoverable;                               /*!< Adapter Device is discoverable by other Bluetooth Devices or not */
    uint8_t powered;                                    /*!< Adapter Device is powered or not */
    uint8_t pairable;                                   /*!< Adapter Device is pairable with other Bluetooth Devices */
    uint8_t discovering;                                /*!< Adapter Device is currently discovering other Bluetooth Devices */
    uint32_t pairable_timeout;                          /*!< Adapter Device's Pairable timeout in seconds */
    uint32_t discoverable_timeout;                      /*!< Adapter Device's Discoverable timeout in seconds */

}XBT_ADAPTER_INFO;

/*!
* Bluetooth Remote Device discovery result
*/
typedef struct tag_xbt_scan_result
{
    char    address[XBT_DEVICE_ADDRESS_LENGTH];         /*!< Address of the Remote Bluetooth Device */
    char    name[XBT_DEVICE_NAME_LENGTH];               /*!< name of the Remote Bluetooth Device */
    char    friendly_name[XBT_DEVICE_NAME_LENGTH];      /*!< Friendly name of the Remote Bluetooth Device */
    char    icon[XBT_DEVICE_ICON_NAME_LENGTH];          /*!< Device Catagory of the Remote Bluetooth Device */
    uint32_t  dev_class;                                /*!< Device Class of the Remote Bluetooth Device */
    int16_t rssi;                                       /*!< Last Known RSSI value of the Remote Bluetooth Device */
    uint16_t appearance;                                /*!< Appearance of the Bluetooth device, need to declare at the last.*/
    uint8_t paired;                                     /*!< Remote Bluetooth Device is already paired or not */
    uint8_t connected;                                     /*!< Remote Bluetooth Device is already connected or not */
    uint8_t legacy_pairing;                             /*!< Remote Bluetooth Device support legacy pairing or not */
    uint8_t broadcaster;                                /*!< Remote Bluetooth Device is a Broadcaster or not */
    uint8_t servicesresolved;                                    /*!< Remote Bluetooth Device's services are resolved or not */
    uint8_t num_services;                               /*!< Number of services provided by the Remote Device */
    uint8_t battery_percentage;                          /*!< Remaining Battery percentage 0f Remote Bluetooth Device */
    XBT_SERVICE_UUID services[XBT_MAX_SERVICES_PER_DEVICES];                         /*!< List of the service UUID */
}XBT_SCAN_RESULT;

/*! @}*/

/*! \addtogroup Remote_Device
*
*  @{
*/

/*!
* Remote Bluetooth Device Identifier
*/
typedef struct tag_xbt_remote_device
{
    char    address[XBT_DEVICE_ADDRESS_LENGTH];         /*!< Address of the Remote Bluetooth Device */

}XBT_REMOTE_DEVICE;

/*!
* Remote Bluetooth Device Information
*/
typedef struct tag_xbt_remote_device_info
{
    char    address[XBT_DEVICE_ADDRESS_LENGTH];         /*!< Address of the Remote Bluetooth Device */
    char    name[XBT_DEVICE_NAME_LENGTH];               /*!< name of the Remote Bluetooth Device */
    char    friendly_name[XBT_DEVICE_NAME_LENGTH];      /*!< Friendly name of the Remote Bluetooth Device */
    char icon[XBT_DEVICE_ICON_NAME_LENGTH];             /*!< Device Catagory of the Remote Bluetooth Device */
    uint32_t  dev_class;                                /*!< Device Class of the Remote Bluetooth Device */
    uint16_t  vendor;                                   /*!< Vendor ID of the Remote Bluetooth Device */
    uint16_t  vendor_source;                            /*!< Vendor Source of the Remote Bluetooth Device */
    uint16_t  product;                                  /*!< Product ID of the Remote Bluetooth Device */
    uint16_t  version;                                  /*!< Version of the Remote Bluetooth Device */
    uint16_t  appearance;                               /*!< Appearance of the Bluetooth device, need to declare at the last.*/
    uint8_t paired;                                     /*!< Remote Bluetooth Device is paired or not */
    uint8_t connected;                                  /*!< Remote Bluetooth Device is connected or not */
    uint8_t legacy_pairing;                             /*!< Remote Bluetooth Device supports Legecy Pairing or not */
    uint8_t trusted;                                    /*!< Remote Bluetooth Device is trusted or not */
    uint8_t blocked;                                    /*!< Remote Bluetooth Device is Blocked or not */
    uint8_t servicesresolved;                                    /*!< Remote Bluetooth Device's services are resolved or not */
    uint8_t num_services;                               /*!< Number of services provided by the Remote Device */
    XBT_SERVICE_UUID services[XBT_MAX_SERVICES_PER_DEVICES];                         /*!< List of the service UUID */
}XBT_REMOTE_DEVICE_INFO;
/*! @}*/

/*! \addtogroup Helper_Events
*  @{
*/
/*!
* Bluetooth helper event
*/
typedef struct tag_xbt_event
{
    XBT_EVENT_ID    event_id;   /*!< Event Identifier */
    void        *payload;   /*!< Event payload */
    uint32_t    payload_len; /*!< Event payload length */
}XBT_EVENT;

/*!
* Bluetooth Adapater Status
*/
typedef enum tag_xbt_adapter_status
{
    XBT_ADAPTER_CONNECTED,
    XBT_ADAPTER_DISAPPEARED

}XBT_ADAPTER_STATUS;

/*!
* Bluetooth Scan Status
*/
typedef enum tag_xbt_device_discovery_status
{
    XBT_DEVICE_DISCOVERY_STARTED,
    XBT_DEVICE_DISCOVERY_STOPPED	

}XBT_DEVICE_DISCOVERY_STATUS;

typedef enum tag_xbt_pairing_status
{
    XBT_PAIRING_STATUS_INIT,
    XBT_PAIRING_STATUS_SUCCEED,
    XBT_PAIRING_STATUS_FAILED,
    XBT_PAIRING_STATUS_TIMED_OUT,
    XBT_PAIRING_STATUS_DEVICE_NOT_FOUND

}XBT_PAIRING_STATUS;

/*!
* Bluetooth Adapter status event payload
*/
typedef struct tag_xbt_ev_adapter_status_payload
{
    char if_name[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    XBT_ADAPTER_STATUS status;

}XBT_EV_ADAPTER_STATUS_PAYLOAD;


/*!
* Bluetooth Scan status event payload
*/
typedef struct tag_xbt_ev_device_discovery_status_payload
{
    char if_name[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    XBT_DEVICE_DISCOVERY_STATUS status;
    uint16_t    num_scanned_devices;
}XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD;

/*!
* Bluetooth Scan Device Discovered event payload
*/
typedef struct tag_xbt_ev_device_discovered_payload
{
    char if_name[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    XBT_SCAN_RESULT *device;

}XBT_EV_DEVICE_DISCOVERED_PAYLOAD;

/*!
* Bluetooth Scan Device update event payload
*/
typedef struct tag_xbt_ev_device_update_payload
{
    char if_name[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    XBT_SCAN_RESULT *device;

}XBT_EV_DEVICE_UPDATE_PAYLOAD;

typedef struct tag_xbt_ev_device_disappeared_payload
{
    char if_name[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    char device_addr[XBT_DEVICE_ADDRESS_LENGTH];
    uint32_t    request_id;

}XBT_EV_DEVICE_DISAPPERED_PAYLOAD;


typedef struct tag_xbt_ev_pairing_status_payload
{
    char if_name[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    XBT_REMOTE_DEVICE_INFO *device_info;
    XBT_PAIRING_STATUS status;
    uint32_t    pairing_req_id;
    uint32_t    request_id;

}XBT_EV_PAIRING_STATUS_PAYLOAD;

typedef struct tag_xbt_ev_scanning_status_payload
{
    char if_name[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    XBT_DEVICE_DISCOVERY_STATUS status;
    uint16_t    num_scanned_devices;

}XBT_EV_SCANNING_STATUS_PAYLOAD;


typedef struct tag_xbt_ev_passkey_request_payload
{
    uint32_t    pairing_req_id;

}XBT_EV_PASSKEY_REQUEST_PAYLOAD;

typedef struct tag_xbt_ev_confirm_passkey_request_payload
{
    uint32_t    pairing_req_id;
    uint32_t    passkey;

}XBT_EV_CONFIRM_PASSKEY_REQUEST_PAYLOAD;

typedef struct tag_xbt_ev_pincode_request_payload
{
    uint32_t    pairing_req_id;

}XBT_EV_PINCODE_REQUEST_PAYLOAD;

typedef struct tag_xbt_ev_display_pincode_request_payload
{
    uint32_t    pairing_req_id;
    char        pincode[XBT_PINCODE_LENGTH];

}XBT_EV_DISPLAY_PINCODE_REQUEST_PAYLOAD;

typedef struct tag_xbt_ev_display_passkey_request_payload
{
    uint32_t    pairing_req_id;
    uint32_t    passkey;
    uint8_t     keys_entered;

}XBT_EV_DISPLAY_PASSKEY_REQUEST_PAYLOAD;

typedef struct tag_xbt_ev_authorization_request_payload
{
	XBT_SERVICE_UUID	uuid;

}XBT_EV_AUTHORIZATION_REQUEST_PAYLOAD;

typedef struct tag_xbt_ev_cancel_request_payload
{
    uint32_t    pairing_req_id;

}XBT_EV_CANCEL_REQUEST_PAYLOAD;

typedef struct tag_xbt_ev_connection_status_payload
{
    char address[XBT_DEVICE_ADDRESS_LENGTH];
    XBT_CONNECTION_STATUS connect_sta;
    uint32_t    request_id;

}XBT_EV_CONNECTION_STATUS_PAYLOAD;

typedef struct tag_xbt_ev_device_property_status_payload
{
    char if_name[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    XBT_REMOTE_DEVICE_INFO *deviceinfo;
    uint32_t property;
    uint32_t    request_id;
    uint8_t status;
    uint8_t reason;

}XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD;

typedef struct tag_xbt_media_transport_property_dev_pld
{
    char dev_addr[XBT_DEVICE_ADDRESS_LENGTH];
}XBT_MEDIA_TRANSPORT_PROPERTY_DEV_PLD;

typedef struct tag_xbt_media_transport_property_uuid_pld
{
    char uuid[XBT_DEVICE_SERVICE_UUIDS_LENGTH];
}XBT_MEDIA_TRANSPORT_PROPERTY_UUID_PLD;

typedef struct tag_xbt_media_transport_property_codec_pld
{
    char codec;
}XBT_MEDIA_TRANSPORT_PROPERTY_CODEC_PLD;

typedef struct tag_xbt_media_transport_property_config_pld
{
    char *config;
    uint32_t size;
}XBT_MEDIA_TRANSPORT_PROPERTY_CONFIG_PLD;

typedef struct tag_xbt_media_transport_property_state_pld
{
    char state[XBT_MEDIA_TRANSPORT_PROFILE_STATE_LENGTH];
}XBT_MEDIA_TRANSPORT_PROPERTY_STATE_PLD;

typedef struct tag_xbt_media_transport_property_delay_pld
{
    uint16_t delay;
}XBT_MEDIA_TRANSPORT_PROPERTY_DELAY_PLD;

typedef struct tag_xbt_media_transport_property_volume_pld
{
    uint16_t volume;
}XBT_MEDIA_TRANSPORT_PROPERTY_VOLUME_PLD;
typedef union tag_xbt_media_transport_property_payload
{
    XBT_MEDIA_TRANSPORT_PROPERTY_DEV_PLD device_payload;
    XBT_MEDIA_TRANSPORT_PROPERTY_UUID_PLD uuid_payload;
    XBT_MEDIA_TRANSPORT_PROPERTY_CODEC_PLD codec_payload;
    XBT_MEDIA_TRANSPORT_PROPERTY_CONFIG_PLD config_payoad;
    XBT_MEDIA_TRANSPORT_PROPERTY_STATE_PLD state_payload;
    XBT_MEDIA_TRANSPORT_PROPERTY_DELAY_PLD delay_payload;
    XBT_MEDIA_TRANSPORT_PROPERTY_VOLUME_PLD volume_payload;
}XBT_MEDIA_TRANSPORT_PROPERTY_PAYLOAD;

typedef struct tag_xbt_ev_media_transport_property_status_payload
{
    char if_name[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    XBT_REMOTE_DEVICE_INFO *deviceinfo;
    XBT_MEDIA_TRANSPORT_PROPERTY property;
    XBT_MEDIA_TRANSPORT_PROPERTY_PAYLOAD pld;
}XBT_EV_MEDIA_TRANSPORT_PROPERTY_STATUS_PAYLOAD;

typedef struct tag_xbt_ev_device_battery_status_payload
{
    char dev_addr[XBT_DEVICE_ADDRESS_LENGTH];
    XBT_REMOTE_DEVICE_INFO *deviceinfo;
    uint8_t battery_percentage;
}XBT_EV_DEVICE_BATTERY_STATUS_PAYLOAD;

typedef enum tag_xbt_rcu_ota_status {
  XBT_RCU_OTA_STATUS_VERSION_AVAILABLE,
  XBT_RCU_OTA_STATUS_STARTED,
  XBT_RCU_OTA_STATUS_STOPPED,
  XBT_RCU_OTA_STATUS_ABORTED,
  XBT_RCU_OTA_STATUS_IN_PROGRESS,
  XBT_RCU_OTA_STATUS_COMPLETED,
  XBT_RCU_OTA_STATUS_FAILED,
  XBT_RCU_OTA_STATUS_BATTERY_LOW,
  XBT_RCU_OTA_STATUS_NOT_CONNECTED,
  XBT_RCU_OTA_STATUS_NONE
} XBT_RCU_OTA_STATUS;

typedef struct _XBT_EVENT_RCU_OTA_PROGRESS_PAYLOAD
{
    uint32_t           u32_download_percent;
    XBT_RCU_OTA_STATUS i32_status;
    uint8_t            au8_dev_addr[XBT_DEVICE_ADDRESS_LENGTH];
} XBT_EVENT_RCU_OTA_PROGRESS_PAYLOAD;

typedef enum tag_xbt_gatt_uuid_property_type
{
    XBT_GATT_UUID_PROPERTY_TYPE_STATE_CHANGE = 0x01,
    XBT_GATT_UUID_PROPERTY_TYPE_FLAG = 0x02,
    XBT_GATT_UUID_PROPERTY_TYPE_VALUE = 0x04,
    XBT_GATT_UUID_PROPERTY_TYPE_PRIMARY =0x08
}XBT_GATT_UUID_PROPERTY_TYPE;

typedef struct tag_xbt_gatt_uuid_value
{
    uint8_t data[XBT_GATT_UUID_PROPERTY_VALUE_LENGTH];
    uint8_t len;
}XBT_GATT_UUID_VALUE;

typedef struct tag_xbt_gatt_uuid_property_val
{
    uint8_t primary;
    uint32_t flag;
    XBT_GATT_UUID_STATE state;
    XBT_GATT_UUID_VALUE value;
}XBT_GATT_UUID_PROPERTY_VAL;

typedef struct tag_xbt_gatt_uuid
{
    XBT_GATT_UUID_PROPERTY_VAL uuid_property;
    uint32_t prop_type; /* It shall hold values of XBT_GATT_UUID_PROPERTY_TYPE */
    XBT_GATT_UUID_TYPE uuid_type;
    XBT_GATT_RESOURCE_FOR resource_for;
    int fd;
    char gatt_uuid[XBT_DEVICE_SERVICE_UUIDS_LENGTH];
}XBT_GATT_UUID;

typedef struct tag_xbt_ev_device_gatt_status_payload
{
    XBT_REMOTE_DEVICE_INFO *deviceinfo;
    char if_name[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    XBT_GATT_UUID uuid;
}XBT_EV_DEVICE_GATT_STATUS_PAYLOAD;

typedef union tag_xbt_user_request_payload
{
    XBT_EV_PASSKEY_REQUEST_PAYLOAD  req_passkey;
    XBT_EV_PINCODE_REQUEST_PAYLOAD  req_pincode;
    XBT_EV_CONFIRM_PASSKEY_REQUEST_PAYLOAD  confirm_passkey;
    XBT_EV_DISPLAY_PASSKEY_REQUEST_PAYLOAD  display_passkey;
    XBT_EV_DISPLAY_PINCODE_REQUEST_PAYLOAD  display_pincode;
    XBT_EV_AUTHORIZATION_REQUEST_PAYLOAD  authorize;
    XBT_EV_CANCEL_REQUEST_PAYLOAD       cancel;

}XBT_USER_REQUEST_PAYLOAD;

typedef struct tag_xbt_ev_user_request
{
    char if_name[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    uint32_t    request_id;
    XBT_REQUEST request;
    XBT_USER_REQUEST_PAYLOAD    payload;

}XBT_EV_USER_REQUEST_PAYLOAD;

/*! @}*/

typedef struct xbt_serial_proxy_server_info
{
    XBT_SERIAL_HANDLE   hSerial;
    char                if_name[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    XBT_SERVICE_UUID    uuid;
    char                address[XBT_DEVICE_URI_LENGTH];
    uint8_t             rfcomm;
    uint8_t             enabled;
    uint8_t             connected;

}XBT_SERIAL_PROXY_SERVER_INFO;

typedef enum tag_xbt_serial_pairity
{
    XBT_SERIAL_PAIRITY_NONE,
    XBT_SERIAL_PAIRITY_EVEN,
    XBT_SERIAL_PAIRITY_ODD,
    XBT_SERIAL_PAIRITY_MARK

}XBT_SERIAL_PAIRITY;

typedef struct xbt_serial_parameters
{
    uint32_t    bit_rate;
    uint8_t     data_bits;
    uint8_t     stop_bits;
    XBT_SERIAL_PAIRITY     pairity;

}XBT_SERIAL_PARAMETERS;

typedef struct xbt_scan_filter
{
    uint32_t            filter_by;
    XBT_SERVICE_UUID    uuids[XBT_MAX_SERVICE_FILTERS];
    uint16_t            rssi;
    uint16_t            pathloss;
    uint8_t             transport[XBT_DEVICE_TRANSPORT_LENGTH];

}XBT_SCAN_FILTER;

typedef struct xbt_rcu_software_version_info
{
    char                rcu_software_version[XBT_RCU_SOFTWARE_VERSION_LENGTH];
}XBT_RCU_SOFTWARE_VERSION_INFO;

/*! \addtogroup Helper_Operation
*
*  @{
*/

 /*!
 * \brief  This interface is to initialise the bluetooth helper component.
 *
 * As part of this the bluetooth helper shall initialise it's internal data structures.\n
 * It shall create all the threads needed to operate.
 * Once the interface returns, Middleware can make any other helper interface
 *
 * \param[in] priority - thread priority assigned to bluetooth helper component
 *
 * \return  0 on sucess.\n -1 on failure.
 * \sa xbt_start, xbt_terminate
 */
int32_t xbt_initialise(const int priority);

 /*!
 * \brief  This interface is to start the bluetooth helper component.
 *
 * Middleware should make sure all the underlying drivers are ready before calling this.\n
 * Bluetooth helper shall start accessing the bluetooth devices and it can start sending events to middleware.\n
 * For instance, Bluetooth helper shall start reporting the adapters found in the system to middleware.
 * Bluettoh helper can start accepting connection requests from remote devices, and so on.
 *
 * \param[in] setup - information required for bluetooth helper as part of start up.
 *
 * \return  0 on sucess.\n -1 on failure.
 * \sa xbt_stop
 */
int32_t xbt_start(XBT_SETUP *setup);

 /*!
 * \brief  This interface is to stop the bluetooth helper component.
 *
 * As part of this the bluetooth helper shall close all the drivers.
 * Blutooth helper shall go back to the state before of start
 *
 *
 * \return  0 on sucess.\n -1 on failure.
 * \sa xbt_terminate
 */
int32_t xbt_stop(void);

 /*!
 * \brief  This interface is to terminate the bluetooth helper.
 *
 * As part of this the bluetooth helper shall freeup all the resources.\n
 * Bluetooth helper shall kill all the threads it has created.
 *
 * \return  0 on sucess.\n -1 on failure.
 * \sa xbt_initialise
 */
void xbt_terminate(void);
/*! @}*/

/*! \addtogroup Helper_Events
*
*  @{
*/

 /*!
 * \brief  This interface is to open the event queue.
 *
 * Middleware shall call this interface to get access to the bluetooth helper events.\n
 * Bluetooth helper shall start sending the events to middleware through this.
 *
 * \param[out] fd - file descriptor of the event queue.
 * \return  0 on sucess.\n -1 on failure.
 * \sa xbt_subscribe_events, xbt_close_event_queue
 */
int32_t xbt_open_event_queue(int * const fd);

 /*!
 * \brief  This interface is close the event queue.
 *
 * Middleware shall call this interface to inform helper to stop sending events.\n
 * Bluetooth helper shall stop queuing any events to middleware once this is called.
 * Bluetooth helper shall drop all the pending events.
 *
 * \param[in] fd - file descriptor of the event queue.
 * \return  0 on sucess.\n -1 on failure.
 * \sa xbt_open_event_queue
 */
void xbt_close_event_queue(const int fd);

 /*!
 * \brief  This interface is to subscribe for set of events.
 *
 * Middleware shall call this interface to subscribe for the events.\n
 * Middleware shall decide on the events it is interested in handling and
 * subscribe to only those events.
 * Bluetooth helper shall drop all the events which are not subscribed.
 *
 * \param[in] fd - file descriptor of the event queue.
 * \param[in] events - mask of the events to be subscribed.
 * \return  0 on sucess.\n -1 on failure.
 * \sa xbt_get_event
 */
int32_t xbt_subscribe_events(const int fd,
                               const uint32_t events);

 /*!
 * \brief  This interface is to get the first event in the queue.
 *
 * Bluetooth helper shall dispatch one event from the message queue.
 * Bluetooth helper shall return error in case there is no more events in the queue.
 *
 * \param[in] fd - file descriptor of the event queue.
 * \param[out] event - event.
 * \return  0 on sucess.\n -1 on failure.
 * \sa xbt_subscribe_events
 */
int32_t xbt_get_event(const int fd,
                    XBT_EVENT *event);

/*! @}*/

/*! \addtogroup Helper_Capabilites
*
*  @{
*/
 /*!
 * \brief  This interface is to get bluetooth helper capabilities
 *
 * Bluetooth helper shall return the bluetooth helper capabilities.\n
 * Middleware shall call this interface and decide how to use of bluetooth helper interfaces further.
 *
 * \param[out] capabilities - helper capabilities.
 * \return  0 on sucess.\n -1 on failure.
 * \sa XBT_CAPABILITIES
 */
int32_t xbt_get_capabilities(XBT_CAPABILITIES * const capabilities);
/*! @}*/

/*! \addtogroup Bluetooth_Adapter
*
*  @{
*/

 /*!
 * \brief  This interface is to make the bluetooth adapter ready to use.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \return  0 on sucess.\n -1 on failure.
 * \sa xbt_stop_adapter
 */
int32_t xbt_start_adapter(const XBT_ADAPTER_IFACE ifName);

 /*!
 * \brief  This interface is to get a given bluetooth adapter properties.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \param[out] adapter_info - Bluetooth Adapter information.
 * \return  0 on sucess.\n -1 on failure.
 *
 */
int32_t xbt_get_adapter_info(const XBT_ADAPTER_IFACE ifName,
                               XBT_ADAPTER_INFO *adapter_info);

 /*!
 * \brief  This interface is to change a given adapter property.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name.
 * \param[in] property - property needs to be changed.
 * \param[in] val - property value to be set.
 * \return  0 on sucess.\n -1 on failure.
 *
 */
int32_t xbt_set_adapter_property(const XBT_ADAPTER_IFACE ifName,
                               XBT_ADAPTOR_PROPERTY property,
                               XBT_PROPERTY_VAL val);

 /*!
 * \brief  This interface is to get the number of services supported by the given adapter.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \param[out] service_uuids - service UUIDs
 * \param[in,out] num_services - number of services.
 * \return  0 on sucess.\n -1 on failure.
 *
 */
int32_t xbt_get_adapter_services(const XBT_ADAPTER_IFACE ifName,
                               XBT_SERVICE_UUID *service_uuids,
                               uint16_t *num_services);

 /*!
 * \brief  This interface is to get list of paired remote bluetooth devices with a given adapter.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \param[out] remote_devices - list of remote bluetooth device address
 * \param[in,out] num_remote_devices - number of remote bluetooth device.
 * \return  0 on sucess.\n -1 on failure.
 *
 */
int32_t xbt_get_paired_devices(const XBT_ADAPTER_IFACE ifName,
                               XBT_REMOTE_DEVICE *remote_devices,
                               uint16_t   *num_remote_devices);

 /*!
 * \brief  This interface is to get list of paired and connected remote bluetooth devices with a given adapter.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \param[out] remote_devices - list of remote bluetooth device address
 * \param[in,out] num_remote_devices - number of remote bluetooth device.
 * \return  0 on sucess.\n -1 on failure.
 *
 */
int32_t xbt_get_connected_devices(const XBT_ADAPTER_IFACE ifName,
                               XBT_REMOTE_DEVICE *remote_devices,
                               uint16_t   *num_remote_devices);

/*!
* \brief  This interface is to get list of paired remote bluetooth devices with a given adapter.
*
* \param[in] ifName - Bluetooth Adapter Interface Name.
* \param[in] filter - Bluetooth device discovery filter.
* \return  0 on sucess.\n -1 on failure.
*
*/
int32_t xbt_set_device_discovery_filter(const XBT_ADAPTER_IFACE ifName, XBT_SCAN_FILTER *filter);

 /*!
 * \brief  This interface is to start remote bluetooth devices discovery.
 *
 * Middleware shall call this function to initiate a remote devices discovery.\n
 * Bluetooth helper shall start scanning for the remote devices and
 * it shall immediately return this callto middleware.\n
 * Bluetooth helper shall start caching the scan results.
 * Bluetooth helper shall manage the scan results as and when
 * a new device is found or already found device disappears.\n
 * Bluetooth helper shall notify middleware (incase middleware subscribed for)
 * whenever scan results gets changed.
 *
 * \attention Bluetooth helper should clear the previous scan results before start discovering. \n
 *
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \return  0 on sucess.\n -1 on failure.
 *
 */
int32_t xbt_start_remote_device_discovery(const XBT_ADAPTER_IFACE ifName);

 /*!
 * \brief  This interface is to stop an on going remote device discovery.
 *
 * Middleware shall stop the on going remote device discovery.
 * Bluetooth helper shall stop the discovery process immediately.
 * Bluetooth helper shall keep the scan results.
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \return  0 on sucess.\n -1 on failure.
 *
 */
int32_t xbt_stop_remote_device_discovery(const XBT_ADAPTER_IFACE ifName);

 /*!
 * \brief  This interface is to cancel an remote device discovery.
 *
 * Bluetooth helper shall stop the discovery process if it is not stopped before.
 * Bluetooth helper shall clear the scan resutls.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \return  0 on sucess.\n -1 on failure.
 *
 */
int32_t xbt_cancel_remote_device_discovery(const XBT_ADAPTER_IFACE ifName);

 /*!
 * \brief  This interface is to get the number of devices discovered.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \param[out] numEntries - number of devices discovered
 * \return  0 on sucess.\n -1 on failure.
 *
 */
int32_t xbt_get_num_scan_result_entries(const XBT_ADAPTER_IFACE ifName,
                                        uint16_t * const numEntries);

 /*!
 * \brief  This interface is to get an device information from the scan result.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \param[in] indx - device index
 * \param[out] scanResult - scan result
 * \return  0 on sucess.\n -1 on failure.
 *
 */
int32_t xbt_retrieve_scan_results(const XBT_ADAPTER_IFACE ifName,
                                uint16_t indx,
                                XBT_SCAN_RESULT *scanResult);

 /*!
 * \brief  This interface is to stop the adapter from usage.
 *
 * \attention This function
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \return  0 on sucess.\n -1 on failure.
 * \sa xbt_start_adapter
 */
int32_t xbt_stop_adapter(const XBT_ADAPTER_IFACE ifName);
/*! @}*/

/*! \addtogroup Remote_Device
*
*  @{
*/

 /*!
 * \brief  This interface is to pair a remote bluetooth devices with a given adapter.
 *
 * Middleware shall request to pair a device with an adapter.
 * Bluetooth helper shall initiate the pair request and return the call immediately.\n
 * Bluetooth helper shall use appropriate pair mechanism to pair the deivces.\n
 * Bluetooth shall request middleware to display/ confirm the pin codes or
 * passkeys with the user.\n
 * Bluetooth helper shall take care of generating the pin codes or pass keys by itself.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \param[in] remote_address - Address of remote bluetooth device.
 * \param[out] req_id - unique id of the pairing request for future reference.
 * \return  0 on sucess.\n -1 on failure.
 *
 */
int32_t xbt_pair_remote_device(const XBT_ADAPTER_IFACE ifName,
                                char *remote_address,
                                uint32_t *req_id);

 /*!
 * \brief  This interface is to cancel a pairing request.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \param[in] remote_address - Address of remote bluetooth device.
 * \param[in] remote_address - Address of remote bluetooth device.
 * \param[in] property - property needs to be changed
 * \param[in] val - property value to be set.
 *
 * \return  0 on sucess.\n -1 on failure.
 */
int32_t xbt_cancel_pairing(uint32_t *req_id);

  /*!
  * \brief  This interface is to connect a remote bluetooth devices with a given adapter.
  *
  * Middleware shall request to connect a device with an adapter.
  * Bluetooth helper shall initiate the connect request and return the call immediately.\n
  * Bluetooth helper shall use appropriate connect mechanism to connect the deivces.\n
  * \param[in] ifName - Bluetooth Adapter Interface Name
  * \param[in] remote_address - Address of remote bluetooth device.
  * \param[in] req_id - unique id of the pairing request for reference.
  * \return  0 on sucess.\n -1 on failure.
  *
  */
 int32_t xbt_connect_remote_device(const XBT_ADAPTER_IFACE ifName,
                                 char *remote_address,
                                 uint32_t *req_id);


  /*!
  * \brief  This interface is to disconnect a remote bluetooth devices with a given adapter.
  *
  * Middleware shall request to disconnect a device with an adapter.
  * Bluetooth helper shall initiate the disconnect request and return the call immediately.\n
  * Bluetooth helper shall use appropriate disconnect mechanism to disconnect the deivces.\n
  * \param[in] ifName - Bluetooth Adapter Interface Name
  * \param[in] remote_address - Address of remote bluetooth device.
  * \param[in] req_id - unique id of the pairing request for reference.
  * \return  0 on sucess.\n -1 on failure.
  *
  */
 int32_t xbt_disconnect_remote_device(const XBT_ADAPTER_IFACE ifName,
                                 char *remote_address,
                                 uint32_t *req_id);



 /*!
 * \brief  This interface is to remove a paired remote bluetooth device.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \param[in] remote_address - Address of remote bluetooth device.
 * \return  0 on sucess.\n -1 on failure.
 *
 */
int32_t xbt_remove_remote_device(const XBT_ADAPTER_IFACE ifName,
                                char *remote_address);

 /*!
 * \brief  This interface is to acquire the remote fd based on the uuid
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \param[in] remote_address - Address of remote bluetooth device.
 * \param[in] uuid - uuid of the service to acquire fd.
 * \param[out] acquired_fd - acquired fd will be given here.
 * \param[out] acquired_mtu - acquired mtu will be given here.
 * \return  0 on sucess.\n -1 on failure.
 *
 */
int32_t xbt_acquire_remote_fd(const XBT_ADAPTER_IFACE ifName,
                                 char *remote_address, const char* uuid, int32_t* acquired_fd, uint16_t* acquired_mtu);

  /*!
  * \brief  This interface is to acquire the remote write fd based on the uuid
  *
  * \param[in] ifName - Bluetooth Adapter Interface Name
  * \param[in] remote_address - Address of remote bluetooth device.
  * \param[in] uuid - uuid of the service to acquire fd.
  * \param[out] acquired_fd - acquired fd will be given here.
  * \param[out] acquired_mtu - acquired mtu will be given here.
  * \return  0 on sucess.\n -1 on failure.
  *
  */
 int32_t xbt_acquire_remote_write_fd(const XBT_ADAPTER_IFACE ifName,
                                  char *remote_address, const char* uuid, int32_t* acquired_fd, uint16_t* acquired_mtu);

  /*!
  * \brief  This interface is to stop the notify of  gatt remote fd based on the uuid
  *
  * \param[in] ifName - Bluetooth Adapter Interface Name
  * \param[in] remote_address - Address of remote bluetooth device.
  * \param[in] uuid - uuid of the service to stop the notify fd.
  * \return  0 on sucess.\n -1 on failure.
  *
  */
 int32_t xbt_stop_notify_fd(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid);

  /*!
  * \brief  This interface is to start the notify for a gatt uuid
  *
  * \param[in] ifName - Bluetooth Adapter Interface Name
  * \param[in] remote_address - Address of remote bluetooth device.
  * \param[in] uuid - uuid of the service to start notify.
  * \return  0 on sucess.\n -1 on failure.
  *
  */
 int32_t xbt_start_notify(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid);

 /*!
 * \brief  This interface is to remove a paired remote bluetooth device.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \param[in] remote_address - Address of remote bluetooth device.
 * \param[out] device_info - Remote Bluetooth device information.
 * \return  0 on sucess.\n -1 on failure.
 *
 */
int32_t xbt_get_remote_device_info(const XBT_ADAPTER_IFACE ifName,
                                char *remote_address,
                               XBT_REMOTE_DEVICE_INFO   *device_info);

 /*!
 * \brief  This interface is to get the list of services of a remote bluetooth device.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \param[in] remote_address - Address of remote bluetooth device.
 * \param[out] service_uuids - service UUIDs
 * \param[in,out] num_services - number of services.
 * \return  0 on sucess.\n -1 on failure.
 */
int32_t xbt_get_remote_services(const XBT_ADAPTER_IFACE ifName,
                                char *remote_address,
                               XBT_SERVICE_UUID *service_uuids,
                               uint16_t *num_services);

 /*!
 * \brief  This interface is to set a remote bluetooth device property.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \param[in] remote_address - Address of remote bluetooth device.
 * \param[in] property - property needs to be changed
 * \param[in] val - property value to be set.
 *
 * \return  0 on sucess.\n -1 on failure.
 */

int32_t xbt_set_remote_device_property(const XBT_ADAPTER_IFACE ifName,
                                char *remote_address,
                               XBT_REMOTE_DEV_PROPERTY property,
                               XBT_PROPERTY_VAL val);


 /*!
 * \brief  This interface is to send response to any remote device request.
 *
 * \param[in] request_id - Remote Device Request ID
 * \param[in] response - User response to the request.
 *
 * \return  0 on sucess.\n -1 on failure.
 */
int32_t xbt_send_response(uint32_t request_id, XBT_RESPONSE response);

 /*!
 * \brief  This interface is to send pin code for a pairing request.
 *
 * \param[in] request_id - Remote Device Request ID
 * \param[in] pincode - pincode (example 001234).
 *
 * \return  0 on sucess.\n -1 on failure.
 */
int32_t xbt_send_pincode(uint32_t request_id, char *pincode);

 /*!
 * \brief  This interface is to send passkey  for a pairing request.
 *
 * \param[in] request_id - Remote Device Request ID
 * \param[in] passkey - pass key (1234).
 *
 * \return  0 on sucess.\n -1 on failure.
 */
int32_t xbt_send_passkey(uint32_t request_id, uint32_t passkey);

 /*!
 * \brief  This interface is to set pin code for a pairing request.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \param[in] remote_address - Address of remote bluetooth device.
 * \param[in] pincode - pincode (example 001234).
 *
 * \return  0 on sucess.\n -1 on failure.
 */
int32_t xbt_set_pincode(const XBT_ADAPTER_IFACE ifName,
                        char *remote_address,
                        char *pincode);


int32_t xbt_get_remote_device_addr(const XBT_ADAPTER_IFACE ifName,
                               uint32_t request_id,
                               char   *device_addr);

 /*!
 * \brief  This interface is to cancel pairing request.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \param[in] remote_address - Address of remote bluetooth device.
 *
 * \return  0 on sucess.\n -1 on failure.
 */
int32_t xbt_cancel_pair_remote_device(const XBT_ADAPTER_IFACE ifName,
                                char *remote_address);

 /*!
  * \brief  This interface is to get the profile UUID for the Media Transport interface.
  *
  * Middleware shall request to get the profile UUId for specific device address.
  * \param[in] ifName - Bluetooth Adapter Interface Name
  * \param[in] remote_address - Address of remote bluetooth device.
  * \param[out] profile_uuid - profile-id for the connected Mediatransport interface .
  * \return  0 on sucess.\n -1 on failure.
  *
  */

 int32_t xbt_get_media_transport_profile_remote_device(const XBT_ADAPTER_IFACE ifName,
                                char *remote_address,
                                char *profile_uuid,
                                char *profile_status);
/*!
* \brief  This interface is to get the battery status of
*           a ble RCU device.
*
* \param[in] ifName - Bluetooth Adapter Interface Name
* \param[in] remote_address - Address of remote bluetooth device.
* \param[in] val -Output data which indicates remaning battery life in percentage.
*
* \return  0 on sucess.\n -1 on failure.
*/

    int32_t xbt_get_remote_device_BatteryPercentage(const XBT_ADAPTER_IFACE ifName,
                                   char *remote_address,uint8_t *val );

/*! @}*/

/*! \addtogroup SPP
*
*  @{
*/

int32_t xbt_spp_start(const XBT_ADAPTER_IFACE ifName);

int32_t xbt_spp_create_proxy(const XBT_ADAPTER_IFACE ifName,
                                        char *addr, XBT_SERIAL_HANDLE *hSerial);
int32_t xbt_spp_remove_proxy(const XBT_ADAPTER_IFACE ifName,char *addr, XBT_SERIAL_HANDLE hSerial);

/* RCU OTA */

int32_t xbt_rcu_ota_service_init(char* addr, char* name);
int32_t xbt_rcu_ota_service_terminate(void);
int32_t xbt_rcu_ota_register_device(char *addr, XBT_GATT_UUID* pst_acquire_uuid);
int32_t xbt_rcu_ota_get_current_sw_version(char* addr, uint32_t* pu32_sw_version, uint32_t* pu32_sw_id);
int32_t xbt_rcu_ota_get_image_sw_version(char* addr, char* pc_file_name ,uint32_t* pu32_sw_version, uint32_t* pu32_sw_id);
int32_t xbt_rcu_ota_stop(char *addr);
int32_t xbt_rcu_ota_close_session(char *addr);
int32_t xbt_rcu_get_device_swversion(char* addr, char* sw_ver);



#endif /*!_X_BLUETOOTH_H_*/

