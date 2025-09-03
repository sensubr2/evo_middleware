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
CDI header file for the audio decoder device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_AUDIODECODER_H__
#define __NDS_CDI_AUDIODECODER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>
#include <cdi_sys_types.h>
#include <pcm_format.h>

/* Definitions and types. */
/* AudioDecoder Event definitions. */
#define AUDIO_DECODER_EVENT_UNRECOVERABLE_ERROR      (0x00000001U)
#define AUDIO_DECODER_EVENT_LOW_THRESHOLD_CROSSED    (0x00000002U)
#define AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY       (0x00000004U)
#define AUDIO_DECODER_EVENT_CLOCK_SYNCED             (0x00000008U)

/* Encoded Formats definitions. */
#define AUDIO_DECODER_ENCODED_AC3              (0x00000008U)
#define AUDIO_DECODER_ENCODED_DTS              (0x00000010U)
#define AUDIO_DECODER_ENCODED_AAC_ADTS         (0x00000020U)
#define AUDIO_DECODER_ENCODED_AAC_LOAS         (0x00000040U)
#define AUDIO_DECODER_ENCODED_AC3_PLUS         (0x00000080U)
#define AUDIO_DECODER_ENCODED_MPEG_ISO         (0x00000100U)
#define AUDIO_DECODER_ENCODED_DOLBY_TRUE_HD    (0x00000200U)
#define AUDIO_DECODER_ENCODED_WMA9             (0x00000400U)
#define AUDIO_DECODER_ENCODED_WMA_PRO          (0x00000800U)
#define AUDIO_DECODER_ENCODED_FLAC             (0x00001000U)
#define AUDIO_DECODER_ENCODED_VORBIS           (0x00002000U)
#define AUDIO_DECODER_ENCODED_PCM2CH           (0x00004000U)
#define AUDIO_DECODER_ENCODED_PCM_MULTI_CH     (0x00008000U)
#define AUDIO_DECODER_ENCODED_DVD_LPCM         (0x00010000U)
/* Obsolete:
	The following definition for AUDIO_DECODER_ENCODED_PCM is obsolete
	as of CDI [version 2] Issue 8.
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define AUDIO_DECODER_ENCODED_PCM              (0x00000004U)
/* Obsolete:
	The following definitions for AUDIO_DECODER_ENCODED_* are obsolete
	as of CDI [version 2] Issue 12.
	The definitions may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define AUDIO_DECODER_ENCODED_MPEG2_AAC        (AUDIO_DECODER_ENCODED_AAC_ADTS)
#define AUDIO_DECODER_ENCODED_MPEG4_AAC        (AUDIO_DECODER_ENCODED_AAC_LOAS)
/* Obsolete:
	The following definitions for AUDIO_DECODER_ENCODED_* are obsolete
	as of CDI [version 2] Issue 14.
	The definitions may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define AUDIO_DECODER_ENCODED_MPEG             (0x00000001U)
#define AUDIO_DECODER_ENCODED_MPEG_LAYER3      (0x00000002U)

/* AudioDecoder Pipeline mode definitions. */
#define AUDIO_DECODER_PIPELINE_MODE_SECURE        (0x00000001U)
#define AUDIO_DECODER_PIPELINE_MODE_NON_SECURE    (0x00000002U)

/* AudioDecoder ES injection mode definitions. */
#define AUDIO_DECODER_INJECTION_MODE_SECURE        (0x00000001U)
#define AUDIO_DECODER_INJECTION_MODE_NON_SECURE    (0x00000002U)

/* AudioDecoder support application use types. definitions. */
#define AUDIO_DECODER_APPLICATION_USE_SECURE        (0x00000001U)
#define AUDIO_DECODER_APPLICATION_USE_NON_SECURE    (0x00000002U)

/* AudioDecoder PCMSampleRate definitions. */

/* Obsolete:
   The following definitions for AudioDecoder PCMSampleRate (AUDIO_DECODER_PCM_SAMPLE_RATE_*)
   are obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_PCM_SAMPLE_RATE_8         (0x00000001U)
#define AUDIO_DECODER_PCM_SAMPLE_RATE_11_025    (0x00000002U)
#define AUDIO_DECODER_PCM_SAMPLE_RATE_12        (0x00000004U)
#define AUDIO_DECODER_PCM_SAMPLE_RATE_16        (0x00000008U)
#define AUDIO_DECODER_PCM_SAMPLE_RATE_22_05     (0x00000010U)
#define AUDIO_DECODER_PCM_SAMPLE_RATE_24        (0x00000020U)
#define AUDIO_DECODER_PCM_SAMPLE_RATE_32        (0x00000040U)
#define AUDIO_DECODER_PCM_SAMPLE_RATE_44_1      (0x00000080U)
#define AUDIO_DECODER_PCM_SAMPLE_RATE_48        (0x00000100U)
#define AUDIO_DECODER_PCM_SAMPLE_RATE_64        (0x00000200U)
#define AUDIO_DECODER_PCM_SAMPLE_RATE_88_2      (0x00000400U)
#define AUDIO_DECODER_PCM_SAMPLE_RATE_96        (0x00000800U)

/* AudioDecoder PCMSampleSize definitions. */

/* Obsolete:
   The following definitions for AudioDecoder PCMSampleSize (AUDIO_DECODER_PCM_SAMPLE_SIZE_*)
   are obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_PCM_SAMPLE_SIZE_16    (0x01U)
#define AUDIO_DECODER_PCM_SAMPLE_SIZE_18    (0x02U)
#define AUDIO_DECODER_PCM_SAMPLE_SIZE_20    (0x04U)
#define AUDIO_DECODER_PCM_SAMPLE_SIZE_24    (0x08U)

/* AudioDecoder PCMFlag definitions. */

/* Obsolete:
   The following definitions for AudioDecoder PCMFlag (AUDIO_DECODER_PCM_FLAG_*)
   are obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_PCM_FLAG_BE          (0x01U)
#define AUDIO_DECODER_PCM_FLAG_LE          (0x02U)
#define AUDIO_DECODER_PCM_FLAG_STEREO      (0x04U)
#define AUDIO_DECODER_PCM_FLAG_MONO        (0x08U)
#define AUDIO_DECODER_PCM_FLAG_SIGNED      (0x10U)
#define AUDIO_DECODER_PCM_FLAG_UNSIGNED    (0x20U)

/* AudioDecoder CapVersion definitions. */
#define AUDIO_DECODER_CAP_V0    (0x00000001U)
#define AUDIO_DECODER_CAP_V1    (0x00000002U)
#define AUDIO_DECODER_CAP_V2    (0x00000004U)
#define AUDIO_DECODER_CAP_V3    (0x00000008U)
#define AUDIO_DECODER_CAP_V4    (0x00000010U)
#define AUDIO_DECODER_CAP_V5    (0x00000020U)

/* Audio Decoder Source definitions. */
#define AUDIO_DECODER_INPUT_DEMUX     (0x00000001U)
#define AUDIO_DECODER_INPUT_MEMORY    (0x00000002U)
/* Obsolete:
	The following definition for AUDIO_DECODER_INPUT_DEVICE is obsolete
	as of CDI [version 2] Issue 8.
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define AUDIO_DECODER_INPUT_DEVICE    (0x00000004U)

/* DTS Codec Profiles definitions. */
#define AUDIO_DECODER_CODEC_PROF_DTS_CORE           (0x00000001U)
#define AUDIO_DECODER_CODEC_PROF_DTS_96_24          (0x00000002U)
#define AUDIO_DECODER_CODEC_PROF_DTS_ES_MATRIX      (0x00000004U)
#define AUDIO_DECODER_CODEC_PROF_DTS_ES_DISCRETE    (0x00000008U)
#define AUDIO_DECODER_CODEC_PROF_DTS_HD             (0x00000010U)

/* AAC Codec Profiles definitions. */
#define AUDIO_DECODER_CODEC_PROF_AAC_LC             (0x00000001U)
#define AUDIO_DECODER_CODEC_PROF_AAC_HE             (0x00000002U)
#define AUDIO_DECODER_CODEC_PROF_AAC_HE_V2          (0x00000004U)
#define AUDIO_DECODER_CODEC_PROF_AAC_DOLBY_PULSE    (0x10000000U)

/* MPEG Codec Profiles definitions. */
#define AUDIO_DECODER_CODEC_PROF_MPEG_ISO_11172_P3_L1    (0x00000001U)
#define AUDIO_DECODER_CODEC_PROF_MPEG_ISO_11172_P3_L2    (0x00000002U)
#define AUDIO_DECODER_CODEC_PROF_MPEG_ISO_11172_P3_L3    (0x00000004U)
#define AUDIO_DECODER_CODEC_PROF_MPEG_ISO_13818_P3_L1    (0x00000008U)
#define AUDIO_DECODER_CODEC_PROF_MPEG_ISO_13818_P3_L2    (0x00000010U)
#define AUDIO_DECODER_CODEC_PROF_MPEG_ISO_13818_P3_L3    (0x00000020U)

/* FLAC Codec Profiles definitions. */
#define AUDIO_DECODER_CODEC_PROF_FLAC_SUBSET    (0x00000001U)
#define AUDIO_DECODER_CODEC_PROF_FLAC_FULL      (0x00000002U)

/* Transcode Output Formats definitions. */
#define AUDIO_DECODER_TRANSCODE_OUTPUT_AC3         (0x00000001U)
#define AUDIO_DECODER_TRANSCODE_OUTPUT_DTS_CORE    (0x00000002U)
#define AUDIO_DECODER_TRANSCODE_OUTPUT_AAC_ADTS    (0x00000004U)
#define AUDIO_DECODER_TRANSCODE_OUTPUT_AAC_LOAS    (0x00000008U)
#define AUDIO_DECODER_TRANSCODE_OUTPUT_MPEG_ISO    (0x00000010U)

/* Dolby Decoder Version definitions. */
#define AUDIO_DECODER_DOLBY_DECODER_VERSION_MS10_OR_EARLIER    (1U)
#define AUDIO_DECODER_DOLBY_DECODER_VERSION_MS11               (2U)

/* AudioDecoder Source definitions. */

/* Obsolete:
   The following definitions for AudioDecoder Source (AUDIO_DECODER_SOURCE_*)
   are obsolete as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_SOURCE_DEMUX     (0U)
#define AUDIO_DECODER_SOURCE_MEMORY    (1U)

/* AudioDecoderConfiguration structure */

/* Obsolete:
   The following definition for AudioDecoderConfiguration is obsolete
   as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioDecoderConfiguration_cdi
{
    uint8_t   source;
    uint32_t  streamFormat;
    uint32_t  encodedFormat;
    uint32_t  pcmFlags;
    uint32_t  pcmSampleRate;
    uint8_t   pcmSampleSize;
    uint8_t   streamId;
} AudioDecoderConfiguration;

/* AudioDecoderRateBufferState structure */
typedef struct AudioDecoderRateBufferState_cdi
{
    size_t  size;
    size_t  currentLevel;
} AudioDecoderRateBufferState;

/* AudioDecoderTone structure */

/* Obsolete:
   The following definition for AudioDecoderTone is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioDecoderTone_cdi
{
    uint32_t  frequency;
} AudioDecoderTone;

/* AudioDecoderDynamicRange structure */

/* Obsolete:
   The following definition for AudioDecoderDynamicRange is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioDecoderDynamicRange_cdi
{
    uint8_t  cutFactor;
    uint8_t  boostFactor;
} AudioDecoderDynamicRange;

/* AudioDecoderCapsEx structure */
typedef struct AudioDecoderCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} AudioDecoderCapsEx;

/* Audio Decoder Features definitions. */
#define AUDIO_DECODER_FEATURE_SYNC_OFFSET               (0x00000004U)
#define AUDIO_DECODER_FEATURE_DISCARD                   (0x00000008U)
#define AUDIO_DECODER_FEATURE_CHANNEL_SELECT            (0x00000010U)
#define AUDIO_DECODER_FEATURE_MONO_MIX_FOR_ST_MUL_CH    (0x00000020U)
#define AUDIO_DECODER_FEATURE_PROFILES                  (0x00000040U)
#define AUDIO_DECODER_FEATURE_CODEC_FEATURES            (0x00000080U)
#define AUDIO_DECODER_FEATURE_FULL_RANGE_COMPRESSION    (0x00000100U)
#define AUDIO_DECODER_FEATURE_INLINE_TRANSCODING        (0x00000200U)
#define AUDIO_DECODER_FEATURE_PTS_AVAILABLE             (0x00000400U)
#define AUDIO_DECODER_FEATURE_SYNC_EVENTS               (0x00000800U)
#define AUDIO_DECODER_FEATURE_SECURE_PIPELINE           (0x00001000U)
/* Obsolete:
	The following definitions for AUDIO_DECODER_FEATURE_* are obsolete
	as of CDI [version 2] Issue 8.
	The definitions may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define AUDIO_DECODER_FEATURE_DYNAMIC_RANGE             (0x00000001U)
#define AUDIO_DECODER_FEATURE_DIALOG_NORMALIZATION      (0x00000002U)

/* Tone Mixing Capabilities definitions. */

/* Obsolete:
   The following definitions for Tone Mixing Capabilities (AUDIO_DECODER_TONE_*)
   are obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_TONE                         (0x00000001U)
#define AUDIO_DECODER_TONE_MIXING_AFTER_DECODE     (0x00000002U)
#define AUDIO_DECODER_TONE_MIXING_BEFORE_DECODE    (0x00000004U)

/* AudioDecoderCaps structure */

/* Obsolete:
   The following definition for AudioDecoderCaps is obsolete
   as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioDecoderCaps_cdi
{
    uint32_t  encodedFormats;
    uint32_t  streamFormats;
    uint32_t  toneFlags;
    uint32_t  toneFrequencyMin;
    uint32_t  toneFrequencyMax;
    uint32_t  toneFrequencyStep;
    uint32_t  pcmFlags;
    uint32_t  pcmSampleRates;
    uint32_t  pcmSampleSizes;
    uint8_t   playFromMemory;
    uint8_t   dynamicRangeControl;
    uint8_t   dialogNormalizationControl;
    uint8_t   numClockSyncConnections;
} AudioDecoderCaps;

typedef AudioDecoderCaps AudioDecoderCapsV0;

/* AudioDecoderCapsV1 structure */

/* Obsolete:
   The following definition for AudioDecoderCapsV1 is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioDecoderCapsV1_cdi
{
    uint32_t  encodedFormats;
    uint32_t  streamFormats;
    uint32_t  toneFlags;
    uint32_t  toneFrequencyMin;
    uint32_t  toneFrequencyMax;
    uint32_t  toneFrequencyStep;
    uint32_t  pcmFlags;
    uint32_t  pcmSampleRates;
    uint32_t  pcmSampleSizes;
    uint32_t  sources;
    uint8_t   dynamicRangeControl;
    uint8_t   dialogNormalizationControl;
    uint8_t   numClockSyncConnections;
    uint32_t  numSourceConnections;
} AudioDecoderCapsV1;

/* AudioDecoderCapsV2 structure */

/* Obsolete:
   The following definition for AudioDecoderCapsV2 is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioDecoderCapsV2_cdi
{
    uint32_t  encodedFormats;
    uint32_t  streamFormats;
    uint32_t  toneFlags;
    uint32_t  toneFrequencyMin;
    uint32_t  toneFrequencyMax;
    uint32_t  toneFrequencyStep;
    uint32_t  pcmFlags;
    uint32_t  pcmSampleRates;
    uint32_t  pcmSampleSizes;
    uint32_t  sources;
    uint8_t   numClockSyncConnections;
    uint32_t  numSourceConnections;
    int32_t   syncOffsetMin;
    int32_t   syncOffsetMax;
    uint32_t  features;
} AudioDecoderCapsV2;

/* AudioDecoderCapsV3 structure */

/* Obsolete:
   The following definition for AudioDecoderCapsV3 is obsolete
   as of CDI [version 2] Issue 15.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioDecoderCapsV3_cdi
{
    uint32_t  encodedFormats;
    uint32_t  streamFormats;
    uint32_t  sources;
    uint8_t   numClockSyncConnections;
    int32_t   syncOffsetMin;
    int32_t   syncOffsetMax;
    uint32_t  features;
} AudioDecoderCapsV3;

/* AudioDecoderCapsV4 structure */

/* Obsolete:
   The following definition for AudioDecoderCapsV4 is obsolete
   as of CDI [version 2] Issue 21.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioDecoderCapsV4_cdi
{
    uint32_t  encodedFormats;
    uint32_t  encodedFormatsForPassthrough;
    uint32_t  transcodeOutputFormats;
    uint32_t  streamFormats;
    uint32_t  sources;
    uint8_t   numClockSyncConnections;
    int32_t   syncOffsetMin;
    int32_t   syncOffsetMax;
    uint32_t  features;
} AudioDecoderCapsV4;

/* AudioDecoderCapsV5 structure */
typedef struct AudioDecoderCapsV5_cdi
{
    uint32_t  encodedFormats;
    uint32_t  encodedFormatsForPassthrough;
    uint32_t  transcodeOutputFormats;
    uint32_t  streamFormats;
    uint32_t  sources;
    uint8_t   numClockSyncConnections;
    int32_t   syncOffsetMin;
    int32_t   syncOffsetMax;
    uint32_t  features;
    uint8_t   dolbyDecoderVersion;
} AudioDecoderCapsV5;

/* AudioDecoderConfigurationEx structure */

/* Obsolete:
   The following definition for AudioDecoderConfigurationEx is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioDecoderConfigurationEx_cdi
{
    uint32_t    source;
    uint32_t    streamFormat;
    uint32_t    encodedFormat;
    uint32_t    pcmFlags;
    uint32_t    pcmSampleRate;
    uint8_t     pcmSampleSize;
    uint8_t     streamId;
    DeviceName  sourceDevice;
} AudioDecoderConfigurationEx;

/* Compression Mode Definitions definitions. */
#define AUDIO_DECODER_COMPRESSION_RF_MODE           (1U)
#define AUDIO_DECODER_COMPRESSION_LINE_MODE         (2U)
#define AUDIO_DECODER_COMPRESSION_FULLRANGE_MODE    (3U)

/* Channel Selection Definitions definitions. */
#define AUDIO_DECODER_CHANNEL_DEFAULT       (1U)
#define AUDIO_DECODER_CHANNEL_MONO_LEFT     (2U)
#define AUDIO_DECODER_CHANNEL_MONO_RIGHT    (3U)
#define AUDIO_DECODER_CHANNEL_MONO_MIX      (4U)

/* AudioDecoderConfigurationEx2 structure */
typedef struct AudioDecoderConfigurationEx2_cdi
{
    uint32_t  source;
    uint32_t  streamFormat;
    uint32_t  encodedFormat;
    uint8_t   streamId;
} AudioDecoderConfigurationEx2;

/* AudioDecoderCodecProfileCaps structure */
typedef struct AudioDecoderCodecProfileCaps_cdi
{
    uint32_t  encodedFormat;
    uint32_t  encodedFormatProfiles;
} AudioDecoderCodecProfileCaps;

/* AudioDecoderCodecTranscodeCaps structure */
typedef struct AudioDecoderCodecTranscodeCaps_cdi
{
    uint32_t  transcodeOutputFormat;
    uint32_t  encodedFormats;
} AudioDecoderCodecTranscodeCaps;

/* Audio Decoder Codec Feature definitions. */
#define AUDIO_DECODER_CODEC_FEATURE_CAPS                  (0x00000001U)
#define AUDIO_DECODER_CODEC_FEATURE_CONFIGURE_EX          (0x00000004U)
#define AUDIO_DECODER_CODEC_FEATURE_LOUDNESS_CONFIGURE    (0x00000008U)
/* Obsolete:
	The following definition for AUDIO_DECODER_CODEC_FEATURE_CONFIGURE is obsolete
	as of CDI [version 2] Issue 19.
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define AUDIO_DECODER_CODEC_FEATURE_CONFIGURE             (0x00000002U)

/* AudioDecoderCodecFeatures structure */
typedef struct AudioDecoderCodecFeatures_cdi
{
    uint32_t  encodedFormat;
    uint32_t  features;
} AudioDecoderCodecFeatures;

/* AudioDecoderPCM2CHCaps structure */
typedef struct AudioDecoderPCM2CHCaps_cdi
{
    uint32_t  pcmFormats;
    uint32_t  pcmSampleRates;
    uint8_t   pcmSampleSizes;
} AudioDecoderPCM2CHCaps;

/* AudioDecoderPCMMultiCHCaps structure */
typedef struct AudioDecoderPCMMultiCHCaps_cdi
{
    uint32_t  channelMap;
    uint32_t  pcmFormats;
    uint32_t  pcmSampleRates;
    uint8_t   pcmSampleSizes;
} AudioDecoderPCMMultiCHCaps;

/* AudioDecoderCodecCaps structure */
typedef struct AudioDecoderCodecCaps_cdi
{
    uint32_t  encodedFormat;
    union
    {
        AudioDecoderPCM2CHCaps      pcm2ch;
        AudioDecoderPCMMultiCHCaps  pcmMultiCh;
        uint8_t                     reserved[64];
    } u;
} AudioDecoderCodecCaps;

/* AudioDecoderPCM2CHConfigure structure */
typedef struct AudioDecoderPCM2CHConfigure_cdi
{
    uint32_t  pcmFlags;
    uint32_t  pcmSampleRate;
    uint32_t  pcmSampleSize;
} AudioDecoderPCM2CHConfigure;

/* AudioDecoderWaveFormatEx structure */
typedef struct AudioDecoderWaveFormatEx_cdi
{
    uint16_t  length;
    uint8_t   *data;
} AudioDecoderWaveFormatEx;

/* AudioDecoderCodecConfigure structure */
typedef struct AudioDecoderCodecConfigure_cdi
{
    uint32_t  encodedFormat;
    union
    {
        AudioDecoderPCM2CHConfigure  pcm2ch;
        AudioDecoderWaveFormatEx     waveFormatEx;
        uint8_t                      reserved[64];
    } u;
} AudioDecoderCodecConfigure;

/* AudioDecoderCodecInfo structure */
typedef struct AudioDecoderCodecInfo_cdi
{
    uint16_t  numChannels;
} AudioDecoderCodecInfo;

/* AudioDecoderWaveFormatExtensible structure */
typedef struct AudioDecoderWaveFormatExtensible_cdi
{
    uint16_t  length;
    uint8_t   *data;
} AudioDecoderWaveFormatExtensible;

/* AudioDecoderFlacBlockStreamInfo structure */
typedef struct AudioDecoderFlacBlockStreamInfo_cdi
{
    uint16_t  length;
    uint8_t   *data;
} AudioDecoderFlacBlockStreamInfo;

/* AudioDecoderVorbisHeaders structure */
typedef struct AudioDecoderVorbisHeaders_cdi
{
    uint16_t  length;
    uint8_t   *data;
} AudioDecoderVorbisHeaders;

/* AudioDecoderCodecConfigureEx structure */
typedef struct AudioDecoderCodecConfigureEx_cdi
{
    uint32_t               encodedFormat;
    AudioDecoderCodecInfo  codecInfo;
    union
    {
        AudioDecoderPCM2CHConfigure       pcm2ch;
        AudioDecoderWaveFormatEx          waveFormatEx;
        AudioDecoderWaveFormatExtensible  waveFormatExtensible;
        AudioDecoderFlacBlockStreamInfo   flacBlockStreamInfo;
        AudioDecoderVorbisHeaders         vorbisHeaders;
        uint8_t                           reserved[64];
    } u;
} AudioDecoderCodecConfigureEx;

/* AudioDecoderCodecLoudnessCaps structure */
typedef struct AudioDecoderCodecLoudnessCaps_cdi
{
    uint32_t  encodedFormat;
    int16_t   targetLevelMax;
    uint16_t  targetLevelStep;
} AudioDecoderCodecLoudnessCaps;

/* AudioDecoderCodecLoudnessConfigure structure */
typedef struct AudioDecoderCodecLoudnessConfigure_cdi
{
    int      ignorePRLControl;
    int16_t  targetLevel;
} AudioDecoderCodecLoudnessConfigure;

/* Stream ID definitions. */
#define AUDIO_DECODER_IGNORE_ID    (0xFFU)

/* AudioDecoderConfigurationEx3 structure */
typedef struct AudioDecoderConfigurationEx3_cdi
{
    uint32_t  source;
    uint32_t  streamFormat;
    uint32_t  encodedFormat;
    uint8_t   streamId;
    uint32_t  pipelineMode;
    uint32_t  destMemoryRegion;
} AudioDecoderConfigurationEx3;

/* AudioDecoderPacketDescriptor structure */
typedef struct AudioDecoderPacketDescriptor_cdi
{
    size_t   pesHeaderSize;
    uint8_t  *pesHeader;
    size_t   esDataSize;
    uint8_t  esInjectionMode;
    uint8_t  streamId;
    union
    {
        void  *esData;
        void  *esDataHandle;
    } es;
} AudioDecoderPacketDescriptor;

/* AudioDecoderPacketList structure */
typedef struct AudioDecoderPacketList_cdi
{
    uint32_t                      numPackets;
    AudioDecoderPacketDescriptor  *packets;
} AudioDecoderPacketList;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == AUDIO_DECODER_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define AUDIO_DECODER_SUBSCRIBE_EVENTS                       (int)CDI_IOW_I(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+0U))

/* int ioctl(int fd,
             int request == AUDIO_DECODER_GET_EVENTS,
             int *events);
*/
#define AUDIO_DECODER_GET_EVENTS                             (int)CDI_IOR_I(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+1U))

/* int ioctl(int fd,
             int request == AUDIO_DECODER_GET_CLOCK_SYNC_CONNECTION_IDS,
             int *clockSyncIds);
*/
#define AUDIO_DECODER_GET_CLOCK_SYNC_CONNECTION_IDS          (int)CDI_IOR_I(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+2U))

/* int ioctl(int fd,
             int request == AUDIO_DECODER_GET_CAPS,
             AudioDecoderCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_DECODER_GET_CAPS
   is obsolete as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_GET_CAPS                               (int)CDI_IOR_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+3U), AudioDecoderCaps)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_ATTACH_CLOCK_SYNC,
             int clockSyncId);
*/
#define AUDIO_DECODER_ATTACH_CLOCK_SYNC                      (int)CDI_IOW_I(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+4U))

/* int ioctl(int fd,
             int request == AUDIO_DECODER_CONFIGURE,
             AudioDecoderConfiguration *config);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_DECODER_CONFIGURE
   is obsolete as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_CONFIGURE                              (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+5U), AudioDecoderConfiguration)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_START);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_DECODER_START
   is obsolete as of CDI [version 2] Issue 6.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_START                                  (int)CDI_IO(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+6U))

/* int ioctl(int fd,
             int request == AUDIO_DECODER_STOP);
*/
#define AUDIO_DECODER_STOP                                   (int)CDI_IO(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+7U))

/* int ioctl(int fd,
             int request == AUDIO_DECODER_FLUSH_RATE_BUFFER);
*/
#define AUDIO_DECODER_FLUSH_RATE_BUFFER                      (int)CDI_IO(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+8U))

/* int ioctl(int fd,
             int request == AUDIO_DECODER_GET_RATE_BUFFER_STATE,
             AudioDecoderRateBufferState *state);
*/
#define AUDIO_DECODER_GET_RATE_BUFFER_STATE                  (int)CDI_IOR_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+9U), AudioDecoderRateBufferState)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_SET_LOW_THRESHOLD,
             size_t *level);
*/
#define AUDIO_DECODER_SET_LOW_THRESHOLD                      (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+10U), size_t)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_START_TONE,
             AudioDecoderTone *tone);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_DECODER_START_TONE
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_START_TONE                             (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+11U), AudioDecoderTone)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_STOP_TONE);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_DECODER_STOP_TONE
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_STOP_TONE                              (int)CDI_IO(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+12U))

/* int ioctl(int fd,
             int request == AUDIO_DECODER_HEAVY_COMPRESSION_MODE_CONTROL,
             int control);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_DECODER_HEAVY_COMPRESSION_MODE_CONTROL
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_HEAVY_COMPRESSION_MODE_CONTROL         (int)CDI_IOW_I(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+13U))

/* int ioctl(int fd,
             int request == AUDIO_DECODER_DYNAMIC_RANGE_CONTROL,
             int control);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_DECODER_DYNAMIC_RANGE_CONTROL
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_DYNAMIC_RANGE_CONTROL                  (int)CDI_IOW_I(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+14U))

/* int ioctl(int fd,
             int request == AUDIO_DECODER_DYNAMIC_RANGE_CONFIGURE,
             AudioDecoderDynamicRange *arg);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_DECODER_DYNAMIC_RANGE_CONFIGURE
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_DYNAMIC_RANGE_CONFIGURE                (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+15U), AudioDecoderDynamicRange)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_DIALOG_NORMALIZATION_CONTROL,
             int control);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_DECODER_DIALOG_NORMALIZATION_CONTROL
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_DIALOG_NORMALIZATION_CONTROL           (int)CDI_IOW_I(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+16U))

/* int ioctl(int fd,
             int request == AUDIO_DECODER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define AUDIO_DECODER_GET_CAPS_EX_VERSIONS                   (int)CDI_IOR_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+17U), uint32_t)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_GET_CAPS_EX,
             AudioDecoderCapsEx *arg);
*/
#define AUDIO_DECODER_GET_CAPS_EX                            (int)CDI_IORW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+18U), AudioDecoderCapsEx)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_GET_SOURCE_CONNECTION_NAME,
             ConnectionName *name);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_DECODER_GET_SOURCE_CONNECTION_NAME
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_GET_SOURCE_CONNECTION_NAME             (int)CDI_IORW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+19U), ConnectionName)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_CONFIGURE_EX,
             AudioDecoderConfigurationEx *config);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_DECODER_CONFIGURE_EX
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_CONFIGURE_EX                           (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+20U), AudioDecoderConfigurationEx)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_SET_SYNC_OFFSET,
             int32_t *offset);
*/
#define AUDIO_DECODER_SET_SYNC_OFFSET                        (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+21U), int32_t)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_DISCARD_CONTROL,
             int control);
*/
#define AUDIO_DECODER_DISCARD_CONTROL                        (int)CDI_IOW_I(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+22U))

/* int ioctl(int fd,
             int request == AUDIO_DECODER_START_EX);
*/
#define AUDIO_DECODER_START_EX                               (int)CDI_IO(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+23U))

/* int ioctl(int fd,
             int request == AUDIO_DECODER_SET_COMPRESSION_MODE,
             int mode);
*/
#define AUDIO_DECODER_SET_COMPRESSION_MODE                   (int)CDI_IOW_I(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+24U))

/* int ioctl(int fd,
             int request == AUDIO_DECODER_SELECT_CHANNEL,
             int channel);
*/
#define AUDIO_DECODER_SELECT_CHANNEL                         (int)CDI_IOW_I(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+25U))

/* int ioctl(int fd,
             int request == AUDIO_DECODER_CONFIGURE_EX2,
             AudioDecoderConfigurationEx2 *config);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_DECODER_CONFIGURE_EX2
   is obsolete as of CDI [version 2] Issue 25.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_CONFIGURE_EX2                          (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+26U), AudioDecoderConfigurationEx2)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_GET_CODEC_PROFILE_CAPS,
             AudioDecoderCodecProfileCaps *arg);
*/
#define AUDIO_DECODER_GET_CODEC_PROFILE_CAPS                 (int)CDI_IORW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+27U), AudioDecoderCodecProfileCaps)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_GET_TRANSCODE_CAPS,
             AudioDecoderCodecTranscodeCaps *arg);
*/
#define AUDIO_DECODER_GET_TRANSCODE_CAPS                     (int)CDI_IORW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+28U), AudioDecoderCodecTranscodeCaps)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_TRANSCODE_CONFIGURE,
             uint32_t *transcodeOutputFormat);
*/
#define AUDIO_DECODER_TRANSCODE_CONFIGURE                    (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+29U), uint32_t)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_GET_CODEC_FEATURES,
             AudioDecoderCodecFeatures *arg);
*/
#define AUDIO_DECODER_GET_CODEC_FEATURES                     (int)CDI_IORW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+30U), AudioDecoderCodecFeatures)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_GET_CODEC_CAPS,
             AudioDecoderCodecCaps *arg);
*/
#define AUDIO_DECODER_GET_CODEC_CAPS                         (int)CDI_IORW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+31U), AudioDecoderCodecCaps)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_CODEC_CONFIGURE,
             AudioDecoderCodecConfigure *config);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_DECODER_CODEC_CONFIGURE
   is obsolete as of CDI [version 2] Issue 19.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_DECODER_CODEC_CONFIGURE                        (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+32U), AudioDecoderCodecConfigure)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_CODEC_CONFIGURE_EX,
             AudioDecoderCodecConfigureEx *config);
*/
#define AUDIO_DECODER_CODEC_CONFIGURE_EX                     (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+33U), AudioDecoderCodecConfigureEx)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_CODEC_GET_LOUDNESS_CAPS,
             AudioDecoderCodecLoudnessCaps *arg);
*/
#define AUDIO_DECODER_CODEC_GET_LOUDNESS_CAPS                (int)CDI_IORW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+34U), AudioDecoderCodecLoudnessCaps)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_CODEC_LOUDNESS_CONFIGURE,
             AudioDecoderCodecLoudnessConfigure *config);
*/
#define AUDIO_DECODER_CODEC_LOUDNESS_CONFIGURE               (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+35U), AudioDecoderCodecLoudnessConfigure)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_GET_PTS,
             PTS *arg);
*/
#define AUDIO_DECODER_GET_PTS                                (int)CDI_IOR_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+36U), PTS)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_CONFIGURE_EX3,
             AudioDecoderConfigurationEx3 *config);
*/
#define AUDIO_DECODER_CONFIGURE_EX3                          (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+37U), AudioDecoderConfigurationEx3)

/* int ioctl(int fd,
             int request == AUDIO_DECODER_PACKET_LIST_READY,
             AudioDecoderPacketList *packetList);
*/
#define AUDIO_DECODER_PACKET_LIST_READY                      (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_AUDDEC_BASE+38U), AudioDecoderPacketList)

#endif
/* End of File. */
