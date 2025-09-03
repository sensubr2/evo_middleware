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
CDI header file for the audio decoding and mixing device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_PCM_FORMAT_H__
#define __NDS_CDI_PCM_FORMAT_H__


/* Definitions and types. */
/* PCM Sample Size definitions. */
#define PCM_SAMPLE_SIZE_16_16    (0x01U)
#define PCM_SAMPLE_SIZE_18_32    (0x02U)
#define PCM_SAMPLE_SIZE_20_32    (0x04U)
#define PCM_SAMPLE_SIZE_24_32    (0x08U)
#define PCM_SAMPLE_SIZE_8_8      (0x10U)
#define PCM_SAMPLE_SIZE_18_24    (0x20U)
#define PCM_SAMPLE_SIZE_20_24    (0x40U)
#define PCM_SAMPLE_SIZE_24_24    (0x80U)
/* Obsolete:
	The following definitions for PCM_SAMPLE_SIZE_* are obsolete
	as of CDI [version 2] Issue 19.
	The definitions may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define PCM_SAMPLE_SIZE_16       (PCM_SAMPLE_SIZE_16_16)
#define PCM_SAMPLE_SIZE_18       (PCM_SAMPLE_SIZE_18_32)
#define PCM_SAMPLE_SIZE_20       (PCM_SAMPLE_SIZE_20_32)
#define PCM_SAMPLE_SIZE_24       (PCM_SAMPLE_SIZE_24_32)
#define PCM_SAMPLE_SIZE_8        (PCM_SAMPLE_SIZE_8_8)

/* PCM Flag definitions. */
#define PCM_FORMAT_BE            (0x00000001U)
#define PCM_FORMAT_LE            (0x00000002U)
#define PCM_FORMAT_SIGNED        (0x00000004U)
#define PCM_FORMAT_UNSIGNED      (0x00000008U)
#define PCM_FORMAT_CHANNELS_2    (0x00000010U)
#define PCM_FORMAT_CHANNELS_1    (0x00000020U)
#define PCM_FORMAT_CHANNELS_3    (0x00000040U)
#define PCM_FORMAT_CHANNELS_4    (0x00000080U)
#define PCM_FORMAT_CHANNELS_5    (0x00000100U)
#define PCM_FORMAT_CHANNELS_6    (0x00000200U)
#define PCM_FORMAT_CHANNELS_7    (0x00000400U)
#define PCM_FORMAT_CHANNELS_8    (0x00000800U)

/* PCM Sample Rate definitions. */
#define PCM_SAMPLE_RATE_8         (0x00000001U)
#define PCM_SAMPLE_RATE_11_025    (0x00000002U)
#define PCM_SAMPLE_RATE_12        (0x00000004U)
#define PCM_SAMPLE_RATE_16        (0x00000008U)
#define PCM_SAMPLE_RATE_22_05     (0x00000010U)
#define PCM_SAMPLE_RATE_24        (0x00000020U)
#define PCM_SAMPLE_RATE_32        (0x00000040U)
#define PCM_SAMPLE_RATE_44_1      (0x00000080U)
#define PCM_SAMPLE_RATE_48        (0x00000100U)
#define PCM_SAMPLE_RATE_64        (0x00000200U)
#define PCM_SAMPLE_RATE_88_2      (0x00000400U)
#define PCM_SAMPLE_RATE_96        (0x00000800U)

/* Channel Mapping definitions. */
#define AUDIO_SPEAKER_FRONT_LEFT               (0x00000001U)
#define AUDIO_SPEAKER_FRONT_RIGHT              (0x00000002U)
#define AUDIO_SPEAKER_FRONT_CENTER             (0x00000004U)
#define AUDIO_SPEAKER_LOW_FREQUENCY            (0x00000008U)
#define AUDIO_SPEAKER_BACK_LEFT                (0x00000010U)
#define AUDIO_SPEAKER_BACK_RIGHT               (0x00000020U)
#define AUDIO_SPEAKER_FRONT_LEFT_OF_CENTER     (0x00000040U)
#define AUDIO_SPEAKER_FRONT_RIGHT_OF_CENTER    (0x00000080U)
#define AUDIO_SPEAKER_BACK_CENTER              (0x00000100U)
#define AUDIO_SPEAKER_SIDE_LEFT                (0x00000200U)
#define AUDIO_SPEAKER_SIDE_RIGHT               (0x00000400U)
#define AUDIO_SPEAKER_TOP_CENTER               (0x00000800U)
#define AUDIO_SPEAKER_TOP_FRONT_LEFT           (0x00001000U)
#define AUDIO_SPEAKER_TOP_FRONT_CENTER         (0x00002000U)
#define AUDIO_SPEAKER_TOP_FRONT_RIGHT          (0x00004000U)
#define AUDIO_SPEAKER_TOP_BACK_LEFT            (0x00008000U)
#define AUDIO_SPEAKER_TOP_BACK_CENTER          (0x00010000U)
#define AUDIO_SPEAKER_TOP_BACK_RIGHT           (0x00020000U)

#endif
/* End of File. */
