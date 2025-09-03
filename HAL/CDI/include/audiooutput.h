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
CDI header file for the audio output device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_AUDIOOUTPUT_H__
#define __NDS_CDI_AUDIOOUTPUT_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* AudioOutput SpeakerPos definitions. */

/* Obsolete:
   The following definitions for AudioOutput SpeakerPos (AUDIO_OUTPUT_SPEAKER_POS_*)
   are obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_OUTPUT_SPEAKER_POS_FRONT_LEFT             (0x00000001U)
#define AUDIO_OUTPUT_SPEAKER_POS_FRONT_CENTRE           (0x00000002U)
#define AUDIO_OUTPUT_SPEAKER_POS_FRONT_RIGHT            (0x00000004U)
#define AUDIO_OUTPUT_SPEAKER_POS_LEFT_SURROUND          (0x00000008U)
#define AUDIO_OUTPUT_SPEAKER_POS_RIGHT_SURROUND         (0x00000010U)
#define AUDIO_OUTPUT_SPEAKER_POS_REAR_LEFT_SURROUND     (0x00000020U)
#define AUDIO_OUTPUT_SPEAKER_POS_REAR_CENTRE            (0x00000040U)
#define AUDIO_OUTPUT_SPEAKER_POS_REAR_RIGHT_SURROUND    (0x00000080U)
#define AUDIO_OUTPUT_SPEAKER_POS_SUBWOOFER              (0x00010000U)

/* AudioOutput SpeakerType definitions. */

/* Obsolete:
   The following definitions for AudioOutput SpeakerType (AUDIO_OUTPUT_SPEAKER_TYPE_*)
   are obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_OUTPUT_SPEAKER_TYPE_NOT_PRESENT    (0x00000000U)
#define AUDIO_OUTPUT_SPEAKER_TYPE_SMALL          (0x00000001U)
#define AUDIO_OUTPUT_SPEAKER_TYPE_LARGE          (0x00000002U)

/* Capabilities Versions definitions. */
#define AUDIO_OUTPUT_CAP_V0    (0x00000001U)
#define AUDIO_OUTPUT_CAP_V1    (0x00000002U)

/* AudioSpeakerConfiguration structure */

/* Obsolete:
   The following definition for AudioSpeakerConfiguration is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioSpeakerConfiguration_cdi
{
    uint16_t  frontLeft;
    uint16_t  frontCentre;
    uint16_t  frontRight;
    uint16_t  leftSurround;
    uint16_t  rightSurround;
    uint16_t  rearLeftSurround;
    uint16_t  rearCentre;
    uint16_t  rearRightSurround;
    uint8_t   subwooferPresent;
} AudioSpeakerConfiguration;

/* AudioOutputAttenuation structure */

/* Obsolete:
   The following definition for AudioOutputAttenuation is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioOutputAttenuation_cdi
{
    uint32_t  speakerPositions;
    uint16_t  frontLeft;
    uint16_t  frontCentre;
    uint16_t  frontRight;
    uint16_t  leftSurround;
    uint16_t  rightSurround;
    uint16_t  rearLeftSurround;
    uint16_t  rearCentre;
    uint16_t  rearRightSurround;
    uint16_t  subwoofer;
} AudioOutputAttenuation;

/* AudioOutputDelay structure */

/* Obsolete:
   The following definition for AudioOutputDelay is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioOutputDelay_cdi
{
    uint32_t  speakerPositions;
    uint16_t  frontLeft;
    uint16_t  frontCentre;
    uint16_t  frontRight;
    uint16_t  leftSurround;
    uint16_t  rightSurround;
    uint16_t  rearLeftSurround;
    uint16_t  rearCentre;
    uint16_t  rearRightSurround;
    uint16_t  subwoofer;
} AudioOutputDelay;

/* AudioOutputCapsEx structure */
typedef struct AudioOutputCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} AudioOutputCapsEx;

/* AudioOutputCaps structure */

/* Obsolete:
   The following definition for AudioOutputCaps is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct AudioOutputCaps_cdi
{
    uint32_t  speakerPositions;
    uint8_t   attenuationControl;
    uint32_t  speakerAttenuationControls;
    uint32_t  speakerDelayControls;
    uint32_t  attenuationMax;
    uint32_t  delayMax;
    uint32_t  speakerTypes;
    uint8_t   numConnections;
} AudioOutputCaps;

typedef AudioOutputCaps AudioOutputCapsV0;

/* Features Definitions definitions. */
#define AUDIO_OUTPUT_FEATURE_ATTENUATION_CONTROL    (0x00000001U)
#define AUDIO_OUTPUT_FEATURE_DELAY_CONTROL          (0x00000002U)

/* AudioOutputCapsV1 structure */
typedef struct AudioOutputCapsV1_cdi
{
    uint32_t  features;
    int16_t   attenuationMax;
    uint16_t  attenuationStep;
    uint16_t  delayMax;
    uint8_t   numConnections;
} AudioOutputCapsV1;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_GET_CONNECTION_NAME,
             ConnectionName *arg);
*/
#define AUDIO_OUTPUT_GET_CONNECTION_NAME          (int)CDI_IOR_T(CDI_ANAOUTS_ID, (CDI_DEV_AUDOUT_BASE+0U), ConnectionName)

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_GET_CAPS,
             AudioOutputCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_OUTPUT_GET_CAPS
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_OUTPUT_GET_CAPS                     (int)CDI_IOR_T(CDI_ANAOUTS_ID, (CDI_DEV_AUDOUT_BASE+1U), AudioOutputCaps)

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_SPEAKERS_CONFIGURE,
             AudioSpeakerConfiguration *arg);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_OUTPUT_SPEAKERS_CONFIGURE
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_OUTPUT_SPEAKERS_CONFIGURE           (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_AUDOUT_BASE+2U), AudioSpeakerConfiguration)

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_ATTACH_SOURCE,
             DeviceName *arg);
*/
#define AUDIO_OUTPUT_ATTACH_SOURCE                (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_AUDOUT_BASE+3U), DeviceName)

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_SET_ATTENUATION,
             AudioOutputAttenuation *arg);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_OUTPUT_SET_ATTENUATION
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_OUTPUT_SET_ATTENUATION              (int)CDI_IORW_T(CDI_ANAOUTS_ID, (CDI_DEV_AUDOUT_BASE+4U), AudioOutputAttenuation)

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_SET_DELAY,
             AudioOutputDelay *arg);
*/

/* Obsolete:
   The following definition for ioctl AUDIO_OUTPUT_SET_DELAY
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define AUDIO_OUTPUT_SET_DELAY                    (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_AUDOUT_BASE+5U), AudioOutputDelay)

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_MUTE_CONTROL,
             int muteControl);
*/
#define AUDIO_OUTPUT_MUTE_CONTROL                 (int)CDI_IOW_I(CDI_ANAOUTS_ID, (CDI_DEV_AUDOUT_BASE+6U))

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define AUDIO_OUTPUT_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_ANAOUTS_ID, (CDI_DEV_AUDOUT_BASE+7U), uint32_t)

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_GET_CAPS_EX,
             AudioOutputCapsEx *arg);
*/
#define AUDIO_OUTPUT_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_ANAOUTS_ID, (CDI_DEV_AUDOUT_BASE+8U), AudioOutputCapsEx)

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_SET_ATTENUATION_EX,
             int16_t *attenuation);
*/
#define AUDIO_OUTPUT_SET_ATTENUATION_EX           (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_AUDOUT_BASE+9U), int16_t)

/* int ioctl(int fd,
             int request == AUDIO_OUTPUT_SET_DELAY_EX,
             uint16_t *delay);
*/
#define AUDIO_OUTPUT_SET_DELAY_EX                 (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_AUDOUT_BASE+10U), uint16_t)

#endif
/* End of File. */
