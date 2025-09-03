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
CDI Issue 5
*/

/*
CDI header file for the demux svpcpm control device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_SVPCPMCONTROL_H__
#define __NDS_CDI_SVPCPMCONTROL_H__

/* Include the platform-specific IOCTL macros. */
#include <svp_ioctl.h>
#include <cdi_stdint.h>
#include <cdi_sys_types.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define DEMUX_SVPCPMCONTROL_CAP_V0    (0x00000001U)

/* DemuxSVPCPMControlCapsEx structure */
typedef struct DemuxSVPCPMControlCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} DemuxSVPCPMControlCapsEx;

/* Demux SVPCPM Features definitions. */
#define DEMUX_SVPCPMCONTROL_FEATURE_FORCE_SCB    (0x00000001U)

/* DemuxSVPCPMControlCapsV0 structure */
typedef struct DemuxSVPCPMControlCapsV0_cdi
{
    uint32_t  features;
    uint8_t   numChannels;
    uint8_t   numTpidsPerChannelMax;
} DemuxSVPCPMControlCapsV0;

/* DemuxSVPCPMControlGetProperties structure */
typedef struct DemuxSVPCPMControlGetProperties_cdi
{
    uint8_t  propertiesLength;
    uint8_t  *propertiesLengthReturned;
    uint8_t  *properties;
} DemuxSVPCPMControlGetProperties;

/* DemuxSVPCPMControlConfiguration structure */
typedef struct DemuxSVPCPMControlConfiguration_cdi
{
    uint32_t  esaSelect;
    uint32_t  esaSubselect;
} DemuxSVPCPMControlConfiguration;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_SVPCPMCONTROL_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define DEMUX_SVPCPMCONTROL_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_SVP_ID, (CDI_DEV_SVPCPMCTRL_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_SVPCPMCONTROL_GET_CAPS_EX,
             DemuxSVPCPMControlCapsEx *caps);
*/
#define DEMUX_SVPCPMCONTROL_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_SVP_ID, (CDI_DEV_SVPCPMCTRL_BASE+1U), DemuxSVPCPMControlCapsEx)

/* int ioctl(int fd,
             int request == DEMUX_SVPCPMCONTROL_ATTACH_NSK,
             uint8_t *nskId);
*/
#define DEMUX_SVPCPMCONTROL_ATTACH_NSK                   (int)CDI_IOW_T(CDI_SVP_ID, (CDI_DEV_SVPCPMCTRL_BASE+2U), uint8_t)

/* int ioctl(int fd,
             int request == DEMUX_SVPCPMCONTROL_GET_PROPERTIES,
             DemuxSVPCPMControlGetProperties *arg);
*/
#define DEMUX_SVPCPMCONTROL_GET_PROPERTIES               (int)CDI_IORW_T(CDI_SVP_ID, (CDI_DEV_SVPCPMCTRL_BASE+3U), DemuxSVPCPMControlGetProperties)

/* int ioctl(int fd,
             int request == DEMUX_SVPCPMCONTROL_CONFIGURE,
             DemuxSVPCPMControlConfiguration *arg);
*/
#define DEMUX_SVPCPMCONTROL_CONFIGURE                    (int)CDI_IOW_T(CDI_SVP_ID, (CDI_DEV_SVPCPMCTRL_BASE+4U), DemuxSVPCPMControlConfiguration)

#endif
/* End of File. */
