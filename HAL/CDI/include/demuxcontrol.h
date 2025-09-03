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
CDI header file for the demux control device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_DEMUXCONTROL_H__
#define __NDS_CDI_DEMUXCONTROL_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define DEMUX_CONTROL_CAP_V0    (0x00000001U)
#define DEMUX_CONTROL_CAP_V1    (0x00000002U)
#define DEMUX_CONTROL_CAP_V2    (0x00000004U)
#define DEMUX_CONTROL_CAP_V3    (0x00000008U)

/* DemuxControlCapsEx structure */
typedef struct DemuxControlCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} DemuxControlCapsEx;

/* Demux Control Capability Flags definitions. */
#define DEMUX_CONTROL_FEATURE_MULTIPLE_SECTIONS                   (0x00000001U)
#define DEMUX_CONTROL_FEATURE_SECTIONFILTER_BANKS                 (0x00000002U)
#define DEMUX_CONTROL_FEATURE_ELEMENTARYFILTER_DEVICE_INSTANCE    (0x00000004U)
#define DEMUX_CONTROL_FEATURE_ELEMENTARYFILTER_PES_MODE           (0x00000008U)
#define DEMUX_CONTROL_FEATURE_DESCRAMBLER_PARTNER_CWE             (0x01000000U)

/* Demux Control Capability Flags definitions. */

/* Obsolete:
   The following definitions for Demux Control Capability Flags (DEMUX_CONTROL_CAP_*)
   are obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DEMUX_CONTROL_CAP_MULTIPLE_SECTIONS    (DEMUX_CONTROL_FEATURE_MULTIPLE_SECTIONS)

/* DemuxControlCaps structure */

/* Obsolete:
   The following definition for DemuxControlCaps is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DemuxControlCaps_cdi
{
    uint32_t  bitrateTransportStreamsMax;
    uint32_t  functionalityMask;
    uint8_t   numTransportStreamsMax;
    uint8_t   numExternalTransportStreamsMax;
    uint8_t   numInternalTransportStreamsMax;
    uint8_t   numTpidfilters;
    uint8_t   numSectionfilters;
    uint8_t   numElementaryfilters;
    uint32_t  elementaryfilterModes;
    uint8_t   numClockfilters;
    uint8_t   numDescramblers;
    uint8_t   numTpidsPerDescramblerMax;
    uint8_t   descramblerKeyLength;
    uint8_t   numRemuxes;
    uint8_t   numRasps;
} DemuxControlCaps;

typedef DemuxControlCaps DemuxControlCapsV0;

/* DemuxControlCapsV1 structure */

/* Obsolete:
   The following definition for DemuxControlCapsV1 is obsolete
   as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DemuxControlCapsV1_cdi
{
    uint32_t  bitrateTransportStreamsMax;
    uint32_t  functionalityMask;
    uint8_t   numTransportStreamsMax;
    uint8_t   numExternalTransportStreamsMax;
    uint8_t   numInternalTransportStreamsMax;
    uint8_t   numTpidfilters;
    uint8_t   numSectionfilters;
    uint8_t   numElementaryfilters;
    uint32_t  elementaryfilterModes;
    uint8_t   numClockfilters;
    uint8_t   numDescramblers;
    uint8_t   numTpidsPerDescramblerMax;
    uint8_t   descramblerKeyLength;
    uint8_t   numRemuxes;
    uint8_t   numSectionFiltersPerTpidMax;
} DemuxControlCapsV1;

/* DemuxControlCapsV2 structure */

/* Obsolete:
   The following definition for DemuxControlCapsV2 is obsolete
   as of CDI [version 2] Issue 21.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DemuxControlCapsV2_cdi
{
    uint32_t  bitrateTransportStreamsMax;
    uint32_t  functionalityMask;
    uint8_t   numTransportStreamsMax;
    uint8_t   numExternalTransportStreamsMax;
    uint8_t   numInternalTransportStreamsMax;
    uint8_t   numSectionfilters;
    uint8_t   numElementaryfilters;
    uint32_t  elementaryfilterModes;
    uint8_t   numDescramblers;
    uint8_t   numTpidsPerDescramblerMax;
    uint8_t   descramblerKeyLength;
    uint8_t   numSectionFiltersPerTpidMax;
} DemuxControlCapsV2;

/*  definitions. */
#define numExternalConnectionsPerTSchannelMax    numTSchannelsAttachedPerExternalConnectionMax

/* DemuxControlCapsV3 structure */
typedef struct DemuxControlCapsV3_cdi
{
    uint32_t  bitrateTransportStreamsMax;
    uint32_t  functionalityMask;
    uint8_t   numTransportStreamsMax;
    uint8_t   numExternalTransportStreamsMax;
    uint8_t   numInternalTransportStreamsMax;
    uint16_t  numSectionfilters;
    uint16_t  numSectionfiltersPerTSchannelMax;
    uint8_t   numElementaryfilters;
    uint32_t  elementaryfilterModes;
    uint8_t   numDescramblers;
    uint8_t   numTpidsPerDescramblerMax;
    uint8_t   descramblerKeyLength;
    uint8_t   numSectionFiltersPerTpidMax;
    uint8_t   numTSchannelsAttachedPerExternalConnectionMax;
    uint32_t  elementaryFilterBufferPoolSize;
    uint32_t  sectionFilterBufferPoolSize;
    uint32_t  sectionFilterBufferSizeMax;
} DemuxControlCapsV3;

/* DemuxControlSectionfilterBankCaps structure */
typedef struct DemuxControlSectionfilterBankCaps_cdi
{
    uint8_t  sectionfilterBank;
    uint8_t  numSectionfilters;
} DemuxControlSectionfilterBankCaps;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_CONTROL_GET_CAPS,
             DemuxControlCaps *caps);
*/

/* Obsolete:
   The following definition for ioctl DEMUX_CONTROL_GET_CAPS
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DEMUX_CONTROL_GET_CAPS                            (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXCTRL_BASE+0U), DemuxControlCaps)

/* int ioctl(int fd,
             int request == DEMUX_CONTROL_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define DEMUX_CONTROL_GET_CAPS_EX_VERSIONS                (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXCTRL_BASE+1U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_CONTROL_GET_CAPS_EX,
             DemuxControlCapsEx *caps);
*/
#define DEMUX_CONTROL_GET_CAPS_EX                         (int)CDI_IORW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCTRL_BASE+2U), DemuxControlCapsEx)

/* int ioctl(int fd,
             int request == DEMUX_CONTROL_GET_NUM_SECTIONFILTER_BANKS,
             uint8_t *numSectionfilterBanks);
*/
#define DEMUX_CONTROL_GET_NUM_SECTIONFILTER_BANKS         (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXCTRL_BASE+3U), uint8_t)

/* int ioctl(int fd,
             int request == DEMUX_CONTROL_GET_SECTIONFILTER_BANK_CAPS,
             DemuxControlSectionfilterBankCaps *caps);
*/
#define DEMUX_CONTROL_GET_SECTIONFILTER_BANK_CAPS         (int)CDI_IORW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCTRL_BASE+6U), DemuxControlSectionfilterBankCaps)

#endif
/* End of File. */
