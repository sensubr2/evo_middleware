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
#ifndef GFX_SPANSINK_H_
#define GFX_SPANSINK_H_

#ifndef ENABLE_TTML_SUBTITLES
#include <gfx_common.h>
#include <stdint.h>
#include <system_common.h>
#else
#include <gfx_common.h>
#endif


#ifdef __cplusplus
extern "C" {
#endif


/**
 * @if STANDALONE_ICD
 *   @mainpage GFX_SPANSINK GFX_SPANSINK Interface
 *
 *   @par Darwin Platform Components
 *   - @ref GFX_SPANSINK
 * @endif
 */


/**
 * @if STANDALONE_ICD
 *   @defgroup GFX_SPANSINK             GFX_SPANSINK (SpanSink API)
 *   @ingroup GFX
 * @endif
 */


/**
 *  @if STANDALONE_ICD
 *    @defgroup GFX_SPANSINKBACKCOLOR   SpanSinkBackColor
 *    @ingroup GFX_SPANSINK
 * @endif
 */


/**
 *  @if STANDALONE_ICD
 *    @defgroup GFX_SPANSINKCLIP        SpanSinkClip
 *    @ingroup GFX_SPANSINK
 *  @endif
 */


/**
 *  @page GFX_SPANSINK_USER_GUIDE GFX_SPANSINK User Guide
 *  @{
 *
 *  This user guide will help you with:
 *     \li \ref GFX_SPANSINK_USER_GUIDE_USE_CASE_1 "Initializing" the \e GFX_SPANSINK library.
 *     \li \ref GFX_SPANSINK_USER_GUIDE_USE_CASE_2 "Initializing" a \e GFX_SPANSINKBACKCOLOR.
 *     \li \ref GFX_SPANSINK_USER_GUIDE_USE_CASE_3 "Initializing" a \e GFX_SPANSINKCLIP.
 *     \li \ref GFX_SPANSINK_USER_GUIDE_USE_CASE_4 "Using" the \e GFX_SPANSINK API.
 *
 *
 *  @}
 */

/**
 *  @page GFX_SPANSINK_USER_GUIDE_USE_CASE_1            GFX_SPANSINK library initialization
 *  @{
 *
 *  The \c GFX_SPANSINK library should always be initialized before any use of one of the \c GFX_SPANSINK \c API functions. \n
 *  Once this initialization has been performed, the user may use the \c GFX_SPANSINK library for pattern rendering.
 *
 *  @dontinclude test_spansink.c
 *  @until property rights
 *  @until *
 *  @skipline gfx_spansink
 *  @skip void test_CodeSpan_LiBManagement
 *  @line
 *  @skipline Initialization
 *  @until status
 *  @line
 *  @skipline Always initialize
 *  @until GFX_SPANSINK_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @}
 */

/**
 *  @page GFX_SPANSINK_USER_GUIDE_USE_CASE_2            2   GFX_SPANSINKBACKCOLOR initialization
 *  @{
 *
 *  There are two ways to initialize a \c GFX_SPANSINKBACKCOLOR:
 *     \li \ref GFX_SPANSINK_USER_GUIDE_USE_CASE_2_1 "Non anti-alias" initialization
 *     \li \ref GFX_SPANSINK_USER_GUIDE_USE_CASE_2_2 "Anti-alias" initialization
 *
 *  See \ref GFX_SPANSINK_USER_GUIDE_USE_CASE_4_2 "Filtering text with a \c GFX_SPANSINKBACKCOLOR"
 *  for more details on how to use a \c GFX_SPANSINKBACKCOLOR.
 *
 *  @section GFX_SPANSINK_USER_GUIDE_USE_CASE_2_1       2.1 Non anti-alias initialization
 *  When a \c GFX_SPANSINKBACKCOLOR is initialized that way, the spans are generated with two
 *  colors (foreground and background) and are fully opaque.
 *
 *  @dontinclude test_spansink.c
	*  @until property rights
 *  @until *
 *  @skipline gfx_spansinkbackcolor
 *  @skip doxygen marker for myGetSpansinkColor
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return color;
 *  @until }
 *  @skip doxygen marker for myGetSpansinkDst
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return spansink;
 *  @until }
 *  @skip doxygen marker for myReleaseSpansink
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip void test_CodeSpan_BackcolorInit
 *  @line
 *  @skipline Initialization
 *  @until backColor
 *  @line
 *  @skipline Always initialize
 *  @until Now the spansink library
 *  @skipline spansinkOut
 *  @until 'spansink' can now be used
 *  @line (to move to next empty line)
 *  @skip 'spansink' can now be used
 *  @line (to move to next empty line)
 *  @until myReleaseSpansinkDst
 *  @until }
 *  @skip myCheckSpansink
 *  @skip }
 *  @line (to move to next empty line)
 *  @until GFX_SPANSINK_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_SPANSINK_USER_GUIDE_USE_CASE_2_2       2.2 Anti-alias initialization
 *  When a \c GFX_SPANSINKBACKCOLOR is initialized that way, a (user provided) function is
 *  used to compute the color of the spans from the foreground and background colors and
 *  from the alpha value (i.e. the ratio) of the spans.
 *
 *  @dontinclude test_spansink.c
	*  @until property rights
 *  @until *
 *  @skipline gfx_spansinkbackcolor
 *  @skip doxygen marker for myGetSpansinkColor
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return color;
 *  @until }
 *  @skip doxygen marker for myComputeColorFunc
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return color;
 *  @until }
 *  @skip doxygen marker for myGetSpansinkDst
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return spansink;
 *  @until }
 *  @skip doxygen marker for myReleaseSpansink
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip void test_CodeSpan_BackcolorInit
 *  @line
 *  @skipline Initialization
 *  @until backColor
 *  @line
 *  @skipline Always initialize
 *  @until Now the spansink library
 *  @skipline spansinkOut
 *  @until backColor
 *  @skip 'spansink' can now be used
 *  @line (to move to next empty line)
 *  @until }
 *  @skip myCheckSpansink
 *  @skip }
 *  @line (to move to next empty line)
 *  @until GFX_SPANSINK_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @}
 */

/**
 *  @page GFX_SPANSINK_USER_GUIDE_USE_CASE_3            GFX_SPANSINKCLIP initialization
 *  @{
 *
 *  A \c GFX_SPANSINKCLIP is initialized from a region that will be used to clip the spans.
 *
 *  See \ref GFX_SPANSINK_USER_GUIDE_USE_CASE_4_2 "Filtering text with a \c GFX_SPANSINKCLIP"
 *  for more details on how to use a \c GFX_SPANSINKCLIP.
 *
 *  @dontinclude test_spansink.c
	*  @until property rights
 *  @until *
 *  @skipline gfx_spansinkclip
 *  @skip doxygen marker for myGetSpansinkDst
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return spansink;
 *  @until }
 *  @skip doxygen marker for myReleaseSpansink
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetSpansinkClipRegion
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeSpan_ClipInit
 *  @line
 *  @skipline Initialization
 *  @until clipRegion
 *  @line
 *  @skipline Always initialize
 *  @until Now the region library
 *  @skipline spansinkOut
 *  @until myReleaseSpansinkDst
 *  @until }
 *  @skip myCheckSpansink
 *  @skip }
 *  @line (to move to next empty line)
 *  @until GFX_SPANSINK_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @}
 */

/**
 *  @page GFX_SPANSINK_USER_GUIDE_USE_CASE_4            4   GFX_SPANSINK Use of the GFX_SPANSINK API
 *  @{
 *
 *  This chapter will help you with:
 *     \li Generating spans \ref GFX_SPANSINK_USER_GUIDE_USE_CASE_4_1 "from a region"
 *     \li  \ref GFX_SPANSINK_USER_GUIDE_USE_CASE_4_2 "Filtering text" with a \c GFX_SPANSINKBACKCOLOR and a \c GFX_SPANSINKCLIP
 *
 *  @section GFX_SPANSINK_USER_GUIDE_USE_CASE_4_1       4.2 Generating Spans from a region
 *
 *  The \e GFX_SPANSINK can be used to generate spans from a region.
 *
 *  @dontinclude test_spansink.c
	*  @until property rights
 *  @until *
 *  @skipline gfx_spansink
 *  @skip doxygen marker for myGetSpansinkColor
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return color;
 *  @until }
 *  @skip doxygen marker for myGetSpansinkDst
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return spansink;
 *  @until }
 *  @skip doxygen marker for myReleaseSpansink
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetSpansinkClipRegion
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeSpan_Use1
 *  @line
 *  @skipline Generating spans from a region
 *  @until row
 *  @line
 *  @skipline Always initialize
 *  @until Now the region library
 *  @skipline spansinkOut
 *  @until myReleaseSpansinkDst
 *  @until }
 *  @skip myCheckSpansink
 *  @skip }
 *  @line (to move to next empty line)
 *  @until GFX_SPANSINK_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @image html complexe.png "input image"
 *
 *  With the above image taken as input region, this code will produce the grey spans
 *  of the next picture.
 *
 *  @image html test_spansink_1.png "Spanning a region"
 *
 *
 *  @section GFX_SPANSINK_USER_GUIDE_USE_CASE_4_2       4.2 Using filtering spansinks
 *
 *  \c GFX_SPANSINKBACKCOLOR and \c GFX_SPANSINKCLIP can be used to filter spans.
 *
 *  @dontinclude test_spansink.c
	*  @until property rights
 *  @until *
 *  @skipline gfx_spansinkclip
 *  @until gfx_spansinkbackcolor
 *  @skipline gfx_font
 *  @skip doxygen marker for myGetString
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myString;
 *  @until }
 *  @skip doxygen marker for myGetFont
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return font;
 *  @until }
 *  @skip doxygen marker for myReleaseFont
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetSpansinkColor
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return color;
 *  @until }
 *  @skip doxygen marker for myGetSpansinkDst
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return spansink;
 *  @until }
 *  @skip doxygen marker for myReleaseSpansink
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return;
 *  @until }
 *  @skip doxygen marker for myGetSpansinkClipRegion
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeSpan_Use2
 *  @line
 *  @skipline Filtering spans
 *  @until layout
 *  @line
 *  @skipline Always initialize
 *  @until Now the region library
 *  @skipline spansinkOut
 *  @until 'spansink' can now be used
 *  @skip myCheckSpansink
 *  @line (to move to next empty line)
 *  @until myReleaseSpansinkDst
 *  @until }
 *  @skip myCheckSpansink
 *  @skip }
 *  @line (to move to next empty line)
 *  @until GFX_SPANSINK_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @image html complexe.png "clip image"
 *
 *  @image html test_spansink_source.png "input text"
 *
 *  With the above image taken as clip region, this code will filter the above text
 *  as shown in the below picture.
 *
 *  @image html test_spansink_result.png "Filtered text"
 *
 *  @}
 */


/**
 *  @addtogroup GFX_SPANSINK
 *  @{
 *
 * \c GFX_SPANSINK is an interface designed to be used by complex graphics rendering
 * like text.
 * It is well adapted to line by line rendering, and allows antialiased rendering.
 *
 * The API includes five functions:
 *  \li \ref GFX_SPANSINK_StartFunc "start": starts a new span sequence
 *  \li \ref GFX_SPANSINK_ColorChangeFunc "color change": notify a span colour modification
 *  \li \ref GFX_SPANSINK_LineChangeFunc "line change": notify a span line modification
 *  \li \ref GFX_SPANSINK_SpanFunc "span": indicate which parts of a line need to be drawn
 *  \li \ref GFX_SPANSINK_EndFunc "end": ends a span sequence
 *
 * The API defines two types of \c SpanSink:
 *   \li \ref GFX_SPANSINK_SpanSink "The basic or final SpanSink".
 *   \li \ref GFX_SPANSINK_SpanSinkFilter "The filter or intermediate SpanSink" that redirect its spans
 *       to another \c SpanSink or \c SpanSinkFilter.
 *
 * Code examples of these operations are given in the \ref GFX_SPANSINK_USER_GUIDE "user guide".
 */

/**
 *  \c SpanSink defines an interface that can be used by shape renderers to draw
 *  graphics independently from current pixel format.
 *
 *  When producing spans to draw something, we may want to alter the final drawing
 *  based on client's specification or current time environment. \n
 *  \c SpanSinkFilter have been created as intermediate \c SpanSink for that purpose.
 *  They can be chained together, the output of one being the input of the other, thus
 *  dynamically changing the final drawing of the same initial spans.
 *
 */

/*-----------------------------------------------------------------------------*/
/**  @name Opacity alpha values
     @{
*/
#define GFX_SPANSINK_MAX_ALPHA              255U     /*!< @brief Full alpha */
#define GFX_SPANSINK_MEDIUM_ALPHA           127U     /*!< Half alpha */
#define GFX_SPANSINK_MIN_ALPHA              0U       /*!< @brief No alpha */
/** @} */


/**
 * @name Component return codes
 * @{
 */
#define GFX_SPANSINK_STATUS_OK               SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SPANSINK_IF_ID, SEVERITY_NONE,   0)                        /*!< @brief No error */
#define GFX_SPANSINK_STATUS_NO_WORK          SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SPANSINK_IF_ID, SEVERITY_NONE,   GFX_STATUS_NO_WORK)       /*!< @brief \ref GFX_STATUS_NO_WORK "No work to do". Not an error.
                                                                                                                                                        Used as an optimization by the \e SpanSink \e API to differentiate
                                                                                                                                                        from the GFX_SPANSINK_STATUS_OK regular ::GFX_SPANSINK_STATUS_OK status */
#define GFX_SPANSINK_STATUS_BAD_ARGUMENT     SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SPANSINK_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_ARGUMENT)  /*!< @brief \ref GFX_STATUS_BAD_ARGUMENT "Bad argument" */
#define GFX_SPANSINK_STATUS_BAD_VALUE        SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SPANSINK_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_VALUE)     /*!< @brief \ref GFX_STATUS_BAD_VALUE "Bad value" */
#define GFX_SPANSINK_STATUS_ERROR            SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SPANSINK_IF_ID, SEVERITY_SEVERE, GFX_STATUS_ERROR)         /*!< @brief \ref GFX_STATUS_ERROR "Some error occurred" */
#define GFX_SPANSINK_STATUS_INTERNAL         SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SPANSINK_IF_ID, SEVERITY_SEVERE, GFX_STATUS_INTERNAL)      /*!< @brief \ref GFX_STATUS_INTERNAL "Internal error" */
#define GFX_SPANSINK_STATUS_MEMORY           SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SPANSINK_IF_ID, SEVERITY_SEVERE, GFX_STATUS_MEMORY)        /*!< @brief \ref GFX_STATUS_MEMORY "Memory error" */
#define GFX_SPANSINK_STATUS_NOT_FOUND        SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SPANSINK_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_FOUND)     /*!< @brief \ref GFX_STATUS_NOT_FOUND "Not found" */
#define GFX_SPANSINK_STATUS_NOT_SUPPORTED    SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SPANSINK_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_SUPPORTED) /*!< @brief \ref GFX_STATUS_NOT_SUPPORTED "Request is not supported" */
#define GFX_SPANSINK_STATUS_UNDEFINED        SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SPANSINK_IF_ID, SEVERITY_SEVERE, GFX_STATUS_UNDEFINED)     /*!< @brief \ref GFX_STATUS_UNDEFINED "Undefined" */

/** @} */


/*-----------------------------------------------------------------------------*/
/** @brief A structure used to describe a horizontal span during drawing
*/
typedef struct GFX_SPANSINK_SpanTag
{
  int16_t    dx;     /*!< Span horizontal start position, in pixels. This is always >= 0, and is
                       relative to the value of \c aX0 passed by the GFX_SPANSINK_LineChangeFunc() function. */
  uint16_t   width;  /*!< Span width in pixels */
  uint8_t    alpha;  /*!< Span opacity value range from ::GFX_SPANSINK_MIN_ALPHA to ::GFX_SPANSINK_MAX_ALPHA.
                       ::GFX_SPANSINK_MIN_ALPHA means completely transparent and ::GFX_SPANSINK_MAX_ALPHA
                       fully-opaque. \n
                       Intermediate values correspond to alpha-blending. */
  uint32_t   color;  /*!< Span colour, unmodified by alpha. This is the same than the latest
                       value passed by the GFX_SPANSINK_ColorChangeFunc() function. */
} GFX_SPANSINK_Span;


/** @cond PRIVATE_API */
/**
 * @brief Returns the GFX Spansink version string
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
extern SYSTEM_STATUS GFX_SPANSINK_GetVersionString (char *pStaticVersionString);
/** @endcond */ /* PRIVATE_API */


/**
 * @brief Initialises the SPANSINK library.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa \ref GFX_SPANSINK_USER_GUIDE_USE_CASE_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_SPANSINK_Init (void);


/**
 * @brief Terminates the SPANSINK library.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa \ref GFX_SPANSINK_USER_GUIDE_USE_CASE_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_SPANSINK_Term (void);

/**
  @brief API function called when a renderer starts some spanning.

  Used to start a new span sequence, it indicates the rendering rectangle area.

  It must return ::GFX_SPANSINK_STATUS_OK if there is some work to do,
  depending on the size defined by \a aXTopLeft, \a aYTopLeft, \a aXBottomRight
  and \a aYBottomRight, or ::GFX_SPANSINK_STATUS_NO_WORK if there
  is nothing to do (this may happen in the case of \b SpanSinkFilter),
  or ::GFX_SPANSINK_STATUS_ERROR if an error occurred.
  (\a aXTopLeft, \a aYTopLeft) is the top left corner of the area, inside
  that area, whereas (\a aXBottomRight, \a aYBottomRight) is the OUTSIDE
  bottom right corner of the area:

  In case ::GFX_SPANSINK_STATUS_NO_WORK is returned, the span generator may stop generating
  the spans and simply call the \ref GFX_SPANSINK_EndFunc "end function".

  <table border=0 cellspacing=0 bgcolor="#f2f2ff">
  <tr valign=baseline><td></td>             <td></td> <td>aXTopLeft</td>                     <td></td> <td>aXBottomRight</td></tr>
  <tr valign=baseline><td></td>             <td></td><td>v</td>                             <td></td> <td>v</td>         </tr>
  <tr valign=baseline><td></td>             <td></td> <td>______________________________</td><td></td> <td></td>             </tr>
  <tr valign=baseline><td>aYTopLeft</td>    <td>></td><td>|X</td>                            <td>|</td> <td></td>             </tr>
  <tr valign=baseline><td></td>             <td></td> <td>|</td>                             <td>|</td><td></td>             </tr>
  <tr valign=baseline><td></td>             <td></td> <td>|</td>                             <td>|</td><td></td>             </tr>
  <tr valign=baseline><td></td>             <td></td> <td>|</td>                             <td>|</td><td></td>             </tr>
  <tr valign=baseline><td></td>             <td></td> <td>|_____________________________</td><td>|</td><td></td>             </tr>
  <tr valign=baseline><td>aYBottomRight</td><td>></td><td></td>                              <td></td> <td>X</td>             </tr>
  </table>

  @param[in] aTarget       A user-provided pointer to the destination surface. Must not be \e NULL.
  @param[in] aXTopLeft     x coordinate of the top left corner of the area.
  @param[in] aYTopLeft     y coordinate of the top left corner of the area.
  @param[in] aXBottomRight x coordinate of the first pixel after the bottom right corner of the area.
  @param[in] aYBottomRight y coordinate of the first pixel below the bottom right corner of the area.

  @retval ::GFX_SPANSINK_STATUS_OK       OK.
  @retval ::GFX_SPANSINK_STATUS_NO_WORK  OK. There is nothing to do for the specified area. Can be used to
                                             speed up the process of the span generation.
  @retval ::GFX_SPANSINK_STATUS_ERROR    KO. An error occurred.

  @cond THIS_IS_NOT_TO_BE_DOCUMENTED

                     aXTopLeft                      aXBottomRight
                     v                              v
    aYTopLeft     -> *******************************
                     *                             *
                     *                             *
                     *                             *
                     *                             *
                     *******************************
    aYBottomRight ->

  @endcond
*/
typedef SYSTEM_STATUS (*GFX_SPANSINK_StartFunc) (void *aTarget, int16_t aXTopLeft, int16_t aYTopLeft, int16_t aXBottomRight, int16_t aYBottomRight);


/** @brief API function called each time the renderer needs to set the current drawing colour.

  It will always be called at least once when drawing starts.

  @param[in] aTarget       A user-provided pointer to the destination surface. Must not be \e NULL.
  @param[in] aColor        The colour, as formatted by the destination surface.
*/
typedef void (*GFX_SPANSINK_ColorChangeFunc) (void *aTarget, uint32_t aColor);


/** @brief API function called when a new scanline is started.

  It is used to indicate which line will be used for spans rendering
  inside rendering rectangle area.

  It must return ::GFX_SPANSINK_STATUS_OK if there is some work to do, or
  ::GFX_SPANSINK_STATUS_NO_WORK if there is nothing to do (this may happen in the
  case of SpanSinkFilter), or ::GFX_SPANSINK_STATUS_ERROR if an error occurred. \n
  Scanlines are swept from top-to-bottom, i.e. in increasing Y order.

  In case ::GFX_SPANSINK_STATUS_NO_WORK is returned, the span generator may stop generating
  the spans for that line and start processing the next line.

  @param[in] aTarget       A user-provided pointer to the destination surface. Must not be \e NULL.
  @param[in] aY            The current line number. 0 for top-most.
  @param[in] aX0           The left-most horizontal position, in pixels, where we will
                           likely draw for that line.
  @param[in] aWidth0       The maximum width, in pixels, where we will draw for that line.

  @retval ::GFX_SPANSINK_STATUS_OK       OK.
  @retval ::GFX_SPANSINK_STATUS_NO_WORK  OK. There is nothing to do for the specified scan-line.
                                             Can be used to speed up the process of the span generation.
  @retval ::GFX_SPANSINK_STATUS_ERROR    KO. An error occurred.
*/
typedef SYSTEM_STATUS (*GFX_SPANSINK_LineChangeFunc) (void *aTarget, int16_t aY, int16_t aX0, uint16_t aWidth0);


/** @brief API function called each time the renderer wants to draw one or more horizontal spans on the current scanline.

  This function indicates which parts of the current line need to be rendered.
  It may be called several times per line, when there are a lot of spans to draw on one line.

  It is recommended but not mandatory that the spans of a line sent to a \c GFX_SPANSINK through
  that function (either in a single call or in several calls) be sorted according to their dx.

  @param[in] aTarget       A user-provided pointer to the destination surface. Must not be \e NULL.
  @param[in] aSinkSpans    Arrays of horizontal spans.
  @param[in] aCount        Number of spans in array \a aSinkSpans.
*/
typedef void (*GFX_SPANSINK_SpanFunc) (void *aTarget, GFX_SPANSINK_Span *aSinkSpans, uint32_t aCount);


/** @brief API function called each time the renderer completes the drawing.

  @param[in] aTarget       A user-provided pointer to the destination surface. Must not be \e NULL.
*/
typedef void (*GFX_SPANSINK_EndFunc) (void *aTarget);



/*-----------------------------------------------------------------------------*/
/*  Fields of the SpanSink object                                              */
#define GFX_SPANSINK_CORE                                                                                  \
  void                         *target;           /* Private field. The destination surface */                            \
  uint32_t                      color;            /* Private field. The current pixel colour, as formatted by the target */ \
  GFX_SPANSINK_StartFunc        sinkStart;        /* Private field. The start function. Must not be NULL */               \
  GFX_SPANSINK_ColorChangeFunc  sinkColorChange;  /* Private field. The colorChange function. Must not be NULL */         \
  GFX_SPANSINK_LineChangeFunc   sinkLineChange;   /* Private field. The lineChange function. Must not be NULL */          \
  GFX_SPANSINK_SpanFunc         sinkSpan;         /* Private field. The span function. Must not be NULL */                \
  GFX_SPANSINK_EndFunc          sinkEnd;          /* Private field. The end function. Must not be NULL */                 \


/** @brief Define the SpanSink object

  The object itself is private and its fields should not be directly accessed.
*/
typedef struct GFX_SPANSINK_SpanSinkTag
{
  GFX_SPANSINK_CORE                               /* Private field. The basic \c SpanSink fields. @sa ::GFX_SPANSINK_CORE */
} GFX_SPANSINK_SpanSink;



/*-----------------------------------------------------------------------------*/
/*  Fields of the SpanSinkFilter object                                        */
#define GFX_SPANSINK_FILTER_CORE                                                                       \
  GFX_SPANSINK_CORE                               /* Private field. The basic \c SpanSink fields. @sa ::GFX_SPANSINK_CORE */ \
  GFX_SPANSINK_SpanSink        *output;           /* Private field. The destination GFX_SPANSINK. Must not be NULL */ \


/** @brief Define the SpanSinkFilter object.

  The object itself is private and its fields should not be directly accessed.
*/
typedef struct GFX_SPANSINK_SpanSinkFilterTag
{
  GFX_SPANSINK_FILTER_CORE                        /* Private field. The basic \c SpanSinkFilter fields. @sa ::GFX_SPANSINK_FILTER_CORE */
} GFX_SPANSINK_SpanSinkFilter;
/** @} */

#ifdef __cplusplus
};
#endif

#endif /* GFX_SPANSINK_H_ */
