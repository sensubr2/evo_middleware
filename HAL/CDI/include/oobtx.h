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
CDI header file for the oob transmitter device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_OOBTX_H__
#define __NDS_CDI_OOBTX_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>

/* Definitions and types. */
/* OOB Transmitter Capability Versions definitions. */
#define OOB_TX_CAP_V0    (0x00000001U)

/* OobTxCapsEx structure */
typedef struct OobTxCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} OobTxCapsEx;

/* OobTxCapsV0 structure */
typedef struct OobTxCapsV0_cdi
{
    uint32_t  features;
    uint32_t  attachments;
    uint32_t  modulations;
    uint32_t  bitrates;
    uint8_t   inversions;
    uint8_t   powerMin;
    uint8_t   powerMax;
    uint32_t  frequencyMin;
    uint32_t  frequencyMax;
} OobTxCapsV0;

/* OobTxConfigure structure */
typedef struct OobTxConfigure_cdi
{
    uint32_t  frequency;
    uint32_t  bitrate;
    uint8_t   power;
    uint32_t  modulation;
    uint8_t   inversion;
    uint8_t   source;
    uint32_t  slot;
} OobTxConfigure;

/* OobTxStatus structure */
typedef struct OobTxStatus_cdi
{
    uint32_t  frequency;
    uint32_t  bitrate;
    uint32_t  modulation;
    uint8_t   inversion;
    uint8_t   power;
} OobTxStatus;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == OOB_TX_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define OOB_TX_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_OOB_ID, (CDI_DEV_OOB_TX_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == OOB_TX_GET_CAPS_EX,
             OobTxCapsEx *arg);
*/
#define OOB_TX_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_OOB_ID, (CDI_DEV_OOB_TX_BASE+1U), OobTxCapsEx)

/* int ioctl(int fd,
             int request == OOB_TX_CONFIGURE,
             OobTxConfigure *config);
*/
#define OOB_TX_CONFIGURE                    (int)CDI_IOW_T(CDI_OOB_ID, (CDI_DEV_OOB_TX_BASE+2U), OobTxConfigure)

/* int ioctl(int fd,
             int request == OOB_TX_CONTROL,
             int control);
*/
#define OOB_TX_CONTROL                      (int)CDI_IOW_I(CDI_OOB_ID, (CDI_DEV_OOB_TX_BASE+3U))

/* int ioctl(int fd,
             int request == OOB_TX_GET_STATUS,
             OobTxStatus *status);
*/
#define OOB_TX_GET_STATUS                   (int)CDI_IOR_T(CDI_OOB_ID, (CDI_DEV_OOB_TX_BASE+4U), OobTxStatus)

#endif
/* End of File. */
