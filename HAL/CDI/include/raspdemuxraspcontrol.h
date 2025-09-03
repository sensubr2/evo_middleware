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
CDI header file for the demux rasp control device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_RASPDEMUXRASPCONTROL_H__
#define __NDS_CDI_RASPDEMUXRASPCONTROL_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <rasp_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Demux RASP control mode definitions. */
#define DEMUX_RASP_MODE_RASP_EXCLUSIVE       (0x02U)
/* Obsolete:
	The following definitions for DEMUX_RASP_MODE_* are obsolete
	as of CDI [version 2] Issue 7.
	The definitions may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define DEMUX_RASP_MODE_DUAL                 (0x01U)
#define DEMUX_RASP_MODE_INDEXER_EXCLUSIVE    (0x04U)

/* DemuxRaspControlCaps structure */
typedef struct DemuxRaspControlCaps_cdi
{
    uint32_t  raspModes;
    uint32_t  transportStreamModes;
} DemuxRaspControlCaps;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_RASP_CONTROL_GET_CAPS,
             DemuxRaspControlCaps *caps);
*/
#define DEMUX_RASP_CONTROL_GET_CAPS         (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXRASPCTL_BASE+0U), DemuxRaspControlCaps)

/* int ioctl(int fd,
             int request == DEMUX_RASP_CONTROL_SET_MODE,
             uint32_t *raspMode);
*/
#define DEMUX_RASP_CONTROL_SET_MODE         (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXRASPCTL_BASE+1U), uint32_t)

#endif
/* End of File. */
