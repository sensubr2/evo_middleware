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
CDI header file for the demux icam control device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_VGDEMUXICAMCONTROL_H__
#define __NDS_CDI_VGDEMUXICAMCONTROL_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <vg_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* ICAM Feature Definitions definitions. */
#define DEMUX_ICAMCONTROL_FEATURE_SUPPORT_CA_VALUE           (0x00000001U)
#define DEMUX_ICAMCONTROL_FEATURE_SUPPORT_VGK                (0x00000002U)
#define DEMUX_ICAMCONTROL_FEATURE_CHIP_SERIALISED            (0x00000004U)
#define DEMUX_ICAMCONTROL_FEATURE_ENCRYPT_DATA               (0x00000008U)
#define DEMUX_ICAMCONTROL_FEATURE_AVCHIP                     (0x00000010U)
#define DEMUX_ICAMCONTROL_FEATURE_PARTNER_KEY                (0x00000020U)
#define DEMUX_ICAMCONTROL_FEATURE_ESA_DVB_CSA                (0x00010000U)
#define DEMUX_ICAMCONTROL_FEATURE_ESA_NSA                    (0x00020000U)
#define DEMUX_ICAMCONTROL_FEATURE_ESA_DES                    (0x00040000U)
#define DEMUX_ICAMCONTROL_FEATURE_ESA_SYN_AES                (0x00080000U)
#define DEMUX_ICAMCONTROL_FEATURE_ESA_DVB_CSA_CONFORMANCE    (0x00100000U)
#define DEMUX_ICAMCONTROL_FEATURE_ESA_DVB_CSA3               (0x00200000U)
#define DEMUX_ICAMCONTROL_FEATURE_ESA_AVCHIP_AES             (0x00400000U)
/* Obsolete:
	The following definition for DEMUX_ICAMCONTROL_FEATURE_FEATURE_ESA_DVB_CSA is obsolete
	as of CDI [version 2] Issue 6.
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define DEMUX_ICAMCONTROL_FEATURE_FEATURE_ESA_DVB_CSA        (0x00010000U)
/* Obsolete:
	The following definition for DEMUX_ICAMCONTROL_FEATURE_FEATURE_ESA_NSA is obsolete
	as of CDI [version 2] Issue 6.
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define DEMUX_ICAMCONTROL_FEATURE_FEATURE_ESA_NSA            (0x00020000U)

/* DemuxIcamControlCaps structure */
typedef struct DemuxIcamControlCaps_cdi
{
    uint32_t  features;
    uint8_t   numEmmFilters;
    uint8_t   numEcmFilters;
    uint8_t   numDescramblers;
    uint8_t   numSCReaders;
    uint8_t   numConnections;
} DemuxIcamControlCaps;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_ICAMCONTROL_GET_CAPS,
             DemuxIcamControlCaps *caps);
*/
#define DEMUX_ICAMCONTROL_GET_CAPS         (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXICAMCTRL_BASE+0U), DemuxIcamControlCaps)

#endif
/* End of File. */
