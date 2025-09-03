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
CDI header file for the content management channel device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_CMCHANNEL_H__
#define __NDS_CDI_CMCHANNEL_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* Array Size Definitions definitions. */
#define CMCHANNEL_ARRAY_BYTES_KEY    (16U)
#define CMCHANNEL_ARRAY_BYTES_IV     (16U)

/* IV Signalling Definitions definitions. */
#define CMCHANNEL_IV_SIGNALLING_NONE            (0x01U)
#define CMCHANNEL_IV_SIGNALLING_AT_CONFIG       (0x02U)
#define CMCHANNEL_IV_SIGNALLING_AT_WRITE_KEY    (0x03U)

/* Tag Definitions definitions. */
#define CMCHANNEL_DESC_TAG_IV1                    (0x01U)
#define CMCHANNEL_DESC_TAG_IV2                    (0x02U)
#define CMCHANNEL_DESC_TAG_ALGORITHM              (0x03U)
#define CMCHANNEL_DESC_TAG_IV_SIGNALLING          (0x04U)
#define CMCHANNEL_DESC_TAG_KEY                    (0x80U)
#define CMCHANNEL_DESC_TAG_KEYLADDER              (0x81U)
#define CMCHANNEL_DESC_TAG_LEVEL_DATA             (0x82U)
#define CMCHANNEL_DESC_TAG_ETSI_VENDOR_ID         (0x83U)
#define CMCHANNEL_DESC_TAG_CUSTOMER_RESERVED_1    (0x84U)
#define CMCHANNEL_DESC_TAG_CUSTOMER_RESERVED_2    (0x85U)
#define CMCHANNEL_DESC_TAG_CUSTOMER_RESERVED_3    (0x86U)
#define CMCHANNEL_DESC_TAG_CUSTOMER_RESERVED_4    (0x87U)
#define CMCHANNEL_DESC_TAG_CUSTOMER_RESERVED_5    (0x88U)
#define CMCHANNEL_DESC_TAG_CUSTOMER_RESERVED_6    (0x89U)
#define CMCHANNEL_DESC_TAG_CUSTOMER_RESERVED_7    (0x8AU)
#define CMCHANNEL_DESC_TAG_CUSTOMER_RESERVED_8    (0x8BU)
#define CMCHANNEL_DESC_TAG_SUPP_RESERVED_1        (0x8CU)
#define CMCHANNEL_DESC_TAG_SUPP_RESERVED_2        (0x8DU)
#define CMCHANNEL_DESC_TAG_SUPP_RESERVED_3        (0x8EU)
#define CMCHANNEL_DESC_TAG_SUPP_RESERVED_4        (0x8FU)
#define CMCHANNEL_DESC_TAG_SUPP_RESERVED_5        (0x90U)
#define CMCHANNEL_DESC_TAG_SUPP_RESERVED_6        (0x91U)
#define CMCHANNEL_DESC_TAG_SUPP_RESERVED_7        (0x92U)
#define CMCHANNEL_DESC_TAG_SUPP_RESERVED_8        (0x93U)

/* CmChannelConfiguration structure */
typedef struct CmChannelConfiguration_cdi
{
    uint8_t         groupId;
    DescriptorList  localDescramDesc;
    DescriptorList  esaDescramDesc;
    DescriptorList  localScramDesc;
} CmChannelConfiguration;

/* CmChannelKeyInfo structure */
typedef struct CmChannelKeyInfo_cdi
{
    uint8_t         parityControlEntries;
    uint8_t         *parityIn;
    uint8_t         *parityOut;
    DescriptorList  localDescramDesc;
    DescriptorList  esaDescramDesc;
    DescriptorList  localScramDesc;
} CmChannelKeyInfo;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == CMCHANNEL_CONFIGURE,
             CmChannelConfiguration *conf);
*/
#define CMCHANNEL_CONFIGURE                            (int)CDI_IOW_T(CDI_SECSCRAM_ID, (CDI_DEV_CMCHANNEL_BASE+0U), CmChannelConfiguration)

/* int ioctl(int fd,
             int request == CMCHANNEL_GET_DEVICE_INSTANCE,
             DeviceInstance *instance);
*/
#define CMCHANNEL_GET_DEVICE_INSTANCE                  (int)CDI_IOR_T(CDI_SECSCRAM_ID, (CDI_DEV_CMCHANNEL_BASE+1U), DeviceInstance)

/* int ioctl(int fd,
             int request == CMCHANNEL_INVALIDATE_KEYS);
*/
#define CMCHANNEL_INVALIDATE_KEYS                      (int)CDI_IO(CDI_SECSCRAM_ID, (CDI_DEV_CMCHANNEL_BASE+2U))

/* int ioctl(int fd,
             int request == CMCHANNEL_WRITE_SOFTWARE_TRANSPORT_KEY,
             CmChannelKeyInfo *keyInfo);
*/
#define CMCHANNEL_WRITE_SOFTWARE_TRANSPORT_KEY         (int)CDI_IOW_T(CDI_SECSCRAM_ID, (CDI_DEV_CMCHANNEL_BASE+3U), CmChannelKeyInfo)

/* int ioctl(int fd,
             int request == CMCHANNEL_SET_SWITCHES,
             uint32_t *switches);
*/
#define CMCHANNEL_SET_SWITCHES                         (int)CDI_IOW_T(CDI_SECSCRAM_ID, (CDI_DEV_CMCHANNEL_BASE+4U), uint32_t)

#endif
/* End of File. */
