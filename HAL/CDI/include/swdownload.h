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
CDI header file for the software download device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_SWDOWNLOAD_H__
#define __NDS_CDI_SWDOWNLOAD_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <cdi_sys_types.h>
#include <common_ioctl.h>

/* Definitions and types. */
/* Partition Names definitions. */
#define SWDOWNLOAD_PARTITION_ACTIVE      (0x1U)
#define SWDOWNLOAD_PARTITION_INACTIVE    (0x2U)

/* Capabilities Versions definitions. */
#define SWDOWNLOAD_CAP_V0    (0x00000001U)

/* SWDownloadChunkDescriptor structure */
typedef struct SWDownloadChunkDescriptor_cdi
{
    uint8_t  *data;
    size_t   length;
    off_t    offset;
} SWDownloadChunkDescriptor;

/* SWDownloadCapsEx structure */
typedef struct SWDownloadCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} SWDownloadCapsEx;

/* Download Image Type and Active Partition Write Capability definitions. */
#define SWDOWNLOAD_FEATURE_IMAGE_TYPE_MAIN    (0x00010000U)
#define SWDOWNLOAD_FEATURE_IMAGE_TYPE_BL2     (0x00020000U)
#define SWDOWNLOAD_FEATURE_WRITE_ACTIVE       (0x00000001U)
#define SWDOWNLOAD_FEATURE_ALIGN_ACTIVE       (0x00000002U)

/* SWDownloadCapsV0 structure */
typedef struct SWDownloadCapsV0_cdi
{
    uint32_t  features;
    size_t    partitionSize;
    size_t    blockSize;
} SWDownloadCapsV0;

/* SWDownloadRead structure */
typedef struct SWDownloadRead_cdi
{
    uint8_t                    partition;
    SWDownloadChunkDescriptor  chunk;
} SWDownloadRead;

/* SWDownloadRegion structure */
typedef struct SWDownloadRegion_cdi
{
    size_t  length;
    off_t   offset;
} SWDownloadRegion;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == SWDOWNLOAD_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define SWDOWNLOAD_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_SWDLD_ID, (CDI_DEV_SWDLD_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == SWDOWNLOAD_GET_CAPS_EX,
             SWDownloadCapsEx *caps);
*/
#define SWDOWNLOAD_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_SWDLD_ID, (CDI_DEV_SWDLD_BASE+1U), SWDownloadCapsEx)

/* int ioctl(int fd,
             int request == SWDOWNLOAD_READ_DATA,
             SWDownloadRead *arg);
*/
#define SWDOWNLOAD_READ_DATA                    (int)CDI_IORW_T(CDI_SWDLD_ID, (CDI_DEV_SWDLD_BASE+2U), SWDownloadRead)

/* int ioctl(int fd,
             int request == SWDOWNLOAD_WRITE_DATA,
             SWDownloadChunkDescriptor *chunk);
*/
#define SWDOWNLOAD_WRITE_DATA                   (int)CDI_IOW_T(CDI_SWDLD_ID, (CDI_DEV_SWDLD_BASE+3U), SWDownloadChunkDescriptor)

/* int ioctl(int fd,
             int request == SWDOWNLOAD_FREE_INACTIVE);
*/
#define SWDOWNLOAD_FREE_INACTIVE                (int)CDI_IO(CDI_SWDLD_ID, (CDI_DEV_SWDLD_BASE+4U))

/* int ioctl(int fd,
             int request == SWDOWNLOAD_UNLOCK_ACTIVE,
             SWDownloadRegion *region);
*/
#define SWDOWNLOAD_UNLOCK_ACTIVE                (int)CDI_IOW_T(CDI_SWDLD_ID, (CDI_DEV_SWDLD_BASE+5U), SWDownloadRegion)

/* int ioctl(int fd,
             int request == SWDOWNLOAD_LOCK_ACTIVE);
*/
#define SWDOWNLOAD_LOCK_ACTIVE                  (int)CDI_IO(CDI_SWDLD_ID, (CDI_DEV_SWDLD_BASE+6U))

/* int ioctl(int fd,
             int request == SWDOWNLOAD_WRITE_ACTIVE,
             SWDownloadChunkDescriptor *chunk);
*/
#define SWDOWNLOAD_WRITE_ACTIVE                 (int)CDI_IOW_T(CDI_SWDLD_ID, (CDI_DEV_SWDLD_BASE+7U), SWDownloadChunkDescriptor)

#endif
/* End of File. */
