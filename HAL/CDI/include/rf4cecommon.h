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
CDI header file for the rf4ce device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_RF4CECOMMON_H__
#define __NDS_CDI_RF4CECOMMON_H__

#include <cdi_stdint.h>
#include <common.h>

/* Definitions and types. */
/* RF4CE Profile Identifiers definitions. */
#define RF4CE_PROFILE_ZRC           (0x0001U)
#define RF4CE_PROFILE_HID           (0x0002U)
#define RF4CE_PROFILE_GENERIC_RW    (0xFF00U)
#define RF4CE_PROFILE_MSO           (0x00C0U)

typedef uint8_t RF4CEIEEEAddress[8];

#endif
/* End of File. */
