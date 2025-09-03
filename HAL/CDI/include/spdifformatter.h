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
CDI header file for the spdif audio formatting device device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_SPDIFFORMATTER_H__
#define __NDS_CDI_SPDIFFORMATTER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>
#include <common.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define SPDIF_FORMATTER_CAP_V0    (0x00000001U)
#define SPDIF_FORMATTER_CAP_V1    (0x00000002U)
#define SPDIF_FORMATTER_CAP_V2    (0x00000004U)
#define SPDIF_FORMATTER_CAP_V3    (0x00000008U)
#define SPDIF_FORMATTER_CAP_V4    (0x00000010U)

/* Audio Decoder Selection Definitions definitions. */
#define SPDIF_FORMATTER_DECODER_PASSTHROUGH    (0x01U)
#define SPDIF_FORMATTER_DECODER_TRANSCODED     (0x02U)

/* PCM Format definitions. */
#define SPDIF_FORMATTER_FORMAT_PCM_2CH        (0x00000001U)
#define SPDIF_FORMATTER_FORMAT_PCM_MULTICH    (0x00000002U)

/* Encoded Audio Format Definitions definitions. */
#define SPDIF_FORMATTER_ENCODED_AC3              (0x00000001U)
#define SPDIF_FORMATTER_ENCODED_DTS              (0x00000002U)
#define SPDIF_FORMATTER_ENCODED_AAC_ADTS         (0x00000004U)
#define SPDIF_FORMATTER_ENCODED_AAC_LOAS         (0x00000008U)
#define SPDIF_FORMATTER_ENCODED_AC3_PLUS         (0x00000010U)
#define SPDIF_FORMATTER_ENCODED_MPEG_ISO         (0x00000020U)
#define SPDIF_FORMATTER_ENCODED_DOLBY_TRUE_HD    (0x00000040U)
#define SPDIF_FORMATTER_ENCODED_WMA_PRO          (0x00000080U)

/* SPDIFAttachmentIds structure */
typedef struct SPDIFAttachmentIds_cdi
{
    uint8_t  *audioDecoderIds;
    uint8_t  *audioMixerIds;
} SPDIFAttachmentIds;

/* SPDIFAttachments structure */

/* Obsolete:
   The following definition for SPDIFAttachments is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct SPDIFAttachments_cdi
{
    uint8_t  audioDecoderId;
    uint8_t  audioMixerId;
} SPDIFAttachments;

/* SPDIFAudioConfiguration structure */

/* Obsolete:
   The following definition for SPDIFAudioConfiguration is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct SPDIFAudioConfiguration_cdi
{
    uint8_t  audioMode;
    uint8_t  sourceDevice;
} SPDIFAudioConfiguration;

/* SPDIFCapsEx structure */
typedef struct SPDIFCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} SPDIFCapsEx;

/* SPDIFCaps structure */

/* Obsolete:
   The following definition for SPDIFCaps is obsolete
   as of CDI [version 2] Issue 6.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct SPDIFCaps_cdi
{
    uint8_t  numAudioDecoderConnections;
    uint8_t  numAudioMixerConnections;
} SPDIFCaps;

typedef SPDIFCaps SPDIFCapsV0;

/* Features Definitions definitions. */
#define SPDIF_FORMATTER_FEATURE_EXTENDED_ATTENUATION_CONTROL    (0x00000004U)
#define SPDIF_FORMATTER_FEATURE_EXTENDED_DELAY_CONTROL          (0x00000008U)
#define SPDIF_FORMATTER_FEATURE_CONFIGURE_CP                    (0x00000010U)
/* Obsolete:
	The following definitions for SPDIF_FORMATTER_FEATURE_* are obsolete
	as of CDI [version 2] Issue 8.
	The definitions may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define SPDIF_FORMATTER_FEATURE_ATTENUATION_CONTROL             (0x00000001U)
#define SPDIF_FORMATTER_FEATURE_DELAY_CONTROL                   (0x00000002U)

/* SPDIFCapsV1 structure */

/* Obsolete:
   The following definition for SPDIFCapsV1 is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct SPDIFCapsV1_cdi
{
    uint8_t   numAudioDecoderConnections;
    uint8_t   numAudioMixerConnections;
    uint32_t  features;
    uint32_t  attenuationMax;
    uint32_t  attenuationStep;
    uint32_t  delayMax;
} SPDIFCapsV1;

/* SPDIFCapsV2 structure */

/* Obsolete:
   The following definition for SPDIFCapsV2 is obsolete
   as of CDI [version 2] Issue 15.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct SPDIFCapsV2_cdi
{
    uint8_t   numAudioDecoderConnections;
    uint8_t   numAudioMixerConnections;
    uint32_t  features;
    int16_t   attenuationMax;
    uint16_t  attenuationStep;
    uint16_t  delayMax;
    uint8_t   delayAudioModes;
} SPDIFCapsV2;

/* SPDIFCapsV3 structure */

/* Obsolete:
   The following definition for SPDIFCapsV3 is obsolete
   as of CDI [version 2] Issue 21.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct SPDIFCapsV3_cdi
{
    uint8_t   numAudioDecoderConnections;
    uint8_t   numAudioMixerConnections;
    uint32_t  features;
    int16_t   attenuationMax;
    uint16_t  attenuationStep;
    uint16_t  delayMax;
    uint8_t   delayAudioModes;
    uint8_t   decoderOutputSelections;
} SPDIFCapsV3;

/* SPDIFCapsV4 structure */
typedef struct SPDIFCapsV4_cdi
{
    uint32_t  features;
    uint8_t   numSourceConnections;
    int16_t   attenuationMax;
    uint16_t  attenuationStep;
    uint16_t  delayMax;
    uint8_t   delayAudioModes;
    uint8_t   decoderOutputSelections;
    uint32_t  pcmOutputFormats;
    uint32_t  encodedFormats;
} SPDIFCapsV4;

/* SPDIFAttachmentsEx structure */
typedef struct SPDIFAttachmentsEx_cdi
{
    uint8_t  audioDecoderId;
    uint8_t  audioMixerId;
} SPDIFAttachmentsEx;

/* SPDIFConfigureCP structure */
typedef struct SPDIFConfigureCP_cdi
{
    uint8_t  categoryCode;
    uint8_t  bitCp;
    uint8_t  bitL;
    uint8_t  bitsCGMSA;
    uint8_t  bitCGMSAValidity;
} SPDIFConfigureCP;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_GET_CAPS,
             SPDIFCaps *caps);
*/

/* Obsolete:
   The following definition for ioctl SPDIF_FORMATTER_GET_CAPS
   is obsolete as of CDI [version 2] Issue 6
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SPDIF_FORMATTER_GET_CAPS                           (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+0U), SPDIFCaps)

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_GET_CONNECTION_IDS,
             SPDIFAttachmentIds *arg);
*/

/* Obsolete:
   The following definition for ioctl SPDIF_FORMATTER_GET_CONNECTION_IDS
   is obsolete as of CDI [version 2] Issue 21.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SPDIF_FORMATTER_GET_CONNECTION_IDS                 (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+1U), SPDIFAttachmentIds)

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_ATTACH,
             SPDIFAttachments *arg);
*/

/* Obsolete:
   The following definition for ioctl SPDIF_FORMATTER_ATTACH
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SPDIF_FORMATTER_ATTACH                             (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+2U), SPDIFAttachments)

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_SET_AUDIO_MODE,
             SPDIFAudioConfiguration *arg);
*/

/* Obsolete:
   The following definition for ioctl SPDIF_FORMATTER_SET_AUDIO_MODE
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SPDIF_FORMATTER_SET_AUDIO_MODE                     (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+3U), SPDIFAudioConfiguration)

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_MUTE_CONTROL,
             int mute);
*/
#define SPDIF_FORMATTER_MUTE_CONTROL                       (int)CDI_IOW_I(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+4U))

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define SPDIF_FORMATTER_GET_CAPS_EX_VERSIONS               (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+5U), uint32_t)

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_GET_CAPS_EX,
             SPDIFCapsEx *arg);
*/
#define SPDIF_FORMATTER_GET_CAPS_EX                        (int)CDI_IORW_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+6U), SPDIFCapsEx)

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_SET_ATTENUATION,
             uint32_t *attenuation);
*/

/* Obsolete:
   The following definition for ioctl SPDIF_FORMATTER_SET_ATTENUATION
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SPDIF_FORMATTER_SET_ATTENUATION                    (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+7U), uint32_t)

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_SET_DELAY,
             uint32_t *delay);
*/

/* Obsolete:
   The following definition for ioctl SPDIF_FORMATTER_SET_DELAY
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SPDIF_FORMATTER_SET_DELAY                          (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+8U), uint32_t)

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_ATTACH_EX,
             SPDIFAttachmentsEx *arg);
*/

/* Obsolete:
   The following definition for ioctl SPDIF_FORMATTER_ATTACH_EX
   is obsolete as of CDI [version 2] Issue 21.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SPDIF_FORMATTER_ATTACH_EX                          (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+9U), SPDIFAttachmentsEx)

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_DETACH);
*/
#define SPDIF_FORMATTER_DETACH                             (int)CDI_IO(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+10U))

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_SET_AUDIO_MODE_EX,
             uint8_t *audioMode);
*/

/* Obsolete:
   The following definition for ioctl SPDIF_FORMATTER_SET_AUDIO_MODE_EX
   is obsolete as of CDI [version 2] Issue 21.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SPDIF_FORMATTER_SET_AUDIO_MODE_EX                  (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+11U), uint8_t)

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_SET_DELAY_EX,
             uint16_t *delay);
*/
#define SPDIF_FORMATTER_SET_DELAY_EX                       (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+12U), uint16_t)

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_SET_ATTENUATION_EX,
             int16_t *attenuation);
*/
#define SPDIF_FORMATTER_SET_ATTENUATION_EX                 (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+13U), int16_t)

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_SELECT_DECODER_OUTPUT,
             uint8_t *decoderOutputSelection);
*/
#define SPDIF_FORMATTER_SELECT_DECODER_OUTPUT              (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+14U), uint8_t)

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_CONFIGURE_CP,
             SPDIFConfigureCP *arg);
*/
#define SPDIF_FORMATTER_CONFIGURE_CP                       (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+15U), SPDIFConfigureCP)

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_GET_SOURCE_CONNECTION_NAME,
             ConnectionName *deviceName);
*/
#define SPDIF_FORMATTER_GET_SOURCE_CONNECTION_NAME         (int)CDI_IORW_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+16U), ConnectionName)

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_ATTACH_SOURCE,
             DeviceName *sourceDevice);
*/
#define SPDIF_FORMATTER_ATTACH_SOURCE                      (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+17U), DeviceName)

/* int ioctl(int fd,
             int request == SPDIF_FORMATTER_SELECT_MIXER_OUTPUT,
             uint32_t *mixerOutputSelection);
*/
#define SPDIF_FORMATTER_SELECT_MIXER_OUTPUT                (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_SPDIF_BASE+18U), uint32_t)

#endif
/* End of File. */
