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
CDI header file for the blitter device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_BLITTER_H__
#define __NDS_CDI_BLITTER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>
#include <graphics.h>

/* Definitions and types. */
/* Blitter Operation Types definitions. */
#define BLITTER_OPERATION_FILL_AREA                           (0x00000001U)
#define BLITTER_OPERATION_COPY_AREA                           (0x00000002U)
#define BLITTER_OPERATION_RESIZE_AREA                         (0x00000004U)
#define BLITTER_OPERATION_SHADE_AREA                          (0x00000008U)
#define BLITTER_OPERATION_BLEND_AREA                          (0x00000010U)
#define BLITTER_OPERATION_RESIZE_AND_BLEND_AREA               (0x00000020U)
#define BLITTER_OPERATION_2SRC_RESIZE_AND_BLEND_AREA          (0x00000040U)
#define BLITTER_OPERATION_2SRC_SHADE_RESIZE_AND_BLEND_AREA    (0x00000080U)
#define BLITTER_OPERATION_RESIZE_AND_COLOUR_KEY_AREA          (0x00000100U)
#define BLITTER_OPERATION_2SRC_RESIZE_AND_COLOUR_KEY_AREA     (0x00000200U)
#define BLITTER_OPERATION_SHADE_RESIZE_AND_CLIP_AREA          (0x00000400U)

/* Blitter Porter-Duff Alpha Blending Rule Types definitions. */
#define BLITTER_ALPHA_BLEND_SRC_OVER    (0x00000001U)
#define BLITTER_ALPHA_BLEND_SRC_IN      (0x00000002U)
#define BLITTER_ALPHA_BLEND_SRC_OUT     (0x00000004U)
#define BLITTER_ALPHA_BLEND_DST_OVER    (0x00000008U)
#define BLITTER_ALPHA_BLEND_DST_IN      (0x00000010U)
#define BLITTER_ALPHA_BLEND_DST_OUT     (0x00000020U)
#define BLITTER_ALPHA_BLEND_SRC         (0x00000040U)

/* BlitterArea structure */
typedef struct BlitterArea_cdi
{
    Position   position;
    Dimension  dimension;
} BlitterArea;

/* BlitterSurface structure */
typedef struct BlitterSurface_cdi
{
    uint8_t  surfaceId;
} BlitterSurface;

/* BlitterBitmap structure */

/* Obsolete:
   The following definition for BlitterBitmap is obsolete
   as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlitterBitmap_cdi
{
    uint32_t   pixelFormat;
    uint8_t    *data;
    uint32_t   numBytesPerLine;
    Dimension  dimension;
} BlitterBitmap;

/* Blitter BufferType definitions. */

/* Obsolete:
   The following definitions for Blitter BufferType (BLITTER_BUFFER_TYPE_*)
   are obsolete as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLITTER_BUFFER_TYPE_SURFACE    (0U)
#define BLITTER_BUFFER_TYPE_BITMAP     (1U)

/* BlitterBuffer structure */

/* Obsolete:
   The following definition for BlitterBuffer is obsolete
   as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlitterBuffer_cdi
{
    uint32_t  type;
    union
    {
        BlitterSurface  surface;
        BlitterBitmap   bitmap;
    } buffer;
} BlitterBuffer;

typedef BitmapDescriptor BlitterBitmapEx;

/* Extended Blitter Buffer Type definitions. */
#define BLITTER_BUFFER_TYPE_EX_SURFACE    (0x00000001U)
#define BLITTER_BUFFER_TYPE_EX_BITMAP     (0x00000002U)

/* Blitter Bitmap Buffer Information definitions. */
#define BLITTER_BITMAP_CLUT_CONTIGUOUS_MEMORY    (0x00010000U)

/* BlitterBufferEx structure */
typedef struct BlitterBufferEx_cdi
{
    uint32_t  type;
    union
    {
        BlitterSurface   surface;
        BlitterBitmapEx  bitmap;
    } buffer;
} BlitterBufferEx;

/* BlitterScalingCaps structure */
typedef struct BlitterScalingCaps_cdi
{
    uint32_t  horizontalDownScaleFactorMax;
    uint32_t  horizontalUpScaleFactorMax;
    uint32_t  verticalDownScaleFactorMax;
    uint32_t  verticalUpScaleFactorMax;
} BlitterScalingCaps;

/* Capabilities Versions definitions. */
#define BLITTER_CAP_V0    (0x00000001U)
#define BLITTER_CAP_V1    (0x00000002U)

/* Colour Key Types definitions. */
#define BLITTER_COLOUR_KEY_TYPE_SRC     (0x00000001U)
#define BLITTER_COLOUR_KEY_TYPE_DEST    (0x00000002U)

/* BlitterFillAreaOperationCaps structure */
typedef struct BlitterFillAreaOperationCaps_cdi
{
    uint32_t  dstFormats;
} BlitterFillAreaOperationCaps;

/* BlitterFillAreaOperation structure */
typedef struct BlitterFillAreaOperation_cdi
{
    BlitterBufferEx  dst;
    BlitterArea      area;
    uint32_t         solidColourPixel;
} BlitterFillAreaOperation;

/* BlitterCopyAreaOperationCaps structure */
typedef struct BlitterCopyAreaOperationCaps_cdi
{
    uint32_t  srcFormat;
    uint32_t  srcClutFormat;
    uint32_t  dstFormatsNoGlobalBlending;
    uint32_t  dstFormatsGlobalBlending;
} BlitterCopyAreaOperationCaps;

/* BlitterCopyAreaOperation structure */
typedef struct BlitterCopyAreaOperation_cdi
{
    BlitterBufferEx  src;
    BlitterArea      srcArea;
    BlitterBufferEx  dst;
    Position         dstPosition;
    uint8_t          globalBlendingFactor;
} BlitterCopyAreaOperation;

/* BlitterResizeAreaOperationCaps structure */
typedef struct BlitterResizeAreaOperationCaps_cdi
{
    uint32_t            srcFormat;
    uint32_t            srcClutFormat;
    uint32_t            dstFormatsNoGlobalBlending;
    uint32_t            dstFormatsGlobalBlending;
    BlitterScalingCaps  scalingCaps;
} BlitterResizeAreaOperationCaps;

/* BlitterResizeAreaOperation structure */
typedef struct BlitterResizeAreaOperation_cdi
{
    BlitterBufferEx  src;
    BlitterArea      srcArea;
    BlitterBufferEx  dst;
    BlitterArea      dstArea;
    uint8_t          globalBlendingFactor;
} BlitterResizeAreaOperation;

/* BlitterShadeAreaOperationCaps structure */
typedef struct BlitterShadeAreaOperationCaps_cdi
{
    uint32_t  blendingRule;
    uint32_t  dstFormats;
} BlitterShadeAreaOperationCaps;

/* BlitterShadeAreaOperation structure */
typedef struct BlitterShadeAreaOperation_cdi
{
    BlitterBufferEx  dst;
    BlitterArea      area;
    uint32_t         solidColourPixel;
    uint32_t         blendingRule;
} BlitterShadeAreaOperation;

/* BlitterBlendAreaOperationCaps structure */
typedef struct BlitterBlendAreaOperationCaps_cdi
{
    uint32_t  srcFormat;
    uint32_t  srcClutFormat;
    uint32_t  blendingRule;
    uint32_t  dstFormatsNoGlobalBlending;
    uint32_t  dstFormatsGlobalBlending;
} BlitterBlendAreaOperationCaps;

/* BlitterBlendAreaOperation structure */
typedef struct BlitterBlendAreaOperation_cdi
{
    BlitterBufferEx  src;
    BlitterArea      srcArea;
    BlitterBufferEx  dst;
    Position         dstPosition;
    uint32_t         blendingRule;
    uint8_t          globalBlendingFactor;
} BlitterBlendAreaOperation;

/* BlitterResizeAndBlendAreaOperationCaps structure */
typedef struct BlitterResizeAndBlendAreaOperationCaps_cdi
{
    uint32_t            srcFormat;
    uint32_t            srcClutFormat;
    uint32_t            blendingRule;
    uint32_t            dstFormatsNoGlobalBlending;
    uint32_t            dstFormatsGlobalBlending;
    BlitterScalingCaps  scalingCaps;
} BlitterResizeAndBlendAreaOperationCaps;

/* BlitterResizeAndBlendAreaOperation structure */
typedef struct BlitterResizeAndBlendAreaOperation_cdi
{
    BlitterBufferEx  src;
    BlitterArea      srcArea;
    BlitterBufferEx  dst;
    BlitterArea      dstArea;
    uint32_t         blendingRule;
    uint8_t          globalBlendingFactor;
} BlitterResizeAndBlendAreaOperation;

/* Blitter2SrcResizeAndBlendAreaOperationCaps structure */
typedef struct Blitter2SrcResizeAndBlendAreaOperationCaps_cdi
{
    uint32_t            src1Format;
    uint32_t            src1ClutFormat;
    uint32_t            src2Format;
    uint32_t            src2ClutFormat;
    uint32_t            blendingRule;
    uint32_t            dstFormatsNoGlobalBlending;
    uint32_t            dstFormatsGlobalBlending;
    BlitterScalingCaps  scalingCaps;
} Blitter2SrcResizeAndBlendAreaOperationCaps;

/* Blitter2SrcResizeAndBlendAreaOperation structure */
typedef struct Blitter2SrcResizeAndBlendAreaOperation_cdi
{
    BlitterBufferEx  src1;
    BlitterArea      src1Area;
    BlitterBufferEx  src2;
    BlitterArea      src2Area;
    BlitterBufferEx  dst;
    Position         dstPosition;
    uint32_t         blendingRule;
    uint8_t          globalBlendingFactor;
} Blitter2SrcResizeAndBlendAreaOperation;

/* Blitter2SrcShadeResizeAndBlendAreaOperationCaps structure */
typedef struct Blitter2SrcShadeResizeAndBlendAreaOperationCaps_cdi
{
    uint32_t            src1Format;
    uint32_t            src1ClutFormat;
    uint32_t            src2Format;
    uint32_t            src2ClutFormat;
    uint32_t            blendingRule;
    uint32_t            dstFormatsNoGlobalBlending;
    uint32_t            dstFormatsGlobalBlending;
    BlitterScalingCaps  scalingCaps;
} Blitter2SrcShadeResizeAndBlendAreaOperationCaps;

/* Blitter2SrcShadeResizeAndBlendAreaOperation structure */
typedef struct Blitter2SrcShadeResizeAndBlendAreaOperation_cdi
{
    BlitterBufferEx  src1;
    BlitterArea      src1Area;
    BlitterBufferEx  src2;
    BlitterArea      src2Area;
    BlitterBufferEx  dst;
    Position         dstPosition;
    uint32_t         solidColourPixel;
    uint32_t         blendingRule;
    uint8_t          globalBlendingFactor;
} Blitter2SrcShadeResizeAndBlendAreaOperation;

typedef Blitter2SrcShadeResizeAndBlendAreaOperation Blitter2SrcShadeResizeAndBlendOperationArea;

/* BlitterResizeAndColourKeyAreaOperationCaps structure */
typedef struct BlitterResizeAndColourKeyAreaOperationCaps_cdi
{
    uint32_t            srcFormat;
    uint32_t            srcClutFormat;
    uint32_t            type;
    uint32_t            dstFormatsNoGlobalBlending;
    uint32_t            dstFormatsGlobalBlending;
    BlitterScalingCaps  scalingCaps;
} BlitterResizeAndColourKeyAreaOperationCaps;

/* BlitterResizeAndColourKeyAreaOperation structure */
typedef struct BlitterResizeAndColourKeyAreaOperation_cdi
{
    BlitterBufferEx  src;
    BlitterArea      srcArea;
    BlitterBufferEx  dst;
    BlitterArea      dstArea;
    uint32_t         type;
    uint32_t         colourKey;
    uint8_t          globalBlendingFactor;
} BlitterResizeAndColourKeyAreaOperation;

/* Blitter2SrcResizeAndColourKeyAreaOperationCaps structure */
typedef struct Blitter2SrcResizeAndColourKeyAreaOperationCaps_cdi
{
    uint32_t            src1Format;
    uint32_t            src1ClutFormat;
    uint32_t            src2Format;
    uint32_t            src2ClutFormat;
    uint32_t            type;
    uint32_t            dstFormatsNoGlobalBlending;
    uint32_t            dstFormatsGlobalBlending;
    BlitterScalingCaps  scalingCaps;
} Blitter2SrcResizeAndColourKeyAreaOperationCaps;

/* Blitter2SrcResizeAndColourKeyAreaOperation structure */
typedef struct Blitter2SrcResizeAndColourKeyAreaOperation_cdi
{
    BlitterBufferEx  src1;
    BlitterArea      src1Area;
    BlitterBufferEx  src2;
    BlitterArea      src2Area;
    BlitterBufferEx  dst;
    Position         dstPosition;
    uint32_t         type;
    uint32_t         colourKey;
    uint8_t          globalBlendingFactor;
} Blitter2SrcResizeAndColourKeyAreaOperation;

/* BlitterCaps structure */

/* Obsolete:
   The following definition for BlitterCaps is obsolete
   as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlitterCaps_cdi
{
    uint32_t  srcFormats;
    uint32_t  operations;
} BlitterCaps;

/* BlitterPixelFormatConstraints structure */
typedef struct BlitterPixelFormatConstraints_cdi
{
    uint32_t  srcFormat;
    uint32_t  xAlignment;
    uint32_t  yAlignment;
    uint32_t  baseAlignment;
    uint32_t  numBytesPerLineAlignment;
} BlitterPixelFormatConstraints;

/* BlitterFillAreaCaps structure */

/* Obsolete:
   The following definition for BlitterFillAreaCaps is obsolete
   as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlitterFillAreaCaps_cdi
{
    uint32_t  dstFormats;
} BlitterFillAreaCaps;

/* BlitterCopyAreaCaps structure */

/* Obsolete:
   The following definition for BlitterCopyAreaCaps is obsolete
   as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlitterCopyAreaCaps_cdi
{
    uint32_t  srcFormat;
    uint32_t  dstFormats;
} BlitterCopyAreaCaps;

/* BlitterResizeAreaCaps structure */

/* Obsolete:
   The following definition for BlitterResizeAreaCaps is obsolete
   as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlitterResizeAreaCaps_cdi
{
    uint32_t     srcFormat;
    uint32_t     dstFormats;
    ScalingCaps  resizeCaps;
} BlitterResizeAreaCaps;

/* BlitterShadeAreaCaps structure */

/* Obsolete:
   The following definition for BlitterShadeAreaCaps is obsolete
   as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlitterShadeAreaCaps_cdi
{
    uint32_t  dstFormats;
    uint32_t  blendingRules;
} BlitterShadeAreaCaps;

/* BlitterBlendAreaCaps structure */

/* Obsolete:
   The following definition for BlitterBlendAreaCaps is obsolete
   as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlitterBlendAreaCaps_cdi
{
    uint32_t  srcFormat;
    uint32_t  dstFormats;
    uint32_t  blendingRules;
} BlitterBlendAreaCaps;

/* BlitterFillArea structure */

/* Obsolete:
   The following definition for BlitterFillArea is obsolete
   as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlitterFillArea_cdi
{
    BlitterBuffer  dst;
    BlitterArea    area;
    uint32_t       solidColourPixel;
} BlitterFillArea;

/* BlitterCopyArea structure */

/* Obsolete:
   The following definition for BlitterCopyArea is obsolete
   as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlitterCopyArea_cdi
{
    BlitterBuffer  src;
    BlitterArea    srcArea;
    BlitterBuffer  dst;
    Position       dstPosition;
} BlitterCopyArea;

/* BlitterResizeArea structure */

/* Obsolete:
   The following definition for BlitterResizeArea is obsolete
   as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlitterResizeArea_cdi
{
    BlitterBuffer  src;
    BlitterArea    srcArea;
    BlitterBuffer  dst;
    BlitterArea    dstArea;
} BlitterResizeArea;

/* BlitterShadeArea structure */

/* Obsolete:
   The following definition for BlitterShadeArea is obsolete
   as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlitterShadeArea_cdi
{
    BlitterBuffer  dst;
    BlitterArea    area;
    uint32_t       solidColourPixel;
    uint32_t       blendingRule;
} BlitterShadeArea;

/* BlitterBlendArea structure */

/* Obsolete:
   The following definition for BlitterBlendArea is obsolete
   as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlitterBlendArea_cdi
{
    BlitterBuffer  src;
    BlitterArea    srcArea;
    BlitterBuffer  dst;
    Position       dstPosition;
    uint32_t       blendingRule;
} BlitterBlendArea;

/* BitmapCLUT structure */

/* Obsolete:
   The following definition for BitmapCLUT is obsolete
   as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BitmapCLUT_cdi
{
    uint32_t  pixelFormat;
    uint32_t  clutFormat;
    const uint32_t  *clut;
} BitmapCLUT;

/* BlitterResizeAndBlendAreaCaps structure */

/* Obsolete:
   The following definition for BlitterResizeAndBlendAreaCaps is obsolete
   as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlitterResizeAndBlendAreaCaps_cdi
{
    uint32_t     srcFormat;
    uint32_t     dstFormats;
    ScalingCaps  resizeCaps;
    uint32_t     blendingRules;
} BlitterResizeAndBlendAreaCaps;

/* BlitterResizeAndBlendArea structure */

/* Obsolete:
   The following definition for BlitterResizeAndBlendArea is obsolete
   as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct BlitterResizeAndBlendArea_cdi
{
    BlitterBuffer  src;
    BlitterArea    srcArea;
    BlitterBuffer  dst;
    BlitterArea    dstArea;
    uint32_t       blendingRule;
} BlitterResizeAndBlendArea;

/* BlitterCapsEx structure */
typedef struct BlitterCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} BlitterCapsEx;

typedef BlitterCaps BlitterCapsV0;

/* Blitter Features definitions. */
#define BLITTER_FEATURE_VIDEO_BLIT_WHILE_DECODING    (0x00000001U)
#define BLITTER_FEATURE_CLUT_CONTIGUOUS_MEMORY       (0x00000002U)

/* BlitterCapsV1 structure */
typedef struct BlitterCapsV1_cdi
{
    uint32_t  features;
    uint32_t  srcFormats;
    uint32_t  clutPixelFormats;
    uint32_t  blendingRules;
    uint32_t  operations;
    uint32_t  operationListMax;
} BlitterCapsV1;

/* BlitterOperationCaps structure */
typedef struct BlitterOperationCaps_cdi
{
    uint32_t  operation;
    void      *capability;
} BlitterOperationCaps;

/* BlitterOperation structure */
typedef struct BlitterOperation_cdi
{
    uint32_t  operation;
    void      *parameters;
} BlitterOperation;

/* BlitterOperationList structure */
typedef struct BlitterOperationList_cdi
{
    BlitterOperation  *operationList;
    uint32_t          operationListLength;
} BlitterOperationList;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == BLITTER_GET_CAPS,
             BlitterCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl BLITTER_GET_CAPS
   is obsolete as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLITTER_GET_CAPS                               (int)CDI_IOR_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+0U), BlitterCaps)

/* int ioctl(int fd,
             int request == BLITTER_GET_FORMAT_CONSTRAINTS,
             BlitterPixelFormatConstraints *arg);
*/
#define BLITTER_GET_FORMAT_CONSTRAINTS                 (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+1U), BlitterPixelFormatConstraints)

/* int ioctl(int fd,
             int request == BLITTER_GET_FILL_AREA_CAPS,
             BlitterFillAreaCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl BLITTER_GET_FILL_AREA_CAPS
   is obsolete as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLITTER_GET_FILL_AREA_CAPS                     (int)CDI_IOR_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+2U), BlitterFillAreaCaps)

/* int ioctl(int fd,
             int request == BLITTER_GET_COPY_AREA_CAPS,
             BlitterCopyAreaCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl BLITTER_GET_COPY_AREA_CAPS
   is obsolete as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLITTER_GET_COPY_AREA_CAPS                     (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+3U), BlitterCopyAreaCaps)

/* int ioctl(int fd,
             int request == BLITTER_GET_RESIZE_AREA_CAPS,
             BlitterResizeAreaCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl BLITTER_GET_RESIZE_AREA_CAPS
   is obsolete as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLITTER_GET_RESIZE_AREA_CAPS                   (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+4U), BlitterResizeAreaCaps)

/* int ioctl(int fd,
             int request == BLITTER_GET_SHADE_AREA_CAPS,
             BlitterShadeAreaCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl BLITTER_GET_SHADE_AREA_CAPS
   is obsolete as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLITTER_GET_SHADE_AREA_CAPS                    (int)CDI_IOR_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+5U), BlitterShadeAreaCaps)

/* int ioctl(int fd,
             int request == BLITTER_GET_BLEND_AREA_CAPS,
             BlitterBlendAreaCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl BLITTER_GET_BLEND_AREA_CAPS
   is obsolete as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLITTER_GET_BLEND_AREA_CAPS                    (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+6U), BlitterBlendAreaCaps)

/* int ioctl(int fd,
             int request == BLITTER_FILL_AREA,
             BlitterFillArea *arg);
*/

/* Obsolete:
   The following definition for ioctl BLITTER_FILL_AREA
   is obsolete as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLITTER_FILL_AREA                              (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+7U), BlitterFillArea)

/* int ioctl(int fd,
             int request == BLITTER_COPY_AREA,
             BlitterCopyArea *arg);
*/

/* Obsolete:
   The following definition for ioctl BLITTER_COPY_AREA
   is obsolete as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLITTER_COPY_AREA                              (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+8U), BlitterCopyArea)

/* int ioctl(int fd,
             int request == BLITTER_RESIZE_AREA,
             BlitterResizeArea *arg);
*/

/* Obsolete:
   The following definition for ioctl BLITTER_RESIZE_AREA
   is obsolete as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLITTER_RESIZE_AREA                            (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+9U), BlitterResizeArea)

/* int ioctl(int fd,
             int request == BLITTER_SHADE_AREA,
             BlitterShadeArea *arg);
*/

/* Obsolete:
   The following definition for ioctl BLITTER_SHADE_AREA
   is obsolete as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLITTER_SHADE_AREA                             (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+10U), BlitterShadeArea)

/* int ioctl(int fd,
             int request == BLITTER_BLEND_AREA,
             BlitterBlendArea *arg);
*/

/* Obsolete:
   The following definition for ioctl BLITTER_BLEND_AREA
   is obsolete as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLITTER_BLEND_AREA                             (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+11U), BlitterBlendArea)

/* int ioctl(int fd,
             int request == BLITTER_GET_CLUT_FORMATS,
             uint32_t *clutFormats);
*/

/* Obsolete:
   The following definition for ioctl BLITTER_GET_CLUT_FORMATS
   is obsolete as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLITTER_GET_CLUT_FORMATS                       (int)CDI_IOR_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+12U), uint32_t)

/* int ioctl(int fd,
             int request == BLITTER_SET_BITMAP_CLUT,
             BitmapCLUT *arg);
*/

/* Obsolete:
   The following definition for ioctl BLITTER_SET_BITMAP_CLUT
   is obsolete as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLITTER_SET_BITMAP_CLUT                        (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+13U), BitmapCLUT)

/* int ioctl(int fd,
             int request == BLITTER_GET_RESIZE_AND_BLEND_AREA_CAPS,
             BlitterResizeAndBlendAreaCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl BLITTER_GET_RESIZE_AND_BLEND_AREA_CAPS
   is obsolete as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLITTER_GET_RESIZE_AND_BLEND_AREA_CAPS         (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+14U), BlitterResizeAndBlendAreaCaps)

/* int ioctl(int fd,
             int request == BLITTER_RESIZE_AND_BLEND_AREA,
             BlitterResizeAndBlendArea *arg);
*/

/* Obsolete:
   The following definition for ioctl BLITTER_RESIZE_AND_BLEND_AREA
   is obsolete as of CDI [version 2] Issue 7
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define BLITTER_RESIZE_AND_BLEND_AREA                  (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+15U), BlitterResizeAndBlendArea)

/* int ioctl(int fd,
             int request == BLITTER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define BLITTER_GET_CAPS_EX_VERSIONS                   (int)CDI_IOR_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+16U), uint32_t)

/* int ioctl(int fd,
             int request == BLITTER_GET_CAPS_EX,
             BlitterCapsEx *arg);
*/
#define BLITTER_GET_CAPS_EX                            (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+17U), BlitterCapsEx)

/* int ioctl(int fd,
             int request == BLITTER_GET_OPERATION_CAPS,
             BlitterOperationCaps *arg);
*/
#define BLITTER_GET_OPERATION_CAPS                     (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+18U), BlitterOperationCaps)

/* int ioctl(int fd,
             int request == BLITTER_EXECUTE_OPERATION_LIST,
             BlitterOperationList *arg);
*/
#define BLITTER_EXECUTE_OPERATION_LIST                 (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_BLITTER_BASE+19U), BlitterOperationList)

#endif
/* End of File. */
