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
CDI header file for the demux sectionfilter device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_DEMUXSECTIONFILTER_H__
#define __NDS_CDI_DEMUXSECTIONFILTER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* DemuxSectionfilter Control definitions. */
#define DEMUX_SECTIONFILTER_CONTROL_ONE_SHOT     (0x00000001U)
#define DEMUX_SECTIONFILTER_CONTROL_CHECK_CRC    (0x00000002U)

/* Demux Sextionfilter Lengths definitions. */
#define DEMUX_SECTIONFILTER_LENGTH         (12U)
#define DEMUX_SECTIONFILTER_MODE_LENGTH    (8U)

/* DemuxSectionfilter structure */
typedef struct DemuxSectionfilter_cdi
{
    uint32_t  control;
    uint8_t   value[DEMUX_SECTIONFILTER_LENGTH];
    uint8_t   mask[DEMUX_SECTIONFILTER_LENGTH];
    uint8_t   mode[DEMUX_SECTIONFILTER_MODE_LENGTH];
} DemuxSectionfilter;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_SECTIONFILTER_SET_FILTER,
             DemuxSectionfilter *params);
*/
#define DEMUX_SECTIONFILTER_SET_FILTER          (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXSEFLT_BASE+0U), DemuxSectionfilter)

/* int ioctl(int fd,
             int request == DEMUX_SECTIONFILTER_SELECT_BANK,
             uint8_t *sectionfilterBank);
*/
#define DEMUX_SECTIONFILTER_SELECT_BANK         (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXSEFLT_BASE+1U), uint8_t)

#endif
/* End of File. */
