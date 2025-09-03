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
CDI header file for the rf4ce generic read/write device device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_RF4CEGENERICRW_H__
#define __NDS_CDI_RF4CEGENERICRW_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <rf4cecommon.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define RF4CE_GENERIC_RW_CAP_V0    (0x00000001U)

/* Maximum data length definitions. */
#define RF4CE_GENERIC_RW_PAYLOAD_LENGTH_MAX    (64U)

/* RF4CEGenericRWData structure */
typedef struct RF4CEGenericRWData_cdi
{
    RF4CEIEEEAddress  address;
    uint32_t          length;
    uint8_t           payload[RF4CE_GENERIC_RW_PAYLOAD_LENGTH_MAX];
} RF4CEGenericRWData;

/* Extended Maximum Data Length definitions. */
#define RF4CE_GENERIC_RW_PAYLOAD_LENGTH_MAX_EX    (256U)

/* RF4CEGenericRWDataEx structure */
typedef struct RF4CEGenericRWDataEx_cdi
{
    RF4CEIEEEAddress  address;
    uint32_t          length;
    uint8_t           payload[RF4CE_GENERIC_RW_PAYLOAD_LENGTH_MAX_EX];
} RF4CEGenericRWDataEx;

/* RF4CEGenericRWCapsEx structure */
typedef struct RF4CEGenericRWCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} RF4CEGenericRWCapsEx;

/* RF4CE Generic RW Device Capability Flag definitions. */
#define RF4CE_GENERIC_RW_FEATURE_EXTENDED_DATA_TRANSFER    (0x00000001U)

/* RF4CEGenericRWCapsV0 structure */
typedef struct RF4CEGenericRWCapsV0_cdi
{
    uint32_t  features;
} RF4CEGenericRWCapsV0;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == RF4CE_GENERIC_RW_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define RF4CE_GENERIC_RW_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_GENERIC_RW_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == RF4CE_GENERIC_RW_GET_CAPS_EX,
             RF4CEGenericRWCapsEx *arg);
*/
#define RF4CE_GENERIC_RW_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_GENERIC_RW_BASE+1U), RF4CEGenericRWCapsEx)

#endif
/* End of File. */
