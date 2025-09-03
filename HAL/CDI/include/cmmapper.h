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
CDI header file for the cm mapper device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_CMMAPPER_H__
#define __NDS_CDI_CMMAPPER_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_sys_types.h>
#include <cdi_stdint.h>
#include <common.h>
#include <common_ioctl.h>

/* Definitions and types. */
/* Capabilities Version definitions. */
#define CM_MAPPER_CAP_V0    (0x00000001U)

/* CMMapperCapsEx structure */
typedef struct CMMapperCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} CMMapperCapsEx;

/* CMMapperCapsV0 structure */
typedef struct CMMapperCapsV0_cdi
{
    uint32_t  features;
} CMMapperCapsV0;

/* Memory Type definitions. */
#define CM_MAPPER_TYPE_CACHED        (0x00000001U)
#define CM_MAPPER_TYPE_NON_CACHED    (0x00000002U)

/* CMMapperConfigure structure */
typedef struct CMMapperConfigure_cdi
{
    DeviceInstance  deviceInstance;
    uint32_t        regionID;
    size_t          length;
    uint32_t        memoryType;
} CMMapperConfigure;

/* CMMapperMemoryRegion structure */
typedef struct CMMapperMemoryRegion_cdi
{
    DeviceInstance  *deviceInstance;
    uint32_t        regionID;
    void            *regionHandle;
} CMMapperMemoryRegion;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == CM_MAPPER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define CM_MAPPER_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_MEMORY_ID, (CDI_DEV_CMMAPPER_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == CM_MAPPER_GET_CAPS_EX,
             CMMapperCapsEx *arg);
*/
#define CM_MAPPER_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_MEMORY_ID, (CDI_DEV_CMMAPPER_BASE+1U), CMMapperCapsEx)

/* int ioctl(int fd,
             int request == CM_MAPPER_CONFIGURE,
             CMMapperConfigure *arg);
*/
#define CM_MAPPER_CONFIGURE                    (int)CDI_IORW_T(CDI_MEMORY_ID, (CDI_DEV_CMMAPPER_BASE+2U), CMMapperConfigure)

/* int ioctl(int fd,
             int request == CM_MAPPER_GET_DEVICE_INSTANCE,
             DeviceInstance *deviceInstance);
*/
#define CM_MAPPER_GET_DEVICE_INSTANCE          (int)CDI_IOR_T(CDI_MEMORY_ID, (CDI_DEV_CMMAPPER_BASE+3U), DeviceInstance)

/* int ioctl(int fd,
             int request == CM_MAPPER_GET_REGION_HANDLE,
             CMMapperMemoryRegion *mapperRegion);
*/
#define CM_MAPPER_GET_REGION_HANDLE            (int)CDI_IOW_T(CDI_MEMORY_ID, (CDI_DEV_CMMAPPER_BASE+4U), CMMapperMemoryRegion)

#endif
/* End of File. */
