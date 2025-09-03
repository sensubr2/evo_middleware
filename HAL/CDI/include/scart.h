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
CDI header file for the scart device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_SCART_H__
#define __NDS_CDI_SCART_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* SCART Video Format definitions. */
#define SCART_VIDEO_FORMAT_CVBS        (0x01U)
#define SCART_VIDEO_FORMAT_RGB_CVBS    (0x02U)
#define SCART_VIDEO_FORMAT_YC          (0x04U)
#define SCART_VIDEO_FORMAT_YUV_CVBS    (0x08U)

/* SCART Events definitions. */
#define SCART_EVENT_SLOW_SWITCHING_CHANGED    (0x00000002U)
/* Obsolete:
	The following definition for SCART_EVENT_SLOW_SWITCHING_RAISED is obsolete
	as of CDI [version 2] Issue 6
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define SCART_EVENT_SLOW_SWITCHING_RAISED     (0x00000001U)

/* SCART Capabilities versions definitions. */
#define SCART_CAP_V0    (0x00000001U)
#define SCART_CAP_V1    (0x00000002U)
#define SCART_CAP_V2    (0x00000004U)

/* SCART Slow Switching definitions. */
#define SCART_SLOW_SWITCHING_DISABLED    (0U)
#define SCART_SLOW_SWITCHING_4_3         (1U)
#define SCART_SLOW_SWITCHING_16_9        (2U)

/* Audio Channel Selection Definitions definitions. */
#define SCART_AUDIO_CHANNEL_STEREO_DEFAULT    (0x1U)
#define SCART_AUDIO_CHANNEL_MONO_LEFT         (0x2U)
#define SCART_AUDIO_CHANNEL_MONO_RIGHT        (0x4U)
#define SCART_AUDIO_CHANNEL_MONO_MIX          (0x8U)

/* SCARTCapsEx structure */
typedef struct SCARTCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} SCARTCapsEx;

/* SCARTCaps structure */

/* Obsolete:
   The following definition for SCARTCaps is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct SCARTCaps_cdi
{
    uint32_t  videoFormats;
    uint8_t   avMixerId;
} SCARTCaps;

typedef SCARTCaps SCARTCapsV0;

/* SCART Features definitions. */
#define SCART_FEATURE_AUDIO_ATTENUATION          (0x00000001U)
#define SCART_FEATURE_AUDIO_MUTE_CONTROL         (0x00000002U)
#define SCART_FEATURE_VIDEO_MUTE_CONTROL         (0x00000004U)
#define SCART_FEATURE_VIDEO_RGB_GAIN             (0x00000008U)
#define SCART_FEATURE_SLOW_SWITCHING_INPUT       (0x00000010U)
#define SCART_FEATURE_AUDIO_CHANNEL_SELECTION    (0x00000020U)

/* SCARTCapsV1 structure */

/* Obsolete:
   The following definition for SCARTCapsV1 is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct SCARTCapsV1_cdi
{
    uint32_t  videoFormats;
    uint8_t   avMixerId;
    uint32_t  features;
    int16_t   audioAttenuationMin;
    int16_t   audioAttenuationMax;
    uint8_t   audioAttenuationStep;
    int16_t   videoRGBOutputLevelDefault;
    int16_t   videoRGBOutputLevelMin;
    int16_t   videoRGBOutputLevelMax;
    int16_t   videoRGBOutputLevelStep;
} SCARTCapsV1;

/* SCARTCapsV2 structure */
typedef struct SCARTCapsV2_cdi
{
    uint32_t  videoFormats;
    uint8_t   avMixerId;
    uint32_t  features;
    int16_t   audioAttenuationMin;
    int16_t   audioAttenuationMax;
    uint8_t   audioAttenuationStep;
    int16_t   videoRGBOutputLevelDefault;
    int16_t   videoRGBOutputLevelMin;
    int16_t   videoRGBOutputLevelMax;
    int16_t   videoRGBOutputLevelStep;
    uint8_t   channelSelections;
} SCARTCapsV2;

/* Slow Switching Mode Definitions definitions. */
#define SCART_SLOW_SWITCHING_MODE_OUTPUT    (1U)
#define SCART_SLOW_SWITCHING_MODE_INPUT     (2U)


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == SCART_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define SCART_SUBSCRIBE_EVENTS                   (int)CDI_IOW_I(CDI_ANAOUTS_ID, (CDI_DEV_SCART_BASE+0U))

/* int ioctl(int fd,
             int request == SCART_GET_EVENTS,
             int *events);
*/
#define SCART_GET_EVENTS                         (int)CDI_IOR_I(CDI_ANAOUTS_ID, (CDI_DEV_SCART_BASE+1U))

/* int ioctl(int fd,
             int request == SCART_GET_CAPS,
             SCARTCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl SCART_GET_CAPS
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SCART_GET_CAPS                           (int)CDI_IOR_T(CDI_ANAOUTS_ID, (CDI_DEV_SCART_BASE+2U), SCARTCaps)

/* int ioctl(int fd,
             int request == SCART_CONFIGURE,
             uint32_t *videoFormat);
*/
#define SCART_CONFIGURE                          (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_SCART_BASE+3U), uint32_t)

/* int ioctl(int fd,
             int request == SCART_SET_SLOW_SWITCHING,
             int slowSwitchingState);
*/
#define SCART_SET_SLOW_SWITCHING                 (int)CDI_IOW_I(CDI_ANAOUTS_ID, (CDI_DEV_SCART_BASE+4U))

/* int ioctl(int fd,
             int request == SCART_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define SCART_GET_CAPS_EX_VERSIONS               (int)CDI_IOR_T(CDI_ANAOUTS_ID, (CDI_DEV_SCART_BASE+5U), uint32_t)

/* int ioctl(int fd,
             int request == SCART_GET_CAPS_EX,
             SCARTCapsEx *arg);
*/
#define SCART_GET_CAPS_EX                        (int)CDI_IORW_T(CDI_ANAOUTS_ID, (CDI_DEV_SCART_BASE+6U), SCARTCapsEx)

/* int ioctl(int fd,
             int request == SCART_AUDIO_SET_ATTENUATION,
             int16_t *attenuation);
*/
#define SCART_AUDIO_SET_ATTENUATION              (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_SCART_BASE+7U), int16_t)

/* int ioctl(int fd,
             int request == SCART_AUDIO_MUTE_CONTROL,
             uint8_t *arg);
*/
#define SCART_AUDIO_MUTE_CONTROL                 (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_SCART_BASE+8U), uint8_t)

/* int ioctl(int fd,
             int request == SCART_VIDEO_MUTE_CONTROL,
             uint8_t *arg);
*/
#define SCART_VIDEO_MUTE_CONTROL                 (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_SCART_BASE+9U), uint8_t)

/* int ioctl(int fd,
             int request == SCART_VIDEO_SET_RGB_OUTPUT_LEVEL,
             uint16_t *arg);
*/
#define SCART_VIDEO_SET_RGB_OUTPUT_LEVEL         (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_SCART_BASE+10U), uint16_t)

/* int ioctl(int fd,
             int request == SCART_GET_SLOW_SWITCHING,
             int *slowSwitchingState);
*/
#define SCART_GET_SLOW_SWITCHING                 (int)CDI_IOR_I(CDI_ANAOUTS_ID, (CDI_DEV_SCART_BASE+11U))

/* int ioctl(int fd,
             int request == SCART_SET_SLOW_SWITCHING_MODE,
             int mode);
*/
#define SCART_SET_SLOW_SWITCHING_MODE            (int)CDI_IOW_I(CDI_ANAOUTS_ID, (CDI_DEV_SCART_BASE+12U))

/* int ioctl(int fd,
             int request == SCART_AUDIO_SELECT_CHANNEL,
             uint8_t *channelSelection);
*/
#define SCART_AUDIO_SELECT_CHANNEL               (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_SCART_BASE+13U), uint8_t)

#endif
/* End of File. */
