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
CDI header file for the master clock device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_MASTERCLOCK_H__
#define __NDS_CDI_MASTERCLOCK_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define MASTER_CLOCK_CAP_V0    (0x00000001U)

/* MasterClockCapsEx structure */
typedef struct MasterClockCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} MasterClockCapsEx;

/* MasterClockCapsV0 structure */
typedef struct MasterClockCapsV0_cdi
{
    uint32_t  features;
    uint32_t  numClockSyncConnections;
} MasterClockCapsV0;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == MASTER_CLOCK_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define MASTER_CLOCK_GET_CAPS_EX_VERSIONS           (int)CDI_IOR_T(CDI_CLOCK_ID, (CDI_DEV_MASTERCLK_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == MASTER_CLOCK_GET_CAPS_EX,
             MasterClockCapsEx *arg);
*/
#define MASTER_CLOCK_GET_CAPS_EX                    (int)CDI_IORW_T(CDI_CLOCK_ID, (CDI_DEV_MASTERCLK_BASE+1U), MasterClockCapsEx)

/* int ioctl(int fd,
             int request == MASTER_CLOCK_GET_CLOCK_SYNC_DEVICES,
             DeviceName *clockSyncDevices);
*/
#define MASTER_CLOCK_GET_CLOCK_SYNC_DEVICES         (int)CDI_IOR_T(CDI_CLOCK_ID, (CDI_DEV_MASTERCLK_BASE+2U), DeviceName)

/* int ioctl(int fd,
             int request == MASTER_CLOCK_SELECT_CLOCK,
             DeviceName *clockSyncDevice);
*/
#define MASTER_CLOCK_SELECT_CLOCK                   (int)CDI_IOW_T(CDI_CLOCK_ID, (CDI_DEV_MASTERCLK_BASE+3U), DeviceName)

#endif
/* End of File. */
