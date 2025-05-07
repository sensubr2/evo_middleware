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
#ifndef GFX_IMAGE_H_
#define GFX_IMAGE_H_

#ifndef ENABLE_TTML_SUBTITLES
#include <stdbool.h>
#include <system_common.h>
#include <gfx_clut.h>
#include <gfx_clutmatcher.h>
#include <gfx_region.h>
#include <gfx_surface.h>
#else
#include "stdbool.h"
#include <gfx_clut.h>
#include <gfx_clutmatcher.h>
#include <gfx_region.h>
#include <gfx_surface.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @if STANDALONE_ICD
 *   @mainpage GFX_IMAGE GFX_IMAGE Interface
 *
 *   @par Darwin Platform Components
 *   - @ref GFX_IMAGE
 * @endif
 */


/**
 * @if STANDALONE_ICD
 *   @defgroup GFX_IMAGE                GFX_IMAGE (Graphic Image Management)
 *   @ingroup GFX
 * @endif
 */


/**
 *  @page GFX_IMAGE_USER_GUIDE GFX_IMAGE User Guide
 *  @{
 *
 *  In order to be able to display an image with the \c GFX \c API, you need to:
 *     \li create a \c GFX_IMAGE object,
 *     \li possibly configure your \c GFX_IMAGE,
 *     \li pass on the compressed data to the \c GFX_IMAGE, and decode them,
 *     \li and finally display it on some destination.
 *
 *  This user guide will help you with:
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_INIT       "Initializing the \e GFX_IMAGE library".
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE     "Create and configure an image".
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DECOMPRESS "Decode an image".
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO   "Get general information from an image".
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING    "Display an image".
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_ANIMATION  "Manage animated images".
 *
 *
 *  @}
 */
/**
 *  @page GFX_IMAGE_USER_GUIDE_USE_CASE_INIT                GFX_IMAGE library initialization
 *  @{
 *
 *  The \c GFX_IMAGE library should always be initialized before any use of one of the \c GFX_IMAGE \c API functions. \n
 *  Once this initialization has been performed, the user may use the \c GFX_IMAGE library.
 *
 *  @dontinclude test_image.c
 *  @until gfx_image
 *  @skip void test_CodeImg_LiBManagement
 *  @line
 *  @skipline Initialization
 *  @until status
 *  @line
 *  @skipline Always initialize
 *  @until GFX_IMAGE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @}
 */
/**
 *  @page GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE                 Image creation and configuration
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_1
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_1_1
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_1_2
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_2
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_2_1
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_2_2
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_3
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_3_1
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_3_2
 *
 *  @section GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_1            1   GFX_IMAGE memory pool versus GFX_SURFACE contiguous memory
 *
 *  A \c GFX_IMAGE may be created either from the \c GFX_IMAGE memory pool or from the
 *  contiguous memory device. \n
 *  Only images created from the contiguous memory device will be able to be displayed through the ::GFX_BLITTER API. \n
 *  Clut images decoded in original mode are not easily displayed if there are not created from the contiguous memory device.
 *
 *  @subsection GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_1_1       1.1 Creation from the GFX_IMAGE memory pool
 *  @dontinclude test_image.c
 *  @until gfx_image
 *  @skip doxygen marker for myGetImageNonClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_CreateFromMemoryPool
 *  @line
 *  @skipline Creation
 *  @until clutHandle
 *  @line
 *  @skipline Initialize
 *  @until GFX_IMAGE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @subsection GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_1_2       1.2 Creation from the GFX_SURFACE contiguous memory
 *  @dontinclude test_image.c
 *  @until gfx_image
 *  @skip doxygen marker for myGetImageNonClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_CreateFromContiguousMemory
 *  @line
 *  @skipline Creation
 *  @until clutHandle
 *  @line
 *  @skipline Initialize
 *  @until GFX_IMAGE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_2            2   Particular pixel formats
 *
 *  @subsection GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_2_1       2.1 CLUT pixel format
 *  When creating an image in a \c CLUT pixel format, the clut must also be passed on to the image
 *  at creation time. \n
 *  This is done through a ::GFX_CLUT object.
 *
 *  @dontinclude test_image.c
 *  @until gfx_image
 *  @skip doxygen marker for myGetImageClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_ClutImages
 *  @line
 *  @skipline CLUT creation
 *  @until clutHandle
 *  @line
 *  @skipline Initialize
 *  @until GFX_IMAGE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @subsection GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_2_2       2.2 Original mode
 *
 *  The original mode decoding allows images to be decoded either in a preferred pixel format set
 *  at creation time, or in the pixel format of the image.
 *
 *  The preferred pixel format cannot be a \c CLUT pixel format. \n
 *  Only \c CLUT images can be decoded into their own pixel format. The clut of the image can be
 *  retrieved for display through the \c GFX_IMAGE \c API.
 *  See \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_3 "Display an image in original mode" for
 *  more details.
 *
 *  @dontinclude test_image.c
 *  @until gfx_image
 *  @skip doxygen marker for myGetPreferredOriginalPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_OriginalMode
 *  @line
 *  @skipline Original mode creation
 *  @until clutHandle
 *  @line
 *  @skipline Initialize
 *  @until GFX_IMAGE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_3            3 Image configuration
 *
 *  When an image is created, its default configuration can be change \b before its decoding
 *  is started. \n
 *  Configuration elements that can be changed are:
 *     \li the \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_3_1 "size to display the image with",
 *     \li the \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_3_2 "dithering of the image",
 *     \li the \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_2_2 "preferred pixel format" (original mode only).
 *
 *  @subsection GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_3_1       3.1 Image size
 *  @dontinclude test_image.c
 *  @until gfx_image
 *  @skip doxygen marker for myGetImageNonClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip doxygen marker for myGetImageSizeAndDithering
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_Configuration
 *  @line
 *  @skipline Image general configuration
 *  @until doDithering
 *  @line
 *  @skipline Initialize
 *  @until GFX_IMAGE_SetSize
 *  @until SYSTEM_STATUS_IS_OK
 *  @skip GFX_IMAGE_SetDithering
 *  @skip Now the image is created
 *  @until You can pass on
 *  @line (to move to next empty line)
 *  @until until you are done with it
 *  @until GFX_IMAGE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @subsection GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_3_2       3.2 Image dithering
 *
 *  Image dithering may be set to improve the render of an image for \c CLUT
 *  and \c ARGB16 pixel formats, as can be seen with the following pictures.
 *
 *  @image html test_image_dithering.png "With dithering"
 *
 *  @image html test_image_no_dithering.png "Without dithering"
 *
 *  @dontinclude test_image.c
 *  @until gfx_image
 *  @skip doxygen marker for myGetImageNonClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip doxygen marker for myGetImageSizeAndDithering
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_Configuration
 *  @line
 *  @skipline Image general configuration
 *  @until doDithering
 *  @line
 *  @skipline Initialize
 *  @until GFX_IMAGE_GfxCreate
 *  @line SYSTEM_STATUS_IS_OK
 *  @skip Possibly set the dithering flag
 *  @until until you are done with it
 *  @line (to move to next empty line)
 *  @until GFX_IMAGE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @}
 */
/**
 *  @page GFX_IMAGE_USER_GUIDE_USE_CASE_DECOMPRESS             Image decoding
 *
 *  Once an image has been created, the compressed data should be passed onto the \c GFX_IMAGE
 *  object. \n
 *  Compressed data can be passed on in one single buffer or in several buffers.
 *  All buffers must be available for the decoding process until the image is ready to be displayed.
 *  Indeed, some decoding algorithm go back and forth in the data while decoding it. \n
 *  The decoding process can be launched before all the data is available.
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DECOMPRESS_1
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DECOMPRESS_2
 *
 *  @section GFX_IMAGE_USER_GUIDE_USE_CASE_DECOMPRESS_1        1 Single buffer compressed data
 *  @dontinclude test_image.c
 *  @until gfx_image
 *  @skip doxygen marker for myGetImageBufferSingle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip doxygen marker for myReleaseImageBuffer
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetImageNonClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_DecodingSingleBuffer
 *  @line
 *  @skipline Image decoding
 *  @until *imageBuffer
 *  @line
 *  @skipline Initialize
 *  @until myGetImageNonClutPixelFormat
 *  @until SYSTEM_STATUS_IS_OK
 *  @skipline Get the image compressed data
 *  @until myReleaseImageBuffer
 *  @skip doxygen marker
 *  @skip }
 *  @until GFX_IMAGE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_IMAGE_USER_GUIDE_USE_CASE_DECOMPRESS_2        2 Multi buffers compressed data
 *  @dontinclude test_image.c
 *  @until gfx_image
 *  @skip doxygen marker for myGetImageBufferMulti
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip doxygen marker for myReleaseImageBuffer
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetImageNonClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_DecodingMultiBuffer
 *  @line
 *  @skipline Image decoding
 *  @until *imageBuffer
 *  @line
 *  @skipline Initialize
 *  @until myGetImageNonClutPixelFormat
 *  @until SYSTEM_STATUS_IS_OK
 *  @skipline Create the image
 *  @until and you can use the image
 *  @line *
 *  @skip pixelFormat
 *  @line (to move to next empty line)
 *  @until GFX_IMAGE_Destroy
 *  @line }
 *  @skip doxygen marker
 *  @skip }
 *  @until GFX_IMAGE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @}
 */
/**
 *  @page GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO               Image information
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_1
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_2
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_3
 *
 *  @section GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_1          1 Information from compressed image data
 *
 *  Some information can be retrieved from the compressed data of an image before any \c GFX_IMAGE object
 *  has even been created. \n
 *  This information are:
 *      \li the type of the image (GIF, JPEG, MPEG, PNG...),
 *      \li the width of the image,
 *      \li the height of the image.
 *
 *  @dontinclude test_image.c
 *  @until gfx_image
 *  @skip doxygen marker for myGetImageBufferSingle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip doxygen marker for myReleaseImageBuffer
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetImageNonClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_GeneralInformation
 *  @line
 *  @skipline Getting
 *  @until flag
 *  @line
 *  @skipline Initialize
 *  @until myGetImageNonClutPixelFormat
 *  @until SYSTEM_STATUS_IS_OK
 *  @skipline Get the image compressed data
 *  @until GFX_IMAGE_ReadHeader
 *  @until }
 *  @skip GFX_IMAGE_Destroy
 *  @skip }
 *  @line (to move to next empty line)
 *  @until }
 *  @skip doxygen marker
 *  @skip }
 *  @until GFX_IMAGE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_2          2 Information from a decoded image
 *
 *  General information can be retrieved from an image. \n
 *  Some information can be retrieved as soon as the image has been created:
 *      \li the preferred pixel format used for original mode,
 *      \li whether or not the dithering is set,
 *      \li whether or not the image has been created from the contiguous memory,
 *
 *  Some other information can only be retrieved when the image has been decoded:
 *      \li the number of frames,
 *      \li the \ref GFX_IMAGE_Type "type" of the image,
 *      \li the \ref GFX_IMAGE_State "state" of the image,
 *      \li the width of the image,
 *      \li the height of the image.
 *
 *  @dontinclude test_image.c
 *  @until gfx_image
 *  @skip doxygen marker for myGetImageBufferSingle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip doxygen marker for myReleaseImageBuffer
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetImageNonClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_GeneralInformation
 *  @line
 *  @skipline Getting
 *  @until flag
 *  @line
 *  @skipline Initialize
 *  @until myGetImageNonClutPixelFormat
 *  @until SYSTEM_STATUS_IS_OK
 *  @skipline Get the image compressed data
 *  @until SYSTEM_STATUS_IS_OK
 *  @skip Create the image
 *  @until myReleaseImageBuffer
 *  @until }
 *  @skip doxygen marker
 *  @skip }
 *  @until GFX_IMAGE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_3          3 Other information from a decoded image
 *
 *  Further information can be retrieved from an image:
 *      \li Whether or not the image (or one of its frames) is opaque.
 *      \li The coordinates of the image (or of one of its frames).
 *      \li The background color, if defined, of the image (or of one of its frames).
 *      \li The number of transparent colors, if defined, of the image (or of one of its frames).
 *      \li The transparent colors, if defined, of the image (or of one of its frames).
 *      \li The region of the image (or of one of its frames).
 *
 *  @dontinclude test_image.c
 *  @until gfx_image
 *  @skip doxygen marker for myGetImageBufferSingle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip doxygen marker for myReleaseImageBuffer
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetImageClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_FrameInformation
 *  @line
 *  @skipline Getting
 *  @until flag
 *  @line
 *  @skipline Initialize
 *  @until myGetImageClutPixelFormat
 *  @until SYSTEM_STATUS_IS_OK
 *  @skipline Get the image compressed data
 *  @until GFX_IMAGE_GetImageRegion
 *  @until }
 *  @skip }
 *  @until myReleaseImageBuffer
 *  @until }
 *  @skip Release the GFX Clut
 *  @until GFX_IMAGE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @}
 */
/**
 *  @page GFX_IMAGE_USER_GUIDE_USE_CASE_ANIMATION              Animated images
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_ANIMATION_1
 *
 *  @section GFX_IMAGE_USER_GUIDE_USE_CASE_ANIMATION_1         1  Animation descriptors
 *  @dontinclude test_image.c
 *  @until gfx_image
 *  @skip doxygen marker for myGetImageBufferSingle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip doxygen marker for myReleaseImageBuffer
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetImageNonClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_Animation
 *  @line
 *  @skipline Image animation
 *  @until flag
 *  @line
 *  @skipline Initialize
 *  @until myGetImageNonClutPixelFormat
 *  @until SYSTEM_STATUS_IS_OK
 *  @skipline Get the image compressed data
 *  @until myReleaseImageBuffer
 *  @until }
 *  @skip doxygen marker
 *  @skip }
 *  @until GFX_IMAGE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @}
 */
/**
 *  @page GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING                Image display
 *
 *  When displaying an image, the following considerations should be kept in mind:
 *     \li Images may have non zero coordinates (x,y) as in animated images.
 *     \li Images may have to be displayed at non zero coordinates (xDst, yDst).
 *     \li Images may have some transparent pixels that should not de displayed, even
 *         when the pixel format in which the image has been decoded does not support
 *         transparency.
 *     \li Images should not be displayed beyond the limits of the destination surface.
 *     \li Images can be created from the GFX_IMAGE memory pool or from the GFX_SURFACE
 *         contiguous memory.
 *         See \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_1 "memory pool versus contiguous memory".
 *     \li The actual pixel format of the decoded data depends on the pixel format
 *         specified when the image has been created and configured.
 *     \li For images created in original mode, the actual pixel format of the decoded
 *         data is not known until the decoding has been launched and the image analysed.
 *         If the image is a \c CLUT image, the decoded data cannot be correctly rendered
 *         without the clut of the image.
 *
 *  \n
 *
 *  So in order to display an image, the following steps must be followed:
 *     \li Get the dimension of the destination surface.
 *     \li Get the destination coordinates (xDst, yDst) where to display the image.
 *     \li \ref GFX_IMAGE_GetImageCoordinates "Get the coordinates (x,y) and the dimensions" of the image.
 *     \li \ref GFX_IMAGE_GetImageRegion "Get the region of the non fully transparent pixels" of the image.
 *     \li Compute the region of the image that fits within the destination surface.
 *     \li Display the image with the computed region.
 *
 *  Though creating an image in a \c CLUT pixel format is slightly different from creating
 *  an image in an \c ARGB pixel format, there is no difference in the way these two kind of
 *  images are displayed.
 *
 *  \n
 *
 *  Images that have been created from the \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_1_1 "GFX_IMAGE memory pool"
 *  can be displayed with any of the following methods:
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_1_1 "Display an image with GFX_PAINTER_DrawImage"
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_1_2 "Display an image with GFX_PAINTER_DrawBitmap"
 *
 *  Images that have been created from the \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_1_2 "GFX_SURFACE contiguous memory"
 *  can be displayed with any of the following methods:
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_2_1 "Display an image with GFX_PAINTER_DrawImage"
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_2_2 "Display an image with GFX_PAINTER_DrawBitmap"
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_2_3 "Display an image with GFX_PAINTER_DrawSurface"
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_2_4 "Display an image with GFX_BLITTER_CopyRegion"
 *
 *  If the pixel format of the decoded data is not the same as the pixel format of the destination,
 *  a conversion has to be performed. \n
 *  Currently, the only way to perform that conversion is to copy the decoded data of the image to
 *  the destination with the \ref GFX_BLITTER_CopyRegion "GFX blitter", if the CDI blitter supports
 *  the operation between the two pixel formats. \n
 *  This also assumes that the decoded data can be passed on to the blitter, that is, that the image
 *  has been created from the \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_1_2 "GFX_SURFACE contiguous memory".
 *
 *  Hence, images that have been created in \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_2_2 "original mode"
 *  can be displayed the following method:
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_3_1 "Display an image with GFX_BLITTER_CopyRegion"
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_1
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_1_1
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_1_2
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_2
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_2_1
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_2_2
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_2_3
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_2_4
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_3
 *     \li \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_3_1
 *
 *  @section GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_1           1   Images created in the GFX_IMAGE memory pool
 *  @subsection GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_1_1      1.1 Display an image with GFX_PAINTER_DrawImage
 *  @dontinclude test_image.c
 *  @until gfx_image
 *  @skip doxygen marker for myGetDstPainter
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPainter;
 *  @until }
 *  @skip doxygen marker for myGetImageBufferSingle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip doxygen marker for myReleaseImageBuffer
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetImageNonClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_MemoryPoolDisplay
 *  @line
 *  @skipline Display
 *  @until painterDst
 *  @line
 *  @skipline Initialize
 *  @until myGetImageNonClutPixelFormat
 *  @until SYSTEM_STATUS_IS_OK
 *  @skipline Get the image compressed data
 *  @until This will always be 1
 *  @line *
 *  @skipline count = 0UL
 *  @until imageRegion != NULL
 *  @until Translate back the image region
 *  @until }
 *  @skip doxygen marker
 *  @line (to move to next empty line)
 *  @until GFX_REGION_Destroy
 *  @until }
 *  @until }
 *  @until }
 *  @until }
 *  @skipline }
 *  @skipline }
 *  @until myReleaseImageBuffer
 *  @until }
 *  @skip doxygen marker
 *  @line }
 *  @until GFX_REGION_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @subsection GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_1_2      1.2 Display an image with GFX_PAINTER_DrawBitmap
 *  @dontinclude test_image.c
 *  @until gfx_image
 *  @skip doxygen marker for myGetDstPainter
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPainter;
 *  @until }
 *  @skip doxygen marker for myGetImageBufferSingle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip doxygen marker for myReleaseImageBuffer
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetImageNonClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_MemoryPoolDisplay
 *  @line
 *  @skipline Display
 *  @until painterDst
 *  @line
 *  @skipline Initialize
 *  @until myGetImageNonClutPixelFormat
 *  @until SYSTEM_STATUS_IS_OK
 *  @skipline Get the image compressed data
 *  @until This will always be 1
 *  @line *
 *  @skipline count = 0UL
 *  @until imageRegion != NULL
 *  @skip Translate back the image region
 *  @skipline Get the painter
 *  @until Translate back the image region
 *  @until }
 *  @until }
 *  @skipline }
 *  @until GFX_REGION_Destroy
 *  @until }
 *  @until }
 *  @until }
 *  @until }
 *  @skipline }
 *  @skipline }
 *  @until myReleaseImageBuffer
 *  @until }
 *  @skip doxygen marker
 *  @line }
 *  @until GFX_REGION_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_2           2   Images created in the GFX_SURFACE contiguous memory
 *  @subsection GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_2_1      2.1 Display an image with GFX_PAINTER_DrawImage
 *  @dontinclude test_image.c
 *  @until gfx_blitter
 *  @skip doxygen marker for myGetDstPainter
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPainter;
 *  @until }
 *  @skip doxygen marker for myGetImageBufferSingle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip doxygen marker for myReleaseImageBuffer
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetImageNonClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_ContiguousMemoryDisplay
 *  @line
 *  @skipline Display
 *  @until painterDst
 *  @line
 *  @skipline Initialize
 *  @until myGetImageNonClutPixelFormat
 *  @until SYSTEM_STATUS_IS_OK
 *  @skipline Get the image compressed data
 *  @until This will always be 1
 *  @line *
 *  @skipline count = 0UL
 *  @until imageRegion != NULL
 *  @until Translate back the image region
 *  @until }
 *  @skip doxygen marker
 *  @line (to move to next empty line)
 *  @until GFX_REGION_Destroy
 *  @until }
 *  @until }
 *  @until }
 *  @until }
 *  @skipline }
 *  @skipline }
 *  @until myReleaseImageBuffer
 *  @until }
 *  @skip doxygen marker
 *  @line }
 *  @until GFX_REGION_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @subsection GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_2_2      2.2 Display an image with GFX_PAINTER_DrawBitmap
 *  @dontinclude test_image.c
 *  @until gfx_blitter
 *  @skip doxygen marker for myGetDstPainter
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPainter;
 *  @until }
 *  @skip doxygen marker for myGetImageBufferSingle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip doxygen marker for myReleaseImageBuffer
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetImageNonClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_ContiguousMemoryDisplay
 *  @line
 *  @skipline Display
 *  @until painterDst
 *  @line
 *  @skipline Initialize
 *  @until myGetImageNonClutPixelFormat
 *  @until SYSTEM_STATUS_IS_OK
 *  @skipline Get the image compressed data
 *  @until This will always be 1
 *  @line *
 *  @skipline count = 0UL
 *  @until imageRegion != NULL
 *  @skip Translate back the image region
 *  @skipline Get a painter
 *  @until Translate back the image region
 *  @until }
 *  @until }
 *  @skip doxygen marker
 *  @skipline }
 *  @until GFX_REGION_Destroy
 *  @until }
 *  @until }
 *  @until }
 *  @until }
 *  @skipline }
 *  @skipline }
 *  @until myReleaseImageBuffer
 *  @until }
 *  @skip doxygen marker
 *  @line }
 *  @until GFX_REGION_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }

 *
 *  @subsection GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_2_3      2.3 Display an image with GFX_PAINTER_DrawSurface
 *  @dontinclude test_image.c
 *  @until gfx_blitter
 *  @skip doxygen marker for myGetDstPainter
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPainter;
 *  @until }
 *  @skip doxygen marker for myGetImageBufferSingle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip doxygen marker for myReleaseImageBuffer
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetImageNonClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_ContiguousMemoryDisplay
 *  @line
 *  @skipline Display
 *  @until painterDst
 *  @line
 *  @skipline Initialize
 *  @until myGetImageNonClutPixelFormat
 *  @until SYSTEM_STATUS_IS_OK
 *  @skipline Get the image compressed data
 *  @until This will always be 1
 *  @line *
 *  @skipline count = 0UL
 *  @until imageRegion != NULL
 *  @skipline Get the image GFX_SURFACE
 *  @until Translate back the image region
 *  @until }
 *  @until }
 *  @skip doxygen marker
 *  @line (to move to next empty line)
 *  @until GFX_REGION_Destroy
 *  @until }
 *  @until }
 *  @until }
 *  @until }
 *  @skipline }
 *  @skipline }
 *  @until myReleaseImageBuffer
 *  @until }
 *  @skip doxygen marker
 *  @line }
 *  @until GFX_REGION_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }

 *
 *  @subsection GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_2_4      2.4 Display an image with GFX_BLITTER_CopyRegion
 *  @dontinclude test_image.c
 *  @until gfx_blitter
 *  @skip doxygen marker for myGetDstPainter
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPainter;
 *  @until }
 *  @skip doxygen marker for myGetImageBufferSingle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip doxygen marker for myReleaseImageBuffer
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetImageNonClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_ContiguousMemoryDisplay
 *  @line
 *  @skipline Display
 *  @until painterDst
 *  @line
 *  @skipline Initialize
 *  @until myGetImageNonClutPixelFormat
 *  @until SYSTEM_STATUS_IS_OK
 *  @skipline Get the image compressed data
 *  @until This will always be 1
 *  @line *
 *  @skipline count = 0UL
 *  @until imageRegion != NULL
 *  @skipline Get the image GFX_SURFACE
 *  @until The surface is valid throughout
 *  @line *
 *  @skipline Through the GFX_BLITTER API
 *  @until Translate back the image region
 *  @until }
 *  @until }
 *  @skip doxygen marker
 *  @line (to move to next empty line)
 *  @until GFX_REGION_Destroy
 *  @until }
 *  @until }
 *  @until }
 *  @until }
 *  @skipline }
 *  @skipline }
 *  @until myReleaseImageBuffer
 *  @until }
 *  @skip doxygen marker
 *  @line }
 *  @until GFX_REGION_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_3           3   Image created in original mode
 *  @subsection GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_3_1      3.1 Display an image with GFX_BLITTER_CopyRegion
 *  @dontinclude test_image.c
 *  @until gfx_blitter
 *  @skip doxygen marker for myGetDstPainter
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPainter;
 *  @until }
 *  @skip doxygen marker for myGetImageBufferSingle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip doxygen marker for myReleaseImageBuffer
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetImageNonClutPixelFormat
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeImg_ContiguousMemoryOriginalModeDisplay
 *  @line
 *  @skipline Display
 *  @until painterDst
 *  @line
 *  @skipline Initialize
 *  @until GFX_CLUT_HANDLE_INVALID
 *  @skipline Get the image compressed data
 *  @until GFX_IMAGE_GetImagePixelFormat
 *  @until SYSTEM_STATUS_IS_OK
 *  @skipline count = 0UL
 *  @until imageRegion != NULL
 *  @skipline Get the image GFX_SURFACE
 *  @until The surface is valid throughout
 *  @line *
 *  @skipline Through the GFX_BLITTER API
 *  @until Translate back the image region
 *  @until }
 *  @until }
 *  @skip doxygen marker
 *  @line (to move to next empty line)
 *  @until GFX_REGION_Destroy
 *  @until }
 *  @until }
 *  @until }
 *  @skipline }
 *  @skipline }
 *  @until myReleaseImageBuffer
 *  @until }
 *  @skip doxygen marker
 *  @line }
 *  @until GFX_REGION_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 * @}
 */


/**
 *  @addtogroup GFX_IMAGE
 *  @{
 *
 * The \c GFX_IMAGE interface allows applications to decompress various image file
 * formats (PNG, ICON, JPEG, GIF, MPEG) into memory usable for drawings.
 *
 * The interface allows image resizing and dithering and may generate region from
 * images. New size and dithering flag must be set before any compressed data is
 * decompressed.
 * During decompression, a colour conversion can also be applied.
 * Compressed data may come little by little.
 *
 * The interface uses dedicated external libraries to decompress the image files.
 *
 * Main operations are:
 *   \li \ref GFX_IMAGE_Init "Init" and \ref GFX_IMAGE_Term "Term" an image library.
 *   \li \ref GFX_IMAGE_GfxCreate "Create" and \ref GFX_IMAGE_Destroy "Destroy" an image.
 *   \li \ref GFX_IMAGE_GfxCreateFromContinuousMemory "Create an image in blittable memory".
 *   \li \ref GFX_IMAGE_Create "CreateImage" Create an image in a standard memory.
 *   \li \ref GFX_IMAGE_CreateFromContinuousMemory "CreateImageFromContinuousMemory" Create an image from continuous memory.
 *   \li \ref GFX_IMAGE_IsCreatedFromContinuousMemory "Test whether or not the image has been created in blittable memory".
 *   \li \ref GFX_IMAGE_IsDithering "Get" and \ref GFX_IMAGE_SetDithering "Set" the dithering flag of an image.
 *   \li \ref GFX_IMAGE_GetPixelFormatAll "Get" and \ref GFX_IMAGE_SetPixelFormatAll "Set" the preferred pixel format of an non clut image decoded with GFX_PIXEL_FORMAT_ALL.
 *   \li \ref GFX_IMAGE_SetSize "Set the size" of an image.
 *   \li \ref GFX_IMAGE_AddData "Add and decompress compressed data" to an image.
 *   \li \ref GFX_IMAGE_Resume "Resume the decompression" of an image.
 *   \li \ref GFX_IMAGE_Stop "Stop the decompression" of an image.
 *   \li \ref GFX_IMAGE_ReadHeader "Get the type and dimensions" of an image.
 *   \li \ref GFX_IMAGE_GetType "Get the type" of an image.
 *   \li \ref GFX_IMAGE_GetState "Get the decompression state" of an image.
 *   \li \ref GFX_IMAGE_IsAnimated "Test whether or not an image is animated".
 *   \li \ref GFX_IMAGE_GetNbImage "Get the number of frames" of an image.
 *   \li \ref GFX_IMAGE_GetImageRegion "Get the region" of a frame of an image.
 *   \li \ref GFX_IMAGE_GetData "Get the data" of a frame of an image.
 *   \li \ref GFX_IMAGE_GetGFX_Surface "Get the GFX_SURFACE" of a frame of an image.
 *   \li \ref GFX_IMAGE_GetAnimationDescription "Get the animation descriptor" of an image.
 *   \li \ref GFX_IMAGE_GetBackgroundColor "Get the background colour" of a frame of an image.
 *   \li \ref GFX_IMAGE_GetGFX_Clut "Get the GFX_Clut" of a frame of an image.
 *   \li \ref GFX_IMAGE_GetImageCoordinates "Get the coordinates" of a frame of an image.
 *   \li \ref GFX_IMAGE_GetImagePixelFormat "Get the pixel format" of a frame of an image.
 *   \li \ref GFX_IMAGE_GetSize "Get the size" of a frame of an image.
 *   \li \ref GFX_IMAGE_GetMemorySize "Get the memory size" of an image.
 *   \li \ref GFX_IMAGE_IsImageOpaque "Test whether or not an image is fully opaque".
 *   \li \ref GFX_IMAGE_GetNbTransparentColors "Number Of Transparent color" from decompressed image.
 *   \li \ref GFX_IMAGE_GetTransparentColors "Transparent colors" of decompressed image.
 *   \li \ref GFX_IMAGE_SetData "SetData" Provide a Bitmap buffer where the image is decoded into
 *
 * Code examples of these operations are given in the \ref GFX_IMAGE_USER_GUIDE "user guide".
 */


/**
 * @name Component return codes
 * @{
 */
#define GFX_IMAGE_STATUS_OK                      SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_IMAGE_IF_ID, SEVERITY_NONE,   0)                               /*!< @brief No error */
#define GFX_IMAGE_STATUS_ALLOCATION_FAILED       SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_IMAGE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_MEMORY)               /*!< @brief \ref GFX_STATUS_MEMORY "Allocation Failed" */
#define GFX_IMAGE_STATUS_ALREADY_REGISTERED      SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_IMAGE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_ALREADY_REGISTERED)   /*!< @brief \ref GFX_STATUS_ALREADY_REGISTERED "Already registered" */
#define GFX_IMAGE_STATUS_BAD_ARGUMENT            SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_IMAGE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_ARGUMENT)         /*!< @brief \ref GFX_STATUS_BAD_ARGUMENT "Bad argument" */
#define GFX_IMAGE_STATUS_BAD_INIT                SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_IMAGE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_INIT)             /*!< @brief \ref GFX_STATUS_BAD_INIT "Bad initialization" */
#define GFX_IMAGE_STATUS_BAD_PIXELFORMAT         SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_IMAGE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_PIXELFORMAT)      /*!< @brief \ref GFX_STATUS_BAD_PIXELFORMAT "Bad pixel format" */
#define GFX_IMAGE_STATUS_BAD_STATE               SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_IMAGE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_STATE)            /*!< @brief \ref GFX_STATUS_BAD_STATE "Bad state" */
#define GFX_IMAGE_STATUS_DECOMPRESSION_ERROR     SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_IMAGE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_DECOMPRESSION_ERROR)  /*!< @brief \ref GFX_STATUS_DECOMPRESSION_ERROR "Decompression error" */
#define GFX_IMAGE_STATUS_INTERNAL                SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_IMAGE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_INTERNAL)             /*!< @brief \ref GFX_STATUS_INTERNAL "Internal" */
#define GFX_IMAGE_STATUS_INVALID_FORMAT          SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_IMAGE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_INVALID_FORMAT)       /*!< @brief \ref GFX_STATUS_INVALID_FORMAT "Invalid image format" */
#define GFX_IMAGE_STATUS_NOT_ENOUGH_DATA         SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_IMAGE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_ENOUGH_DATA)      /*!< @brief \ref GFX_STATUS_NOT_ENOUGH_DATA "Not enough data" */
#define GFX_IMAGE_STATUS_NOT_FOUND               SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_IMAGE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_FOUND)            /*!< @brief \ref GFX_STATUS_NOT_FOUND "Not found" */
#define GFX_IMAGE_STATUS_NULL_POINTER            SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_IMAGE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NULL_POINTER)         /*!< @brief \ref GFX_STATUS_NULL_POINTER "NULL pointer" */
#define GFX_IMAGE_STATUS_TOO_MANY_DECODERS       SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_IMAGE_IF_ID, SEVERITY_SEVERE, 31)                              /*!< @brief Too many image decoders */
#define GFX_IMAGE_STATUS_TOO_MANY_IMAGES         SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_IMAGE_IF_ID, SEVERITY_SEVERE, 32)                              /*!< @brief Too many images */
#define GFX_IMAGE_STATUS_UNSUPPORTED_FEATURE     SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_IMAGE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_SUPPORTED)        /*!< @brief \ref GFX_STATUS_NOT_SUPPORTED "Unsupported feature" */

/** @} */


#define GFX_IMAGE_ALL_IMAGES         0xFFFFU            /*!< @brief Special value of index to select all frames of an image */


#define GFX_IMAGE_FULL_OPAQUE        0xFFU              /*!< @brief Value of the alpha channel for full opacity */
#define GFX_IMAGE_OPAQUE_LIMIT       0xFFU              /*!< @brief Threshold value of the alpha channel above which the channel is considered to be full opaque */
#define GFX_IMAGE_FULL_TRANSPARENT   0U                 /*!< @brief Value of the alpha channel for full transparency */

#define GFX_IMAGE_NO_DELAY           ((uint32_t)(-1))   /*!< @brief Value of ::GFX_IMAGE_AnimationDesc.delay for infinite delay */
#define GFX_IMAGE_NO_LOOP            (-1)               /*!< @brief Animation is to be played once */



/** @brief An image.
 */
typedef struct GFX_IMAGE_ImageTag *GFX_IMAGE_Image;


/**
 * @brief Image internal decompression state
 *
 */
typedef enum GFX_IMAGE_StateTag
  {
    GFX_IMAGE_StateUNDEF = 0,
    GFX_IMAGE_StateNotStarted,       /*!< @brief Image decompression is not started yet */
    GFX_IMAGE_StateWaitingForHeader, /*!< @brief Decompression has been started, but there is not enough
                                          data to read the image header file */
    GFX_IMAGE_StateDecompressHeader, /*!< @brief Image decompression has started: header is being decompressed */
    GFX_IMAGE_StateWaitingForData,   /*!< @brief Decompression has been started, but is not complete.
                                          Header has been read (image type and size is available */
    GFX_IMAGE_StateDecompressData,   /*!< @brief Image decompression has started: data is being decompressed */
    GFX_IMAGE_StateAvailable,        /*!< @brief Decompression is over with success */
    GFX_IMAGE_StateError,            /*!< @brief Error during decompression */
    GFX_IMAGE_StateLastValue
  } GFX_IMAGE_State;


/** @brief Structure of the animation table.
 */
typedef enum GFX_IMAGE_AnimTypeTag {
  GFX_IMAGE_AnimTypeUNDEF = 0,
  GFX_IMAGE_AnimTypeGifText,         /*!< @brief Text animation */
  GFX_IMAGE_AnimTypePicture,         /*!< @brief Picture animation */
  GFX_IMAGE_AnimTypeLastValue
} GFX_IMAGE_AnimType;


/** @brief Disposal method.
 *  Indicates the way in which the graphic is to be treated after being displayed.
 */
typedef enum GFX_IMAGE_DisposalMethodTag {
  GFX_IMAGE_DisposalMethodUNDEF = 0,
  GFX_IMAGE_DisposalMethodNoVisual,    /*!< @brief No disposal specified: the decoder is not required to take any action */
  GFX_IMAGE_DisposalMethodKeep,        /*!< @brief Do not dispose: the graphic is to be left in place */
  GFX_IMAGE_DisposalMethodBackground,  /*!< @brief Restore to background color: the area used by the
                                        *          graphic must be restored to the background color */
  GFX_IMAGE_DisposalMethodPrevious,    /*!< @brief Restore to previous: the decoder is required to
                                        *          restore the area overwritten by the graphic with
                                        *          what was there prior to rendering the graphic */
  GFX_IMAGE_DisposalMethodLastValue
} GFX_IMAGE_DisposalMethod;


/** @brief Description of one element of an animation
 */
typedef struct GFX_IMAGE_AnimationDescTag {
  uint16_t                  elementId;                /*!< @brief The id of the visual element (the image index when the element type is ::GFX_IMAGE_AnimTypePicture) */
  GFX_IMAGE_AnimType        type;                     /*!< @brief Nature of the visual element */
  int16_t                   x;                        /*!< @brief X coordinate of the visual element in the display */
  int16_t                   y;                        /*!< @brief Y coordinate of the visual element in the display */
  uint16_t                  width;                    /*!< @brief Width of the visual element */
  uint16_t                  height;                   /*!< @brief Height of the visual element */
  int32_t                   delay;                    /*!< @brief Delay time (in 1/1OOth seconde) before the next visual element */
  uint32_t                  background;               /*!< @brief Index of the background color or its RGB values */
  bool                      isBackgroundTransparent;  /*!< @brief \c true if the background color is to be considered as a transparent color, false otherwise */
  GFX_IMAGE_DisposalMethod  disposalMethod;           /*!< @brief The disposal method of the visual element */
  bool                      isUserInput;              /*!< @brief \c true if a user input is expected before next visual element (within the timer delay if any) */
} GFX_IMAGE_AnimationDesc;


/**
 * @brief Image type
 *
 */
typedef enum GFX_IMAGE_Type {
  GFX_IMAGE_TypeUNDEF = 0,
  GFX_IMAGE_TypePng,         /*!< @brief Image is a PNG image */
  GFX_IMAGE_TypeGif,         /*!< @brief Image is a Gif image */
  GFX_IMAGE_TypeJpeg,        /*!< @brief Image is a JPEG image */
  GFX_IMAGE_TypeMpeg,        /*!< @brief Image is a MPEG I-Frame image */
  GFX_IMAGE_TypeIcon,        /*!< @brief Image is a Icon image */
  GFX_IMAGE_TypeLastValue
} GFX_IMAGE_Type;


/******************************************************************************/
/*                               Public API                                   */
/******************************************************************************/
/**
 * @brief Add some data to an image.
 *
 * @param[in] anImage    A valid image. Must be non \e NULL.
 * @param[in] anAddress  The address of a block of memory holding some of the compressed data of the image. Must be non \e NULL.
 * @param[in] aLength    The number of bytes of the data pointed to by \a anAddress. Must not be equal to \e 0.
 *
 * @retval ::GFX_IMAGE_STATUS_OK                OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER      KO. \a anImage or \a anAddress is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_BAD_ARGUMENT      KO. \a aLength is equal to \e 0.
 * @retval ::GFX_IMAGE_STATUS_ALLOCATION_FAILED KO. There is no more memory.
 * @retval Other                                KO. A ::SYSTEM_STATUS image decoder specific error.
 *
 * @warning
 *    The data passed on to the image throuch \a anAddress must remain available
 *    throughout the decompression process. It should not be freed before the
 *    decompression is finished (either in error or not).
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DECOMPRESS "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_AddData (GFX_IMAGE_Image anImage, uint8_t *anAddress, uint32_t aLength);


/**
 * @brief Create a new image in standard memory.
 *
 * If \a aPixelFormat is set to ::GFX_PIXEL_FORMAT_ALL, the image will be decompressed
 * with its own encoded pixel format, that is, it will be decoded either into a CLUT
 * pixel format or into the preferred pixel format of the image set with GFX_IMAGE_SetPixelFormatAll().
 * The actual pixel format of the image can be retrieved with GFX_IMAGE_GetImagePixelFormat()
 * once the image has been decoded.
 *
 * @param[in]     aPixelFormat    A valid supported pixel format. Supported pixel formats are:
 *                                   \li ::GFX_PIXEL_FORMAT_ALL
 *                                   \li ::GFX_PIXEL_FORMAT_Y4UV2_PLANAR
 *                                   \li ::GFX_PIXEL_FORMAT_CbYCrY_8888
 *                                   \li ::GFX_PIXEL_FORMAT_RGB16_565
 *                                   \li ::GFX_PIXEL_FORMAT_ARGB32_8888_PREMULT
 *                                   \li ::GFX_PIXEL_FORMAT_ARGB32_8888
 *                                   \li ::GFX_PIXEL_FORMAT_ABGR32_8888_PREMULT
 *                                   \li ::GFX_PIXEL_FORMAT_ABGR32_8888
 *                                   \li ::GFX_PIXEL_FORMAT_ARGB16_4444_PREMULT
 *                                   \li ::GFX_PIXEL_FORMAT_ARGB16_4444
 *                                   \li ::GFX_PIXEL_FORMAT_CLUT8
 * @param[in]     aClutHandle     A ::GFX_CLUT_ClutHandle. Must be non \e ::GFX_CLUT_HANDLE_INVALID
 *                                for pixel format ::GFX_PIXEL_FORMAT_CLUT8, and \e ::GFX_CLUT_HANDLE_INVALID
 *                                for all other pixel formats.
 * @param[in,out] anImage         A pointer to a ::GFX_IMAGE_Image. Must not be \e NULL. Used to return the image.
 *
 * @retval ::GFX_IMAGE_STATUS_OK                OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER      KO. \a anImage is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_BAD_ARGUMENT      KO. \a aClutHandle is not equal to ::GFX_CLUT_HANDLE_INVALID and
 *                                                  \a aPixelFormat is different from ::GFX_PIXEL_FORMAT_CLUT8,
 *                                                  or \a aClut is equal to ::GFX_CLUT_HANDLE_INVALID and \a aPixelFormat
 *                                                  is equal to ::GFX_PIXEL_FORMAT_CLUT8, or \a aPixelFormat is not supported.
 * @retval ::GFX_IMAGE_STATUS_ALLOCATION_FAILED KO. There is no more memory.
 * @retval ::GFX_IMAGE_STATUS_BAD_INIT          KO. Internal data are not initialized. see GFX_IMAGE_Init().
 * @retval Other                                KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa GFX_IMAGE_Destroy(), GFX_IMAGE_GfxCreateFromContinuousMemory(), GFX_IMAGE_IsCreatedFromContinuousMemory(),
 *     \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_GfxCreate (GFX_PixelFormat aPixelFormat, GFX_CLUT_ClutHandle aClutHandle, GFX_IMAGE_Image *anImage);


/**
 * @brief Create a new image in continuous memory.
 *
 * If \a aPixelFormat is set to ::GFX_PIXEL_FORMAT_ALL, the image will be decompressed
 * with its own encoded pixel format.
 * The actual pixel format of the image can be retrieved with GFX_IMAGE_GetImagePixelFormat()
 * once the image has been decoded.
 *
 * @param[in]     aPixelFormat    A valid supported pixel format. Supported pixel formats are:
 *                                   \li ::GFX_PIXEL_FORMAT_ALL
 *                                   \li ::GFX_PIXEL_FORMAT_Y4UV2_PLANAR
 *                                   \li ::GFX_PIXEL_FORMAT_CbYCrY_8888
 *                                   \li ::GFX_PIXEL_FORMAT_RGB16_565
 *                                   \li ::GFX_PIXEL_FORMAT_ARGB32_8888_PREMULT
 *                                   \li ::GFX_PIXEL_FORMAT_ARGB32_8888
 *                                   \li ::GFX_PIXEL_FORMAT_ABGR32_8888_PREMULT
 *                                   \li ::GFX_PIXEL_FORMAT_ABGR32_8888
 *                                   \li ::GFX_PIXEL_FORMAT_ARGB16_4444_PREMULT
 *                                   \li ::GFX_PIXEL_FORMAT_ARGB16_4444
 *                                   \li ::GFX_PIXEL_FORMAT_CLUT8
 * @param[in]     aClutHandle     A ::GFX_CLUT_ClutHandle. Must be non \e ::GFX_CLUT_HANDLE_INVALID
 *                                for pixel format ::GFX_PIXEL_FORMAT_CLUT8, and \e ::GFX_CLUT_HANDLE_INVALID
 *                                for all other pixel formats.
 * @param[in,out] anImage         A pointer to a ::GFX_IMAGE_Image. Must not be \e NULL. Used to return the image.
 *
 * @retval ::GFX_IMAGE_STATUS_OK                OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER      KO. \a anImage is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_BAD_ARGUMENT      KO. \a aClutHandle is not equal to ::GFX_CLUT_HANDLE_INVALID and
 *                                                  \a aPixelFormat is different from ::GFX_PIXEL_FORMAT_CLUT8,
 *                                                  or \a aClut is equal to ::GFX_CLUT_HANDLE_INVALID and \a aPixelFormat
 *                                                  is equal to ::GFX_PIXEL_FORMAT_CLUT8, or \a aPixelFormat is not supported.
 * @retval ::GFX_IMAGE_STATUS_ALLOCATION_FAILED KO. There is no more memory.
 * @retval ::GFX_IMAGE_STATUS_BAD_INIT          KO. Internal data are not initialized. see GFX_IMAGE_Init().
 * @retval Other                                KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa GFX_IMAGE_Destroy(), GFX_IMAGE_GfxCreate(), GFX_IMAGE_IsCreatedFromContinuousMemory(),
 *     \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_GfxCreateFromContinuousMemory (GFX_PixelFormat aPixelFormat, GFX_CLUT_ClutHandle aClutHandle, GFX_IMAGE_Image *anImage);


/**
 * @brief Create a new image in standard memory.
 *
 * The passed clut \a aClut, if non \e NULL, must remain valid until the image is destroyed.
 *
 * If \a aPixelFormat is set to ::GFX_PIXEL_FORMAT_ALL, the image will be decompressed
 * with its own encoded pixel format, that is, it will be decoded either into a CLUT
 * pixel format or into the preferred pixel format of the image set with GFX_IMAGE_SetPixelFormatAll().
 * The actual pixel format of the image can be retrieved with GFX_IMAGE_GetImagePixelFormat()
 * once the image has been decoded.
 *
 * @param[in]     aPixelFormat    A valid supported pixel format. Supported pixel formats are:
 *                                   \li ::GFX_PIXEL_FORMAT_ALL
 *                                   \li ::GFX_PIXEL_FORMAT_Y4UV2_PLANAR
 *                                   \li ::GFX_PIXEL_FORMAT_CbYCrY_8888
 *                                   \li ::GFX_PIXEL_FORMAT_RGB16_565
 *                                   \li ::GFX_PIXEL_FORMAT_ARGB32_8888_PREMULT
 *                                   \li ::GFX_PIXEL_FORMAT_ARGB32_8888
 *                                   \li ::GFX_PIXEL_FORMAT_ABGR32_8888_PREMULT
 *                                   \li ::GFX_PIXEL_FORMAT_ABGR32_8888
 *                                   \li ::GFX_PIXEL_FORMAT_ARGB16_4444_PREMULT
 *                                   \li ::GFX_PIXEL_FORMAT_ARGB16_4444
 *                                   \li ::GFX_PIXEL_FORMAT_CLUT8
 * @param[in]     aClut           A pointer to the clut. Must be non \e NULL for pixel format ::GFX_PIXEL_FORMAT_CLUT8, and \e NULL for all other pixel formats.
 * @param[in]     aClutFormat     The format of the clut \a aClut if non \e NULL, or undefined otherwise.
 * @param[in]     aNbColor        The number of entries in the clut \a aClut.
 * @param[in]     aClutMatcher    A pointer to a ::GFX_CLUTMATCHER_ClutMatcher. Must be non \e NULL if \a aClut is non \e NULL.
 * @param[in,out] anImage         A pointer to a ::GFX_IMAGE_Image. Must not be \e NULL. Used to return the image.
 *
 * @retval ::GFX_IMAGE_STATUS_OK                OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER      KO. \a anImage is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_BAD_ARGUMENT      KO. \a aClut is not \e NULL and \a aPixelFormat is different from ::GFX_PIXEL_FORMAT_CLUT8 or \a aClutFormat is not a valid clut format or \a aClutMatcher is \e NULL,
 *                                                  or \a aClut is \e NULL or \a aNbColor is equal to \e 0 and \a aPixelFormat is equal to ::GFX_PIXEL_FORMAT_CLUT8 or \a aClutFormat is a valid clut format or
 *                                                  \a aClutMatcher is non \e NULL, or \a aPixelFormat is not supported.
 * @retval ::GFX_IMAGE_STATUS_BAD_PIXELFORMAT   KO. \a aPixelFormat is not a valid pixel format or is not supported.
 * @retval ::GFX_IMAGE_STATUS_ALLOCATION_FAILED KO. There is no more memory.
 * @retval ::GFX_IMAGE_STATUS_BAD_INIT          KO. Internal data are not initialized. see GFX_IMAGE_Init().
 * @retval Other                                KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa GFX_IMAGE_Destroy(), GFX_IMAGE_CreateFromContinuousMemory(), GFX_IMAGE_IsCreatedFromContinuousMemory(),
 *     GFX_IMAGE_SetPixelFormatAll()
 *
 * @deprecated
 *  This function should not be called anymore. Use GFX_IMAGE_Create() instead.
 */
extern SYSTEM_STATUS GFX_IMAGE_Create (GFX_PixelFormat aPixelFormat, uint8_t *aClut, GFX_ClutFormat aClutFormat, uint32_t aNbColor, GFX_CLUTMATCHER_ClutMatcher *aClutMatcher, GFX_IMAGE_Image *anImage);


/**
 * @brief Create a new image in continuous memory.
 *
 * The passed clut \a aClut, if non \e NULL, must remain valid until the image is destroyed.
 *
 * If \a aPixelFormat is set to ::GFX_PIXEL_FORMAT_ALL, the image will be decompressed
 * with its own encoded pixel format, that is, it will be decoded either into a CLUT
 * pixel format or into the preferred pixel format of the image set with GFX_IMAGE_SetPixelFormatAll().
 * The actual pixel format of the image can be retrieved with GFX_IMAGE_GetImagePixelFormat()
 * once the image has been decoded.
 *
 * @param[in]     aPixelFormat    A valid pixel format.
 * @param[in]     aClut           A pointer to the clut. Must be non \e NULL for pixel format ::GFX_PIXEL_FORMAT_CLUT8, and \e NULL for all other pixel formats.
 * @param[in]     aClutFormat     The format of the clut \a aClut if non \e NULL, or undefined otherwise.
 * @param[in]     aNbColor        The number of entries in the clut \a aClut.
 * @param[in]     aClutMatcher    A pointer to a ::GFX_CLUTMATCHER_ClutMatcher. Must be non \e NULL if \a aClut is non \e NULL.
 * @param[in,out] anImage         A pointer to a ::GFX_IMAGE_Image. Must not be \e NULL. Used to return the image.
 *
 * @retval ::GFX_IMAGE_STATUS_OK                OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER      KO. \a anImage is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_BAD_ARGUMENT      KO. \a aClut is not \e NULL and \a aPixelFormat is different from ::GFX_PIXEL_FORMAT_CLUT8 or \a aClutFormat is not a valid clut format or \a aClutMatcher is \e NULL,
 *                                                  or \a aClut is \e NULL or \a aNbColor is equal to \e 0 and \a aPixelFormat is equal to ::GFX_PIXEL_FORMAT_CLUT8 or \a aClutFormat is a valid clut format or \a aClutMatcher is non \e NULL.
 * @retval ::GFX_IMAGE_STATUS_BAD_PIXELFORMAT   KO. \a aPixelFormat is not a valid pixel format or is not supported.
 * @retval ::GFX_IMAGE_STATUS_ALLOCATION_FAILED KO. There is no more memory.
 * @retval ::GFX_IMAGE_STATUS_BAD_INIT          KO. Internal data are not initialized. see GFX_IMAGE_Init().
 * @retval Other                                KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa GFX_IMAGE_Destroy(), GFX_IMAGE_Create(), GFX_IMAGE_IsCreatedFromContinuousMemory(), GFX_IMAGE_SetPixelFormatAll()
 *
 * @deprecated
 *  This function should not be called anymore. Use GFX_IMAGE_CreateFromContinuousMemory() instead.
 */
extern SYSTEM_STATUS GFX_IMAGE_CreateFromContinuousMemory (GFX_PixelFormat aPixelFormat, uint8_t *aClut, GFX_ClutFormat aClutFormat, uint32_t aNbColor, GFX_CLUTMATCHER_ClutMatcher *aClutMatcher, GFX_IMAGE_Image *anImage);


/**
 * @brief Destroy an image.
 *
 * @param[in]  anImage       A valid image. Must be non \e NULL.
 *
 * @retval ::GFX_IMAGE_STATUS_OK                OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER      KO. \a anImage is \e NULL.
 * @retval Other                                KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa GFX_IMAGE_GfxCreate(), GFX_IMAGE_GfxIsCreatedFromContinuousMemory(),
 *     \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_Destroy (GFX_IMAGE_Image anImage);


/**
 * @brief Tells whether or not the image has been created from the continuous memory.
 *
 * @param[in]     anImage                         A valid image. Must be non \e NULL.
 * @param[in,out] aIsCreatedFromContinuousMemory  A pointer to a ::bool. Must be non \e NULL.
 *                                                Set to \e true if the image has been created
 *                                                from the continuous memory, set to \e false otherwise.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_IsCreatedFromContinuousMemory (GFX_IMAGE_Image anImage, bool *aIsCreatedFromContinuousMemory);


/**
 * @brief Get the animation descriptor of a decompressed image.
 *
 * Give information on the way to display one serie of images. These
 * information is updated during the decompression.
 *
 * If the returned descriptor is non \e NULL, it must not be modified nor freed by the caller.
 *
 * @param[in]  anImage       A valid image. Must be non \e NULL.
 * @param[out] aNbLoops      A pointer to a ::int32_t. Must be non \e NULL. Used to return the number of loops of the animation. \e 0 means infinite loop.
 * @param[out] aDescription  A pointer to a ::GFX_IMAGE_AnimationDesc. Must be non \e NULL. Used to return the elements of the animation. These elements must not be modified.
 * @param[out] aNbElements   A pointer to a ::uint16_t. Must be non \e NULL. Used to return the actual number of elements in the table \a aDescription.
 *
 * @retval ::GFX_IMAGE_STATUS_OK             OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER   KO. \a anImage, \a aNbLoops, \a aNbElements or \a aDescription is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_INVALID_FORMAT KO. \a anImage's format is invalid.
 * @retval ::GFX_IMAGE_STATUS_BAD_ARGUMENT   KO. Invalid argument.
 * @retval ::GFX_IMAGE_STATUS_BAD_INIT       KO. Image decoder is not initialized.
 * @retval ::GFX_IMAGE_STATUS_BAD_STATE      KO. Invalid state. The specified image cannot be destroyed.
 * @retval Other                             KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_ANIMATION_1 "Code examples"
*/
extern SYSTEM_STATUS GFX_IMAGE_GetAnimationDescription (GFX_IMAGE_Image anImage, int32_t *aNbLoops, GFX_IMAGE_AnimationDesc **aDescription, uint16_t *aNbElements);


/**
 * @brief Get the background color of a decompressed image.
 *
 * @warning Not all image formats support a background color.
 *
 * @param[in]     anImage           A valid image. Must be non \e NULL.
 * @param[in]     anIndex           The index of a (sub)image of an (animated) image, or ::GFX_IMAGE_ALL_IMAGES.
 * @param[in,out] aTransparentFlag  A pointer to a ::bool. Must be non \e NULL. Set to \e true if the
 *                                  background color of the image is to be considered as a transparent color.
 *                                  Set to \e false otherwise.
 * @param[in,out] aBackgroundColor  A pointer to a ::uint32. Must be non \e NULL. Set to the background color of the image.
 *
 * @retval ::GFX_IMAGE_STATUS_OK                  OK.
 * @retval ::GFX_IMAGE_STATUS_INVALID_FORMAT      KO. \a anImage's format is invalid.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER        KO. \a anImage or \a anAnimationFlag or \a aTransparentFlag is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_UNSUPPORTED_FEATURE KO. There is no background color for that image format.
 * @retval Other                                  KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_3 "Code examples"
*/
extern SYSTEM_STATUS GFX_IMAGE_GetBackgroundColor (GFX_IMAGE_Image anImage, uint16_t anIndex, bool *aTransparentFlag, uint32_t *aBackgroundColor);


/**
 * @brief Get the GFX_Clut of an image.
 *
 * @param[in]     anImage      A valid image. Must be non \e NULL.
 * @param[in]     anIndex      The index of a (sub)image of an (animated) image, or ::GFX_IMAGE_ALL_IMAGES.
 * @param[in,out] aClutHandle  A pointer to a ::GFX_CLUT_ClutHandle. Must be non \e NULL. Used to return the GFX_Clut of the image.
 *
 * @retval ::GFX_IMAGE_STATUS_OK              OK.
 * @retval ::GFX_IMAGE_STATUS_BAD_ARGUMENT    KO. \a anIndex is not valid.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER    KO. \a anImage or \a aClutHandle is \e NULL.
 * @retval Other                              KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_3 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_GetGFX_Clut (GFX_IMAGE_Image anImage, uint16_t anIndex, GFX_CLUT_ClutHandle *aClutHandle);


/**
 * @brief Get the clut of an image.
 *
 * @warning The clut returned, if any, may be different (in both its number of entries and
 *          its clut format) from the clut passed when the image was created, if any.
 *
 * @param[in]     anImage      A valid image. Must be non \e NULL.
 * @param[in]     anIndex      The index of a (sub)image of an (animated) image, or ::GFX_IMAGE_ALL_IMAGES.
 * @param[in,out] aClut        A pointer to a const ::uint8_t*. Must be non \e NULL. Used to return the clut of the image.
 * @param[in,out] aClutFormat  A pointer to a ::GFX_ClutFormat. Must be non \e NULL. Used to return the clut format of the clut \a aClut if non \e NULL.
 * @param[in,out] aNbColor     A pointer to a ::uint32_t. Must be non \e NULL. Used to return the number of entries in the returned clut.
 *
 * @retval ::GFX_IMAGE_STATUS_OK              OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER    KO. \a anImage, \a aNbColor, \a aClut or \a aClutFormat is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_BAD_PIXELFORMAT KO. The pixel format of \a anImage is not a clut pixel format.
 * @retval ::GFX_IMAGE_STATUS_INVALID_FORMAT  KO. \a anImage's format is invalid.
 * @retval Other                              KO. A ::SYSTEM_STATUS otherwise.
 *
 * @deprecated
 *  This function should not be called anymore. Use GFX_IMAGE_GetGFX_Clut() instead.
 */
extern SYSTEM_STATUS GFX_IMAGE_GetClut (GFX_IMAGE_Image anImage, uint16_t anIndex, const uint8_t **aClut, GFX_ClutFormat *aClutFormat, uint32_t *aNbColor);


/**
 * @brief Get the number of (sub)images of a (animated) image.
 *
 * If the image is not decompressed, \a aNbImage is set to \e 0 and no error is returned.
 *
 * @param[in]     anImage   A valid image. Must be non \e NULL.
 * @param[in,out] aNbImage  A pointer to a ::uint32_t. Must be non \e NULL. Used to return the number of (sub)images of the image.
 *
 * @retval ::GFX_IMAGE_STATUS_OK           OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER KO. \a anImage or \a aNbImage is \e NULL.
 * @retval Other                           KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_GetNbImage (GFX_IMAGE_Image anImage, uint32_t *aNbImage);


/** @brief Get the coordinates of a decompressed image.
 *
 * @param[in]     anImage  A valid image handle. Must be non \e NULL.
 * @param[in]     anIndex  The index of a particular image within the image \a anImage, or ::GFX_IMAGE_ALL_IMAGES.
 * @param[in,out] aX       A pointer to a ::int16_t. Must be non \e NULL. Used to return the x coordinate in pixel of the decompressed image.
 * @param[in,out] aY       A pointer to a ::int16_t. Must be non \e NULL. Used to return the y coordinate in pixel of the decompressed image.
 * @param[in,out] aWidth   A pointer to a ::uint16_t. Must be non \e NULL. Used to return the width in pixel of the decompressed image.
 * @param[in,out] aHeight  A pointer to a ::uint16_t. Must be non \e NULL. Used to return the width in pixel of the decompressed image.
 *
 * @retval ::GFX_IMAGE_STATUS_NONE          OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER  KO. \a anImage is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_BAD_ARGUMENT  KO. Invalid argument.
 * @retval ::GFX_IMAGE_STATUS_BAD_INIT      KO. Image decoder is not initialized.
 * @retval ::GFX_IMAGE_STATUS_BAD_STATE     KO. Invalid state. The image coordinates of \a anImage cannot be returned.
 * @retval Other                            KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_3 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_GetImageCoordinates (GFX_IMAGE_Image anImage, uint16_t anIndex, int16_t *aX, int16_t *aY, uint16_t *aWidth, uint16_t *aHeight);


/**
 * @brief Get the preferred pixel format of an image.
 *
 * The specified pixel format is only used when the image is not a clut image and
 * when it is to be decoded with its own encoded pixel format (i.e. when it is
 * created with ::GFX_PIXEL_FORMAT_ALL).
 *
 * @param[in]  anImage       A valid image. Must be non \e NULL.
 * @param[out] aPixelFormat  A pointer to a ::GFX_PixelFormat. Must be non \e NULL.
 *                           Used to return the preferred pixel format of the image.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_IMAGE_SetPixelFormatAll(),
 *     \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_GetPixelFormatAll (GFX_IMAGE_Image anImage, GFX_PixelFormat *aPixelFormat);


/**
 * @brief Set the preferred pixel format of an image.
 *
 * The specified pixel format is only used when the image is not a clut image and
 * when it is to be decoded with its own encoded pixel format (i.e. when it is
 * created with ::GFX_PIXEL_FORMAT_ALL).
 *
 * The preferred pixel format of the image must be set before the image is decompressed.
 *
 * @param[in]  anImage       A valid image. Must be non \e NULL.
 * @param[out] aPixelFormat  A valid supported ::GFX_PixelFormat. Supported pixel formats are:
 *                                   \li ::GFX_PIXEL_FORMAT_CbYCrY_8888
 *                                   \li ::GFX_PIXEL_FORMAT_RGB16_565
 *                                   \li ::GFX_PIXEL_FORMAT_ARGB32_8888_PREMULT
 *                                   \li ::GFX_PIXEL_FORMAT_ARGB32_8888
 *                                   \li ::GFX_PIXEL_FORMAT_ABGR32_8888_PREMULT
 *                                   \li ::GFX_PIXEL_FORMAT_ABGR32_8888
 *                                   \li ::GFX_PIXEL_FORMAT_ARGB16_4444_PREMULT
 *                                   \li ::GFX_PIXEL_FORMAT_ARGB16_4444
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_IMAGE_GetPixelFormatAll(),
 *     \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_2_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_SetPixelFormatAll (GFX_IMAGE_Image anImage, GFX_PixelFormat aPixelFormat);


/**
 * @brief Get the pixel format of a decompressed image.
 *
 * @param[in]  anImage       A valid image. Must be non \e NULL.
 * @param[in]  anIndex       The index of a particular image within the image \a anImage, or ::GFX_IMAGE_ALL_IMAGES.
 * @param[out] aPixelFormat  A pointer to a ::GFX_PixelFormat. Must be non \e NULL. Used to return the pixel format of the image.
 *
 * @retval ::GFX_IMAGE_STATUS_NONE         OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER KO. \a anImage or \a aPixelFormat is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_BAD_ARGUMENT KO. Invalid argument.
 * @retval ::GFX_IMAGE_STATUS_BAD_INIT     KO. Image decoder is not initialized.
 * @retval ::GFX_IMAGE_STATUS_BAD_STATE    KO. Invalid state. The pixel format of the image cannot be returned.
 * @retval Other                           KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa GFX_IMAGE_GetPixelFormatAll(),
 *     \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_3 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_GetImagePixelFormat (GFX_IMAGE_Image anImage, uint16_t anIndex, GFX_PixelFormat *aPixelFormat);


/**
 * @brief Get the region of a decompressed image.
 *
 * The region of an image is made up of all the opaque or semi-transparent pixels of the image.
 *
 * It is not available until the image is decompressed.
 *
 * If the image has no fully transparent pixel, the returned region is set to \e NULL.
 *
 * @param[in]  anImage   A valid image. Must be non \e NULL.
 * @param[in]  anIndex   The index of a (sub)image of an (animated) image, or ::GFX_IMAGE_ALL_IMAGES.
 * @param[out] aRegion   A pointer to a ::GFX_REGION_Region. Must be non \e NULL. Used to return the region of the image.
 *
 * @retval ::GFX_IMAGE_STATUS_NONE         OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER KO. \a anImage or \a aPixelFormat is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_BAD_ARGUMENT KO. Invalid argument.
 * @retval ::GFX_IMAGE_STATUS_BAD_INIT     KO. Image decoder is not initialized.
 * @retval ::GFX_IMAGE_STATUS_BAD_STATE    KO. Invalid state. The region of the image cannot be returned.
 * @retval Other                           KO. A ::SYSTEM_STATUS otherwise.
 *
 * @warning
 *     The returned region is a protected attribut of the image and should not be modified or destroyed.
 *     Any change to that region will directly affect the decompressed image.
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_3 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_GetImageRegion (GFX_IMAGE_Image anImage, uint16_t anIndex, GFX_REGION_Region *aRegion);

/**
 * @brief Get a pointer to the internal image data of a decompressed image.
 *
 * Image shall not be modify while using this pointer.
 *
 * If the image has been created in the continuous memory, the returned data is the
 * data returned by GFX_SURFACE_GetData().
 *
 * If the image has several (sub)images, \a anIndex should not be set to ::GFX_IMAGE_ALL_IMAGES,
 * or an error will be returned.
 *
 * @param[in]  anImage         A valid image. Must be non \e NULL.
 * @param[in]  anIndex         The index of a (sub)image of an (animated) image, or ::GFX_IMAGE_ALL_IMAGES.
 * @param[out] aData           A non \e NULL pointer to a ::uint8_t*. Used to return the image internal data.
 * @param[out] aNbBytesPerLine A non \e NULL pointer to a ::uint32_t. Used to return the number of bytes in an image line.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @warning
 *     If non \e NULL, the returned data is the decompressed image and should not be modified
 *     or destroyed.
 *     Any change to this data will directly affect the decompressed image.
 *
 * @warning
 *     Depending on how the image has been created, the returned buffer, if non \e NULL,
 *     is either in standard memory or in continuous memory.
 *
 * @sa GFX_IMAGE_GetGFX_Surface(), GFX_IMAGE_GfxCreate(), GFX_IMAGE_GfxCreateFromContinuousMemory(), GFX_IMAGE_IsCreatedFromContinuousMemory(),
 *     \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_1_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_GetData (GFX_IMAGE_Image anImage, uint16_t anIndex, uint8_t **aData, uint32_t *aNbBytesPerLine);


/**
 * @brief Get the GFX_SURFACE of a decompressed image that have been created in the continuous memory.
 *
 * If the image has not been created in the continuous memory, no error code is returned but the
 * returned surface pointed to by \a aSurface is set to \e NULL.
 *
 * @param[in]  anImage         A valid image. Must be non \e NULL.
 * @param[in]  anIndex         The index of a (sub)image of an (animated) image, or ::GFX_IMAGE_ALL_IMAGES.
 * @param[out] aSurface        A non \e NULL pointer to a ::GFX_SURFACE_Surface. Used to return the GFX_SURFACE of the image \a anImage.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @warning
 *     If non \e NULL, the returned surface should not be modified or destroyed.
 *     Any change to this surface will directly affect the decompressed image.
 *
 * @sa GFX_IMAGE_GetData(), GFX_IMAGE_GfxCreate(), GFX_IMAGE_GfxCreateFromContinuousMemory(), GFX_IMAGE_IsCreatedFromContinuousMemory(),
 *     \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DRAWING_2_3 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_GetGFX_Surface (GFX_IMAGE_Image anImage, uint16_t anIndex, GFX_SURFACE_Surface *aSurface);


/**
 * @brief Get the memory size, in bytes, needed to decompress an image.
 *
 * The amount of memory returned includes temporay buffers that may be needed
 * for the decompression of the image. These buffers, if any, are freed once the
 * image is fully decompressed.
 *
 * @param[in]  anImage   A valid image. Must be non \e NULL.
 * @param[out] aSize     A pointer to a ::uint32_t. Must be non \e NULL. Used to return, in bytes, the memory used by the image.
 *
 * @retval ::GFX_IMAGE_STATUS_NONE         OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER KO. \a anImage or \a aPixelFormat is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_BAD_ARGUMENT KO. Invalid argument.
 * @retval ::GFX_IMAGE_STATUS_BAD_INIT     KO. Image decoder is not initialized.
 * @retval ::GFX_IMAGE_STATUS_BAD_STATE    KO. Invalid state. The specified image cannot be destroyed.
 * @retval Other                           KO. A ::SYSTEM_STATUS otherwise.
 */
extern SYSTEM_STATUS GFX_IMAGE_GetMemorySize (GFX_IMAGE_Image anImage, uint32_t *aSize);


/**
 * @brief Get the decompressed size of an image.
 *
 * @param[in]     anImage   A valid image. Must be non \e NULL.
 * @param[in]     anIndex   The index of a (sub)image of the (animated) image \a anImage, or ::GFX_IMAGE_ALL_IMAGES.
 * @param[in,out] aWidth    A pointer to a ::uint16_t. Must be non \e NULL. Used to return the width in pixel of the decompressed image.
 * @param[in,out] aHeight   A pointer to a ::uint16_t. Must be non \e NULL. Used to return the width in pixel of the decompressed image.
 *
 * @retval ::GFX_IMAGE_STATUS_OK           OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER KO. \a anImage, \a aWidth or \a aHeight is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_BAD_STATE    KO. The size of \a anImage cannot be read in that state of \a anImage.
 * @retval Other                           KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_GetSize (GFX_IMAGE_Image anImage, uint16_t anIndex, uint16_t *aWidth, uint16_t *aHeight);


/**
 * @brief Get the type of an image, with and height of an image from image header.
 *
 * @param[in]  aData        A valid pointer to image compressed data. Must be non \e NULL.
 * @param[in]  aDataSize    The data buffer size. Must be non \e 0.
 * @param[out] anImageType  A pointer to a ::GFX_IMAGE_Type. Must be non \e NULL. Used to return the type of the image.
 * @param[out] aWidth       A pointer to a ::uint16_t. Must be non \e NULL. Used to return the width of the image.
 * @param[out] aHeight      A pointer to a ::uint16_t. Must be non \e NULL. Used to return the height of the image.

 * @retval ::GFX_IMAGE_STATUS_OK           OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER KO. \a anImage or \a aType is \e NULL.
 * @retval Other                           KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_ReadHeader (uint8_t *aData, uint32_t aDataSize, GFX_IMAGE_Type *anImageType, uint16_t *aWidth, uint16_t *aHeight);


/**
 * @brief Get the type of an image.
 *
 * @param[in]     anImage         A valid image. Must be non \e NULL.
 * @param[in,out] anImageType     A pointer to a ::GFX_IMAGE_Type. Must be non \e NULL. Used to return the type of the image.
 *
 * @retval ::GFX_IMAGE_STATUS_OK           OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER KO. \a anImage or \a aType is \e NULL.
 * @retval Other                           KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_GetType (GFX_IMAGE_Image anImage, GFX_IMAGE_Type *anImageType);


/**
 * @brief Get the state of an image.
 *
 * @param[in]     anImage         A valid image. Must be non \e NULL.
 * @param[in,out] anImageState    A pointer to a ::GFX_IMAGE_State. Must be non \e NULL. Used to return the state of the image.
 *
 * @retval ::GFX_IMAGE_STATUS_OK           OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER KO. \a anImage or \a aState is \e NULL.
 * @retval Other                           KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_GetState (GFX_IMAGE_Image anImage, GFX_IMAGE_State *anImageState);


/** @cond PRIVATE_API */
/**
 * @brief Returns the GFX Image version string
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
extern SYSTEM_STATUS GFX_IMAGE_GetVersionString (char *pStaticVersionString);
/** @endcond */ /* PRIVATE_API */


/**
 * @brief Initializes the image managment system.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_IMAGE_Term(), \ref GFX_IMAGE_USER_GUIDE_USE_CASE_INIT "Code examples".
 */
extern SYSTEM_STATUS GFX_IMAGE_Init (void);


/**
 * @brief Get the animation flag of a decompressed image.
 *
 * @param[in]     anImage          A valid image. Must be non \e NULL.
 * @param[in,out] anAnimationFlag  A pointer to a ::bool. Must be non \e NULL. Set to \e false if the image is not animated, set to \e true otherwise.
 *
 * @retval ::GFX_IMAGE_STATUS_OK             OK.
 * @retval ::GFX_IMAGE_STATUS_INVALID_FORMAT KO. \a anImage's format is invalid.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER   KO. \a anImage or \a anAnimationFlag is \e NULL.
 * @retval Other                             KO. A ::SYSTEM_STATUS image decoder specific error.
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_ANIMATION_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_IsAnimated (GFX_IMAGE_Image anImage, bool *anAnimationFlag);


/**
 * @brief Get the dithering flag of an image.
 *
 * @param[in]     anImage         A valid image. Must be non \e NULL.
 * @param[in,out] aDitheringFlag  A pointer to a ::bool. Must be non \e NULL. Set to \e false if the image is not dithered, set to \e true otherwise.
 *
 * @retval ::GFX_IMAGE_STATUS_OK           OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER KO. \a anImage or \a aDitheringFlag is \e NULL.
 * @retval Other                           KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_IsDithering (GFX_IMAGE_Image anImage, bool *aDitheringFlag);


/**
 * @brief Tells whether or not a (sub) image is fully opaque.
 *
 * An image is fully opaque when all its pixels are fully opaque, that is when the image
 * has no transparent or semi-opaque pixel.
 *
 * @param[in]  anImage        A valid image handle. Must be non \e NULL.
 * @param[in]  anIndex        The index of a particular image within the image \a anImage, or ::GFX_IMAGE_ALL_IMAGES.
 * @param[out] aIsImageOpaque A pointer to a ::bool. Must be non \e NULL. Set to \e true is the (sub) image is fully opaque, or set to \e false otherwise.
 *
 * @retval ::GFX_IMAGE_STATUS_NONE            OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER    KO. \a anImage or \a aIsOpaque is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_BAD_ARGUMENT    KO. Invalid argument.
 * @retval ::GFX_IMAGE_STATUS_BAD_INIT        KO. Image decoder is not initialized.
 * @retval ::GFX_IMAGE_STATUS_BAD_STATE       KO. Invalid state. The specified image cannot be destroyed.
 * @retval Other                              KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa GFX_IMAGE_GetNbTransparentColors(), GFX_IMAGE_GetTransparentColors(),
 *     \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_3 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_IsImageOpaque (GFX_IMAGE_Image anImage, uint16_t anIndex, bool *aIsImageOpaque);


/**
 * @brief Get the number of transparent colours of a decompressed image.
 *
 * Some images define one or several colors that should be considered as transparent colors.
 * When decoding the image, GFX would convert these colors to real transparent colors.
 *
 * @param[in]  anImage   A valid image handle. Must be non \e NULL.
 * @param[in]  anIndex   The index of a particular image within the image \a anImage, or ::GFX_IMAGE_ALL_IMAGES.
 * @param[out] aNbColor  A pointer to a ::uint32_t. Must be non \e NULL.
 *                       Set to the number of transparent colours of the (sub) image.
 *
 * @sa GFX_IMAGE_IsImageOpaque(), GFX_IMAGE_GetTransparentColors(),
 *     \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_3 "Code examples"
 *
 * @warning
 * This information is not available for all pixel formats.
 * This information is not available for all types of image.
 */
extern SYSTEM_STATUS GFX_IMAGE_GetNbTransparentColors (GFX_IMAGE_Image anImage, uint16_t anIndex, uint32_t *aNbColor);


/**
 * @brief Get the transparent colours of a decompressed image.
 *
 * Some images define one or several colors that should be considered as transparent colors.
 * When decoding the image, GFX would convert these colors to real transparent colors.
 *
 * @param[in]     anImage     A valid image handle. Must be non \e NULL.
 * @param[in]     anIndex     The index of a particular image within the image \a anImage, or ::GFX_IMAGE_ALL_IMAGES.
 * @param[out]    aColorArray A non \e NULL pointer to an array of ::uint32_t
 *                            where the indexes of the transparent colours is stored.
 * @param[in,out] aNbColor    A non \e NULL pointer to a ::uint32_t where
 *                            the (non \e 0) number of entries of \a aColorArray
 *                            is stored. Used also to return the actual number of
 *                            indexes stored in \a aColorArray.
 *
 * @sa GFX_IMAGE_GetNbTransparentColors(), GFX_IMAGE_IsImageOpaque(),
 *     \ref GFX_IMAGE_USER_GUIDE_USE_CASE_GET_INFO_3 "Code examples"
 *
 * @warning
 * This information is not available for all pixel formats.
 * This information is not available for all types of image.
 */
extern SYSTEM_STATUS GFX_IMAGE_GetTransparentColors (GFX_IMAGE_Image anImage, uint16_t anIndex, uint32_t aColorArray [], uint32_t *aNbColor);


/**
 * @brief Resume the decompression of an image.
 *
 * @param[in] anImage    A valid image. Must be non \e NULL.
 *
 * @retval ::GFX_IMAGE_STATUS_OK                OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER      KO. \a anImage or \a anAddress is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_BAD_ARGUMENT      KO. \a aLength is equal to \e 0.
 * @retval ::GFX_IMAGE_STATUS_ALLOCATION_FAILED KO. There is no more memory.
 * @retval ::GFX_IMAGE_STATUS_BAD_STATE         KO. The request cannot be processed in the current state of the image.
 * @retval ::GFX_IMAGE_STATUS_NOT_ENOUGH_DATA   KO. There is not enough data to decompress the image.
 * @retval ::GFX_IMAGE_STATUS_INVALID_FORMAT    KO. \a anImage's format is invalid.
 * @retval Other                                KO. A ::SYSTEM_STATUS image decoder specific error.
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_DECOMPRESS "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_Resume (GFX_IMAGE_Image anImage);


/**
 * @brief Set the dithering flag of an image.
 *
 * The dithering flag of the image must be set before the image is decompressed.
 *
 * @note
 * The dithering of an image is useless for some pixel formats such as ::GFX_PIXEL_FORMAT_ARGB32_8888.
 *
 * @note
 * The dithering of an image may not be supported by some decoders for some pixel formats.
 *
 * @param[in] anImage         A valid image. Must be non \e NULL.
 * @param[in] aDitheringFlag  \e false if the decoded image should not be dithered, \e true otherwise.
 *
 * @retval ::GFX_IMAGE_STATUS_OK              OK.
 * @retval ::GFX_IMAGE_STATUS_BAD_PIXELFORMAT KO. The dithering is not allowed for the pixel format of the image.
 * @retval ::GFX_IMAGE_STATUS_BAD_STATE       KO. The dithering flag of \a anImage cannot be changed anymore.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER    KO. \a anImage or \a aDitheringFlag is \e NULL.
 * @retval Other                              KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_3_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_SetDithering (GFX_IMAGE_Image anImage, bool aDitheringFlag);


/**
 * @brief Set the decompressed size of an image.
 *
 * The size of the decompressed image must be set before the image is decompressed.
 *
 * If both \a aWidth and \a aHeight are equal to \a 0, the image will be decompressed
 * in its original size.
 *
 * @param[in] anImage   A valid image. Must be non \e NULL.
 * @param[in] aWidth    The width in pixels of the decompressed image. Must be non \e 0 if \a aHeight is non \e 0.
 * @param[in] aHeight   The height in pixels of the decompressed image. Must be non \e 0 if \a aWidth is non \e 0.
 *
 * @retval ::GFX_IMAGE_STATUS_OK           OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER KO. \a anImage is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_BAD_STATE    KO. The size of \a anImage cannot be changed anymore.
 * @retval ::GFX_IMAGE_STATUS_BAD_ARGUMENT KO. \a aWidth or \a aHeight is \e 0, but not both of them.
 * @retval Other                           KO. A ::SYSTEM_STATUS otherwise.
 *
 * @warning
 *   Depending on the pixel format and on the type of image, alignment constraints may apply and
 *   limit the set of valid values of \a aWidth and \a aHeight.
 *
 * @sa \ref GFX_IMAGE_USER_GUIDE_USE_CASE_CREATE_3_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_IMAGE_SetSize (GFX_IMAGE_Image anImage, uint16_t aWidth, uint16_t aHeight);

/**
 * @brief Provide a Bitmap buffer where the image is decoded into
 *
 * GFX will start directly using the buffer so it must be ensured that the buffer is allocated from memory pool or
 * created in the continous memory depending on the case and the pixel format is also taken into account.
 *
 * Also the buffer must be memset to 0 if it is allocated statically.
 * 
 * If a buffer is set then GFX_Resume will decode the data into this buffer, otherwise it would allocate a buffer and 
 * decode into it.
 * 
 * @param[in]  anImage         A valid image. Must be non \e NULL.
 * @param[out] aData           A non \e NULL pointer to a ::uint8_t. Used to decode the image data into.
 * @param[out] aNbBytesPerLine The number of bytes in an image line.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 */
extern SYSTEM_STATUS GFX_IMAGE_SetData (GFX_IMAGE_Image anImage, uint8_t *aData, uint32_t   nbBytesPerLine);



/**
 * @brief Stop the decompression of an image.
 *
 * A decompression that has been stopped may not be resumed or restarted.
 *
 * @param[in] anImage    A valid image. Must be non \e NULL.
 *
 * @retval ::GFX_IMAGE_STATUS_OK                OK.
 * @retval ::GFX_IMAGE_STATUS_NULL_POINTER      KO. \a anImage or \a anAddress is \e NULL.
 * @retval ::GFX_IMAGE_STATUS_BAD_ARGUMENT      KO. \a aLength is equal to \e 0.
 * @retval ::GFX_IMAGE_STATUS_ALLOCATION_FAILED KO. There is no more memory.
 * @retval ::GFX_IMAGE_STATUS_BAD_STATE         KO. The request cannot be processed in the current state of the image.
 * @retval ::GFX_IMAGE_STATUS_NOT_ENOUGH_DATA   KO. There is not enough data to decompress the image.
 * @retval ::GFX_IMAGE_STATUS_INVALID_FORMAT    KO. \a anImage's format is invalid.
 * @retval Other                                KO. A ::SYSTEM_STATUS image decoder specific error.
 */
extern SYSTEM_STATUS GFX_IMAGE_Stop (GFX_IMAGE_Image anImage);


/**
 * @brief Terminates the image managment system.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_IMAGE_Init(), \ref GFX_IMAGE_USER_GUIDE_USE_CASE_INIT "Code examples".
 */
extern SYSTEM_STATUS GFX_IMAGE_Term (void);


/** @} */

#ifdef __cplusplus
};
#endif


#endif /* GFX_IMAGE_H_ */

