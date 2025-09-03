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
CDI header file for the analogue service digitiser device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_DIGITISER_H__
#define __NDS_CDI_DIGITISER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* Digitiser Video Features definitions. */

/* Obsolete:
   The following definitions for Digitiser Video Features (DIGITISER_FEATURE_VIDEO_*)
   are obsolete as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DIGITISER_FEATURE_VIDEO_30HZ    (0x00000001U)
#define DIGITISER_FEATURE_VIDEO_25HZ    (0x00000002U)

/* Digitiser Audio Features definitions. */

/* Obsolete:
   The following definitions for Digitiser Audio Features (DIGITISER_FEATURE_AUDIO_*)
   are obsolete as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DIGITISER_FEATURE_AUDIO_MONO         (0x00000001U)
#define DIGITISER_FEATURE_AUDIO_BTSC         (0x00000002U)
#define DIGITISER_FEATURE_AUDIO_ZWEITON_M    (0x00000004U)

/* Digitiser Audio Sample Rate Definitions definitions. */
#define DIGITISER_AUDIO_SAMPLE_RATE_16KHZ    (0x00000001U)
#define DIGITISER_AUDIO_SAMPLE_RATE_22KHZ    (0x00000002U)
#define DIGITISER_AUDIO_SAMPLE_RATE_24KHZ    (0x00000004U)
#define DIGITISER_AUDIO_SAMPLE_RATE_32KHZ    (0x00000008U)
#define DIGITISER_AUDIO_SAMPLE_RATE_44KHZ    (0x00000010U)
#define DIGITISER_AUDIO_SAMPLE_RATE_48KHZ    (0x00000020U)

/* Digitiser Video Frame Rate Definitions definitions. */
#define DIGITISER_VIDEO_FRAMERATE_30HZ    (0x00000001U)
#define DIGITISER_VIDEO_FRAMERATE_25HZ    (0x00000002U)

/* Audio Modulation Definitions definitions. */
#define DIGITISER_AUDIO_MODULATION_MONO           (0x00000001U)
#define DIGITISER_AUDIO_MODULATION_BTSC_STEREO    (0x00000002U)
#define DIGITISER_AUDIO_MODULATION_BTSC_SAP       (0x00000004U)
#define DIGITISER_AUDIO_MODULATION_ZWEITON_M      (0x00000008U)
#define DIGITISER_AUDIO_MODULATION_NICAM_728      (0x00000010U)

/* Capabilities definitions. */
#define DIGITISER_CAP_V0    (0x00000001U)
#define DIGITISER_CAP_V1    (0x00000002U)

/* DigitiserCaps structure */

/* Obsolete:
   The following definition for DigitiserCaps is obsolete
   as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DigitiserCaps_cdi
{
    uint32_t  videoResolutions;
    uint32_t  videoFeatures;
    uint32_t  audioFeatures;
    uint8_t   numConnections;
} DigitiserCaps;

/* Digitiser AudioMode definitions. */

/* Obsolete:
   The following definitions for Digitiser AudioMode (DIGITISER_AUDIO_MODE_*)
   are obsolete as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DIGITISER_AUDIO_MODE_MONO           (0x00000001U)
#define DIGITISER_AUDIO_MODE_BTSC_STEREO    (0x00000002U)
#define DIGITISER_AUDIO_MODE_BTSC_SAP       (0x00000004U)
#define DIGITISER_AUDIO_MODE_ZWEITON_M      (0x00000008U)

/* DigitiserConfiguration structure */

/* Obsolete:
   The following definition for DigitiserConfiguration is obsolete
   as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DigitiserConfiguration_cdi
{
    uint32_t  videoResolution;
    uint32_t  videoFeature;
    uint32_t  audioFeature;
    uint32_t  audioMode;
    uint32_t  audioCarrierOffset;
} DigitiserConfiguration;

/* DigitiserCapsEx structure */
typedef struct DigitiserCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} DigitiserCapsEx;

typedef DigitiserCaps DigitiserCapsV0;

/* DigitiserCapsV1 structure */
typedef struct DigitiserCapsV1_cdi
{
    uint32_t  features;
    uint32_t  videoFrameRates;
    uint32_t  videoResolutions;
    uint32_t  vbiModulations;
    uint32_t  audioSampleRates;
    uint32_t  audioModulations;
    uint8_t   numConnections;
} DigitiserCapsV1;

/* DigitiserVbiLineConfigure structure */
typedef struct DigitiserVbiLineConfigure_cdi
{
    uint16_t  line;
    uint32_t  modulation;
} DigitiserVbiLineConfigure;

/* DigitiserConfigurationEx structure */
typedef struct DigitiserConfigurationEx_cdi
{
    uint32_t                   videoFrameRate;
    uint32_t                   videoResolution;
    uint16_t                   numVbiLines;
    DigitiserVbiLineConfigure  *vbiLines;
    uint32_t                   audioSampleRate;
    uint32_t                   audioModulation;
    uint32_t                   audioCarrierOffset;
} DigitiserConfigurationEx;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DIGITISER_GET_CONNECTION_NAME,
             ConnectionName *name);
*/
#define DIGITISER_GET_CONNECTION_NAME          (int)CDI_IORW_T(CDI_FE_ID, (CDI_DEV_DIGIT_BASE+0U), ConnectionName)

/* int ioctl(int fd,
             int request == DIGITISER_GET_CAPS,
             DigitiserCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl DIGITISER_GET_CAPS
   is obsolete as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DIGITISER_GET_CAPS                     (int)CDI_IOR_T(CDI_FE_ID, (CDI_DEV_DIGIT_BASE+1U), DigitiserCaps)

/* int ioctl(int fd,
             int request == DIGITISER_ATTACH_SOURCE,
             DeviceName *arg);
*/
#define DIGITISER_ATTACH_SOURCE                (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_DIGIT_BASE+2U), DeviceName)

/* int ioctl(int fd,
             int request == DIGITISER_START,
             DigitiserConfiguration *arg);
*/

/* Obsolete:
   The following definition for ioctl DIGITISER_START
   is obsolete as of CDI [version 2] Issue 13.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DIGITISER_START                        (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_DIGIT_BASE+3U), DigitiserConfiguration)

/* int ioctl(int fd,
             int request == DIGITISER_STOP);
*/
#define DIGITISER_STOP                         (int)CDI_IO(CDI_FE_ID, (CDI_DEV_DIGIT_BASE+4U))

/* int ioctl(int fd,
             int request == DIGITISER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define DIGITISER_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_FE_ID, (CDI_DEV_DIGIT_BASE+5U), uint32_t)

/* int ioctl(int fd,
             int request == DIGITISER_GET_CAPS_EX,
             DigitiserCapsEx *arg);
*/
#define DIGITISER_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_FE_ID, (CDI_DEV_DIGIT_BASE+6U), DigitiserCapsEx)

/* int ioctl(int fd,
             int request == DIGITISER_START_EX,
             DigitiserConfigurationEx *arg);
*/
#define DIGITISER_START_EX                     (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_DIGIT_BASE+7U), DigitiserConfigurationEx)

#endif
/* End of File. */
