/*
Copyright ((c)) NDS Limited 2005-2023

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
FOS Helper Issue 8
*/

/*
FOS header file for the hot-plug device management helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XHOTPLUG_H__
#define __NDS_OSI_XHOTPLUG_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <common.h>

/* Definitions and types. */
/* API Event definitions. */
#define XHOTPLUG_EVENT_DEVICE_PLUGGED      (0x00000001U)
#define XHOTPLUG_EVENT_DEVICE_UNPLUGGED    (0x00000002U)

/* API Device Type definitions. */
#define XHOTPLUG_DEVICE_TYPE_USB          (0x00000001U)
#define XHOTPLUG_DEVICE_TYPE_STORAGE      (0x00000002U)
#define XHOTPLUG_DEVICE_TYPE_NETWORK      (0x00000004U)
#define XHOTPLUG_DEVICE_TYPE_TUNER        (0x00000008U)
#define XHOTPLUG_DEVICE_TYPE_SERIAL       (0x00000010U)
#define XHOTPLUG_DEVICE_TYPE_HID          (0x00000020U)
#define XHOTPLUG_DEVICE_TYPE_BLUETOOTH    (0x00000040U)
#define XHOTPLUG_DEVICE_TYPE_AUDIO        (0x00000080U)
#define XHOTPLUG_DEVICE_TYPE_CAM          (0x00000100U)

int32_t xhotplug_initialise(const int priority);

void xhotplug_terminate(void);

int xhotplug_open_event_queue(void);

void xhotplug_close_event_queue(const int fd);

int32_t xhotplug_subscribe_events(const int fd,
                                  const uint32_t eventMask);

/* XHotplugEvent structure */
typedef struct XHotplugEvent_cdi
{
    uint32_t    event;
    uint32_t    device_type;
    DeviceName  device;
} XHotplugEvent;

int32_t xhotplug_get_event(const int fd,
                           XHotplugEvent * const event);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XHOTPLUG_H__ */
/* End of File. */
