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
CDI header file for the demux chunkinput device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_DEMUXCHUNKINPUT_H__
#define __NDS_CDI_DEMUXCHUNKINPUT_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>
#include <cdi_sys_types.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define DEMUX_CHUNKINPUT_CAP_V0    (0x00000001U)
#define DEMUX_CHUNKINPUT_CAP_V1    (0x00000002U)
#define DEMUX_CHUNKINPUT_CAP_V2    (0x00000004U)
#define DEMUX_CHUNKINPUT_CAP_V3    (0x00000008U)
#define DEMUX_CHUNKINPUT_CAP_V4    (0x00000010U)

/* DemuxChunkDescriptor structure */

/* Obsolete:
   The following definition for DemuxChunkDescriptor is obsolete
   as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DemuxChunkDescriptor_cdi
{
    void      *ptr;
    size_t    length;
    uint32_t  chunkID;
} DemuxChunkDescriptor;

/* Command Types definitions. */
#define DEMUX_CHUNKINPUT_CMD_DATA                       (0x00000000U)
#define DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_STREAM       (0x00000001U)
#define DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_REVERSE      (0x00000002U)
#define DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_SPLICE_EX    (0x00000008U)
#define DEMUX_CHUNKINPUT_CMD_DATA_EX                    (0x00000010U)
/* Obsolete:
	The following definition for DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_SPLICE is obsolete
	as of CDI [version 2] Issue 16.
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_SPLICE       (0x00000004U)

/* TPID Monitor Notification Flags definitions. */
#define DEMUX_CHUNKINPUT_CHUNK_FIRST_PTS_INDICATOR            (0x00000001U)
#define DEMUX_CHUNKINPUT_CHUNK_PTS_DISCONTINUITY_INDICATOR    (0x00000002U)

/* Extended Data Chunk Type Identifier definitions. */
#define DEMUX_CHUNKINPUT_DATA_EX_CHUNK_TYPE_TS             (0x00000001U)
#define DEMUX_CHUNKINPUT_DATA_EX_CHUNK_TYPE_PES_HDR        (0x00000002U)
#define DEMUX_CHUNKINPUT_DATA_EX_CHUNK_TYPE_PES_PAYLOAD    (0x00000004U)

/* Data Chunk PES Flag definitions. */
#define DEMUX_CHUNKINPUT_CHUNK_TYPE_PES_FLAG_START_FRAME_INDICATOR    (0x00000001U)
#define DEMUX_CHUNKINPUT_CHUNK_TYPE_PES_FLAG_END_FRAME_INDICATOR      (0x00000002U)
#define DEMUX_CHUNKINPUT_CHUNK_TYPE_PES_FLAG_SEQUENCE_DATA            (0x00000004U)

/* Pacing Clock Timestamp definitions. */
#define DEMUX_CHUNKINPUT_TSP_TIMESTAMP_BLURAY    (0x00000001U)
#define DEMUX_CHUNKINPUT_TSP_TIMESTAMP_DLNA      (0x00000002U)

typedef DemuxChunkDescriptor DemuxChunkReady;

/* DemuxChunkinputCapsEx structure */
typedef struct DemuxChunkinputCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} DemuxChunkinputCapsEx;

/* DemuxChunkinputCaps structure */

/* Obsolete:
   The following definition for DemuxChunkinputCaps is obsolete
   as of CDI [version 2] Issue 6.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DemuxChunkinputCaps_cdi
{
    uint32_t  numChunkQueueEntriesMax;
    uint32_t  chunkStartAlignment;
    uint32_t  bufferFlags;
} DemuxChunkinputCaps;

typedef DemuxChunkinputCaps DemuxChunkinputCapsV0;

/* Demux ChunkInput Feature definitions. */
#define DEMUX_CHUNKINPUT_FEATURE_TPID_MONITORING        (0x00000002U)
#define DEMUX_CHUNKINPUT_FEATURE_INCOMPLETE_PACKETS     (0x00000004U)
#define DEMUX_CHUNKINPUT_FEATURE_GET_DEVICE_INSTANCE    (0x00000008U)
#define DEMUX_CHUNKINPUT_FEATURE_EXTERNAL_BUFFER        (0x00000010U)
#define DEMUX_CHUNKINPUT_FEATURE_SET_TS_MODE            (0x00000020U)
#define DEMUX_CHUNKINPUT_FEATURE_TSP_CONFIGURE          (0x00000040U)
/* Obsolete:
	The following definition for DEMUX_CHUNKINPUT_FEATURE_CHUNK_LIST is obsolete
	as of CDI [version 2] Issue 7.
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define DEMUX_CHUNKINPUT_FEATURE_CHUNK_LIST             (0x00000001U)

/* DemuxChunkinputCapsV1 structure */

/* Obsolete:
   The following definition for DemuxChunkinputCapsV1 is obsolete
   as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DemuxChunkinputCapsV1_cdi
{
    uint32_t  numChunkQueueEntriesMax;
    uint32_t  chunkStartAlignment;
    uint32_t  features;
} DemuxChunkinputCapsV1;

/* DemuxChunkinputCapsV2 structure */

/* Obsolete:
   The following definition for DemuxChunkinputCapsV2 is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DemuxChunkinputCapsV2_cdi
{
    uint32_t  numChunkQueueEntriesMax;
    uint32_t  chunkStartAlignment;
    uint32_t  features;
    uint32_t  commands;
} DemuxChunkinputCapsV2;

#ifndef _PTS_DEFINED_
#define _PTS_DEFINED_
typedef tag_PTS_do_not_use_in_client PTS;
#endif

/* DemuxChunkinputCapsV3 structure */

/* Obsolete:
   The following definition for DemuxChunkinputCapsV3 is obsolete
   as of CDI [version 2] Issue 21.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DemuxChunkinputCapsV3_cdi
{
    uint32_t  numChunkQueueEntriesMax;
    uint32_t  chunkStartAlignment;
    uint32_t  features;
    uint32_t  commands;
    size_t    reverseInjectionSizeMax;
    uint16_t  numTpidMonitorDataBlocks;
    uint8_t   numTpidsMonitoredMax;
    PTS       ptsDiscontinuityThreshold;
} DemuxChunkinputCapsV3;

/* DemuxChunkinputCapsV4 structure */
typedef struct DemuxChunkinputCapsV4_cdi
{
    uint32_t  numChunkQueueEntriesMax;
    uint32_t  chunkStartAlignment;
    uint32_t  features;
    uint32_t  commands;
    size_t    reverseInjectionSizeMax;
    uint16_t  numTpidMonitorDataBlocks;
    uint8_t   numTpidsMonitoredMax;
    PTS       ptsDiscontinuityThreshold;
    uint32_t  bufferSizeMax;
} DemuxChunkinputCapsV4;

/* DemuxChunkListReady structure */

/* Obsolete:
   The following definition for DemuxChunkListReady is obsolete
   as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DemuxChunkListReady_cdi
{
    uint32_t              numChunks;
    DemuxChunkDescriptor  *chunks;
} DemuxChunkListReady;

/* Splice Stream Source definitions. */
#define DEMUX_CHUNKINPUT_SPLICE_SRC_TUNER           (0x00000001U)
#define DEMUX_CHUNKINPUT_SPLICE_SRC_INPUT_BUFFER    (0x00000002U)

/* Splice Flags definitions. */
#define DEMUX_CHUNKINPUT_SPLICE_FLAG_SMOOTH_REVERSE    (0x00000001U)

/* Splice Validity definitions. */
#define DEMUX_CHUNKINPUT_SPLICE_VALID_STREAM_PTS             (0x00000001U)
#define DEMUX_CHUNKINPUT_SPLICE_VALID_OFFSET_FROM_LIVEPCR    (0x00000002U)

/* DemuxChunkSpliceInfo structure */
typedef struct DemuxChunkSpliceInfo_cdi
{
    uint32_t  flagsBitmask;
    uint32_t  validityBitmask;
    uint32_t  prevStreamSrc;
    PTS       prevStreamFirstPTSToBeDiscarded;
    uint32_t  nextStreamSrc;
    PTS       nextStreamFirstPTSToBeDisplayed;
    PTS       offsetFromLivePCR;
    void      *tpids;
    size_t    tpidsLength;
} DemuxChunkSpliceInfo;

/* DemuxChunkDataExDescriptor structure */
typedef struct DemuxChunkDataExDescriptor_cdi
{
    uint32_t        chunkType;
    DeviceInstance  deviceInstance;
    void            *ptr;
    size_t          length;
    union
    {
        struct
        {
            uint32_t  flags;
            uint8_t   streamId;
        } pes;
        uint8_t  reserved[8];
    } u;
} DemuxChunkDataExDescriptor;

/* DemuxChunkDescriptorEx structure */
typedef struct DemuxChunkDescriptorEx_cdi
{
    uint32_t  chunkID;
    uint32_t  command;
    void      *ptr;
    size_t    length;
} DemuxChunkDescriptorEx;

/* DemuxChunkListReadyEx structure */
typedef struct DemuxChunkListReadyEx_cdi
{
    uint32_t                chunkListID;
    uint32_t                numChunks;
    DemuxChunkDescriptorEx  *chunks;
} DemuxChunkListReadyEx;

/* DemuxTPIDMonitorConfigure structure */
typedef struct DemuxTPIDMonitorConfigure_cdi
{
    uint8_t   tpidMonitorEvents;
    uint8_t   dataBlockThreshold;
    uint8_t   numTpids;
    uint32_t  *tpids;
} DemuxTPIDMonitorConfigure;

/* DemuxTPIDMonitorDataBlock structure */
typedef struct DemuxTPIDMonitorDataBlock_cdi
{
    uint32_t  eventDescriptor;
    uint32_t  tpid;
    uint32_t  chunkListID;
    uint32_t  data[2];
} DemuxTPIDMonitorDataBlock;

/* DemuxTPIDMonitorRead structure */
typedef struct DemuxTPIDMonitorRead_cdi
{
    uint32_t                   numDataBlocksToRead;
    DemuxTPIDMonitorDataBlock  *dataBlocks;
    uint32_t                   numDataBlocksReturned;
} DemuxTPIDMonitorRead;

/* Transport Packet Size definitions. */
#define DEMUX_CHUNKINPUT_TSP_SIZE_188    (0x01U)
#define DEMUX_CHUNKINPUT_TSP_SIZE_192    (0x02U)

/* DemuxChunkinputTSPConfigure structure */
typedef struct DemuxChunkinputTSPConfigure_cdi
{
    uint8_t   tspSize;
    uint8_t   timestampControl;
    uint32_t  pacingClockTimestamp;
} DemuxChunkinputTSPConfigure;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_CHUNKINPUT_FLUSH_QUEUE);
*/
#define DEMUX_CHUNKINPUT_FLUSH_QUEUE                    (int)CDI_IO(CDI_DEMUX_ID, (CDI_DEV_DMXCHINP_BASE+0U))

/* int ioctl(int fd,
             int request == DEMUX_CHUNKINPUT_GET_STATUS,
             uint32_t *chunkID);
*/
#define DEMUX_CHUNKINPUT_GET_STATUS                     (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXCHINP_BASE+1U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_CHUNKINPUT_CHUNK_READY,
             DemuxChunkReady *chunk);
*/

/* Obsolete:
   The following definition for ioctl DEMUX_CHUNKINPUT_CHUNK_READY
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DEMUX_CHUNKINPUT_CHUNK_READY                    (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCHINP_BASE+2U), DemuxChunkReady)

/* int ioctl(int fd,
             int request == DEMUX_CHUNKINPUT_GET_CAPS,
             DemuxChunkinputCaps *caps);
*/

/* Obsolete:
   The following definition for ioctl DEMUX_CHUNKINPUT_GET_CAPS
   is obsolete as of CDI [version 2] Issue 6.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DEMUX_CHUNKINPUT_GET_CAPS                       (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXCHINP_BASE+3U), DemuxChunkinputCaps)

/* int ioctl(int fd,
             int request == DEMUX_CHUNKINPUT_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define DEMUX_CHUNKINPUT_GET_CAPS_EX_VERSIONS           (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXCHINP_BASE+4U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_CHUNKINPUT_GET_CAPS_EX,
             DemuxChunkinputCapsEx *arg);
*/
#define DEMUX_CHUNKINPUT_GET_CAPS_EX                    (int)CDI_IORW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCHINP_BASE+5U), DemuxChunkinputCapsEx)

/* int ioctl(int fd,
             int request == DEMUX_CHUNKINPUT_CHUNK_LIST_READY,
             DemuxChunkListReady *chunks);
*/

/* Obsolete:
   The following definition for ioctl DEMUX_CHUNKINPUT_CHUNK_LIST_READY
   is obsolete as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DEMUX_CHUNKINPUT_CHUNK_LIST_READY               (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCHINP_BASE+6U), DemuxChunkListReady)

/* int ioctl(int fd,
             int request == DEMUX_CHUNKINPUT_CHUNK_LIST_READY_EX,
             DemuxChunkListReadyEx *chunks);
*/
#define DEMUX_CHUNKINPUT_CHUNK_LIST_READY_EX            (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCHINP_BASE+7U), DemuxChunkListReadyEx)

/* int ioctl(int fd,
             int request == DEMUX_CHUNKINPUT_TPIDMONITOR_CONFIGURE,
             DemuxTPIDMonitorConfigure *arg);
*/
#define DEMUX_CHUNKINPUT_TPIDMONITOR_CONFIGURE          (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCHINP_BASE+8U), DemuxTPIDMonitorConfigure)

/* int ioctl(int fd,
             int request == DEMUX_CHUNKINPUT_TPIDMONITOR_READ,
             DemuxTPIDMonitorRead *arg);
*/
#define DEMUX_CHUNKINPUT_TPIDMONITOR_READ               (int)CDI_IORW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCHINP_BASE+9U), DemuxTPIDMonitorRead)

/* int ioctl(int fd,
             int request == DEMUX_CHUNKINPUT_GET_DEVICE_INSTANCE,
             DeviceInstance *deviceInstance);
*/
#define DEMUX_CHUNKINPUT_GET_DEVICE_INSTANCE            (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXCHINP_BASE+10U), DeviceInstance)

/* int ioctl(int fd,
             int request == DEMUX_CHUNKINPUT_GET_CMD_DATA_EX_CAPS,
             uint32_t *chunkTypes);
*/
#define DEMUX_CHUNKINPUT_GET_CMD_DATA_EX_CAPS           (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXCHINP_BASE+11U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_CHUNKINPUT_ENABLE_EXTERNAL_BUFFER);
*/
#define DEMUX_CHUNKINPUT_ENABLE_EXTERNAL_BUFFER         (int)CDI_IO(CDI_DEMUX_ID, (CDI_DEV_DMXCHINP_BASE+12U))

/* int ioctl(int fd,
             int request == DEMUX_CHUNKINPUT_GET_TSP_TIMESTAMP_CAPS,
             uint32_t *timestampCaps);
*/
#define DEMUX_CHUNKINPUT_GET_TSP_TIMESTAMP_CAPS         (int)CDI_IOR_T(CDI_DEMUX_ID, (CDI_DEV_DMXCHINP_BASE+13U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_CHUNKINPUT_TSP_CONFIGURE,
             DemuxChunkinputTSPConfigure *arg);
*/
#define DEMUX_CHUNKINPUT_TSP_CONFIGURE                  (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_DMXCHINP_BASE+14U), DemuxChunkinputTSPConfigure)

#endif
/* End of File. */
