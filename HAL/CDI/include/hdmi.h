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
CDI Issue 25 Amendment 2
*/

/*
CDI header file for the hdmi device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_HDMI_H__
#define __NDS_CDI_HDMI_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <digitaloutput.h>

/* Definitions and types. */
/* HDMI Event definitions. */
#define HDMI_EVENT_HOTPLUGGED                           (0x00000001U)
#define HDMI_EVENT_HOTUNPLUG                            (0x00000002U)
#define HDMI_EVENT_CEC_RECEIVED                         (0x00000010U)
#define HDMI_EVENT_CP_AUTHENTICATED                     (0x00100000U)
#define HDMI_EVENT_CP_AUTHENTICATION_FAILED             (0x00200000U)
#define HDMI_EVENT_CP_KSV_REVOKED                       (0x00400000U)
#define HDMI_EVENT_CP_KSV_INVALID                       (0x00800000U)
#define HDMI_EVENT_CP_LINK_INTEGRITY_FAILED             (0x01000000U)
#define HDMI_EVENT_CP_LINK_INTEGRITY_NO_ACK             (0x02000000U)
#define HDMI_EVENT_CP_REPEATER                          (0x04000000U)
#define HDMI_EVENT_CP_REAUTH_REQ                        (0x08000000U)
#define HDMI_EVENT_CP_MAX_DEVS_EXCEEDED                 (0x10000000U)
#define HDMI_EVENT_CP_MAX_CASCADE_EXCEEDED              (0x20000000U)
#define HDMI_EVENT_CP_HDCP2_LEGACY_DEVICE_DOWNSTREAM    (0x40000000U)
#define HDMI_EVENT_CP_HDCP1_DEVICE_DOWNSTREAM           (0x80000000U)

/*  definitions. */
#define HDMI_EVENT_CSM_READY            (0x00001000U)
#define HDMI_EVENT_CSM_READY_FAILURE    (0x00002000U)

/* HDMI Device settings changed definitions. */
#define HDMI_DEVICE_SETTINGS_NOT_CHANGED    (0x00000000U)
#define HDMI_DEVICE_SETTINGS_CHANGED        (0x00000001U)

/* HDMI Hotplug status definitions. */
#define HDMI_DEVICE_HOTPLUG_NOT_OCCURRED    (0x00000000U)
#define HDMI_DEVICE_HOTPLUG_OCCURRED        (0x00000001U)

/* Protection Status definitions. */
#define HDMI_STATUS_NOT_AUTHENTICATED                          (1U)
#define HDMI_STATUS_AUTHENTICATED                              (2U)
#define HDMI_STATUS_NOT_AUTHENTICATED_KSV_INVALID              (3U)
#define HDMI_STATUS_NOT_AUTHENTICATED_KSV_REVOKED              (4U)
#define HDMI_STATUS_NOT_AUTHENTICATED_LINK_INTEGRITY_FAILED    (5U)
#define HDMI_STATUS_NOT_AUTHENTICATED_LINK_INTEGRITY_NO_ACK    (6U)
#define HDMI_STATUS_AUTHENTICATION_DISABLED                    (7U)
#define HDMI_STATUS_REAUTH_REQ                                 (8U)

/* Capabilities Versions definitions. */
#define HDMI_CAP_V0    (0x00000001U)
#define HDMI_CAP_V1    (0x00000002U)
#define HDMI_CAP_V2    (0x00000004U)

/* HDMICECMessage structure */
typedef struct HDMICECMessage_cdi
{
    uint8_t  header;
    uint8_t  messageLength;
    uint8_t  message[16];
} HDMICECMessage;

/* HDMICECRead structure */
typedef struct HDMICECRead_cdi
{
    HDMICECMessage  *messages;
    uint8_t         numMessages;
    uint8_t         numMessagesReturned;
} HDMICECRead;

/* EEDID Block Size definitions. */
#define HDMI_EEDID_BLOCK_SIZE    (128U)

/* HDMIGetEEDIDBlock structure */
typedef struct HDMIGetEEDIDBlock_cdi
{
    uint32_t  blockNumber;
    uint8_t   eedid[HDMI_EEDID_BLOCK_SIZE];
    uint32_t  timeOut;
} HDMIGetEEDIDBlock;

/*  definitions. */
#define HDMI_PIXEL_FORMAT_RGB         (0x00U)
#define HDMI_PIXEL_FORMAT_YCbCr422    (0x20U)
#define HDMI_PIXEL_FORMAT_YCbCr444    (0x40U)
#define HDMI_PIXEL_FORMAT_YCbCr420    (0x80U)

/*  definitions. */
#define HDMI_COLOUR_DEPTH_8     (0x01U)
#define HDMI_COLOUR_DEPTH_10    (0x02U)
#define HDMI_COLOUR_DEPTH_12    (0x04U)
#define HDMI_COLOUR_DEPTH_16    (0x08U)

/* Diagnostic Definitions definitions. */
#define HDMI_DIAGNOSTICS_DETAILS_HDCP    (0x00000001U)

/* HDMICapsEx structure */
typedef struct HDMICapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} HDMICapsEx;

/* HDMI Specification Versions definitions. */
#define HDMI_SPEC_HDMI_1_0     (0x01U)
#define HDMI_SPEC_HDMI_1_1     (0x02U)
#define HDMI_SPEC_HDMI_1_2     (0x03U)
#define HDMI_SPEC_HDMI_1_2a    (0x04U)
#define HDMI_SPEC_HDMI_1_3     (0x05U)
#define HDMI_SPEC_HDMI_1_3a    (0x06U)
#define HDMI_SPEC_HDMI_1_4     (0x07U)
#define HDMI_SPEC_HDMI_1_4a    (0x08U)
#define HDMI_SPEC_HDMI_1_4b    (0x09U)
#define HDMI_SPEC_HDMI_2_0     (0x0AU)
#define HDMI_SPEC_HDMI_2_0a    (0x0BU)

/* HDCP Specification Versions definitions. */
#define HDMI_SPEC_HDCP_1_0    (0x01U)
#define HDMI_SPEC_HDCP_1_1    (0x02U)
#define HDMI_SPEC_HDCP_1_2    (0x03U)
#define HDMI_SPEC_HDCP_1_3    (0x04U)
#define HDMI_SPEC_HDCP_1_4    (0x05U)
#define HDMI_SPEC_HDCP_2_2    (0x06U)

/* HDMI Features definitions. */
#define HDMI_FEATURE_EXTENDED_COLORIMETRY               (0x00000002U)
#define HDMI_FEATURE_VIDEO_BLANKING                     (0x00000004U)
#define HDMI_FEATURE_PIXEL_FORMAT_RGB                   (0x00000010U)
#define HDMI_FEATURE_PIXEL_FORMAT_YCbCr422              (0x00000020U)
#define HDMI_FEATURE_PIXEL_FORMAT_YCbCr444              (0x00000040U)
#define HDMI_FEATURE_PIXEL_FORMAT_YCbCr420              (0x00000080U)
#define HDMI_FEATURE_INFOFRAME_VSI                      (0x00000200U)
#define HDMI_FEATURE_INFOFRAME_SPD                      (0x00000400U)
#define HDMI_FEATURE_EXTENDED_CEC                       (0x00000800U)
#define HDMI_FEATURE_3D_METADATA                        (0x00010000U)
#define HDMI_FEATURE_EXTENDED_COLORIMETRY_BT2020CYCC    (0x00020000U)
#define HDMI_FEATURE_EXTENDED_COLORIMETRY_BT2020YCC     (0x00040000U)
#define HDMI_FEATURE_COLOUR_DEPTH                       (0x00080000U)
#define HDMI_FEATURE_DIAGNOSTICS                        (0x00100000U)
#define HDMI_FEATURE_HDR_SIGNALLING                     (0x00200000U)
#define HDMI_FEATURE_MONITOR_MODE_SUPPORT               (0x00400000U)
#define HDMI_FEATURE_HOTPLUG_OCCURRED_SUPPORT           (0x00800000U)
/* Obsolete:
	The following definition for HDMI_FEATURE_CEC is obsolete
	as of CDI [version 2] Issue 20
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define HDMI_FEATURE_CEC                                (0x00000001U)

/* HDMICapsV0 structure */

/* Obsolete:
   The following definition for HDMICapsV0 is obsolete
   as of CDI [version 2] Issue 15.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct HDMICapsV0_cdi
{
    uint32_t  features;
    uint8_t   numBlenderConnections;
    uint8_t   numSPDIFConnections;
    uint8_t   hdmiVersion;
    uint8_t   hdcpVersion;
} HDMICapsV0;

/* HDMICapsV1 structure */

/* Obsolete:
   The following definition for HDMICapsV1 is obsolete
   as of CDI [version 2] Issue 20
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct HDMICapsV1_cdi
{
    uint32_t  features;
    uint8_t   numBlenderConnections;
    uint8_t   numSPDIFConnections;
    uint8_t   hdmiVersion;
    uint8_t   hdcpVersion;
    uint8_t   numVideoCodes;
    uint8_t   numExtendedVideoCodes;
    uint8_t   num3DStructures;
    uint8_t   num3DExts;
} HDMICapsV1;

/* HDMICapsV2 structure */
typedef struct HDMICapsV2_cdi
{
    uint32_t  features;
    uint8_t   numBlenderConnections;
    uint8_t   numSPDIFConnections;
    uint8_t   hdmiVersion;
    uint8_t   hdcpVersion;
    uint8_t   numVideoCodes;
    uint8_t   numExtendedVideoCodes;
    uint8_t   num3DStructures;
    uint8_t   num3DExts;
    uint8_t   numCECAddressesMax;
} HDMICapsV2;

/* HDMIConnectionStatus structure */
typedef struct HDMIConnectionStatus_cdi
{
    uint8_t  attached;
    uint8_t  powered;
} HDMIConnectionStatus;

/* HDMI Protocol Definitions definitions. */
#define HDMI_PROTOCOL_DVI     (1U)
#define HDMI_PROTOCOL_HDMI    (2U)

/* HDMIAttachSource structure */
typedef struct HDMIAttachSource_cdi
{
    uint8_t  blenderId;
    uint8_t  spdifFormatterId;
} HDMIAttachSource;

/* HDMIAttachmentIds structure */
typedef struct HDMIAttachmentIds_cdi
{
    uint8_t  *blenderIds;
    uint8_t  *spdifFormatterIds;
} HDMIAttachmentIds;

/* Source Aspect Ratio Definitions definitions. */
#define HDMI_SOURCE_ASPECT_RATIO_NO_DATA    (0x00U)
#define HDMI_SOURCE_ASPECT_RATIO_4_3        (0x10U)
#define HDMI_SOURCE_ASPECT_RATIO_16_9       (0x20U)

/* Active Format Descriptor Definitions definitions. */
#define HDMI_AFD_SAME_AS_PICTURE    (0x08U)
#define HDMI_AFD_4_3_CENTER         (0x09U)
#define HDMI_AFD_16_9_CENTER        (0x0AU)
#define HDMI_AFD_14_9_CENTER        (0x0BU)

/* AFDInfo Valid Definitions definitions. */
#define HDMI_AFDINFO_INVALID    (0x00U)
#define HDMI_AFDINFO_VALID      (0x10U)

/* BarInfo Valid Definitions definitions. */
#define HDMI_BARINFO_INVALID             (0x00U)
#define HDMI_BARINFO_VERTICAL_VALID      (0x04U)
#define HDMI_BARINFO_HORIZONTAL_VALID    (0x08U)
#define HDMI_BARINFO_BOTH_VALID          (0x0CU)

/* ScanInfo Valid Definitions definitions. */
#define HDMI_SCANINFO_NO_DATA         (0x00U)
#define HDMI_SCANINFO_OVERSCANNED     (0x01U)
#define HDMI_SCANINFO_UNDERSCANNED    (0x02U)

/* Scaling Definitions definitions. */
#define HDMI_SCALING_NO_SCALING             (0x00U)
#define HDMI_SCALING_HORIZONTAL             (0x01U)
#define HDMI_SCALING_VERTICAL               (0x02U)
#define HDMI_SCALING_HORIZONTAL_VERTICAL    (0x03U)

/* HDMIAspectRatio structure */
typedef struct HDMIAspectRatio_cdi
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
} HDMIAspectRatio;

/* Colorimetry Definitions definitions. */
#define HDMI_COLORIMETRY_NONE          (0x00U)
#define HDMI_COLORIMETRY_SMPTE_170M    (0x40U)
#define HDMI_COLORIMETRY_ITU_709       (0x80U)
#define HDMI_COLORIMETRY_EXTENDED      (0xC0U)

/* Extended Colorimetry Definitions definitions. */
#define HDMI_EXTENDED_COLORIMETRY_XVCC601       (0x00U)
#define HDMI_EXTENDED_COLORIMETRY_XVCC709       (0x10U)
#define HDMI_EXTENDED_COLORIMETRY_BT2020CYCC    (0x50U)
#define HDMI_EXTENDED_COLORIMETRY_BT2020YCC     (0x60U)

/* HDMIColorimetry structure */
typedef struct HDMIColorimetry_cdi
{
    uint8_t  colorimetry;
    uint8_t  extendedColorimetry;
} HDMIColorimetry;

/* HDMIHDCPBCaps structure */
typedef struct HDMIHDCPBCaps_cdi
{
    uint8_t   bcaps;
    uint32_t  timeOut;
} HDMIHDCPBCaps;

/* HDMIHDCPBStatus structure */
typedef struct HDMIHDCPBStatus_cdi
{
    uint16_t  bstatus;
    uint32_t  timeOut;
} HDMIHDCPBStatus;

/* HDMIHDCPConfiguration structure */
typedef struct HDMIHDCPConfiguration_cdi
{
    uint32_t  encryptionStartTime;
    uint8_t   checkPjIntegrity;
} HDMIHDCPConfiguration;

/* 3D Structure Definitions definitions. */
#define HDMI_3D_STRUCTURE_FRAME_PACKING            (0x00U)
#define HDMI_3D_STRUCTURE_FIELD_ALTERNATIVE        (0x10U)
#define HDMI_3D_STRUCTURE_LINE_ALTERNATIVE         (0x20U)
#define HDMI_3D_STRUCTURE_SIDE_BY_SIDE_FULL        (0x30U)
#define HDMI_3D_STRUCTURE_L_DEPTH                  (0x40U)
#define HDMI_3D_STRUCTURE_L_DEPTH_GFX_GFX_DEPTH    (0x50U)
#define HDMI_3D_STRUCTURE_TOP_AND_BOTTOM           (0x60U)
#define HDMI_3D_STRUCTURE_SIDE_BY_SIDE_HALF        (0x80U)

/* 3D Ext Definitions definitions. */
#define HDMI_3D_EXT_HORIZ_SUB_SAMPLE_00       (0x00U)
#define HDMI_3D_EXT_HORIZ_SUB_SAMPLE_01       (0x10U)
#define HDMI_3D_EXT_HORIZ_SUB_SAMPLE_10       (0x20U)
#define HDMI_3D_EXT_HORIZ_SUB_SAMPLE_11       (0x30U)
#define HDMI_3D_EXT_QUINCUNX_ODD_L_ODD_R      (0x40U)
#define HDMI_3D_EXT_QUINCUNX_ODD_L_EVEN_R     (0x50U)
#define HDMI_3D_EXT_QUINCUNX_EVEN_L_ODD_R     (0x60U)
#define HDMI_3D_EXT_QUINCUNX_EVEN_L_EVEN_R    (0x70U)

/* HDMIVideoCapabilities structure */
typedef struct HDMIVideoCapabilities_cdi
{
    uint8_t  numVideoCodes;
    uint8_t  *videoCodes;
    uint8_t  numExtendedVideoCodes;
    uint8_t  *extendedVideoCodes;
    uint8_t  num3DStructures;
    uint8_t  *a3DStructures;
    uint8_t  num3DExts;
    uint8_t  *a3DExts;
} HDMIVideoCapabilities;

/* HDMIVSIInfoframe structure */
typedef struct HDMIVSIInfoframe_cdi
{
    uint8_t  payloadLength;
    uint8_t  *payload;
} HDMIVSIInfoframe;

/* Source Device Types definitions. */
#define HDMI_SPD_DEVICE_TYPE_UNKNOWN               (0x00U)
#define HDMI_SPD_DEVICE_TYPE_DIGITAL_STB           (0x01U)
#define HDMI_SPD_DEVICE_TYPE_DVD_PLAYER            (0x02U)
#define HDMI_SPD_DEVICE_TYPE_D_VHS                 (0x03U)
#define HDMI_SPD_DEVICE_TYPE_HDD_VIDEO_RECORDER    (0x04U)
#define HDMI_SPD_DEVICE_TYPE_DVC                   (0x05U)
#define HDMI_SPD_DEVICE_TYPE_DSC                   (0x06U)
#define HDMI_SPD_DEVICE_TYPE_VIDEO_CD              (0x07U)
#define HDMI_SPD_DEVICE_TYPE_GAME                  (0x08U)
#define HDMI_SPD_DEVICE_TYPE_PC_GENERAL            (0x09U)
#define HDMI_SPD_DEVICE_TYPE_BLU_RAY_DISC          (0x0AU)
#define HDMI_SPD_DEVICE_TYPE_SUPER_AUDIO_CD        (0x0BU)

/* HDMISPDInfoframe structure */
typedef struct HDMISPDInfoframe_cdi
{
    uint8_t  vendorName[8];
    uint8_t  productDescription[16];
    uint8_t  sourceDeviceType;
} HDMISPDInfoframe;

/* HDMICECLogicalAddresses structure */
typedef struct HDMICECLogicalAddresses_cdi
{
    uint8_t  numLogicalAddresses;
    uint8_t  *logicalAddresses;
} HDMICECLogicalAddresses;

/* HDMIColourDepthCapabilities structure */
typedef struct HDMIColourDepthCapabilities_cdi
{
    uint8_t  pixelFormat;
    uint8_t  videoCode;
    uint8_t  bitsPerComponent;
} HDMIColourDepthCapabilities;

/* HDMIPixelFormatAndColourDepth structure */
typedef struct HDMIPixelFormatAndColourDepth_cdi
{
    uint8_t  pixelFormat;
    uint8_t  bitsPerComponent;
} HDMIPixelFormatAndColourDepth;

/*  definitions. */
#define HDMI_HDCP_PROTOCOL_HDCP_1_X    (0x01U)
#define HDMI_HDCP_PROTOCOL_HDCP_2_2    (0x02U)

/* HDMIHDCP2Version structure */
typedef struct HDMIHDCP2Version_cdi
{
    uint8_t   version;
    uint32_t  timeOut;
} HDMIHDCP2Version;

/* HDMIDiagnosticsCaps structure */
typedef struct HDMIDiagnosticsCaps_cdi
{
    uint32_t  capabilities;
} HDMIDiagnosticsCaps;

/* HDCP Failure Diagnostics Definitions definitions. */
#define HDMI_DIAGNOSTIC_HDCP_1_X_BKSV_TIMEOUT                 (0x00000001U)
#define HDMI_DIAGNOSTIC_HDCP_1_X_BSKV_FAILED_TO_READ          (0x00000002U)
#define HDMI_DIAGNOSTIC_HDCP_1_X_LINK_INTEGRITY_FAILURE_R0    (0x00000004U)
#define HDMI_DIAGNOSTIC_HDCP_1_X_LINK_INTEGRITY_FAILURE_RI    (0x00000008U)
#define HDMI_DIAGNOSTIC_HDCP_1_X_REPEATER_WATCHDOG_TIMEOUT    (0x00000010U)
#define HDMI_DIAGNOSTIC_HDCP_1_X_VERIFICATION_SRM_FAILURE     (0x00000020U)
#define HDMI_DIAGNOSTIC_HDCP_2_2_SIGNATURE                    (0x00010000U)
#define HDMI_DIAGNOSTIC_HDCP_2_2_SRM_INTEGRITY                (0x00020000U)
#define HDMI_DIAGNOSTIC_HDCP_2_2_REVOKED                      (0x00040000U)
#define HDMI_DIAGNOSTIC_HDCP_2_2_MISMATCH_H                   (0x00080000U)
#define HDMI_DIAGNOSTIC_HDCP_2_2_TIMEOUT_AKE                  (0x00100000U)
#define HDMI_DIAGNOSTIC_HDCP_2_2_LOCALITY                     (0x00200000U)
#define HDMI_DIAGNOSTIC_HDCP_2_2_REAUTH_REQ                   (0x00400000U)
#define HDMI_DIAGNOSTIC_HDCP_2_2_WATCHDOG                     (0x00800000U)
#define HDMI_DIAGNOSTIC_HDCP_2_2_V_MISMATCH                   (0x01000000U)
#define HDMI_DIAGNOSTIC_HDCP_2_2_REVOCATION_LIST              (0x02000000U)
#define HDMI_DIAGNOSTIC_HDCP_2_2_ROLL_OVER                    (0x04000000U)
#define HDMI_DIAGNOSTIC_HDCP_2_2_MAX_TOPOLOGY                 (0x08000000U)

/* HDMIDiagnostic structure */
typedef struct HDMIDiagnostic_cdi
{
    uint32_t  request;
    union
    {
        uint32_t  hdcpFailureDetails;
        uint8_t   reserved[64];
    } u;
} HDMIDiagnostic;

/* DRM InfoFrame Insertion Mechanism definitions. */
#define HDMI_HDR_SIGNALLING_NONE     (0x00000000U)
#define HDMI_HDR_SIGNALLING_HDR10    (0x00000001U)
#define HDMI_HDR_SIGNALLING_HLG      (0x00000002U)

/* HDMI Device mode definition. definitions. */
#define HDMI_DEVICE_MODE_MONITOR          (0x00000000U)
#define HDMI_DEVICE_MODE_ACTIVE           (0x00000001U)
#define HDMI_DEVICE_MODE_TRANSITIONING    (0x00000002U)

/* HDMIDetachSource structure */
typedef struct HDMIDetachSource_cdi
{
    uint8_t  blenderId;
    uint8_t  spdifFormatterId;
} HDMIDetachSource;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == HDMI_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define HDMI_SUBSCRIBE_EVENTS                          (int)CDI_IOW_I(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+0U))

/* int ioctl(int fd,
             int request == HDMI_GET_EVENTS,
             int *events);
*/
#define HDMI_GET_EVENTS                                (int)CDI_IOR_I(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+1U))

/* int ioctl(int fd,
             int request == HDMI_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define HDMI_GET_CAPS_EX_VERSIONS                      (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == HDMI_GET_CAPS_EX,
             HDMICapsEx *caps);
*/
#define HDMI_GET_CAPS_EX                               (int)CDI_IORW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+3U), HDMICapsEx)

/* int ioctl(int fd,
             int request == HDMI_GET_CONNECTION_STATUS,
             HDMIConnectionStatus *status);
*/
#define HDMI_GET_CONNECTION_STATUS                     (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+4U), HDMIConnectionStatus)

/* int ioctl(int fd,
             int request == HDMI_GET_EEDID_BLOCK,
             HDMIGetEEDIDBlock *eedid);
*/

/* Obsolete:
   The following definition for ioctl HDMI_GET_EEDID_BLOCK
   is obsolete as of CDI [version 2] Issue 20
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define HDMI_GET_EEDID_BLOCK                           (int)CDI_IORW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+5U), HDMIGetEEDIDBlock)

/* int ioctl(int fd,
             int request == HDMI_START,
             int protocol);
*/
#define HDMI_START                                     (int)CDI_IOW_I(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+6U))

/* int ioctl(int fd,
             int request == HDMI_STOP);
*/
#define HDMI_STOP                                      (int)CDI_IO(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+7U))

/* int ioctl(int fd,
             int request == HDMI_ATTACH_SOURCE,
             HDMIAttachSource *arg);
*/
#define HDMI_ATTACH_SOURCE                             (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+8U), HDMIAttachSource)

/* int ioctl(int fd,
             int request == HDMI_GET_CONNECTION_IDS,
             HDMIAttachmentIds *arg);
*/
#define HDMI_GET_CONNECTION_IDS                        (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+9U), HDMIAttachmentIds)

/* int ioctl(int fd,
             int request == HDMI_SET_VIDEO_CODE,
             uint8_t *videoCode);
*/
#define HDMI_SET_VIDEO_CODE                            (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+10U), uint8_t)

/* int ioctl(int fd,
             int request == HDMI_SET_PIXEL_FORMAT,
             uint8_t *pixelFormat);
*/

/* Obsolete:
   The following definition for ioctl HDMI_SET_PIXEL_FORMAT
   is obsolete as of CDI [version 2] Issue 22
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define HDMI_SET_PIXEL_FORMAT                          (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+11U), uint8_t)

/* int ioctl(int fd,
             int request == HDMI_SET_ASPECT_RATIO,
             HDMIAspectRatio *aspectRatio);
*/
#define HDMI_SET_ASPECT_RATIO                          (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+12U), HDMIAspectRatio)

/* int ioctl(int fd,
             int request == HDMI_SET_COLORIMETRY,
             HDMIColorimetry *colorimetryData);
*/
#define HDMI_SET_COLORIMETRY                           (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+13U), HDMIColorimetry)

/* int ioctl(int fd,
             int request == HDMI_SET_AVMUTE);
*/
#define HDMI_SET_AVMUTE                                (int)CDI_IO(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+14U))

/* int ioctl(int fd,
             int request == HDMI_CLEAR_AVMUTE);
*/
#define HDMI_CLEAR_AVMUTE                              (int)CDI_IO(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+15U))

/* int ioctl(int fd,
             int request == HDMI_HDCP_START_AUTHENTICATION);
*/
#define HDMI_HDCP_START_AUTHENTICATION                 (int)CDI_IO(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+16U))

/* int ioctl(int fd,
             int request == HDMI_HDCP_STOP_AUTHENTICATION);
*/
#define HDMI_HDCP_STOP_AUTHENTICATION                  (int)CDI_IO(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+17U))

/* int ioctl(int fd,
             int request == HDMI_HDCP_GET_BCAPS,
             HDMIHDCPBCaps *arg);
*/
#define HDMI_HDCP_GET_BCAPS                            (int)CDI_IORW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+18U), HDMIHDCPBCaps)

/* int ioctl(int fd,
             int request == HDMI_HDCP_GET_BSTATUS,
             HDMIHDCPBStatus *arg);
*/
#define HDMI_HDCP_GET_BSTATUS                          (int)CDI_IORW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+19U), HDMIHDCPBStatus)

/* int ioctl(int fd,
             int request == HDMI_HDCP_SEND_SRM_LIST,
             DigitalCPSrm *srm);
*/
#define HDMI_HDCP_SEND_SRM_LIST                        (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+20U), DigitalCPSrm)

/* int ioctl(int fd,
             int request == HDMI_HDCP_ENCRYPTION_CONTROL,
             int control);
*/
#define HDMI_HDCP_ENCRYPTION_CONTROL                   (int)CDI_IOW_I(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+21U))

/* int ioctl(int fd,
             int request == HDMI_HDCP_GET_STATUS,
             uint8_t *status);
*/
#define HDMI_HDCP_GET_STATUS                           (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+22U), uint8_t)

/* int ioctl(int fd,
             int request == HDMI_HDCP_CONFIGURE,
             HDMIHDCPConfiguration *arg);
*/
#define HDMI_HDCP_CONFIGURE                            (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+23U), HDMIHDCPConfiguration)

/* int ioctl(int fd,
             int request == HDMI_CEC_READ,
             HDMICECRead *readMsgs);
*/

/* Obsolete:
   The following definition for ioctl HDMI_CEC_READ
   is obsolete as of CDI [version 2] Issue 20
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define HDMI_CEC_READ                                  (int)CDI_IORW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+24U), HDMICECRead)

/* int ioctl(int fd,
             int request == HDMI_CEC_WRITE,
             HDMICECMessage *msg);
*/

/* Obsolete:
   The following definition for ioctl HDMI_CEC_WRITE
   is obsolete as of CDI [version 2] Issue 20
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define HDMI_CEC_WRITE                                 (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+25U), HDMICECMessage)

/* int ioctl(int fd,
             int request == HDMI_VIDEO_BLANKING_CONTROL,
             int control);
*/
#define HDMI_VIDEO_BLANKING_CONTROL                    (int)CDI_IOW_I(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+26U))

/* int ioctl(int fd,
             int request == HDMI_GET_VIDEO_CAPS,
             HDMIVideoCapabilities *arg);
*/
#define HDMI_GET_VIDEO_CAPS                            (int)CDI_IORW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+27U), HDMIVideoCapabilities)

/* int ioctl(int fd,
             int request == HDMI_SET_VSI_INFOFRAME,
             HDMIVSIInfoframe *arg);
*/
#define HDMI_SET_VSI_INFOFRAME                         (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+28U), HDMIVSIInfoframe)

/* int ioctl(int fd,
             int request == HDMI_SET_SPD_INFOFRAME,
             HDMISPDInfoframe *arg);
*/
#define HDMI_SET_SPD_INFOFRAME                         (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+29U), HDMISPDInfoframe)

/* int ioctl(int fd,
             int request == HDMI_GET_EEDID_BLOCK_EX,
             HDMIGetEEDIDBlock *eedid);
*/
#define HDMI_GET_EEDID_BLOCK_EX                        (int)CDI_IORW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+30U), HDMIGetEEDIDBlock)

/* int ioctl(int fd,
             int request == HDMI_CEC_SET_LOGICAL_ADDRESSES,
             HDMICECLogicalAddresses *arg);
*/
#define HDMI_CEC_SET_LOGICAL_ADDRESSES                 (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+31U), HDMICECLogicalAddresses)

/* int ioctl(int fd,
             int request == HDMI_CEC_READ_EX,
             HDMICECRead *readMsgs);
*/
#define HDMI_CEC_READ_EX                               (int)CDI_IORW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+32U), HDMICECRead)

/* int ioctl(int fd,
             int request == HDMI_CEC_WRITE_EX,
             HDMICECMessage *msg);
*/
#define HDMI_CEC_WRITE_EX                              (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+33U), HDMICECMessage)

/* int ioctl(int fd,
             int request == HDMI_GET_COLOUR_DEPTH_CAPS,
             HDMIColourDepthCapabilities *arg);
*/
#define HDMI_GET_COLOUR_DEPTH_CAPS                     (int)CDI_IORW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+34U), HDMIColourDepthCapabilities)

/* int ioctl(int fd,
             int request == HDMI_SET_PIXEL_FORMAT_AND_COLOUR_DEPTH,
             HDMIPixelFormatAndColourDepth *details);
*/
#define HDMI_SET_PIXEL_FORMAT_AND_COLOUR_DEPTH         (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+35U), HDMIPixelFormatAndColourDepth)

/* int ioctl(int fd,
             int request == HDMI_HDCP_SET_PROTOCOL,
             uint8_t *protocol);
*/
#define HDMI_HDCP_SET_PROTOCOL                         (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+36U), uint8_t)

/* int ioctl(int fd,
             int request == HDMI_HDCP_GET_HDCP2VERSION,
             HDMIHDCP2Version *arg);
*/
#define HDMI_HDCP_GET_HDCP2VERSION                     (int)CDI_IORW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+37U), HDMIHDCP2Version)

/* int ioctl(int fd,
             int request == HDMI_HDCP_SET_CONTENT_STREAM_TYPE,
             uint8_t *type);
*/
#define HDMI_HDCP_SET_CONTENT_STREAM_TYPE              (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+38U), uint8_t)

/* int ioctl(int fd,
             int request == HDMI_GET_DIAGNOSTICS_CAPABILITIES,
             HDMIDiagnosticsCaps *caps);
*/
#define HDMI_GET_DIAGNOSTICS_CAPABILITIES              (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+39U), HDMIDiagnosticsCaps)

/* int ioctl(int fd,
             int request == HDMI_DIAGNOSTICS_CONTROL,
             uint32_t *diagnostics);
*/
#define HDMI_DIAGNOSTICS_CONTROL                       (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+40U), uint32_t)

/* int ioctl(int fd,
             int request == HDMI_GET_DIAGNOSTIC,
             HDMIDiagnostic *diagnostic);
*/
#define HDMI_GET_DIAGNOSTIC                            (int)CDI_IORW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+41U), HDMIDiagnostic)

/* int ioctl(int fd,
             int request == HDMI_CONFIGURE_HDR_SIGNALLING,
             uint32_t *hdrSupport);
*/
#define HDMI_CONFIGURE_HDR_SIGNALLING                  (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+42U), uint32_t)

/* int ioctl(int fd,
             int request == HDMI_SET_MODE,
             uint32_t deviceMode);
*/
#define HDMI_SET_MODE                                  (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+43U), uint32_t)

/* int ioctl(int fd,
             int request == HDMI_DETACH_SOURCE,
             HDMIDetachSource *arg);
*/
#define HDMI_DETACH_SOURCE                             (int)CDI_IOW_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+44U), HDMIDetachSource)

/* int ioctl(int fd,
             int request == HDMI_GET_SETTINGS_CHANGED,
             uint8_t *changed);
*/
#define HDMI_GET_SETTINGS_CHANGED                      (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+45U), uint8_t)

/* int ioctl(int fd,
             int request == HDMI_GET_HOTPLUG_OCCURRED,
             uint8_t *hotplugStatus);
*/
#define HDMI_GET_HOTPLUG_OCCURRED                      (int)CDI_IOR_T(CDI_DIGIOUTS_ID, (CDI_DEV_HDMI_BASE+46U), uint8_t)

#endif
/* End of File. */
