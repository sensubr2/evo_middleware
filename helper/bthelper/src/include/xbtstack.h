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

#ifndef _XBT_STACK_H_
#define _XBT_STACK_H_

#ifdef __cplusplus
#define EXTERNC extern "C"
#else
#define EXTERNC 
#endif

typedef struct tag_xbt_btstack_op
{
    int32_t (*start)(XBT_SETUP *setup);
    int32_t (*stop)(void);

}XBT_BTSTACK_OP;

typedef struct tag_xbt_adapter_op
{
    int32_t (*start_adapter)(XBT_ADAPTER_IFACE iface);
    int32_t (*get_adapter_properties)(XBT_ADAPTER_IFACE iface, XBT_ADAPTER_INFO *properties);
    int32_t (*get_remote_devices)(XBT_ADAPTER_IFACE iface, XBT_REMOTE_DEVICE *remote, uint16_t *num_remote_devices);
    int32_t (*get_paired_remote_devices)(XBT_ADAPTER_IFACE iface, XBT_REMOTE_DEVICE *remote, uint16_t *num_remote_devices);
    int32_t (*get_connected_remote_devices)(XBT_ADAPTER_IFACE iface, XBT_REMOTE_DEVICE *remote, uint16_t *num_remote_devices);
    int32_t (*get_adapter_services)(XBT_ADAPTER_IFACE iface, XBT_SERVICE_UUID *services, uint16_t *num_services);
    int32_t (*set_adapter_property)(XBT_ADAPTER_IFACE iface, XBT_ADAPTOR_PROPERTY property, XBT_PROPERTY_VAL val);
    int32_t (*start_discovery)(XBT_ADAPTER_IFACE iface);
    int32_t (*stop_discovery)(XBT_ADAPTER_IFACE iface);
    int32_t (*set_pin)(XBT_ADAPTER_IFACE iface, char *addr,char *pincode);
    int32_t (*pair_device)(XBT_ADAPTER_IFACE iface, char *addr, uint32_t *req_id);
    int32_t (*cancel_pair_device)(XBT_ADAPTER_IFACE iface, char *addr);
    int32_t (*remove_device)(XBT_ADAPTER_IFACE iface, char *addr);
    int32_t (*remove_all_devices)(XBT_ADAPTER_IFACE iface);
    int32_t (*stop_adapter)(XBT_ADAPTER_IFACE iface);
    int32_t (*send_response)(uint32_t request_id, XBT_RESPONSE response);
    int32_t (*send_pincode)(uint32_t request_id, char *pincode);
    int32_t (*send_passkey)(uint32_t request_id, uint32_t passkey);
    int32_t (*get_remote_device_addr)(XBT_ADAPTER_IFACE ifName, uint32_t request_id, char *device_addr);
    int32_t (*get_num_scan_results)(const XBT_ADAPTER_IFACE ifName,uint16_t * const numEntries);
    int32_t (*retrieve_scan_results)(const XBT_ADAPTER_IFACE ifName,uint16_t indx, XBT_SCAN_RESULT *scanResult);
    int32_t (*set_device_discovery_filter)(const XBT_ADAPTER_IFACE ifName, XBT_SCAN_FILTER *filter);
#ifdef XBT_ENABLE_BLUEZ_GATT_API
    int32_t (*acquire_remote_fd)(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid, int32_t* acquired_fd, uint16_t* acquired_mtu);
    int32_t (*acquire_remote_write_fd)(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid, int32_t* acquired_fd, uint16_t* acquired_mtu);
    int32_t (*stop_notify_fd)(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid);
    int32_t (*start_notify)(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid);
#endif
}XBT_ADAPTER_OP;

typedef struct tag_xbt_remote_device_op
{
    int32_t (*get_properties)(XBT_ADAPTER_IFACE iface, char *remote, XBT_REMOTE_DEVICE_INFO *device_info);
    int32_t (*connect_remote_device)(XBT_ADAPTER_IFACE iface, char *remote_addr,uint32_t *req_id);
    int32_t (*disconnect_remote_device)(XBT_ADAPTER_IFACE iface, char *remote_addr,uint32_t *req_id);
    int32_t (*set_remote_device_property)(const XBT_ADAPTER_IFACE ifName, char *remote_address, XBT_REMOTE_DEV_PROPERTY property, XBT_PROPERTY_VAL val);
    int32_t (*get_media_transport_profile_remote_device)(const XBT_ADAPTER_IFACE iface, char *remote_addr,char *profile_uuid,char *profile_status);
#ifdef XBT_ENABLE_BATTERY_SERVICE
    int32_t (*read_BatteryPercentage)(XBT_ADAPTER_IFACE iface, char *remote,uint8_t *val);
#endif
}XBT_REMOTE_DEVICE_OP;

#ifdef XBT_ENABLE_SPP
typedef struct tag_xbt_spp_op
{
    int32_t (*start)(XBT_ADAPTER_IFACE iface);
    int32_t (*get_server_list)(XBT_ADAPTER_IFACE iface, XBT_SERIAL_HANDLE *hSerial, uint32_t *num_servers);
    int32_t (*create_server)(XBT_ADAPTER_IFACE iface, char *addr, XBT_SERIAL_HANDLE *hSerial);
    int32_t (*remove_server)(XBT_ADAPTER_IFACE iface, XBT_SERIAL_HANDLE hSerial);
    int32_t (*get_server_info)(XBT_ADAPTER_IFACE iface, XBT_SERIAL_HANDLE hSerial, XBT_SERIAL_PROXY_SERVER_INFO *info);
    int32_t (*stop)(XBT_ADAPTER_IFACE iface);

}XBT_SPP_OP;
#endif /*XBT_ENABLE_SPP*/

typedef struct tag_xbt_rcu_ota_op
{
    int32_t ( *init )( char* addr, char* name );
    int32_t ( *terminate )( void );
    int32_t ( *register_device )( char *addr, XBT_GATT_UUID *pst_acquire_uuid );
    int32_t ( *get_sw_version )( char* addr, uint32_t* pu32_sw_version, uint32_t* pu32_sw_id);
    int32_t ( *get_image_sw_version )( char* addr, char* pc_file_name ,uint32_t* pu32_sw_version, uint32_t* pu32_sw_id );
    int32_t ( *stop )( char *addr );
    int32_t ( *close_session )( char *addr );
    int32_t ( *get_device_sw_version_as_str )( char* pc_bt_addr, char* pc_ver_string );
}XBT_RCU_OTA_OP;

typedef struct tag_xbt_op
{
    XBT_BTSTACK_OP *stack;
    XBT_ADAPTER_OP *adapter;
    XBT_REMOTE_DEVICE_OP *remote_device;
#ifdef XBT_ENABLE_SPP
    XBT_SPP_OP *spp;
#endif /*XBT_ENABLE_SPP*/
}XBT_OP;

typedef enum tag_xbt_stack_state
{
    XBT_STACK_UNINITIALISED,
    XBT_STACK_INITIALISED,
    XBT_STACK_RUNNING,
    XBT_STACK_STOPPED,
    XBT_STACK_TERMINATED,
    XBT_STACK_FAILED

}XBT_STACK_STATE;

typedef enum tag_xbt_io
{
    XBT_IO_DEFAULT,
    XBT_IO_DISPLAY_ONLY,
    XBT_IO_DISPLAY_YES_NO,
    XBT_IO_KEYBOARD_ONLY,
    XBT_IO_NO_INPUT_NO_OUTPUT,
    XBT_IO_KEYBOARD_DISPLAY

}XBT_IO;

EXTERNC int32_t xbt_stack_init(const int priority, XBT_OP **op);
EXTERNC int32_t xbt_stack_get_capabilities(XBT_CAPABILITIES * const capabilities);
EXTERNC int32_t xbt_stack_term(void);

EXTERNC int32_t xbt_rcu_ota_stack_init( XBT_RCU_OTA_OP **ppst_rcu_ota_op );

#endif /*!_XBT_STACK_H_*/

