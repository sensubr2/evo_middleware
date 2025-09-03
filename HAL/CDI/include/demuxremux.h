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
CDI header file for the demux remux device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_DEMUXREMUX_H__
#define __NDS_CDI_DEMUXREMUX_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Remux Flags definitions. */
#define DEMUX_REMUX_CAP_ALL_TPIDS                (0x00000001U)
#define DEMUX_REMUX_CAP_INTERNAL_TPID_FILTERS    (0x00000002U)
#define DEMUX_REMUX_CAP_DESCRAMBLED_OUTPUT       (0x00000004U)
#define DEMUX_REMUX_CAP_SCRAMBLED_OUTPUT         (0x00000008U)
#define DEMUX_REMUX_CAP_CMCHANNEL_OUTPUT         (0x00000010U)
#define DEMUX_REMUX_CAP_CORRUPTION               (0x00000020U)

/* DemuxRemuxCaps structure */
typedef struct DemuxRemuxCaps_cdi
{
    uint8_t   numSinkConnections;
    uint32_t  functionalityMask;
    uint32_t  numTpidsMax;
} DemuxRemuxCaps;

/* Configure Mode definitions. */

/* Obsolete:
   The following definitions for Configure Mode (DEMUX_REMUX_MODE_*)
   are obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DEMUX_REMUX_MODE_NORMAL       (1U)
#define DEMUX_REMUX_MODE_ALL_TPIDS    (2U)

/* Configure Mode definitions. */
#define DEMUX_REMUX_OUTMODE_DESCRAMBLER_DEPEND             (1U)
#define DEMUX_REMUX_OUTMODE_ALLTPIDS_DESCRAMBLER_DEPEND    (2U)
#define DEMUX_REMUX_OUTMODE_SCRAMBLED                      (3U)
#define DEMUX_REMUX_OUTMODE_ALLTPIDS_SCRAMBLED             (4U)
#define DEMUX_REMUX_OUTMODE_CMCHANNEL_CONTROLLED           (5U)

/* DemuxRemuxCorruptionCaps structure */
typedef struct DemuxRemuxCorruptionCaps_cdi
{
    uint8_t  numTpids;
} DemuxRemuxCorruptionCaps;

/* DemuxRemuxCorruptionParams structure */
typedef struct DemuxRemuxCorruptionParams_cdi
{
    uint8_t  value;
    uint8_t  startByte;
} DemuxRemuxCorruptionParams;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_REMUX_ADD_TPID,
             uint32_t *tpid);
*/
#define DEMUX_REMUX_ADD_TPID                      (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXRMX_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_REMUX_REMOVE_TPID,
             uint32_t *tpid);
*/
#define DEMUX_REMUX_REMOVE_TPID                   (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXRMX_BASE+1U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_REMUX_GET_CAPS,
             DemuxRemuxCaps *caps);
*/
#define DEMUX_REMUX_GET_CAPS                      (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXRMX_BASE+2U), DemuxRemuxCaps)

/* int ioctl(int fd,
             int request == DEMUX_REMUX_CONFIGURE,
             int mode);
*/

/* Obsolete:
   The following definition for ioctl DEMUX_REMUX_CONFIGURE
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DEMUX_REMUX_CONFIGURE                     (int)CDI_IOW_I(CDI_DEMUX_ID, (CDI_DEV_DMXRMX_BASE+3U))

/* int ioctl(int fd,
             int request == DEMUX_REMUX_RESET);
*/
#define DEMUX_REMUX_RESET                         (int)CDI_IO(CDI_DEMUX_ID, (CDI_DEV_DMXRMX_BASE+4U))

/* int ioctl(int fd,
             int request == DEMUX_REMUX_CONFIGURE_EX,
             int mode);
*/
#define DEMUX_REMUX_CONFIGURE_EX                  (int)CDI_IOW_I(CDI_DEMUX_ID, (CDI_DEV_DMXRMX_BASE+5U))

/* int ioctl(int fd,
             int request == DEMUX_REMUX_CORRUPTION_GET_CAPS,
             DemuxRemuxCorruptionCaps *caps);
*/
#define DEMUX_REMUX_CORRUPTION_GET_CAPS           (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXRMX_BASE+6U), DemuxRemuxCorruptionCaps)

/* int ioctl(int fd,
             int request == DEMUX_REMUX_CORRUPTION_SET_PARAMS,
             DemuxRemuxCorruptionParams *params);
*/
#define DEMUX_REMUX_CORRUPTION_SET_PARAMS         (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXRMX_BASE+7U), DemuxRemuxCorruptionParams)

/* int ioctl(int fd,
             int request == DEMUX_REMUX_CORRUPTION_START,
             uint32_t *tpid);
*/
#define DEMUX_REMUX_CORRUPTION_START              (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXRMX_BASE+8U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_REMUX_CORRUPTION_STOP,
             uint32_t *tpid);
*/
#define DEMUX_REMUX_CORRUPTION_STOP               (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXRMX_BASE+9U), uint32_t)

#endif
/* End of File. */
