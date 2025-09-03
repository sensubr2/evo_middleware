/*
Copyright ((c)) NDS Limited 2005-2017

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 12
*/

/*
FOS header file for the usb helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XUSB_H__
#define __NDS_OSI_XUSB_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <common.h>

/* Definitions and types. */
int32_t xusb_initialise(const int priority);

void xusb_terminate(void);

/* Device Flag definitions. */
#define XUSB_DEVICE_FLAG_DRIVER_AVAILABLE    (0x00000001U)
#define XUSB_DEVICE_FLAG_SWITCHABLE          (0x00000002U)

/* Device Bus Speed definitions. */
#define XUSB_DEVICE_BUS_SPEED_LOW      (0x01U)
#define XUSB_DEVICE_BUS_SPEED_FULL     (0x02U)
#define XUSB_DEVICE_BUS_SPEED_HIGH     (0x03U)
#define XUSB_DEVICE_BUS_SPEED_SUPER    (0x04U)

/* XUSBDeviceInfo structure */
typedef struct XUSBDeviceInfo_cdi
{
    uint16_t    vendorId;
    uint16_t    productId;
    uint8_t     class;
    uint8_t     subClass;
    uint8_t     protocol;
    char        serialNumber[256];
    DeviceName  device;
    uint32_t    flags;
    uint32_t    features;
    uint8_t     busSpeed;
} XUSBDeviceInfo;

/* Device Status Flag definitions. */
#define XUSB_DEVICE_STATUS_ACTIVE                    (0x00000001U)
#define XUSB_DEVICE_STATUS_NO_DEVICE_CONNECTED       (0x00000002U)
#define XUSB_DEVICE_STATUS_SELF_POWERED              (0x00000004U)
#define XUSB_DEVICE_STATUS_ERROR_PORT_OVERCURRENT    (0x00000008U)

/* Device Language ID definitions. */
#define XUSB_DEFAULT_LANGUAGE    (0x0000U)

/* XUSBUnicodeString structure */
typedef struct XUSBUnicodeString_cdi
{
    uint8_t  buf[256];
    uint8_t  bufStrLen;
} XUSBUnicodeString;

/* XUSBExtraDeviceInfo structure */
typedef struct XUSBExtraDeviceInfo_cdi
{
    uint32_t           parentId;
    uint8_t            deviceLevel;
    uint32_t           deviceStatus;
    uint8_t            portNumber;
    uint16_t           languageID;
    XUSBUnicodeString  uSerialNumber;
    XUSBUnicodeString  uManufacturer;
    XUSBUnicodeString  uProduct;
} XUSBExtraDeviceInfo;

int32_t xusb_get_num_devices(uint32_t * const numDevices);

int32_t xusb_device_info_by_num(const uint32_t index,
                                XUSBDeviceInfo * const usbDeviceInfo);

int32_t xusb_device_info_by_name(const DeviceName * const device,
                                 XUSBDeviceInfo * const usbDeviceInfo);

int32_t xusb_query_device(const DeviceName * const systemDevice,
                          XUSBDeviceInfo * const usbDeviceInfo);

int32_t xusb_get_device_language_ids(const DeviceName * const device,
                                     uint16_t * const languageIDs,
                                     uint8_t numlanguageIDs,
                                     uint8_t * const numLanguageIDsAvailable);

int32_t xusb_extra_device_info_by_num(const uint32_t index,
                                      const uint16_t languageID,
                                      XUSBExtraDeviceInfo * const extraUSBDeviceInfo);

int32_t xusb_extra_device_info_by_name(const DeviceName * const device,
                                       const uint16_t languageID,
                                       XUSBExtraDeviceInfo * const extraUSBDeviceInfo);

int32_t xusb_bind_driver(const DeviceName * const device);

int32_t xusb_unbind_driver(const DeviceName * const device);

int32_t xusb_switch_mode(const DeviceName * const device);

/* Switch Type Target Definition definitions. */
#define XUSB_MODE_SWITCH_TYPE_TARGET_ID    (0x00U)

/* XUSBModeSwitchData structure */
typedef struct XUSBModeSwitchData_cdi
{
    uint8_t   switchType;
    union
    {
        struct
        {
            uint16_t  targetVendorId;
            uint16_t  targetProductId;
        } targetId;
        struct
        {
            uint8_t  devClass;
        } targetClass;
    } u;
    uint32_t  specialFlag;
    uint8_t   * messageContent;
} XUSBModeSwitchData;

int32_t xusb_switch_mode_ex(const DeviceName * const device,
                            const XUSBModeSwitchData * switchData);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XUSB_H__ */
/* End of File. */
