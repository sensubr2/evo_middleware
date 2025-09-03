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
CDI header file for the audio output encoder device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_AUDIOOUTPUTENCODER_H__
#define __NDS_CDI_AUDIOOUTPUTENCODER_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define AUDIO_OUTPUT_ENCODER_CAP_V0    (0x00000001U)

/* Audio Encoded Format definitions. */
#define AUDIO_OUTPUT_ENCODER_ENCODED_AC3    (0x00000001U)

/* Compression Profile Flag definitions. */
#define AUDIO_OUTPUT_ENCODER_AC3_COMPR_PROF_NONE         (0x00000001U)
#define AUDIO_OUTPUT_ENCODER_AC3_COMPR_PROF_MUSIC_STD    (0x00000002U)
#define AUDIO_OUTPUT_ENCODER_AC3_COMPR_PROF_FILM_STD     (0x00000004U)

/* AudioOutputEncoderAC3Caps structure */
typedef struct AudioOutputEncoderAC3Caps_cdi
{
    uint32_t  compressionProfile;
    int16_t   dialNormMax;
    uint16_t  dialNormStep;
} AudioOutputEncoderAC3Caps;

/* AudioOutputEncoderAC3Params structure */
typedef struct AudioOutputEncoderAC3Params_cdi
{
    uint32_t  compressionProfile;
    int16_t   dialNorm;
} AudioOutputEncoderAC3Params;

/* AudioOutputEncoderCapsEx structure */
typedef struct AudioOutputEncoderCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} AudioOutputEncoderCapsEx;

/* AudioOutputEncoderCapsV0 structure */
typedef struct AudioOutputEncoderCapsV0_cdi
{
    uint32_t  features;
    uint32_t  encodedFormats;
    uint8_t   numAudioMixerConnections;
} AudioOutputEncoderCapsV0;

/* AudioOutputEncoderCodecCaps structure */
typedef struct AudioOutputEncoderCodecCaps_cdi
{
    uint32_t  encodedFormat;
    uint32_t  features;
    union
    {
        AudioOutputEncoderAC3Caps  dolbyAC3;
        uint8_t                    reserved[64];
    } u;
} AudioOutputEncoderCodecCaps;

/* AudioOutputEncoderConfigure structure */
typedef struct AudioOutputEncoderConfigure_cdi
{
    uint32_t  encodedFormat;
    union
    {
        AudioOutputEncoderAC3Params  dolbyAC3;
        uint8_t                      reserved[64];
    } u;
} AudioOutputEncoderConfigure;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_ENCODER_GET_CONNECTION_IDS,
             int *deviceIds);
*/
#define AUDIO_OUTPUT_ENCODER_GET_CONNECTION_IDS           (int)CDI_IOR_I(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_OUT_ENC_BASE+0U))

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_ENCODER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define AUDIO_OUTPUT_ENCODER_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_OUT_ENC_BASE+1U), uint32_t)

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_ENCODER_GET_CAPS_EX,
             AudioOutputEncoderCapsEx *caps);
*/
#define AUDIO_OUTPUT_ENCODER_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_OUT_ENC_BASE+2U), AudioOutputEncoderCapsEx)

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_ENCODER_GET_CODEC_CAPS,
             AudioOutputEncoderCodecCaps *arg);
*/
#define AUDIO_OUTPUT_ENCODER_GET_CODEC_CAPS               (int)CDI_IORW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_OUT_ENC_BASE+3U), AudioOutputEncoderCodecCaps)

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_ENCODER_ATTACH_AUDIO_MIXER,
             uint8_t *AudioMixerId);
*/
#define AUDIO_OUTPUT_ENCODER_ATTACH_AUDIO_MIXER           (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_OUT_ENC_BASE+4U), uint8_t)

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_ENCODER_DETACH_AUDIO_MIXER);
*/
#define AUDIO_OUTPUT_ENCODER_DETACH_AUDIO_MIXER           (int)CDI_IO(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_OUT_ENC_BASE+5U))

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_ENCODER_CONFIGURE,
             AudioOutputEncoderConfigure *config);
*/
#define AUDIO_OUTPUT_ENCODER_CONFIGURE                    (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_OUT_ENC_BASE+6U), AudioOutputEncoderConfigure)

#endif
/* End of File. */
