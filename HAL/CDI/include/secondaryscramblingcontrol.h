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
CDI header file for the control device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_SECONDARYSCRAMBLINGCONTROL_H__
#define __NDS_CDI_SECONDARYSCRAMBLINGCONTROL_H__

/* THIS DEVICE HAS BEEN OBSOLETED, as of CDI [version 2] Issue 17.

 All definitions within this file are obsolete.
*/

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Hardware Type definitions. */
#define SECONDARY_SCRAMBLING_HW_TYPE_ON_THE_FLY       (1U)
#define SECONDARY_SCRAMBLING_HW_TYPE_RASP             (2U)
#define SECONDARY_SCRAMBLING_HW_TYPE_AV_MEM_TO_MEM    (3U)
#define SECONDARY_SCRAMBLING_HW_TYPE_AV_ON_THE_FLY    (4U)

/* Secondary Scrambling Capability definitions. */
#define SECONDARY_SCRAMBLING_CAP_REQUIRE_BASE_KEY    (0x00000001U)

/* SecondaryScramblingControlCaps structure */
typedef struct SecondaryScramblingControlCaps_cdi
{
    uint8_t   hwType;
    uint32_t  functionalityMask;
    uint8_t   baseKeySize;
} SecondaryScramblingControlCaps;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == SECONDARY_SCRAMBLING_CONTROL_GET_CAPS,
             SecondaryScramblingControlCaps *caps);
*/
#define SECONDARY_SCRAMBLING_CONTROL_GET_CAPS             (int)CDI_IOR_T(CDI_SECSCRAM_ID, (CDI_DEV_SSCTRL_BASE+0U), SecondaryScramblingControlCaps)

/* int ioctl(int fd,
             int request == SECONDARY_SCRAMBLING_CONTROL_SET_BASE_KEY,
             uint8_t *baseKey);
*/
#define SECONDARY_SCRAMBLING_CONTROL_SET_BASE_KEY         (int)CDI_IOW_T(CDI_SECSCRAM_ID, (CDI_DEV_SSCTRL_BASE+1U), uint8_t)

#endif
/* End of File. */
