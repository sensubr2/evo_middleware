/**
 ******************************************************************
 *
 * @file xusb.h
 *
 * Copyright (c) NDS Limited 2009
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

#ifndef _XUSB_H_
#define _XUSB_H_

/*****************************************************************************\
  Include dependencies
\*****************************************************************************/
/* Posix headers */
#include <stdint.h>

/* CDI headers */
#include "common.h"

#ifdef __cplusplus
extern "C"
{
#endif

/*****************************************************************************\
  Definitions and types
\*****************************************************************************/
/* device flags definitions */
#define XUSB_DEVICE_FLAG_DRIVER_AVAILABLE (0x00000001)

/* device bus speed definitions */
#define XUSB_DEVICE_BUS_SPEED_LOW	(0x01) /* device operates at low speed data rate (1.5Mbit/s) */
#define XUSB_DEVICE_BUS_SPEED_FULL	(0x02) /* device operates at full speed data rate (12Mbit/s) */
#define XUSB_DEVICE_BUS_SPEED_HIGH	(0x03) /* device operates at high speed data rate (480Mbit/s) */

typedef struct
{
	uint16_t	vendorId;
	uint16_t	productId;
	uint8_t		class;
	uint8_t		subClass;
	uint8_t		protocol;
	char		serialNumber[256];
	DeviceName	device;
	uint32_t	flags; /* Zero or more of the XUSB_DEVICE_FLAG_* constants */
	uint32_t	features;
	uint8_t		busSpeed; /* one of the XUSB_DEVICE_BUS_SPEED_* constants */
} XUSBDeviceInfo;

/*****************************************************************************\
  Function declarations
\*****************************************************************************/
/* general functionality */
extern int32_t xusb_initialise(const int priority);
extern void xusb_terminate(void);

/* device discovery */
extern int32_t xusb_get_num_devices(uint32_t * const numDevices);
extern int32_t xusb_device_info_by_num(const uint32_t index, XUSBDeviceInfo * const usbDeviceInfo);
extern int32_t xusb_device_info_by_name(const DeviceName * const device, XUSBDeviceInfo * const usbDeviceInfo);
	
/* device management */
extern int32_t xusb_bind_driver(const DeviceName * const device);
extern int32_t xusb_unbind_driver(const DeviceName * const device);

#ifdef __cplusplus
};
#endif

#endif /* _XUSB_H_  */
