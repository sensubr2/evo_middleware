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
#ifndef _X_B5_MANAGER_H_

#ifdef __cplusplus
#define EXTERNC extern "C"
#else
#define EXTERNC
#endif

#define _X_B5_MANAGER_H_
#define XB5_BLUETOOTH_STACK_OBJ_PATH_LEN_MAX 100
#define XB5_BLUETOOTH_STACK_SERVICE_NAME			"org.bluez"
#define XB5_BLUETOOTH_STACK_ROOT_OBJECT_PATH    "/"
#define XB5_BLUETOOTH_STACK_OBJECT_PATH				"/org/bluez"
#define XBT_AGENT_OBJ_PATH_PREFIX   "/org/bluez/agent"


//#define XB5_ADAPTER_INTEFACE						"org.bluez.Adapter1"
#define XB5_ADAPTER_INTEFACE						"org.bluez.Adapter1"
#define XB5_DEVICE_INTEFACE     					"org.bluez.Device1"
#define XB5_BATTERY_INTERFACE                       "org.bluez.Battery1"
#define XB5_MEDIA_TRANSPORT_INTERFACE               "org.bluez.MediaTransport1"
#define XB5_GATT_SERVICE_INTRFACE                   "org.bluez.GattService1"
#define XB5_GATT_CHARACTERISTIC_INTERFACE           "org.bluez.GattCharacteristic1"
#define XB5_GATT_DESCRIPTOR_INTERFACE               "org.bluez.GattDescriptor1"
#define XBT_AGENT_IO_METHOD_DISPLAY_ONLY                    "DisplayOnly"
#define XBT_AGENT_IO_METHOD_DISPLAY_YES_NO                  "DisplayYesNo"
#define XBT_AGENT_IO_METHOD_KEYBOARD_ONLY                   "KeyboardOnly"
#define XBT_AGENT_IO_METHOD_NO_INPUT_NO_OUPUT               "NoInputNoOutput"
#define XBT_AGENT_IO_METHOD_KEYBOARD_DISPLAY                "KeyboardDisplay"

#define XB5_ADAPTER_METHOD_GET_PROPERTIES        	"GetProperties"
#define XB5_ADAPTER_METHOD_SET_PROPERTY          	"SetProperty"
#define XB5_ADAPTER_METHOD_REGISTER_AGENT        	"RegisterAgent"
#define XB5_ADAPTER_METHOD_REQUEST_SESSION          "RequestSession"
#define XB5_ADAPTER_METHOD_RELEASE_SESSION          "ReleaseSession"	/* To Do */
#define XB5_ADAPTER_METHOD_START_DISCOVERY          "StartDiscovery"
#define XB5_ADAPTER_METHOD_STOP_DISCOVERY           "StopDiscovery"
#define XB5_ADAPTER_METHOD_FIND_DEVICE              "FindDevice"        /* To Do */
#define XB5_ADAPTER_METHOD_LIST_DEVICES             "ListDevices"       /* To Do */
#define XB5_ADAPTER_METHOD_CREATE_DEVICE            "CreateDevice"
#define XB5_ADAPTER_METHOD_CREATE_PAIRED_DEVICE     "CreatePairedDevice"
#define XB5_ADAPTER_METHOD_CANCEL_DEVICE_CREATION   "CancelDeviceCreation"
#define XB5_ADAPTER_METHOD_REMOVE_DEVICE            "RemoveDevice"
#define XB5_ADAPTER_METHOD_UNREGISTER_AGENT         "UnregisterAgent"

#define XB5_NUM_OF_ADAPTER_SIGNAL                   (5)
#define XB5_ADAPTER_SIGNAL_PROPERTY_CHANGE          "PropertyChanged"
#define XB5_ADAPTER_SIGNAL_DEVICE_FOUND             "DeviceFound"
#define XB5_ADAPTER_SIGNAL_DEVICE_DISAPEARED        "DeviceDisappeared"
#define XB5_ADAPTER_SIGNAL_DEVICE_CREATED           "DeviceCreated"
#define XB5_ADAPTER_SIGNAL_DEVICE_REMOVED           "DeviceRemoved"

#define XB5_DBUS_DEFAULT_WAIT_TIME              	(-1) /*in milliseconds */


#define XB5_DEVICE_METHOD_GET_PROPERTIES        	"GetProperties"
#define XB5_DEVICE_METHOD_SET_PROPERTY          	"SetProperty"
#define XB5_DEVICE_METHOD_DISCOVER_SERVICES     	"DiscoverServices"
#define XB5_DEVICE_METHOD_CANCEL_DISCOVERY      	"CancelDiscovery"
#define XB5_DEVICE_METHOD_DISCONNECT            	"Disconnect"
#define XB5_DEVICE_METHOD_LIST_NODES            	"ListNodes"
#define XB5_DEVICE_METHOD_CREATE_NODE           	"CreateNode"
#define XB5_DEVICE_METHOD_REMOVE_NODE           	"RemoveNode"

#define XB5_NUM_OF_DEVICE_SIGNAL					4

#define XB5_DEVICE_SIGNAL_PROPERTY_CHANGE			"PropertyChanged"
#define XB5_DEVICE_SIGNAL_DISCONNECT_REQUESTED		"DisconnectRequested"
#define XB5_DEVICE_SIGNAL_NODE_CREATED				"NodeCreated"
#define XB5_DEVICE_SIGNAL_NODE_REMOVED				"NodeRemoved"

#define XBT_MANAGER_OBJECT_PATH_MAX_LENGTH      (128)
#define XBT_MANAGER_WORKING_BUFFER_SIZE         (2048)
#define XBT_MANAGER_MAX_FILE_PATH               (256)   /* Caution: Currently used in stack variables as well.*/
#define XBT_ADAPTER_PATH_LENGTH                 (16)    /*!< Maximum length of adapterpath length \n  \b Example "/org/bluez/hci0","/org/bluez/hci1" */

#ifndef BLUEZ_STORAGE_PATH
#define XBT_MANAGER_STORAGE_PATH                "/var/lib/bluetooth"
#else
#define XBT_MANAGER_STORAGE_PATH                BLUEZ_STORAGE_PATH
#endif /*!BLUEZ_STORAGE_PATH*/


#define XB5_MANAGER_ERROR_ALREADY_EXISTS        "org.bluez.Error.AlreadyExists"
#define XB5_MANAGER_ERROR_DOESNOT_EXISTS        "org.bluez.Error.DoesNotExist"
#define XB5_MANAGER_ERROR_NOT_READY             "org.bluez.Error.NotReady"
#define XB5_MANAGER_ERROR_FAILED                "org.bluez.Error.Failed"
#define XB5_MANAGER_ERROR_INVALID_ARG           "org.bluez.Error.InvalidArguments"
#define XB5_MANAGER_ERROR_NOT_AUTHORISED        "org.bluez.Error.NotAuthorized"
#define XB5_MANAGER_ERROR_REJECTED              "org.bluez.Error.Rejected"
#define XB5_MANAGER_ERROR_OUT_OF_MEMORY         "org.bluez.Error.OutOfMemory"
#define XB5_MANAGER_ERROR_NOT_IN_PROGRESS       "org.bluez.Error.NotInProgress"
#define XB5_MANAGER_ERROR_NO_SUCH_ADAPTER       "org.bluez.Error.NoSuchAdapter"
#define XB5_MANAGER_ERROR_CANCALED              "org.bluez.Error.Canceled"

#define XB5_MAX_REMOTE_DEVICES_PER_ADAPTER  		(XBT_MAX_PAIRED_DEVICES_PER_ADAPTER * 2)

#define XB5_GATT_UUID_FLAG_BROADCAST              "broadcast"
#define XB5_GATT_UUID_FLAG_READ                   "read"
#define XB5_GATT_UUID_FLAG_WRITE_WITHOUT_RESPONSE "write-without-response"
#define XB5_GATT_UUID_FLAG_WRITE                  "write"
#define XB5_GATT_UUID_FLAG_NOTIFY                 "notify"
#define XB5_GATT_UUID_FLAG_INDICATE               "indicate"
#define XB5_GATT_UUID_FLAG_AUTH_WRITE             "authenticated-signed-writes"
#define XB5_GATT_UUID_FLAG_RELIABLE_WRITE         "reliable-write"
#define XB5_GATT_UUID_FLAG_WRITABLE_AUX           "writable-auxiliaries"
#define XB5_GATT_UUID_FLAG_ENCRIPT_READ           "encrypt-read"
#define XB5_GATT_UUID_FLAG_ENCRIPT_WRITE          "encrypt-write"
#define XB5_GATT_UUID_FLAG_ENCRIPT_AUTH_READ      "encrypt-authenticated-read"
#define XB5_GATT_UUID_FLAG_ENCRIPT_AUTH_WRITE     "encrypt-authenticated-write"
#define XB5_GATT_UUID_FLAG_SECURE_READ            "secure-read"
#define XB5_GATT_UUID_FLAG_SECURE_WRTE            "secure-write"
#define XB5_GATT_UUID_FLAG_AUTHORIZE              "authorize"

/**
 * XB5 setup
 */
typedef struct tag_xb5_setup
{
    XBT_IO  io_method;          /*< System's IO capability. This is used to decide the pairing method. */
    int dispatcher_priority;    /*< Dbus Message Dispatcher thread's Priority */
}XB5_SETUP;

typedef struct tag_xb5_device_info
{
    XBT_REMOTE_DEVICE_INFO  *props;               /*< Bluetooth remote device Properties */
    uint16_t            num_services;           /*< Number of Services supported by the Bluetooth Adapter */
    XBT_SERVICE_UUID    *services;              /* Service UUIDS */
    char *addr;
}XB5_DEVICE_INFO;

typedef struct tag_xb5_adapter
{
    char iface_name[XBT_DEVICE_INTERFACE_NAME_LENGTH];  /* Iface Name exposed to application */
    char address[XBT_DEVICE_ADDRESS_LENGTH];  /* Adapter Physical Address */
    char obj_path[XBT_MANAGER_OBJECT_PATH_MAX_LENGTH]; /* Object Path */
    uint32_t ref_count;  /* Adapter reference count. */
    XBT_IO io_caps;    /* Current IO Caps */
    uint32_t agent_id;   /* Adapter wide Agent ID */
    void* user_data;     /* DBUS user Data to uniquely Identify the Adapter. */
    uint32_t num_remote_devices; /* Number of Remote Devices. This is to limit the bt helper */
    uint32_t is_scanning;
    XB5_DEVICE_INFO rd_list;   /* List of known Remote devices. Includes Paired/ unpaired */
    struct tag_xb5_adapter * next;       /* link to the next adapter */
}XB5_ADAPTER;

typedef enum tag_xb5_device_filter_by
{
    XB5_DEVICE_FILTER_BY_ADDRESS,
    XB5_DEVICE_FILTER_BY_OBJECT_PATH,
    XB5_DEVICE_FILTER_BY_INDEX
}XB5_DEVICE_FILTER_BY;

typedef union tag_xb5_device_filter_param
{
    char* devAddr;
    char* devObjPath;
    int devIndx;
}XB5_DEVICE_FILTER_PARAM;

typedef struct tag_xb5_filter_remote_device
{
    XB5_DEVICE_FILTER_BY filterBy;
    XB5_DEVICE_FILTER_PARAM filterParam;
}XB5_FILTER_REMOTE_DEVICE;

EXTERNC int32_t xb5_get_num_scan_results(const XBT_ADAPTER_IFACE ifName,uint16_t * const numEntries);
EXTERNC int32_t xb5_retrieve_scan_results(const XBT_ADAPTER_IFACE ifName,uint16_t indx, XBT_SCAN_RESULT *scanResult);
#endif /*_X_B5_MANAGER_H_*/

