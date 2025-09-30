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
#ifndef _X_MTK_MANAGER_H_

#ifdef __cplusplus
#define EXTERNC extern "C"
#else
#define EXTERNC
#endif

#define _X_MTK_MANAGER_H_


/**
 * MTK  setup
 */
#define XMTK_HOG_UUID                                "00001812-0000-1000-8000-00805f9b34fb"
#define XMTK_BATTERY_UUID                            "0000180f-0000-1000-8000-00805f9b34fb"
#define XMTK_HSP_HS_UUID                             "00001108-0000-1000-8000-00805f9b34fb"
#define XMTK_A2DP_SINK_UUID                          "0000110b-0000-1000-8000-00805f9b34fb"
#define XMTK_ADVANCED_AUDIO_UUID                     "0000110d-0000-1000-8000-00805f9b34fb"
#define XMTK_A2DP_SOURCE_UUID                        "0000110a-0000-1000-8000-00805f9b34fb"
#define XMTK_BATTERY_LEVEL_UUID                      "00002a19-0000-1000-8000-00805f9b34fb"
#define XMTK_MULTI_GATTC_APP_UUID                     "aaaa"
#define XMTK_MULTI_GATTC_APP_UUID_MAX_LEN            6

typedef enum tag_xmtk_discovery_filter
{
    XMTK_DISCOVERY_FILTER_ALL = 0xFF,
    XMTK_DISCOVERY_FILTER_A2DP_SRC = 0x1,
    XMTK_DISCOVERY_FILTER_A2DP_SINK = 0x2,
    XMTK_DISCOVERY_FILTER_HID = 0x4,
    XMTK_DISCOVERY_FILTER_HFP = 0x8,
    XMTK_DISCOVERY_FILTER_SPP = 0x10
}XMTK_DISCOVERY_FILTER;

#define XBT_MANAGER_OBJECT_PATH_MAX_LENGTH      (128)

typedef struct tag_xmtk_setup
{
    XBT_IO  io_method;          /*< System's IO capability. This is used to decide the pairing method. */
    int32_t dispatcher_priority;    /*< Dbus Message Dispatcher thread's Priority */
}XMTK_SETUP;

typedef struct tag_xmtk_device_info
{
    XBT_REMOTE_DEVICE_INFO  *props;               /*< Bluetooth remote device Properties */
    uint16_t            num_services;           /*< Number of Services supported by the Bluetooth Adapter */
    XBT_SERVICE_UUID    *services;              /* Service UUIDS */
    char *addr;
}XMTK_DEVICE_INFO;

typedef struct tag_xmtk_adapter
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
    XMTK_DEVICE_INFO rd_list;   /* List of known Remote devices. Includes Paired/ unpaired */
    struct tag_xmtk_adapter * next;       /* link to the next adapter */
}XMTK_ADAPTER;

typedef enum tag_xmtk_device_filter_by
{
    XMTK_DEVICE_FILTER_BY_ADDRESS,
    XMTK_DEVICE_FILTER_BY_OBJECT_PATH,
    XMTK_DEVICE_FILTER_BY_INDEX
}XMTK_DEVICE_FILTER_BY;

typedef union tag_xmtk_device_filter_param
{
    char* devAddr;
    char* devObjPath;
    int32_t devIndx;
}XMTK_DEVICE_FILTER_PARAM;

typedef struct tag_xmtk_filter_remote_device
{
    XMTK_DEVICE_FILTER_BY filterBy;
    XMTK_DEVICE_FILTER_PARAM filterParam;
}XMTK_FILTER_REMOTE_DEVICE;

#endif /*_X_B5_MANAGER_H_*/

