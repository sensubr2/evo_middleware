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
CDI header file for the pcm player device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_PCMPLAYER_H__
#define __NDS_CDI_PCMPLAYER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>
#include <cdi_sys_types.h>
#include <pcm_format.h>

/* Definitions and types. */
/* Events definitions. */
#define PCM_PLAYER_EVENT_LOW_THRESHOLD_CROSSED    (0x00000001U)
#define PCM_PLAYER_EVENT_NO_SAMPLES_TO_PLAY       (0x00000002U)

/* PCM Sample Rates definitions. */

/* Obsolete:
   The following definitions for PCM Sample Rates (PCM_PLAYER_PCM_SAMPLE_RATE_*)
   are obsolete as of CDI [version 2] Issue 18
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define PCM_PLAYER_PCM_SAMPLE_RATE_8         (PCM_SAMPLE_RATE_8)
#define PCM_PLAYER_PCM_SAMPLE_RATE_11_025    (PCM_SAMPLE_RATE_11_025)
#define PCM_PLAYER_PCM_SAMPLE_RATE_12        (PCM_SAMPLE_RATE_12)
#define PCM_PLAYER_PCM_SAMPLE_RATE_16        (PCM_SAMPLE_RATE_16)
#define PCM_PLAYER_PCM_SAMPLE_RATE_22_05     (PCM_SAMPLE_RATE_22_05)
#define PCM_PLAYER_PCM_SAMPLE_RATE_24        (PCM_SAMPLE_RATE_24)
#define PCM_PLAYER_PCM_SAMPLE_RATE_32        (PCM_SAMPLE_RATE_32)
#define PCM_PLAYER_PCM_SAMPLE_RATE_44_1      (PCM_SAMPLE_RATE_44_1)
#define PCM_PLAYER_PCM_SAMPLE_RATE_48        (PCM_SAMPLE_RATE_48)
#define PCM_PLAYER_PCM_SAMPLE_RATE_64        (PCM_SAMPLE_RATE_64)
#define PCM_PLAYER_PCM_SAMPLE_RATE_88_2      (PCM_SAMPLE_RATE_88_2)
#define PCM_PLAYER_PCM_SAMPLE_RATE_96        (PCM_SAMPLE_RATE_96)

/* PCM Sample Size definitions. */

/* Obsolete:
   The following definitions for PCM Sample Size (PCM_PLAYER_PCM_SAMPLE_SIZE_*)
   are obsolete as of CDI [version 2] Issue 18
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define PCM_PLAYER_PCM_SAMPLE_SIZE_16    (PCM_SAMPLE_SIZE_16)
#define PCM_PLAYER_PCM_SAMPLE_SIZE_18    (PCM_SAMPLE_SIZE_18)
#define PCM_PLAYER_PCM_SAMPLE_SIZE_20    (PCM_SAMPLE_SIZE_20)
#define PCM_PLAYER_PCM_SAMPLE_SIZE_24    (PCM_SAMPLE_SIZE_24)

/* PCM Flag definitions. */

/* Obsolete:
   The following definitions for PCM Flag (PCM_PLAYER_PCM_FORMAT_*)
   are obsolete as of CDI [version 2] Issue 18
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define PCM_PLAYER_PCM_FORMAT_BE          (PCM_FORMAT_BE)
#define PCM_PLAYER_PCM_FORMAT_LE          (PCM_FORMAT_LE)
#define PCM_PLAYER_PCM_FORMAT_SIGNED      (PCM_FORMAT_SIGNED)
#define PCM_PLAYER_PCM_FORMAT_UNSIGNED    (PCM_FORMAT_UNSIGNED)
#define PCM_PLAYER_PCM_FORMAT_STEREO      (PCM_FORMAT_CHANNELS_2)
#define PCM_PLAYER_PCM_FORMAT_MONO        (PCM_FORMAT_CHANNELS_1)

/* Capabilities Versions definitions. */
#define PCM_PLAYER_CAP_V0    (0x00000001U)

/* PCMPlayerCapsEx structure */
typedef struct PCMPlayerCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} PCMPlayerCapsEx;

/* PCM Player Features definitions. */
#define PCM_PLAYER_FEATURE_TONE_GENERATION    (0x00000001U)
#define PCM_PLAYER_FEATURE_DEVICE_INPUT       (0x00000002U)

/* PCMPlayerCapsV0 structure */
typedef struct PCMPlayerCapsV0_cdi
{
    uint32_t  features;
    uint32_t  numSourceConnections;
    uint32_t  toneFrequencyMin;
    uint32_t  toneFrequencyMax;
    uint32_t  toneFrequencyStep;
    int16_t   toneAttenuationMax;
    uint16_t  toneAttenuationStep;
    uint32_t  pcmFormats;
    uint32_t  pcmSampleRates;
    uint32_t  pcmSampleSizes;
    size_t    inputBufferSize;
} PCMPlayerCapsV0;

/* PCM Player Source definitions. */
#define PCM_PLAYER_INPUT_MEMORY    (0x00000001U)
#define PCM_PLAYER_INPUT_DEVICE    (0x00000002U)

/* PCMPlayerConfiguration structure */
typedef struct PCMPlayerConfiguration_cdi
{
    uint32_t    source;
    uint32_t    pcmFlags;
    uint32_t    pcmSampleRate;
    uint8_t     pcmSampleSize;
    DeviceName  sourceDevice;
} PCMPlayerConfiguration;

/* PCMPlayerTone structure */
typedef struct PCMPlayerTone_cdi
{
    uint32_t  frequency;
    int16_t   attenuation;
} PCMPlayerTone;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == PCM_PLAYER_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define PCM_PLAYER_SUBSCRIBE_EVENTS             (int)CDI_IOW_I(CDI_AUDPOPRO_ID, (CDI_DEV_PCMPLY_BASE+0U))

/* int ioctl(int fd,
             int request == PCM_PLAYER_GET_EVENTS,
             int *events);
*/
#define PCM_PLAYER_GET_EVENTS                   (int)CDI_IOR_I(CDI_AUDPOPRO_ID, (CDI_DEV_PCMPLY_BASE+1U))

/* int ioctl(int fd,
             int request == PCM_PLAYER_GET_CONNECTION_NAME,
             ConnectionName *name);
*/
#define PCM_PLAYER_GET_CONNECTION_NAME          (int)CDI_IORW_T(CDI_AUDPOPRO_ID, (CDI_DEV_PCMPLY_BASE+2U), ConnectionName)

/* int ioctl(int fd,
             int request == PCM_PLAYER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define PCM_PLAYER_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_AUDPOPRO_ID, (CDI_DEV_PCMPLY_BASE+3U), uint32_t)

/* int ioctl(int fd,
             int request == PCM_PLAYER_GET_CAPS_EX,
             PCMPlayerCapsEx *arg);
*/
#define PCM_PLAYER_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_AUDPOPRO_ID, (CDI_DEV_PCMPLY_BASE+4U), PCMPlayerCapsEx)

/* int ioctl(int fd,
             int request == PCM_PLAYER_CONFIGURE,
             PCMPlayerConfiguration *config);
*/
#define PCM_PLAYER_CONFIGURE                    (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_PCMPLY_BASE+5U), PCMPlayerConfiguration)

/* int ioctl(int fd,
             int request == PCM_PLAYER_SET_LOW_THRESHOLD,
             size_t *level);
*/
#define PCM_PLAYER_SET_LOW_THRESHOLD            (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_PCMPLY_BASE+6U), size_t)

/* int ioctl(int fd,
             int request == PCM_PLAYER_FLUSH_BUFFER);
*/
#define PCM_PLAYER_FLUSH_BUFFER                 (int)CDI_IO(CDI_AUDPOPRO_ID, (CDI_DEV_PCMPLY_BASE+7U))

/* int ioctl(int fd,
             int request == PCM_PLAYER_GET_BUFFER_LEVEL,
             size_t *currentLevel);
*/
#define PCM_PLAYER_GET_BUFFER_LEVEL             (int)CDI_IOR_T(CDI_AUDPOPRO_ID, (CDI_DEV_PCMPLY_BASE+8U), size_t)

/* int ioctl(int fd,
             int request == PCM_PLAYER_START);
*/
#define PCM_PLAYER_START                        (int)CDI_IO(CDI_AUDPOPRO_ID, (CDI_DEV_PCMPLY_BASE+9U))

/* int ioctl(int fd,
             int request == PCM_PLAYER_STOP);
*/
#define PCM_PLAYER_STOP                         (int)CDI_IO(CDI_AUDPOPRO_ID, (CDI_DEV_PCMPLY_BASE+10U))

/* int ioctl(int fd,
             int request == PCM_PLAYER_TONE_START,
             PCMPlayerTone *tone);
*/
#define PCM_PLAYER_TONE_START                   (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_PCMPLY_BASE+11U), PCMPlayerTone)

/* int ioctl(int fd,
             int request == PCM_PLAYER_TONE_STOP);
*/
#define PCM_PLAYER_TONE_STOP                    (int)CDI_IO(CDI_AUDPOPRO_ID, (CDI_DEV_PCMPLY_BASE+12U))

#endif
/* End of File. */
