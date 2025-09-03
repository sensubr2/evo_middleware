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
CDI header file for the demultiplexer device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_DEMUXCOMMON_H__
#define __NDS_CDI_DEMUXCOMMON_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>
#include <cdi_sys_types.h>

/* Definitions and types. */
/* Direct I/O definitions. */
/* Obsolete:
	The following definition for DEMUX_BUFFER_CAP_KERNEL_DATA_TRANSFER_MODE is obsolete
	as of CDI [version 2] Issue 7.
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define DEMUX_BUFFER_CAP_KERNEL_DATA_TRANSFER_MODE    (0x00000001U)

/* DemuxBufferChunk structure */
typedef struct DemuxBufferChunk_cdi
{
    off_t   offset;
    size_t  length;
    size_t  lengthAux;
} DemuxBufferChunk;

/* Demux Event definitions. */
#define DEMUX_EVENT_DATA_DISCARDED                   (0x00000001U)
#define DEMUX_EVENT_LOW_THRESHOLD_CROSSED            (0x00000002U)
#define DEMUX_EVENT_HIGH_THRESHOLD_CROSSED           (0x00000004U)
#define DEMUX_EVENT_BUFFER_EMPTY                     (0x00000008U)
#define DEMUX_EVENT_CRC_FAILED                       (0x00000010U)
#define DEMUX_EVENT_CHUNK_QUEUE_EMPTY                (0x00000020U)
#define DEMUX_EVENT_CHUNK_LIST_COMPLETED             (0x00000080U)
#define DEMUX_EVENT_TPIDMONITOR_THRESHOLD_REACHED    (0x00000100U)
#define DEMUX_EVENT_TPIDMONITOR_OVERFLOW             (0x00000200U)
/* Obsolete:
	The following definition for DEMUX_EVENT_CHUNK_COMPLETED is obsolete
	as of CDI [version 2] Issue 6.
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define DEMUX_EVENT_CHUNK_COMPLETED                  (0x00000040U)

/* DemuxElementaryfilter Mode definitions. */
#define DEMUX_ELEMENTARYFILTER_MODE_ES     (0x00000001U)
#define DEMUX_ELEMENTARYFILTER_MODE_PES    (0x00000002U)

/* Demux TSMode definitions. */
#define DEMUX_TS_MODE_MPEG_TS     (0x00000001U)
#define DEMUX_TS_MODE_MPEG_PES    (0x00000002U)
/* Obsolete:
	The following definition for DEMUX_TS_MODE_MPEG is obsolete
	as of CDI [version 2] Issue 19.
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define DEMUX_TS_MODE_MPEG        (DEMUX_TS_MODE_MPEG_TS)

/* Data Paths definitions. */
#define DEMUX_CM_DATA_PATH_LOWER    (0x01U)
#define DEMUX_CM_DATA_PATH_UPPER    (0x02U)


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define DEMUX_SUBSCRIBE_EVENTS                   (int)CDI_IOW_I(CDI_DEMUX_ID, (CDI_DEV_DMXCOM_BASE+0U))

/* int ioctl(int fd,
             int request == DEMUX_GET_EVENTS,
             int *events);
*/
#define DEMUX_GET_EVENTS                         (int)CDI_IOR_I(CDI_DEMUX_ID, (CDI_DEV_DMXCOM_BASE+1U))

/* int ioctl(int fd,
             int request == DEMUX_GET_CONNECTION_IDS,
             int *deviceIds);
*/
#define DEMUX_GET_CONNECTION_IDS                 (int)CDI_IOR_I(CDI_DEMUX_ID, (CDI_DEV_DMXCOM_BASE+2U))

/* int ioctl(int fd,
             int request == DEMUX_GET_SOURCE_CONNECTION_NAME,
             ConnectionName *deviceName);
*/
#define DEMUX_GET_SOURCE_CONNECTION_NAME         (int)CDI_IORW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCOM_BASE+3U), ConnectionName)

/* int ioctl(int fd,
             int request == DEMUX_GET_SINK_CONNECTION_NAME,
             ConnectionName *deviceName);
*/
#define DEMUX_GET_SINK_CONNECTION_NAME           (int)CDI_IORW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCOM_BASE+4U), ConnectionName)

/* int ioctl(int fd,
             int request == DEMUX_START);
*/
#define DEMUX_START                              (int)CDI_IO(CDI_DEMUX_ID, (CDI_DEV_DMXCOM_BASE+5U))

/* int ioctl(int fd,
             int request == DEMUX_STOP);
*/
#define DEMUX_STOP                               (int)CDI_IO(CDI_DEMUX_ID, (CDI_DEV_DMXCOM_BASE+6U))

/* int ioctl(int fd,
             int request == DEMUX_SET_BUFFER_SIZE,
             size_t *length);
*/
#define DEMUX_SET_BUFFER_SIZE                    (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCOM_BASE+7U), size_t)

/* int ioctl(int fd,
             int request == DEMUX_SET_LOW_THRESHOLD,
             size_t *level);
*/
#define DEMUX_SET_LOW_THRESHOLD                  (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCOM_BASE+8U), size_t)

/* int ioctl(int fd,
             int request == DEMUX_SET_HIGH_THRESHOLD,
             size_t *level);
*/
#define DEMUX_SET_HIGH_THRESHOLD                 (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCOM_BASE+9U), size_t)

/* int ioctl(int fd,
             int request == DEMUX_ATTACH_TPIDFILTER,
             uint8_t *tpidfilterId);
*/
#define DEMUX_ATTACH_TPIDFILTER                  (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCOM_BASE+10U), uint8_t)

/* int ioctl(int fd,
             int request == DEMUX_ATTACH_TSCHANNEL,
             uint8_t *tschannelId);
*/
#define DEMUX_ATTACH_TSCHANNEL                   (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCOM_BASE+11U), uint8_t)

/* int ioctl(int fd,
             int request == DEMUX_ATTACH_SOURCE,
             DeviceName *sourceDevice);
*/
#define DEMUX_ATTACH_SOURCE                      (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCOM_BASE+12U), DeviceName)

/* int ioctl(int fd,
             int request == DEMUX_ATTACH_SINK,
             DeviceName *sinkDevice);
*/
#define DEMUX_ATTACH_SINK                        (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCOM_BASE+13U), DeviceName)

/* int ioctl(int fd,
             int request == DEMUX_SET_TS_MODE,
             uint32_t *mode);
*/
#define DEMUX_SET_TS_MODE                        (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCOM_BASE+14U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_CHOOSE_CMCHANNEL_PATH,
             uint8_t *path);
*/
#define DEMUX_CHOOSE_CMCHANNEL_PATH              (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCOM_BASE+15U), uint8_t)

#endif
/* End of File. */
