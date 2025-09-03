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
CDI header file for the surface device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_SURFACE_H__
#define __NDS_CDI_SURFACE_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>
#include <graphics.h>

/* Definitions and types. */
/* Window Coordinate Type definitions. */

/* Obsolete:
   The following definitions for Window Coordinate Type (SURFACE_WINDOW_COORDINATE_TYPE_*)
   are obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SURFACE_WINDOW_COORDINATE_TYPE_SCALAR    (0x01U)
#define SURFACE_WINDOW_COORDINATE_TYPE_PIXEL     (0x02U)

/* SurfaceWindow structure */

/* Obsolete:
   The following definition for SurfaceWindow is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct SurfaceWindow_cdi
{
    uint32_t   type;
    Position   position;
    Dimension  dimension;
} SurfaceWindow;

/* SurfaceWindows structure */

/* Obsolete:
   The following definition for SurfaceWindows is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct SurfaceWindows_cdi
{
    SurfaceWindow  input;
    SurfaceWindow  output;
} SurfaceWindows;

/* Capabilities Versions definitions. */
#define SURFACE_CAP_V0    (0x00000001U)
#define SURFACE_CAP_V1    (0x00000002U)
#define SURFACE_CAP_V2    (0x00000004U)

/* SurfaceConfiguration structure */
typedef struct SurfaceConfiguration_cdi
{
    uint32_t   pixelFormat;
    uint32_t   clutFormat;
    Dimension  dimension;
} SurfaceConfiguration;

/* SurfaceScanlineInformation structure */
typedef struct SurfaceScanlineInformation_cdi
{
    uint32_t  rowIndex;
    uint32_t  offsets[4];
    uint32_t  pitch[4];
    uint32_t  width;
} SurfaceScanlineInformation;

/* SurfaceCLUT structure */
typedef struct SurfaceCLUT_cdi
{
    uint32_t  firstIndex;
    uint32_t  lastIndex;
    const uint32_t  *clut;
} SurfaceCLUT;

/* SurfaceWindowAlignment structure */
typedef struct SurfaceWindowAlignment_cdi
{
    uint32_t  pixelFormat;
    int32_t   inputHorizontal;
    int32_t   inputVertical;
    int32_t   outputHorizontal;
    int32_t   outputVertical;
} SurfaceWindowAlignment;

/* Display Format definitions. */

/* Obsolete:
   The following definitions for Display Format (SURFACE_DISPLAY_FORMAT_*)
   are obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SURFACE_DISPLAY_FORMAT_NO_REFORMAT       (0U)
#define SURFACE_DISPLAY_FORMAT_PAN_AND_SCAN      (1U)
#define SURFACE_DISPLAY_FORMAT_LETTERBOX         (2U)
#define SURFACE_DISPLAY_FORMAT_CENTRE_CUT_OUT    (3U)

/* Surface Invalidation definitions. */

/* Obsolete:
   The following definitions for Surface Invalidation (SURFACE_INVALIDATE_*)
   are obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SURFACE_INVALIDATE_NOW                             (0x00000001U)
#define SURFACE_INVALIDATE_ON_NEXT_FRAME_DISPLAY_PERIOD    (0x00000002U)

/* SurfaceInvalidRect structure */

/* Obsolete:
   The following definition for SurfaceInvalidRect is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct SurfaceInvalidRect_cdi
{
    Position   position;
    Dimension  dimension;
    uint32_t   flag;
} SurfaceInvalidRect;

/* SurfaceCapsEx structure */
typedef struct SurfaceCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} SurfaceCapsEx;

/* Surface Capability Bits definitions. */

/* Obsolete:
   The following definitions for Surface Capability Bits (SURFACE_CAP_*)
   are obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SURFACE_CAP_VIDEO              (0x00000001U)
#define SURFACE_CAP_IFRAME             (0x00000002U)
#define SURFACE_CAP_INPUT_WINDOW       (0x00000004U)
#define SURFACE_CAP_OUTPUT_WINDOW      (0x00000008U)
#define SURFACE_CAP_BLENDER_ATTACH     (0x00000010U)
#define SURFACE_CAP_WINDOW_SCALING     (0x00000020U)
#define SURFACE_CAP_READ_ACCESS        (0x00000040U)
#define SURFACE_CAP_WRITE_ACCESS       (0x00000080U)
#define SURFACE_CAP_GLOBAL_ALPHA       (0x00000100U)
#define SURFACE_CAP_INVALIDATE_RECT    (0x00000200U)

/* SurfaceCaps structure */

/* Obsolete:
   The following definition for SurfaceCaps is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct SurfaceCaps_cdi
{
    uint32_t  pixelFormats;
    uint32_t  clutFormats;
    uint32_t  functionalityMask;
    uint8_t   globalAlphaMax;
} SurfaceCaps;

typedef SurfaceCaps SurfaceCapsV0;

/* SURFACE_FEATURE_ definitions. */
#define SURFACE_FEATURE_VIDEO                              (0x00000001U)
#define SURFACE_FEATURE_IFRAME                             (0x00000002U)
#define SURFACE_FEATURE_GFX                                (0x00000004U)
#define SURFACE_FEATURE_EGL                                (0x00000008U)
#define SURFACE_FEATURE_READ_ACCESS                        (0x00000010U)
#define SURFACE_FEATURE_WRITE_ACCESS                       (0x00000020U)
#define SURFACE_FEATURE_RESTRICTED_SOURCE_CONNECTIONS      (0x00000040U)
#define SURFACE_FEATURE_NO_GET_WINDOW_ALIGNMENT_SUPPORT    (0x00000080U)

/* SurfaceCapsV1 structure */

/* Obsolete:
   The following definition for SurfaceCapsV1 is obsolete
   as of CDI [version 2] Issue 17
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct SurfaceCapsV1_cdi
{
    uint32_t  pixelFormats;
    uint32_t  clutFormats;
    uint32_t  functionalityMask;
} SurfaceCapsV1;

/* SurfaceCapsV2 structure */
typedef struct SurfaceCapsV2_cdi
{
    uint32_t   pixelFormats;
    uint32_t   clutFormats;
    uint32_t   functionalityMask;
    Dimension  resolutionMin;
    Dimension  resolutionMax;
} SurfaceCapsV2;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == SURFACE_GET_CAPS,
             SurfaceCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl SURFACE_GET_CAPS
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SURFACE_GET_CAPS                           (int)CDI_IOR_T(CDI_GRAPHICS_ID, (CDI_DEV_SURFACE_BASE+0U), SurfaceCaps)

/* int ioctl(int fd,
             int request == SURFACE_ATTACH_DECODER,
             DeviceName *device);
*/
#define SURFACE_ATTACH_DECODER                     (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_SURFACE_BASE+1U), DeviceName)

/* int ioctl(int fd,
             int request == SURFACE_CONFIGURE,
             SurfaceConfiguration *arg);
*/
#define SURFACE_CONFIGURE                          (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_SURFACE_BASE+2U), SurfaceConfiguration)

/* int ioctl(int fd,
             int request == SURFACE_GET_SCANLINE_INFO,
             SurfaceScanlineInformation *arg);
*/
#define SURFACE_GET_SCANLINE_INFO                  (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_SURFACE_BASE+3U), SurfaceScanlineInformation)

/* int ioctl(int fd,
             int request == SURFACE_SET_CLUT,
             SurfaceCLUT *arg);
*/
#define SURFACE_SET_CLUT                           (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_SURFACE_BASE+4U), SurfaceCLUT)

/* int ioctl(int fd,
             int request == SURFACE_SET_GLOBAL_ALPHA,
             uint8_t *arg);
*/

/* Obsolete:
   The following definition for ioctl SURFACE_SET_GLOBAL_ALPHA
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SURFACE_SET_GLOBAL_ALPHA                   (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_SURFACE_BASE+5U), uint8_t)

/* int ioctl(int fd,
             int request == SURFACE_GET_WINDOW_ALIGNMENT,
             SurfaceWindowAlignment *arg);
*/

/* Obsolete:
   The following definition for ioctl SURFACE_GET_WINDOW_ALIGNMENT
   is obsolete as of CDI [version 2] Issue 21
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SURFACE_GET_WINDOW_ALIGNMENT               (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_SURFACE_BASE+6U), SurfaceWindowAlignment)

/* int ioctl(int fd,
             int request == SURFACE_GET_WINDOW_SCALING_CAPS,
             ScalingCaps *caps);
*/

/* Obsolete:
   The following definition for ioctl SURFACE_GET_WINDOW_SCALING_CAPS
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SURFACE_GET_WINDOW_SCALING_CAPS            (int)CDI_IOR_T(CDI_GRAPHICS_ID, (CDI_DEV_SURFACE_BASE+7U), ScalingCaps)

/* int ioctl(int fd,
             int request == SURFACE_SET_WINDOWS,
             SurfaceWindows *arg);
*/

/* Obsolete:
   The following definition for ioctl SURFACE_SET_WINDOWS
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SURFACE_SET_WINDOWS                        (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_SURFACE_BASE+8U), SurfaceWindows)

/* int ioctl(int fd,
             int request == SURFACE_VIDEO_BLANKING_CONTROL,
             int blank);
*/

/* Obsolete:
   The following definition for ioctl SURFACE_VIDEO_BLANKING_CONTROL
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SURFACE_VIDEO_BLANKING_CONTROL             (int)CDI_IOW_I(CDI_GRAPHICS_ID, (CDI_DEV_SURFACE_BASE+9U))

/* int ioctl(int fd,
             int request == SURFACE_SET_DISPLAY_FORMAT,
             int format);
*/

/* Obsolete:
   The following definition for ioctl SURFACE_SET_DISPLAY_FORMAT
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SURFACE_SET_DISPLAY_FORMAT                 (int)CDI_IOW_I(CDI_GRAPHICS_ID, (CDI_DEV_SURFACE_BASE+10U))

/* int ioctl(int fd,
             int request == SURFACE_INVALIDATE_RECT,
             SurfaceInvalidRect *arg);
*/

/* Obsolete:
   The following definition for ioctl SURFACE_INVALIDATE_RECT
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SURFACE_INVALIDATE_RECT                    (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_SURFACE_BASE+11U), SurfaceInvalidRect)

/* int ioctl(int fd,
             int request == SURFACE_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define SURFACE_GET_CAPS_EX_VERSIONS               (int)CDI_IOR_T(CDI_GRAPHICS_ID, (CDI_DEV_SURFACE_BASE+12U), uint32_t)

/* int ioctl(int fd,
             int request == SURFACE_GET_CAPS_EX,
             SurfaceCapsEx *arg);
*/
#define SURFACE_GET_CAPS_EX                        (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_SURFACE_BASE+13U), SurfaceCapsEx)

/* int ioctl(int fd,
             int request == SURFACE_GET_NUM_SOURCE_CONNECTIONS,
             uint8_t *numSourceConnections);
*/
#define SURFACE_GET_NUM_SOURCE_CONNECTIONS         (int)CDI_IOR_T(CDI_GRAPHICS_ID, (CDI_DEV_SURFACE_BASE+14U), uint8_t)

/* int ioctl(int fd,
             int request == SURFACE_GET_SOURCE_CONNECTION_NAME,
             ConnectionName *name);
*/
#define SURFACE_GET_SOURCE_CONNECTION_NAME         (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_SURFACE_BASE+15U), ConnectionName)

#endif
/* End of File. */
