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
CDI header file for the mpeg encoder device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_MPEGENCODER_H__
#define __NDS_CDI_MPEGENCODER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* MPEGEncoder Feature definitions. */

/* Obsolete:
   The following definitions for MPEGEncoder Feature (MPEG_ENCODER_FEATURE_*)
   are obsolete as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define MPEG_ENCODER_FEATURE_AUTO_PAT_PMT    (0x00000001U)
#define MPEG_ENCODER_FEATURE_AUTO_TPID       (0x00000002U)
#define MPEG_ENCODER_FEATURE_MANUAL_TPID     (0x00000004U)
#define MPEG_ENCODER_FEATURE_AUTO_PCR        (0x00000010U)
#define MPEG_ENCODER_FEATURE_MANUAL_PCR      (0x00000020U)
#define MPEG_ENCODER_FEATURE_MANUAL_GOP      (0x00000100U)

/* MPEGEncoder AudioLayer definitions. */
#define MPEG_ENCODER_AUDIO_LAYER_1    (0x00000001U)
#define MPEG_ENCODER_AUDIO_LAYER_2    (0x00000002U)
#define MPEG_ENCODER_AUDIO_LAYER_3    (0x00000004U)

/* MPEGEncoder AudioMode definitions. */
#define MPEG_ENCODER_AUDIO_MODE_MONO            (0x00000001U)
#define MPEG_ENCODER_AUDIO_MODE_STEREO          (0x00000002U)
#define MPEG_ENCODER_AUDIO_MODE_JOINT_STEREO    (0x00000004U)
#define MPEG_ENCODER_AUDIO_MODE_DUAL_CHANNEL    (0x00000008U)
#define MPEG_ENCODER_AUDIO_MODE_3_2_CHANNEL     (0x00000010U)
#define MPEG_ENCODER_AUDIO_MODE_LFE             (0x00000020U)

/* MPEGEncoderAudioSampleRate definitions. */

/* Obsolete:
   The following definitions for MPEGEncoderAudioSampleRate (MPEG_ENCODER_AUDIO_FS_*)
   are obsolete as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define MPEG_ENCODER_AUDIO_FS_16KHZ    (0x00000001U)
#define MPEG_ENCODER_AUDIO_FS_22KHZ    (0x00000002U)
#define MPEG_ENCODER_AUDIO_FS_24KHZ    (0x00000004U)
#define MPEG_ENCODER_AUDIO_FS_32KHZ    (0x00000008U)
#define MPEG_ENCODER_AUDIO_FS_44KHZ    (0x00000010U)
#define MPEG_ENCODER_AUDIO_FS_48KHZ    (0x00000020U)

/* MPEGEncoderAudioBitrate definitions. */
#define MPEG_ENCODER_AUDIO_BITRATE_8      (0x00000001U)
#define MPEG_ENCODER_AUDIO_BITRATE_16     (0x00000002U)
#define MPEG_ENCODER_AUDIO_BITRATE_24     (0x00000004U)
#define MPEG_ENCODER_AUDIO_BITRATE_32     (0x00000008U)
#define MPEG_ENCODER_AUDIO_BITRATE_40     (0x00000010U)
#define MPEG_ENCODER_AUDIO_BITRATE_48     (0x00000020U)
#define MPEG_ENCODER_AUDIO_BITRATE_56     (0x00000040U)
#define MPEG_ENCODER_AUDIO_BITRATE_64     (0x00000080U)
#define MPEG_ENCODER_AUDIO_BITRATE_80     (0x00000100U)
#define MPEG_ENCODER_AUDIO_BITRATE_96     (0x00000200U)
#define MPEG_ENCODER_AUDIO_BITRATE_112    (0x00000400U)
#define MPEG_ENCODER_AUDIO_BITRATE_128    (0x00000800U)
#define MPEG_ENCODER_AUDIO_BITRATE_144    (0x00001000U)
#define MPEG_ENCODER_AUDIO_BITRATE_160    (0x00002000U)
#define MPEG_ENCODER_AUDIO_BITRATE_176    (0x00004000U)
#define MPEG_ENCODER_AUDIO_BITRATE_192    (0x00008000U)
#define MPEG_ENCODER_AUDIO_BITRATE_224    (0x00010000U)
#define MPEG_ENCODER_AUDIO_BITRATE_256    (0x00020000U)

/* Encoded Data Types definitions. */
#define MPEG_ENCODER_DATATYPE_VIDEO              (0x00000001U)
#define MPEG_ENCODER_DATATYPE_AUDIO              (0x00000002U)
#define MPEG_ENCODER_DATATYPE_PCR                (0x00000004U)
#define MPEG_ENCODER_DATATYPE_PMT                (0x00000008U)
#define MPEG_ENCODER_DATATYPE_TELETEXT           (0x00000010U)
#define MPEG_ENCODER_DATATYPE_CLOSED_CAPTIONS    (0x00000020U)

/* Capabilities Versions definitions. */
#define MPEG_ENCODER_CAP_V0    (0x00000001U)
#define MPEG_ENCODER_CAP_V1    (0x00000002U)

/* Broadcast Standard definitions. */
#define MPEG_ENCODER_BROADCAST_STANDARD_ATSC    (0x00000001U)
#define MPEG_ENCODER_BROADCAST_STANDARD_DVB     (0x00000002U)

/* MPEGEncoderAudioCaps structure */

/* Obsolete:
   The following definition for MPEGEncoderAudioCaps is obsolete
   as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct MPEGEncoderAudioCaps_cdi
{
    uint32_t  audioSampleRate;
    uint32_t  audioBitrate;
} MPEGEncoderAudioCaps;

/* MPEGEncoderCaps structure */

/* Obsolete:
   The following definition for MPEGEncoderCaps is obsolete
   as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct MPEGEncoderCaps_cdi
{
    uint32_t              videoResolutions;
    uint32_t              features;
    uint32_t              audioLayers;
    uint32_t              audioModes;
    MPEGEncoderAudioCaps  layer1;
    MPEGEncoderAudioCaps  layer2;
    MPEGEncoderAudioCaps  layer3;
    uint8_t               iFrameIntervalMax;
    uint8_t               bFrameIntervalMax;
    uint8_t               numConnections;
} MPEGEncoderCaps;

/* MPEGEncoderGOPFormat structure */

/* Obsolete:
   The following definition for MPEGEncoderGOPFormat is obsolete
   as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct MPEGEncoderGOPFormat_cdi
{
    uint8_t  iFrameInterval;
    uint8_t  bFrameInterval;
} MPEGEncoderGOPFormat;

/* MPEGEncoderConfiguration structure */

/* Obsolete:
   The following definition for MPEGEncoderConfiguration is obsolete
   as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct MPEGEncoderConfiguration_cdi
{
    uint32_t              videoResolution;
    uint32_t              features;
    MPEGEncoderGOPFormat  GOPFormat;
    uint32_t              audioLayer;
    uint32_t              audioMode;
    uint32_t              audioSampleRate;
    uint32_t              audioBitrate;
    uint32_t              PCRTpid;
    uint32_t              videoTpid;
    uint32_t              audioTpid;
} MPEGEncoderConfiguration;

/* MPEGEncoderTransportPackets structure */

/* Obsolete:
   The following definition for MPEGEncoderTransportPackets is obsolete
   as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct MPEGEncoderTransportPackets_cdi
{
    uint32_t  numPackets;
    uint8_t   *packets;
} MPEGEncoderTransportPackets;

/* MPEGEncoderCapsEx structure */
typedef struct MPEGEncoderCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} MPEGEncoderCapsEx;

typedef MPEGEncoderCaps MPEGEncoderCapsV0;

/* MPEG Encoder Feature definitions. */
#define MPEG_ENCODER_EX_FEATURE_AUTO_TPID        (0x00000001U)
#define MPEG_ENCODER_EX_FEATURE_MANUAL_TPID      (0x00000002U)
#define MPEG_ENCODER_EX_FEATURE_VIDEO_PCR        (0x00000004U)
#define MPEG_ENCODER_EX_FEATURE_AFD_INSERTION    (0x00000008U)

/* MPEGEncoderCapsV1 structure */
typedef struct MPEGEncoderCapsV1_cdi
{
    uint32_t  features;
    uint8_t   numConnections;
    uint32_t  dataTypes;
    uint32_t  videoResolutions;
    uint32_t  broadcastStandards;
    uint32_t  audioLayers;
    uint32_t  audioModes;
    uint32_t  layer1BitRates;
    uint32_t  layer2BitRates;
    uint32_t  layer3BitRates;
} MPEGEncoderCapsV1;

/* MPEGEncoderConfigurationEx structure */
typedef struct MPEGEncoderConfigurationEx_cdi
{
    uint32_t  dataTypes;
    uint32_t  videoResolution;
    uint32_t  broadcastStandard;
    uint32_t  audioLayer;
    uint32_t  audioMode;
    uint32_t  audioBitrate;
} MPEGEncoderConfigurationEx;

/* MPEGEncoderSetTpid structure */
typedef struct MPEGEncoderSetTpid_cdi
{
    uint32_t  dataType;
    uint32_t  tpid;
} MPEGEncoderSetTpid;

/* MPEGEncoderGetTpid structure */
typedef struct MPEGEncoderGetTpid_cdi
{
    uint32_t  dataType;
    uint32_t  tpid;
} MPEGEncoderGetTpid;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == MPEG_ENCODER_GET_CONNECTION_NAME,
             ConnectionName *name);
*/
#define MPEG_ENCODER_GET_CONNECTION_NAME          (int)CDI_IORW_T(CDI_FE_ID, (CDI_DEV_MPGENC_BASE+0U), ConnectionName)

/* int ioctl(int fd,
             int request == MPEG_ENCODER_GET_CAPS,
             MPEGEncoderCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl MPEG_ENCODER_GET_CAPS
   is obsolete as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define MPEG_ENCODER_GET_CAPS                     (int)CDI_IOR_T(CDI_FE_ID, (CDI_DEV_MPGENC_BASE+1U), MPEGEncoderCaps)

/* int ioctl(int fd,
             int request == MPEG_ENCODER_ATTACH_SOURCE,
             DeviceName *arg);
*/
#define MPEG_ENCODER_ATTACH_SOURCE                (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_MPGENC_BASE+2U), DeviceName)

/* int ioctl(int fd,
             int request == MPEG_ENCODER_START,
             MPEGEncoderConfiguration *arg);
*/

/* Obsolete:
   The following definition for ioctl MPEG_ENCODER_START
   is obsolete as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define MPEG_ENCODER_START                        (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_MPGENC_BASE+3U), MPEGEncoderConfiguration)

/* int ioctl(int fd,
             int request == MPEG_ENCODER_STOP);
*/
#define MPEG_ENCODER_STOP                         (int)CDI_IO(CDI_FE_ID, (CDI_DEV_MPGENC_BASE+4U))

/* int ioctl(int fd,
             int request == MPEG_ENCODER_INSERT_PACKETS,
             MPEGEncoderTransportPackets *arg);
*/

/* Obsolete:
   The following definition for ioctl MPEG_ENCODER_INSERT_PACKETS
   is obsolete as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define MPEG_ENCODER_INSERT_PACKETS               (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_MPGENC_BASE+5U), MPEGEncoderTransportPackets)

/* int ioctl(int fd,
             int request == MPEG_ENCODER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define MPEG_ENCODER_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_FE_ID, (CDI_DEV_MPGENC_BASE+6U), uint32_t)

/* int ioctl(int fd,
             int request == MPEG_ENCODER_GET_CAPS_EX,
             MPEGEncoderCapsEx *arg);
*/
#define MPEG_ENCODER_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_FE_ID, (CDI_DEV_MPGENC_BASE+7U), MPEGEncoderCapsEx)

/* int ioctl(int fd,
             int request == MPEG_ENCODER_START_EX,
             MPEGEncoderConfigurationEx *arg);
*/
#define MPEG_ENCODER_START_EX                     (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_MPGENC_BASE+8U), MPEGEncoderConfigurationEx)

/* int ioctl(int fd,
             int request == MPEG_ENCODER_SET_TPID,
             MPEGEncoderSetTpid *arg);
*/
#define MPEG_ENCODER_SET_TPID                     (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_MPGENC_BASE+9U), MPEGEncoderSetTpid)

/* int ioctl(int fd,
             int request == MPEG_ENCODER_GET_TPID,
             MPEGEncoderGetTpid *arg);
*/
#define MPEG_ENCODER_GET_TPID                     (int)CDI_IORW_T(CDI_FE_ID, (CDI_DEV_MPGENC_BASE+10U), MPEGEncoderGetTpid)

#endif
/* End of File. */
