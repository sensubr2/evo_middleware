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
CDI header file for the demux rasp indexer device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_RASPDEMUXRASPINDEXER_H__
#define __NDS_CDI_RASPDEMUXRASPINDEXER_H__

/* THIS DEVICE HAS BEEN OBSOLETED, as of CDI [version 2] Issue 7.

 All definitions within this file are obsolete.
*/

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <rasp_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* RASP Indexer Notification Fields definitions. */

/* Obsolete:
   The following definitions for RASP Indexer Notification Fields (DEMUX_RASP_INDEXER_TPID_*)
   are obsolete as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DEMUX_RASP_INDEXER_TPID_IFRAME_START      (0x00000001U)
#define DEMUX_RASP_INDEXER_TPID_PFRAME_START      (0x00000002U)
#define DEMUX_RASP_INDEXER_TPID_BFRAME_START      (0x00000004U)
#define DEMUX_RASP_INDEXER_TPID_IDRFRAME_START    (0x00000008U)
#define DEMUX_RASP_INDEXER_TPID_IFIELD_START      (0x00000100U)
#define DEMUX_RASP_INDEXER_TPID_PFIELD_START      (0x00000200U)
#define DEMUX_RASP_INDEXER_TPID_BFIELD_START      (0x00000400U)
#define DEMUX_RASP_INDEXER_TPID_IDRFIELD_START    (0x00000800U)
#define DEMUX_RASP_INDEXER_TPID_SEQUENCE_START    (0x00010000U)

/* DemuxRaspIndexerCaps structure */

/* Obsolete:
   The following definition for DemuxRaspIndexerCaps is obsolete
   as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DemuxRaspIndexerCaps_cdi
{
    uint32_t  raspIndexingEvents;
    uint32_t  clockRate;
    uint16_t  numConnections;
    uint16_t  numRaspDataBlocks;
    uint16_t  numTPMasks;
    uint8_t   functionalityMask;
} DemuxRaspIndexerCaps;

/* DemuxRaspIndexerDataBlock structure */

/* Obsolete:
   The following definition for DemuxRaspIndexerDataBlock is obsolete
   as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DemuxRaspIndexerDataBlock_cdi
{
    uint32_t  eventDescriptor;
    uint32_t  tpid;
    uint8_t   packetNumber[8];
    uint32_t  timer;
} DemuxRaspIndexerDataBlock;

/* DemuxRaspIndexerRead structure */

/* Obsolete:
   The following definition for DemuxRaspIndexerRead is obsolete
   as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DemuxRaspIndexerRead_cdi
{
    uint32_t                   numDataBlocksToRead;
    DemuxRaspIndexerDataBlock  *dataBlocks;
    uint32_t                   numDataBlocksReturned;
} DemuxRaspIndexerRead;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_RASP_INDEXER_GET_CAPS,
             DemuxRaspIndexerCaps *caps);
*/

/* Obsolete:
   The following definition for ioctl DEMUX_RASP_INDEXER_GET_CAPS
   is obsolete as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DEMUX_RASP_INDEXER_GET_CAPS         (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXRASPIDX_BASE+0U), DemuxRaspIndexerCaps)

/* int ioctl(int fd,
             int request == DEMUX_RASP_INDEXER_READ,
             DemuxRaspIndexerRead *arg);
*/

/* Obsolete:
   The following definition for ioctl DEMUX_RASP_INDEXER_READ
   is obsolete as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DEMUX_RASP_INDEXER_READ             (int)CDI_IORW_T(CDI_DEMUX_ID, (CDI_DEV_DMXRASPIDX_BASE+1U), DemuxRaspIndexerRead)

#endif
/* End of File. */
