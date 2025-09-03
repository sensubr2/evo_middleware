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
CDI header file for the dvihdmi device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_DVIHDMI_H__
#define __NDS_CDI_DVIHDMI_H__

/* THIS DEVICE HAS BEEN OBSOLETED, as of CDI [version 2] Issue 7.

 All definitions within this file are obsolete.
*/

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <digitaloutput.h>

/* Definitions and types. */
/* EEDID Block Size definitions. */
#define DVIHDMI_EEDID_BLOCK_SIZE    (128U)

/* DVIHDMI Event definitions. */
#define DVIHDMI_EVENT_HOTPLUGGED                  (0x00000001U)
#define DVIHDMI_EVENT_HOTUNPLUGGED                (0x00000002U)
#define DVIHDMI_EVENT_CP_AUTHENTICATED            (0x00100000U)
#define DVIHDMI_EVENT_CP_AUTHENTICATION_FAILED    (0x00200000U)
#define DVIHDMI_EVENT_CP_KSV_REVOKED              (0x00400000U)
#define DVIHDMI_EVENT_CP_KSV_INVALID              (0x00800000U)
#define DVIHDMI_EVENT_CP_NOT_SUPPORTED            (0x01000000U)
#define DVIHDMI_EVENT_CP_LINK_INTEGRITY_FAILED    (0x02000000U)

typedef DigitalCPSrm DVIHDMISrm;

/* DVIHDMI CapVersion definitions. */
#define DVIHDMI_CAP_V0    (0x00000001U)
#define DVIHDMI_CAP_V1    (0x00000002U)
#define DVIHDMI_CAP_V2    (0x00000004U)

/* DVIHDMI Status definitions. */
#define DVIHDMI_STATUS_CP_NOT_SUPPORTED                           (0U)
#define DVIHDMI_STATUS_NOT_AUTHENTICATED                          (1U)
#define DVIHDMI_STATUS_AUTHENTICATED                              (2U)
#define DVIHDMI_STATUS_NOT_AUTHENTICATED_KSV_INVALID              (3U)
#define DVIHDMI_STATUS_NOT_AUTHENTICATED_KSV_REVOKED              (4U)
#define DVIHDMI_STATUS_NOT_AUTHENTICATED_LINK_INTEGRITY_FAILED    (5U)

/* DVIHDMIAttachmentIds structure */
typedef struct DVIHDMIAttachmentIds_cdi
{
    uint8_t  *blenderIds;
    uint8_t  *audioDecoderIds;
    uint8_t  *audioMixerIds;
} DVIHDMIAttachmentIds;

/* DVIHDMIAttachments structure */
typedef struct DVIHDMIAttachments_cdi
{
    uint8_t  blenderId;
    uint8_t  audioDecoderId;
    uint8_t  audioMixerId;
} DVIHDMIAttachments;

/* DVIHDMI_CONNECTION_NONE definitions. */
#define DVIHDMI_CONNECTION_NONE    (0xFFU)

/* EEDIDBlock structure */
typedef struct EEDIDBlock_cdi
{
    uint32_t  blockNumber;
    uint8_t   eedid[DVIHDMI_EEDID_BLOCK_SIZE];
} EEDIDBlock;

/* DVIHDMIAudioConfiguration structure */

/* Obsolete:
   The following definition for DVIHDMIAudioConfiguration is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DVIHDMIAudioConfiguration_cdi
{
    uint8_t  audioMode;
    uint8_t  sourceDevice;
} DVIHDMIAudioConfiguration;

/* DVIHDMICapsEx structure */
typedef struct DVIHDMICapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} DVIHDMICapsEx;

/* DVIHDMICaps structure */

/* Obsolete:
   The following definition for DVIHDMICaps is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DVIHDMICaps_cdi
{
    uint32_t  standards;
    uint8_t   hdcp;
    uint8_t   numBlenderConnections;
    uint8_t   numAudioDecoderConnections;
    uint8_t   numAudioMixerConnections;
} DVIHDMICaps;

typedef DVIHDMICaps DVIHDMICapsV0;

/* DVIHDMI Feature definitions. */
#define DVIHDMI_FEATURE_HDCP_SUPPORT                 (0x00000001U)
#define DVIHDMI_FEATURE_CONNECTION_STATUS_SUPPORT    (0x00000004U)
/* Obsolete:
	The following definition for DVIHDMI_FEATURE_AVIFRAME_SUPPORT is obsolete
	as of CDI [version 2] Issue 6
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define DVIHDMI_FEATURE_AVIFRAME_SUPPORT             (0x00000002U)

/* DVIHDMICapsV1 structure */

/* Obsolete:
   The following definition for DVIHDMICapsV1 is obsolete
   as of CDI [version 2] Issue 6.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct DVIHDMICapsV1_cdi
{
    uint32_t  standards;
    uint32_t  features;
    uint8_t   numBlenderConnections;
    uint8_t   numSPDIFConnections;
} DVIHDMICapsV1;

/* HDMI Specification Versions definitions. */
#define DVIHDMI_SPEC_HDMI_1_0     (0x01U)
#define DVIHDMI_SPEC_HDMI_1_1     (0x02U)
#define DVIHDMI_SPEC_HDMI_1_2     (0x03U)
#define DVIHDMI_SPEC_HDMI_1_2a    (0x04U)
#define DVIHDMI_SPEC_HDMI_1_3     (0x05U)

/* HDCP Specification Versions definitions. */
#define DVIHDMI_SPEC_HDCP_1_0    (0x01U)
#define DVIHDMI_SPEC_HDCP_1_1    (0x02U)
#define DVIHDMI_SPEC_HDCP_1_2    (0x03U)
#define DVIHDMI_SPEC_HDCP_1_3    (0x04U)

/* DVIHDMICapsV2 structure */
typedef struct DVIHDMICapsV2_cdi
{
    uint32_t  features;
    uint8_t   numBlenderConnections;
    uint8_t   numSPDIFConnections;
    uint8_t   hdmiVersion;
    uint8_t   hdcpVersion;
} DVIHDMICapsV2;

/* DVIHDMIAttachmentIdsEx structure */
typedef struct DVIHDMIAttachmentIdsEx_cdi
{
    uint8_t  *blenderIds;
    uint8_t  *spdifFormatterIds;
} DVIHDMIAttachmentIdsEx;

/* DVIHDMIAttachmentsEx structure */
typedef struct DVIHDMIAttachmentsEx_cdi
{
    uint8_t  blenderId;
    uint8_t  spdifFormatterId;
} DVIHDMIAttachmentsEx;

/* Pixel Format definitions. */
#define DVIHDMI_PIXEL_FORMAT_RGB         (0x00U)
#define DVIHDMI_PIXEL_FORMAT_YCbCr422    (0x20U)
#define DVIHDMI_PIXEL_FORMAT_YCbCr444    (0x40U)

/* Source Aspect Ratio definitions. */
#define DVIHDMI_SOURCE_ASPECT_RATIO_NO_DATA    (0x00U)
#define DVIHDMI_SOURCE_ASPECT_RATIO_4_3        (0x10U)
#define DVIHDMI_SOURCE_ASPECT_RATIO_16_9       (0x20U)

/* Active Format Descriptor definitions. */
#define DVIHDMI_AFD_SAME_AS_PICTURE    (0x08U)
#define DVIHDMI_AFD_4_3_CENTER         (0x09U)
#define DVIHDMI_AFD_16_9_CENTER        (0x0AU)
#define DVIHDMI_AFD_14_9_CENTER        (0x0BU)

/* AFDInfo Valid definitions. */
#define DVIHDMI_AFDINFO_INVALID    (0x00U)
#define DVIHDMI_AFDINFO_VALID      (0x10U)

/* BarInfo Valid Definitions definitions. */
#define DVIHDMI_BARINFO_INVALID             (0x00U)
#define DVIHDMI_BARINFO_VERTICAL_VALID      (0x04U)
#define DVIHDMI_BARINFO_HORIZONTAL_VALID    (0x08U)
#define DVIHDMI_BARINFO_BOTH_VALID          (0x0CU)

/* ScanInfo Valid Definitions definitions. */
#define DVIHDMI_SCANINFO_NO_DATA         (0x00U)
#define DVIHDMI_SCANINFO_OVERSCANNED     (0x01U)
#define DVIHDMI_SCANINFO_UNDERSCANNED    (0x02U)

/* Scaling Definitions definitions. */
#define DVIHDMI_SCALING_NO_SCALING             (0x00U)
#define DVIHDMI_SCALING_HORIZONTAL             (0x01U)
#define DVIHDMI_SCALING_VERTICAL               (0x02U)
#define DVIHDMI_SCALING_HORIZONTAL_VERTICAL    (0x03U)

/* DVIHDMIAspectRatio structure */
typedef struct DVIHDMIAspectRatio_cdi
{
    uint8_t   pictureAspectRatio;
    uint8_t   activeFormatDescriptor;
    uint16_t  topBarEndsLine;
    uint16_t  bottomBarStartsLine;
    uint16_t  leftBarEndsPixel;
    uint16_t  rightBarStartsPixel;
    uint8_t   barinfoValidity;
    uint8_t   afdValidity;
    uint8_t   scanInfo;
    uint8_t   scalingInfo;
} DVIHDMIAspectRatio;

/* Colorimetry definitions. */
#define DVIHDMI_COLORIMETRY_NONE          (0x00U)
#define DVIHDMI_COLORIMETRY_SMPTE_170M    (0x40U)
#define DVIHDMI_COLORIMETRY_ITU_709       (0x80U)
#define DVIHDMI_COLORIMETRY_EXTENDED      (0xC0U)

/* Extended Colorimetry definitions. */
#define DVIHDMI_EXTENDED_COLORIMETRY_XVCC601    (0x00U)
#define DVIHDMI_EXTENDED_COLORIMETRY_XVCC709    (0x10U)

/* DVIHDMIColorimetry structure */
typedef struct DVIHDMIColorimetry_cdi
{
    uint8_t  colorimetry;
    uint8_t  extendedColorimetry;
} DVIHDMIColorimetry;

/* DVIHDMIConnectionStatus structure */
typedef struct DVIHDMIConnectionStatus_cdi
{
    uint8_t  attached;
    uint8_t  powered;
} DVIHDMIConnectionStatus;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DVIHDMI_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define DVIHDMI_SUBSCRIBE_EVENTS              (int)CDI_IOW_I(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+0U))

/* int ioctl(int fd,
             int request == DVIHDMI_GET_EVENTS,
             int *events);
*/
#define DVIHDMI_GET_EVENTS                    (int)CDI_IOR_I(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+1U))

/* int ioctl(int fd,
             int request == DVIHDMI_GET_CAPS,
             DVIHDMICaps *caps);
*/

/* Obsolete:
   The following definition for ioctl DVIHDMI_GET_CAPS
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DVIHDMI_GET_CAPS                      (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+2U), DVIHDMICaps)

/* int ioctl(int fd,
             int request == DVIHDMI_GET_CONNECTION_IDS,
             DVIHDMIAttachmentIds *arg);
*/

/* Obsolete:
   The following definition for ioctl DVIHDMI_GET_CONNECTION_IDS
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DVIHDMI_GET_CONNECTION_IDS            (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+3U), DVIHDMIAttachmentIds)

/* int ioctl(int fd,
             int request == DVIHDMI_ATTACH_SOURCE,
             DVIHDMIAttachments *arg);
*/

/* Obsolete:
   The following definition for ioctl DVIHDMI_ATTACH_SOURCE
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DVIHDMI_ATTACH_SOURCE                 (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+4U), DVIHDMIAttachments)

/* int ioctl(int fd,
             int request == DVIHDMI_IS_DISPLAY_ATTACHED,
             int *presence);
*/
#define DVIHDMI_IS_DISPLAY_ATTACHED           (int)CDI_IOR_I(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+5U))

/* int ioctl(int fd,
             int request == DVIHDMI_GET_EEDID_BLOCK,
             EEDIDBlock *eedid);
*/
#define DVIHDMI_GET_EEDID_BLOCK               (int)CDI_IORW_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+6U), EEDIDBlock)

/* int ioctl(int fd,
             int request == DVIHDMI_CONFIGURE,
             uint32_t *resolution);
*/

/* Obsolete:
   The following definition for ioctl DVIHDMI_CONFIGURE
   is obsolete as of CDI [version 2] Issue 6
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DVIHDMI_CONFIGURE                     (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+7U), uint32_t)

/* int ioctl(int fd,
             int request == DVIHDMI_SET_AUDIO_MODE,
             DVIHDMIAudioConfiguration *arg);
*/

/* Obsolete:
   The following definition for ioctl DVIHDMI_SET_AUDIO_MODE
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DVIHDMI_SET_AUDIO_MODE                (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+8U), DVIHDMIAudioConfiguration)

/* int ioctl(int fd,
             int request == DVIHDMI_START_AV);
*/
#define DVIHDMI_START_AV                      (int)CDI_IO(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+9U))

/* int ioctl(int fd,
             int request == DVIHDMI_STOP_AV);
*/
#define DVIHDMI_STOP_AV                       (int)CDI_IO(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+10U))

/* int ioctl(int fd,
             int request == DVIHDMI_HDCP_CONTROL,
             int hdcp);
*/
#define DVIHDMI_HDCP_CONTROL                  (int)CDI_IOW_I(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+11U))

/* int ioctl(int fd,
             int request == DVIHDMI_SEND_SRM_LIST,
             DVIHDMISrm *srm);
*/
#define DVIHDMI_SEND_SRM_LIST                 (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+12U), DVIHDMISrm)

/* int ioctl(int fd,
             int request == DVIHDMI_GET_STATUS_HDCP,
             uint8_t *status);
*/
#define DVIHDMI_GET_STATUS_HDCP               (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+13U), uint8_t)

/* int ioctl(int fd,
             int request == DVIHDMI_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define DVIHDMI_GET_CAPS_EX_VERSIONS          (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+14U), uint32_t)

/* int ioctl(int fd,
             int request == DVIHDMI_GET_CAPS_EX,
             DVIHDMICapsEx *arg);
*/
#define DVIHDMI_GET_CAPS_EX                   (int)CDI_IORW_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+15U), DVIHDMICapsEx)

/* int ioctl(int fd,
             int request == DVIHDMI_GET_CONNECTION_IDS_EX,
             DVIHDMIAttachmentIdsEx *arg);
*/
#define DVIHDMI_GET_CONNECTION_IDS_EX         (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+16U), DVIHDMIAttachmentIdsEx)

/* int ioctl(int fd,
             int request == DVIHDMI_ATTACH_SOURCE_EX,
             DVIHDMIAttachmentsEx *arg);
*/
#define DVIHDMI_ATTACH_SOURCE_EX              (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+17U), DVIHDMIAttachmentsEx)

/* int ioctl(int fd,
             int request == DVIHDMI_SET_AVIINFOFRAME,
             uint8_t *aviInfoFrame);
*/

/* Obsolete:
   The following definition for ioctl DVIHDMI_SET_AVIINFOFRAME
   is obsolete as of CDI [version 2] Issue 6
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DVIHDMI_SET_AVIINFOFRAME              (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+18U), uint8_t)

/* int ioctl(int fd,
             int request == DVIHDMI_SET_VIDEO_CODE,
             uint8_t *videoCode);
*/
#define DVIHDMI_SET_VIDEO_CODE                (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+19U), uint8_t)

/* int ioctl(int fd,
             int request == DVIHDMI_SET_PIXEL_FORMAT,
             uint8_t *pixelFormat);
*/
#define DVIHDMI_SET_PIXEL_FORMAT              (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+20U), uint8_t)

/* int ioctl(int fd,
             int request == DVIHDMI_SET_ASPECT_RATIO,
             DVIHDMIAspectRatio *aspectRatio);
*/
#define DVIHDMI_SET_ASPECT_RATIO              (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+21U), DVIHDMIAspectRatio)

/* int ioctl(int fd,
             int request == DVIHDMI_SET_COLORIMETRY,
             DVIHDMIColorimetry *colorimetryData);
*/
#define DVIHDMI_SET_COLORIMETRY               (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+22U), DVIHDMIColorimetry)

/* int ioctl(int fd,
             int request == DVIHDMI_GET_CONNECTION_STATUS,
             DVIHDMIConnectionStatus *status);
*/
#define DVIHDMI_GET_CONNECTION_STATUS         (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_DVIHDMI_BASE+23U), DVIHDMIConnectionStatus)

#endif
/* End of File. */
