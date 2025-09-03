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
CDI header file for the audio mixer device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_AUDIOMIXER_H__
#define __NDS_CDI_AUDIOMIXER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>
#include <common.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define AUDIO_MIXER_CAP_V0    (0x00000001U)
#define AUDIO_MIXER_CAP_V1    (0x00000002U)
#define AUDIO_MIXER_CAP_V2    (0x00000004U)

/* Mixer Output Formats definitions. */

/* Obsolete:
   The following definitions for Mixer Output Formats (AUDIO_MIXER_OUTPUT_FORMAT_*)
   are obsolete as of CDI [version 2] Issue 21.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_MIXER_OUTPUT_FORMAT_2CH    (0x00000001U)
#define AUDIO_MIXER_OUTPUT_FORMAT_6CH    (0x00000002U)

/* Audio Mixer Output Port definitions. */
#define AUDIO_MIXER_OUTPUT_PORT_2CH_PCM        (0x00000001U)
#define AUDIO_MIXER_OUTPUT_PORT_MULTICH_PCM    (0x00000002U)
#define AUDIO_MIXER_OUTPUT_PORT_ENCODING       (0x00000004U)

/* Mixer Down-Mix Modes definitions. */
#define AUDIO_MIXER_DOWNMIX_DEFAULT                 (0x00000001U)
#define AUDIO_MIXER_DOWNMIX_OVERRIDE_DOLBY_LT_RT    (0x00000002U)
#define AUDIO_MIXER_DOWNMIX_OVERRIDE_DOLBY_LO_RO    (0x00000004U)

/* AudioMixerAttachment structure */

/* Obsolete:
   The following definition for AudioMixerAttachment is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioMixerAttachment_cdi
{
    uint8_t  portIndex;
    uint8_t  audioDecoderId;
} AudioMixerAttachment;

/* AudioMixerPortAttenuation structure */

/* Obsolete:
   The following definition for AudioMixerPortAttenuation is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioMixerPortAttenuation_cdi
{
    uint8_t  portIndex;
    uint8_t  attenuation;
} AudioMixerPortAttenuation;

/* AudioMixerCapsEx structure */
typedef struct AudioMixerCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} AudioMixerCapsEx;

/* AudioMixerCaps structure */

/* Obsolete:
   The following definition for AudioMixerCaps is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioMixerCaps_cdi
{
    uint8_t   attenuationControl;
    uint8_t   numPorts;
    uint32_t  attenuationMax;
    uint32_t  attenuationStep;
    uint8_t   numAudioDecoderConnections;
} AudioMixerCaps;

typedef AudioMixerCaps AudioMixerCapsV0;

/* Audio Mixer Features definitions. */
#define AUDIO_MIXER_FEATURE_SAMPLE_ENDIAN_CONVERSION    (0x00000001U)
#define AUDIO_MIXER_FEATURE_SAMPLE_RATE_CONVERSION      (0x00000002U)
#define AUDIO_MIXER_FEATURE_SAMPLE_SIZE_CONVERSION      (0x00000004U)
#define AUDIO_MIXER_FEATURE_SAMPLE_SIGN_CONVERSION      (0x00000008U)
#define AUDIO_MIXER_FEATURE_SAMPLE_RATE_CONFIGURE       (0x00000010U)

/* AudioMixerCapsV1 structure */

/* Obsolete:
   The following definition for AudioMixerCapsV1 is obsolete
   as of CDI [version 2] Issue 21.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioMixerCapsV1_cdi
{
    uint32_t  features;
    uint8_t   numPorts;
    int16_t   attenuationMax;
    uint16_t  attenuationStep;
    uint8_t   numConnections;
    uint32_t  outputFormats;
    uint32_t  downmixModes;
} AudioMixerCapsV1;

/* AudioMixerCapsV2 structure */
typedef struct AudioMixerCapsV2_cdi
{
    uint32_t  features;
    uint8_t   numPorts;
    int16_t   attenuationMax;
    uint16_t  attenuationStep;
    uint8_t   numConnections;
    uint32_t  outputPorts;
    uint32_t  downmixModes;
} AudioMixerCapsV2;

/* AudioMixerConfiguration structure */
typedef struct AudioMixerConfiguration_cdi
{
    uint32_t  outputFormat;
    uint32_t  downMixStrategy;
} AudioMixerConfiguration;

/* AudioMixerPortConfiguration structure */
typedef struct AudioMixerPortConfiguration_cdi
{
    uint8_t  portIndex;
    int16_t  attenuation;
} AudioMixerPortConfiguration;

/* AudioMixerMixConfiguration structure */
typedef struct AudioMixerMixConfiguration_cdi
{
    uint8_t                      numPortConfigurations;
    AudioMixerPortConfiguration  *portConfigurations;
} AudioMixerMixConfiguration;

/* AudioMixerPortAttach structure */
typedef struct AudioMixerPortAttach_cdi
{
    uint8_t     portIndex;
    DeviceName  device;
} AudioMixerPortAttach;

/* AudioMixerOutputPortConfiguration structure */
typedef struct AudioMixerOutputPortConfiguration_cdi
{
    uint32_t  outputPort;
    union
    {
        uint32_t  stereoDownMixStrategy;
        uint8_t   reserved[8];
    } u;
} AudioMixerOutputPortConfiguration;

/* AudioMixerConfigurationEx structure */
typedef struct AudioMixerConfigurationEx_cdi
{
    uint8_t                            numOutputConfigurations;
    AudioMixerOutputPortConfiguration  *outputPortConfigurations;
} AudioMixerConfigurationEx;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == AUDIO_MIXER_GET_AUDIO_DECODER_CONNECTION_IDS,
             int *audioDecoderIds);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_MIXER_GET_AUDIO_DECODER_CONNECTION_IDS
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_MIXER_GET_AUDIO_DECODER_CONNECTION_IDS         (int)CDI_IOR_I(CDI_AUDPOPRO_ID, (CDI_DEV_AUDMIX_BASE+0U))

/* int ioctl(int fd,
             int request == AUDIO_MIXER_GET_CAPS,
             AudioMixerCaps *caps);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_MIXER_GET_CAPS
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_MIXER_GET_CAPS                                 (int)CDI_IOR_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDMIX_BASE+1U), AudioMixerCaps)

/* int ioctl(int fd,
             int request == AUDIO_MIXER_ATTACH_AUDIO_DECODER,
             AudioMixerAttachment *arg);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_MIXER_ATTACH_AUDIO_DECODER
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_MIXER_ATTACH_AUDIO_DECODER                     (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDMIX_BASE+2U), AudioMixerAttachment)

/* int ioctl(int fd,
             int request == AUDIO_MIXER_SET_PORT_ATTENUATION,
             AudioMixerPortAttenuation *arg);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_MIXER_SET_PORT_ATTENUATION
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_MIXER_SET_PORT_ATTENUATION                     (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDMIX_BASE+3U), AudioMixerPortAttenuation)

/* int ioctl(int fd,
             int request == AUDIO_MIXER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define AUDIO_MIXER_GET_CAPS_EX_VERSIONS                     (int)CDI_IOR_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDMIX_BASE+4U), uint32_t)

/* int ioctl(int fd,
             int request == AUDIO_MIXER_GET_CAPS_EX,
             AudioMixerCapsEx *arg);
*/
#define AUDIO_MIXER_GET_CAPS_EX                              (int)CDI_IORW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDMIX_BASE+5U), AudioMixerCapsEx)

/* int ioctl(int fd,
             int request == AUDIO_MIXER_GET_CONNECTION_NAME,
             ConnectionName *name);
*/
#define AUDIO_MIXER_GET_CONNECTION_NAME                      (int)CDI_IORW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDMIX_BASE+6U), ConnectionName)

/* int ioctl(int fd,
             int request == AUDIO_MIXER_CONFIGURE,
             AudioMixerConfiguration *arg);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_MIXER_CONFIGURE
   is obsolete as of CDI [version 2] Issue 21.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_MIXER_CONFIGURE                                (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDMIX_BASE+7U), AudioMixerConfiguration)

/* int ioctl(int fd,
             int request == AUDIO_MIXER_MIX_CONFIGURE,
             AudioMixerMixConfiguration *arg);
*/
#define AUDIO_MIXER_MIX_CONFIGURE                            (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDMIX_BASE+8U), AudioMixerMixConfiguration)

/* int ioctl(int fd,
             int request == AUDIO_MIXER_PORT_ATTACH,
             AudioMixerPortAttach *arg);
*/
#define AUDIO_MIXER_PORT_ATTACH                              (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDMIX_BASE+9U), AudioMixerPortAttach)

/* int ioctl(int fd,
             int request == AUDIO_MIXER_PORT_DETACH,
             uint8_t *portIndex);
*/
#define AUDIO_MIXER_PORT_DETACH                              (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDMIX_BASE+10U), uint8_t)

/* int ioctl(int fd,
             int request == AUDIO_MIXER_CONFIGURE_EX,
             AudioMixerConfigurationEx *arg);
*/
#define AUDIO_MIXER_CONFIGURE_EX                             (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDMIX_BASE+11U), AudioMixerConfigurationEx)

/* int ioctl(int fd,
             int request == AUDIO_MIXER_GET_SRC_CAPS,
             uint32_t *arg);
*/
#define AUDIO_MIXER_GET_SRC_CAPS                             (int)CDI_IOR_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDMIX_BASE+12U), uint32_t)

/* int ioctl(int fd,
             int request == AUDIO_MIXER_SAMPLE_RATE_CONFIGURE,
             uint32_t arg);
*/
#define AUDIO_MIXER_SAMPLE_RATE_CONFIGURE                    (int)CDI_IOR_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDMIX_BASE+13U), uint32_t)

#endif
/* End of File. */
