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
CDI header file for the denc device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_DENC_H__
#define __NDS_CDI_DENC_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <avoutputcommon.h>

/* Definitions and types. */
/* DENC Standard definitions. */
#define DENC_STANDARD_NONE          (0x00000000U)
#define DENC_STANDARD_PAL_BDGHI     (0x00000001U)
#define DENC_STANDARD_PAL_M         (0x00000002U)
#define DENC_STANDARD_PAL_N         (0x00000004U)
#define DENC_STANDARD_PAL_N_C       (0x00000008U)
#define DENC_STANDARD_NTSC_M        (0x00000010U)
#define DENC_STANDARD_NTSC_M_443    (0x00000020U)
#define DENC_STANDARD_NTSC_J        (0x00000040U)
#define DENC_STANDARD_SECAM         (0x00000080U)

/* VBI data type definitions. */

/* Obsolete:
   The following definitions for VBI data type (DENC_VBI_DATA_TYPE_*)
   are obsolete as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DENC_VBI_DATA_TYPE_NONE           (VBI_DATA_TYPE_NONE)
#define DENC_VBI_DATA_TYPE_WSS            (VBI_DATA_TYPE_WSS)
#define DENC_VBI_DATA_TYPE_VPS            (VBI_DATA_TYPE_VPS)
#define DENC_VBI_DATA_TYPE_CGMS           (VBI_DATA_TYPE_CGMS)
#define DENC_VBI_DATA_TYPE_MACROVISION    (VBI_DATA_TYPE_MACROVISION)
#define DENC_VBI_DATA_TYPE_CC             (VBI_DATA_TYPE_CC)
#define DENC_VBI_DATA_TYPE_RAW            (VBI_DATA_TYPE_RAW)
#define DENC_VBI_DATA_TYPE_TTX            (VBI_DATA_TYPE_TTX)

/* Teletext format definitions. */

/* Obsolete:
   The following definitions for Teletext format (DENC_VBI_TTX_STANDARD_*)
   are obsolete as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DENC_VBI_TTX_STANDARD_A    (VBI_TTX_STANDARD_A)
#define DENC_VBI_TTX_STANDARD_B    (VBI_TTX_STANDARD_B)
#define DENC_VBI_TTX_STANDARD_C    (VBI_TTX_STANDARD_C)
#define DENC_VBI_TTX_STANDARD_D    (VBI_TTX_STANDARD_D)

/* DENC OutputFormat definitions. */
#define DENC_OUTPUT_FORMAT_RGB     (0x00000001U)
#define DENC_OUTPUT_FORMAT_YUV     (0x00000002U)
#define DENC_OUTPUT_FORMAT_YC      (0x00000004U)
#define DENC_OUTPUT_FORMAT_CVBS    (0x00000008U)

/* Capabilities Versions definitions. */
#define DENC_CAP_V0    (0x00000001U)
#define DENC_CAP_V1    (0x00000002U)
#define DENC_CAP_V2    (0x00000004U)
#define DENC_CAP_V3    (0x00000008U)

/* Colour Space Definitions definitions. */
#define DENC_COLOUR_SPACE_SMPTE_240M    (0x01U)
#define DENC_COLOUR_SPACE_ITU_601       (0x02U)
#define DENC_COLOUR_SPACE_ITU_709       (0x04U)

/* Video Format Definitions definitions. */
#define DENC_VIDEO_FORMAT_SD    (0x01U)
#define DENC_VIDEO_FORMAT_HD    (0x02U)

/* Video Timing Definitions definitions. */
#define DENC_VT_640x480_P_60        (0x00000001U)
#define DENC_VT_720x480_P_5994      (0x00000002U)
#define DENC_VT_720x480_P_60        (0x00000004U)
#define DENC_VT_720x480_I_5994      (0x00000008U)
#define DENC_VT_720x480_I_60        (0x00000010U)
#define DENC_VT_720x576_P_50        (0x00000040U)
#define DENC_VT_720x576_I_50        (0x00000080U)
#define DENC_VT_1280x720_P_2398     (0x00000100U)
#define DENC_VT_1280x720_P_24       (0x00000200U)
#define DENC_VT_1280x720_P_25       (0x00000400U)
#define DENC_VT_1280x720_P_2997     (0x00000800U)
#define DENC_VT_1280x720_P_30       (0x00001000U)
#define DENC_VT_1280x720_P_50       (0x00002000U)
#define DENC_VT_1280x720_P_5994     (0x00004000U)
#define DENC_VT_1280x720_P_60       (0x00008000U)
#define DENC_VT_1920x1080_P_2398    (0x00010000U)
#define DENC_VT_1920x1080_P_24      (0x00020000U)
#define DENC_VT_1920x1080_P_25      (0x00040000U)
#define DENC_VT_1920x1080_P_2997    (0x00080000U)
#define DENC_VT_1920x1080_P_30      (0x00100000U)
#define DENC_VT_1920x1080_P_50      (0x00200000U)
#define DENC_VT_1920x1080_P_5994    (0x00400000U)
#define DENC_VT_1920x1080_P_60      (0x00800000U)
#define DENC_VT_1920x1080_I_50      (0x01000000U)
#define DENC_VT_1920x1080_I_5994    (0x02000000U)
#define DENC_VT_1920x1080_I_60      (0x04000000U)
/* Obsolete:
	The following definition for DENC_VT_720x483_P_5994 is obsolete
	as of CDI [version 2] Issue 12.
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define DENC_VT_720x483_P_5994      (0x00000020U)

/* DencVBICaps structure */

/* Obsolete:
   The following definition for DencVBICaps is obsolete
   as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DencVBICaps_cdi
{
    uint32_t  encoderIndex;
    uint32_t  insertionLatency;
    uint32_t  inputs;
    uint32_t  vbiDataTypes;
    uint32_t  teletextStandards;
} DencVBICaps;

/* DencAttachment structure */
typedef struct DencAttachment_cdi
{
    uint8_t  inputIndex;
    uint8_t  blenderId;
} DencAttachment;

/* DAC Video Format definitions. */
#define DENC_DAC_VIDEO_FORMAT_NONE    (0x00000000U)
#define DENC_DAC_VIDEO_FORMAT_Y       (0x00000001U)
#define DENC_DAC_VIDEO_FORMAT_U       (0x00000002U)
#define DENC_DAC_VIDEO_FORMAT_V       (0x00000004U)
#define DENC_DAC_VIDEO_FORMAT_R       (0x00000008U)
#define DENC_DAC_VIDEO_FORMAT_G       (0x00000010U)
#define DENC_DAC_VIDEO_FORMAT_B       (0x00000020U)
#define DENC_DAC_VIDEO_FORMAT_C       (0x00000040U)
#define DENC_DAC_VIDEO_FORMAT_CVBS    (0x00000080U)

/* DACConfiguration structure */
typedef struct DACConfiguration_cdi
{
    uint32_t  videoFormat;
    uint8_t   inputIndex;
    uint8_t   avMixerId;
} DACConfiguration;

/* DACsConfiguration structure */
typedef struct DACsConfiguration_cdi
{
    uint8_t           configurationIndex;
    DACConfiguration  *dacs;
} DACsConfiguration;

/* DencStandardParams structure */

/* Obsolete:
   The following definition for DencStandardParams is obsolete
   as of CDI [version 2] Issue 6
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DencStandardParams_cdi
{
    uint8_t  standard;
    uint8_t  interlaced;
    uint8_t  squarePixel;
    uint8_t  fieldRate60Hz;
} DencStandardParams;

/* DencVBIControl structure */

/* Obsolete:
   The following definition for DencVBIControl is obsolete
   as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DencVBIControl_cdi
{
    uint32_t  encoderIndex;
    uint32_t  type;
    uint32_t  control;
} DencVBIControl;

/* DencVBIData structure */

/* Obsolete:
   The following definition for DencVBIData is obsolete
   as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DencVBIData_cdi
{
    uint32_t  encoderIndex;
    uint32_t  type;
    uint32_t  line;
    uint32_t  length;
    uint8_t   *data;
} DencVBIData;

typedef MacrovisionWaveform DencMacrovisionWaveform;

/* DENC Macrovision definitions. */

/* Obsolete:
   The following definitions for DENC Macrovision (DENC_MACROVISION_VERSION_*)
   are obsolete as of CDI [version 2] Issue 6
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DENC_MACROVISION_VERSION_6_1     (MACROVISION_VERSION_6_1)
#define DENC_MACROVISION_VERSION_7_01    (MACROVISION_VERSION_7_01)

/* DencOutputLevelCaps structure */
typedef struct DencOutputLevelCaps_cdi
{
    uint32_t  format;
    uint32_t  defaultLevel;
    uint32_t  min;
    uint32_t  max;
    uint32_t  step;
} DencOutputLevelCaps;

/* DencOutputLevel structure */
typedef struct DencOutputLevel_cdi
{
    uint32_t  format;
    uint32_t  level;
} DencOutputLevel;

/* DencVBIEncoderCaps structure */

/* Obsolete:
   The following definition for DencVBIEncoderCaps is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DencVBIEncoderCaps_cdi
{
    uint32_t  encoderIndex;
    uint32_t  inputs;
    VBICaps   vbiCaps;
} DencVBIEncoderCaps;

/* DencVBIControlEx structure */

/* Obsolete:
   The following definition for DencVBIControlEx is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DencVBIControlEx_cdi
{
    uint32_t    encoderIndex;
    VBIControl  vbiControl;
} DencVBIControlEx;

/* DencVBIDataEx structure */

/* Obsolete:
   The following definition for DencVBIDataEx is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DencVBIDataEx_cdi
{
    uint32_t  encoderIndex;
    VBIData   vbiData;
} DencVBIDataEx;

/* DencCapsEx structure */
typedef struct DencCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} DencCapsEx;

/* DencCaps structure */

/* Obsolete:
   The following definition for DencCaps is obsolete
   as of CDI [version 2] Issue 6
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DencCaps_cdi
{
    uint32_t  standards;
    uint32_t  nonInterlaced;
    uint32_t  squarePixel;
    uint32_t  fieldRate60Hz;
    uint8_t   numInputs;
    uint8_t   numVBIEncoders;
    uint8_t   numDACs;
    uint8_t   numDACsConfigurations;
    uint8_t   outputLevelControl;
    uint8_t   selfTestControl;
    uint8_t   numBlenderConnections;
} DencCaps;

typedef DencCaps DencCapsV0;

/* DENC Feature Definitions definitions. */
#define DENC_FEATURE_OUTPUT_LEVEL_CONTROL       (0x00000001U)
#define DENC_FEATURE_SELF_TEST_MODES            (0x00000002U)
#define DENC_FEATURE_OVERRIDE_MACROVISION_EX    (0x00000010U)
/* Obsolete:
	The following definitions for DENC_FEATURE_* are obsolete
	as of CDI [version 2] Issue 8.
	The definitions may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define DENC_FEATURE_OVERRIDE_MACROVISION       (0x00000004U)
#define DENC_FEATURE_MACROVISION_APS            (0x00000008U)

/* DencCapsV1 structure */

/* Obsolete:
   The following definition for DencCapsV1 is obsolete
   as of CDI [version 2] Issue 6
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DencCapsV1_cdi
{
    uint32_t  features;
    uint32_t  supportedOutputFormats;
    uint32_t  standards;
    uint32_t  nonInterlaced;
    uint32_t  squarePixel;
    uint32_t  fieldRate60Hz;
    uint8_t   numInputs;
    uint8_t   numVBIEncoders;
    uint8_t   numDACs;
    uint8_t   numDACsConfigurations;
    uint8_t   numBlenderConnections;
} DencCapsV1;

/* DencCapsV2 structure */

/* Obsolete:
   The following definition for DencCapsV2 is obsolete
   as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DencCapsV2_cdi
{
    uint32_t  features;
    uint32_t  supportedOutputFormats;
    uint8_t   numInputs;
    uint8_t   numVBIEncoders;
    uint8_t   numDACs;
    uint8_t   numDACsConfigurations;
    uint8_t   numBlenderConnections;
} DencCapsV2;

/* DencCapsV3 structure */
typedef struct DencCapsV3_cdi
{
    uint32_t  features;
    uint32_t  supportedOutputFormats;
    uint8_t   numInputs;
    uint8_t   numDACs;
    uint8_t   numDACsConfigurations;
    uint8_t   numBlenderConnections;
    uint8_t   macrovisionVersion;
} DencCapsV3;

/* DencMacrovisionConfiguration structure */

/* Obsolete:
   The following definition for DencMacrovisionConfiguration is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DencMacrovisionConfiguration_cdi
{
    uint32_t  encoderIndex;
    uint8_t   aps;
} DencMacrovisionConfiguration;

/* DENC Input Feature definitions. */
#define DENC_INPUT_FEATURE_CONTRAST_CONTROL    (0x00000001U)
#define DENC_INPUT_FEATURE_AUTO_SCALING        (0x00000002U)

/* DencInputCaps structure */
typedef struct DencInputCaps_cdi
{
    uint8_t   inputIndex;
    uint32_t  features;
    uint8_t   videoFormats;
    uint32_t  cvbsStandards;
    uint32_t  videoTimings;
    uint32_t  colourSpaces;
} DencInputCaps;

/* DencInputConfiguration structure */
typedef struct DencInputConfiguration_cdi
{
    uint8_t   inputIndex;
    uint8_t   videoFormat;
    uint32_t  cvbsStandard;
    uint32_t  videoTiming;
    uint32_t  colourSpace;
    uint8_t   embeddedSynchro;
} DencInputConfiguration;

/* DencMacrovisionWaveformOverride structure */
typedef struct DencMacrovisionWaveformOverride_cdi
{
    MacrovisionWaveform  waveform;
    uint32_t             cvbsStandards;
} DencMacrovisionWaveformOverride;

/* DencInputContrastCaps structure */
typedef struct DencInputContrastCaps_cdi
{
    uint8_t  inputIndex;
    uint8_t  contrastMin;
    uint8_t  contrastMax;
} DencInputContrastCaps;

/* DencInputContrast structure */
typedef struct DencInputContrast_cdi
{
    uint8_t  inputIndex;
    uint8_t  contrast;
} DencInputContrast;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DENC_GET_BLENDER_CONNECTION_IDS,
             int *blenderConnectionIds);
*/
#define DENC_GET_BLENDER_CONNECTION_IDS         (int)CDI_IOR_I(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+0U))

/* int ioctl(int fd,
             int request == DENC_GET_CAPS,
             DencCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl DENC_GET_CAPS
   is obsolete as of CDI [version 2] Issue 6
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DENC_GET_CAPS                           (int)CDI_IOR_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+1U), DencCaps)

/* int ioctl(int fd,
             int request == DENC_GET_VBI_CAPS,
             DencVBICaps *arg);
*/

/* Obsolete:
   The following definition for ioctl DENC_GET_VBI_CAPS
   is obsolete as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DENC_GET_VBI_CAPS                       (int)CDI_IORW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+2U), DencVBICaps)

/* int ioctl(int fd,
             int request == DENC_ATTACH_BLENDER,
             DencAttachment *arg);
*/
#define DENC_ATTACH_BLENDER                     (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+3U), DencAttachment)

/* int ioctl(int fd,
             int request == DENC_GET_DACS_CONFIGURATION,
             DACsConfiguration *arg);
*/
#define DENC_GET_DACS_CONFIGURATION             (int)CDI_IORW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+4U), DACsConfiguration)

/* int ioctl(int fd,
             int request == DENC_SET_DACS_CONFIGURATION,
             uint8_t *configurationIndex);
*/
#define DENC_SET_DACS_CONFIGURATION             (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+5U), uint8_t)

/* int ioctl(int fd,
             int request == DENC_SET_STANDARD,
             DencStandardParams *arg);
*/

/* Obsolete:
   The following definition for ioctl DENC_SET_STANDARD
   is obsolete as of CDI [version 2] Issue 6
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DENC_SET_STANDARD                       (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+6U), DencStandardParams)

/* int ioctl(int fd,
             int request == DENC_SET_TELETEXT_STANDARD,
             uint32_t *teletextStandard);
*/

/* Obsolete:
   The following definition for ioctl DENC_SET_TELETEXT_STANDARD
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DENC_SET_TELETEXT_STANDARD              (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+7U), uint32_t)

/* int ioctl(int fd,
             int request == DENC_VBI_CONTROL,
             DencVBIControl *arg);
*/

/* Obsolete:
   The following definition for ioctl DENC_VBI_CONTROL
   is obsolete as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DENC_VBI_CONTROL                        (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+8U), DencVBIControl)

/* int ioctl(int fd,
             int request == DENC_VBI_INSERT_DATA,
             DencVBIData *arg);
*/

/* Obsolete:
   The following definition for ioctl DENC_VBI_INSERT_DATA
   is obsolete as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DENC_VBI_INSERT_DATA                    (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+9U), DencVBIData)

/* int ioctl(int fd,
             int request == DENC_SET_MACROVISION,
             DencMacrovisionWaveform *arg);
*/

/* Obsolete:
   The following definition for ioctl DENC_SET_MACROVISION
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DENC_SET_MACROVISION                    (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+10U), DencMacrovisionWaveform)

/* int ioctl(int fd,
             int request == DENC_SELF_TEST_CONTROL,
             int control);
*/
#define DENC_SELF_TEST_CONTROL                  (int)CDI_IOW_I(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+11U))

/* int ioctl(int fd,
             int request == DENC_GET_OUTPUT_LEVEL_CAPS,
             DencOutputLevelCaps *arg);
*/
#define DENC_GET_OUTPUT_LEVEL_CAPS              (int)CDI_IORW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+12U), DencOutputLevelCaps)

/* int ioctl(int fd,
             int request == DENC_SET_OUTPUT_LEVEL,
             DencOutputLevel *arg);
*/
#define DENC_SET_OUTPUT_LEVEL                   (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+13U), DencOutputLevel)

/* int ioctl(int fd,
             int request == DENC_GET_VBI_ENCODER_CAPS,
             DencVBIEncoderCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl DENC_GET_VBI_ENCODER_CAPS
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DENC_GET_VBI_ENCODER_CAPS               (int)CDI_IORW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+14U), DencVBIEncoderCaps)

/* int ioctl(int fd,
             int request == DENC_VBI_CONTROL_EX,
             DencVBIControlEx *arg);
*/

/* Obsolete:
   The following definition for ioctl DENC_VBI_CONTROL_EX
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DENC_VBI_CONTROL_EX                     (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+15U), DencVBIControlEx)

/* int ioctl(int fd,
             int request == DENC_VBI_INSERT_DATA_EX,
             DencVBIDataEx *arg);
*/

/* Obsolete:
   The following definition for ioctl DENC_VBI_INSERT_DATA_EX
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DENC_VBI_INSERT_DATA_EX                 (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+16U), DencVBIDataEx)

/* int ioctl(int fd,
             int request == DENC_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define DENC_GET_CAPS_EX_VERSIONS               (int)CDI_IOR_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+17U), uint32_t)

/* int ioctl(int fd,
             int request == DENC_GET_CAPS_EX,
             DencCapsEx *arg);
*/
#define DENC_GET_CAPS_EX                        (int)CDI_IORW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+18U), DencCapsEx)

/* int ioctl(int fd,
             int request == DENC_CONFIGURE_MACROVISION,
             DencMacrovisionConfiguration *arg);
*/

/* Obsolete:
   The following definition for ioctl DENC_CONFIGURE_MACROVISION
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DENC_CONFIGURE_MACROVISION              (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+19U), DencMacrovisionConfiguration)

/* int ioctl(int fd,
             int request == DENC_GET_INPUT_CAPS,
             DencInputCaps *arg );
*/
#define DENC_GET_INPUT_CAPS                     (int)CDI_IORW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+20U), DencInputCaps)

/* int ioctl(int fd,
             int request == DENC_CONFIGURE_INPUT,
             DencInputConfiguration *arg);
*/
#define DENC_CONFIGURE_INPUT                    (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+21U), DencInputConfiguration)

/* int ioctl(int fd,
             int request == DENC_MACROVISION_OVERRIDE,
             DencMacrovisionWaveformOverride *arg);
*/
#define DENC_MACROVISION_OVERRIDE               (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+22U), DencMacrovisionWaveformOverride)

/* int ioctl(int fd,
             int request == DENC_MACROVISION_CONTROL,
             int arg);
*/
#define DENC_MACROVISION_CONTROL                (int)CDI_IOW_I(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+23U))

/* int ioctl(int fd,
             int request == DENC_INPUT_GET_CONTRAST_CAPS,
             DencInputContrastCaps *arg);
*/
#define DENC_INPUT_GET_CONTRAST_CAPS            (int)CDI_IORW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+24U), DencInputContrastCaps)

/* int ioctl(int fd,
             int request == DENC_INPUT_SET_CONTRAST,
             DencInputContrast *arg);
*/
#define DENC_INPUT_SET_CONTRAST                 (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_DENC_BASE+25U), DencInputContrast)

#endif
/* End of File. */
