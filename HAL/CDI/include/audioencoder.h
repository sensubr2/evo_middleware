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
CDI header file for the audio encoder device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_AUDIOENCODER_H__
#define __NDS_CDI_AUDIOENCODER_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define AUDIO_ENCODER_CAP_V0    (0x00000001U)

/* Event definitions. */
#define AUDIO_ENCODER_EVENT_UNRECOVERABLE_ERROR         (0x00000001U)
#define AUDIO_ENCODER_EVENT_DATA_DISCARDED              (0x00000002U)
#define AUDIO_ENCODER_EVENT_CEILING_BITRATE_EXCEEDED    (0x00000004U)

/* Audio Encoded Format definitions. */
#define AUDIO_ENCODER_ENCODED_MPEG_ISO    (0x00000001U)
#define AUDIO_ENCODER_ENCODED_AAC_ADTS    (0x00000002U)
#define AUDIO_ENCODER_ENCODED_AAC_LOAS    (0x00000004U)

/* Audio Sample Rate definitions. */
#define AUDIO_ENCODER_SAMPLE_RATE_8_KHZ         (0x00000001U)
#define AUDIO_ENCODER_SAMPLE_RATE_11_025_KHZ    (0x00000002U)
#define AUDIO_ENCODER_SAMPLE_RATE_12_KHZ        (0x00000004U)
#define AUDIO_ENCODER_SAMPLE_RATE_16_KHZ        (0x00000008U)
#define AUDIO_ENCODER_SAMPLE_RATE_22_05_KHZ     (0x00000010U)
#define AUDIO_ENCODER_SAMPLE_RATE_24_KHZ        (0x00000020U)
#define AUDIO_ENCODER_SAMPLE_RATE_32_KHZ        (0x00000040U)
#define AUDIO_ENCODER_SAMPLE_RATE_44_1_KHZ      (0x00000080U)
#define AUDIO_ENCODER_SAMPLE_RATE_48_KHZ        (0x00000100U)
#define AUDIO_ENCODER_SAMPLE_RATE_64_KHZ        (0x00000200U)
#define AUDIO_ENCODER_SAMPLE_RATE_88_2_KHZ      (0x00000400U)
#define AUDIO_ENCODER_SAMPLE_RATE_96_KHZ        (0x00000800U)
#define AUDIO_ENCODER_SAMPLE_RATE_AUTO          (0x80000000U)

/* Audio Bitrate definitions. */
#define AUDIO_ENCODER_BITRATE_16_KBPS      (0x00000001U)
#define AUDIO_ENCODER_BITRATE_20_KBPS      (0x00000002U)
#define AUDIO_ENCODER_BITRATE_32_KBPS      (0x00000003U)
#define AUDIO_ENCODER_BITRATE_40_KBPS      (0x00000004U)
#define AUDIO_ENCODER_BITRATE_44_1_KBPS    (0x00000005U)
#define AUDIO_ENCODER_BITRATE_48_KBPS      (0x00000006U)
#define AUDIO_ENCODER_BITRATE_50_KBPS      (0x00000007U)
#define AUDIO_ENCODER_BITRATE_52_KBPS      (0x00000008U)
#define AUDIO_ENCODER_BITRATE_56_KBPS      (0x00000009U)
#define AUDIO_ENCODER_BITRATE_64_KBPS      (0x0000000AU)
#define AUDIO_ENCODER_BITRATE_80_KBPS      (0x0000000BU)
#define AUDIO_ENCODER_BITRATE_96_KBPS      (0x0000000CU)
#define AUDIO_ENCODER_BITRATE_100_KBPS     (0x0000000DU)
#define AUDIO_ENCODER_BITRATE_112_KBPS     (0x0000000EU)
#define AUDIO_ENCODER_BITRATE_128_KBPS     (0x0000000FU)
#define AUDIO_ENCODER_BITRATE_160_KBPS     (0x00000010U)
#define AUDIO_ENCODER_BITRATE_192_KBPS     (0x00000011U)
#define AUDIO_ENCODER_BITRATE_200_KBPS     (0x00000012U)
#define AUDIO_ENCODER_BITRATE_224_KBPS     (0x00000013U)
#define AUDIO_ENCODER_BITRATE_256_KBPS     (0x00000014U)
#define AUDIO_ENCODER_BITRATE_300_KBPS     (0x00000015U)
#define AUDIO_ENCODER_BITRATE_320_KBPS     (0x00000016U)

/* Codec Profiles definitions. */
#define AUDIO_ENCODER_CODEC_PROF_MPEG_ISO_11172_P3_L1    (0x00000001U)
#define AUDIO_ENCODER_CODEC_PROF_MPEG_ISO_11172_P3_L2    (0x00000002U)
#define AUDIO_ENCODER_CODEC_PROF_MPEG_ISO_11172_P3_L3    (0x00000004U)
#define AUDIO_ENCODER_CODEC_PROF_MPEG_ISO_13818_P3_L1    (0x00000008U)
#define AUDIO_ENCODER_CODEC_PROF_MPEG_ISO_13818_P3_L2    (0x00000010U)
#define AUDIO_ENCODER_CODEC_PROF_MPEG_ISO_13818_P3_L3    (0x00000020U)

/* Codec Profiles definitions. */
#define AUDIO_ENCODER_CODEC_PROF_AAC_LC       (0x00000001U)
#define AUDIO_ENCODER_CODEC_PROF_AAC_HE       (0x00000002U)
#define AUDIO_ENCODER_CODEC_PROF_AAC_HE_V2    (0x00000004U)

/* Codec Profile Level definitions. */
#define AUDIO_ENCODER_CODEC_PROF_LEVEL_AAC_L1    (0x00000001U)
#define AUDIO_ENCODER_CODEC_PROF_LEVEL_AAC_L2    (0x00000002U)
#define AUDIO_ENCODER_CODEC_PROF_LEVEL_AAC_L3    (0x00000004U)
#define AUDIO_ENCODER_CODEC_PROF_LEVEL_AAC_L4    (0x00000008U)
#define AUDIO_ENCODER_CODEC_PROF_LEVEL_AAC_L5    (0x00000010U)

/* MPEG ISO Header Flag definitions. */
#define AUDIO_ENCODER_MPEG_ISO_HEADER_PRIVATE_BIT      (0x00800000U)
#define AUDIO_ENCODER_MPEG_ISO_HEADER_COPYRIGHT_BIT    (0x10000000U)
#define AUDIO_ENCODER_MPEG_ISO_HEADER_ORIGINAL_BIT     (0x20000000U)

/* MPEG ISO Specific Feature definitions. */
#define AUDIO_ENCODER_MPEG_ISO_FEATURE_CAN_GENERATE_CRC    (0x00000001U)
#define AUDIO_ENCODER_MPEG_ISO_FEATURE_CAN_SET_EMPHASIS    (0x00000002U)

/* MPEG ISO Audio Emphasis definitions. */
#define AUDIO_ENCODER_MPEG_ISO_EMPHASIS_NONE         (0x00U)
#define AUDIO_ENCODER_MPEG_ISO_EMPHASIS_50_15        (0x01U)
#define AUDIO_ENCODER_MPEG_ISO_EMPHASIS_CCITT_J17    (0x03U)

/* AudioEncoderMPEGISOCaps structure */
typedef struct AudioEncoderMPEGISOCaps_cdi
{
    uint32_t  features;
} AudioEncoderMPEGISOCaps;

/* AudioEncoderMPEGISOParams structure */
typedef struct AudioEncoderMPEGISOParams_cdi
{
    uint32_t  headerflags;
    uint8_t   generateCRC;
    uint8_t   emphasis;
} AudioEncoderMPEGISOParams;

/* Audio Encoder MPEG ISO Reconfigure Field  definitions. */
#define AUDIO_ENCODER_MPEGISO_RECONFIG_FIELD_HEADER_FLAGS    (0x00000001U)
#define AUDIO_ENCODER_MPEGISO_RECONFIG_FIELD_GENERATE_CRC    (0x00000002U)
#define AUDIO_ENCODER_MPEGISO_RECONFIG_FIELD_EMPHASIS        (0x00000004U)

/* AudioEncoderMPEGISOReconfigureCaps structure */
typedef struct AudioEncoderMPEGISOReconfigureCaps_cdi
{
    uint32_t  reconfigureFields;
} AudioEncoderMPEGISOReconfigureCaps;

/* AudioEncoderCapsEx structure */
typedef struct AudioEncoderCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} AudioEncoderCapsEx;

/* Audio Encoder Features definitions. */
#define AUDIO_ENCODER_FEATURE_SHARED_HARDWARE_ENCODER    (0x00000001U)
#define AUDIO_ENCODER_FEATURE_CAN_SHARE_SOURCE           (0x00000002U)
#define AUDIO_ENCODER_FEATURE_MONO_MIX                   (0x00000004U)
#define AUDIO_ENCODER_FEATURE_UNRECOVERABLE_ERROR        (0x00000008U)
#define AUDIO_ENCODER_FEATURE_RESTRICTED_RECONFIGURE     (0x00000010U)

/* AudioEncoderCapsV0 structure */
typedef struct AudioEncoderCapsV0_cdi
{
    uint32_t  features;
    uint32_t  encodedFormats;
    uint8_t   sharedHardwareEncoderIndex;
    uint8_t   numSourceConnections;
} AudioEncoderCapsV0;

/* AudioEncoderCodecCaps structure */
typedef struct AudioEncoderCodecCaps_cdi
{
    uint32_t  encodedFormat;
    uint32_t  encodedFormatProfiles;
    uint32_t  features;
    uint8_t   rateControls;
    union
    {
        AudioEncoderMPEGISOCaps  mpegISO;
        uint8_t                  reserved[64];
    } u;
} AudioEncoderCodecCaps;

/* AudioEncoderCodecProfileCaps structure */
typedef struct AudioEncoderCodecProfileCaps_cdi
{
    uint32_t  encodedFormat;
    uint32_t  encodedFormatProfile;
    uint32_t  encodedFormatProfileLevels;
} AudioEncoderCodecProfileCaps;

/* AudioEncoderCodecProfileLevelCaps structure */
typedef struct AudioEncoderCodecProfileLevelCaps_cdi
{
    uint32_t  encodedFormat;
    uint32_t  encodedFormatProfile;
    uint32_t  encodedFormatProfileLevel;
    uint32_t  sampleRates;
} AudioEncoderCodecProfileLevelCaps;

/* AudioEncoderCodecProfileNumBitRates structure */
typedef struct AudioEncoderCodecProfileNumBitRates_cdi
{
    uint32_t  encodedFormat;
    uint32_t  encodedFormatProfile;
    uint32_t  encodedFormatProfileLevel;
    uint32_t  sampleRate;
    uint16_t  numBitRates;
} AudioEncoderCodecProfileNumBitRates;

/* AudioEncoderCodecProfileBitRateCaps structure */
typedef struct AudioEncoderCodecProfileBitRateCaps_cdi
{
    uint32_t  encodedFormat;
    uint32_t  encodedFormatProfile;
    uint32_t  encodedFormatProfileLevel;
    uint32_t  sampleRate;
    uint16_t  numBitRates;
    uint32_t  *bitRates;
} AudioEncoderCodecProfileBitRateCaps;

/* Audio Channel Selection definitions. */
#define AUDIO_ENCODER_CHANNEL_DEFAULT     (1U)
#define AUDIO_ENCODER_CHANNEL_MONO_MIX    (2U)

/* AudioEncoderConfigure structure */
typedef struct AudioEncoderConfigure_cdi
{
    uint8_t   priority;
    uint32_t  encodedFormat;
    uint32_t  encodedFormatProfile;
    uint32_t  encodedFormatProfileLevel;
    uint8_t   rateControl;
    uint32_t  ceilingBitRate;
    uint32_t  averageBitRate;
    uint32_t  sampleRate;
    uint8_t   channelSelect;
    union
    {
        AudioEncoderMPEGISOParams  mpegISO;
        uint8_t                    reserved[64];
    } u;
} AudioEncoderConfigure;

/* AudioEncoderReconfigure structure */
typedef struct AudioEncoderReconfigure_cdi
{
    uint32_t  encodedFormat;
    uint32_t  ceilingBitRate;
    uint32_t  averageBitRate;
    uint32_t  sampleRate;
    union
    {
        AudioEncoderMPEGISOParams  mpegISO;
        uint8_t                    reserved[64];
    } u;
} AudioEncoderReconfigure;

/* Audio Encoder Reconfigure Field definitions. */
#define AUDIO_ENCODER_RECONFIG_FIELD_CEILING_BITRATE    (0x00000001U)
#define AUDIO_ENCODER_RECONFIG_FIELD_AVERAGE_BITRATE    (0x00000002U)
#define AUDIO_ENCODER_RECONFIG_FIELD_SAMPLE_RATE        (0x00000004U)

/* AudioEncoderReconfigureCaps structure */
typedef struct AudioEncoderReconfigureCaps_cdi
{
    uint32_t  reconfigureFields;
} AudioEncoderReconfigureCaps;

/* AudioEncoderCodecReconfigureCaps structure */
typedef struct AudioEncoderCodecReconfigureCaps_cdi
{
    uint32_t  encodedFormat;
    union
    {
        AudioEncoderMPEGISOReconfigureCaps  mpegISO;
        uint8_t                             reserved[8];
    } u;
} AudioEncoderCodecReconfigureCaps;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define AUDIO_ENCODER_SUBSCRIBE_EVENTS                       (int)CDI_IOW_I(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+0U))

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_GET_EVENTS,
             int *events);
*/
#define AUDIO_ENCODER_GET_EVENTS                             (int)CDI_IOR_I(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+1U))

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define AUDIO_ENCODER_GET_CAPS_EX_VERSIONS                   (int)CDI_IOR_T(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_GET_CAPS_EX,
             AudioEncoderCapsEx  *caps);
*/
#define AUDIO_ENCODER_GET_CAPS_EX                            (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+3U), AudioEncoderCapsEx )

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_GET_CONNECTION_NAME,
             ConnectionName *name);
*/
#define AUDIO_ENCODER_GET_CONNECTION_NAME                    (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+4U), ConnectionName)

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_GET_CODEC_CAPS,
             AudioEncoderCodecCaps  *arg);
*/
#define AUDIO_ENCODER_GET_CODEC_CAPS                         (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+5U), AudioEncoderCodecCaps )

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_GET_CODEC_PROFILE_CAPS,
             AudioEncoderCodecProfileCaps  *arg);
*/
#define AUDIO_ENCODER_GET_CODEC_PROFILE_CAPS                 (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+6U), AudioEncoderCodecProfileCaps )

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_GET_CODEC_PROFILE_LEVEL_CAPS,
             AudioEncoderCodecProfileLevelCaps  *arg);
*/
#define AUDIO_ENCODER_GET_CODEC_PROFILE_LEVEL_CAPS           (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+7U), AudioEncoderCodecProfileLevelCaps )

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_GET_CODEC_PROFILE_NUM_BITRATES,
             AudioEncoderCodecProfileNumBitRates  *arg);
*/
#define AUDIO_ENCODER_GET_CODEC_PROFILE_NUM_BITRATES         (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+8U), AudioEncoderCodecProfileNumBitRates )

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_GET_CODEC_PROFILE_BITRATE_CAPS,
             AudioEncoderCodecProfileBitRateCaps  *arg);
*/
#define AUDIO_ENCODER_GET_CODEC_PROFILE_BITRATE_CAPS         (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+9U), AudioEncoderCodecProfileBitRateCaps )

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_ATTACH_SOURCE,
             DeviceName *arg);
*/
#define AUDIO_ENCODER_ATTACH_SOURCE                          (int)CDI_IOW_T(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+10U), DeviceName)

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_CONFIGURE,
             AudioEncoderConfigure  *config);
*/
#define AUDIO_ENCODER_CONFIGURE                              (int)CDI_IOW_T(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+11U), AudioEncoderConfigure )

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_START);
*/
#define AUDIO_ENCODER_START                                  (int)CDI_IO(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+12U))

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_STOP);
*/
#define AUDIO_ENCODER_STOP                                   (int)CDI_IO(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+13U))

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_RECONFIGURE,
             AudioEncoderReconfigure *reconfig);
*/
#define AUDIO_ENCODER_RECONFIGURE                            (int)CDI_IOW_T(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+14U), AudioEncoderReconfigure)

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_GET_RECONFIGURE_CAPS,
             AudioEncoderReconfigureCaps *reconfig);
*/
#define AUDIO_ENCODER_GET_RECONFIGURE_CAPS                   (int)CDI_IOR_T(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+15U), AudioEncoderReconfigureCaps)

/* int ioctl(int fd,
             int request == AUDIO_ENCODER_GET_CODEC_RECONFIGURE_CAPS,
             AudioEncoderCodecReconfigureCaps *reconfig);
*/
#define AUDIO_ENCODER_GET_CODEC_RECONFIGURE_CAPS             (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_AUDENC_BASE+16U), AudioEncoderCodecReconfigureCaps)

#endif
/* End of File. */
