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
CDI header file for the m2mchannel device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_M2MCHANNEL_H__
#define __NDS_CDI_M2MCHANNEL_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* M2M Operation Definitions definitions. */
#define M2MCHANNEL_OPERATION_DESCRAMBLE    (0x01U)
#define M2MCHANNEL_OPERATION_SCRAMBLE      (0x02U)
#define M2MCHANNEL_OPERATION_ANY           (0x04U)

/* Tag Definitions definitions. */
#define M2MCHANNEL_DESC_TAG_ALGORITHM              (0x01U)
#define M2MCHANNEL_DESC_TAG_OPERATION              (0x02U)
#define M2MCHANNEL_DESC_TAG_SOFTWARE_KEY           (0x03U)
#define M2MCHANNEL_DESC_TAG_KEYLADDER              (0x04U)
#define M2MCHANNEL_DESC_TAG_LEVEL_DATA             (0x82U)
#define M2MCHANNEL_DESC_TAG_ETSI_VENDOR_ID         (0x83U)
#define M2MCHANNEL_DESC_TAG_CUSTOMER_RESERVED_1    (0x84U)
#define M2MCHANNEL_DESC_TAG_CUSTOMER_RESERVED_2    (0x85U)
#define M2MCHANNEL_DESC_TAG_CUSTOMER_RESERVED_3    (0x86U)
#define M2MCHANNEL_DESC_TAG_CUSTOMER_RESERVED_4    (0x87U)
#define M2MCHANNEL_DESC_TAG_CUSTOMER_RESERVED_5    (0x88U)
#define M2MCHANNEL_DESC_TAG_CUSTOMER_RESERVED_6    (0x89U)
#define M2MCHANNEL_DESC_TAG_CUSTOMER_RESERVED_7    (0x8AU)
#define M2MCHANNEL_DESC_TAG_CUSTOMER_RESERVED_8    (0x8BU)
#define M2MCHANNEL_DESC_TAG_SUPP_RESERVED_1        (0x8CU)
#define M2MCHANNEL_DESC_TAG_SUPP_RESERVED_2        (0x8DU)
#define M2MCHANNEL_DESC_TAG_SUPP_RESERVED_3        (0x8EU)
#define M2MCHANNEL_DESC_TAG_SUPP_RESERVED_4        (0x8FU)
#define M2MCHANNEL_DESC_TAG_SUPP_RESERVED_5        (0x90U)
#define M2MCHANNEL_DESC_TAG_SUPP_RESERVED_6        (0x91U)
#define M2MCHANNEL_DESC_TAG_SUPP_RESERVED_7        (0x92U)
#define M2MCHANNEL_DESC_TAG_SUPP_RESERVED_8        (0x93U)


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == M2MCHANNEL_CONFIGURE,
             uint8_t *group);
*/
#define M2MCHANNEL_CONFIGURE                   (int)CDI_IOW_T(CDI_SECSCRAM_ID, (CDI_DEV_M2MCHANNEL_BASE+0U), uint8_t)

/* int ioctl(int fd,
             int request == M2MCHANNEL_GET_DEVICE_INSTANCE,
             DeviceInstance *instance);
*/
#define M2MCHANNEL_GET_DEVICE_INSTANCE         (int)CDI_IOR_T(CDI_SECSCRAM_ID, (CDI_DEV_M2MCHANNEL_BASE+1U), DeviceInstance)

/* int ioctl(int fd,
             int request == M2MCHANNEL_ALGORITHM_CONFIGURE,
             DescriptorList *config);
*/
#define M2MCHANNEL_ALGORITHM_CONFIGURE         (int)CDI_IOW_T(CDI_SECSCRAM_ID, (CDI_DEV_M2MCHANNEL_BASE+2U), DescriptorList)

/* int ioctl(int fd,
             int request == M2MCHANNEL_WRITE_SOFTWARE_KEY,
             DescriptorList *keyInfo);
*/
#define M2MCHANNEL_WRITE_SOFTWARE_KEY          (int)CDI_IOW_T(CDI_SECSCRAM_ID, (CDI_DEV_M2MCHANNEL_BASE+3U), DescriptorList)

#endif
/* End of File. */
