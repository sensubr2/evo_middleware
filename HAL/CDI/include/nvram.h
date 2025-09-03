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
CDI header file for the nvram device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_NVRAM_H__
#define __NDS_CDI_NVRAM_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define NVRAM_CAP_V0    (0x00000001U)

/* NVRAMCapsEx structure */
typedef struct NVRAMCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} NVRAMCapsEx;

/* NVRAMCapsV0 structure */
typedef struct NVRAMCapsV0_cdi
{
    uint32_t  features;
    uint16_t  firstPageOffset;
    uint16_t  pageSize;
} NVRAMCapsV0;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == NVRAM_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define NVRAM_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_MEMORY_ID, (+0U), uint32_t)

/* int ioctl(int fd,
             int request == NVRAM_GET_CAPS_EX);
*/
#define NVRAM_GET_CAPS_EX                  (int)CDI_IO(CDI_MEMORY_ID, (+1U))

#endif
/* End of File. */
