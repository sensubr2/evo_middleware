/*
    Copyright (c) NDS Limited 2009
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
#ifndef GFX_COMMON_H_
#define GFX_COMMON_H_


#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif


/**
 *  @addtogroup GFX_COMMON
 *  @{
 */
 /*-----------------------------------------------------------------------------*/
/** @name Composition rules
  @{
  \anchor GFX_COMMON_RULE
  Valid values for ::GFX_COMMON_Rule.
*/
#define GFX_COMMON_RuleUNDEF     (0x00000000U)
#define GFX_COMMON_RuleSrcOver   (0x00000001U)    /*!< @brief Porter-Duff source over rule.  */
#define GFX_COMMON_RuleSrcIn     (0x00000002U)    /*!< @brief Porter-Duff source in rule. */
#define GFX_COMMON_RuleSrcOut    (0x00000004U)    /*!< @brief Porter-Duff source out rule. */
#define GFX_COMMON_RuleDstOver   (0x00000008U)    /*!< @brief Porter-Duff destination over rule. */
#define GFX_COMMON_RuleDstIn     (0x00000010U)    /*!< @brief Porter-Duff destination in rule. */
#define GFX_COMMON_RuleDstOut    (0x00000020U)    /*!< @brief Porter-Duff destination out rule. */
#define GFX_COMMON_RuleSrc       (0x00000100U)    /*!< @brief Porter-Duff source rule. */
#define GFX_COMMON_RuleXor       (0x00000200U)    /*!< @brief logical xor between source and destination. */
#define GFX_COMMON_RuleClear     (0x00000400U)    /*!< @brief 0 in destination. */

 /** @brief Composition rule.
 */
typedef uint32_t  GFX_COMMON_Rule;
/** @} *//* Composition rules */



/* General macros */
#define GFX_MAX(a,b) (((a) > (b)) ? (a) : (b))    /*!< @brief Return the greatest of two values */
#define GFX_MIN(a,b) (((a) < (b)) ? (a) : (b))    /*!< @brief Return the smallest of two values */


/*---------------------------------------------------------------------------*/
/** @name GFX Common Status
    @{
    \anchor GFX_STATUS
    General codes used to build the SYSTEM_STATUS returned by GFX interfaces
*/
#define GFX_STATUS_ALREADY_REGISTERED            1U    /*!< @brief Aready Registered Error */
#define GFX_STATUS_BAD_ARGUMENT                  2U    /*!< @brief Bad Argument Error */
#define GFX_STATUS_BAD_INIT                      3U    /*!< @brief Bad Init Error */
#define GFX_STATUS_BAD_PIXELFORMAT               4U    /*!< @brief Bad Pixel Format Error */
#define GFX_STATUS_BAD_STATE                     5U    /*!< @brief Bad State Error */
#define GFX_STATUS_BAD_VALUE                     6U    /*!< @brief Bad Value Error */
#define GFX_STATUS_CDI                           7U    /*!< @brief CDI Error */
#define GFX_STATUS_CONTIGUOUS_MEM                8U    /*!< @brief Contiguous Mem Error */
#define GFX_STATUS_DECOMPRESSION_ERROR           9U    /*!< @brief Decompression Error */
#define GFX_STATUS_ERROR                         10U   /*!< @brief Error Error */
#define GFX_STATUS_MAX_REACHED                   11U   /*!< @brief Max Reached Error */
#define GFX_STATUS_INTERNAL                      12U   /*!< @brief Internal Error */
#define GFX_STATUS_INVALID_FORMAT                13U   /*!< @brief Invalid Format Error */
#define GFX_STATUS_LIBRARY_NOT_INITILIAZED       14U   /*!< @brief Library Not Initialized Error */
#define GFX_STATUS_MEMORY                        15U   /*!< @brief Memory Error */
#define GFX_STATUS_NOT_ENOUGH_DATA               16U   /*!< @brief Not Enough Data Error */
#define GFX_STATUS_NOT_FOUND                     17U   /*!< @brief Not Found Error */
#define GFX_STATUS_NOT_IMPLEMENTED               18U   /*!< @brief Not Implemented Error */
#define GFX_STATUS_NOT_SUPPORTED                 19U   /*!< @brief Not Supported Error */
#define GFX_STATUS_NO_WORK                       20U   /*!< @brief No Work Error */
#define GFX_STATUS_NULL_POINTER                  21U   /*!< @brief NULL Pointer Error */
#define GFX_STATUS_UNDEFINED                     22U   /*!< @brief Undefined Error */


/* Component Interface Identifiers used for return code.
 * These values are used to map the tests to the requirements. So they should not be changed.
 */
#define GFX_EGL_IF_ID                            0
#define GFX_SHAPE_IF_ID                          1
#define GFX_SPANSINK_IF_ID                       2
#define GFX_PAINTER_IF_ID                        3
#define GFX_FONT_IF_ID                           4
#define GFX_CLUTMATCHER_IF_ID                    5
#define GFX_IMAGE_IF_ID                          6
#define GFX_MIXER_IF_ID                          7
#define GFX_IFRAME_IF_ID                         8
#define GFX_REGION_IF_ID                         9
#define GFX_SCALER_IF_ID                         10
#define GFX_BLITTER_IF_ID                        11
#define GFX_INPUT_IF_ID                          12
#define GFX_SURFACE_IF_ID                        13
#define GFX_CLUT_IF_ID                           14
#define GFX_SCENE_IF_ID                          15
#define GFX_PHOTO_IF_ID                          16

/** @} *//* Common Status */



/*---------------------------------------------------------------------------*/
/** @name Pixel formats
  @{
  \anchor GFX_PIXEL_FORMATS
  Valid values for ::GFX_PixelFormat.
*/
#define GFX_PIXEL_FORMAT_INVALID              (0x00000000UL)   /*!< @brief Invalid value. */
#define GFX_PIXEL_FORMAT_CLUT8                (0x00000001UL)   /*!< @brief Pixel mode Clut 8. */
#define GFX_PIXEL_FORMAT_ARGB32_8888          (0x00000002UL)   /*!< @brief Pixel mode ARGB32 8888. */
#define GFX_PIXEL_FORMAT_AYUV_8888            (0x00000004UL)   /*!< @brief Pixel mode AYUV 8888. */
#define GFX_PIXEL_FORMAT_AYCbCr_8888          (0x00000008UL)   /*!< @brief Pixel mode AYCbCr 8888. */
#define GFX_PIXEL_FORMAT_Y4UV2_PLANAR         (0x00000010UL)   /*!< @brief Pixel mode Y4UV2 planar. */
#define GFX_PIXEL_FORMAT_ARGB16_4444          (0x00000020UL)   /*!< @brief Pixel mode ARGB16 4444. */
#define GFX_PIXEL_FORMAT_RGB16_565            (0x00000040UL)   /*!< @brief Pixel mode RGB16 565. */
#define GFX_PIXEL_FORMAT_CbYCrY_8888          (0x00000080UL)   /*!< @brief Pixel mode CbYCrY 8888. */
#define GFX_PIXEL_FORMAT_YUV_888              (0x00000100UL)   /*!< @brief Pixel mode YUV 888. */
#define GFX_PIXEL_FORMAT_RGB_888              (0x00000200UL)   /*!< @brief Pixel mode RGB 888. */
#define GFX_PIXEL_FORMAT_YCbCr_888            (0x00000400UL)   /*!< @brief Pixel mode YCbCr 888. */
#define GFX_PIXEL_FORMAT_YUV420_MB            (0x00000800UL)   /*!< @brief Pixel mode YUV420 MB. */
#define GFX_PIXEL_FORMAT_YUV422_MB            (0x00001000UL)   /*!< @brief Pixel mode YUV422 MB. */
#define GFX_PIXEL_FORMAT_BGR888               (0x00002000UL)   /*!< @brief Pixel mode BGR 888. */
#define GFX_PIXEL_FORMAT_ARGB32_8888_PREMULT  (0x00004000UL)   /*!< @brief Pixel mode premultiplied ARGB32 8888. */
#define GFX_PIXEL_FORMAT_ARGB16_4444_PREMULT  (0x00008000UL)   /*!< @brief Pixel mode premultiplied ARGB16 4444. */
#define GFX_PIXEL_FORMAT_ABGR32_8888          (0x00010000UL)   /*!< @brief Pixel mode ABGR32 8888. */
#define GFX_PIXEL_FORMAT_ABGR32_8888_PREMULT  (0x00020000UL)   /*!< @brief Pixel mode premultiplied ABGR32 8888. */
#define GFX_PIXEL_FORMAT_Y4U2V2_PLANAR        (0x00040000U)	   /*!< @brief Pixel mode Y4U2V2 planar. */


#define GFX_PIXEL_FORMAT_ALL          (                                       \
                                       GFX_PIXEL_FORMAT_CLUT8	            | \
                                       GFX_PIXEL_FORMAT_ARGB32_8888         | \
                                       GFX_PIXEL_FORMAT_AYUV_8888           | \
                                       GFX_PIXEL_FORMAT_AYCbCr_8888         | \
                                       GFX_PIXEL_FORMAT_Y4UV2_PLANAR        | \
                                       GFX_PIXEL_FORMAT_ARGB16_4444         | \
                                       GFX_PIXEL_FORMAT_RGB16_565           | \
                                       GFX_PIXEL_FORMAT_CbYCrY_8888         | \
                                       GFX_PIXEL_FORMAT_YUV_888             | \
                                       GFX_PIXEL_FORMAT_RGB_888             | \
                                       GFX_PIXEL_FORMAT_YCbCr_888           | \
                                       GFX_PIXEL_FORMAT_YUV420_MB           | \
                                       GFX_PIXEL_FORMAT_YUV422_MB           | \
                                       GFX_PIXEL_FORMAT_BGR888	            | \
                                       GFX_PIXEL_FORMAT_ARGB32_8888_PREMULT | \
                                       GFX_PIXEL_FORMAT_ARGB16_4444_PREMULT | \
                                       GFX_PIXEL_FORMAT_ABGR32_8888         | \
                                       GFX_PIXEL_FORMAT_ABGR32_8888_PREMULT | \
                                       GFX_PIXEL_FORMAT_Y4U2V2_PLANAR	      \
                                       ) /*!< @brief Convenient value to specify all defined pixel formats. */

#define GFX_PIXEL_FORMAT_MASK_CLUT    (GFX_PIXEL_FORMAT_CLUT8) /*!< @brief Convenient value to specify all defined Clut pixel format. */

#define GFX_PIXEL_FORMAT_IS_ALPHA     (                                       \
                                       GFX_PIXEL_FORMAT_ARGB32_8888         | \
                                       GFX_PIXEL_FORMAT_AYUV_8888           | \
                                       GFX_PIXEL_FORMAT_AYCbCr_8888         | \
                                       GFX_PIXEL_FORMAT_ARGB16_4444         | \
                                       GFX_PIXEL_FORMAT_ARGB32_8888_PREMULT | \
                                       GFX_PIXEL_FORMAT_ARGB16_4444_PREMULT | \
                                       GFX_PIXEL_FORMAT_ABGR32_8888         | \
                                       GFX_PIXEL_FORMAT_ABGR32_8888_PREMULT | \
                                       GFX_PIXEL_FORMAT_Y4U2V2_PLANAR        \
                                       ) /*!< @brief Convenient value to pixel formats with alpha. */

#define GFX_PIXEL_FORMAT_IS_PREMULT   (                                       \
                                       GFX_PIXEL_FORMAT_ARGB32_8888_PREMULT | \
                                       GFX_PIXEL_FORMAT_ARGB16_4444_PREMULT | \
                                       GFX_PIXEL_FORMAT_ABGR32_8888_PREMULT   \
                                       ) /*!< @brief Convenient value to pixel formats with premultiplied alpha. */

/** @brief Pixel format.
 *
 * One of the values \ref GFX_PIXEL_FORMATS "GFX_PIXEL_FORMAT_XXX".
 */
typedef uint32_t GFX_PixelFormat;


/** @brief Internal format of a CLUT.
 */
typedef enum GFX_ClutFormatTag
  {
    GFX_ClutFormatUNDEF= 0,
    GFX_ClutFormatARGB,          /*!< Clut is a ARGB CLUT (Byte 0 = alpha, byte 1 = red, byte 2 = green, byte 3 = blue, byte 4 = alpha, ...).
                                  *   This clut format is equivalent to the CDI PIXEL_FORMAT_ARGB_8888_PACKED pixel format for Big Endian platforms.
                                  */
    GFX_ClutFormatRGBA,          /*!< Clut is a RGBA CLUT (Byte 0 = red, byte 1 = green, byte 2 = blue, byte 3 = alpha, byte 4 = red, ...).
                                  *   This clut format is equivalent to the CDI PIXEL_FORMAT_ABGR_8888_PACKED pixel format for Little Endian platforms.
                                  */
    GFX_ClutFormatBGRA,          /*!< Clut is a BGRA CLUT (Byte 0 = blue, byte 1 = green, byte 2 = red, byte 3 = alpha, byte 4 = blue, ...).
                                  *   This clut format is equivalent to the CDI PIXEL_FORMAT_ARGB_8888_PACKED pixel format for Little Endian platforms.
                                  */
    GFX_ClutFormatABGR,          /*!< Clut is a BGRA CLUT (Byte 0 = alpha, byte 1 = blue, byte 2 = green, byte 3 = red, byte 4 = alpha, ...).
                                  *   This clut format is equivalent to the CDI PIXEL_FORMAT_ABGR_8888_PACKED pixel format for Big Endian platforms.
                                  */
    GFX_ClutFormatLastValue
  } GFX_ClutFormat;


/**
 * @brief Get the pixel format used internally by \e GFX for the cluts.
 *
 * This value depends on the platform capabilities.
 *
 * @retval value   A ::GFX_ClutFormat, possibly ::GFX_ClutFormatUNDEF if
 *                 the library is not initialized.
 *
 * @sa \ref GFX_CLUT_USER_GUIDE_USE_CASE_PREFERRED "Code examples".
 */
extern GFX_ClutFormat GFX_GetInternalClutFormat (void);
/** @} *//* Pixel formats */
/** @} *//* group GFX_COMMON */

#ifdef __cplusplus
};
#endif


#endif /* GFX_COMMON_H_ */
