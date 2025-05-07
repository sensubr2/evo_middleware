/*
    Copyright (c) NDS Limited 2005
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/* 
    PROJECT      : $project $
    COMPONENT    : $component $ 
    INTERFACE    : $filename.h
    IDENTIFIER   : $Id   $
    CREATION     : $date $
    AUTHOR         $author $ 
    REVISION     : $revision $ 
    MODIFICATION : $Author:  $    $Date:  $    $Modtime:  $  
    DESCRIPTION  : Description of what the file is for.

	TODO - All above fields should be automatically extracted from clear case 
*/
#ifndef GFX_COMMON_H_
#define GFX_COMMON_H_

#ifdef __cplusplus
extern "C" {
#endif



/**
 * @mainpage GFX Graphics
 *
 * GFX Common Header File
 *
 * @author Alex Ruelle, Bruno Jouët, Fatima Aourik & Thomas Fortin.
 * @version 1.0.0 Iteration 16
 * @date 30/11/2007
 *
 */
/**
 *  @defgroup GFX_COMMON GFX_COMMON (Common graphical definitions and types)
 *  @ingroup GFX
 *  @addtogroup GFX_COMMON
 *  @{
 */
 /*-----------------------------------------------------------------------------*/
 /** @brief List of values describing the composition rule.
 */
typedef enum GFX_COMMON_RuleTag
{
  GFX_COMMON_RuleUNDEF= 0,      /*!< @brief UNITIALIZED values. */
  GFX_COMMON_RuleXor,           /*!< @brief logical xor between source and destination. */
  GFX_COMMON_RuleClear,         /*!< @brief 0 in destination. */
  GFX_COMMON_RuleSrc,           /*!< @brief Porter-Duff source rule. */
  GFX_COMMON_RuleSrcOver,       /*!< @brief Porter-Duff source over rule.  */
  GFX_COMMON_RuleDstOver,       /*!< @brief Porter-Duff destination over rule. */
  GFX_COMMON_RuleSrcIn,         /*!< @brief Porter-Duff source in rule. */
  GFX_COMMON_RuleDstIn,         /*!< @brief Porter-Duff destination in rule. */
  GFX_COMMON_RuleSrcOut,        /*!< @brief Porter-Duff source out rule. */
  GFX_COMMON_RuleDstOut,        /*!< @brief Porter-Duff destination out rule. */
  GFX_COMMON_RuleLastValue      /*!< @brief Last Value. */
} GFX_COMMON_Rule;


#define GFX_MAX(a,b) (((a) > (b)) ? (a) : (b))
#define GFX_MIN(a,b) (((a) < (b)) ? (a) : (b))


/*---------------------------------------------------------------------------*/
/** @name Pixel formats
  @{
  \anchor GFX_PIXEL_FORMATS
  Valid values for ::GFX_PixelFormat.
*/
#define False 0
#define True  1


#define GFX_PIXEL_FORMAT_INVALID              0x00000000   /*!< @brief Invalid value. */
#define GFX_PIXEL_FORMAT_CbYCrY_8888          0x00000020   /*!< @brief Pixel mode CbYCrY 8888. */
#define GFX_PIXEL_FORMAT_RGB16_565            0x00000100   /*!< @brief Pixel mode RGB16 565. */
#define GFX_PIXEL_FORMAT_ARGB16_4444          0x00000400   /*!< @brief Pixel mode ARGB16 4444. */
#define GFX_PIXEL_FORMAT_ARGB16_4444_PREMULT  0x00000800   /*!< @brief Pixel mode premultiplied ARGB16 4444. */
#define GFX_PIXEL_FORMAT_ARGB32_8888          0x00001000   /*!< @brief Pixel mode ARGB32 8888. */
#define GFX_PIXEL_FORMAT_ARGB32_8888_PREMULT  0x00002000   /*!< @brief Pixel mode premultiplied ARGB32 8888. */
#define GFX_PIXEL_FORMAT_CLUT8                0x00400000   /*!< @brief Pixel mode Clut 8. */


#define GFX_PIXEL_FORMAT_ALL          (GFX_PIXEL_FORMAT_CbYCrY_8888 | \
                                       GFX_PIXEL_FORMAT_RGB16_565   | \
                                       GFX_PIXEL_FORMAT_ARGB16_4444 | \
                                       GFX_PIXEL_FORMAT_ARGB16_4444_PREMULT | \
                                       GFX_PIXEL_FORMAT_ARGB32_8888 | \
                                       GFX_PIXEL_FORMAT_ARGB32_8888_PREMULT | \
                                       GFX_PIXEL_FORMAT_CLUT8) /*!< @brief Convenient value to specify all defined pixel formats. */

#define GFX_PIXEL_FORMAT_MASK_CLUT    (GFX_PIXEL_FORMAT_CLUT8) /*!< @brief Convenient value to specify all defined Clut pixel format. */

#define GFX_PIXEL_FORMAT_IS_ALPHA     (GFX_PIXEL_FORMAT_ARGB16_4444         | \
                                       GFX_PIXEL_FORMAT_ARGB32_8888         | \
                                       GFX_PIXEL_FORMAT_ARGB16_4444_PREMULT | \
                                       GFX_PIXEL_FORMAT_ARGB32_8888_PREMULT) /*!< @brief Convenient value to pixel formats with alpha. */

#define GFX_PIXEL_FORMAT_IS_PREMULT   (GFX_PIXEL_FORMAT_ARGB16_4444_PREMULT | \
                                       GFX_PIXEL_FORMAT_ARGB32_8888_PREMULT) /*!< @brief Convenient value to pixel formats with premultiplied alpha. */

/** @brief Pixel format.
 *
 * One of the values \ref GFX_PIXEL_FORMATS "GFX_PIXEL_FORMAT_XXX".
 */
typedef uint32_t GFX_PixelFormat;


/** @brief Internal format of a CLUT.
 */
typedef enum GFX_ClutFormatTag
  {
    GFX_ClutFormatUNDEF= 0,      /*!< UNITIALIZED values. */
    GFX_ClutFormatARGB,          /*!< Clut is an ARGB CLUT. */
    GFX_ClutFormatRGBA,          /*!< Clut is a RGBA CLUT. */
    GFX_ClutFormatBGRA,          /*!< Clut is a BGRA CLUT. */
    GFX_ClutFormatLastValue      /*!< Last Value */
  } GFX_ClutFormat;
/** @} *//* Pixel formats */

#ifdef __cplusplus
};
#endif


#endif /* GFX_COMMON_H_ */
