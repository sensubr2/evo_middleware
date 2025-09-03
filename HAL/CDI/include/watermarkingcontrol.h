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
CDI header file for the watermarking control device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_WATERMARKINGCONTROL_H__
#define __NDS_CDI_WATERMARKINGCONTROL_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define WATERMARKING_CONTROL_CAP_V0    (0x00000001U)

/* WatermarkingControlCapsEx structure */
typedef struct WatermarkingControlCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} WatermarkingControlCapsEx;

/* WatermarkingControlCapsV0 structure */
typedef struct WatermarkingControlCapsV0_cdi
{
    uint32_t  features;
    uint8_t   numChannels;
    uint8_t   numTables;
    uint8_t   numConnections;
    uint32_t  videoEncodedFormats;
    uint32_t  audioEncodedFormats;
} WatermarkingControlCapsV0;

/* WatermarkingControlTableInfo structure */
typedef struct WatermarkingControlTableInfo_cdi
{
    uint8_t   tableIndex;
    uint8_t   tableTypeID;
    uint32_t  size;
} WatermarkingControlTableInfo;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == WATERMARKING_CONTROL_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define WATERMARKING_CONTROL_GET_CAPS_EX_VERSIONS          (int)CDI_IOR_T(CDI_WATERMARKING_ID, (CDI_DEV_WATERCONTROL_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == WATERMARKING_CONTROL_GET_CAPS_EX,
             WatermarkingControlCapsV0 *caps);
*/
#define WATERMARKING_CONTROL_GET_CAPS_EX                   (int)CDI_IORW_T(CDI_WATERMARKING_ID, (CDI_DEV_WATERCONTROL_BASE+1U), WatermarkingControlCapsV0)

/* int ioctl(int fd,
             int request == WATERMARKING_CONTROL_GET_CONNECTION_NAME,
             ConnectionName *name);
*/
#define WATERMARKING_CONTROL_GET_CONNECTION_NAME           (int)CDI_IORW_T(CDI_WATERMARKING_ID, (CDI_DEV_WATERCONTROL_BASE+2U), ConnectionName)

/* int ioctl(int fd,
             int request == WATERMARKING_CONTROL_GET_TABLE_INFORMATION,
             WatermarkingControlTableInfo *arg);
*/
#define WATERMARKING_CONTROL_GET_TABLE_INFORMATION         (int)CDI_IORW_T(CDI_WATERMARKING_ID, (CDI_DEV_WATERCONTROL_BASE+3U), WatermarkingControlTableInfo)

#endif
/* End of File. */
