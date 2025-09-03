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
CDI header file for the transcode output buffer device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_TRANSCODEOUTPUT_H__
#define __NDS_CDI_TRANSCODEOUTPUT_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <cdi_sys_types.h>
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
#ifndef _PTS_DEFINED_
#define _PTS_DEFINED_
typedef tag_PTS_do_not_use_in_client PTS;
#endif

#ifndef _DTS_DEFINED_
#define _DTS_DEFINED_
typedef tag_DTS_do_not_use_in_client DTS;
#endif

/* Capabilities Versions definitions. */
#define TRANSCODE_OUTPUT_CAP_V0    (0x00000001U)

/* Event definitions. */
#define TRANSCODE_OUTPUT_EVENT_DATA_DISCARDED                (0x00000001U)
#define TRANSCODE_OUTPUT_EVENT_HIGH_THRESHOLD_CROSSED        (0x00000002U)
#define TRANSCODE_OUTPUT_EVENT_METADATA_THRESHOLD_REACHED    (0x00000004U)
#define TRANSCODE_OUTPUT_EVENT_METADATA_OVERFLOW             (0x00000008U)

/* TranscodeOutputBufferChunk structure */
typedef struct TranscodeOutputBufferChunk_cdi
{
    off_t   offset;
    size_t  length;
    size_t  lengthAux;
} TranscodeOutputBufferChunk;

/* Accepted Data Type definitions. */
#define TRANSCODE_OUTPUT_DATA_TYPE_MPEG2TS    (0x00000001U)
#define TRANSCODE_OUTPUT_DATA_TYPE_ES         (0x00000002U)

/* Metadata Notification Flag definitions. */
#define TRANSCODE_OUTPUT_METADATA_EVENT_MPEG2TS_PTS    (0x00000001U)
#define TRANSCODE_OUTPUT_METADATA_EVENT_MPEG2TS_DTS    (0x00000002U)
#define TRANSCODE_OUTPUT_METADATA_EVENT_MPEG2TS_RAI    (0x00000004U)
#define TRANSCODE_OUTPUT_METADATA_EVENT_MPEG2TS_DIT    (0x00000008U)

/* TranscodeOutputDataTypeMPEG2TSCaps structure */
typedef struct TranscodeOutputDataTypeMPEG2TSCaps_cdi
{
    uint32_t  metadataEvents;
} TranscodeOutputDataTypeMPEG2TSCaps;

/* TranscodeOutputDataTypeMPEG2TSConfigure structure */
typedef struct TranscodeOutputDataTypeMPEG2TSConfigure_cdi
{
    uint32_t  metadataEvents;
} TranscodeOutputDataTypeMPEG2TSConfigure;

/* TranscodeOutputDataTypeMPEG2TSBlock structure */
typedef struct TranscodeOutputDataTypeMPEG2TSBlock_cdi
{
    uint32_t  metadataEvents;
    PTS       encodePTS;
    PTS       decodePTS;
    DTS       dts;
    uint32_t  streamID;
    uint32_t  streamType;
    uint32_t  tpid;
} TranscodeOutputDataTypeMPEG2TSBlock;

/* Metadata Notification Flag definitions. */
#define TRANSCODE_OUTPUT_METADATA_EVENT_ES_PTS                     (0x00000001U)
#define TRANSCODE_OUTPUT_METADATA_EVENT_ES_DTS                     (0x00000002U)
#define TRANSCODE_OUTPUT_METADATA_EVENT_ES_VIDEO_REF_FRAME         (0x00000004U)
#define TRANSCODE_OUTPUT_METADATA_EVENT_ES_DISCONTINUITY           (0x00000008U)
#define TRANSCODE_OUTPUT_METADATA_EVENT_ES_CODEC_DATA_AVAILABLE    (0x00000010U)
#define TRANSCODE_OUTPUT_METADATA_EVENT_ES_FRAME                   (0x00000020U)

/* TranscodeOutputDataTypeESCaps structure */
typedef struct TranscodeOutputDataTypeESCaps_cdi
{
    uint32_t  metadataEvents;
} TranscodeOutputDataTypeESCaps;

/* TranscodeOutputDataTypeESConfigure structure */
typedef struct TranscodeOutputDataTypeESConfigure_cdi
{
    uint32_t  metadataEvents;
} TranscodeOutputDataTypeESConfigure;

/* TranscodeOutputDataTypeESBlock structure */
typedef struct TranscodeOutputDataTypeESBlock_cdi
{
    uint32_t  metadataEvents;
    PTS       encodePTS;
    PTS       decodePTS;
    DTS       dts;
    uint32_t  codecDataType;
    union
    {
        uint8_t  reserved[64];
    } u;
} TranscodeOutputDataTypeESBlock;

/* TranscodeOutputCapsEx structure */
typedef struct TranscodeOutputCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} TranscodeOutputCapsEx;

/* Features definitions. */
#define TRANSCODE_OUTPUT_FEATURE_GET_DEVICE_INSTANCE    (0x00000001U)

/* TranscodeOutputCapsV0 structure */
typedef struct TranscodeOutputCapsV0_cdi
{
    uint32_t  features;
    uint8_t   numSourceConnections;
    size_t    lengthMax;
    uint32_t  dataTypes;
    uint16_t  numMetadataDataBlocksMax;
} TranscodeOutputCapsV0;

/* TranscodeOutputDataTypeCaps structure */
typedef struct TranscodeOutputDataTypeCaps_cdi
{
    uint32_t  dataType;
    union
    {
        TranscodeOutputDataTypeMPEG2TSCaps  mpeg2ts;
        TranscodeOutputDataTypeESCaps       es;
        uint8_t                             reserved[32];
    } u;
} TranscodeOutputDataTypeCaps;

/* TranscodeOutputAttach structure */
typedef struct TranscodeOutputAttach_cdi
{
    DeviceName  source;
    uint32_t    dataType;
} TranscodeOutputAttach;

/* TranscodeOutputMetadataConfigure structure */
typedef struct TranscodeOutputMetadataConfigure_cdi
{
    uint8_t   metadataDataBlockThreshold;
    uint32_t  dataType;
    union
    {
        TranscodeOutputDataTypeMPEG2TSConfigure  mpeg2ts;
        TranscodeOutputDataTypeESConfigure       es;
        uint8_t                                  reserved[32];
    } u;
} TranscodeOutputMetadataConfigure;

/* TranscodeOutputMetadataBlock structure */
typedef struct TranscodeOutputMetadataBlock_cdi
{
    uint8_t   byteOffset[8];
    uint32_t  dataType;
    union
    {
        TranscodeOutputDataTypeMPEG2TSBlock  mpeg2ts;
        TranscodeOutputDataTypeESBlock       es;
        uint8_t                              reserved[96];
    } u;
} TranscodeOutputMetadataBlock;

/* TranscodeOutputMetadataRead structure */
typedef struct TranscodeOutputMetadataRead_cdi
{
    uint32_t                      numDataBlocksToRead;
    TranscodeOutputMetadataBlock  *dataBlocks;
    uint32_t                      numDataBlocksReturned;
} TranscodeOutputMetadataRead;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == TRANSCODE_OUTPUT_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define TRANSCODE_OUTPUT_SUBSCRIBE_EVENTS             (int)CDI_IOW_I(CDI_ENCODERS_ID, (CDI_DEV_TRANSCODEOUTPUT_BASE+0U))

/* int ioctl(int fd,
             int request == TRANSCODE_OUTPUT_GET_EVENTS,
             int *events);
*/
#define TRANSCODE_OUTPUT_GET_EVENTS                   (int)CDI_IOR_I(CDI_ENCODERS_ID, (CDI_DEV_TRANSCODEOUTPUT_BASE+1U))

/* int ioctl(int fd,
             int request == TRANSCODE_OUTPUT_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define TRANSCODE_OUTPUT_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_ENCODERS_ID, (CDI_DEV_TRANSCODEOUTPUT_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == TRANSCODE_OUTPUT_GET_CAPS_EX,
             TranscodeOutputCapsEx *caps);
*/
#define TRANSCODE_OUTPUT_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_TRANSCODEOUTPUT_BASE+3U), TranscodeOutputCapsEx)

/* int ioctl(int fd,
             int request == TRANSCODE_OUTPUT_GET_CONNECTION_NAME,
             ConnectionName *name);
*/
#define TRANSCODE_OUTPUT_GET_CONNECTION_NAME          (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_TRANSCODEOUTPUT_BASE+4U), ConnectionName)

/* int ioctl(int fd,
             int request == TRANSCODE_OUTPUT_GET_DATA_TYPE_CAPS,
             TranscodeOutputDataTypeCaps *arg);
*/
#define TRANSCODE_OUTPUT_GET_DATA_TYPE_CAPS           (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_TRANSCODEOUTPUT_BASE+5U), TranscodeOutputDataTypeCaps)

/* int ioctl(int fd,
             int request == TRANSCODE_OUTPUT_ATTACH_SOURCE,
             TranscodeOutputAttach *arg);
*/
#define TRANSCODE_OUTPUT_ATTACH_SOURCE                (int)CDI_IOW_T(CDI_ENCODERS_ID, (CDI_DEV_TRANSCODEOUTPUT_BASE+6U), TranscodeOutputAttach)

/* int ioctl(int fd,
             int request == TRANSCODE_OUTPUT_SET_BUFFER_SIZE,
             size_t *length);
*/
#define TRANSCODE_OUTPUT_SET_BUFFER_SIZE              (int)CDI_IOW_T(CDI_ENCODERS_ID, (CDI_DEV_TRANSCODEOUTPUT_BASE+7U), size_t)

/* int ioctl(int fd,
             int request == TRANSCODE_OUTPUT_SET_HIGH_THRESHOLD,
             size_t *threshold);
*/
#define TRANSCODE_OUTPUT_SET_HIGH_THRESHOLD           (int)CDI_IOW_T(CDI_ENCODERS_ID, (CDI_DEV_TRANSCODEOUTPUT_BASE+8U), size_t)

/* int ioctl(int fd,
             int request == TRANSCODE_OUTPUT_NEXT_CHUNK,
             TranscodeOutputBufferChunk *params);
*/
#define TRANSCODE_OUTPUT_NEXT_CHUNK                   (int)CDI_IOR_T(CDI_ENCODERS_ID, (CDI_DEV_TRANSCODEOUTPUT_BASE+9U), TranscodeOutputBufferChunk)

/* int ioctl(int fd,
             int request == TRANSCODE_OUTPUT_RELEASE_CHUNK,
             size_t *numBytes);
*/
#define TRANSCODE_OUTPUT_RELEASE_CHUNK                (int)CDI_IOW_T(CDI_ENCODERS_ID, (CDI_DEV_TRANSCODEOUTPUT_BASE+10U), size_t)

/* int ioctl(int fd,
             int request == TRANSCODE_OUTPUT_METADATA_CONFIGURE,
             TranscodeOutputMetadataConfigure *arg);
*/
#define TRANSCODE_OUTPUT_METADATA_CONFIGURE           (int)CDI_IOW_T(CDI_ENCODERS_ID, (CDI_DEV_TRANSCODEOUTPUT_BASE+11U), TranscodeOutputMetadataConfigure)

/* int ioctl(int fd,
             int request == TRANSCODE_OUTPUT_METADATA_READ,
             TranscodeOutputMetadataRead *arg);
*/
#define TRANSCODE_OUTPUT_METADATA_READ                (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_TRANSCODEOUTPUT_BASE+12U), TranscodeOutputMetadataRead)

/* int ioctl(int fd,
             int request == TRANSCODE_OUTPUT_FLUSH);
*/
#define TRANSCODE_OUTPUT_FLUSH                        (int)CDI_IO(CDI_ENCODERS_ID, (CDI_DEV_TRANSCODEOUTPUT_BASE+13U))

/* int ioctl(int fd,
             int request == TRANSCODE_OUTPUT_GET_DEVICE_INSTANCE,
             DeviceInstance *deviceInstance);
*/
#define TRANSCODE_OUTPUT_GET_DEVICE_INSTANCE          (int)CDI_IOR_T(CDI_ENCODERS_ID, (CDI_DEV_TRANSCODEOUTPUT_BASE+14U), DeviceInstance)

#endif
/* End of File. */
