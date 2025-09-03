/*
Copyright ((c)) NDS Limited 2005-2020

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source CDI
Specification file in XML format.
*/
/*
CDI Issue 25
*/

/*
CDI header file for the switches device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_SWITCH_H__
#define __NDS_CDI_SWITCH_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>
#include <cdi_sys_types.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define SWITCH_CAP_V0    (0x00000001U)

/* Switch Event Definitions definitions. */
#define SWITCH_EVENT_POSITION_CHANGED    (0x00000001U)

/* SwitchCapsEx structure */
typedef struct SwitchCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} SwitchCapsEx;

/* SwitchCapsV0 structure */
typedef struct SwitchCapsV0_cdi
{
    uint32_t  features;
    uint8_t   numPositions;
} SwitchCapsV0;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == SWITCH_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define SWITCH_SUBSCRIBE_EVENTS             (int)CDI_IOW_I(CDI_USRINP_ID, (CDI_DEV_SWITCH_BASE+0U))

/* int ioctl(int fd,
             int request == SWITCH_GET_EVENTS,
             int *events);
*/
#define SWITCH_GET_EVENTS                   (int)CDI_IOR_I(CDI_USRINP_ID, (CDI_DEV_SWITCH_BASE+1U))

/* int ioctl(int fd,
             int request == SWITCH_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define SWITCH_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_USRINP_ID, (CDI_DEV_SWITCH_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == SWITCH_GET_CAPS_EX,
             SwitchCapsEx *caps);
*/
#define SWITCH_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_USRINP_ID, (CDI_DEV_SWITCH_BASE+3U), SwitchCapsEx)

/* int ioctl(int fd,
             int request == SWITCH_GET_POSITION,
             uint8_t *position);
*/
#define SWITCH_GET_POSITION                 (int)CDI_IOR_T(CDI_USRINP_ID, (CDI_DEV_SWITCH_BASE+4U), uint8_t)

#endif
/* End of File. */
