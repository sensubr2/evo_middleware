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
CDI header file for the oob receiver device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_OOBRX_H__
#define __NDS_CDI_OOBRX_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>

/* Definitions and types. */
/* OOB Receiver Capability Versions definitions. */
#define OOB_RX_CAP_V0    (0x00000001U)

/* Event definitions. */
#define OOB_RX_EVENT_CARRIER_UNLOCKED    (0x00000001U)
#define OOB_RX_EVENT_CARRIER_LOCKED      (0x00000002U)
#define OOB_RX_EVENT_SYMBOL_UNLOCKED     (0x00000004U)
#define OOB_RX_EVENT_SYMBOL_LOCKED       (0x00000008U)

/* OobRxCapsEx structure */
typedef struct OobRxCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} OobRxCapsEx;

/* OobRxCapsV0 structure */
typedef struct OobRxCapsV0_cdi
{
    uint32_t  features;
    uint32_t  attachments;
    uint32_t  modulations;
    uint32_t  bitrates;
    uint8_t   inversions;
    uint32_t  frequencyMin;
    uint32_t  frequencyMax;
} OobRxCapsV0;

/* OobRxConfigure structure */
typedef struct OobRxConfigure_cdi
{
    uint32_t  frequency;
    uint32_t  bitrate;
    uint32_t  modulation;
    uint8_t   inversion;
    uint8_t   destination;
    uint32_t  slot;
} OobRxConfigure;

/* Lock Status definitions. */
#define OOB_RX_LOCK_STATUS_CARRIER_UNLOCKED    (0U)
#define OOB_RX_LOCK_STATUS_CARRIER_LOCKED      (1U)
#define OOB_RX_LOCK_STATUS_SYMBOL_LOCKED       (2U)

/* OobRxStatus structure */
typedef struct OobRxStatus_cdi
{
    uint8_t   lockStatus;
    uint32_t  frequency;
    uint32_t  bitrate;
    uint32_t  modulation;
    uint8_t   inversion;
} OobRxStatus;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == OOB_RX_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define OOB_RX_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_OOB_ID, (CDI_DEV_OOB_RX_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == OOB_RX_GET_CAPS_EX,
             OobRxCapsEx *arg);
*/
#define OOB_RX_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_OOB_ID, (CDI_DEV_OOB_RX_BASE+1U), OobRxCapsEx)

/* int ioctl(int fd,
             int request == OOB_RX_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define OOB_RX_SUBSCRIBE_EVENTS             (int)CDI_IOW_I(CDI_OOB_ID, (CDI_DEV_OOB_RX_BASE+2U))

/* int ioctl(int fd,
             int request == OOB_RX_GET_EVENTS,
             int *events);
*/
#define OOB_RX_GET_EVENTS                   (int)CDI_IOR_I(CDI_OOB_ID, (CDI_DEV_OOB_RX_BASE+3U))

/* int ioctl(int fd,
             int request == OOB_RX_CONFIGURE,
             OobRxConfigure *config);
*/
#define OOB_RX_CONFIGURE                    (int)CDI_IOW_T(CDI_OOB_ID, (CDI_DEV_OOB_RX_BASE+4U), OobRxConfigure)

/* int ioctl(int fd,
             int request == OOB_RX_GET_STATUS,
             OobRxStatus *status);
*/
#define OOB_RX_GET_STATUS                   (int)CDI_IOR_T(CDI_OOB_ID, (CDI_DEV_OOB_RX_BASE+5U), OobRxStatus)

#endif
/* End of File. */
