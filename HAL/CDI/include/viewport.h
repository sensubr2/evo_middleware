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
CDI header file for the viewport device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_VIEWPORT_H__
#define __NDS_CDI_VIEWPORT_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>
#include <graphics.h>

/* Definitions and types. */
/* Viewport CapVersion definitions. */
#define VIEWPORT_CAP_V0    (0x00000001U)
#define VIEWPORT_CAP_V1    (0x00000002U)
#define VIEWPORT_CAP_V2    (0x00000004U)
#define VIEWPORT_CAP_V3    (0x00000008U)
#define VIEWPORT_CAP_V4    (0x00000010U)
#define VIEWPORT_CAP_V5    (0x00000020U)

/* Window Coordinate System Definitions definitions. */
#define VIEWPORT_WINDOW_COORDINATE_TYPE_SCALAR    (0x01U)
#define VIEWPORT_WINDOW_COORDINATE_TYPE_PIXEL     (0x02U)

/* ViewportWindow structure */
typedef struct ViewportWindow_cdi
{
    uint32_t   type;
    Position   position;
    Dimension  dimension;
} ViewportWindow;

/* HDR System Type definitions. */
#define VIEWPORT_HDR_TYPE_HLG    (0x00000001U)

/* Viewport Feature definitions. */
#define VIEWPORT_FEATURE_VIDEO                     (0x00000001U)
#define VIEWPORT_FEATURE_IFRAME                    (0x00000002U)
#define VIEWPORT_FEATURE_GFX                       (0x00000004U)
#define VIEWPORT_FEATURE_EGL                       (0x00000008U)
#define VIEWPORT_FEATURE_GLOBAL_ALPHA              (0x00000100U)
#define VIEWPORT_FEATURE_COLOUR_KEYING             (0x00000200U)
#define VIEWPORT_FEATURE_ANTI_FLICKER_FILTERING    (0x00000400U)
#define VIEWPORT_FEATURE_PAN_SCAN                  (0x00000800U)
#define VIEWPORT_FEATURE_DEGRADED_QUALITY          (0x00001000U)
#define VIEWPORT_FEATURE_VSYNC_CONTROL             (0x00002000U)
#define VIEWPORT_FEATURE_XEGLCROSSPROCESSID        (0x00004000U)
#define VIEWPORT_FEATURE_DETACH                    (0x00008000U)
#define VIEWPORT_FEATURE_GET_WINDOW_ALIGNMENT      (0x00010000U)
#define VIEWPORT_FEATURE_HUE                       (0x00020000U)
#define VIEWPORT_FEATURE_SATURATION                (0x00040000U)
#define VIEWPORT_FEATURE_BRIGHTNESS                (0x00080000U)
#define VIEWPORT_FEATURE_GFX_HDR_CLIENT_ADJUST     (0x00100000U)
/* Obsolete:
	The following definitions for VIEWPORT_FEATURE_* are obsolete
	as of CDI [version 2] Issue 7.
	The definitions may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define VIEWPORT_FEATURE_INPUT                     (0x00000010U)
#define VIEWPORT_FEATURE_OUTPUT                    (0x00000020U)
#define VIEWPORT_FEATURE_SCALING                   (0x00000040U)

/* ViewportCapsEx structure */
typedef struct ViewportCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} ViewportCapsEx;

/* ViewportCapsV0 structure */

/* Obsolete:
   The following definition for ViewportCapsV0 is obsolete
   as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct ViewportCapsV0_cdi
{
    uint32_t     functionalityMask;
    ScalingCaps  scalingCaps;
    uint8_t      globalAlphaMax;
    uint8_t      numSurfaceConnections;
} ViewportCapsV0;

/* ViewportCapsV1 structure */

/* Obsolete:
   The following definition for ViewportCapsV1 is obsolete
   as of CDI [version 2] Issue 17
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct ViewportCapsV1_cdi
{
    uint32_t  functionalityMask;
    uint32_t  pixelFormats;
    uint8_t   globalAlphaMax;
    uint8_t   numSurfaceConnections;
} ViewportCapsV1;

/* ViewportCapsV2 structure */

/* Obsolete:
   The following definition for ViewportCapsV2 is obsolete
   as of CDI [version 2] Issue 23
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct ViewportCapsV2_cdi
{
    uint32_t   functionalityMask;
    uint32_t   pixelFormats;
    uint8_t    globalAlphaMax;
    uint8_t    numSurfaceConnections;
    Dimension  inputWindowResolutionMax;
    Dimension  inputWindowResolutionMin;
    Dimension  outputWindowResolutionMax;
} ViewportCapsV2;

/* ViewportCapsV3 structure */

/* Obsolete:
   The following definition for ViewportCapsV3 is obsolete
   as of CDI [version 2] Issue 24
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct ViewportCapsV3_cdi
{
    uint32_t   functionalityMask;
    uint32_t   pixelFormats;
    uint8_t    globalAlphaMax;
    uint8_t    numSurfaceConnections;
    Dimension  inputWindowResolutionMax;
    Dimension  inputWindowResolutionMin;
    Dimension  outputWindowResolutionMax;
    int16_t    hueDefault;
    uint8_t    saturationDefault;
    uint8_t    brightnessDefault;
} ViewportCapsV3;

/* ViewportCapsV4 structure */

/* Obsolete:
   The following definition for ViewportCapsV4 is obsolete
   as of CDI [version 2] Issue 24, Amendment 1
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct ViewportCapsV4_cdi
{
    uint32_t   functionalityMask;
    uint32_t   pixelFormats;
    uint8_t    globalAlphaMax;
    uint8_t    numSurfaceConnections;
    Dimension  inputWindowResolutionMax;
    Dimension  inputWindowResolutionMin;
    Dimension  outputWindowResolutionMax;
    int16_t    hueDefault;
    uint8_t    saturationDefault;
    uint8_t    brightnessDefault;
    uint32_t   hdrTypesGFXClientAdjust;
} ViewportCapsV4;

/* ViewportCapsV5 structure */
typedef struct ViewportCapsV5_cdi
{
    uint32_t   functionalityMask;
    uint32_t   pixelFormats;
    uint8_t    globalAlphaMax;
    uint8_t    numSurfaceConnections;
    Dimension  inputWindowResolutionMax;
    Dimension  inputWindowResolutionMin;
    Dimension  outputWindowResolutionMax;
    Dimension  outputWindowResolutionMin;
    int16_t    hueDefault;
    uint8_t    saturationDefault;
    uint8_t    brightnessDefault;
    uint32_t   hdrTypesGFXClientAdjust;
} ViewportCapsV5;

/* Viewport Flip definitions. */
#define VIEWPORT_FLIP_NONE             (0x00U)
#define VIEWPORT_FLIP_ON_NEXT_VSYNC    (0x01U)
#define VIEWPORT_FLIP_WAIT             (0x80U)

/* ViewportAttach structure */
typedef struct ViewportAttach_cdi
{
    uint8_t  surfaceId;
    uint8_t  flipFlag;
} ViewportAttach;

/* ViewportWindows structure */

/* Obsolete:
   The following definition for ViewportWindows is obsolete
   as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct ViewportWindows_cdi
{
    ViewportWindow  input;
    ViewportWindow  output;
} ViewportWindows;

/* Viewport DisplayFormat definitions. */

/* Obsolete:
   The following definitions for Viewport DisplayFormat (VIEWPORT_DISPLAY_FORMAT_*)
   are obsolete as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIEWPORT_DISPLAY_FORMAT_NO_REFORMAT       (0U)
#define VIEWPORT_DISPLAY_FORMAT_PAN_AND_SCAN      (1U)
#define VIEWPORT_DISPLAY_FORMAT_LETTERBOX         (2U)
#define VIEWPORT_DISPLAY_FORMAT_CENTRE_CUT_OUT    (3U)

/* Viewport Window ID definitions. */
#define VIEWPORT_WINDOW_ID_INPUT     (0x01U)
#define VIEWPORT_WINDOW_ID_OUTPUT    (0x02U)

/* ViewportWindowsEx structure */
typedef struct ViewportWindowsEx_cdi
{
    uint32_t        id;
    ViewportWindow  input;
    ViewportWindow  output;
} ViewportWindowsEx;

/* ViewportScalingCaps structure */
typedef struct ViewportScalingCaps_cdi
{
    uint32_t  pixelFormat;
    uint32_t  horizontalDownScaleFactorMax;
    uint32_t  horizontalUpScaleFactorMax;
    uint32_t  verticalDownScaleFactorMax;
    uint32_t  verticalUpScaleFactorMax;
} ViewportScalingCaps;

/* ViewportAttachXEGLCrossProcessID structure */
typedef struct ViewportAttachXEGLCrossProcessID_cdi
{
    XEGLCrossProcessID  CPID;
    uint8_t             flipFlag;
} ViewportAttachXEGLCrossProcessID;

/* ViewportWindowAlignment structure */
typedef struct ViewportWindowAlignment_cdi
{
    uint32_t  pixelFormat;
    int32_t   inputHorizontal;
    int32_t   inputVertical;
    int32_t   outputHorizontal;
    int32_t   outputVertical;
} ViewportWindowAlignment;

/* ViewportGFXHDRClientAdjustCaps structure */
typedef struct ViewportGFXHDRClientAdjustCaps_cdi
{
    uint32_t  hdrTypeGFXClientAdjust;
    union
    {
        uint8_t  hlgGainDefault;
        uint8_t  reserved[64];
    } u;
} ViewportGFXHDRClientAdjustCaps;

/* ViewportGFXHDRClientAdjust structure */
typedef struct ViewportGFXHDRClientAdjust_cdi
{
    uint32_t  hdrTypeGFXClientAdjust;
    union
    {
        uint8_t  hlgGain;
        uint8_t  reserved[64];
    } u;
} ViewportGFXHDRClientAdjust;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == VIEWPORT_GET_SURFACE_CONNECTION_IDS,
             int *surfaceConnectionIds);
*/
#define VIEWPORT_GET_SURFACE_CONNECTION_IDS             (int)CDI_IOR_I(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+0U))

/* int ioctl(int fd,
             int request == VIEWPORT_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define VIEWPORT_GET_CAPS_EX_VERSIONS                   (int)CDI_IOR_T(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+1U), uint32_t)

/* int ioctl(int fd,
             int request == VIEWPORT_GET_CAPS_EX,
             ViewportCapsEx *arg);
*/
#define VIEWPORT_GET_CAPS_EX                            (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+2U), ViewportCapsEx)

/* int ioctl(int fd,
             int request == VIEWPORT_ATTACH_SURFACE,
             ViewportAttach *arg);
*/
#define VIEWPORT_ATTACH_SURFACE                         (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+3U), ViewportAttach)

/* int ioctl(int fd,
             int request == VIEWPORT_SET_WINDOWS,
             ViewportWindows *arg);
*/

/* Obsolete:
   The following definition for ioctl VIEWPORT_SET_WINDOWS
   is obsolete as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIEWPORT_SET_WINDOWS                            (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+4U), ViewportWindows)

/* int ioctl(int fd,
             int request == VIEWPORT_SET_DISPLAY_FORMAT,
             int displayFormat);
*/

/* Obsolete:
   The following definition for ioctl VIEWPORT_SET_DISPLAY_FORMAT
   is obsolete as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIEWPORT_SET_DISPLAY_FORMAT                     (int)CDI_IOW_I(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+5U))

/* int ioctl(int fd,
             int request == VIEWPORT_SET_GLOBAL_ALPHA,
             uint8_t *globalAlpha);
*/
#define VIEWPORT_SET_GLOBAL_ALPHA                       (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+6U), uint8_t)

/* int ioctl(int fd,
             int request == VIEWPORT_SET_COLOUR_KEY,
             uint32_t *colourKey);
*/
#define VIEWPORT_SET_COLOUR_KEY                         (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+7U), uint32_t)

/* int ioctl(int fd,
             int request == VIEWPORT_COLOUR_KEY_CONTROL,
             int control);
*/
#define VIEWPORT_COLOUR_KEY_CONTROL                     (int)CDI_IOW_I(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+8U))

/* int ioctl(int fd,
             int request == VIEWPORT_VIDEO_BLANKING_CONTROL,
             int blank);
*/

/* Obsolete:
   The following definition for ioctl VIEWPORT_VIDEO_BLANKING_CONTROL
   is obsolete as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VIEWPORT_VIDEO_BLANKING_CONTROL                 (int)CDI_IOW_I(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+9U))

/* int ioctl(int fd,
             int request == VIEWPORT_ANTI_FLICKER_FILTER_CONTROL,
             int control);
*/
#define VIEWPORT_ANTI_FLICKER_FILTER_CONTROL            (int)CDI_IOW_I(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+10U))

/* int ioctl(int fd,
             int request == VIEWPORT_SET_WINDOWS_EX,
             ViewportWindowsEx *arg);
*/
#define VIEWPORT_SET_WINDOWS_EX                         (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+11U), ViewportWindowsEx)

/* int ioctl(int fd,
             int request == VIEWPORT_PAN_SCAN_CONTROL,
             int control);
*/
#define VIEWPORT_PAN_SCAN_CONTROL                       (int)CDI_IOW_I(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+12U))

/* int ioctl(int fd,
             int request == VIEWPORT_GET_SCALING_CAPS,
             ViewportScalingCaps *caps);
*/
#define VIEWPORT_GET_SCALING_CAPS                       (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+13U), ViewportScalingCaps)

/* int ioctl(int fd,
             int request == VIEWPORT_VSYNC_CONTROL,
             int control);
*/
#define VIEWPORT_VSYNC_CONTROL                          (int)CDI_IOW_I(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+14U))

/* int ioctl(int fd,
             int request == VIEWPORT_ATTACH_XEGLCROSSPROCESSID,
             ViewportAttachXEGLCrossProcessID *details);
*/
#define VIEWPORT_ATTACH_XEGLCROSSPROCESSID              (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+15U), ViewportAttachXEGLCrossProcessID)

/* int ioctl(int fd,
             int request == VIEWPORT_GET_WINDOW_ALIGNMENT,
             ViewportWindowAlignment *arg);
*/
#define VIEWPORT_GET_WINDOW_ALIGNMENT                   (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+16U), ViewportWindowAlignment)

/* int ioctl(int fd,
             int request == VIEWPORT_DETACH);
*/
#define VIEWPORT_DETACH                                 (int)CDI_IO(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+17U))

/* int ioctl(int fd,
             int request == VIEWPORT_SET_HUE,
             int16_t *hue);
*/
#define VIEWPORT_SET_HUE                                (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+18U), int16_t)

/* int ioctl(int fd,
             int request == VIEWPORT_SET_SATURATION,
             uint8_t *saturation);
*/
#define VIEWPORT_SET_SATURATION                         (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+19U), uint8_t)

/* int ioctl(int fd,
             int request == VIEWPORT_SET_BRIGHTNESS,
             uint8_t *brightness);
*/
#define VIEWPORT_SET_BRIGHTNESS                         (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+20U), uint8_t)

/* int ioctl(int fd,
             int request == VIEWPORT_GET_GFX_HDR_CLIENT_ADJUST_CAPS,
             ViewportGFXHDRClientAdjustCaps *caps);
*/
#define VIEWPORT_GET_GFX_HDR_CLIENT_ADJUST_CAPS         (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+21U), ViewportGFXHDRClientAdjustCaps)

/* int ioctl(int fd,
             int request == VIEWPORT_GFX_HDR_CLIENT_ADJUST,
             ViewportGFXHDRClientAdjust *arg);
*/
#define VIEWPORT_GFX_HDR_CLIENT_ADJUST                  (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_VIEWPORT_BASE+22U), ViewportGFXHDRClientAdjust)

#endif
/* End of File. */
