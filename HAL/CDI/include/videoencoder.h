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
CDI header file for the video encoder device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_VIDEOENCODER_H__
#define __NDS_CDI_VIDEOENCODER_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define VIDEO_ENCODER_CAP_V0    (0x00000001U)

/* Event definitions. */
#define VIDEO_ENCODER_EVENT_UNRECOVERABLE_ERROR         (0x00000001U)
#define VIDEO_ENCODER_EVENT_DATA_DISCARDED              (0x00000002U)
#define VIDEO_ENCODER_EVENT_CEILING_BITRATE_EXCEEDED    (0x00000004U)

/* Video Encoded Format definitions. */
#define VIDEO_ENCODER_ENCODED_FORMAT_MPEG2        (0x00000002U)
#define VIDEO_ENCODER_ENCODED_FORMAT_MPEG4_AVC    (0x00000004U)

/* Codec Profile definitions. */
#define VIDEO_ENCODER_CODEC_PROF_MPEG2_SP            (0x00000001U)
#define VIDEO_ENCODER_CODEC_PROF_MPEG2_MP            (0x00000002U)
#define VIDEO_ENCODER_CODEC_PROF_MPEG2_422P          (0x00000004U)
#define VIDEO_ENCODER_CODEC_PROF_MPEG2_SNR           (0x00000008U)
#define VIDEO_ENCODER_CODEC_PROF_MPEG2_SP_SPATIAL    (0x00000010U)
#define VIDEO_ENCODER_CODEC_PROF_MPEG2_HP            (0x00000020U)

/* Codec Profile definitions. */
#define VIDEO_ENCODER_CODEC_PROF_MPEG4_AVC_CBP       (0x00000001U)
#define VIDEO_ENCODER_CODEC_PROF_MPEG4_AVC_BP        (0x00000002U)
#define VIDEO_ENCODER_CODEC_PROF_MPEG4_AVC_XP        (0x00000004U)
#define VIDEO_ENCODER_CODEC_PROF_MPEG4_AVC_MP        (0x00000008U)
#define VIDEO_ENCODER_CODEC_PROF_MPEG4_AVC_HiP       (0x00000010U)
#define VIDEO_ENCODER_CODEC_PROF_MPEG4_AVC_Hi10P     (0x00000020U)
#define VIDEO_ENCODER_CODEC_PROF_MPEG4_AVC_Hi422P    (0x00000040U)
#define VIDEO_ENCODER_CODEC_PROF_MPEG4_AVC_Hi444P    (0x00000080U)

/* Codec Profile Levels definitions. */
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG2_LL      (0x00000001U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG2_ML      (0x00000002U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG2_H_14    (0x00000004U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG2_HL      (0x00000008U)

/* Codec Profile Levels definitions. */
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG4_AVC_L1      (0x00000001U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG4_AVC_L1b     (0x00000002U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG4_AVC_L1_1    (0x00000004U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG4_AVC_L1_2    (0x00000008U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG4_AVC_L1_3    (0x00000010U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG4_AVC_L2      (0x00000020U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG4_AVC_L2_1    (0x00000040U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG4_AVC_L2_2    (0x00000080U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG4_AVC_L3      (0x00000100U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG4_AVC_L3_1    (0x00000200U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG4_AVC_L3_2    (0x00000400U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG4_AVC_L4      (0x00000800U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG4_AVC_L4_1    (0x00001000U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG4_AVC_L4_2    (0x00002000U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG4_AVC_L5      (0x00004000U)
#define VIDEO_ENCODER_CODEC_PROF_LEVEL_MPEG4_AVC_L5_1    (0x00008000U)

/* Scan Type definitions. */
#define VIDEO_ENCODER_SCAN_TYPE_PROGRESSIVE    (0x01U)
#define VIDEO_ENCODER_SCAN_TYPE_INTERLACED     (0x02U)

/* Video Frame Rate definitions. */
#define VIDEO_ENCODER_FRAME_RATE_23_976    (0x00000001U)
#define VIDEO_ENCODER_FRAME_RATE_24        (0x00000002U)
#define VIDEO_ENCODER_FRAME_RATE_25        (0x00000004U)
#define VIDEO_ENCODER_FRAME_RATE_29_97     (0x00000008U)
#define VIDEO_ENCODER_FRAME_RATE_30        (0x00000010U)
#define VIDEO_ENCODER_FRAME_RATE_50        (0x00000020U)
#define VIDEO_ENCODER_FRAME_RATE_59_94     (0x00000040U)
#define VIDEO_ENCODER_FRAME_RATE_60        (0x00000080U)
#define VIDEO_ENCODER_FRAME_RATE_7_493     (0x00000100U)
#define VIDEO_ENCODER_FRAME_RATE_10        (0x00000200U)
#define VIDEO_ENCODER_FRAME_RATE_11_988    (0x00000400U)
#define VIDEO_ENCODER_FRAME_RATE_12        (0x00000800U)
#define VIDEO_ENCODER_FRAME_RATE_12_5      (0x00001000U)
#define VIDEO_ENCODER_FRAME_RATE_14_985    (0x00002000U)
#define VIDEO_ENCODER_FRAME_RATE_15        (0x00004000U)
#define VIDEO_ENCODER_FRAME_RATE_20        (0x00008000U)

/* MPEG-2 GOP Type definitions. */
#define VIDEO_ENCODER_MPEG2_GOP_TYPE_OPEN      (0x01U)
#define VIDEO_ENCODER_MPEG2_GOP_TYPE_CLOSED    (0x02U)

/* Display Aspect Ratio definitions. */
#define VIDEO_ENCODER_DISPLAY_ASPECT_RATIO_1_1     (0x00000001U)
#define VIDEO_ENCODER_DISPLAY_ASPECT_RATIO_4_3     (0x00000002U)
#define VIDEO_ENCODER_DISPLAY_ASPECT_RATIO_16_9    (0x00000004U)

/* VideoEncoderMPEG2Caps structure */
typedef struct VideoEncoderMPEG2Caps_cdi
{
    uint8_t   gopTypes;
    uint32_t  gopLengthMax;
    uint32_t  numBframesMax;
    uint32_t  displayAspectRatios;
} VideoEncoderMPEG2Caps;

/* VideoEncoderMPEG2Configure structure */
typedef struct VideoEncoderMPEG2Configure_cdi
{
    uint8_t   gopType;
    uint32_t  gopLength;
    uint32_t  numBframes;
    uint32_t  displayAspectRatio;
} VideoEncoderMPEG2Configure;

/* Video Encoder MPEG-2 Reconfigure Field definitions. */
#define VIDEO_ENCODER_MPEG2_RECONFIG_FIELD_GOP_TYPE       (0x00000001U)
#define VIDEO_ENCODER_MPEG2_RECONFIG_FIELD_GOP_LENGTH     (0x00000002U)
#define VIDEO_ENCODER_MPEG2_RECONFIG_FIELD_NUM_BFRAMES    (0x00000004U)

/* VideoEncoderMPEG2ReconfigureCaps structure */
typedef struct VideoEncoderMPEG2ReconfigureCaps_cdi
{
    uint32_t  reconfigureFields;
} VideoEncoderMPEG2ReconfigureCaps;

/* VideoEncoderMPEG2Reconfigure structure */
typedef struct VideoEncoderMPEG2Reconfigure_cdi
{
    uint8_t   gopType;
    uint32_t  gopLength;
    uint32_t  numBframes;
} VideoEncoderMPEG2Reconfigure;

/* MPEG-4 AVC Entropy Mode  definitions. */
#define VIDEO_ENCODER_MPEG4_AVC_ENTROPY_MODE_CAVLC    (0x01U)
#define VIDEO_ENCODER_MPEG4_AVC_ENTROPY_MODE_CABAC    (0x02U)

/* MPEG-4 AVC RAU Type definitions. */
#define VIDEO_ENCODER_MPEG4_AVC_RAU_TYPE_OPEN      (0x01U)
#define VIDEO_ENCODER_MPEG4_AVC_RAU_TYPE_CLOSED    (0x02U)

/* Sample Aspect Ratio (SAR) definitions. */
#define VIDEO_ENCODER_MPEG4_AVC_SAR_UNSPECIFIED    (0U)
#define VIDEO_ENCODER_MPEG4_AVC_SAR_1_1            (1U)
#define VIDEO_ENCODER_MPEG4_AVC_SAR_12_11          (2U)
#define VIDEO_ENCODER_MPEG4_AVC_SAR_10_11          (3U)
#define VIDEO_ENCODER_MPEG4_AVC_SAR_16_11          (4U)
#define VIDEO_ENCODER_MPEG4_AVC_SAR_40_33          (5U)
#define VIDEO_ENCODER_MPEG4_AVC_SAR_24_11          (6U)
#define VIDEO_ENCODER_MPEG4_AVC_SAR_20_11          (7U)
#define VIDEO_ENCODER_MPEG4_AVC_SAR_32_11          (8U)
#define VIDEO_ENCODER_MPEG4_AVC_SAR_80_33          (9U)
#define VIDEO_ENCODER_MPEG4_AVC_SAR_18_11          (10U)
#define VIDEO_ENCODER_MPEG4_AVC_SAR_15_11          (11U)
#define VIDEO_ENCODER_MPEG4_AVC_SAR_64_33          (12U)
#define VIDEO_ENCODER_MPEG4_AVC_SAR_160_99         (13U)
#define VIDEO_ENCODER_MPEG4_AVC_SAR_EXTENDED       (255U)

/* Key Frame Generation Mode. definitions. */
#define VIDEO_ENCODER_MPEG4_AVC_KEY_FRAME_IDR          (0x01U)
#define VIDEO_ENCODER_MPEG4_AVC_KEY_FRAME_IDR_AND_I    (0x02U)

/* VideoEncoderMPEG4AVCCaps structure */
typedef struct VideoEncoderMPEG4AVCCaps_cdi
{
    uint8_t   entropyModes;
    uint8_t   rauTypes;
    uint32_t  rauLengthMax;
    uint32_t  numBframesMax;
    uint8_t   keyFrameModes;
    uint8_t   restrictedSampleAspectRatioFlag;
    uint32_t  restrictedSampleAspectRatio;
} VideoEncoderMPEG4AVCCaps;

/* VideoEncoderMPEG4AVCConfigure structure */
typedef struct VideoEncoderMPEG4AVCConfigure_cdi
{
    uint8_t   entropyMode;
    uint8_t   rauType;
    uint32_t  rauLength;
    uint32_t  numBframes;
    uint32_t  sampleAspectRatio;
    uint16_t  extendedSampleAspectRatioWidth;
    uint16_t  extendedSampleAspectRatioHeight;
    uint8_t   keyFrameMode;
} VideoEncoderMPEG4AVCConfigure;

/* Video Encoder MPEG-4 AVC Reconfigure Field definitions. */
#define VIDEO_ENCODER_MPEG4AVC_RECONFIG_FIELD_RAU_TYPE       (0x00000001U)
#define VIDEO_ENCODER_MPEG4AVC_RECONFIG_FIELD_RAU_LENGTH     (0x00000002U)
#define VIDEO_ENCODER_MPEG4AVC_RECONFIG_FIELD_NUM_BFRAMES    (0x00000004U)

/* VideoEncoderMPEG4AVCReconfigureCaps structure */
typedef struct VideoEncoderMPEG4AVCReconfigureCaps_cdi
{
    uint32_t  reconfigureFields;
} VideoEncoderMPEG4AVCReconfigureCaps;

/* VideoEncoderMPEG4AVCReconfigure structure */
typedef struct VideoEncoderMPEG4AVCReconfigure_cdi
{
    uint8_t   rauType;
    uint32_t  rauLength;
    uint32_t  numBframes;
} VideoEncoderMPEG4AVCReconfigure;

/* VideoEncoderCapsEx structure */
typedef struct VideoEncoderCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} VideoEncoderCapsEx;

/* Video Encoder Feature definitions. */
#define VIDEO_ENCODER_FEATURE_SHARED_HARDWARE_ENCODER    (0x00000001U)
#define VIDEO_ENCODER_FEATURE_CAN_SHARE_SOURCE           (0x00000002U)
#define VIDEO_ENCODER_FEATURE_UNRECOVERABLE_ERROR        (0x00000004U)
#define VIDEO_ENCODER_FEATURE_AUTO_SCENE_DETECT          (0x00000008U)
#define VIDEO_ENCODER_FEATURE_VIDEO_SCALING              (0x00000010U)
#define VIDEO_ENCODER_FEATURE_LIMITED_FRAME_RATE         (0x00000020U)
#define VIDEO_ENCODER_FEATURE_RESTRICTED_RECONFIGURE     (0x00000040U)

/* VideoEncoderCapsV0 structure */
typedef struct VideoEncoderCapsV0_cdi
{
    uint32_t  features;
    uint32_t  encodedFormats;
    uint8_t   sharedHardwareEncoderIndex;
    uint8_t   numSourceConnections;
} VideoEncoderCapsV0;

/* VideoEncoderFrameRateConversionCaps structure */
typedef struct VideoEncoderFrameRateConversionCaps_cdi
{
    uint32_t  inputFrameRate;
    uint32_t  outputFrameRates;
} VideoEncoderFrameRateConversionCaps;

/* Encoded Format Features definitions. */
#define VIDEO_ENCODER_CODEC_FEATURE_CLOSED_CAPTIONS    (0x00000001U)

/* VideoEncoderCodecCaps structure */
typedef struct VideoEncoderCodecCaps_cdi
{
    uint32_t  encodedFormat;
    uint32_t  encodedFormatProfiles;
    uint32_t  features;
    uint8_t   rateControls;
    int32_t   widthAlignment;
    int32_t   heightAlignment;
    uint8_t   scanTypes;
    union
    {
        VideoEncoderMPEG2Caps     mpeg2;
        VideoEncoderMPEG4AVCCaps  mpeg4avc;
        uint8_t                   reserved[64];
    } u;
} VideoEncoderCodecCaps;

/* VideoEncoderCodecProfileCaps structure */
typedef struct VideoEncoderCodecProfileCaps_cdi
{
    uint32_t  encodedFormat;
    uint32_t  encodedFormatProfile;
    uint32_t  encodedFormatProfileLevels;
} VideoEncoderCodecProfileCaps;

/* VideoEncoderCodecProfileLevelCaps structure */
typedef struct VideoEncoderCodecProfileLevelCaps_cdi
{
    uint32_t   encodedFormat;
    uint32_t   encodedFormatProfile;
    uint32_t   encodedFormatProfileLevel;
    uint32_t   bitRateMin;
    uint32_t   bitRateMax;
    uint32_t   frameRates;
    Dimension  resolutionMin;
    Dimension  resolutionMax;
} VideoEncoderCodecProfileLevelCaps;

/* VideoEncoderConfigure structure */
typedef struct VideoEncoderConfigure_cdi
{
    uint8_t    priority;
    uint32_t   encodedFormat;
    uint32_t   encodedFormatProfile;
    uint32_t   encodedFormatProfileLevel;
    uint8_t    rateControl;
    uint32_t   ceilingBitRate;
    uint32_t   averageBitRate;
    uint8_t    scanType;
    uint32_t   frameRate;
    Dimension  resolution;
    uint8_t    autoSceneDetect;
    union
    {
        VideoEncoderMPEG2Configure     mpeg2;
        VideoEncoderMPEG4AVCConfigure  mpeg4avc;
        uint8_t                        reserved[64];
    } u;
} VideoEncoderConfigure;

/* VideoEncoderReconfigure structure */
typedef struct VideoEncoderReconfigure_cdi
{
    uint32_t  encodedFormat;
    uint32_t  ceilingBitRate;
    uint32_t  averageBitRate;
    uint32_t  frameRate;
    uint8_t   autoSceneDetect;
    union
    {
        VideoEncoderMPEG2Reconfigure     mpeg2;
        VideoEncoderMPEG4AVCReconfigure  mpeg4avc;
        uint8_t                          reserved[64];
    } u;
} VideoEncoderReconfigure;

/* Video Encoder Reconfigure Field  definitions. */
#define VIDEO_ENCODER_RECONFIG_FIELD_CEILING_BITRATE    (0x00000001U)
#define VIDEO_ENCODER_RECONFIG_FIELD_AVERAGE_BITRATE    (0x00000002U)
#define VIDEO_ENCODER_RECONFIG_FIELD_FRAME_RATE         (0x00000004U)
#define VIDEO_ENCODER_RECONFIG_FIELD_SCENE_DETECT       (0x00000008U)

/* VideoEncoderReconfigureCaps structure */
typedef struct VideoEncoderReconfigureCaps_cdi
{
    uint32_t  reconfigureFields;
} VideoEncoderReconfigureCaps;

/* VideoEncoderCodecReconfigureCaps structure */
typedef struct VideoEncoderCodecReconfigureCaps_cdi
{
    uint32_t  encodedFormat;
    union
    {
        VideoEncoderMPEG2ReconfigureCaps     mpeg2;
        VideoEncoderMPEG4AVCReconfigureCaps  mpeg4avc;
        uint8_t                              reserved[8];
    } u;
} VideoEncoderCodecReconfigureCaps;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == VIDEO_ENCODER_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define VIDEO_ENCODER_SUBSCRIBE_EVENTS                       (int)CDI_IOW_I(CDI_ENCODERS_ID, (CDI_DEV_VIDENC_BASE+0U))

/* int ioctl(int fd,
             int request == VIDEO_ENCODER_GET_EVENTS,
             int *events);
*/
#define VIDEO_ENCODER_GET_EVENTS                             (int)CDI_IOR_I(CDI_ENCODERS_ID, (CDI_DEV_VIDENC_BASE+1U))

/* int ioctl(int fd,
             int request == VIDEO_ENCODER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define VIDEO_ENCODER_GET_CAPS_EX_VERSIONS                   (int)CDI_IOR_T(CDI_ENCODERS_ID, (CDI_DEV_VIDENC_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == VIDEO_ENCODER_GET_CAPS_EX,
             VideoEncoderCapsEx *caps);
*/
#define VIDEO_ENCODER_GET_CAPS_EX                            (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_VIDENC_BASE+3U), VideoEncoderCapsEx)

/* int ioctl(int fd,
             int request == VIDEO_ENCODER_GET_CONNECTION_NAME,
             ConnectionName *name);
*/
#define VIDEO_ENCODER_GET_CONNECTION_NAME                    (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_VIDENC_BASE+4U), ConnectionName)

/* int ioctl(int fd,
             int request == VIDEO_ENCODER_GET_FRAME_RATE_CONVERSION_CAPS,
             VideoEncoderFrameRateConversionCaps *arg);
*/
#define VIDEO_ENCODER_GET_FRAME_RATE_CONVERSION_CAPS         (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_VIDENC_BASE+5U), VideoEncoderFrameRateConversionCaps)

/* int ioctl(int fd,
             int request == VIDEO_ENCODER_GET_CODEC_CAPS,
             VideoEncoderCodecCaps *arg);
*/
#define VIDEO_ENCODER_GET_CODEC_CAPS                         (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_VIDENC_BASE+6U), VideoEncoderCodecCaps)

/* int ioctl(int fd,
             int request == VIDEO_ENCODER_GET_CODEC_PROFILE_CAPS,
             VideoEncoderCodecProfileCaps *arg);
*/
#define VIDEO_ENCODER_GET_CODEC_PROFILE_CAPS                 (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_VIDENC_BASE+7U), VideoEncoderCodecProfileCaps)

/* int ioctl(int fd,
             int request == VIDEO_ENCODER_GET_CODEC_PROFILE_LEVEL_CAPS,
             VideoEncoderCodecProfileLevelCaps *arg);
*/
#define VIDEO_ENCODER_GET_CODEC_PROFILE_LEVEL_CAPS           (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_VIDENC_BASE+8U), VideoEncoderCodecProfileLevelCaps)

/* int ioctl(int fd,
             int request == VIDEO_ENCODER_ATTACH_SOURCE,
             DeviceName *arg);
*/
#define VIDEO_ENCODER_ATTACH_SOURCE                          (int)CDI_IOW_T(CDI_ENCODERS_ID, (CDI_DEV_VIDENC_BASE+9U), DeviceName)

/* int ioctl(int fd,
             int request == VIDEO_ENCODER_CONFIGURE,
             VideoEncoderConfigure *config);
*/
#define VIDEO_ENCODER_CONFIGURE                              (int)CDI_IOW_T(CDI_ENCODERS_ID, (CDI_DEV_VIDENC_BASE+10U), VideoEncoderConfigure)

/* int ioctl(int fd,
             int request == VIDEO_ENCODER_START);
*/
#define VIDEO_ENCODER_START                                  (int)CDI_IO(CDI_ENCODERS_ID, (CDI_DEV_VIDENC_BASE+11U))

/* int ioctl(int fd,
             int request == VIDEO_ENCODER_STOP);
*/
#define VIDEO_ENCODER_STOP                                   (int)CDI_IO(CDI_ENCODERS_ID, (CDI_DEV_VIDENC_BASE+12U))

/* int ioctl(int fd,
             int request == VIDEO_ENCODER_RECONFIGURE,
             VideoEncoderReconfigure *reconfig);
*/
#define VIDEO_ENCODER_RECONFIGURE                            (int)CDI_IOW_T(CDI_ENCODERS_ID, (CDI_DEV_VIDENC_BASE+13U), VideoEncoderReconfigure)

/* int ioctl(int fd,
             int request == VIDEO_ENCODER_GET_RECONFIGURE_CAPS,
             VideoEncoderReconfigureCaps *reconfig);
*/
#define VIDEO_ENCODER_GET_RECONFIGURE_CAPS                   (int)CDI_IOR_T(CDI_ENCODERS_ID, (CDI_DEV_VIDENC_BASE+14U), VideoEncoderReconfigureCaps)

/* int ioctl(int fd,
             int request == VIDEO_ENCODER_GET_CODEC_RECONFIGURE_CAPS,
             VideoEncoderCodecReconfigureCaps *reconfig);
*/
#define VIDEO_ENCODER_GET_CODEC_RECONFIGURE_CAPS             (int)CDI_IOR_T(CDI_ENCODERS_ID, (CDI_DEV_VIDENC_BASE+15U), VideoEncoderCodecReconfigureCaps)

#endif
/* End of File. */
