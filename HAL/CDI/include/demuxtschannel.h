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
CDI header file for the demux tschannel device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_DEMUXTSCHANNEL_H__
#define __NDS_CDI_DEMUXTSCHANNEL_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define DEMUX_TSCHANNEL_CAP_V0    (0x00000001U)
#define DEMUX_TSCHANNEL_CAP_V1    (0x00000002U)

/* DemuxTschannelCapsEx structure */
typedef struct DemuxTschannelCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} DemuxTschannelCapsEx;

/* Demux TSChannel Capability Flags definitions. */
#define DEMUX_TSCHANNEL_FEATURE_CABLECARD    (0x00000001U)

/* DemuxTschannelCaps structure */
typedef struct DemuxTschannelCaps_cdi
{
    uint8_t   numSourceConnections;
    uint32_t  bitrateMax;
    uint32_t  transportStreamModes;
} DemuxTschannelCaps;

typedef DemuxTschannelCaps DemuxTschannelCapsV0;

/* DemuxTschannelCapsV1 structure */
typedef struct DemuxTschannelCapsV1_cdi
{
    uint32_t  features;
    uint8_t   numSourceConnections;
    uint32_t  bitrateMax;
    uint32_t  transportStreamModes;
} DemuxTschannelCapsV1;

/* Filter Type definitions. */
#define DEMUX_TSCHANNEL_CABLECARD_FILTER_ALLPIDS     (1U)
#define DEMUX_TSCHANNEL_CABLECARD_FILTER_FILTERED    (2U)

/* DemuxTschannelCableCardConfig structure */
typedef struct DemuxTschannelCableCardConfig_cdi
{
    uint8_t  slot;
    uint8_t  filterType;
} DemuxTschannelCableCardConfig;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_TSCHANNEL_GET_CAPS,
             DemuxTschannelCaps *caps);
*/

/* Obsolete:
   The following definition for ioctl DEMUX_TSCHANNEL_GET_CAPS
   is obsolete as of CDI [version 2] Issue 20.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DEMUX_TSCHANNEL_GET_CAPS                     (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXTSCH_BASE+0U), DemuxTschannelCaps)

/* int ioctl(int fd,
             int request == DEMUX_TSCHANNEL_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define DEMUX_TSCHANNEL_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXTSCH_BASE+1U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_TSCHANNEL_GET_CAPS_EX,
             DemuxTschannelCapsEx *caps);
*/
#define DEMUX_TSCHANNEL_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_DEMUX_ID, (CDI_DEV_DMXTSCH_BASE+2U), DemuxTschannelCapsEx)

/* int ioctl(int fd,
             int request == DEMUX_TSCHANNEL_CABLECARD_CONFIGURE,
             DemuxTschannelCableCardConfig *config);
*/
#define DEMUX_TSCHANNEL_CABLECARD_CONFIGURE          (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXTSCH_BASE+3U), DemuxTschannelCableCardConfig)

/* int ioctl(int fd,
             int request == DEMUX_TSCHANNEL_CABLECARD_GET_LTSID,
             uint8_t *ltsid);
*/
#define DEMUX_TSCHANNEL_CABLECARD_GET_LTSID          (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXTSCH_BASE+4U), uint8_t)

#endif
/* End of File. */
