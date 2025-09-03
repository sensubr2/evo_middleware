/*
	@file xhotplug.h

    Copyright (c) NDS Limited 2009

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef _XHOTPLUG_H_
#define _XHOTPLUG_H_

#ifdef __cplusplus
extern "C"
{
#endif

/*****************************************************************************\
  Include dependencies
\*****************************************************************************/
/* Posix headers */
#include <stdint.h>

/* CDI headers */
#include "common.h"

/*****************************************************************************\
  Definitions and types
\*****************************************************************************/
/* hotplug event data */
typedef struct{
	uint32_t       event; /* One of the XHOTPLUG_EVENT_* constants */
	uint32_t       device_type; /* One of the XHOTPLUG_DEVICE_TYPE_* constants */
	DeviceName     device; /* The name of the device that caused the event */
} XHotplugEvent;

/* event types */
#define XHOTPLUG_EVENT_DEVICE_PLUGGED	(0x00000001)
#define XHOTPLUG_EVENT_DEVICE_UNPLUGGED	(0x00000002)

/* device types */
#define XHOTPLUG_DEVICE_TYPE_USB     (0x00000001)
#define XHOTPLUG_DEVICE_TYPE_STORAGE (0x00000002)
#define XHOTPLUG_DEVICE_TYPE_NETWORK (0x00000004)

/*****************************************************************************\
  Function declarations
\*****************************************************************************/
/* General functionality */
extern int32_t xhotplug_initialise(const int priority);
extern void xhotplug_terminate(void);

/* Event handling functionality */
extern int xhotplug_open_event_queue(void);
extern void xhotplug_close_event_queue(const int fd);
extern int32_t xhotplug_subscribe_events(const int fd, const uint32_t eventMask);
extern int32_t xhotplug_get_event(const int fd, XHotplugEvent * const event);

#ifdef __cplusplus
};
#endif

#endif /* _XHOTPLUG_H_  */
