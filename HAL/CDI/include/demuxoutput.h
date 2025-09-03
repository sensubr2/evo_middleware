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
CDI header file for the demux output device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_DEMUXOUTPUT_H__
#define __NDS_CDI_DEMUXOUTPUT_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <demuxcommon.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define DEMUX_OUTPUT_CAP_V1    (0x00000002U)
#define DEMUX_OUTPUT_CAP_V2    (0x00000004U)

/*  definitions. */
#define DEMUX_OUTPUT_FEATURE_GET_DEVICE_INSTANCE    (0x00000001U)

/* DemuxOutputCapsEx structure */
typedef struct DemuxOutputCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} DemuxOutputCapsEx;

/* DemuxOutputCapsV1 structure */

/* Obsolete:
   The following definition for DemuxOutputCapsV1 is obsolete
   as of CDI [version 2] Issue 21.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DemuxOutputCapsV1_cdi
{
    uint32_t  features;
} DemuxOutputCapsV1;

/* DemuxOutputCapsV2 structure */
typedef struct DemuxOutputCapsV2_cdi
{
    uint32_t  features;
    uint32_t  bufferSizeMax;
} DemuxOutputCapsV2;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_OUTPUT_NEXT_CHUNK,
             DemuxBufferChunk *params);
*/
#define DEMUX_OUTPUT_NEXT_CHUNK                   (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXOUTP_BASE+0U), DemuxBufferChunk)

/* int ioctl(int fd,
             int request == DEMUX_OUTPUT_RELEASE_CHUNK,
             size_t *numBytes);
*/
#define DEMUX_OUTPUT_RELEASE_CHUNK                (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXOUTP_BASE+1U), size_t)

/* int ioctl(int fd,
             int request == DEMUX_OUTPUT_GET_CAPS,
             uint32_t *bufferFlags);
*/

/* Obsolete:
   The following definition for ioctl DEMUX_OUTPUT_GET_CAPS
   is obsolete as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DEMUX_OUTPUT_GET_CAPS                     (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXOUTP_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_OUTPUT_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define DEMUX_OUTPUT_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXOUTP_BASE+3U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_OUTPUT_GET_CAPS_EX,
             DemuxOutputCapsEx *caps);
*/
#define DEMUX_OUTPUT_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_DEMUX_ID, (CDI_DEV_DMXOUTP_BASE+4U), DemuxOutputCapsEx)

/* int ioctl(int fd,
             int request == DEMUX_OUTPUT_GET_DEVICE_INSTANCE,
             DeviceInstance *deviceInstance);
*/
#define DEMUX_OUTPUT_GET_DEVICE_INSTANCE          (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXOUTP_BASE+5U), DeviceInstance)

#endif
/* End of File. */
