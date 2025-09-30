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

#ifndef _XBT_HANDLER_H_
#define _XBT_HANDLER_H_

#ifdef __cplusplus
#define EXTERNC extern "C"
#else
#define EXTERNC 
#endif

typedef struct tag_xbth_scanned_device
{
    XBT_SCAN_RESULT device;
    struct tag_xbth_scanned_device *next;
    uint32_t pairReqId;
    uint32_t connectReqId;
    uint32_t removeReqId;
}XBTH_SCANNED_DEVICE;

typedef enum tag_xbth_scanned_device_property
{
    XBT_SCANNED_DEVICE_PROPERTY_PAIR,
    XBT_SCANNED_DEVICE_PROPERTY_CONNECT,
    XBT_SCANNED_DEVICE_PROPERTY_SET_PAIR_REQUEST_ID,
    XBT_SCANNED_DEVICE_PROPERTY_GET_PAIR_REQUEST_ID,
    XBT_SCANNED_DEVICE_PROPERTY_SET_CONNECT_REQUEST_ID,
    XBT_SCANNED_DEVICE_PROPERTY_GET_CONNECT_REQUEST_ID,
    XBT_SCANNED_DEVICE_PROPERTY_SET_REMOVE_REQUEST_ID,
    XBT_SCANNED_DEVICE_PROPERTY_GET_REMOVE_REQUEST_ID
}XBTH_SCANNED_DEVICE_PROPERTY;



int32_t xbth_init(void);
int32_t xbth_term(void);

int32_t xbth_free_scan_list(XBT_ADAPTER_IFACE iface);
uint8_t xbth_update_scanned_device_info(XBT_ADAPTER_IFACE iface, XBTH_SCANNED_DEVICE *device);
int32_t xbth_remove_scanned_device(XBT_ADAPTER_IFACE iface, char *remote_device);
int32_t xbth_get_num_scan_results(const XBT_ADAPTER_IFACE ifName,
                                        uint16_t * const numEntries);
int32_t xbth_retrieve_scan_results(const XBT_ADAPTER_IFACE ifName,
                                uint16_t indx,
                                XBT_SCAN_RESULT *scanResult);

int32_t xbth_create_event_queue(int * const fd);
int32_t xbth_destroy_event_queue(const int fd);
int32_t xbth_subscribe_events(const int fd, const uint32_t events);
int32_t xbth_get_event(XBT_EVENT *event);

EXTERNC int32_t xbth_send_event(XBT_EVENT *event);
EXTERNC void *xbth_malloc(size_t _size);
EXTERNC void xbth_free(void *addr);
EXTERNC uint8_t _xbth_send_new_device_event(const char* ifname, XBT_SCAN_RESULT *dev_to_update);
EXTERNC uint8_t _xbth_send_remove_device_event(const char* ifname, const char *dev_address, uint32_t req_id);
EXTERNC uint8_t _xbth_send_adapter_added_event(const char* ifname);
EXTERNC uint8_t _xbth_send_property_change_event(XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD *propertyPayload);
EXTERNC uint8_t _xbth_send_media_transport_property_change_event(XBT_EV_MEDIA_TRANSPORT_PROPERTY_STATUS_PAYLOAD *propertyPayload);
EXTERNC uint8_t _xbth_update_scan_device_property_status( char *dev_address, XBTH_SCANNED_DEVICE_PROPERTY property, uint8_t val,uint32_t *req_id);
EXTERNC uint8_t _xbth_populate_device_info(char *dev_address, XBT_REMOTE_DEVICE_INFO *dev_info);
EXTERNC uint8_t _xbth_update_device_gatt_status(XBT_EV_DEVICE_GATT_STATUS_PAYLOAD *gattUUIDPayload);

#endif /*!_XBT_HANDLER_H_*/

