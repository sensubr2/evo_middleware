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
CDI header file for the demux control device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_VGDEMUXCONTROL_H__
#define __NDS_CDI_VGDEMUXCONTROL_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <vg_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Videoguard Flag definitions. */
#define DEMUX_CONTROL_VIDEOGUARD_SUPPORT_CA_VALUE    (0x00000001U)

/* DemuxControlVideoGuardCaps structure */

/* Obsolete:
   The following definition for DemuxControlVideoGuardCaps is obsolete
   as of CDI [version 2] Issue 3.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DemuxControlVideoGuardCaps_cdi
{
    uint8_t   numIcamEmmFilters;
    uint8_t   numIcamEcmFilters;
    uint32_t  functionalityMask;
    uint8_t   numConnections;
    uint8_t   numEcmCorruptorTpidsMax;
} DemuxControlVideoGuardCaps;

/* DemuxControlVGCorruptorCaps structure */
typedef struct DemuxControlVGCorruptorCaps_cdi
{
    uint8_t  numEcmCorruptorTpidsMax;
} DemuxControlVGCorruptorCaps;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_CONTROL_VIDEOGUARD_GET_CAPS,
             DemuxControlVideoGuardCaps *caps);
*/

/* Obsolete:
   The following definition for ioctl DEMUX_CONTROL_VIDEOGUARD_GET_CAPS
   is obsolete as of CDI [version 2] Issue 3.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DEMUX_CONTROL_VIDEOGUARD_GET_CAPS           (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_VGDMXCTRL_BASE+0U), DemuxControlVideoGuardCaps)

/* int ioctl(int fd,
             int request == DEMUX_CONTROL_VG_GET_CORRUPTOR_CAPS,
             DemuxControlVGCorruptorCaps *caps);
*/
#define DEMUX_CONTROL_VG_GET_CORRUPTOR_CAPS         (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_VGDMXCTRL_BASE+1U), DemuxControlVGCorruptorCaps)

#endif
/* End of File. */
