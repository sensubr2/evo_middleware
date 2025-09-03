/*
Copyright ((c)) NDS Limited 2005-2022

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
CDI Issue 25 Amendment 6
*/

/*
CDI header file for the audio capture device device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_AUDIOCAPTURE_H__
#define __NDS_CDI_AUDIOCAPTURE_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <common.h>
#include <cdi_sys_types.h>
#include <pcm_format.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define AUDIO_CAPTURE_CAP_V0    (0x00000001U)

/* Audio Capture Sample Configure definitions. */
#define AUDIO_CAPTURE_CONFIGURE_SAMPLE_RATE      (0x01U)
#define AUDIO_CAPTURE_CONFIGURE_SAMPLE_ENDIAN    (0x02U)
#define AUDIO_CAPTURE_CONFIGURE_SAMPLE_SIZE      (0x04U)
#define AUDIO_CAPTURE_CONFIGURE_SAMPLE_SIGN      (0x08U)

/* Audio Capture Event Definitions definitions. */
#define AUDIO_CAPTURE_EVENT_HIGH_THRESHOLD_CROSSED    (0x00000001U)
#define AUDIO_CAPTURE_EVENT_DATA_DISCARDED            (0x00000002U)
#define AUDIO_CAPTURE_EVENT_PCM_FORMAT_CHANGE         (0x00000004U)

/* AudioCaptureCapsEx structure */
typedef struct AudioCaptureCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} AudioCaptureCapsEx;

/* Input Audio Channel PCM Format Definitions definitions. */
#define AUDIO_CAPTURE_INPUT_AUDIO_PCM_2CH        (0x00000001U)
#define AUDIO_CAPTURE_INPUT_AUDIO_PCM_MULTICH    (0x00000002U)

/* Audio Capture Feature Definitions definitions. */
#define AUDIO_CAPTURE_FEATURE_CONFIGURE_SAMPLE_FORMAT    (0x00000001U)
#define AUDIO_CAPTURE_FEATURE_MODE_CONFIGURATION         (0x00000002U)

/* Audio Capture Mode Definitions definitions. */
#define AUDIO_CAPTURE_MODE_FFV       (0x00000001U)
#define AUDIO_CAPTURE_MODE_NORMAL    (0x00000002U)

/* AudioCaptureCapsV0 structure */
typedef struct AudioCaptureCapsV0_cdi
{
    uint32_t  features;
    uint8_t   numSourceConnections;
    size_t    bufferSizeMax;
    uint32_t  inputAudioChannelFormats;
    uint8_t   numChannelsMax;
} AudioCaptureCapsV0;

/* AudioCaptureSampleConfigCaps structure */
typedef struct AudioCaptureSampleConfigCaps_cdi
{
    uint8_t   sampleConfigurationFeatures;
    uint32_t  sampleRates;
    uint32_t  sampleEndians;
    uint32_t  sampleSizes;
    uint32_t  sampleSigns;
} AudioCaptureSampleConfigCaps;

/* Audio Mixer Output Port Definitions definitions. */
#define AUDIO_CAPTURE_MIXER_PCM_2CH        (0x00000001U)
#define AUDIO_CAPTURE_MIXER_PCM_MULTICH    (0x00000002U)

/* AudioCaptureAttach structure */
typedef struct AudioCaptureAttach_cdi
{
    DeviceName  source;
    uint32_t    audioMixerOutputSelection;
} AudioCaptureAttach;

/* AudioCaptureOutputSampleFormat structure */
typedef struct AudioCaptureOutputSampleFormat_cdi
{
    uint8_t   validityBitmask;
    uint32_t  sampleRate;
    uint32_t  sampleEndian;
    uint32_t  sampleSize;
    uint32_t  sampleSign;
} AudioCaptureOutputSampleFormat;

/* AudioCaptureBufferChunk structure */
typedef struct AudioCaptureBufferChunk_cdi
{
    off_t   offset;
    size_t  length;
    size_t  lengthAux;
} AudioCaptureBufferChunk;

/* AudioCaptureChannelMap structure */
typedef struct AudioCaptureChannelMap_cdi
{
    uint32_t  *channelPosition;
    uint8_t   numChannelsInMap;
} AudioCaptureChannelMap;

/* AudioCapturePCMStreamFormat structure */
typedef struct AudioCapturePCMStreamFormat_cdi
{
    uint32_t                pcmSampleFormat;
    uint32_t                pcmSampleRate;
    uint32_t                pcmSampleSize;
    AudioCaptureChannelMap  channelMap;
} AudioCapturePCMStreamFormat;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define AUDIO_CAPTURE_SUBSCRIBE_EVENTS                      (int)CDI_IOW_I(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+0U))

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_GET_EVENTS,
             int *events);
*/
#define AUDIO_CAPTURE_GET_EVENTS                            (int)CDI_IOR_I(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+1U))

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define AUDIO_CAPTURE_GET_CAPS_EX_VERSIONS                  (int)CDI_IOR_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_GET_CAPS_EX,
             AudioCaptureCapsEx *caps);
*/
#define AUDIO_CAPTURE_GET_CAPS_EX                           (int)CDI_IORW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+3U), AudioCaptureCapsEx)

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_GET_SAMPLE_FORMAT_CONFIG_CAPS,
             AudioCaptureSampleConfigCaps *arg);
*/
#define AUDIO_CAPTURE_GET_SAMPLE_FORMAT_CONFIG_CAPS         (int)CDI_IOR_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+4U), AudioCaptureSampleConfigCaps)

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_GET_CONNECTION_NAME,
             ConnectionName *name);
*/
#define AUDIO_CAPTURE_GET_CONNECTION_NAME                   (int)CDI_IORW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+5U), ConnectionName)

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_SET_BUFFER_SIZE,
             size_t *length);
*/
#define AUDIO_CAPTURE_SET_BUFFER_SIZE                       (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+6U), size_t)

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_SET_HIGH_THRESHOLD,
             size_t *level);
*/
#define AUDIO_CAPTURE_SET_HIGH_THRESHOLD                    (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+7U), size_t)

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_ATTACH_SOURCE,
             AudioCaptureAttach *arg);
*/
#define AUDIO_CAPTURE_ATTACH_SOURCE                         (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+8U), AudioCaptureAttach)

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_DETACH_SOURCE);
*/
#define AUDIO_CAPTURE_DETACH_SOURCE                         (int)CDI_IO(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+9U))

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_CONFIGURE_SAMPLE_FORMAT,
             AudioCaptureOutputSampleFormat *arg);
*/
#define AUDIO_CAPTURE_CONFIGURE_SAMPLE_FORMAT               (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+10U), AudioCaptureOutputSampleFormat)

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_START);
*/
#define AUDIO_CAPTURE_START                                 (int)CDI_IO(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+11U))

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_STOP);
*/
#define AUDIO_CAPTURE_STOP                                  (int)CDI_IO(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+12U))

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_NEXT_CHUNK,
             AudioCaptureBufferChunk *params);
*/
#define AUDIO_CAPTURE_NEXT_CHUNK                            (int)CDI_IOR_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+13U), AudioCaptureBufferChunk)

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_RELEASE_CHUNK,
             size_t *numBytes);
*/
#define AUDIO_CAPTURE_RELEASE_CHUNK                         (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+14U), size_t)

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_GET_PCM_STREAM_FORMAT,
             AudioCapturePCMStreamFormat *arg);
*/
#define AUDIO_CAPTURE_GET_PCM_STREAM_FORMAT                 (int)CDI_IOR_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+15U), AudioCapturePCMStreamFormat)

/* int ioctl(int fd,
             int request == AUDIO_CAPTURE_CONFIGURE_MODE,
             uint32_t *captureMode);
*/
#define AUDIO_CAPTURE_CONFIGURE_MODE                        (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_CAP_BASE+16U), uint32_t)

#endif
/* End of File. */
