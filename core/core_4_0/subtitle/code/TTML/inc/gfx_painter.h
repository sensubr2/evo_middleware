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
#ifndef GFX_PAINTER_H_
#define GFX_PAINTER_H_


#include <gfx_spansink.h>
#include <gfx_image.h>
#include <gfx_region.h>
#include <gfx_surface.h>

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @if STANDALONE_ICD
 *   @mainpage GFX_PAINTER GFX_PAINTER Interface
 *
 *   @par Darwin Platform Components
 *   - @ref GFX_PAINTER
 * @endif
 */


/**
 * @if STANDALONE_ICD
 *   @defgroup GFX_PAINTER              GFX_PAINTER (Painter Management)
 *   @ingroup GFX
 * @endif
 */


/*
 *  @page GFX_PAINTER_USER_GUIDE GFX_PAINTER User Guide
 *  @{
 *
 *  This user guide will help you with:
 *     \li Doing \ref GFX_PAINTER_USER_GUIDE_USE_CASE_1 "first Use case".
 *     \li Doing \ref GFX_PAINTER_USER_GUIDE_USE_CASE_2 "second Use case".
 *
 *
 *  @page GFX_PAINTER_USER_GUIDE_USE_CASE_1             GFX_PAINTER Use case 1
 *  @section GFX_PAINTER_USER_GUIDE_USE_CASE_1_1        1 Title 1
 *  @subsection GFX_PAINTER_USER_GUIDE_USE_CASE_1_1_1   1.1 Subtitle 1.1
 *
 *  @subsection GFX_PAINTER_USER_GUIDE_USE_CASE_1_1_2   1.2 Subtitle 1.2
 *
 *  @section GFX_PAINTER_USER_GUIDE_USE_CASE_1_2        2 Title 2
 *  @subsection GFX_PAINTER_USER_GUIDE_USE_CASE_1_2_1   2.1 Subtitle 2.1
 *
 *  @subsection GFX_PAINTER_USER_GUIDE_USE_CASE_1_2_2   2.2 Subtitle 2.2
 *  @dontinclude test_painter.c
 *  @skipline gfx_painter
 *  @skip test_CodePaint_
 *  @skip {
 *  @until }
 *
 *
 *  @page GFX_PAINTER_USER_GUIDE_USE_CASE_2             GFX_PAINTER Use case 2
 *  @section GFX_PAINTER_USER_GUIDE_USE_CASE_2_1        1 Title 1
 *  @subsection GFX_PAINTER_USER_GUIDE_USE_CASE_2_1_1   1.1 Subtitle 1.1
 *
 *  @subsection GFX_PAINTER_USER_GUIDE_USE_CASE_2_1_2   1.2 Subtitle 1.2
 *
 *  @section GFX_PAINTER_USER_GUIDE_USE_CASE_2_2        2 Title 2
 *  @subsection GFX_PAINTER_USER_GUIDE_USE_CASE_2_2_1   2.1 Subtitle 2.1
 *
 *  @subsection GFX_PAINTER_USER_GUIDE_USE_CASE_2_2_2   2.2 Subtitle 2.2
 *
 * @}
 */


/**
 *  @addtogroup GFX_PAINTER
 *  @{
 *
 *  \c GFX_PAINTER is a private interface designed to paint spans or regions into a
 *  destination (which can be either a CDI surface or a bitmap) with pixel
 *  composition rule and global alpha blending.
 *
 *  The \c GFX_PAINTER implements the \ref GFX_SPANSINK "SpanSink API"
 *  plus the following methods:
 *     \li \ref GFX_PAINTER_ComputePixel "ComputePixel": convert a color defined by its
 *         red, green, blue and alpha components into a pixel value as formated by the destination.
 *     \li \ref GFX_PAINTER_CopyRegion "CopyRegion": copy part of the destination represented
 *         by a ::GFX_REGION_Region (i.e. a list of rectangles) with an x and y offset into the destination.
 *     \li \ref GFX_PAINTER_CopyRegionToPainter "CopyRegionToPainter": copy part of the
 *         destination represented by a ::GFX_REGION_Region (i.e. a list of rectangles) with
 *         an x and y offset into another \b Painter.
 *     \li \ref GFX_PAINTER_Destroy "Destroy": destroy a Painter.
 *     \li \ref GFX_PAINTER_DrawBitmap "DrawBitmap": copy part of a source bitmap represented by
 *         a ::GFX_REGION_Region within the destination.
 *     \li \ref GFX_PAINTER_DrawImage "DrawImage": copy part of a source ::GFX_IMAGE_Image represented by
 *         a ::GFX_REGION_Region within the destination.
 *     \li \ref GFX_PAINTER_DrawSurface "DrawSurface": copy part of a source ::GFX_SURFACE_Surface represented by
 *         a ::GFX_REGION_Region within the destination.
 *     \li \ref GFX_PAINTER_FillRect "FillRect": paint a simple rectangle within the destination.
 *     \li \ref GFX_PAINTER_FillRegion "FillRegion": paint a ::GFX_REGION_Region  within the destination.
 *     \li \ref GFX_PAINTER_GetChangeCallback "Get the current change callback" of the painter
 *     \li \ref GFX_PAINTER_GetChangeCallbackData "Get the current change callback" data of the painter
 *     \li \ref GFX_PAINTER_GetSpanSinkAntiAlias "GetSpanSinkAntiAlias": get the current
 *         configuration of the anti-alias flag for spans.
 *     \li \ref GFX_PAINTER_GetGlobalAlpha "GetGlobalAlpha": get the current value of the
 *         global alpha
 *     \li \ref GFX_PAINTER_GetRule "GetRule": get the current combination rule used for drawings.
 *     \li \ref GFX_PAINTER_MixColors "MixColors": mix two colors together.
 *     \li \ref GFX_PAINTER_SetBitmap "SetBitmap": set a bitmap as the destination of a Painter.
 *     \li \ref GFX_PAINTER_SetChangeCallback "Set the change callback" of the painter
 *     \li \ref GFX_PAINTER_SetClut "SetClut": Set the clut of a \c Painter, if this one is
 *         in @ref GFX_PIXEL_FORMATS "Clut pixel format". This function is deprecated.
 *     \li \ref GFX_PAINTER_SetGFX_Clut "SetGFX_Clut": Set the GFX clut of a \c Painter, if this one is
 *         in @ref GFX_PIXEL_FORMATS "Clut pixel format".
 *     \li \ref GFX_PAINTER_SetGFX_Surface "SetGFX_Surface": set a GFX surface as the destination of a Painter.
 *     \li \ref GFX_PAINTER_SetGlobalAlpha "SetGlobalAlpha": configure the global alpha factor
 *         for the Porter-Duff composition rules.
 *     \li \ref GFX_PAINTER_SetRule "SetRule": configure the Porter-Duff composition rule.
 *     \li \ref GFX_PAINTER_SetSpanSinkAntiAlias "SetSpanSinkAntiAlias": configure whether or
 *         not the alpha value coming from the spans is taken into account or not.
 *    \li \ref GFX_PAINTER_SinkStart "SinkSart" and \ref GFX_PAINTER_SinkEnd "End" spanning
 *    \li \ref GFX_PAINTER_SinkColorChange "SinkColorChange": set background color for drawing
 *    \li \ref GFX_PAINTER_SinkLineChange "SinkLineChange": Rendering completes current line and start new line.\n This function is deprecated.
 *    \li \ref GFX_PAINTER_SinkSpan "SpanSink": renderer one or more horizontal spans on the current scanline 
 *
 * Code examples of these operations are given in the \ref GFX_PAINTER_USER_GUIDE "user guide".
 */
/** @} */

/**
 *  @addtogroup GFX_PAINTER
 *  @{
 */
/*-----------------------------------------------------------------------------*/
/** @brief Handle to a private GFX_PAINTER Painter object.

The object itself is private and its fields should not be directly accessed.
*/
typedef struct GFX_PAINTER_PainterRecTag *GFX_PAINTER_Painter;


/**
 * @name Component return codes
 * @{
 */
#define GFX_PAINTER_STATUS_OK               SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_PAINTER_IF_ID, SEVERITY_NONE,   0)                        /*!< @brief No error */
#define GFX_PAINTER_STATUS_NO_WORK          SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_PAINTER_IF_ID, SEVERITY_NONE,   GFX_STATUS_NO_WORK)       /*!< @brief \ref GFX_STATUS_NO_WORK "No work to do". Not an error. */
#define GFX_PAINTER_STATUS_BAD_ARGUMENT     SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_PAINTER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_ARGUMENT)  /*!< @brief \ref GFX_STATUS_BAD_ARGUMENT "Bad argument" */
#define GFX_PAINTER_STATUS_BAD_VALUE        SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_PAINTER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_VALUE)     /*!< @brief \ref GFX_STATUS_BAD_VALUE "Bad value" */
#define GFX_PAINTER_STATUS_ERROR            SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_PAINTER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_ERROR)         /*!< @brief \ref GFX_STATUS_ERROR "Some error occurred" */
#define GFX_PAINTER_STATUS_INTERNAL         SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_PAINTER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_INTERNAL)      /*!< @brief \ref GFX_STATUS_INTERNAL "Internal error" */
#define GFX_PAINTER_STATUS_MEMORY           SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_PAINTER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_MEMORY)        /*!< @brief \ref GFX_STATUS_MEMORY "Memory error" */
#define GFX_PAINTER_STATUS_NOT_FOUND        SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_PAINTER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_FOUND)     /*!< @brief \ref GFX_STATUS_NOT_FOUND "Not found" */
#define GFX_PAINTER_STATUS_NOT_SUPPORTED    SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_PAINTER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_SUPPORTED) /*!< @brief \ref GFX_STATUS_NOT_SUPPORTED "Request is not supported" */
#define GFX_PAINTER_STATUS_UNDEFINED        SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_PAINTER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_UNDEFINED)     /*!< @brief \ref GFX_STATUS_UNDEFINED "Undefined" */
/** @} */



/** @cond PRIVATE_API */
/**
 * @brief Returns the GFX Painter version string
 *
 * Retrieves the standard component's vertsion string, whose length cannot
 * exceed ::COMPONENT_MAX_VERSION_STRING_LENGTH.
 *
 * @param[out] pStaticVersionString   A Null terminated version string.
 *
 * @deprecated
 *   This function should not be called anymore. Use GFX_GetVersionString().
 *
 * @retval value    A ::SYSTEM_STATUS.
 */
extern SYSTEM_STATUS GFX_PAINTER_GetVersionString (char *pStaticVersionString);
/** @endcond */ /* PRIVATE_API */


/**
 * @brief Initialises the Painter library.
 *
 * @retval value    A ::SYSTEM_STATUS.
 */
extern SYSTEM_STATUS GFX_PAINTER_Init (void);


/**
 * @brief Terminates the Painter library.
 *
 * @retval value    A ::SYSTEM_STATUS.
 */
extern SYSTEM_STATUS GFX_PAINTER_Term (void);


/** @} */

/**
 *  @addtogroup GFX_PAINTER
 *  @{
 */
/*-----------------------------------------------------------------------------*/
/** @brief Change callback request definitions */
#define GFX_PAINTER_CHANGE_CALLBACK_REQUEST_START        1UL /*!< @brief Some change in the destination is starting. */
#define GFX_PAINTER_CHANGE_CALLBACK_REQUEST_END          2UL /*!< @brief The change in the destination is over. */
#define GFX_PAINTER_CHANGE_CALLBACK_REQUEST_BLOCK_START  3UL /*!< @brief Some block of changes in the destination is starting. */
#define GFX_PAINTER_CHANGE_CALLBACK_REQUEST_BLOCK_END    4UL /*!< @brief The block of changes in the destination is over. */


/** @brief Change callback Definition
 *
 * If \a aCallbackRequest is ::GFX_PAINTER_CHANGE_CALLBACK_REQUEST_START, then \a aRegion is set to \e NULL.
 *
 */
typedef void (*GFX_PAINTER_ChangeCallback) (GFX_PAINTER_Painter aPainter, GFX_REGION_Region aRegion, uint32_t aCallbackRequest, void *aCallbackData);


/*-----------------------------------------------------------------------------*/
/* Painter's public interface */
/** @brief Compute the pixel value of a color defined by its red, green, blue and alpha components.
 *
 * @param[in] aPainter     A valid Painter handle. Must be non \e NULL.
 * @param[in] aAlpha       The alpha component of the color. Range is [0-255]. \e 0 for full transparency, and \e 255 for full opacity.
 * @param[in] aRed         The red component of the color. Range is [0-255].
 * @param[in] aGreen       The green component of the color. Range is [0-255].
 * @param[in] aBlue        The blue component of the color. Range is [0-255].
 *
 * @retval value    The color in pixel format ready to use by the painter's drawing functions.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handle \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 */
extern uint32_t GFX_PAINTER_ComputePixel (GFX_PAINTER_Painter aPainter, uint8_t aAlpha, uint8_t aRed, uint8_t aGreen, uint8_t aBlue);


/** @brief Copy the region \c aRegion of the destination of Painter \c aPainter.
 *
 * Copy the region \a aRegion of the destination of \a aPainter to coordinates
 * \a aDx, \a aDy into the destination of \a aPainter. \n
 * If \a aDx or \a aDy is negative, the copied region is clipped to the
 * boundaries of the Painter's destination. \n
 * Overlapping source and destination regions are correctly taken care of.
 *
 * The drawing is performed with the current composition rule and the current
 * value of the global alpha of \a aPainter.
 *
 * @param[in] aPainter     A valid Painter handle. Must be non \e NULL.
 * @param[in] aRegion      A valid ::GFX_REFION_Region handle. Must be non \e NULL. May be empty.
 * @param[in] aDx          X coordinate where to copy \a aRegion.
 * @param[in] aDy          Y coordinate where to copy \a aRegion.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handles \a aPainter
 *    and \a aRegion, and no check is made on the bounds of \a aRegion versus the
 *    dimensions of the destination surface of \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 */
extern void GFX_PAINTER_CopyRegion (GFX_PAINTER_Painter aPainter, GFX_REGION_Region aRegion, int16_t aDx, int16_t aDy);


/** @brief Copy the region \c aRegion of the destination of Painter \c aPainter to the destination of the Painter \c aDstPainter.
 *
 * Copy the region \a aRegion of the destination of \a aPainter to coordinates
 * \a aDstX, \a aDstY into the destination of \a aDstPainter. \n
 * If \a aDstX or \a aDstY is negative, the copied region is clipped to the
 * boundaries of the Painter's destination. \n
 * Overlapping source and destination regions are correctly taken care of.
 *
 * The drawing is performed with the current composition rule and the current
 * value of the global alpha of \a aPainter.
 *
 * @param[in] aPainter     A valid Painter handle. Must be non \e NULL.
 * @param[in] aRegion      A valid ::GFX_REFION_Region handle. Must be non \e NULL. May be empty.
 * @param[in] aDstPainter  A valid destination Painter handle. Must be non \e NULL.
 * @param[in] aDstX        X coordinate where to copy \a aRegion.
 * @param[in] aDstY        Y coordinate where to copy \a aRegion.
 *
 * @warning
 *    \a aPainter and \a aDstPainter must be different.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handles \a aPainter,
 *    \a aDstPainter and \a aRegion, and no check is made on the bounds of \a aRegion
 *    versus the dimensions of the destination surfaces of \a aPainter and \a aDstPainter. \n
 *    Incorrect parameters may cause a core dump.
 */
extern void GFX_PAINTER_CopyRegionToPainter (GFX_PAINTER_Painter aPainter, GFX_REGION_Region aRegion, GFX_PAINTER_Painter aDstPainter, int16_t aDstX, int16_t aDstY);


/** @brief Create a Painter.
 *
 * The returned \b Painter, if valid, must be destroyed with GFX_PAINTER_Destroy().
 *
 * The target (either a bitmap or a GFX surface) of the returned \b Painter
 * should be set before any drawing is done.
 *
 * @param[in,out] aStatus       If non \e NULL, a pointer to a ::SYSTEM_STATUS.
 *                              Possible values returned are:
 *                                \li ::GFX_PAINTER_STATUS_OK            \n Ok.
 *                                \li ::GFX_PAINTER_STATUS_MEMORY        \n Not Ok. No more memory.
 *                                \li other                              \n Not Ok. An error occurred.
 *
 * @retval NULL        KO. An error occurred. See \a aStatus for more details.
 * @retval pointer     OK. The \b Painter.
 *
 * @sa GFX_PAINTER_Destroy(), GFX_PAINTER_SetBitmap(), GFX_PAINTER_SetGFX_Surface(), GFX_PAINTER_SetGFX_Clut()
 */
extern GFX_PAINTER_Painter GFX_PAINTER_Create (SYSTEM_STATUS *aStatus);


/** @brief Destroy the Painter \c aPainter.
 *
 * Free the resources used by \a aPainter.
 *
 * @param[in] aPainter     A valid Painter handle. Must be non \e NULL.
 *
 * @post
 *   \a aPainter should not be used after that call.
 *
 * @sa GFX_PAINTER_Create()
 */
extern void GFX_PAINTER_Destroy (GFX_PAINTER_Painter aPainter);


/** @brief Draw the bitmap \c aBitmap into the destination of the Painter \c aPainter.
 *
 * Draw the region \a aSrcRegion of the bitmap \a aBitmap to coordinates
 * \a aDstX, \a aDstY of the destination of \a aPainter. \n
 * If \a aDstX or \a aDstY is negative, the drawn bitmap is clipped to the
 * boundaries of the Painter's destination.
 *
 * The drawing is performed with the current composition rule and the current
 * value of global alpha of \a aPainter.
 *
 * @warning
 *    \a aBitmap and the destination of \a aPainter must be configured with
 *    the same \ref GFX_PIXEL_FORMATS "pixel format". \n
 *    If not, the result is undefined.
 *
 * @param[in] aPainter        A valid Painter handle. Must be non \e NULL.
 * @param[in] aSrcRegion      A valid ::GFX_REFION_Region handle. Must be non \e NULL. May be empty.
 * @param[in] aDstX           X coordinate where to copy \a aSrcRegion.
 * @param[in] aDstY           Y coordinate where to copy \a aSrcRegion.
 * @param[in] aBitmap         A valid bitmap.
 * @param[in] aNbBytesPerLine The number of bytes of one line of \a aBitmap.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handles \a aPainter,
 *    \a aBitmap and \a aSrcRegion, and no check is made on the bounds of \a aSrcRegion
 *    versus the dimensions of the source \a aBitmap and the destination surface
 *    of \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 */
extern void GFX_PAINTER_DrawBitmap (GFX_PAINTER_Painter aPainter, GFX_REGION_Region aSrcRegion, int16_t aDstX, int16_t aDstY, void *aBitmap, uint32_t aNbBytesPerLine);


/** @brief Draw the decompressed image \c anImage into the destination of the Painter \c aPainter.
 *
 * Draw the region \a aSrcRegion of the image \a anImage to coordinates
 * \a aDstX, \a aDstY of the destination of \a aPainter. \n
 * If \a aDstX or \a aDstY is negative, the drawn image is clipped to the
 * boundaries of the Painter's destination.
 *
 * The drawing is performed with the current composition rule and the current
 * value of global alpha of \a aPainter.
 *
 * @warning
 *    \a anImage and the destination of \a aPainter must be configured with
 *    the same \ref GFX_PIXEL_FORMATS "pixel format". \n
 *    If not, the result is undefined.
 *
 * @param[in] aPainter        A valid Painter handle. Must be non \e NULL.
 * @param[in] aSrcRegion      A valid ::GFX_REFION_Region handle. Must be non \e NULL. May be empty.
 * @param[in] aDstX           X coordinate where to copy \a aSrcRegion.
 * @param[in] aDstY           Y coordinate where to copy \a aSrcRegion.
 * @param[in] anImage         A valid ::GFX_IMAGE_Image image.
 * @param[in] anIndex         The index of a (sub)image of an (animated) image, or ::GFX_IMAGE_ALL_IMAGES.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handles \a aPainter,
 *    \a anImage and \a aSrcRegion, and no check is made on the bounds of \a aSrcRegion
 *    versus the dimensions of the source \a anImage and the destination surface
 *    of \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 */
extern void GFX_PAINTER_DrawImage (GFX_PAINTER_Painter aPainter, GFX_REGION_Region aSrcRegion, int16_t aDstX, int16_t aDstY, GFX_IMAGE_Image anImage, uint16_t anIndex);


/** @brief Draw the surface \c aSurface into the destination of the Painter \c aPainter.
 *
 * Draw the region \a aSrcRegion of the surface \a aSurface to coordinates
 * \a aDstX, \a aDstY of the destination of \a aPainter. \n
 * If \a aDstX or \a aDstY is negative, the drawn surface is clipped to the
 * boundaries of the Painter's destination.
 *
 * The drawing is performed with the current composition rule and the current
 * value of global alpha of \a aPainter.
 *
 * @warning
 *    \a aSurface and the destination of \a aPainter must be configured with
 *    the same \ref GFX_PIXEL_FORMATS "pixel format". \n
 *    If not, the result is undefined.
 *
 * @param[in] aPainter        A valid Painter handle. Must be non \e NULL.
 * @param[in] aSrcRegion      A valid ::GFX_REFION_Region handle. Must be non \e NULL. May be empty.
 * @param[in] aDstX           X coordinate where to copy \a aSrcRegion.
 * @param[in] aDstY           Y coordinate where to copy \a aSrcRegion.
 * @param[in] aSurface        A valid ::GFX_SURFACE_Surface surface.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handles \a aPainter,
 *    \a aSurface and \a aSrcRegion, and no check is made on the bounds of \a aSrcRegion
 *    versus the dimensions of the surface \a aSurface and the dimensions of the
 *    destination surface of \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 */
extern void GFX_PAINTER_DrawSurface (GFX_PAINTER_Painter aPainter, GFX_REGION_Region aSrcRegion, int16_t aDstX, int16_t aDstY, GFX_SURFACE_Surface aSurface);


/** @brief Fill a rectangle of the destination of Painter \c aPainter with pixel \c aPixel.
 *
 * If the rectangle specified by \a aX, \a aY, \a aWidth, \a aHeight goes out
 * of the destination of \a aPainter, it is clipped.
 *
 * The drawing is performed with the current composition rule and the current
 * value of global alpha of \a aPainter.
 *
 * @param[in] aPainter     A valid Painter handle. Must be non \e NULL.
 * @param[in] aPixel       The pixel to fill the rectangle with.
 * @param[in] aX           X coordinate of the rectangle.
 * @param[in] aY           Y coordinate of the rectangle.
 * @param[in] aWidth       Width of the rectangle.
 * @param[in] aHeight      Height of the rectangle.
 *
 * @warning
 *    \a aPixel and the destination of \a aPainter must be configured with the same
 *    \ref GFX_PIXEL_FORMATS "pixel format". \n
 *    If not, the result is undefined.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handles \a aPainter,
 *    and no check is made on the bounds of the passed rectangle
 *    versus the dimensions of the destination surface of \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 */
extern void GFX_PAINTER_FillRect (GFX_PAINTER_Painter aPainter, uint32_t aPixel, int16_t aX, int16_t aY, uint16_t aWidth, uint16_t aHeight);


/** @brief Fill the region \c aRegion of the destination of Painter \c aPainter with pixel \c aPixel.
 *
 * The drawing is performed with the current composition rule and the current
 * value of global alpha of \a aPainter.
 *
 * @param[in] aPainter     A valid Painter handle. Must be non \e NULL.
 * @param[in] aPixel       The pixel to fill the region with.
 * @param[in] aRegion      A valid ::GFX_REFION_Region handle. Must be non \e NULL. May be empty.
 *
 * @warning
 *    \a aPixel and the destination of \a aPainter must be configured with the same
 *    \ref GFX_PIXEL_FORMATS "pixel format". \n
 *    If not, the result is undefined.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handles \a aPainter
 *    and \a aRegion, and no check is made on the bounds of \a aRegion versus the
 *    dimensions of the destination surface of \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 */
extern void GFX_PAINTER_FillRegion (GFX_PAINTER_Painter aPainter, uint32_t aPixel, GFX_REGION_Region aRegion);


/** @brief Get the current change callback of the painter \c aPainter.
 *
 * @param[in] aPainter     A valid Painter handle. Must be non \e NULL.
 *
 * @retval NULL       \a aPainter has no change callback.
 * @retval value      The change callback of \a aPainter.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handle \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 *
 * @sa GFX_PAINTER_SetChangeCallback(), GFX_PAINTER_GetChangeCallbackData()
*/
extern GFX_PAINTER_ChangeCallback GFX_PAINTER_GetChangeCallback (GFX_PAINTER_Painter aPainter);


/** @brief Get the current change callback data of the painter \c aPainter.
 *
 * @param[in] aPainter     A valid Painter handle. Must be non \e NULL.
 *
 * @retval value      The change callback data of \a aPainter. Unspecified if
 *                    \a aPainter has no change callback.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handle \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 *
 * @sa GFX_PAINTER_SetChangeCallback(), GFX_PAINTER_GetChangeCallback()
*/
extern void* GFX_PAINTER_GetChangeCallbackData (GFX_PAINTER_Painter aPainter);


/** @brief Get the current value of the global alpha of painter \c aPainter.
 *
 * @param aPainter      A valid Painter handle.
 *
 * @retval value     The global alpha of \a aPainter. \e 0 is full transparency, \e 255 is full opacity.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handle \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
*/
extern uint8_t GFX_PAINTER_GetGlobalAlpha (GFX_PAINTER_Painter aPainter);


/** @brief Get the current composition rule of painter \c aPainter.
 *
 * @param aPainter      A valid Painter handle.
 *
 * @retval value     The current composition rule of painter \a aPainter.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handle \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
*/
extern GFX_COMMON_Rule GFX_PAINTER_GetRule (GFX_PAINTER_Painter aPainter);


/** @brief Get the current value of the spanSink anti-alias flag of the Painter \c aPainter.
 *
 * @param[in] aPainter     A valid Painter handle. Must be non \e NULL.
 *
 * @hideinitializer
 *
 * @retval \c true    SpanSink anti alias is on.
 * @retval \c false   SpanSink anti alias is off.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handle \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 */
extern bool GFX_PAINTER_GetSpanSinkAntiAlias (GFX_PAINTER_Painter aPainter);


/** @brief Mix color \c aFrontColor over color \c aBackColor.
 *
 * @param[in] aPainter     A valid Painter handle. Must be non \e NULL.
 * @param[in] aBackColor   A color as formated by \a aPainter.
 * @param[in] aFrontColor  A color as formated by \a aPainter.
 * @param[in] aRatio       A ratio of \a aFrontColor to use. \c 0 for none of \a aFrontColor, \c 0xFF for all.
 *
 * @retval value    The result color in pixel format ready to use by the painter's drawing functions.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handle \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
*/
extern uint32_t GFX_PAINTER_MixColors (GFX_PAINTER_Painter aPainter, uint32_t aBackColor, uint32_t aFrontColor, uint8_t aRatio);


/*-----------------------------------------------------------------------------*/
/** @brief Set the bitmap \c aBitmap as the target of the Painter \c aPainter.
 *
 * This function must be called prior to any other drawing call.
 *
 * If the \ref GFX_PIXEL_FORMATS "pixel format" \a aPixelFormat is a Clut pixel format,
 * the clut should be \ref GFX_PAINTER_SetGFX_Clut "set" before any drawing is done.
 *
 * @param[in] aPainter        A valid Painter handle. Must be non \e NULL.
 * @param[in] aBitmap         A valid bitmap. Must be non \e NULL.
 * @param[in] aPixelFormat    The pixel format of \a aBitmap.
 * @param[in] aWidth          The width of the bitmap.
 * @param[in] aHeight         The height of the bitmap.
 * @param[in] aNbBytesPerLine The number of bytes of one line of the bitmap.
 *                            This depend on the width \a aWidth, the actual
 *                            pixel format of the bitmap, and of eventual padding
 *                            bytes for alignment contraints.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handles \a aPainter
 *    and \a aBitmap.
 *
 * @warning
 *    It is the responsibility of the caller to ensure that the number of bytes of
 *    one line \a aNbBytesPerLine is coherent with the width \a aWidth of \a aBitmap
 *    and the pixel format \a aPixelFormat. \n
 *    If not, the result of drawings is undefined and may cause a core dump. \n
 *    Incorrect parameters may cause a core dump.
 *
 * @warning
 *    If an error is returned, the painter should not be used anymore until a
 *    new surface is successfully set to the painter.
 */
extern SYSTEM_STATUS GFX_PAINTER_SetBitmap (GFX_PAINTER_Painter aPainter, void *aBitmap, GFX_PixelFormat aPixelFormat, uint16_t aWidth, uint16_t aHeight, uint32_t aNbBytesPerLine);


/** @brief Set the change callback of the painter \c aPainter.
 *
 * @param[in] aPainter             A valid Painter handle. Must be non \e NULL.
 * @param[in] aChangeCallback      A valid ::GFX_PAINTER_ChangeCallback callback. May be \e NULL.
 * @param[in] aChangeCallbackData  The user data that will be passed on as the \a aCallbackData
 *                                 argument to \a aChangeCallbackData. May be \e NULL.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handle \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 *
 * @sa GFX_PAINTER_GetChangeCallback(), GFX_PAINTER_GetChangeCallbackData()
*/
extern SYSTEM_STATUS GFX_PAINTER_SetChangeCallback (GFX_PAINTER_Painter aPainter, GFX_PAINTER_ChangeCallback aChangeCallback, void *aChangeCallbackData);


/** @brief Set or replace the clut of the Painter \c aPainter.
 *
 * This function has no use if the pixel format of \a aPainter is not a Clut
 * format, or if the target of the painter \a aPainter is not a bitmap. \n
 * Otherwise, this function must be called at least once prior to any other
 * drawing call.
 *
 * @param[in] aPainter        A valid Painter handle. Must be non \e NULL.
 * @param[in] aClut           A valid clut. Must be non \e NULL.
 * @param[in] aNbColor        The number of colors entries of the clut \a aClut. Must be strictly greater than \e 0.
 * @param[in] aClutFormat     The type of the clut \a aClut.
 * @param[in] aIsClutShared   A flag that indicates whether the clut \a aClut must be copied or not.
 *                            \li \c true the clut \a aClut must be valid until the \b Painter \a aPainter
 *                                is destroyed.
 *                            \li \c false the clut \a aClut is copied and thus can be freed before
 *                                the \b Painter \a aPainter is destroyed.
 *
 * @retval ::GFX_PAINTER_STATUS_OK           OK.
 * @retval ::GFX_PAINTER_STATUS_BAD_ARGUMENT KO. \a aClut is \e NULL or \a aNbColor is equal to \e 0,
 *                                           or \a aClutRGBAType is not a valid clut type.
 * @retval ::GFX_PAINTER_STATUS_BAD_VALUE    KO. Value of \a aIsClutShared is not valid.
 * @retval ::GFX_PAINTER_STATUS_MEMORY       KO. \a aIsClutShared is \c false and no copy of \a aClut could be made.
 * @retval ::GFX_PAINTER_STATUS_INTERNAL     KO. No clut matching context could be allocated.
 *                                           See \ref GFX_CLUTMATCHER_Create().
 * @retval other                             A ::SYSTEM_STATUS.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handles \a aPainter
 *    and \a aClut, or on the type of the painter's target (bitmap vs surface). \n
 *    Incorrect parameters may cause a core dump.
 *
 * @sa GFX_PAINTER_SetGFX_Clut()
 *
 * @deprecated
 *  This function should not be called anymore. Use GFX_PAINTER_SetGFX_Clut() instead.
 */
extern SYSTEM_STATUS GFX_PAINTER_SetClut (GFX_PAINTER_Painter aPainter, const uint8_t *aClut, uint32_t aNbColor, GFX_ClutFormat aClutFormat, bool aIsClutShared);


/** @brief Set or replace the GFX_Clut of the Painter \c aPainter.
 *
 * This function has no use if the pixel format of \a aPainter is not a Clut
 * format, or if the target of the painter \a aPainter is not a bitmap. \n
 * Otherwise, this function must be called at least once prior to any other
 * drawing call.
 *
 * @param[in] aPainter        A valid Painter handle. Must be non \e NULL.
 * @param[in] aClutHandle     A valid ::GFX_CLUT_ClutHandle. Must be non \e ::GFX_CLUT_HANDLE_INVALID.
 *
 * @retval A ::SYSTEM_STATUS.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handles \a aPainter
 *    and \a aClutHandle, or on the type of the painter's target (bitmap vs surface). \n
 *    Incorrect parameters may cause a core dump.
 */
extern SYSTEM_STATUS GFX_PAINTER_SetGFX_Clut (GFX_PAINTER_Painter aPainter, GFX_CLUT_ClutHandle aClutHandle);


/*-----------------------------------------------------------------------------*/
/** @brief Set the surface \c aSurface as the target of the Painter \c aPainter.
 *
 * @param[in] aPainter        A valid Painter handle. Must be non \e NULL.
 * @param[in] aSurface        A valid GFX surface. Must be non \e NULL.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handles \a aPainter
 *    and \a aSurface.
 *
 * @warning
 *    If an error is returned, the painter should not be used anymore until a
 *    new surface is successfully set to the painter. \n
 *    Incorrect parameters may cause a core dump.
 */
extern SYSTEM_STATUS GFX_PAINTER_SetGFX_Surface (GFX_PAINTER_Painter aPainter, GFX_SURFACE_Surface aSurface);


/** @brief Set the global alpha of Painter \c aPainter.
 *
 * Update the internal optimization functions depending on the values of the global alpha, the spanSink
 * anti-alias, the spanSink color and the compositing rule.
 *
 * Call GFX_PAINTER_SetRule() to update the painting functions.
 *
 * @param[in] aPainter     A valid Painter handle. Must be non \e NULL.
 * @param[in] aGlobalAlpha A global alpha value. \e 0 for full transparency, and \e 255 for full opacity.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handle \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 */
extern void GFX_PAINTER_SetGlobalAlpha (GFX_PAINTER_Painter aPainter, uint8_t aGlobalAlpha);


/** @brief Set the composition rule of Painter \c aPainter.
 *
 * @param[in] aPainter     A valid Painter handle. Must be non \e NULL.
 * @param[in] aRule        A valid composition rule.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handle \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 *
 * @warning
 *    If the rule \a aRule passed is not a valid composition rule, the result
 *    of future drawings is undefined.
 */
extern void GFX_PAINTER_SetRule (GFX_PAINTER_Painter aPainter, GFX_COMMON_Rule aRule);


/** @brief Set the SpanSink anti-alias flag of the Painter \c aPainter.
 *
 * Call GFX_PAINTER_SetRule() to update the painting functions.
 *
 * @param[in] aPainter     A valid Painter handle. Must be non \e NULL.
 * @param[in] aIsAntiAlias The new anti alias flag's value. \c false for no anti-alias and \c true for anti-alias.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handle \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 */
extern void GFX_PAINTER_SetSpanSinkAntiAlias (GFX_PAINTER_Painter aPainter, bool aIsAntiAlias);


/** @brief API function called each time the renderer needs to set the current drawing color.
 *
 * It will always be called at least once when drawing starts.
 *
 * @param[in] aPainter      A valid Painter handle. Must be non \e NULL.
 * @param[in] aPixel        The color, as formated by the painter.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handle \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 *
  * @sa ::GFX_SPANSINK_SinkColorChange
 */
extern void GFX_PAINTER_SinkColorChange ( GFX_PAINTER_Painter aPainter, uint32_t aPixel );


/** @brief API function called each time the renderer completes the drawing.
 *
 * @param[in] aPainter      A valid Painter handle. Must be non \e NULL.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handle \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 *
 * @sa ::GFX_SPANSINK_SinkEnd
 */
extern void GFX_PAINTER_SinkEnd (GFX_PAINTER_Painter aPainter);


/** @brief API function called when a new scanline is started.
 *
 * @param[in] aPainter      A valid Painter handle. Must be non \e NULL.
 * @param[in] aY            The current line number. 0 for top-most.
 * @param[in] aX0           The left-most horizontal position, in pixels, where we will
 *                          likely draw for that line.
 * @param[in] aWidth0       The maximum width, in pixels, where we will draw for that line.
 *
 * @deprecated this function is deprecated.
 *
 * @retval ::GFX_SPANSINK_STATUS_OK        OK.
 * @retval ::GFX_SPANSINK_STATUS_NO_WORK   OK. There is nothing to do for the specified scan-line.
 *                                         Can be used to speed up the process of the span generation.
 * @retval ::GFX_SPANSINK_STATUS_ERROR     KO. An error occurred.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handle \a aPainter,
 *    and no check is made on the bounds of the passed line versus the
 *    dimensions of the destination surface of \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 *
 * @sa ::GFX_SPANSINK_SinkLineChange
 */
extern int GFX_PAINTER_SinkLineChange (GFX_PAINTER_Painter aPainter, int16_t aY, int16_t aX0, uint16_t aWidth0);


/** @brief API function called each time the renderer wants to draw one or more horizontal spans on the current scanline.
 *
 * This function indicates which parts of the current line need to be rendered.
 * It may be called several times per line, when there are a lot of spans to draw on one line.
 *
 * The drawing is performed with the current compositing rule and the current values of
 * global alpha and spanSink variables of the painter \a aPainter.
 *
 * @param[in] aPainter   A valid Painter handle. Must be non \e NULL.
 * @param[in] aSpans     Arrays of horizontal spans.
 * @param[in] aCount     Number of spans in array \a aSinkSpans.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handle \a aPainter,
 *    and no check is made on the bounds of the passed spans versus the
 *    dimensions of the destination surface of \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 *
 * @sa ::GFX_SPANSINK_SinkSpan
 */
extern void GFX_PAINTER_SinkSpan (GFX_PAINTER_Painter aPainter, GFX_SPANSINK_Span *aSpans, uint32_t aCount);


/** @brief API function called when a renderer starts some spanning.
 *
 *  Used to start a new span sequence, it indicates the rendering rectangle area.
 *
 * @param[in] aPainter      A valid Painter handle. Must be non \e NULL.
 * @param[in] aXTopLeft     x coordinate of the top left corner of the area.
 * @param[in] aYTopLeft     y coordinate of the top left corner of the area.
 * @param[in] aXBottomRight x coordinate of the first pixel after the bottom right corner of the area.
 * @param[in] aYBottomRight y coordinate of the first pixel below the bottom right corner of the area.
 *
 * @retval ::GFX_SPANSINK_STATUS_OK        OK.
 * @retval ::GFX_SPANSINK_STATUS_NO_WORK   OK. There is nothing to do for the specified area. Can be used to
 *                                         speed up the process of the span generation.
 * @retval ::GFX_SPANSINK_STATUS_ERROR     KO. An error occurred.
 * @retval other                           A ::SYSTEM_STATUS.
 *
 * @warning
 *    In order to speed up the execution of the function, no check is made by the
 *    function on the validity of the arguments. These should be done at a higher
 *    level by the caller. \n
 *    In particular, no test is made on the validity of the handle \a aPainter,
 *    and no check is made on the bounds of the passed area versus the
 *    dimensions of the destination surface of \a aPainter. \n
 *    Incorrect parameters may cause a core dump.
 *
 * @sa ::GFX_SPANSINK_SinkStart
 */
extern SYSTEM_STATUS GFX_PAINTER_SinkStart (GFX_PAINTER_Painter aPainter, int16_t aXTopLeft, int16_t aYTopLeft, int16_t aXBottomRight, int16_t aYBottomRight );

/** @} */

#ifdef __cplusplus
};
#endif


#endif /* GFX_PAINTER_H_ */
