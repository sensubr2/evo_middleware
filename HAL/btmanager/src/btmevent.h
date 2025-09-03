/*****************************************************************************

        Copyright (c) Synamedia Limited 
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
****************************************************************************/

#ifndef _BTMEVENT_H_
#define _BTMEVENT_H_


#include <stdint.h>
extern OS_EVENT *BTM_EV_QUEUE;

#define DUMMY_TASK              (0xFF)

#define BTM_EV_OFFSET           (0x80000)

#define BTM_EV_START                                    (BTM_EV_OFFSET + 0x001)
#define BTM_EV_STOP                                     (BTM_EV_OFFSET + 0x002)


#define BTM_EV_BRING_UP_ADAPTER                         (BTM_EV_OFFSET + 0x003)

typedef struct tag_btm_pl_bring_up_adapter
{
    BTM_ADAPTER_ID adapter_id;

}BTM_PL_BRING_UP_ADAPTER;

#define BTM_EV_BRING_DOWN_ADAPTER                       (BTM_EV_OFFSET + 0x004)

typedef struct tag_btm_pl_bring_down_adapter
{
    BTM_ADAPTER_ID adapter_id;

}BTM_PL_BRING_DOWN_ADAPTER;

#define BTM_EV_GET_ADAPTER_INFO                         (BTM_EV_OFFSET + 0x005)

typedef struct tag_btm_pl_get_adapter_info
{
    BTM_ADAPTER_ID adapter_id;
    BTM_ADAPTER_INFO    *info;

}BTM_PL_GET_ADAPTER_INFO;


#define BTM_EV_SET_ADAPTER_PROPERTY                     (BTM_EV_OFFSET + 0x006)

typedef struct tag_btm_pl_set_adapter_property
{
    BTM_ADAPTER_ID      adapter_id;
    BTM_ADAPTOR_PROPERTY property;
    BTM_PROPERTY_VAL val;

}BTM_PL_SET_ADAPTER_PROPERTY;

#define BTM_EV_INITIATE_SCAN                            (BTM_EV_OFFSET + 0x007)

typedef struct tag_btm_pl_initiate_scan
{
    BTM_ADAPTER_ID adapter_id;

}BTM_PL_INITIATE_SCAN;

#define BTM_EV_STOP_SCAN                                (BTM_EV_OFFSET + 0x008)

typedef struct tag_btm_pl_stop_scan
{
    BTM_ADAPTER_ID adapter_id;

}BTM_PL_STOP_SCAN;

#define BTM_EV_CANCEL_SCAN                              (BTM_EV_OFFSET + 0x009)

typedef struct tag_btm_pl_cancel_scan
{
    BTM_ADAPTER_ID adapter_id;

}BTM_PL_CANCEL_SCAN;

#define BTM_EV_GET_NUM_DISCOVERED_DEVICES               (BTM_EV_OFFSET + 0x00A)

typedef struct tag_btm_pl_get_num_discovered_devices
{
    BTM_ADAPTER_ID  adapter_id;
    USHORT          *num_devices;

}BTM_PL_GET_NUM_DISCOVERED_DEVICES;

#define BTM_EV_GET_DISCOVERED_DEVICE_INFO               (BTM_EV_OFFSET + 0x00B)

typedef struct tag_btm_pl_get_discovered_device_info
{
    BTM_ADAPTER_ID  adapter_id;
    USHORT          indx;
    BTM_SCAN_RESULT *scan_result;

}BTM_PL_GET_DISCOVERED_DEVICE_INFO;


#define BTM_EV_GET_REMOTE_DEVICE_INFO        (BTM_EV_OFFSET + 0x00C)

typedef struct tag_btm_pl_get_remote_device_info
{
    BTM_ADAPTER_ID  adapter_id;
    char *addr;
    BTM_REMOTE_DEVICE_INFO *info;

}BTM_PL_GET_REMOTE_DEVICE_INFO;

#define BTM_EV_SEND_PASS_KEY        (BTM_EV_OFFSET + 0x00D)

typedef struct tag_btm_pl_send_pass_key
{
    BTM_REQUEST_HANDLE h_id;
    ULONG passkey;

}BTM_PL_SEND_PASS_KEY;

#define BTM_EV_SEND_PINCODE        (BTM_EV_OFFSET + 0x00E)

typedef struct tag_btm_pl_send_pincode
{
    BTM_REQUEST_HANDLE h_id;
    char pincode[BTM_PINCODE_LENGTH];

}BTM_PL_SEND_PINCODE;

#define BTM_EV_SEND_RESPONSE        (BTM_EV_OFFSET + 0x00F)

typedef struct tag_btm_pl_send_response
{
    BTM_REQUEST_HANDLE h_id;
    BTM_RESPONSE response;

}BTM_PL_SEND_RESPONSE;


#define BTM_EV_PAIR_REMOTE_DEVICE        (BTM_EV_OFFSET + 0x010)

typedef struct tag_btm_pl_pair_remote_device
{
    BTM_ADAPTER_ID  adapter_id;
    char addr[BTM_DEVICE_ADDRESS_LENGTH];

}BTM_PL_PAIR_REMOTE_DEVICE;

#define BTM_EV_CANCEL_PAIRING                           (BTM_EV_OFFSET + 0x011)

typedef struct tag_btm_pl_cancel_pairing
{
    BTM_ADAPTER_ID  adapter_id;
    char addr[BTM_DEVICE_ADDRESS_LENGTH];

}BTM_PL_CANCEL_PAIRING;

#define BTM_EV_REMOVE_REMOTE_DEVICE                     (BTM_EV_OFFSET + 0x012)

typedef struct tag_btm_pl_remove_remote_device
{
    BTM_ADAPTER_ID  adapter_id;
    char addr[BTM_DEVICE_ADDRESS_LENGTH];

}BTM_PL_REMOVE_REMOTE_DEVICE;

#define BTM_EV_GET_NUM_PAIRED_DEVICE                    (BTM_EV_OFFSET + 0x013)

typedef struct tag_btm_get_num_paired_device
{
    BTM_ADAPTER_ID  adapter_id;
    USHORT          *num_devices;

}BTM_PL_GET_NUM_PAIRED_DEVICE;

#define BTM_EV_GET_PAIRED_DEVICE_INFO        (BTM_EV_OFFSET + 0x014)

typedef struct tag_btm_pl_get_paired_device_info
{
    BTM_ADAPTER_ID  adapter_id;
    USHORT          *num_paired_devices;
    BTM_REMOTE_DEVICE *address_list; /* paired devices address list */
}BTM_PL_GET_PAIRED_DEVICE_INFO;

#define BTM_EV_SET_DISCOVERY_FILTER        (BTM_EV_OFFSET + 0x015)

typedef struct tag_btm_pl_discovery_filter
{
    BTM_ADAPTER_ID  adapter_id;
    BTM_SCAN_FILTER filter;
}BTM_PL_DISCOVERY_FILTER;

#define BTM_EV_CONNECT_REMOTE_DEVICE        (BTM_EV_OFFSET + 0x016)

typedef struct tag_btm_pl_connect_remote_device
{
    BTM_ADAPTER_ID  adapter_id;
    char addr[BTM_DEVICE_ADDRESS_LENGTH];
}BTM_PL_CONNECT_REMOTE_DEVICE;

#define BTM_EV_DISCONNECT_REMOTE_DEVICE        (BTM_EV_OFFSET + 0x017)

typedef struct tag_btm_pl_disconnect_remote_device
{
    BTM_ADAPTER_ID  adapter_id;
    char addr[BTM_DEVICE_ADDRESS_LENGTH];
}BTM_PL_DISCONNECT_REMOTE_DEVICE;

#define BTM_EV_GET_CONNECTED_DEVICE_INFO        (BTM_EV_OFFSET + 0x18)

#define BTM_EV_GET_NUM_DISCOVERED_DEVICES_BY_DEV_TYPE              (BTM_EV_OFFSET + 0x19)

typedef struct tag_btm_pl_get_num_discovered_devices_by_device_type
{
    BTM_ADAPTER_ID  adapter_id;
    USHORT          *num_devices;
    BTMD_DEV_TYPE device_type;

}BTM_PL_GET_NUM_DISCOVERED_DEVICES_BY_DEVICE_TYPE;

typedef struct tag_btm_pl_get_connected_device_info
{
    BTM_ADAPTER_ID  adapter_id;
    USHORT          *num_connected_devices;
    BTM_REMOTE_DEVICE *address_list; /* connected devices address list */
}BTM_PL_GET_CONNECTED_DEVICE_INFO;

#define BTM_EV_PLUGABLE_DEVICE_STATUS                   (BTM_EV_OFFSET + 0x400)

typedef struct tag_btm_pl_plugable_device_status
{
    PL_PNP_DEVICE_STATUS_EX pnp_dev_status;

}BTM_PL_PLUGABLE_DEVICE_STATUS;

#define BTM_EV_ADAPTER_CONNECTION_STATUS                (BTM_EV_OFFSET + 0x401)

typedef struct tag_btm_pl_adapter_connection_status
{
    char iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    BOOLEAN connected;

}BTM_PL_ADAPTER_CONNECTION_STATUS;

#define BTM_EV_DEVICE_NOTIFICATION_TIMER_EXPIRED        (BTM_EV_OFFSET + 0x402)

typedef struct tag_btm_pl_device_notification_timer_expired
{
    ULONG timer_id;
    TAG   user_data;

}BTM_PL_DEVICE_NOTIFICATION_TIMER_EXPIRED;

#define BTM_EV_NOTIFY_PAIRING_REQUEST        (BTM_EV_OFFSET + 0x600)
typedef struct tag_btm_pl_notify_pairing_request
{
    XBT_EV_USER_REQUEST_PAYLOAD	req;

}BTM_PL_NOTIFY_PAIRING_REQUEST;

#define BTM_EV_NOTIFY_PAIRING_STATUS        (BTM_EV_OFFSET + 0x601)
typedef struct tag_btm_pl_notify_pairing_status
{
    XBT_EV_PAIRING_STATUS_PAYLOAD status;

}BTM_PL_NOTIFY_PAIRING_STATUS;

#define BTM_EV_NOTIFY_DEVICE_APPEARED	(BTM_EV_OFFSET + 0x602)
typedef struct tag_btm_pl_device_appeared_data
{
    XBT_EV_DEVICE_DISCOVERED_PAYLOAD status;

}BTM_PL_NOTIFY_DEVICE_APPEARED_DATA;

#define BTM_EV_NOTIFY_SCANNING_STATUS	(BTM_EV_OFFSET + 0x603)
typedef struct tag_btm_pl_notify_scanning_status
{
    XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD data;

}BTM_PL_NOTIFY_SCANNING_STATUS;

#define BTM_EV_NOTIFY_DEVICE_DISAPPEARED    (BTM_EV_OFFSET + 0x604)
typedef struct tag_btm_pl_device_disappeared_data
{
    XBT_EV_DEVICE_DISAPPERED_PAYLOAD data;

}BTM_PL_NOTIFY_DEVICE_DISAPPEARED_DATA;

#define BTM_EV_NOTIFY_DEVICE_PROPERTY_STATUS    (BTM_EV_OFFSET + 0x605)
typedef struct tag_btm_pl_device_property_status
{
    XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD data;

}BTM_PL_NOTIFY_DEVICE_PROPERTY_STATUS;

#define BTM_EV_REMOVE_ALL   (BTM_EV_OFFSET + 0x606)
typedef struct tag_btm_pl_remove_all
{
    BTM_ADAPTER_ID                  adapter_id;
    BTMD_DEV_TYPE dev_type;
}BTM_PL_REMOVE_ALL;

#define BTM_EV_HID_PATH_RESOLUTION_TIMER_EXPIRED        (BTM_EV_OFFSET + 0x607)

typedef struct tag_btm_pl_hid_path_resolution_timer_expired
{
    ULONG timer_id;
    TAG   user_data;

}BTM_PL_HID_PATH_RESOLUTION_TIMER_EXPIRED;

#define BTM_EV_AUDIO_STREAMING_TIMER_EXPIRED        (BTM_EV_OFFSET + 0x609)

typedef struct tag_btm_pl_audio_streaming_timer_expired
{
    ULONG timer_id;
    char addr[BTM_DEVICE_ADDRESS_LENGTH];

}BTM_PL_AUDIO_STREAMING_TIMER_EXPIRED;

#define BTM_EV_A2DP_CONNECTION_TIMER_EXPIRED        (BTM_EV_OFFSET + 0x60A)

typedef struct tag_btm_pl_audio_a2dp_conn_timer_expired
{
    ULONG timer_id;
    uint32_t req_id;
    char addr[BTM_DEVICE_ADDRESS_LENGTH];
    char ifName[BTM_DEVICE_ADDRESS_LENGTH];

}BTM_PL_AUDIO_A2DP_CONN_TIMER_EXPIRED;

#define BTM_EV_NOTIFY_MEDIA_TRANSPORT_PROPERTY_STATUS    (BTM_EV_OFFSET + 0x60B)
typedef struct tag_btm_pl_notify_media_transport_property_status
{
    XBT_EV_MEDIA_TRANSPORT_PROPERTY_STATUS_PAYLOAD data;
}BTM_PL_NOTIFY_MEDIA_TRANSPORT_PROPERTY_STATUS;

#define BTM_EV_RESET_LAST_REQUEST_HANDLE                                    (BTM_EV_OFFSET + 0x60C)
typedef struct tag_btm_pl_reset_last_request_handle
{
    char addr[BTM_DEVICE_ADDRESS_LENGTH];
}BTM_PL_RESET_LAST_REQUEST_HANDLE;

#define BTM_EV_GET_REMOTE_SW_VERSION               (BTM_EV_OFFSET + 0x60D)

typedef struct tag_btm_pl_get_remote_sw_version
{
    char remote_addr[BTM_DEVICE_ADDRESS_LENGTH];
    XBT_RCU_SOFTWARE_VERSION_INFO *version;

}BTM_PL_GET_REMOTE_SW_VERSION;

#define BTM_EV_NOTIFY_BTTERY_STATUS    (BTM_EV_OFFSET + 0x60E)
typedef struct tag_btm_pl_notify_device_battery_status
{
    XBT_EV_DEVICE_BATTERY_STATUS_PAYLOAD data;
}BTM_PL_NOTIFY_DEVICE_BATTERY_STATUS;

/*-------------------------------------------------------------------------------------------*/
#define BTM_EV_NOTIFY_RCU_OTA_DOWNLOAD_STATUS    (BTM_EV_OFFSET + 0x60F)

typedef struct tag_btm_pl_notify_rcu_ota_download_status
{
    XBT_EVENT_RCU_OTA_PROGRESS_PAYLOAD data;
}BTM_PL_NOTIFY_RCU_OTA_DOWNLOAD_STATUS;

/*-------------------------------------------------------------------------------------------*/
#define BTM_EV_START_RCU_OTA                      (BTM_EV_OFFSET + 0x610)

typedef struct tag_btm_pl_start_rcu_ota
{
    uint8_t au8_device_addr[BTM_DEVICE_ADDRESS_LENGTH];
}BTM_PL_START_RCU_OTA;
/*-------------------------------------------------------------------------------------------*/

#define BTM_EV_NOTIFY_DEVICE_GATT_PROPERTY_STATUS    (BTM_EV_OFFSET + 0x611)
typedef struct tag_btm_pl_notify_device_gatt_status
{
    XBT_EV_DEVICE_GATT_STATUS_PAYLOAD data;
}BTM_PL_NOTIFY_DEVICE_GATT_STATUS;

typedef struct tag_btm_gatt_uuid
{
    char uuid[XBT_DEVICE_SERVICE_UUIDS_LENGTH];
    int read_fd;
    int write_fd;
}BTM_GATT_UUID;

#define BTM_EV_CLEAR_STORAGE                            (BTM_EV_OFFSET + 0x612)
typedef struct tag_btm_pl_clear_storage
{
    char storage[BTM_DEVICE_STORAGE_PATH_LENGTH];
}BTM_PL_CLEAR_STORAGE;

#define BTM_EV_DEVICE_GATT_RELEASE    (BTM_EV_OFFSET + 0x613)
typedef struct tag_btm_pl_device_gatt_release
{
    BTM_GATT_RESOURCE_TYPE resource_type;
    BTM_DEVICE_GATT_UUID_STATE uuid_state;
    int uuid_fd;
    char uuid[BTM_DEVICE_SERVICE_UUIDS_LENGTH];
    uint8_t au8_device_addr[BTM_DEVICE_ADDRESS_LENGTH];
}BTM_PL_DEVICE_GATT_RELEASE;

#define BTM_EV_DEVICE_GATT_RESOURCE_ACQUIRE     (BTM_EV_OFFSET + 0x614)

#define BTM_EV_TERMINATE                                (BTM_EV_OFFSET + 0x500)

#define BTM_EV_RESPONSE                                 (BTM_EV_OFFSET + 0x999)

typedef struct tag_btm_pl_response
{
    STATUS  status;

}BTM_PL_RESPONSE;

#endif /*_BTMEVENT_H_*/

