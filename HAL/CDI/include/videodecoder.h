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
CDI header file for the video decoder device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_VIDEODECODER_H__
#define __NDS_CDI_VIDEODECODER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>
#include <cdi_sys_types.h>

/* Definitions and types. */
/* VideoDecoder EncodedFormat definitions. */
#define VIDEO_DECODER_ENCODED_FORMAT_MPEG1         (0x00000001U)
#define VIDEO_DECODER_ENCODED_FORMAT_MPEG2         (0x00000002U)
#define VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC     (0x00000004U)
#define VIDEO_DECODER_ENCODED_FORMAT_VC1           (0x00000008U)
#define VIDEO_DECODER_ENCODED_FORMAT_MPEG4_P2      (0x00000010U)
#define VIDEO_DECODER_ENCODED_FORMAT_SO_SPARK      (0x00000020U)
#define VIDEO_DECODER_ENCODED_FORMAT_ON2_VP6       (0x00000040U)
#define VIDEO_DECODER_ENCODED_FORMAT_ON2_VP8       (0x00000080U)
#define VIDEO_DECODER_ENCODED_FORMAT_MS_WMV7       (0x00000100U)
#define VIDEO_DECODER_ENCODED_FORMAT_MS_WMV8       (0x00000200U)
#define VIDEO_DECODER_ENCODED_FORMAT_MPEGH_HEVC    (0x00000400U)
#define VIDEO_DECODER_ENCODED_FORMAT_VP9           (0x00000800U)
#define VIDEO_DECODER_ENCODED_FORMAT_YUV422        (0x00010000U)
#define VIDEO_DECODER_ENCODED_FORMAT_YUV420        (0x00020000U)
#define VIDEO_DECODER_ENCODED_FORMAT_RESERVED_1    (0x10000000U)

/* VideoDecoder Pipeline mode definitions. */
#define VIDEO_DECODER_PIPELINE_MODE_SECURE        (0x00000001U)
#define VIDEO_DECODER_PIPELINE_MODE_NON_SECURE    (0x00000002U)

/* VideoDecoder Output memory regions definitions. */
#define VIDEO_DECODER_APPLICATION_USE_SECURE        (0x00000001U)
#define VIDEO_DECODER_APPLICATION_USE_NON_SECURE    (0x00000002U)

/* VideoDecoder Data Injection mode definitions. */
#define VIDEO_DECODER_INJECTION_MODE_SECURE        (0x00000001U)
#define VIDEO_DECODER_INJECTION_MODE_NON_SECURE    (0x00000002U)

/* Video Packet Type flags definitions. */
#define VIDEO_PACKET_TYPE_PES_FLAG_START_FRAME_INDICATOR    (0x00000001U)
#define VIDEO_PACKET_TYPE_PES_FLAG_END_FRAME_INDICATOR      (0x00000002U)
#define VIDEO_PACKET_TYPE_PES_FLAG_SEQUENCE_DATA            (0x00000004U)

/* VideoDecoder Skip definitions. */
#define VIDEO_DECODER_SKIP_NONE    (0x00000001U)
#define VIDEO_DECODER_SKIP_B       (0x00000002U)
#define VIDEO_DECODER_SKIP_P       (0x00000004U)
#define VIDEO_DECODER_SKIP_AUTO    (0x00000008U)

/* VideoDecoder Event definitions. */
#define VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR      (0x00000001U)
#define VIDEO_DECODER_EVENT_LOW_THRESHOLD_CROSSED    (0x00000002U)
#define VIDEO_DECODER_EVENT_FRAME_PRESENTED          (0x00000004U)
#define VIDEO_DECODER_EVENT_PARAMETER_CHANGE         (0x00000008U)
#define VIDEO_DECODER_EVENT_MAX_SPEED_REACHED        (0x00000010U)
#define VIDEO_DECODER_EVENT_USER_DATA_AVAILABLE      (0x00000040U)
#define VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT      (0x00000080U)
#define VIDEO_DECODER_EVENT_FRAME_DECODED            (0x00000100U)
/* Obsolete:
	The following definition for VIDEO_DECODER_EVENT_CC_AVAILABLE is obsolete
	as of CDI [version 2] Issue 5.
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define VIDEO_DECODER_EVENT_CC_AVAILABLE             (0x00000020U)

/* VideoDecoder CapVersion definitions. */
#define VIDEO_DECODER_CAP_V0    (0x00000001U)
#define VIDEO_DECODER_CAP_V1    (0x00000002U)
#define VIDEO_DECODER_CAP_V2    (0x00000004U)
#define VIDEO_DECODER_CAP_V3    (0x00000008U)
#define VIDEO_DECODER_CAP_V4    (0x00000010U)
#define VIDEO_DECODER_CAP_V5    (0x00000020U)

/* VideoDecoder Input definitions. */
#define VIDEO_DECODER_INPUT_DEMUX     (0x00000001U)
#define VIDEO_DECODER_INPUT_MEMORY    (0x00000002U)
#define VIDEO_DECODER_INPUT_DEVICE    (0x00000004U)

/* MPEG1 Codec Profiles definitions. */
#define VIDEO_DECODER_CODEC_PROF_MPEG1_CPB    (0x00000001U)

/* MPEG1 Codec Levels definitions. */
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG1_CPB    (0x00000001U)

/* MPEG2 Codec Profiles definitions. */
#define VIDEO_DECODER_CODEC_PROF_MPEG2_SP            (0x00000001U)
#define VIDEO_DECODER_CODEC_PROF_MPEG2_MP            (0x00000002U)
#define VIDEO_DECODER_CODEC_PROF_MPEG2_422P          (0x00000004U)
#define VIDEO_DECODER_CODEC_PROF_MPEG2_SNR           (0x00000008U)
#define VIDEO_DECODER_CODEC_PROF_MPEG2_SP_SPATIAL    (0x00000010U)
#define VIDEO_DECODER_CODEC_PROF_MPEG2_HP            (0x00000020U)

/* MPEG2 Codec Levels definitions. */
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG2_LL      (0x00000001U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG2_ML      (0x00000002U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG2_H_14    (0x00000004U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG2_HL      (0x00000008U)

/* MPEG4 AVC Codec Profiles definitions. */
#define VIDEO_DECODER_CODEC_PROF_MPEG4_AVC_CBP       (0x00000001U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_AVC_BP        (0x00000002U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_AVC_XP        (0x00000004U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_AVC_MP        (0x00000008U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_AVC_HiP       (0x00000010U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_AVC_Hi10P     (0x00000020U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_AVC_Hi422P    (0x00000040U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_AVC_Hi444P    (0x00000080U)

/* MPEG4 AVC Codec Levels definitions. */
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_AVC_L1      (0x00000001U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_AVC_L1b     (0x00000002U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_AVC_L1_1    (0x00000004U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_AVC_L1_2    (0x00000008U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_AVC_L1_3    (0x00000010U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_AVC_L2      (0x00000020U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_AVC_L2_1    (0x00000040U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_AVC_L2_2    (0x00000080U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_AVC_L3      (0x00000100U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_AVC_L3_1    (0x00000200U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_AVC_L3_2    (0x00000400U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_AVC_L4      (0x00000800U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_AVC_L4_1    (0x00001000U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_AVC_L4_2    (0x00002000U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_AVC_L5      (0x00004000U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_AVC_L5_1    (0x00008000U)

/* VC1 Codec Profiles definitions. */
#define VIDEO_DECODER_CODEC_PROF_VC1_SP          (0x00000001U)
#define VIDEO_DECODER_CODEC_PROF_VC1_MP          (0x00000002U)
#define VIDEO_DECODER_CODEC_PROF_VC1_AP          (0x00000004U)
#define VIDEO_DECODER_CODEC_PROF_VC1_SP_RP227    (0x00000008U)
#define VIDEO_DECODER_CODEC_PROF_VC1_MP_RP227    (0x00000010U)
#define VIDEO_DECODER_CODEC_PROF_VC1_AP_RP227    (0x00000020U)

/* VC1 Codec Levels definitions. */
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VC1_LL    (0x00000001U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VC1_ML    (0x00000002U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VC1_HL    (0x00000004U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VC1_L0    (0x00000008U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VC1_L1    (0x00000010U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VC1_L2    (0x00000020U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VC1_L3    (0x00000040U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VC1_L4    (0x00000080U)

/* MPEG4 Part 2 Codec Profiles definitions. */
#define VIDEO_DECODER_CODEC_PROF_MPEG4_P2_SP           (0x00000001U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_P2_ARTSP        (0x00000002U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_P2_SSP          (0x00000004U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_P2_CP           (0x00000008U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_P2_ACP          (0x00000010U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_P2_CSP          (0x00000020U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_P2_MP           (0x00000040U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_P2_ACEP         (0x00000080U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_P2_N_BIT        (0x00000100U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_P2_SP_STUDIO    (0x00000200U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_P2_CP_STUDIO    (0x00000400U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_P2_ASP          (0x00000800U)
#define VIDEO_DECODER_CODEC_PROF_MPEG4_P2_FGSP         (0x00001000U)

/* MPEG4 Part 2 Codec Levels definitions. */
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_P2_L0    (0x00000001U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_P2_L1    (0x00000002U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_P2_L2    (0x00000004U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_P2_L3    (0x00000008U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_P2_L4    (0x00000010U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEG4_P2_L5    (0x00000020U)

/* ON2 VP6 Codec Profiles definitions. */
#define VIDEO_DECODER_CODEC_PROF_ON2_VP6_SP         (0x00000001U)
#define VIDEO_DECODER_CODEC_PROF_ON2_VP6_GENERAL    (0x00000002U)
#define VIDEO_DECODER_CODEC_PROF_ON2_VP6_AP         (0x00000004U)
#define VIDEO_DECODER_CODEC_PROF_ON2_VP6_HSP        (0x00000008U)

/* ON2 VP6 Codec Levels definitions. */
#define VIDEO_DECODER_CODEC_PROF_LEVEL_ON2_VP6_SUP    (0x00000001U)

/* MPEGH-HEVC Codec Profile definitions. */
#define VIDEO_DECODER_CODEC_PROF_MPEGH_HEVC_MP          (0x00000001U)
#define VIDEO_DECODER_CODEC_PROF_MPEGH_HEVC_MP10        (0x00000002U)
#define VIDEO_DECODER_CODEC_PROF_MPEGH_HEVC_MP_STILL    (0x00000004U)

/* MPEGH-HEVC Codec Level definitions. */
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L1      (0x00000001U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L2      (0x00000002U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L2_1    (0x00000004U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L3      (0x00000008U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L3_1    (0x00000010U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L4      (0x00000020U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L4_1    (0x00000040U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L5      (0x00000080U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L5_1    (0x00000100U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L5_2    (0x00000200U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L6      (0x00000400U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L6_1    (0x00000800U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L6_2    (0x00001000U)

/* Google VP9 Codec Profile definitions. */
#define VIDEO_DECODER_CODEC_PROF_VP9_PROFILE0    (0x00000001U)

/* Google VP9 Codec Level definitions. */
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VP9_L1      (0x00000001U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VP9_L1_1    (0x00000002U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VP9_L2      (0x00000004U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VP9_L2_1    (0x00000008U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VP9_L3      (0x00000010U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VP9_L3_1    (0x00000020U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VP9_L4      (0x00000040U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VP9_L4_1    (0x00000080U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VP9_L5      (0x00000100U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VP9_L5_1    (0x00000200U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VP9_L5_2    (0x00000400U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VP9_L6      (0x00000800U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VP9_L6_1    (0x00001000U)
#define VIDEO_DECODER_CODEC_PROF_LEVEL_VP9_L6_2    (0x00002000U)

/* Stream Mode definitions. */
#define VIDEO_DECODER_STREAM_MODE_SMOOTH_FORWARD    (0x00000001U)
#define VIDEO_DECODER_STREAM_MODE_SMOOTH_REVERSE    (0x00000002U)
#define VIDEO_DECODER_STREAM_MODE_IFRAME            (0x00000004U)

/* I-Frame Injection Mode definitions. */
#define VIDEO_DECODER_IFRAME_INJECTION_MODE_EXACT        (0x00000001U)
#define VIDEO_DECODER_IFRAME_INJECTION_MODE_NON_EXACT    (0x00000002U)

/* Video Frame Rate definitions. */
#define VIDEO_DECODER_FRAME_RATE_23_976    (1U)
#define VIDEO_DECODER_FRAME_RATE_24        (2U)
#define VIDEO_DECODER_FRAME_RATE_25        (3U)
#define VIDEO_DECODER_FRAME_RATE_29_97     (4U)
#define VIDEO_DECODER_FRAME_RATE_30        (5U)
#define VIDEO_DECODER_FRAME_RATE_50        (6U)
#define VIDEO_DECODER_FRAME_RATE_59_94     (7U)
#define VIDEO_DECODER_FRAME_RATE_60        (8U)
#define VIDEO_DECODER_FRAME_RATE_7_493     (9U)
#define VIDEO_DECODER_FRAME_RATE_10        (10U)
#define VIDEO_DECODER_FRAME_RATE_11_988    (11U)
#define VIDEO_DECODER_FRAME_RATE_12        (12U)
#define VIDEO_DECODER_FRAME_RATE_12_5      (13U)
#define VIDEO_DECODER_FRAME_RATE_14_985    (14U)
#define VIDEO_DECODER_FRAME_RATE_15        (15U)
#define VIDEO_DECODER_FRAME_RATE_20        (16U)

/* Frame Packing Flag definitions. */
#define VIDEO_DECODER_FRAMEPACK_FLAGS_ARRANGEMENT_CANCEL    (0x00000001U)
#define VIDEO_DECODER_FRAMEPACK_FLAGS_QUINCUNX_SAMPLING     (0x00000002U)

/* Frame Packing Arrangement Type definitions. */
#define VIDEO_DECODER_FRAMEPACKARRANGEMENT_CHECKERBOARD           (0U)
#define VIDEO_DECODER_FRAMEPACKARRANGEMENT_COLUMN_INTERLEAVE      (1U)
#define VIDEO_DECODER_FRAMEPACKARRANGEMENT_ROW_INTERLEAVE         (2U)
#define VIDEO_DECODER_FRAMEPACKARRANGEMENT_SIDE_BY_SIDE           (3U)
#define VIDEO_DECODER_FRAMEPACKARRANGEMENT_TOP_BOTTOM             (4U)
#define VIDEO_DECODER_FRAMEPACKARRANGEMENT_TEMPORAL_INTERLEAVE    (5U)

/* Video Info Present Definitions definitions. */
#define VIDEO_DECODER_PARAMETER_EX_VIDEO_RESOLUTION                      (0x00000001U)
#define VIDEO_DECODER_PARAMETER_EX_DISPLAY_RESOLUTION                    (0x00000002U)
#define VIDEO_DECODER_PARAMETER_EX_FRAMERATE_FIXED                       (0x00000004U)
#define VIDEO_DECODER_PARAMETER_EX_FRAMERATE_VARIABLE                    (0x00000008U)
#define VIDEO_DECODER_PARAMETER_EX_FRAMERATE_EXPLICIT                    (0x00000010U)
#define VIDEO_DECODER_PARAMETER_EX_DAR                                   (0x00000020U)
#define VIDEO_DECODER_PARAMETER_EX_PAR                                   (0x00000040U)
#define VIDEO_DECODER_PARAMETER_EX_SAR                                   (0x00000080U)
#define VIDEO_DECODER_PARAMETER_EX_SCANTYPE                              (0x00000100U)
#define VIDEO_DECODER_PARAMETER_EX_OVERSCAN                              (0x00000200U)
#define VIDEO_DECODER_PARAMETER_EX_FRAMEPACK                             (0x00000400U)
#define VIDEO_DECODER_PARAMETER_EX_ENCODED_FORMAT_PROFILE                (0x00000800U)
#define VIDEO_DECODER_PARAMETER_EX_ENCODED_FORMAT_PROFILE_LEVEL          (0x00001000U)
#define VIDEO_DECODER_PARAMETER_EX_BITS_PER_COMPONENT                    (0x00002000U)
#define VIDEO_DECODER_PARAMETER_EX_COLOUR_PRIMARIES                      (0x00004000U)
#define VIDEO_DECODER_PARAMETER_EX_TRANSFER_CHARACTERISTICS              (0x00008000U)
#define VIDEO_DECODER_PARAMETER_EX_MATRIX_COEFFICIENTS                   (0x00010000U)
#define VIDEO_DECODER_PARAMETER_EX_PREFERRED_TRANSFER_CHARACTERISTICS    (0x00020000U)

/* Video Parameter Version Definitions definitions. */
#define VIDEO_DECODER_PARAMETERS_V1    (0x00000001U)
#define VIDEO_DECODER_PARAMETERS_V2    (0x00000002U)

/* VideoDecoder Source definitions. */

/* Obsolete:
   The following definitions for VideoDecoder Source (VIDEO_DECODER_SOURCE_*)
   are obsolete as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIDEO_DECODER_SOURCE_DEMUX     (0U)
#define VIDEO_DECODER_SOURCE_MEMORY    (1U)

/* VideoDecoderConfiguration structure */

/* Obsolete:
   The following definition for VideoDecoderConfiguration is obsolete
   as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct VideoDecoderConfiguration_cdi
{
    uint8_t   source;
    uint32_t  streamFormat;
    uint32_t  encodedFormat;
    uint8_t   streamId;
} VideoDecoderConfiguration;

/* VideoDecoderRateBufferState structure */
typedef struct VideoDecoderRateBufferState_cdi
{
    size_t  size;
    size_t  currentLevel;
} VideoDecoderRateBufferState;

/* VideoDecoder AspectRatio definitions. */

/* Obsolete:
   The following definitions for VideoDecoder AspectRatio (VIDEO_DECODER_ASPECT_RATIO_*)
   are obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIDEO_DECODER_ASPECT_RATIO_1_1     (1U)
#define VIDEO_DECODER_ASPECT_RATIO_4_3     (2U)
#define VIDEO_DECODER_ASPECT_RATIO_16_9    (3U)
#define VIDEO_DECODER_ASPECT_RATIO_21_9    (4U)

/* VideoDecoder ScanType definitions. */

/* Obsolete:
   The following definitions for VideoDecoder ScanType (VIDEO_DECODER_SCAN_TYPE_*)
   are obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIDEO_DECODER_SCAN_TYPE_PROGRESSIVE    (1U)
#define VIDEO_DECODER_SCAN_TYPE_INTERLACED     (2U)

/* VideoParams structure */

/* Obsolete:
   The following definition for VideoParams is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct VideoParams_cdi
{
    Dimension  videoResolution;
    uint8_t    frameRate;
    uint8_t    aspectRatio;
    uint8_t    scanType;
    uint8_t    activeFormat;
} VideoParams;

/* VideoCCData structure */

/* Obsolete:
   The following definition for VideoCCData is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct VideoCCData_cdi
{
    uint32_t  PTSHigh;
    uint32_t  PTSLow;
    uint8_t   dataLength;
    uint16_t  data[31];
} VideoCCData;

/* VideoDecoderCapsEx structure */
typedef struct VideoDecoderCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} VideoDecoderCapsEx;

/* VideoDecoderCaps structure */

/* Obsolete:
   The following definition for VideoDecoderCaps is obsolete
   as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct VideoDecoderCaps_cdi
{
    uint32_t  encodedFormats;
    uint32_t  streamFormats;
    uint32_t  decodingModes;
    uint8_t   playFromMemory;
    uint8_t   speedControl;
    uint8_t   smoothBackwardTrickMode;
    uint8_t   sharedHardwareDecoder;
    uint8_t   sharedHardwareDecoderIndex;
    uint8_t   numClockSyncConnections;
} VideoDecoderCaps;

typedef VideoDecoderCaps VideoDecoderCapsV0;

/* VideoDecoderCapsV1 structure */

/* Obsolete:
   The following definition for VideoDecoderCapsV1 is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct VideoDecoderCapsV1_cdi
{
    uint32_t  encodedFormats;
    uint32_t  streamFormats;
    uint32_t  decodingModes;
    uint32_t  sources;
    uint8_t   speedControl;
    uint8_t   smoothBackwardTrickMode;
    uint8_t   sharedHardwareDecoder;
    uint8_t   sharedHardwareDecoderIndex;
    uint8_t   numClockSyncConnections;
    uint8_t   numSourceConnections;
} VideoDecoderCapsV1;

/* Features definitions. */
#define VIDEO_DECODER_FEATURE_SHARED_HARDWARE_DECODER    (0x00000004U)
#define VIDEO_DECODER_FEATURE_PTS_AVAILABLE              (0x00000008U)
#define VIDEO_DECODER_FEATURE_FRAMEFILL                  (0x00000010U)
#define VIDEO_DECODER_FEATURE_EXTENDED_USER_DATA         (0x00000020U)
#define VIDEO_DECODER_FEATURE_SET_STREAM_MODE            (0x00000040U)
#define VIDEO_DECODER_FEATURE_CONFIGURE                  (0x00000080U)
#define VIDEO_DECODER_FEATURE_LEGACY_PACKING             (0x00000100U)
#define VIDEO_DECODER_FEATURE_SECURE_PIPELINE            (0x00000200U)
/* Obsolete:
	The following definitions for VIDEO_DECODER_FEATURE_* are obsolete
	as of CDI [version 2] Issue 8.
	The definitions may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define VIDEO_DECODER_FEATURE_SPEED_CONTROL              (0x00000001U)
#define VIDEO_DECODER_FEATURE_SMOOTH_BACKWARD            (0x00000002U)

/* VideoDecoderCapsV2 structure */

/* Obsolete:
   The following definition for VideoDecoderCapsV2 is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct VideoDecoderCapsV2_cdi
{
    uint32_t  features;
    uint32_t  encodedFormats;
    uint32_t  streamFormats;
    uint32_t  decodingModes;
    uint32_t  sources;
    uint8_t   sharedHardwareDecoderIndex;
    uint8_t   numClockSyncConnections;
    uint8_t   numSourceConnections;
} VideoDecoderCapsV2;

/* VideoDecoderCapsV3 structure */

/* Obsolete:
   The following definition for VideoDecoderCapsV3 is obsolete
   as of CDI [version 2] Issue 20
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct VideoDecoderCapsV3_cdi
{
    uint32_t  features;
    uint32_t  encodedFormats;
    uint32_t  streamFormats;
    uint32_t  sources;
    uint8_t   sharedHardwareDecoderIndex;
    uint8_t   numClockSyncConnections;
    uint8_t   numSourceConnections;
} VideoDecoderCapsV3;

/* VideoDecoderCapsV4 structure */

/* Obsolete:
   The following definition for VideoDecoderCapsV4 is obsolete
   as of CDI [version 2] Issue 22
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct VideoDecoderCapsV4_cdi
{
    uint32_t  features;
    uint32_t  encodedFormats;
    uint32_t  streamFormats;
    uint32_t  sources;
    uint8_t   sharedHardwareDecoderIndex;
    uint8_t   numClockSyncConnections;
    uint8_t   numSourceConnections;
    uint16_t  lengthMin;
    uint16_t  lengthStep;
} VideoDecoderCapsV4;

/* VideoDecoderCapsV5 structure */
typedef struct VideoDecoderCapsV5_cdi
{
    uint32_t  features;
    uint32_t  encodedFormats;
    uint32_t  streamFormats;
    uint32_t  sources;
    uint8_t   sharedHardwareDecoderIndex;
    uint8_t   numClockSyncConnections;
    uint8_t   numSourceConnections;
    uint16_t  lengthMin;
    uint16_t  lengthStep;
    uint32_t  parametersVersion;
} VideoDecoderCapsV5;

/* VideoDecoderConfigurationEx structure */
typedef struct VideoDecoderConfigurationEx_cdi
{
    uint32_t    source;
    uint32_t    streamFormat;
    uint32_t    encodedFormat;
    uint8_t     streamId;
    DeviceName  sourceDevice;
} VideoDecoderConfigurationEx;

/* VideoUserData structure */

/* Obsolete:
   The following definition for VideoUserData is obsolete
   as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct VideoUserData_cdi
{
    uint32_t  PTSHigh;
    uint32_t  PTSLow;
    uint8_t   dataLength;
    uint8_t   *data;
} VideoUserData;

/* VideoParameters structure */

/* Obsolete:
   The following definition for VideoParameters is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct VideoParameters_cdi
{
    Dimension  videoResolution;
    uint8_t    frameRate;
    uint8_t    aspectRatio;
    uint8_t    scanType;
} VideoParameters;

/* VideoDecoder Parameter definitions. */
#define VIDEO_DECODER_PARAMETER_VIDEO_RESOLUTION      (0x00000001U)
#define VIDEO_DECODER_PARAMETER_DISPLAY_RESOLUTION    (0x00000002U)
#define VIDEO_DECODER_PARAMETER_FRAMERATE             (0x00000004U)
#define VIDEO_DECODER_PARAMETER_DAR                   (0x00000008U)
#define VIDEO_DECODER_PARAMETER_SAR                   (0x00000010U)
#define VIDEO_DECODER_PARAMETER_SCANTYPE              (0x00000020U)
#define VIDEO_DECODER_PARAMETER_OVERSCAN              (0x00000040U)

/* VideoParametersEx structure */

/* Obsolete:
   The following definition for VideoParametersEx is obsolete
   as of CDI [version 2] Issue 20
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct VideoParametersEx_cdi
{
    uint32_t   infoPresent;
    Dimension  videoResolution;
    Dimension  displayResolution;
    uint8_t    frameRate;
    uint8_t    aspectRatio;
    uint8_t    scanType;
    uint16_t   extendedSampleAspectRatioWidth;
    uint16_t   extendedSampleAspectRatioHeight;
    uint8_t    overscanAppropriate;
} VideoParametersEx;

#ifndef _PTS_DEFINED_
#define _PTS_DEFINED_
typedef tag_PTS_do_not_use_in_client PTS;
#endif

/* VIDEO_DECODER_NEXT_FRAME definitions. */
#define VIDEO_DECODER_NEXT_FRAME      (0U)
#define VIDEO_DECODER_NEXT_I_FRAME    (1U)

/* VideoUserDataEx structure */
typedef struct VideoUserDataEx_cdi
{
    PTS       pts;
    uint16_t  dataLength;
    uint8_t   *data;
} VideoUserDataEx;

/* Encoded Format (Codec) Features definitions. */
#define VIDEO_DECODER_CODEC_FEATURE_SPEED_CONTROL              (0x00000001U)
#define VIDEO_DECODER_CODEC_FEATURE_SMOOTH_REVERSE             (0x00000002U)
#define VIDEO_DECODER_CODEC_FEATURE_PROFILES_AND_LEVELS        (0x00000004U)
#define VIDEO_DECODER_CODEC_FEATURE_RESTRICTED_RESOLUTION      (0x00000008U)
#define VIDEO_DECODER_CODEC_FEATURE_IFRAME_EXACT               (0x00000010U)
#define VIDEO_DECODER_CODEC_FEATURE_IFRAME_NON_EXACT           (0x00000020U)
#define VIDEO_DECODER_CODEC_FEATURE_SC_EMULATION_PREVENTION    (0x00000040U)
#define VIDEO_DECODER_CODEC_FEATURE_FRAME_FLIP                 (0x00000080U)

/* Reverse Injection Overlap definitions. */
#define VIDEO_DECODER_REVERSE_INJECTION_OVERLAP_NONE    (0x00000001U)
#define VIDEO_DECODER_REVERSE_INJECTION_OVERLAP_1PIC    (0x00000002U)
#define VIDEO_DECODER_REVERSE_INJECTION_OVERLAP_1RAU    (0x00000004U)
#define VIDEO_DECODER_REVERSE_INJECTION_OVERLAP_2RAU    (0x00000008U)

/* VideoDecoderEncodedFormatCaps structure */
typedef struct VideoDecoderEncodedFormatCaps_cdi
{
    uint32_t  encodedFormat;
    uint32_t  features;
    uint32_t  decodingModes;
    uint32_t  reverseInjectionOverlap;
} VideoDecoderEncodedFormatCaps;

/* VideoDecoderCodecProfileCaps structure */
typedef struct VideoDecoderCodecProfileCaps_cdi
{
    uint32_t  encodedFormat;
    uint32_t  encodedFormatProfile;
    uint32_t  encodedFormatProfileLevels;
} VideoDecoderCodecProfileCaps;

/* VideoDecoderEncodedFormatResolution structure */
typedef struct VideoDecoderEncodedFormatResolution_cdi
{
    uint32_t   encodedFormat;
    uint32_t   encodedFormatProfile;
    uint32_t   encodedFormatProfileLevel;
    uint8_t    frameRateMax;
    Dimension  resolutionMax;
} VideoDecoderEncodedFormatResolution;

/* VideoDecoderMode structure */
typedef struct VideoDecoderMode_cdi
{
    uint32_t  streamMode;
    union
    {
        uint32_t  skipMode;
        uint32_t  iFrameMode;
    } u;
} VideoDecoderMode;

/* Codec Configuration Flag definitions. */
#define VIDEO_DECODER_CONFIGURATION_DATA_FLAGS_SC_EMULATION_NOT_DONE    (0x00000001U)
#define VIDEO_DECODER_CONFIGURATION_DATA_FLAGS_LEGACY_PACKING           (0x00000002U)
#define VIDEO_DECODER_CONFIGURATION_DATA_FLAGS_FRAME_FLIP               (0x00000004U)

/* VideoDecoderCodecInfo structure */
typedef struct VideoDecoderCodecInfo_cdi
{
    uint16_t  width;
    uint16_t  height;
    uint32_t  frameRate;
} VideoDecoderCodecInfo;

/* VideoDecoderBitMapInfoHeader structure */
typedef struct VideoDecoderBitMapInfoHeader_cdi
{
    uint16_t  length;
    uint8_t   *data;
} VideoDecoderBitMapInfoHeader;

/* VC-1 Encoded Format Stream Configuration definitions. */
#define VIDEO_DECODER_VC1_STREAM_SP_MP_RP227    (0x1U)
#define VIDEO_DECODER_VC1_STREAM_AP_RP227       (0x2U)

/* VideoDecoderVC1Params structure */
typedef struct VideoDecoderVC1Params_cdi
{
    uint8_t  streamProfile;
} VideoDecoderVC1Params;

/* VideoDecoderCodecConfigure structure */
typedef struct VideoDecoderCodecConfigure_cdi
{
    uint32_t               encodedFormat;
    uint32_t               flags;
    VideoDecoderCodecInfo  videoInfo;
    union
    {
        VideoDecoderBitMapInfoHeader  bitMapInfoHeader;
        VideoDecoderVC1Params         vc1;
        uint8_t                       reserved[64];
    } u;
} VideoDecoderCodecConfigure;

/* VideoParametersEx2 structure */

/* Obsolete:
   The following definition for VideoParametersEx2 is obsolete
   as of CDI [version 2] Issue 22
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct VideoParametersEx2_cdi
{
    uint32_t   infoPresent;
    Dimension  videoResolution;
    Dimension  displayResolution;
    uint8_t    frameRate;
    uint8_t    frameRateNR;
    uint8_t    frameRateDR;
    uint16_t   frameRateExp;
    uint8_t    aspectRatio;
    uint16_t   extendedSampleAspectRatioWidth;
    uint16_t   extendedSampleAspectRatioHeight;
    uint8_t    overscanAppropriate;
    uint8_t    scanType;
    uint32_t   framePackingFlags;
    uint8_t    framePackingArrangementType;
} VideoParametersEx2;

/* VideoParametersContainer structure */
typedef struct VideoParametersContainer_cdi
{
    uint32_t  version;
    void      *parameter;
    uint32_t  parameterSize;
} VideoParametersContainer;

/* VideoParametersV1 structure */

/* Obsolete:
   The following definition for VideoParametersV1 is obsolete
   as of CDI [version 2] Issue 23
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct VideoParametersV1_cdi
{
    uint32_t   infoPresent;
    Dimension  videoResolution;
    Dimension  displayResolution;
    uint8_t    frameRate;
    uint8_t    frameRateNR;
    uint8_t    frameRateDR;
    uint16_t   frameRateExp;
    uint8_t    aspectRatio;
    uint16_t   extendedSampleAspectRatioWidth;
    uint16_t   extendedSampleAspectRatioHeight;
    uint8_t    overscanAppropriate;
    uint8_t    scanType;
    uint32_t   framePackingFlags;
    uint8_t    framePackingArrangementType;
    uint32_t   encodedFormatProfile;
    uint32_t   encodedFormatProfileLevel;
    uint8_t    bitsPerComponent;
} VideoParametersV1;

/* VideoParametersV2 structure */
typedef struct VideoParametersV2_cdi
{
    uint32_t   infoPresent;
    Dimension  videoResolution;
    Dimension  displayResolution;
    uint8_t    frameRate;
    uint8_t    frameRateNR;
    uint8_t    frameRateDR;
    uint16_t   frameRateExp;
    uint8_t    aspectRatio;
    uint16_t   extendedSampleAspectRatioWidth;
    uint16_t   extendedSampleAspectRatioHeight;
    uint8_t    overscanAppropriate;
    uint8_t    scanType;
    uint32_t   framePackingFlags;
    uint8_t    framePackingArrangementType;
    uint32_t   encodedFormatProfile;
    uint32_t   encodedFormatProfileLevel;
    uint8_t    bitsPerComponent;
    uint8_t    colourPrimaries;
    uint8_t    transferCharacteristics;
    uint8_t    matrixCoefficients;
    uint8_t    preferredTransferCharacteristics;
} VideoParametersV2;

/* VIDEO_DECODER_IGNORE_ID definitions. */
#define VIDEO_DECODER_IGNORE_ID    (0xFFU)

/* VideoDecoderConfigurationEx2 structure */
typedef struct VideoDecoderConfigurationEx2_cdi
{
    uint32_t    source;
    uint32_t    streamFormat;
    uint32_t    encodedFormat;
    uint8_t     streamId;
    DeviceName  sourceDevice;
    uint32_t    pipelineMode;
    uint32_t    destMemoryRegion;
} VideoDecoderConfigurationEx2;

/* VideoDecoderPacketDescriptor structure */
typedef struct VideoDecoderPacketDescriptor_cdi
{
    size_t   pesHeaderSize;
    uint8_t  *pesHeader;
    size_t   esDataSize;
    uint8_t  esInjectionMode;
    union
    {
        void  *esData;
        void  *esDataHandle;
    } es;
    union
    {
        struct
        {
            uint32_t  flags;
            uint8_t   streamId;
        } pes;
        uint8_t  reserved[8];
    } u;
} VideoDecoderPacketDescriptor;

/* VideoDecoderPacketList structure */
typedef struct VideoDecoderPacketList_cdi
{
    uint32_t                      numPackets;
    VideoDecoderPacketDescriptor  *packets;
} VideoDecoderPacketList;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == VIDEO_DECODER_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define VIDEO_DECODER_SUBSCRIBE_EVENTS                      (int)CDI_IOW_I(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+0U))

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_EVENTS,
             int *events);
*/
#define VIDEO_DECODER_GET_EVENTS                            (int)CDI_IOR_I(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+1U))

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_CLOCK_SYNC_CONNECTION_IDS,
             int *clockSyncIds);
*/
#define VIDEO_DECODER_GET_CLOCK_SYNC_CONNECTION_IDS         (int)CDI_IOR_I(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+2U))

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_CAPS,
             VideoDecoderCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl VIDEO_DECODER_GET_CAPS
   is obsolete as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIDEO_DECODER_GET_CAPS                              (int)CDI_IOR_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+3U), VideoDecoderCaps)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_ATTACH_CLOCK_SYNC,
             int clockSyncId);
*/
#define VIDEO_DECODER_ATTACH_CLOCK_SYNC                     (int)CDI_IOW_I(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+4U))

/* int ioctl(int fd,
             int request == VIDEO_DECODER_CONFIGURE,
             VideoDecoderConfiguration *config);
*/

/* Obsolete:
   The following definition for ioctl VIDEO_DECODER_CONFIGURE
   is obsolete as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIDEO_DECODER_CONFIGURE                             (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+5U), VideoDecoderConfiguration)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_SET_DECODING_MODE,
             int mode);
*/

/* Obsolete:
   The following definition for ioctl VIDEO_DECODER_SET_DECODING_MODE
   is obsolete as of CDI [version 2] Issue 18
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIDEO_DECODER_SET_DECODING_MODE                     (int)CDI_IOW_I(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+6U))

/* int ioctl(int fd,
             int request == VIDEO_DECODER_SET_DISPLAY_SPEED,
             int speed);
*/
#define VIDEO_DECODER_SET_DISPLAY_SPEED                     (int)CDI_IOW_I(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+7U))

/* int ioctl(int fd,
             int request == VIDEO_DECODER_STEP,
             int nextFrameType);
*/

/* Obsolete:
   The following definition for ioctl VIDEO_DECODER_STEP
   is obsolete as of CDI [version 2] Issue 6
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIDEO_DECODER_STEP                                  (int)CDI_IOW_I(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+8U))

/* int ioctl(int fd,
             int request == VIDEO_DECODER_START);
*/
#define VIDEO_DECODER_START                                 (int)CDI_IO(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+9U))

/* int ioctl(int fd,
             int request == VIDEO_DECODER_STOP);
*/
#define VIDEO_DECODER_STOP                                  (int)CDI_IO(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+10U))

/* int ioctl(int fd,
             int request == VIDEO_DECODER_FLUSH_RATE_BUFFER);
*/
#define VIDEO_DECODER_FLUSH_RATE_BUFFER                     (int)CDI_IO(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+11U))

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_RATE_BUFFER_STATE,
             VideoDecoderRateBufferState *state);
*/
#define VIDEO_DECODER_GET_RATE_BUFFER_STATE                 (int)CDI_IOR_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+12U), VideoDecoderRateBufferState)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_SET_LOW_THRESHOLD,
             size_t *level);
*/
#define VIDEO_DECODER_SET_LOW_THRESHOLD                     (int)CDI_IORW_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+13U), size_t)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_TIMECODE,
             uint32_t *timeCode);
*/
#define VIDEO_DECODER_GET_TIMECODE                          (int)CDI_IOR_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+14U), uint32_t)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_VIDEO_PARAMS,
             VideoParams *arg);
*/

/* Obsolete:
   The following definition for ioctl VIDEO_DECODER_GET_VIDEO_PARAMS
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIDEO_DECODER_GET_VIDEO_PARAMS                      (int)CDI_IOR_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+15U), VideoParams)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_CC_DATA,
             VideoCCData *arg);
*/

/* Obsolete:
   The following definition for ioctl VIDEO_DECODER_GET_CC_DATA
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIDEO_DECODER_GET_CC_DATA                           (int)CDI_IOR_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+16U), VideoCCData)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_INJECTION_DISCONTINUITY);
*/

/* Obsolete:
   The following definition for ioctl VIDEO_DECODER_INJECTION_DISCONTINUITY
   is obsolete as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIDEO_DECODER_INJECTION_DISCONTINUITY               (int)CDI_IO(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+17U))

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define VIDEO_DECODER_GET_CAPS_EX_VERSIONS                  (int)CDI_IOR_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+18U), uint32_t)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_CAPS_EX,
             VideoDecoderCapsEx *arg);
*/
#define VIDEO_DECODER_GET_CAPS_EX                           (int)CDI_IORW_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+19U), VideoDecoderCapsEx)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_SOURCE_CONNECTION_NAME,
             ConnectionName *name);
*/
#define VIDEO_DECODER_GET_SOURCE_CONNECTION_NAME            (int)CDI_IORW_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+20U), ConnectionName)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_CONFIGURE_EX,
             VideoDecoderConfigurationEx *config);
*/

/* Obsolete:
   The following definition for ioctl VIDEO_DECODER_CONFIGURE_EX
   is obsolete as of CDI [version 2] Issue 25.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIDEO_DECODER_CONFIGURE_EX                          (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+21U), VideoDecoderConfigurationEx)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_USER_DATA,
             VideoUserData *arg);
*/

/* Obsolete:
   The following definition for ioctl VIDEO_DECODER_GET_USER_DATA
   is obsolete as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIDEO_DECODER_GET_USER_DATA                         (int)CDI_IORW_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+22U), VideoUserData)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_PARAMETERS,
             VideoParameters *arg);
*/

/* Obsolete:
   The following definition for ioctl VIDEO_DECODER_GET_PARAMETERS
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIDEO_DECODER_GET_PARAMETERS                        (int)CDI_IOR_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+23U), VideoParameters)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_PARAMETERS_EX,
             VideoParametersEx *arg);
*/

/* Obsolete:
   The following definition for ioctl VIDEO_DECODER_GET_PARAMETERS_EX
   is obsolete as of CDI [version 2] Issue 20
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIDEO_DECODER_GET_PARAMETERS_EX                     (int)CDI_IOR_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+24U), VideoParametersEx)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_PTS,
             PTS *arg);
*/
#define VIDEO_DECODER_GET_PTS                               (int)CDI_IOR_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+25U), PTS)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_STEP_EX,
             int nextFrameType);
*/
#define VIDEO_DECODER_STEP_EX                               (int)CDI_IOW_I(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+26U))

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_USER_DATA_EX,
             VideoUserDataEx *arg);
*/
#define VIDEO_DECODER_GET_USER_DATA_EX                      (int)CDI_IORW_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+27U), VideoUserDataEx)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_SET_FRAMEFILL_COLOUR,
             uint32_t *control);
*/
#define VIDEO_DECODER_SET_FRAMEFILL_COLOUR                  (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+28U), uint32_t)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_FRAMEFILL_CONTROL,
             int control);
*/
#define VIDEO_DECODER_FRAMEFILL_CONTROL                     (int)CDI_IOW_I(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+29U))

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS,
             VideoDecoderEncodedFormatCaps *arg);
*/
#define VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS               (int)CDI_IORW_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+30U), VideoDecoderEncodedFormatCaps)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_CODEC_PROFILE_CAPS,
             VideoDecoderCodecProfileCaps *arg);
*/
#define VIDEO_DECODER_GET_CODEC_PROFILE_CAPS                (int)CDI_IORW_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+31U), VideoDecoderCodecProfileCaps)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_ENCODED_FORMAT_RESOLUTION,
             VideoDecoderEncodedFormatResolution *arg);
*/
#define VIDEO_DECODER_GET_ENCODED_FORMAT_RESOLUTION         (int)CDI_IORW_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+32U), VideoDecoderEncodedFormatResolution)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_SET_STREAM_MODE,
             VideoDecoderMode *modeData);
*/
#define VIDEO_DECODER_SET_STREAM_MODE                       (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+33U), VideoDecoderMode)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_CODEC_CONFIGURE,
             VideoDecoderCodecConfigure *config);
*/
#define VIDEO_DECODER_CODEC_CONFIGURE                       (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+34U), VideoDecoderCodecConfigure)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_PARAMETERS_EX2,
             VideoParametersEx2 *arg);
*/

/* Obsolete:
   The following definition for ioctl VIDEO_DECODER_GET_PARAMETERS_EX2
   is obsolete as of CDI [version 2] Issue 22
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIDEO_DECODER_GET_PARAMETERS_EX2                    (int)CDI_IOR_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+35U), VideoParametersEx2)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_GET_PARAMETERS_EX3,
             VideoParametersContainer *container);
*/
#define VIDEO_DECODER_GET_PARAMETERS_EX3                    (int)CDI_IORW_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+36U), VideoParametersContainer)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_CONFIGURE_EX2,
             VideoDecoderConfigurationEx2 *config);
*/
#define VIDEO_DECODER_CONFIGURE_EX2                         (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+37U), VideoDecoderConfigurationEx2)

/* int ioctl(int fd,
             int request == VIDEO_DECODER_PACKET_LIST_READY,
             VideoDecoderPacketList *packetList);
*/
#define VIDEO_DECODER_PACKET_LIST_READY                     (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_VIDDEC_BASE+38U), VideoDecoderPacketList)

#endif
/* End of File. */
