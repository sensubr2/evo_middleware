/*****************************************************************************
    Copyright (c) Synamedia Limited 

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Synamedia Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Synamedia Limited.
  Use of this material without an express license from Synamedia Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*******************************************************************************/
#ifndef BTM_R_DEVICE_H
#define BTM_R_DEVICE_H

#include <stdint.h>

STATUS BTMRD_ProcessPairingRequest(XBT_EV_USER_REQUEST_PAYLOAD *req);
STATUS BTMRD_ProcessCancelRequest(XBT_EV_USER_REQUEST_PAYLOAD *req);
STATUS BTMRD_ProcessAuthorisationRequest(XBT_EV_USER_REQUEST_PAYLOAD *req);
STATUS BTMRD_ProcessPairingStatus(XBT_EV_PAIRING_STATUS_PAYLOAD *status);
STATUS BTMRD_ProcessConnectStatus(XBT_EV_CONNECTION_STATUS_PAYLOAD *status, XBT_REMOTE_DEVICE_INFO *device_info);
STATUS BTMRD_ProcessServiceResolved(XBT_REMOTE_DEVICE_INFO *device_info, UBYTE service_resolved);
STATUS BTMRD_SendPasskey(BTM_PL_SEND_PASS_KEY *passkey);
STATUS BTMRD_SendPincode(BTM_PL_SEND_PINCODE *pincode);
STATUS BTMRD_SendResponse(BTM_PL_SEND_RESPONSE *resp);
STATUS BTMRD_PairRemoteDevice(BTM_PL_PAIR_REMOTE_DEVICE *pair);
STATUS BTMRD_ProcessDeviceAppeared(XBT_EV_DEVICE_DISCOVERED_PAYLOAD *ps);
STATUS BTMRD_ProcessDeviceDisappeared(XBT_EV_DEVICE_DISAPPERED_PAYLOAD *ps);
STATUS BTMRD_ProcessScanningStatus(XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD *ps);
STATUS BTMRD_ProcessMediaTransportStatus(const char* address, BTM_DEVICE_MEDIA_TRANSPORT_STATUS status);
void BTMRDConvertAppearanceValue(uint16_t intVal,uint8_t numService,XBT_SERVICE_UUID *service,char*devName, char*strVal);
void BTMRDFilterHeadsetIcon(char *inStr, uint32_t devClass, char*outStr);
void BTMRD_RegisterEventhandler(NotificationEventhandler clbk);
STATUS BTMRD_ProcessRemoveAll(void);
STATUS BTMRD_GetDeviceMountPath(const char* address, char * path);
STATUS BTMRD_GetDeviceMountPathByName(const char* address,const char* dev_name, char * path);
STATUS BTMRDCheckHeadsetByClass(uint32_t class);
STATUS BTMRDVerifyRcuByName(const char* rcu_name);
STATUS BTMRD_ProcessDeviceBatteryStatus(XBT_REMOTE_DEVICE_INFO   *device_info, uint8_t btry_percnt);
STATUS BTMRD_ProcessDeviceGattStatus(XBT_REMOTE_DEVICE_INFO *device, XBT_GATT_UUID *gatt_uuid);
STATUS BTMRD_ProcessRcuOtaDownloadStatus(XBT_EVENT_RCU_OTA_PROGRESS_PAYLOAD *pst_ota_download_status);
STATUS BTMRD_ProcessRcuOta(BTM_PL_START_RCU_OTA* pst_start_rcu_ota_data);
STATUS BTMRD_ClearBluetoothStorage(const char *storage_path);

#define BTMRD_EV_OFFSET        (0x60000)

#define BTMRD_EV_PAIR          (BTMRD_EV_OFFSET + 0x001)

#define BTMRD_MAJOR_SERVICE_CLASS_BIT_MASK        0xFFE000
#define BTMRD_MAJOR_DEVICE_CLASS_BIT_MASK          0x1FFC

typedef enum tag_btmrd_major_service_class
{
        BTMRD_MAJOR_SERVICE_CLASS_LIMITED_DISCOVERABILITY        = 0x002000,
        BTMRD_MAJOR_SERVICE_CLASS_POSITIONING                    = 0x010000,
        BTMRD_MAJOR_SERVICE_CLASS_NETWORKING                     = 0x020000,
        BTMRD_MAJOR_SERVICE_CLASS_RENDER                         = 0x040000,
        BTMRD_MAJOR_SERVICE_CLASS_CAPTURE                        = 0x080000,
        BTMRD_MAJOR_SERVICE_CLASS_OBJECT_TRANSFER                = 0x100000,
        BTMRD_MAJOR_SERVICE_CLASS_AUDIO                          = 0x200000,
        BTMRD_MAJOR_SERVICE_CLASS_TELEPHONY                      = 0x400000,
        BTMRD_MAJOR_SERVICE_CLASS_INFORMATION                    = 0x800000
}BTMRD_MAJOR_SERVICE_CLASS;

typedef enum tag_btmrd_major_device_class
{
        BTMRD_MAJOR_DEVICE_CLASS_MISC              = 0x0000,
        BTMRD_MAJOR_DEVICE_CLASS_COMPUTER          = 0x0100,
        BTMRD_MAJOR_DEVICE_CLASS_PHONE             = 0x0200,
        BTMRD_MAJOR_DEVICE_CLASS_NETWORKING        = 0x0300,
        BTMRD_MAJOR_DEVICE_CLASS_AUDIO_VIDEO       = 0x0400,
        BTMRD_MAJOR_DEVICE_CLASS_PERIPHERAL        = 0x0500,
        BTMRD_MAJOR_DEVICE_CLASS_IMAGING           = 0x0600,
        BTMRD_MAJOR_DEVICE_CLASS_WEARABLE          = 0x0700,
        BTMRD_MAJOR_DEVICE_CLASS_TOY               = 0x0800
}BTMRD_MAJOR_DEVICE_CLASS;

typedef enum tag_btmrd_av_device_class
{
    BTMRD_AV_DEVICE_CLASS_UNCATEGORIZED           = 0x0400,
    BTMRD_AV_DEVICE_CLASS_WEARABLE_HEADSET        = 0x0404,
    BTMRD_AV_DEVICE_CLASS_HANDSFREE               = 0x0408,
    BTMRD_AV_DEVICE_CLASS_RESERVED              = 0x040C,
    BTMRD_AV_DEVICE_CLASS_MICROPHONE              = 0x0410,
    BTMRD_AV_DEVICE_CLASS_LOUDSPEAKER             = 0x0414,
    BTMRD_AV_DEVICE_CLASS_HEADPHONES              = 0x0418,
    BTMRD_AV_DEVICE_CLASS_PORTABLE_AUDIO          = 0x041C,
    BTMRD_AV_DEVICE_CLASS_CAR_AUDIO               = 0x0420,
    BTMRD_AV_DEVICE_CLASS_SET_TOP_BOX             = 0x0424,
    BTMRD_AV_DEVICE_CLASS_HIFI_AUDIO              = 0x0428,
    BTMRD_AV_DEVICE_CLASS_VCR                     = 0x042C,
    BTMRD_AV_DEVICE_CLASS_VIDEO_CAMERA            = 0x0430,
    BTMRD_AV_DEVICE_CLASS_CAMCORDER               = 0x0434,
    BTMRD_AV_DEVICE_CLASS_VIDEO_MONITOR           = 0x0438,
    BTMRD_AV_DEVICE_CLASS_VIDEO_DISPLAY_AND_LOUDSPEAKER = 0x043C,
    BTMRD_AV_DEVICE_CLASS_VIDEO_CONFERENCING      = 0x0440,
    BTMRD_AV_DEVICE_CLASS_VIDEO_GAMING_TOY        = 0x0448,
}BTMRD_AV_DEVICE_CLASS;

typedef struct tag_btmrd_pl_pair
{
    char iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    char addr[XBT_DEVICE_ADDRESS_LENGTH];

}BTMRD_PL_PAIR;

typedef struct tag_btmrd_appearance_str_map
{
    uint16_t intAprVal;
    char strAprVal[BTM_DEVICE_APPEARANCE_NAME_LENGTH];
}BTMRD_APPEARANCE_STR_MAP;

#endif /*!BTM_R_DEVICE_H*/
