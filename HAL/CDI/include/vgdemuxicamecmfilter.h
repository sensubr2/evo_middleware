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
CDI header file for the demux icamecmfilter device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_VGDEMUXICAMECMFILTER_H__
#define __NDS_CDI_VGDEMUXICAMECMFILTER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <vg_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Polarity definitions. */
#define DEMUX_ICAMECMFILTER_POLARITY_ODD     (0x01U)
#define DEMUX_ICAMECMFILTER_POLARITY_EVEN    (0x02U)

/* DemuxIcamEcmfilter structure */
typedef struct DemuxIcamEcmfilter_cdi
{
    uint32_t  tpid;
    uint8_t   packetNumber[8];
    uint8_t   *ecm;
    uint8_t   flags;
} DemuxIcamEcmfilter;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_ICAMECMFILTER_SET_TPID,
             uint32_t *tpid);
*/
#define DEMUX_ICAMECMFILTER_SET_TPID               (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXICAMECM_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_ICAMECMFILTER_GET_ECM,
             DemuxIcamEcmfilter *params);
*/
#define DEMUX_ICAMECMFILTER_GET_ECM                (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXICAMECM_BASE+1U), DemuxIcamEcmfilter)

/* int ioctl(int fd,
             int request == DEMUX_ICAMECMFILTER_GET_NEXT_EVENT,
             int *event);
*/
#define DEMUX_ICAMECMFILTER_GET_NEXT_EVENT         (int)CDI_IOR_I(CDI_DEMUX_ID, (CDI_DEV_DMXICAMECM_BASE+2U))

#endif
/* End of File. */
