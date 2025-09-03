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
CDI header file for the watermarking channel device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_WATERMARKINGCHANNEL_H__
#define __NDS_CDI_WATERMARKINGCHANNEL_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common.h>
#include <common_ioctl.h>

/* Definitions and types. */
/* WatermarkingChannelAttach structure */
typedef struct WatermarkingChannelAttach_cdi
{
    DeviceName  device;
    uint32_t    tpid;
    uint32_t    encodedFormat;
} WatermarkingChannelAttach;

/* WatermarkingChannelWriteTable structure */
typedef struct WatermarkingChannelWriteTable_cdi
{
    uint8_t   tableTypeID;
    uint32_t  size;
    void      *buffer;
} WatermarkingChannelWriteTable;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == WATERMARKING_CHANNEL_ATTACH_TARGET,
             WatermarkingChannelAttach *arg);
*/
#define WATERMARKING_CHANNEL_ATTACH_TARGET         (int)CDI_IOW_T(CDI_WATERMARKING_ID, (CDI_DEV_WATERCHANNEL_BASE+0U), WatermarkingChannelAttach)

/* int ioctl(int fd,
             int request == WATERMARKING_CHANNEL_DETACH_TARGET);
*/
#define WATERMARKING_CHANNEL_DETACH_TARGET         (int)CDI_IO(CDI_WATERMARKING_ID, (CDI_DEV_WATERCHANNEL_BASE+1U))

/* int ioctl(int fd,
             int request == WATERMARKING_CHANNEL_WRITE_TABLE,
             WatermarkingChannelWriteTable *arg);
*/
#define WATERMARKING_CHANNEL_WRITE_TABLE           (int)CDI_IOW_T(CDI_WATERMARKING_ID, (CDI_DEV_WATERCHANNEL_BASE+2U), WatermarkingChannelWriteTable)

/* int ioctl(int fd,
             int request == WATERMARKING_CHANNEL_START);
*/
#define WATERMARKING_CHANNEL_START                 (int)CDI_IO(CDI_WATERMARKING_ID, (CDI_DEV_WATERCHANNEL_BASE+3U))

/* int ioctl(int fd,
             int request == WATERMARKING_CHANNEL_STOP);
*/
#define WATERMARKING_CHANNEL_STOP                  (int)CDI_IO(CDI_WATERMARKING_ID, (CDI_DEV_WATERCHANNEL_BASE+4U))

#endif
/* End of File. */
