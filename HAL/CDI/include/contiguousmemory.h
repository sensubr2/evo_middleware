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
CDI header file for the contiguous memory device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_CONTIGUOUSMEMORY_H__
#define __NDS_CDI_CONTIGUOUSMEMORY_H__

/* Include the platform-specific IOCTL macros. */
#include <common.h>
#include <common_ioctl.h>
#include <cdi_sys_types.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define CONTIGUOUS_MEMORY_CAP_V0    (0x00000001U)
#define CONTIGUOUS_MEMORY_CAP_V1    (0x00000002U)
#define CONTIGUOUS_MEMORY_CAP_V2    (0x00000004U)

/* ContiguousMemoryCapsEx structure */
typedef struct ContiguousMemoryCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} ContiguousMemoryCapsEx;

/* Memory Types definitions. */
#define CONTIGUOUS_MEMORY_TYPE_CACHED        (0x00000001U)
#define CONTIGUOUS_MEMORY_TYPE_NON_CACHED    (0x00000002U)

/* Memory Application use Types definitions. */
#define CONTIGUOUS_MEMORY_APPLICATION_USE_SECURE        (0x00000001U)
#define CONTIGUOUS_MEMORY_APPLICATION_USE_NON_SECURE    (0x00000002U)

/* Decoder memory area Types definitions. */
#define CONTIGUOUS_MEMORY_AREA_VIDEO    (0x00000001U)
#define CONTIGUOUS_MEMORY_AREA_AUDIO    (0x00000002U)

/* Contiguous Memory Capabilities Definitions definitions. */
#define CONTIGUOUS_MEMORY_FEATURE_GET_DEVICE_INSTANCE    (0x00000001U)
#define CONTIGUOUS_MEMORY_FEATURE_CM_MAPPER_REGIONS      (0x00000002U)
#define CONTIGUOUS_MEMORY_FEATURE_APPLICATION_USE        (0x00000004U)

/* ContiguousMemoryCapsV0 structure */

/* Obsolete:
   The following definition for ContiguousMemoryCapsV0 is obsolete
   as of CDI [version 2] Issue 20
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct ContiguousMemoryCapsV0_cdi
{
    uint32_t  features;
    size_t    bufferSizeMax;
    size_t    bufferAlignment;
    uint32_t  memoryType;
} ContiguousMemoryCapsV0;

/* ContiguousMemoryCapsV1 structure */
typedef struct ContiguousMemoryCapsV1_cdi
{
    uint32_t  features;
    size_t    bufferSizeMax;
    size_t    bufferAlignment;
    uint32_t  memoryType;
    uint16_t  numRegionsMax;
} ContiguousMemoryCapsV1;

/* ContiguousMemoryCapsV2 structure */
typedef struct ContiguousMemoryCapsV2_cdi
{
    uint32_t  features;
    size_t    bufferSizeMax;
    size_t    bufferAlignment;
    uint32_t  memoryType;
    uint16_t  numRegionsMax;
    uint32_t  applicationUseTypes;
    uint32_t  areaType;
} ContiguousMemoryCapsV2;

/* ContiguousMemoryCreateRegion structure */
typedef struct ContiguousMemoryCreateRegion_cdi
{
    uint32_t  regionID;
    off_t     offset;
    size_t    length;
} ContiguousMemoryCreateRegion;

/* ContiguousMemoryConfigure structure */
typedef struct ContiguousMemoryConfigure_cdi
{
    uint32_t  appUsageType;
    size_t    length;
    uint8_t   areaType;
} ContiguousMemoryConfigure;

/* ContiguousMemoryRegion structure */
typedef struct ContiguousMemoryRegion_cdi
{
    uint32_t  regionID;
    void      *regionHandle;
} ContiguousMemoryRegion;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == CONTIGUOUS_MEMORY_SET_BUFFER_SIZE,
             size_t *length);
*/
#define CONTIGUOUS_MEMORY_SET_BUFFER_SIZE              (int)CDI_IOW_T(CDI_MEMORY_ID, (CDI_DEV_CONMEM_BASE+0U), size_t)

/* int ioctl(int fd,
             int request == CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_MEMORY_ID, (CDI_DEV_CONMEM_BASE+1U), uint32_t)

/* int ioctl(int fd,
             int request == CONTIGUOUS_MEMORY_GET_CAPS_EX,
             ContiguousMemoryCapsEx *arg);
*/
#define CONTIGUOUS_MEMORY_GET_CAPS_EX                  (int)CDI_IOR_T(CDI_MEMORY_ID, (CDI_DEV_CONMEM_BASE+2U), ContiguousMemoryCapsEx)

/* int ioctl(int fd,
             int request == CONTIGUOUS_MEMORY_GET_DEVICE_INSTANCE,
             DeviceInstance *deviceInstance);
*/
#define CONTIGUOUS_MEMORY_GET_DEVICE_INSTANCE          (int)CDI_IOR_T(CDI_MEMORY_ID, (CDI_DEV_CONMEM_BASE+3U), DeviceInstance)

/* int ioctl(int fd,
             int request == CONTIGUOUS_MEMORY_CREATE_REGION,
             ContiguousMemoryCreateRegion *arg);
*/
#define CONTIGUOUS_MEMORY_CREATE_REGION                (int)CDI_IOW_T(CDI_MEMORY_ID, (CDI_DEV_CONMEM_BASE+4U), ContiguousMemoryCreateRegion)

/* int ioctl(int fd,
             int request == CONTIGUOUS_MEMORY_DESTROY_REGION,
             uint32_t *regionID);
*/
#define CONTIGUOUS_MEMORY_DESTROY_REGION               (int)CDI_IOW_T(CDI_MEMORY_ID, (CDI_DEV_CONMEM_BASE+5U), uint32_t)

/* int ioctl(int fd,
             int request == CONTIGUOUS_MEMORY_CONFIGURE,
             ContiguousMemoryConfigure *arg);
*/
#define CONTIGUOUS_MEMORY_CONFIGURE                    (int)CDI_IOW_T(CDI_MEMORY_ID, (CDI_DEV_CONMEM_BASE+6U), ContiguousMemoryConfigure)

/* int ioctl(int fd,
             int request == CONTIGUOUS_MEMORY_GET_REGION_HANDLE,
             ContiguousMemoryRegion *region);
*/
#define CONTIGUOUS_MEMORY_GET_REGION_HANDLE            (int)CDI_IOW_T(CDI_MEMORY_ID, (CDI_DEV_CONMEM_BASE+7U), ContiguousMemoryRegion)

#endif
/* End of File. */
