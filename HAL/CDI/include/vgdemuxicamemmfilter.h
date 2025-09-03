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
CDI Issue 10
*/

/*
CDI header file for the demux icamemmfilter device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_VGDEMUXICAMEMMFILTER_H__
#define __NDS_CDI_VGDEMUXICAMEMMFILTER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <vg_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* EMM Table ID Filtering Modes definitions. */
#define DEMUX_ICAMEMM_DISABLE_TID       (0U)
#define DEMUX_ICAMEMM_ENABLE_TID        (1U)
#define DEMUX_ICAMEMM_ENABLE_TID_NDS    (2U)

/* DemuxIcamEmmfilter structure */
typedef struct DemuxIcamEmmfilter_cdi
{
    uint32_t  tpid;
    uint8_t   tableId[16];
    uint8_t   tableIdFlag[16];
    uint8_t   uniqueAddress[4];
    uint8_t   uniqueAddressMask[4];
    uint8_t   groupAddress[4];
    uint8_t   groupAddressMask[4];
    uint8_t   bitmapAddress[4];
    uint8_t   bitmapAddressMask[4];
} DemuxIcamEmmfilter;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_ICAMEMMFILTER_SET_FILTER,
             DemuxIcamEmmfilter *params);
*/
#define DEMUX_ICAMEMMFILTER_SET_FILTER         (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXICAMEMM_BASE+0U), DemuxIcamEmmfilter)

#endif
/* End of File. */
