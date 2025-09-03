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
CDI header file for the cryptodma device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_CRYPTODMA_H__
#define __NDS_CDI_CRYPTODMA_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* Events definitions. */
#define CRYPTODMA_EVENT_TRANSFER_COMPLETED    (0x00000001U)

/* Capabilities Versions definitions. */
#define CRYPTODMA_CAP_V0    (0x00000001U)

/* Array Length definitions. */
#define CRYPTODMA_ARRAY_BYTES_IV    (16U)

/*  definitions. */
#define CRYPTODMA_OPERATION_SCRAMBLING      (0x01U)
#define CRYPTODMA_OPERATION_DESCRAMBLING    (0x02U)

/* Device Type definitions. */
#define CRYPTODMA_DEVICE_TYPE_DEVICEINSTANCE    (0x00000001U)

/* Memory Type definitions. */
#define CRYPTODMA_MEMORY_CONTIGUOUS       (0x01U)
#define CRYPTODMA_MEMORY_NONCONTIGUOUS    (0x02U)

/* Descriptor Tags definitions. */
#define CRYPTODMA_DESC_TAG_IV1           (0x01U)
#define CRYPTODMA_DESC_TAG_IV2           (0x02U)
#define CRYPTODMA_DESC_TAG_OPERATION     (0x03U)
#define CRYPTODMA_DESC_TAG_MEMORY_SRC    (0x04U)
#define CRYPTODMA_DESC_TAG_MEMORY_DST    (0x05U)

/* CryptoDMA Device Features definitions. */
#define CRYPTODMA_FEATURE_INPLACE_OPERATIONS    (0x00000001U)

/* CryptoDMACapsEx structure */
typedef struct CryptoDMACapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} CryptoDMACapsEx;

/* CryptoDMACapsV0 structure */
typedef struct CryptoDMACapsV0_cdi
{
    uint32_t  features;
    uint32_t  cryptoDeviceTypes;
    uint8_t   memoryCaps;
    uint16_t  numBlocksPerTransferMax;
    uint32_t  blockSizeMax;
    uint32_t  blockSizeMin;
    uint32_t  blockSizeStep;
    uint32_t  blockAddressAlignment;
    uint16_t  numTransfersMax;
} CryptoDMACapsV0;

/* CryptoDMABlock structure */
typedef struct CryptoDMABlock_cdi
{
    void      *srcAddress;
    void      *destAddress;
    uint32_t  size;
} CryptoDMABlock;

/* CryptoDMABlockList structure */
typedef struct CryptoDMABlockList_cdi
{
    uint32_t        uniqueId;
    DescriptorList  cryptoDMADesc;
    uint32_t        cryptoDeviceType;
    uint32_t        cryptoDevice;
    uint16_t        numBlocks;
    CryptoDMABlock  *blocks;
} CryptoDMABlockList;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == CRYPTODMA_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define CRYPTODMA_SUBSCRIBE_EVENTS             (int)CDI_IOW_I(CDI_SECSCRAM_ID, (CDI_DEV_CRYPTODMA_BASE+0U))

/* int ioctl(int fd,
             int request == CRYPTODMA_GET_EVENTS,
             int *events);
*/
#define CRYPTODMA_GET_EVENTS                   (int)CDI_IOR_I(CDI_SECSCRAM_ID, (CDI_DEV_CRYPTODMA_BASE+1U))

/* int ioctl(int fd,
             int request == CRYPTODMA_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define CRYPTODMA_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_SECSCRAM_ID, (CDI_DEV_CRYPTODMA_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == CRYPTODMA_GET_CAPS_EX,
             CryptoDMACapsEx *arg);
*/
#define CRYPTODMA_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_CRYPTODMA_BASE+3U), CryptoDMACapsEx)

/* int ioctl(int fd,
             int request == CRYPTODMA_GET_STATUS,
             uint32_t *uniqueId);
*/
#define CRYPTODMA_GET_STATUS                   (int)CDI_IOR_T(CDI_SECSCRAM_ID, (CDI_DEV_CRYPTODMA_BASE+4U), uint32_t)

/* int ioctl(int fd,
             int request == CRYPTODMA_TRANSFER,
             CryptoDMABlockList *list);
*/
#define CRYPTODMA_TRANSFER                     (int)CDI_IOW_T(CDI_SECSCRAM_ID, (CDI_DEV_CRYPTODMA_BASE+5U), CryptoDMABlockList)

/* int ioctl(int fd,
             int request == CRYPTODMA_ABORT);
*/
#define CRYPTODMA_ABORT                        (int)CDI_IO(CDI_SECSCRAM_ID, (CDI_DEV_CRYPTODMA_BASE+6U))

#endif
/* End of File. */
