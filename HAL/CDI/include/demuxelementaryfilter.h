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
CDI header file for the demux elementaryfilter device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_DEMUXELEMENTARYFILTER_H__
#define __NDS_CDI_DEMUXELEMENTARYFILTER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>
#include <cdi_sys_types.h>

/* Definitions and types. */
/* Stream Type Undefined definitions. */
#define DEMUX_STREAM_TYPE_UNDEFINED    (0xFFFFFFFFU)

/* DemuxElementaryfilter structure */
typedef struct DemuxElementaryfilter_cdi
{
    uint32_t    filterMode;
    uint32_t    streamType;
    DeviceName  outputDevice;
} DemuxElementaryfilter;

/* DemuxElementaryfilterPESSetFilter structure */
typedef struct DemuxElementaryfilterPESSetFilter_cdi
{
    uint8_t     streamId;
    DeviceName  outputDevice;
} DemuxElementaryfilterPESSetFilter;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE,
             size_t *level);
*/
#define DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE            (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXELFLT_BASE+0U), size_t)

/* int ioctl(int fd,
             int request == DEMUX_ELEMENTARYFILTER_SET_FILTER,
             DemuxElementaryfilter *params);
*/
#define DEMUX_ELEMENTARYFILTER_SET_FILTER                  (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXELFLT_BASE+1U), DemuxElementaryfilter)

/* int ioctl(int fd,
             int request == DEMUX_ELEMENTARYFILTER_GET_DEVICE_INSTANCE,
             DeviceInstance *deviceInstance);
*/
#define DEMUX_ELEMENTARYFILTER_GET_DEVICE_INSTANCE         (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXELFLT_BASE+2U), DeviceInstance)

/* int ioctl(int fd,
             int request == DEMUX_ELEMENTARYFILTER_PES_SET_FILTER,
             DemuxElementaryfilterPESSetFilter *params);
*/
#define DEMUX_ELEMENTARYFILTER_PES_SET_FILTER              (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXELFLT_BASE+3U), DemuxElementaryfilterPESSetFilter)

#endif
/* End of File. */
