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
CDI header file for the content management table control device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_CMTCONTROL_H__
#define __NDS_CDI_CMTCONTROL_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define CMTCONTROL_CAP_V0    (0x00000001U)

/* CMTControlCapsEx structure */
typedef struct CMTControlCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} CMTControlCapsEx;

/* Device Features definitions. */
#define CMTCONTROL_FEATURE_DUAL_PATH    (0x00000001U)

/* CMTControlCapsV0 structure */
typedef struct CMTControlCapsV0_cdi
{
    uint32_t  features;
    uint8_t   numConnections;
} CMTControlCapsV0;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == CMTCONTROL_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define CMTCONTROL_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_SECSCRAM_ID, (CDI_DEV_CMTCONTROL_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == CMTCONTROL_GET_CAPS_EX,
             CMTControlCapsEx *arg);
*/
#define CMTCONTROL_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_CMTCONTROL_BASE+1U), CMTControlCapsEx)

/* int ioctl(int fd,
             int request == CMTCONTROL_GET_CONNECTION_IDS,
             uint8_t *arg);
*/
#define CMTCONTROL_GET_CONNECTION_IDS           (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_CMTCONTROL_BASE+2U), uint8_t)

#endif
/* End of File. */
