/*
    Copyright (c) Cisco Systems, Inc. (2016)

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Cisco Systems and may not be used except in accordance with the terms
    of the licence that you have entered into with Cisco Systems.
    Use of this material without an express licence from Cisco Systems
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef GFX_REGION_H_
#define GFX_REGION_H_

#ifndef ENABLE_TTML_SUBTITLES
#include <stdint.h>
#include <stdbool.h>
#include <gfx_common.h>
#include <system_common.h>
#else
#include "stdbool.h"
#include <gfx_common.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @if STANDALONE_ICD
 *   @mainpage GFX_REGION GFX_REGION Interface
 *
 *   @par Darwin Platform Components
 *   - @ref GFX_REGION
 * @endif
 */


/**
 * @if STANDALONE_ICD
 *   @defgroup GFX_REGION               GFX_REGION (Graphic Region Management)
 *   @ingroup GFX
 * @endif
 */


/**
 *  @page GFX_REGION_USER_GUIDE GFX_REGION User Guide
 *  @{
 *
 *  This user guide will help you with:
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_0 "Initializing the \e GFX_REGION library".
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_1 "Creating regions".
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_2 "Performing operations between regions".
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_3 "Using regions for safe drawing".
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_4 "Using region iterators".
 *
 *
 *  @}
 */
/**
 *  @page GFX_REGION_USER_GUIDE_USE_CASE_0                GFX_REGION library initialization
 *  @{
 *
 *  The \c GFX_REGION library should always be initialized before any use of one of the \c GFX_REGION \c API functions. \n
 *  Once this initialization has been performed, the user may use the \c GFX_REGION library.
 *
 *  @dontinclude test_region.c
 *  @until gfx_region
 *  @skip void test_CodeReg_LiBManagement
 *  @line
 *  @skipline Initialization
 *  @until status
 *  @line
 *  @skipline Always initialize
 *  @until GFX_REGION_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @}
 */
/**
 *  @page GFX_REGION_USER_GUIDE_USE_CASE_1              GFX_REGION creation
 *  A region is an object dynamicaly allocated. \n
 *  A region is a set of pixels and can be created:
 *      \li  from \ref GFX_REGION_USER_GUIDE_USE_CASE_1_1 scratch.
 *      \li  from a \ref GFX_REGION_USER_GUIDE_USE_CASE_1_2 rectangle.
 *      \li  from a \ref GFX_REGION_USER_GUIDE_USE_CASE_1_3 polygon.
 *      \li  from a \ref GFX_REGION_USER_GUIDE_USE_CASE_1_4 bitmap.
 *      \li  from another \ref GFX_REGION_USER_GUIDE_USE_CASE_1_5 region.
 *
 *  @dontinclude test_region.c
 *  @until gfx_region
 *  @skip doxygen marker for myGetBitmap
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return bitmap;
 *  @until }
 *  @skip void test_CodeReg_Creation
 *  @line
 *  @skipline Creation
 *  @until isEmpty
 *  @line
 *  @skipline Initialize the library
 *  @until SYSTEM_STATUS_IS_OK
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_1_1         1.  Creation of an empty region
 *  @until GFX_REGION_Destroy
 *  @until }
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_1_2         2.  Creation of a region from a rectangle
 *  @until GFX_REGION_Destroy
 *  @until }
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_1_3         3.  Creation of a region from a polygon
 *  @until GFX_REGION_Destroy
 *  @until }
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_1_4         4.  Creation of a region from a bitmap
 *  @until GFX_REGION_Destroy
 *  @until }
 *  @until }
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_1_5         5.  Create of a region from another region
 *  @until region != NULL
 *  @subsection GFX_REGION_USER_GUIDE_USE_CASE_1_5_1    5.1 Duplication of a region
 *  @until GFX_REGION_Destroy
 *  @until }
 *  @subsection GFX_REGION_USER_GUIDE_USE_CASE_1_5_2    5.2 Duplication and translation of a region
 *  @until GFX_REGION_Destroy
 *  @until }
 *  @until GFX_REGION_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @}
 */
/**
 *  @page GFX_REGION_USER_GUIDE_USE_CASE_2              GFX_REGION operations
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_2_1
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_2_2
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_2_3
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_2_4
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_2_5
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_2_6
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_2_7
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_2_8
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_2_9
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_2_10
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_2_11
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_2_12
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_2_13
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_2_14
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_2_15
 *
 *  @dontinclude test_region.c
 *  @until gfx_region
 *  @skip void test_CodeReg_Operations
 *  @line
 *  @skipline Operations
 *  @until isEqual
 *  @line
 *  @skipline Initialize the library
 *  @until region4 != NULL
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_2_1         1. Union between a region and a rectangle
 *  @until }
 *  \image html test_region_img001.png
 *  @until }
 *  \image html test_region_img002.png
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_2_2         2. Test whether or not a point belongs to a region
 *  @until and to 0 otherwise
 *  @until /
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_2_3         3. Test whether or not a rectangle belongs to a region
 *  @until is completely inside
 *  @until /
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_2_4         4. Remove a point from a region
 *  @until }
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_2_5         5. Replace the content of a region by a rectangle area
 *  @until }
 *  \image html test_region_img003.png
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_2_6         6. Union of two regions
 *  @until }
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_2_7         7. Rescaling of a region
 *  @until }
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_2_8         8. Intersection between two regions
 *  @until }
 *  \image html test_region_img004.png
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_2_9         9. Get the extents of a region
 *  @until }
 *  \image html test_region_img005.png
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_2_10        10. Get the bounding box of a region
 *  @until }
 *  \image html test_region_img009.png
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_2_11        11. Exclusive OR between two regions
 *  @until }
 *  \image html test_region_img008.png
 *  \image html test_region_img006.png
 *  The breakdown of the region is as follow.
 *  See \ref GFX_REGION_USER_GUIDE_USE_CASE_4 "Region iterators" for more details.
 *  \image html test_region_img007.png
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_2_12        12. Subtraction of two regions
 *  @until }
 *  \image html test_region_img011.png
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_2_13        13. Translated copy of a region
 *  @until }
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_2_14        14. Empty a region
 *  @until }
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_2_15        15. Test whether or not two regions are equal
 *  @until otherwise
 *  @line
 *  @until GFX_REGION_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @}
 */
/**
 *  @page GFX_REGION_USER_GUIDE_USE_CASE_3              GFX_REGION clipping for safe drawing
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_3_1         3.1   Region clipping for safe drawing
 *  @dontinclude test_region.c
 *  @until gfx_surface
 *  @skip void test_CodeReg_Clipping
 *  @line
 *  @skipline Clipping
 *  @until surface
 *  @line
 *  @skipline Initialize the libraries
 *  @until GFX_REGION_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_3_2         3.2   Polygon drawing function
 *  This function draw a filled polygon described by an array of points within a surface. \n
 *  The polygon drawn at x,y position must be clipped in order to guarantee it lies
 *  within the surface boundaries.
 *
 *  @dontinclude test_region.c
 *  @skip doxygen marker for myDrawPolygon
 *  @line (to move to next empty line)
 *  @until status
 *  @subsection GFX_REGION_USER_GUIDE_USE_CASE_3_2_1    3.2.1 Get the dimension of the surface
 *  @until SYSTEM_STATUS_IS_OK
 *  @subsection GFX_REGION_USER_GUIDE_USE_CASE_3_2_2    3.2.2 Create a region from the description of the polygon
 *  @until region1 != NULL
 *  @subsection GFX_REGION_USER_GUIDE_USE_CASE_3_2_3    3.2.3 Translate the region to the drawing position
 *  @until SYSTEM_STATUS_IS_OK
 *  @subsection GFX_REGION_USER_GUIDE_USE_CASE_3_2_4    3.2.4 Create an empty region to store the clipped region
 *  @until region2 != NULL
 *  @subsection GFX_REGION_USER_GUIDE_USE_CASE_3_2_5    3.2.5 Clip the region to fit the surface
 *  @until SYSTEM_STATUS_IS_OK
 *  @subsection GFX_REGION_USER_GUIDE_USE_CASE_3_2_6    3.2.6 Draw the clipped region in the surface
 *  @until return
 *  @until }
 *
 *  @}
 */
/**
 *  @page GFX_REGION_USER_GUIDE_USE_CASE_4              GFX_REGION iterators
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_4_1
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_4_2
 *     \li \ref GFX_REGION_USER_GUIDE_USE_CASE_4_3
 *
 *  @dontinclude test_region.c
 *  @until gfx_region
 *  @skip doxygen marker for myGetValidRegion
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return region;
 *  @until }
 *
 *  Assuming \e myGetValidRegion returns the following region:
 *  \image html test_region_img010.png
 *
 *  @skip void test_CodeReg_Iterator
 *  @line
 *  @skipline Iterators
 *  @until counter
 *  @line
 *  @skipline Initialize the library
 *  @until region1 != NULL
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_4_1         4.1 Rectangle iterator
 *  @until }
 *  @line (to move to next empty line)
 *
 *  A dump output will be:
 *      \li Rectangle  1: x =  100, y =   10, w =   30, h =   10
 *      \li Rectangle  2: x =   50, y =   20, w =   40, h =   10
 *      \li Rectangle  3: x =  100, y =   20, w =   30, h =   10
 *      \li Rectangle  4: x =   50, y =   30, w =   40, h =   20
 *      \li Rectangle  5: x =   10, y =   50, w =   70, h =   20
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_4_2         4.2 Box iterator
 *  @until }
 *  @line (to move to next empty line)
 *
 *  A dump output will be:
 *      \li Rectangle  1: x1 =  100, y1 =   10, x2 =  130, y2 =   20
 *      \li Rectangle  2: x1 =   50, y1 =   20, x2 =   90, y2 =   30
 *      \li Rectangle  3: x1 =  100, y1 =   20, x2 =  130, y2 =   30
 *      \li Rectangle  4: x1 =   50, y1 =   30, x2 =   90, y2 =   50
 *      \li Rectangle  5: x1 =   10, y1 =   50, x2 =   80, y2 =   70
 *
 *  @section GFX_REGION_USER_GUIDE_USE_CASE_4_3         4.3 Ordered box iterator
 *  @until }
 *  @line (to move to next empty line)
 *
 *  A dump output will be:
 *      \li Rectangle  1: x1 =   10, y1 =   50, x2 =   80, y2 =   70
 *      \li Rectangle  2: x1 =   50, y1 =   30, x2 =   90, y2 =   50
 *      \li Rectangle  3: x1 =   50, y1 =   20, x2 =   90, y2 =   30
 *      \li Rectangle  4: x1 =  100, y1 =   20, x2 =  130, y2 =   30
 *      \li Rectangle  5: x1 =  100, y1 =   10, x2 =  130, y2 =   20
 *
 *  @until GFX_REGION_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 * @}
 */


/**
 *  @addtogroup GFX_REGION
 *  @{
 *
 * \c GFX_REGION is an interface that manages regions.
 *
 * A region is a set of pixels and is implemented as a list of XY ordered rectangles or boxes. \n
 * It is used to define a complex shape or a non rectangular area on the surface. Hence, the
 * position of the region is defined relatively to the surface and is expressed in pixels.
 *
 * The interface allows easy and powerful clipping and drawing operations on these areas.
 *
 * Iterators are defined to allow manipulating the rectangles of a region. See \ref GFX_SPANSINK "an example".
 *
 * Main operations are:
 *   \li \ref GFX_REGION_Create "Creation," \ref GFX_REGION_CreateFromRectangle "creation from a rectangle,"
 *       \ref GFX_REGION_CreateFromPolygon "Creation from a polygon," \ref GFX_REGION_CreateFromBitmap "creation from a bitmap."
 *   \li \ref GFX_REGION_Empty "Empty a region."
 *   \li \ref GFX_REGION_SetRegionToRect "Initialisation to a rectangle."
 *   \li \ref GFX_REGION_Destroy "Destruction."
 *   \li \ref GFX_REGION_Duplicate "Duplication," \ref GFX_REGION_DuplicateAndTranslate "duplication and translation."
 *   \li \ref GFX_REGION_Translate "Translation," \ref GFX_REGION_TranslateAndCopy "translation and copy."
 *   \li \ref GFX_REGION_Intersect "Intersection between two regions," \ref GFX_REGION_IntersectRect "intersection between a rectangle and a region."
 *   \li \ref GFX_REGION_Subtract "Subtraction of a region from another region."
 *   \li \ref GFX_REGION_SubtractPoint "Subtraction of a point from another region."
 *   \li \ref GFX_REGION_Union "Union between two regions", \ref GFX_REGION_UnionRect "union between a rectangle and a region."
 *   \li \ref GFX_REGION_Xor "Exclusive between two regions."
 *   \li \ref GFX_REGION_GetBoundingBox "Get the bounding box."
 *   \li \ref GFX_REGION_GetExtents "Get the extents."
 *   \li \ref GFX_REGION_IsEmpty "Test whether a region is empty or not."
 *   \li \ref GFX_REGION_IsEqual "Comparison of two regions."
 *   \li \ref GFX_REGION_ContainsPoint "Test whether a point belongs to a region or not,"
 *       \ref GFX_REGION_ContainsRectangle "Test whether a rectangle belongs to a region or not."
 *   \li \ref GFX_REGION_Shrink "Shrink of a region."
 *   \li \ref GFX_REGION_IteratorInit "Initialisation" and \ref GFX_REGION_IteratorNext "iteration"
 *       within the rectangles of a region.
 *   \li \ref GFX_REGION_BoxIteratorInit "Initialisation" and \ref GFX_REGION_BoxIteratorNext "iteration"
 *       within the boxes of a region.
 *   \li \ref GFX_REGION_BoxDxDyIteratorInit "Initialisation" and \ref GFX_REGION_BoxDxDyIteratorNext "ordered iteration"
 *       within the boxes of a region.
 *
 * Code examples of these operations are given in the \ref GFX_REGION_USER_GUIDE "user guide".
 */


/**
 * @name Component return codes
 * @{
 */
#define GFX_REGION_STATUS_OK               SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_REGION_IF_ID, SEVERITY_NONE,   0)                        /*!< @brief No error */
#define GFX_REGION_STATUS_NO_WORK          SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_REGION_IF_ID, SEVERITY_NONE,   GFX_STATUS_NO_WORK)       /*!< @brief \ref GFX_STATUS_NO_WORK "No work to do". Not an error. */
#define GFX_REGION_STATUS_BAD_ARGUMENT     SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_REGION_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_ARGUMENT)  /*!< @brief \ref GFX_STATUS_BAD_ARGUMENT "Bad argument" */
#define GFX_REGION_STATUS_BAD_VALUE        SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_REGION_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_VALUE)     /*!< @brief \ref GFX_STATUS_BAD_VALUE "Bad value" */
#define GFX_REGION_STATUS_ERROR            SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_REGION_IF_ID, SEVERITY_SEVERE, GFX_STATUS_ERROR)         /*!< @brief \ref GFX_STATUS_ERROR "Some error occurred" */
#define GFX_REGION_STATUS_INTERNAL         SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_REGION_IF_ID, SEVERITY_SEVERE, GFX_STATUS_INTERNAL)      /*!< @brief \ref GFX_STATUS_INTERNAL "Internal error" */
#define GFX_REGION_STATUS_MEMORY           SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_REGION_IF_ID, SEVERITY_SEVERE, GFX_STATUS_MEMORY)        /*!< @brief \ref GFX_STATUS_MEMORY "Memory error" */
#define GFX_REGION_STATUS_NOT_FOUND        SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_REGION_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_FOUND)     /*!< @brief \ref GFX_STATUS_NOT_FOUND "Not found" */
#define GFX_REGION_STATUS_NOT_SUPPORTED    SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_REGION_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_SUPPORTED) /*!< @brief \ref GFX_STATUS_NOT_SUPPORTED "Request is not supported" */
#define GFX_REGION_STATUS_UNDEFINED        SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_REGION_IF_ID, SEVERITY_SEVERE, GFX_STATUS_UNDEFINED)     /*!< @brief \ref GFX_STATUS_UNDEFINED "Undefined error" */

/** @} */



/** @brief A simple structure used to store a point coordinates in pixels.
 */
typedef struct GFX_REGION_PointRecTag
{
  int16_t  x;                   /*!< The x position. */
  int16_t  y;                   /*!< The y position. */
} GFX_REGION_PointRec;


/** @brief Handle to a ::GFX_REGION_PointRec object.
 */
typedef GFX_REGION_PointRec* GFX_REGION_Point;


/** @brief A structure used to store a rectangle coordinates in pixels.
 *
 * @sa ::GFX_REGION_BoxRec
 */
typedef struct GFX_REGION_RectRecTag
{
  int16_t   x;                  /*!< The x position of the top left corner of the rectangle. */
  int16_t   y;                  /*!< The y position of the top left corner of the rectangle. */
  uint16_t  width;              /*!< The width of the rectangle. */
  uint16_t  height;             /*!< The height of the rectangle. */
} GFX_REGION_RectRec;


/** @brief Handle to a ::GFX_REGION_RectRec object.
 */
typedef GFX_REGION_RectRec* GFX_REGION_Rect;


/** @brief A structure used to describe a rectangle coordinates in pixels.
 *
 * @sa ::GFX_REGION_RectRec.
 */
typedef struct GFX_REGION_BoxRecTag
{
  int16_t x1;                   /*!< The x position of the top left corner of the rectangle. */
  int16_t x2;                   /*!< The x position of the bottom right corner of the rectangle. This point is not part of the rectangle. */
  int16_t y1;                   /*!< The y position of the top left corner of the rectangle. */
  int16_t y2;                   /*!< The y position of the bottom right corner of the rectangle. This point is not part of the rectangle. */
} GFX_REGION_BoxRec;


/** @brief Handle to a GFX_REGION_BoxRec object.
 */
typedef GFX_REGION_BoxRec* GFX_REGION_Box;


/** @brief Handle to a private GFX_REGION region object.

  The object itself is private and its fields should not be directly accessed.
*/
typedef struct GFX_REGION_RegionTag* GFX_REGION_Region;


/** @brief A list of values describing the position of rectangles relative to regions.
 *
 * @sa GFX_REGION_ContainsRectangle().
 */
typedef enum GFX_REGION_RectPosTag
{
 GFX_REGION_RectPosUNDEF= 0,
 GFX_REGION_RectPosRectOut,       /*!<The rectangle is completely outside the region. */
 GFX_REGION_RectPosRectIn,        /*!<The rectangle is completely inside the region. */
 GFX_REGION_RectPosRectPart,      /*!<The rectangle partially intersects the region. */
 GFX_REGION_RectPosLastValue
} GFX_REGION_RectPos;


/** @brief The list of supported fill rules for regions.
 *
 *  A fill rule define which pixels are selected for path given by a polygon.
 *
 * @sa GFX_REGION_CreateFromPolygon().
 */
typedef enum GFX_REGION_FillRuleTag
{
  GFX_REGION_FillRuleUNDEF= 0,
  GFX_REGION_FillRuleEvenOdd,       /*!< Even-odd fill rule, means that if areas overlap an odd number of times, they are not drawn. */
  GFX_REGION_FillRuleWinding,       /*!< Winding number fill rule, means that overlapping areas are always filled, regarless of how many times they overlap. */
  GFX_REGION_FillRuleLastValue
} GFX_REGION_FillRule;


/*-----------------------------------------------------------------------------*/
/**  @name Region management.
     @{
*/

/** @cond PRIVATE_API */
/**
 * @brief Returns the GFX Region version string.
 *
 * Retrieves the standard component's version string, whose length cannot
 * exceed ::COMPONENT_MAX_VERSION_STRING_LENGTH.
 *
 * @param[out] pStaticVersionString   A Null terminated version string.
 *
 * @deprecated
 *   This function should not be called anymore. Use GFX_GetVersionString().
 *
 * @retval value    A ::SYSTEM_STATUS.
 */
extern SYSTEM_STATUS GFX_REGION_GetVersionString (char *pStaticVersionString);
/** @endcond */ /* PRIVATE_API */


/**
 * @brief Initialises the GFX Region library.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_REGION_Term(), \ref GFX_REGION_USER_GUIDE_USE_CASE_0 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_Init (void);


/**
 * @brief Terminates the GFX Region library.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_REGION_Init(), \ref GFX_REGION_USER_GUIDE_USE_CASE_0 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_Term (void);


/** @brief Allocate a new empty region.
 *
 * The returned region, if valid, must be destroyed with GFX_REGION_Destroy().
 *
 * @warning The function returns a ::GFX_REGION_Region, not a ::SYSTEM_STATUS.
 *
 * @retval  NULL         KO.
 * @retval  handle       OK. The handle of the new region.
 *
 * @sa GFX_REGION_Destroy(), GFX_REGION_CreateFromRectangle(), GFX_REGION_CreateFromPolygon(),
 *     GFX_REGION_CreateFromBitmap(), \ref GFX_REGION_USER_GUIDE_USE_CASE_1_1 "Code examples".
 */
extern GFX_REGION_Region GFX_REGION_Create (void);


/** @brief Duplicate an existing region into a new region.
 *
 * The returned region, if valid, must be destroyed with GFX_REGION_Destroy().
 *
 * @param[in] aRegion     A valid handle to a region.
 *
 * @warning The function returns a ::GFX_REGION_Region, not a ::SYSTEM_STATUS.
 *
 * @retval  NULL         KO.
 * @retval  handle       OK. The handle of the new region.
 *
 * @sa GFX_REGION_Destroy(), GFX_REGION_DuplicateAndTranslate(),
 *     GFX_REGION_TranslateAndCopy(), \ref GFX_REGION_USER_GUIDE_USE_CASE_1_5_1 "Code examples".
 */
extern GFX_REGION_Region GFX_REGION_Duplicate (GFX_REGION_Region aRegion);


/** @brief Duplicate an existing region into a new region and translate it during the copy.
 *
 * The returned region, if valid, must be destroyed with GFX_REGION_Destroy().
 *
 * The returned region is the region \a translated relatively to the referential of the surface.
 *
 * @param[in] aRegion     A valid handle to a region.
 * @param[in] aDx         The horizontal offset, in pixels, of the translation.
 * @param[in] aDy         The vertical offset, in pixels, of the translation.
 *
 * @warning The function returns a ::GFX_REGION_Region, not a ::SYSTEM_STATUS.
 *
 * @retval  NULL         KO.
 * @retval  handle       OK. The handle of the new region.
 *
 * @sa GFX_REGION_Destroy(), GFX_REGION_Translate(), GFX_REGION_Duplicate(),
 *     GFX_REGION_TranslateAndCopy(), \ref GFX_REGION_USER_GUIDE_USE_CASE_1_5_2 "Code examples".
 */
extern GFX_REGION_Region GFX_REGION_DuplicateAndTranslate (GFX_REGION_Region aRegion, int16_t aDx, int16_t aDy);


/** @brief Allocate a new region from a rectangle.
 *
 * The position of the returned region is defined relativaly to the surface,
 * as specified by \a aX and \a aY.
 *
 * The returned region, if valid, must be destroyed with GFX_REGION_Destroy().
 *
 * @param[in]     aX      The left-most rectangle position, in pixels.
 * @param[in]     aY      The top-most rectangle position, in pixels.
 * @param[in]     aWidth  The rectangle width, in pixels.
 * @param[in]     aHeight The rectangle height, in pixels.
 *
 * @warning The function returns a ::GFX_REGION_Region, not a ::SYSTEM_STATUS.
 *
 * @retval  NULL         KO.
 * @retval  handle       OK. The handle of the new region.
 *
 * @sa GFX_REGION_Destroy(), GFX_REGION_Region(), GFX_REGION_CreateFromPolygon(),
 *     GFX_REGION_setRegionToRect(), GFX_REGION_CreateFromBitmap(),
 *     \ref GFX_REGION_USER_GUIDE_USE_CASE_1_2 "Code examples".
 */
extern GFX_REGION_Region GFX_REGION_CreateFromRectangle (int16_t aX, int16_t aY, uint16_t aWidth, uint16_t aHeight);


/** @brief Create a region by filling a (closed) polygon.
 *
 * The position of the returned region is defined relativaly to the surface,
 * as specified by the points \a aPoints.
 *
 * The returned region, if valid, must be destroyed with GFX_REGION_Destroy().
 *
 * @param[in]  aPoints An array of \a aCount ::GFX_REGION_PointRec structures. Must be non \e NULL.
 * @param[in]  aCount  The number of points in the array \a aPoints.
 * @param[in]  aRule   The fill rule to use such as defined by ::GFX_REGION_FillRule.
 *
 * @warning The function returns a ::GFX_REGION_Region, not a ::SYSTEM_STATUS.
 *
 * @retval  NULL         KO.
 * @retval  handle       OK. The handle of the new region.
 *
 * @sa GFX_REGION_Destroy(), GFX_REGION_Region(), GFX_REGION_CreateFromRectangle(),
 *     GFX_REGION_CreateFromBitmap(), \ref GFX_REGION_USER_GUIDE_USE_CASE_1_3 "Code examples".
 */
extern GFX_REGION_Region GFX_REGION_CreateFromPolygon (GFX_REGION_Point aPoints, int32_t aCount, GFX_REGION_FillRule aRule);


/** @brief Create a region from a 1-bit bitmap (compatible with XMB format).
 *
 * The position of the returned region is defined relativaly to the surface,
 * as specified by the bitmap \a aBitmap.
 *
 * The returned region, if valid, must be destroyed with GFX_REGION_Destroy().
 *
 * @param[in]  aBitmap         The address of valid bitmap bits in memory. Least significant bit is read first in byte. Must be non \e NULL.
 * @param[in]  aWidth          The width of the bitmap, in bits per pixels.
 * @param[in]  aHeight         The height of the bitmap, in bits per pixels.
 * @param[in]  aNbBytesPerLine The number of bytes per line of the bitmap.
 *
 * @warning The function returns a ::GFX_REGION_Region, not a ::SYSTEM_STATUS.
 *
 * @retval  NULL         KO.
 * @retval  handle       OK. The handle of the new region.
 *
 * @sa GFX_REGION_Destroy(), GFX_REGION_CreateFromRectangle(), GFX_REGION_CreateFromPolygon(),
 *     GFX_REGION_Create(), \ref GFX_REGION_USER_GUIDE_USE_CASE_1_4 "Code examples".
 */
extern GFX_REGION_Region GFX_REGION_CreateFromBitmap (uint8_t* aBitmap, uint16_t aWidth, uint16_t aHeight, uint16_t aNbBytesPerLine);


/** @brief Destroy a given region.
 *
 * Free the resources used by \a aRegion.
 *
 * @param[in,out]     aRegion     A valid handle to a region. Must be non \e NULL.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @post
 *   \a aRegion should not be used after that call.
 *
 * @sa GFX_REGION_Create(), GFX_REGION_Duplicate(), GFX_REGION_DuplicateAndTranslate(),
 *     GFX_REGION_CreateFromRectangle(), GFX_REGION_CreateFromPolygon(), GFX_REGION_CreateFromBitmap(),
 *     \ref GFX_REGION_USER_GUIDE_USE_CASE_1_1 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_Destroy (GFX_REGION_Region aRegion);
/** @} */


/*-----------------------------------------------------------------------------*/
/**  @name Region geometry.
     @{
*/
/** @brief Retrieve the globally englobing box of a region.
 *
 * @param[in]  aRegion   A valid handle to a region.
 * @param[out] aBox      A valid box where to store the englobing box of the region \a aRegion.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_REGION_GetExtents(), \ref GFX_REGION_USER_GUIDE_USE_CASE_2_10 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_GetBoundingBox (GFX_REGION_Region aRegion, GFX_REGION_Box aBox);


/** @brief Retrieve the globally englobing rectangle of a region.
 *
 * @param[in]  aRegion    A valid handle to a region.
 * @param[out] aRectangle A valid rectangle where to store the englobing rectangle of the region \a aRegion.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_REGION_GetBoundingBox(), \ref GFX_REGION_USER_GUIDE_USE_CASE_2_9 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_GetExtents (GFX_REGION_Region aRegion, GFX_REGION_Rect aRectangle);
/** @} */


/*-----------------------------------------------------------------------------*/
/**  @name Region test operations.
     @{
*/
/** @brief Indicates whether or not a region is empty.
 *
 * A region is empty when the set of pixels it defines is empty, that is,
 * when the list of its rectangles is empty. \n
 * A region may be empty following its creation (see GFX_REGION_Region()) or
 * an operation such as an \ref GFX_REGION_Intersect "intersection".
 *
 * @param[in]     aRegion     A valid handle to a region.
 *
 * @retval \c true  The region is empty.
 * @retval \c false The region is not empty.
 *
 * @sa \ref GFX_REGION_USER_GUIDE_USE_CASE_1_1 "Code examples".
 */
extern bool GFX_REGION_IsEmpty (GFX_REGION_Region aRegion);


/** @brief Indicates whether or not two regions are equal.
 *
 * @param[in]  aRegion1    A valid handle to a first region.
 * @param[in]  aRegion2    A valid handle to a second region.
 *
 * @retval \c true   The two regions cover exactly the same pixels.
 * @retval \c false  The two regions differ in some ways.
 *
 * @sa \ref GFX_REGION_USER_GUIDE_USE_CASE_2_15 "Code examples".
 */
extern bool GFX_REGION_IsEqual (GFX_REGION_Region aRegion1, GFX_REGION_Region aRegion2);


/** @brief Checks wether or not a pixel belongs to a region.
 *
 * @param[in]     aRegion     A valid handle to a region.
 * @param[in]     aX          The horizontal pixel position.
 * @param[in]     aY          The vertical pixel position.
 *
 * @retval 1       The point belongs to the region \a aRegion.
 * @retval Other   The point does not belong to the region \a aRegion.
 *
 * @sa GFX_REGION_ContainsRectangle(), \ref GFX_REGION_USER_GUIDE_USE_CASE_2_2 "Code examples".
 */
extern uint32_t GFX_REGION_ContainsPoint (GFX_REGION_Region aRegion, int16_t aX, int16_t aY);


/** @brief A function used to test the position of a rectangle relative to a given region.
 *
 * @param[in] aRegion     A valid handle to a region.
 * @param[in] aX          The left-most rectangle position, in pixels.
 * @param[in] aY          The top-most rectangle position, in pixels.
 * @param[in] aWidth      The rectangle width, in pixels.
 * @param[in] aHeight     The rectangle height, in pixels.
 *
 * @warning The function returns a ::GFX_REGION_RectPos, not a ::SYSTEM_STATUS.
 *
 * @retval value       A value indicating the rectangle's position. See ::GFX_REGION_RectPos for details.
 *
 * @sa GFX_REGION_ContainsPoint(), \ref GFX_REGION_USER_GUIDE_USE_CASE_2_3 "Code examples".
 */
extern GFX_REGION_RectPos GFX_REGION_ContainsRectangle (GFX_REGION_Region aRegion, int16_t aX, int16_t aY, uint16_t aWidth, uint16_t aHeight);
/** @} */


/*-----------------------------------------------------------------------------*/
/**  @name Region transformations.
     @{
*/
/** @brief Translate a region.
 *
 * Move the region \a aRegion relatively to the referential of the surface.
 *
 * @param[in]     aRegion     A valid handle to a region.
 * @param[in]     x           The horizontal offset, in pixels, of the translation.
 * @param[in]     y           The vertical offset, in pixels, of the translation.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_REGION_DuplicateAndTranslate(), GFX_REGION_TranslateAndCopy(),
 *     \ref GFX_REGION_USER_GUIDE_USE_CASE_3_2_3 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_Translate (GFX_REGION_Region aRegion, int16_t x, int16_t y);


/** @brief Translate and copy a region.
 *
 * The region \a aRegion is copied into \a aResult and then, \a aResult is translated
 * relatively to the referential of the surface. \a aRegion is left untouched.
 *
 * @param[in]     aSrcRegion     A valid handle to a region.
 * @param[in,out] aDstRegion     A valid handle to a region where the result will be stored.
 * @param[in]     aDx            The horizontal offset, in pixels, of the translation.
 * @param[in]     aDy            The vertical offset, in pixels, of the translation.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @note
 *   The caller must allocate the result region \a aResult before calling this
 *   function. Its content will be erased by the result.
 *
 *   \a aResult and \a aRegion must be two different regions.
 *
 * @sa GFX_REGION_DuplicateAndTranslate(), GFX_REGION_Translate(), GFX_REGION_Duplicate(),
 *     \ref GFX_REGION_USER_GUIDE_USE_CASE_2_13 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_TranslateAndCopy (GFX_REGION_Region aSrcRegion, GFX_REGION_Region aDstRegion, int16_t aDx, int16_t aDy);


/** @brief Shrink or grow a region by a given amount of pixels.
 *
 * When \a aDx is non \e 0, \a aDx pixels are removed/added on the left of
 * the region \a aRegion, and \a aDx pixels are removed/added on the right
 * of the region \a aRegion.
 *
 * When \a aDy is non \e 0, \a aDy pixels are removed/added on the top of
 * the region \a aRegion, and \a aDy pixels are removed/added on the bottom
 * of the region \a aRegion.
 *
 * The position of the region \a aRegion is updated so that the center of the
 * region remains unchanged.
 *
 * @param[in,out] aRegion     A valid handle to a region.
 * @param[in]     aDx         The number of horizontal pixels to shrink (\a aDx > \e 0)
 *                            or grow (\a aDx < \e 0).
 * @param[in]     aDy         The number of vertical pixels to shrink (\a aDy > \e 0)
 *                            or grow (\a aDy < \e 0).
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa \ref GFX_REGION_USER_GUIDE_USE_CASE_2_7 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_Shrink (GFX_REGION_Region aRegion, int16_t aDx, int16_t aDy);


/** @brief Initialize a region from a rectangle.
 *
 * @param[in,out] aRegion A valid handle to a region.
 * @param[in]     aX      The left-most rectangle position, in pixels.
 * @param[in]     aY      The top-most rectangle position, in pixels.
 * @param[in]     aWidth  The rectangle width, in pixels.
 * @param[in]     aHeight The rectangle height, in pixels.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_REGION_CreateFromRectangle(), \ref GFX_REGION_USER_GUIDE_USE_CASE_2_5 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_SetRegionToRect (GFX_REGION_Region aRegion, int16_t aX, int16_t aY, uint16_t aWidth, uint16_t aHeight);

/** @brief Empty a region.
 *
 * @param[in,out] aRegion A valid handle to a region.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_REGION_IsEmpty(), \ref GFX_REGION_USER_GUIDE_USE_CASE_2_14 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_Empty (GFX_REGION_Region aRegion);
/** @} */


/*-----------------------------------------------------------------------------*/
/**  @name Region operations
     @{
*/
/** @brief Compute the intersection of two regions, and store it into a third one.
 *
 * @param[in]     aSrcRegion1    A valid handle to a region.
 * @param[in]     aSrcRegion2    A valid handle to a region.
 * @param[in,out] aDstRegion     A region where the result (region1 & region2) will be stored.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @note
 *   The caller must allocate the result region \a aResult before calling this
 *   function. Its content will be erased by the result.
 *
 *   \a aResult, \a aRegion1 and \a aRegion2 must be three different regions.
 *
 * @sa GFX_REGION_IntersectRect(), \ref GFX_REGION_USER_GUIDE_USE_CASE_2_8 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_Intersect (GFX_REGION_Region aSrcRegion1, GFX_REGION_Region aSrcRegion2, GFX_REGION_Region aDstRegion);


/** @brief Compute the subtraction of two regions and place the result in a third one.
 *
 * @param[in]     aRegionM    A valid handle to a region.
 * @param[in]     aRegionS    A valid handle to a region.
 * @param[in,out] aDstRegion  A region where the result of (regionM - regionS) will be stored.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @note
 *   The caller must allocate the result region \a aResult before calling this
 *   function. Its content will be erased by the result.
 *
 *   \a aResult, \a aRegion1 and \a aRegion2 must be three different regions.
 *
 * @sa \ref GFX_REGION_USER_GUIDE_USE_CASE_2_12 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_Subtract (GFX_REGION_Region aRegionM, GFX_REGION_Region aRegionS, GFX_REGION_Region aDstRegion);


/** @brief Remove a point from a region and place the result in a second region.
 *
 * @param[in]     aSrcRegion    A valid handle to a region.
 * @param[in]     aDstRegion     A point.
 * @param[in,out] aResult    A region where the result of (region - point) will be stored.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @note
 *   The caller must allocate the result region \a aResult before calling this
 *   function. Its content will be erased by the result.
 *
 *   \a aResult and \a aRegion must be two different regions.
 *
 * @sa \ref GFX_REGION_USER_GUIDE_USE_CASE_2_4 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_SubtractPoint (GFX_REGION_Region aSrcRegion, GFX_REGION_Point aPoint, GFX_REGION_Region aDstRegion);


/** @brief Compute the union of two regions.
 *
 * @param[in]     aSrcRegion1    A valid handle to a region.
 * @param[in]     aSrcRegion2    A valid handle to a region.
 * @param[in,out] aDstRegion     A region where the result of (region1 | region2) will be stored.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @note
 *   The caller must allocate the result region \a aResult before calling this
 *   function. Its content will be erased by the result.
 *
 *   \a aResult, \a aRegion1 and \a aRegion2 must be three different regions.
 *
 * @sa GFX_REGION_UnionRect(), \ref GFX_REGION_USER_GUIDE_USE_CASE_2_6 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_Union (GFX_REGION_Region aSrcRegion1, GFX_REGION_Region aSrcRegion2, GFX_REGION_Region aDstRegion);


/** @brief Compute the exclusive-or of two regions.
 *
 * @param[in]     aSrcRegion1    A valid handle to a region.
 * @param[in]     aSrcRegion2    A valid handle to a region.
 * @param[in,out] aDstRegion     A region where the result of (region1 ^ region2) will be stored.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @note
 *   The caller must allocate the result region \a aResult before calling this
 *   function. Its content will be erased by the result.
 *
 *   \a aResult, \a aRegion1 and \a aRegion2 must be three different regions.
 *
 * @sa \ref GFX_REGION_USER_GUIDE_USE_CASE_2_11 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_Xor (GFX_REGION_Region aSrcRegion1, GFX_REGION_Region aSrcRegion2, GFX_REGION_Region aDstRegion);


/** @brief Create a new region which is the intersection of a rectangle with another given region.
 *
 * @param[in]     aSrcRect      A valid rectangle.
 * @param[in]     aSrcRegion    A valid handle to a region.
 * @param[in,out] aDstRegion    A region where the result (aRectangle & aRegion) will be stored.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @note
 *   The caller must allocate the result region \a aResult before calling this
 *   function. Its content will be erased by the result.
 *
 *   \a aResult and \a aRegion must be two different regions.
 *
 * @sa GFX_REGION_Intersect(), \ref GFX_REGION_USER_GUIDE_USE_CASE_3_2_5 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_IntersectRect (GFX_REGION_RectRec *aSrcRect, GFX_REGION_Region aSrcRegion, GFX_REGION_Region aDstRegion);


/** @brief Compute the union of a given region with a rectangle, and store it in another region.
 *
 * @param[in]     aSrcRect      A valid rectangle.
 * @param[in]     aSrcRegion    A valid handle to a region.
 * @param[in,out] aDstRegion    A region where the result (aRectangle | aRegion) will be stored.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @note
 *   The caller must allocate the result region \a aResult before calling this
 *   function. Its content will be erased by the result.
 *
 *   \a aResult and \a aRegion must be two different regions.
 *
 * @sa GFX_REGION_Union(), \ref GFX_REGION_USER_GUIDE_USE_CASE_2_1 "Code examples".
 */
extern SYSTEM_STATUS GFX_REGION_UnionRect (GFX_REGION_RectRec *aSrcRect, GFX_REGION_Region aSrcRegion, GFX_REGION_Region aDstRegion);
/** @} */


/*-----------------------------------------------------------------------------*/
/**  @name Region iterators.
     @{
*/
/** @brief A structure used to model a region iterator that can be used to scan all rectangles in a region.
 *
 * Do note access its fields directly. Use GFX_REGION_IteratorInit()
 * and GFX_REGION_IteratorNext() instead as in the following example:
 *
 * @sa GFX_REGION_IteratorInit(), GFX_REGION_IteratorNext(), GFX_REGION_BoxIteratorInit(),
 *     GFX_REGION_BoxIteratorNext(), GFX_REGION_BoxDxDyIteratorInit(), GFX_REGION_BoxDxDyIteratorNext(),
 *     ::GFX_REGION_BoxIteratorRec, ::GFX_REGION_BoxDxDyIteratorRec,
 *     \ref GFX_REGION_USER_GUIDE_USE_CASE_4 "Code examples".
 */
typedef struct GFX_REGION_IteratorRecTag
{
  GFX_REGION_Region   region;         /* Private field. The region associated with the iterator. */
  GFX_REGION_RectRec  current [1];    /* Private field. The current rectangle of the region. */
  int32_t             index;          /* Private field. The index of the current rectangle. */
} GFX_REGION_IteratorRec;


/** @brief Handle to a ::GFX_REGION_IteratorRec object.
 */
typedef GFX_REGION_IteratorRec* GFX_REGION_Iterator;


/** @brief A function used to initialize a region iterator. It will also
 *   return the first rectangle in the region, or \c NULL if it's empty.
 *
 * @param[in,out]  aIterator A valid pointer to a caller-allocated iterator structure. Must not be \e NULL.
 * @param[in]      aRegion   The region to iterate over.
 *
 * @warning The function returns a ::GFX_REGION_Rect, not a ::SYSTEM_STATUS.
 *
 * @retval   NULL     The region is empty.
 * @retval   pointer  A pointer to the first rectangle in the region. This data is owned
 *                    by the iterator and will change on each call to GFX_REGION_IteratorNext().
 *
 * @note
 *   You should never modify a region while it is being iterated.
 *
 * @sa GFX_REGION_BoxIteratorInit(), GFX_REGION_IteratorNext(), GFX_REGION_BoxIteratorNext(),
 *     GFX_REGION_BoxDxDyIteratorInit(), GFX_REGION_BoxDxDyIteratorNext(), ::GFX_REGION_IteratorRec,
 *     ::GFX_REGION_BoxIteratorRec, ::GFX_REGION_BoxDxDyIteratorRec,
 *     \ref GFX_REGION_USER_GUIDE_USE_CASE_4_1 "Code examples".
 */
extern GFX_REGION_Rect GFX_REGION_IteratorInit (GFX_REGION_Iterator aIterator, GFX_REGION_Region aRegion);


/** @brief Jump to the next rectangle in a region iterator.
 *
 * @param[in] aIterator   A valid source iterator handle. Must not be \e NULL.
 *
 * @warning The function returns a ::GFX_REGION_Rect, not a ::SYSTEM_STATUS.
 *
 * @retval   NULL     There is no more rectangle.
 * @retval   pointer  A pointer to the next rectangle.
 *
 * @sa GFX_REGION_IteratorInit(), GFX_REGION_BoxIteratorInit(), GFX_REGION_BoxIteratorNext(),
 *     GFX_REGION_BoxDxDyIteratorInit(), GFX_REGION_BoxDxDyIteratorNext(), ::GFX_REGION_IteratorRec,
 *     ::GFX_REGION_BoxIteratorRec, ::GFX_REGION_BoxDxDyIteratorRec,
 *     \ref GFX_REGION_USER_GUIDE_USE_CASE_4_1 "Code examples".
 */
extern GFX_REGION_Rect GFX_REGION_IteratorNext (GFX_REGION_Iterator aIterator);


/** @brief A structure used to model a region box iterator that can be used to scan all rectangles in a region.
 *
 * Do note access its fields directly. Use GFX_REGION_BoxIteratorInit()
 * and GFX_REGION_BoxIteratorNext() instead as in the following example:
 *
 * @sa GFX_REGION_IteratorInit(), GFX_REGION_IteratorNext(), GFX_REGION_BoxIteratorInit(),
 *     GFX_REGION_BoxIteratorNext(), GFX_REGION_BoxDxDyIteratorInit(), GFX_REGION_BoxDxDyIteratorNext(),
 *     ::GFX_REGION_IteratorRec, ::GFX_REGION_BoxDxDyIteratorRec,
 *     \ref GFX_REGION_USER_GUIDE_USE_CASE_4 "Code examples".
 *
 */
typedef struct GFX_REGION_BoxIteratorRecTag
{
  GFX_REGION_Region  region;     /* Private field. The region associated with the iterator. */
  GFX_REGION_Box     current;    /* Private field. The current box of the region. */
  int32_t            index;      /* Private field. The index of the current box. */
} GFX_REGION_BoxIteratorRec;


/** @brief Handle to a ::GFX_REGION_BoxIteratorRec object.
 */
typedef GFX_REGION_BoxIteratorRec* GFX_REGION_BoxIterator;


/** @brief A function used to initialize a region box iterator. It will also
 *   return the first box in the region, or \c NULL if it's empty.
 *
 * @param[in,out] aIterator A valid pointer to a caller-allocated iterator structure. Must not be \e NULL.
 * @param[in]     aRegion   The region to iterate over.
 *
 * @warning The function returns a ::GFX_REGION_Box, not a ::SYSTEM_STATUS.
 *
 * @retval   NULL     The region is empty.
 * @retval   pointer  A pointer to the first box in the region. This data is owned
 *                    by the iterator and will change on each call to GFX_REGION_BoxIteratorNext().
 *
 * @note
 *   You should never modify a region while it is being iterated.
 *
 * @sa GFX_REGION_IteratorInit(), GFX_REGION_IteratorNext(), GFX_REGION_BoxIteratorNext(),
 *     GFX_REGION_BoxDxDyIteratorInit(), GFX_REGION_BoxDxDyIteratorNext(), ::GFX_REGION_IteratorRec,
 *     ::GFX_REGION_BoxIteratorRec, ::GFX_REGION_BoxDxDyIteratorRec,
 *     \ref GFX_REGION_USER_GUIDE_USE_CASE_4_2 "Code examples".
 */
extern GFX_REGION_Box GFX_REGION_BoxIteratorInit (GFX_REGION_BoxIterator aIterator, GFX_REGION_Region aRegion);


/** @brief Jump to the next box in a region iterator.
 *
 * @param[in] aIterator   A valid source iterator handle. Must not be \e NULL.
 *
 * @warning The function returns a ::GFX_REGION_Box, not a ::SYSTEM_STATUS.
 *
 * @retval   NULL     There is no more box.
 * @retval   pointer  A pointer to the next box.
 *
 * @sa GFX_REGION_IteratorInit(), GFX_REGION_BoxIteratorInit(), GFX_REGION_IteratorNext(),
 *     GFX_REGION_BoxDxDyIteratorInit(), GFX_REGION_BoxDxDyIteratorNext(), ::GFX_REGION_IteratorRec,
 *     ::GFX_REGION_BoxIteratorRec, ::GFX_REGION_BoxDxDyIteratorRec
 *     \ref GFX_REGION_USER_GUIDE_USE_CASE_4_2 "Code examples".
 */
extern GFX_REGION_Box GFX_REGION_BoxIteratorNext (GFX_REGION_BoxIterator aIterator);


/** @brief A structure used to model an ordered region box iterator that can
 *   be used to scan all rectangles in a region, the rectangles being
 *   ordered in their x and y directions.
 *
 * Do note access its fields directly. Use GFX_REGION_BoxDxDyIteratorInit()
 * and GFX_REGION_BoxDxDyIteratorNext() instead as in the following example:
 *
 * This function is useful when copying areas that might overlap.
 *
 * @sa GFX_REGION_IteratorInit(), GFX_REGION_IteratorNext(), GFX_REGION_BoxIteratorInit(),
 *     GFX_REGION_BoxIteratorNext(), GFX_REGION_BoxDxDyIteratorInit(), GFX_REGION_BoxDxDyIteratorNext(),
 *     ::GFX_REGION_IteratorRec, ::GFX_REGION_BoxIteratorRec,
 *     \ref GFX_REGION_USER_GUIDE_USE_CASE_4 "Code examples".
 *
 */
typedef struct GFX_REGION_BoxDxDyIteratorRecTag
{
  GFX_REGION_Region   region;         /* Private field. The region associated with the iterator. */
  GFX_REGION_Box      current;        /* Private field. The current box of the region. */
  int32_t             index;          /* Private field. The index of the current box. */
  int32_t             baseIndexMin;   /* Private field. Minimal index. */
  int32_t             baseIndexMax;   /* Private field. Maximal index. */
  uint8_t             modeDxDy;       /* Private field. The mode used to scan the region. Gives the direction of the scan. */
} GFX_REGION_BoxDxDyIteratorRec;


/** @brief Handle to a ::GFX_REGION_BoxDxDyIteratorRec object.
 */
typedef GFX_REGION_BoxDxDyIteratorRec*  GFX_REGION_BoxDxDyIterator;


/** @brief A function used to initialize an ordered region box iterator. It
 *   will also return the first box in the region, or NULL if it's empty.
 *   The rectangles of the region are ordered by their x and y.
 *
 * @param[in,out] aIterator A valid pointer to a caller-allocated iterator structure. Must not be \e NULL.
 * @param[in]     aRegion   the region to iterate over.
 * @param[in]     aDx       If >= 0, rectangles are ordered from left to right,
 *                          If < 0, rectangles are ordered from right to left.
 * @param[in]     aDy       If >= 0, rectangles are ordered from top to bottom,
 *                          If < 0, rectangles are ordered from bottom to top.
 *
 * @warning The function returns a ::GFX_REGION_Box, not a ::SYSTEM_STATUS.
 *
 * @retval   NULL     The region is empty.
 * @retval   pointer  A pointer to the first orderered box in the region. This data is owned
 *                    by the iterator and will change on each call to GFX_REGION_BoxDxDyIteratorNext().
 *
 * @note
 *   You should never modify a region while it is being iterated.
 *
 * @sa GFX_REGION_IteratorInit(), GFX_REGION_IteratorNext(), GFX_REGION_BoxIteratorNext(),
 *     GFX_REGION_BoxIteratorInit(), GFX_REGION_BoxDxDyIteratorNext(), ::GFX_REGION_IteratorRec,
 *    ::GFX_REGION_BoxIteratorRec, ::GFX_REGION_BoxDxDyIteratorRec,
 *    \ref GFX_REGION_USER_GUIDE_USE_CASE_4_3 "Code examples".
 */
extern GFX_REGION_Box GFX_REGION_BoxDxDyIteratorInit (GFX_REGION_BoxDxDyIterator aIterator, GFX_REGION_Region aRegion, int16_t aDx, int16_t aDy);


/** @brief Jump to the next box in an ordered region iterator.
 *
 * @param[in,out] aIterator   A valid source iterator handle. Must not be \e NULL.
 *
 * @warning The function returns a ::GFX_REGION_Box, not a ::SYSTEM_STATUS.
 *
 * @retval   NULL     There is no more box.
 * @retval   pointer  A pointer to the next box.
 *
 * @sa GFX_REGION_IteratorInit(), GFX_REGION_BoxIteratorInit(), GFX_REGION_IteratorNext(),
 *     GFX_REGION_BoxIteratorInit(), GFX_REGION_BoxDxDyIteratorNext(), ::GFX_REGION_IteratorRec,
 *     ::GFX_REGION_BoxIteratorRec, ::GFX_REGION_BoxDxDyIteratorRec,
 *     \ref GFX_REGION_USER_GUIDE_USE_CASE_4_3 "Code examples".
 */
extern GFX_REGION_Box GFX_REGION_BoxDxDyIteratorNext (GFX_REGION_BoxDxDyIterator aIterator);
/** @} */
/** @} */


#ifdef __cplusplus
};
#endif


#endif /* GFX_REGION_H_ */

