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
CDI header file for the demux input device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_DEMUXINPUT_H__
#define __NDS_CDI_DEMUXINPUT_H__

/* THIS DEVICE HAS BEEN OBSOLETED, as of CDI [version 2] Issue 5.

 All definitions within this file are obsolete.
*/

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <demuxcommon.h>

/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_INPUT_FLUSH_BUFFER);
*/
#define DEMUX_INPUT_FLUSH_BUFFER         (int)CDI_IO(CDI_DEMUX_ID, (CDI_DEV_DMXINP_BASE+0U))

/* int ioctl(int fd,
             int request == DEMUX_INPUT_NEXT_CHUNK,
             DemuxBufferChunk *params);
*/
#define DEMUX_INPUT_NEXT_CHUNK           (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXINP_BASE+1U), DemuxBufferChunk)

/* int ioctl(int fd,
             int request == DEMUX_INPUT_CHUNK_READY,
             size_t *numBytes);
*/
#define DEMUX_INPUT_CHUNK_READY          (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXINP_BASE+2U), size_t)

/* Note: CDI_DEMUX_ID+3U (DEMUX_INPUT_GET_CAPS) removed in issue 3 */

/* int ioctl(int fd,
             int request == DEMUX_INPUT_CONSUME_DATA);
*/
#define DEMUX_INPUT_CONSUME_DATA         (int)CDI_IO(CDI_DEMUX_ID, (CDI_DEV_DMXINP_BASE+4U))

#endif
/* End of File. */
