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
CDI header file for the graphics device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_GRAPHICS_H__
#define __NDS_CDI_GRAPHICS_H__

#include <cdi_stdint.h>
#include <common.h>

/* Definitions and types. */
/* Pixel Format definitions. */
#define PIXEL_FORMAT_CLUT_8                      (0x00000001U)
#define PIXEL_FORMAT_ARGB_8888_PACKED            (0x00000002U)
#define PIXEL_FORMAT_AYUV_8888_PACKED            (0x00000004U)
#define PIXEL_FORMAT_AYCbCr_8888_PACKED          (0x00000008U)
#define PIXEL_FORMAT_Y4UV2_PLANAR                (0x00000010U)
#define PIXEL_FORMAT_ARGB_4444_PACKED            (0x00000020U)
#define PIXEL_FORMAT_RGB_565_PACKED              (0x00000040U)
#define PIXEL_FORMAT_CbY0CrY1_8888               (0x00000080U)
#define PIXEL_FORMAT_YUV_888                     (0x00000100U)
#define PIXEL_FORMAT_RGB_888                     (0x00000200U)
#define PIXEL_FORMAT_YCbCr_888                   (0x00000400U)
#define PIXEL_FORMAT_YUV420_MB                   (0x00000800U)
#define PIXEL_FORMAT_YUV422_MB                   (0x00001000U)
#define PIXEL_FORMAT_BGR888                      (0x00002000U)
#define PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT    (0x00004000U)
#define PIXEL_FORMAT_ARGB_4444_PACKED_PREMULT    (0x00008000U)
#define PIXEL_FORMAT_ABGR_8888_PACKED            (0x00010000U)
#define PIXEL_FORMAT_ABGR_8888_PACKED_PREMULT    (0x00020000U)
#define PIXEL_FORMAT_Y4U2V2_PLANAR               (0x00040000U)
#define PIXEL_FORMAT_Y0CbY1Cr_8888               (0x00080000U)
#define PIXEL_FORMAT_ALPHA_8                     (0x00100000U)
/* Obsolete:
	The following definitions for PIXEL_FORMAT_* are obsolete
	as of CDI [version 2] Issue 4.
	The definitions may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define PIXEL_FORMAT_CLUT8                       (PIXEL_FORMAT_CLUT_8)
#define PIXEL_FORMAT_ARGB32_PACKED               (PIXEL_FORMAT_ARGB_8888_PACKED)
#define PIXEL_FORMAT_AYUV                        (PIXEL_FORMAT_AYUV_8888_PACKED)
#define PIXEL_FORMAT_AYCbCr                      (PIXEL_FORMAT_AYCbCr_8888_PACKED)
#define PIXEL_FORMAT_ARGB4444_PACKED             (PIXEL_FORMAT_ARGB_4444_PACKED)
#define PIXEL_FORMAT_RGB565_PACKED               (PIXEL_FORMAT_RGB_565_PACKED)
#define PIXEL_FORMAT_CbYCrY                      (PIXEL_FORMAT_CbY0CrY1_8888)
#define PIXEL_FORMAT_YUV                         (PIXEL_FORMAT_YUV_888)
#define PIXEL_FORMAT_RGB                         (PIXEL_FORMAT_RGB_888)
#define PIXEL_FORMAT_YCbCr                       (PIXEL_FORMAT_YCbCr_888)

/* Position structure */
typedef struct Position_cdi
{
    int32_t  x;
    int32_t  y;
} Position;

/* BitmapDescriptor structure */
typedef struct BitmapDescriptor_cdi
{
    uint32_t   pixelFormat;
    uint32_t   clutPixelFormat;
    const uint32_t   *clut;
    uint8_t    *data;
    uint32_t   numBytesPerLine;
    Dimension  dimension;
} BitmapDescriptor;

/* Scaling Types definitions. */

/* Obsolete:
   The following definitions for Scaling Types (SCALING_TYPE_*)
   are obsolete as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SCALING_TYPE_CONTINUOUS    (0U)
#define SCALING_TYPE_DISCRETE      (1U)

/* Discrete Scaling Factor definitions. */

/* Obsolete:
   The following definitions for Discrete Scaling Factor (SCALING_*)
   are obsolete as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SCALING_1_2     (0x00000001U)
#define SCALING_1_3     (0x00000002U)
#define SCALING_1_4     (0x00000004U)
#define SCALING_1_5     (0x00000008U)
#define SCALING_1_6     (0x00000010U)
#define SCALING_1_7     (0x00000020U)
#define SCALING_1_8     (0x00000040U)
#define SCALING_1_9     (0x00000080U)
#define SCALING_1_10    (0x00000100U)
#define SCALING_1_11    (0x00000200U)
#define SCALING_1_12    (0x00000400U)
#define SCALING_1_13    (0x00000800U)
#define SCALING_1_14    (0x00001000U)
#define SCALING_1_15    (0x00002000U)
#define SCALING_1_16    (0x00004000U)
#define SCALING_1       (0x00010000U)
#define SCALING_2       (0x00020000U)
#define SCALING_4       (0x00040000U)
#define SCALING_8       (0x00080000U)
#define SCALING_16      (0x00100000U)

/* ScalingCaps structure */

/* Obsolete:
   The following definition for ScalingCaps is obsolete
   as of CDI [version 2] Issue 7.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct ScalingCaps_cdi
{
    uint32_t  type;
    union
    {
        struct
        {
            int32_t  horizontalMax;
            int32_t  verticalMax;
        } continuousRange;
        struct
        {
            uint32_t  horizontal;
            uint32_t  vertical;
        } discreteFactors;
    } scalingParameters;
} ScalingCaps;

#endif
/* End of File. */
