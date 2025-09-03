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
CDI header file for the audio post processor device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_AUDIOPOSTPROCESSOR_H__
#define __NDS_CDI_AUDIOPOSTPROCESSOR_H__

/* THIS DEVICE HAS BEEN OBSOLETED, as of CDI [version 2] Issue 8.

 All definitions within this file are obsolete.
*/

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* AudioPost ProcessorEffect definitions. */
#define AUDIO_POST_PROCESSOR_EFFECT_NONE                  (0x00000000U)
#define AUDIO_POST_PROCESSOR_EFFECT_SRS_3D                (0x00000001U)
#define AUDIO_POST_PROCESSOR_EFFECT_SRS_TRUSURROUND       (0x00000002U)
#define AUDIO_POST_PROCESSOR_EFFECT_SRS_TRUBASS           (0x00000004U)
#define AUDIO_POST_PROCESSOR_EFFECT_SRS_FOCUS             (0x00000008U)
#define AUDIO_POST_PROCESSOR_EFFECT_SRS_TRUSURROUND_XT    (0x00000010U)

/* AudioPostProcessorCaps structure */
typedef struct AudioPostProcessorCaps_cdi
{
    uint32_t  effects;
    uint8_t   prologicDecodeControl;
    uint8_t   prologicDownmixControl;
    uint8_t   numConnections;
} AudioPostProcessorCaps;

/* AudioPostProcessor Channel definitions. */
#define AUDIO_POST_PROCESSOR_CHANNEL_STEREO        (1U)
#define AUDIO_POST_PROCESSOR_CHANNEL_MONO_LEFT     (2U)
#define AUDIO_POST_PROCESSOR_CHANNEL_MONO_RIGHT    (3U)
#define AUDIO_POST_PROCESSOR_CHANNEL_MONO_MIX      (4U)


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == AUDIO_POST_PROCESSOR_GET_CONNECTION_NAME,
             ConnectionName *arg);
*/
#define AUDIO_POST_PROCESSOR_GET_CONNECTION_NAME              (int)CDI_IORW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDPOPR_BASE+0U), ConnectionName)

/* int ioctl(int fd,
             int request == AUDIO_POST_PROCESSOR_GET_CAPS,
             AudioPostProcessorCaps *caps);
*/
#define AUDIO_POST_PROCESSOR_GET_CAPS                         (int)CDI_IOR_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDPOPR_BASE+1U), AudioPostProcessorCaps)

/* int ioctl(int fd,
             int request == AUDIO_POST_PROCESSOR_ATTACH_SOURCE,
             DeviceName *arg);
*/
#define AUDIO_POST_PROCESSOR_ATTACH_SOURCE                    (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDPOPR_BASE+2U), DeviceName)

/* int ioctl(int fd,
             int request == AUDIO_POST_PROCESSOR_EFFECT_CONTROL,
             uint32_t *effect);
*/
#define AUDIO_POST_PROCESSOR_EFFECT_CONTROL                   (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUDPOPR_BASE+3U), uint32_t)

/* int ioctl(int fd,
             int request == AUDIO_POST_PROCESSOR_PROLOGIC_DOWNMIX_CONTROL,
             int control);
*/
#define AUDIO_POST_PROCESSOR_PROLOGIC_DOWNMIX_CONTROL         (int)CDI_IOW_I(CDI_AUDPOPRO_ID, (CDI_DEV_AUDPOPR_BASE+4U))

/* int ioctl(int fd,
             int request == AUDIO_POST_PROCESSOR_PROLOGIC_DECODE_CONTROL,
             int control);
*/
#define AUDIO_POST_PROCESSOR_PROLOGIC_DECODE_CONTROL          (int)CDI_IOW_I(CDI_AUDPOPRO_ID, (CDI_DEV_AUDPOPR_BASE+5U))

/* int ioctl(int fd,
             int request == AUDIO_POST_PROCESSOR_CHANNEL_SELECT,
             int channel);
*/
#define AUDIO_POST_PROCESSOR_CHANNEL_SELECT                   (int)CDI_IOW_I(CDI_AUDPOPRO_ID, (CDI_DEV_AUDPOPR_BASE+6U))

#endif
/* End of File. */
