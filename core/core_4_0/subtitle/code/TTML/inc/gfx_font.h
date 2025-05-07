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
#ifndef GFX_FONT_H_
#define GFX_FONT_H_

#ifdef GFX_NO_FONT
#error "GFX_FONT API is not part of that profile"
#endif

#ifndef ENABLE_TTML_SUBTITLES
#include <stdint.h>
#include <gfx_common.h>
#include <gfx_region.h>
#include <gfx_spansink.h>
#include <system_common.h>
#include <systemstring.h>
#else
#include <gfx_common.h>
#include <gfx_region.h>
#include <gfx_spansink.h>
//#include <systemstring.h>
#endif


#ifdef __cplusplus
extern "C" {
#endif


/**
 * @if STANDALONE_ICD
 *   @mainpage GFX_FONT GFX_FONT Interface
 *
 *   @par Darwin Platform Components
 *   - @ref GFX_FONT
 * @endif
 */


/**
 * @if STANDALONE_ICD
 *   @defgroup GFX_FONT                 GFX_FONT (Font Management)
 *   @ingroup GFX
 * @endif
 */


/**
 *  @if STANDALONE_ICD
 *    @defgroup GFX_FONT_CONTROL         Control
 *    @ingroup GFX_FONT
 * @endif
 */


/**
 *  @if STANDALONE_ICD
 *    @defgroup GFX_FONT_LIST            Fonts list
 *    @ingroup GFX_FONT
 * @endif
 */


/**
 *  @if STANDALONE_ICD
 *    @defgroup GFX_FONT_FONT            Font
 *    @ingroup GFX_FONT
 * @endif
 */


/**
 *  @if STANDALONE_ICD
 *    @defgroup GFX_FONT_LAYOUT          Text layout
 *    @ingroup GFX_FONT
 * @endif
 */


/**
 *  @if STANDALONE_ICD
 *    @defgroup GFX_FONT_RENDERER        Font renderer
 *    @ingroup GFX_FONT
 *  @endif
 */


/**
 *  @page GFX_FONT_USER_GUIDE GFX_FONT User Guide
 *  @{
 *
 *  In order to be able to draw a string with the \c GFX  \c FONT \c API, you need to:
 *     \li \ref GFX_FONT_USER_GUIDE_LIBRARY_1 "Initialize the font library",
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_1_1 "Create a font list object",
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_1_2 "Load a font file" into a font list,
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_1 "Create a font object",
 *     \li Possibly \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2 "configure your font object",
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT "Create a layout object",
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER "Create a font renderer",
 *     \li And finally \ref GFX_FONT_USER_GUIDE_DRAWING "draw the string".
 *
 *  This user guide will help you with:
 *     \li \ref GFX_FONT_USER_GUIDE_LIBRARY "Manage the font library".
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_1_1 "Create" and \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_1_2 "configure" a font list object.
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_1 "Create" and \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2 "configure" a font object.
 *     \li \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO "Get and set general information from/to a font object".
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_1 "Create" and \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_2 "configure" a layout object.
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER "Create and configure a renderer object".
 *     \li \ref GFX_FONT_USER_GUIDE_DRAWING "Draw a string".
 *
 *  @}
 */
/**
 *  @page GFX_FONT_USER_GUIDE_LIBRARY                    Font Library management
 *  @{
 *
 *  @section GFX_FONT_USER_GUIDE_LIBRARY_1               Font library initialization
 *  The \c GFX_FONT library should always be initialized before any use of one of the \c GFX_FONT \c API functions. \n
 *  Once this initialization has been performed, the user may use the \c GFX_FONT library for text drawing. \n
 *  The user has the possibility to free the memory used by the font engine caches by calling GFX_FONT_FlushCaches().
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip void test_CodeFont_LiBManagement
 *  @line
 *  @skipline Initialization
 *  @until status
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @}
 */
/**
 *  @page GFX_FONT_USER_GUIDE_CREATE_FONT_LIST           Font List creation and configuration
 *  @{
 *
 *  A ::GFX_FONT_List object is used to store informations about font files.
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_1
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_1_1
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_1_2
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_2
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_3
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_3_1
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_3_2
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_4
 *
 *  @section GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_1        1.  Font list creation and populating
 *  @subsection GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_1_1   1.1 Create a font list
 *  To draw a text, a font list should be created using GFX_FONT_LIST_Create(). \n
 *  To avoid memory leaks, the user should free the ressources used by a font list object
 *  by calling GFX_FONT_LIST_Destroy(). \n
 *  Note that the font library doesn't keep any reference to the font list objects that have been created.
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip void test_CodeFont_FontListCreate
 *  @line
 *  @skipline Font list creation
 *  @until *file
 *  @line
 *  @skipline Always initialize
 *  @until If the list was successfully created
 *  @skipline Destroy the list
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @subsection GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_1_2   1.2 Load a font file into a font list
 *  A minimum of one font file should be loaded using its path into the font list object by calling GFX_FONT_LIST_AddFile(). \n
 *  Font files can be removed from the font list object with GFX_FONT_LIST_RemoveFile().
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip void test_CodeFont_FontListCreate
 *  @line
 *  @skipline Font list creation
 *  @until *file
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_2      2 Duplicate a font list
 *  A font list object can be duplicated by calling GFX_FONT_LIST_Duplicate(). \n
 *  This new font list object has the same references to the font files as the source one. \n
 *  Note that this duplicated font list should also been freed by the user.
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip void test_CodeFont_FontListDuplicate
 *  @line
 *  @skipline Font list duplication
 *  @until *file
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_3      3 Get informations from a font list
 *  Some informations can be retrieved from a font list.
 *
 *  @subsection GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_3_1         3.1 Get the font families loaded into a font list
 *  The font families names loaded into a font list can be retrieved with GFX_FONT_LIST_GetFamilies(). \n
 *  This function allocates and returns a pointer to an array of family names. \n
 *  To free the memory used by this array GFX_FONT_LIST_ReleaseFamilies() should be called. \n
 *  Typically this function may be used to get a family name from a font list in order to create a GFX Font object.
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip void test_CodeFont_FontListGetFamilies
 *  @line
 *  @skipline Get the family names
 *  @until nbFamilies
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @subsection GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_3_2         3.2 Get the families styles from a font list
 *  The available styles for a family name loaded into a font list can be retrieved with GFX_FONT_LIST_GetFamilyStyles(). \n
 *  This function allocates and returns a pointer to an array of styles. \n
 *  To free the memory used by this array the function GFX_FONT_LIST_ReleaseFamilyStyles() should be called.
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip void test_CodeFont_FontListGetFamilyStyles
 *  @line
 *  @skipline Get the family styles
 *  @until nbStyles
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_4      4 Font lists example
 *  The following example shows the case where:
 *    \li Two font lists "Font List 1" and "Font List 2" are created.
 *    \li The font files 'file1' and 'file2' are added to Font List 1.
 *    \li The font files 'file2' and 'file3' are added to Font List 2.
 *    \li Retrieve informations from these two font lists.
 *  Where 'file1', 'file2' and 'file3' are valid font file names.
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip void test_CodeFont_FontListExample
 *  @line
 *  @skipline Font list example
 *  @until i, j
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  With valid font files, this code can produce the following log.
 *
 *  @image html test_font_list1.png  "Figure1 : Font Lists Example"
 *
 *  The call to GFX_FONT_LIST_GetFamilies() for "Font List 1" returns an arrays with : "Arial" and "Traditional Arabic". \n
 *  The call to GFX_FONT_LIST_GetFamilies() for "Font List 2" returns an arrays with : "Traditional Arabic" and "Jokerman". \n
 *
 *  The call to GFX_FONT_LIST_GetFamilyStyles() for "Font List 1" and family name "Arial" returns an arrays with : ::GFX_FONT_StyleBold. \n
 *  The call to GFX_FONT_LIST_GetFamilyStyles() for "Font List 2" and family name "Jokerman" returns an arrays with : ::GFX_FONT_StyleRegular.
 *
 *  @image html test_font_list2.png  "Figure2 : Font Lists Example Result"
 *
 *  @}
 */
/**
 *  @page GFX_FONT_USER_GUIDE_CREATE_FONT                Font object creation and configuration
 *  @{
 *
 *  The ::GFX_FONT_Font object is used to store all the informations related to a drawing context. \n
 *  These informations concerns:
 *    \li the family \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_3_1 "name" and \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_3_2 "style".
 *    \li the \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_1 "size of the characters".
 *    \li the \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_4 "anchor type".
 *    \li the \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_1 "writing direction".
 *    \li the \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_3 "aspect ratio".
 *    \li the \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_5 "font metrics".
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_1
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_1.1
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_1.2
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_1.3
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_1
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_2
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_3
 *
 *  @section GFX_FONT_USER_GUIDE_CREATE_FONT_1           1.  Font Creation
 *
 *  A font object can be created from scratch a font list, or it can be copied or duplicated from
 *  another font object.
 *
 *  @subsection GFX_FONT_USER_GUIDE_CREATE_FONT_1_1         1.1 Font Creation from a font list
 *  The creation of a font object requires:
 *    \li A \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST "font list".
 *    \li The font \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_3_1 "family name" to be used and which should be loaded into the font list.
 *    \li The \ref GFX_FONT_Style " font style" to be used.
 *
 *  In order to free the memory used by the font objects, they must be destroyed once
 *  they are not used anymore.
 *
 *  Note that the family name, the font name and the face name can be used interchangeably.
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip void test_CodeFont_FontCreate
 *  @line
 *  @skipline Font creation
 *  @until style
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @subsection GFX_FONT_USER_GUIDE_CREATE_FONT_1_2         1.1 Font copy from a font object
 *  A font object can be copied into an already created font object with GFX_FONT_Copy().
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip void test_CodeFont_FontCopy
 *  @line
 *  @skipline Font creation
 *  @until style1
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @subsection GFX_FONT_USER_GUIDE_CREATE_FONT_1_3         1.1 Font Creation from a font object
 *  A font object can be duplicated with GFX_FONT_Duplicate(). \n
 *  This duplicated object should also be destroyed when no more useful.
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip void test_CodeFont_FontDuplicate
 *  @line
 *  @skipline Font creation
 *  @until style
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @section GFX_FONT_USER_GUIDE_CREATE_FONT_2           2.  Font configuration
 *  @subsection GFX_FONT_USER_GUIDE_CREATE_FONT_2_1      2.1 Size Configuration
 *  The character size to be used by a font object can be controlled either by :
 *    \li GFX_FONT_SetCharacterHeight() to change the font height.
 *    \li GFX_FONT_SetCharacterWidth() to change the font width.
 *    \li GFX_FONT_SetCharacterSize() to change both the font width and height.
 *
 *  To retrieve these informations call :
 *    \li GFX_FONT_GetCharacterHeight() to get the character height.
 *    \li GFX_FONT_GetCharacterWidth() to get the character width.
 *    \li GFX_FONT_GetCharacterSize() to get the character size.
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip void test_CodeFont_FontSizeConfiguration
 *  @line
 *  @skipline Font size configuration
 *  @until mySize
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @subsection GFX_FONT_USER_GUIDE_CREATE_FONT_2_2      2.2 Font Name and Style Configuration
 *
 *  The family name used by a font object is the font family set at the creation of the font object but it can be changed with GFX_FONT_SetName(). \n
 *  The style ::GFX_FONT_Style used by font objects can be set with GFX_FONT_SetStyle(), and retrieved with GFX_FONT_GetStyle().
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip void test_CodeFont_FontStyleConfiguration
 *  @line
 *  @skipline Font style configuration
 *  @until style1
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @subsection GFX_FONT_USER_GUIDE_CREATE_FONT_2_3      2.3 Aspect Ration Configuration
 *
 *  The aspect ratio ::GFX_FONT_AspectRatio used by font object can be set with GFX_FONT_SetAspectRatio, this value is retrieved using GFX_FONT_GetAspectRatio()
 *  or GFX_FONT_SetAspectRatioDouble(). \n
 *  Its value can be retrieved with GFX_FONT_GetAspectRatioDouble().
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip void test_CodeFont_FontAspectRatioConfiguration
 *  @line
 *  @skipline Font aspect ratio configuration
 *  @until myAspectRatioDouble
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @}
 */
/**
 *  @page GFX_FONT_USER_GUIDE_FONT_GET_INFO              Font object General Informations
 *  @{
 *
 *  The font object contains many attributes which impact text rendering, such as :
 *     \li Writing Direction.
 *     \li Antialiasing.
 *     \li Encoding.
 *     \li Anchor Type.
 *
 *  Other informations such as the font metrics ::GFX_FONT_Metrics and the font bounding box
 *  ::GFX_FONT_BoundingBox can be retrieved from the font object.
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_1
 *     \li \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_2
 *     \li \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_3
 *     \li \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_4
 *     \li \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_5
 *     \li \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_5_1
 *     \li \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_5_2
 *
 *  @section GFX_FONT_USER_GUIDE_FONT_GET_INFO_1         1.  Writing Direction
 *  The writing direction determines the orientation of the text rendering. \n
 *  By default the ::GFX_FONT_WD_Left2Right is used. \n
 *  But in some contexts, this attribute may be changed.
 *  In particular, in some mixed languages contexts, when writing texts with Arabic or Hebrew
 *  characters, in a single line text will be written with mixed directionality, and the
 *  ::GFX_FONT_WD_Right2LeftBidirectional should be used. \n
 *  Call GFX_FONT_SetWritingDirection() to set this attribute and GFX_FONT_GetWritingDirection()
 *  to retrieve it.
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip void test_CodeFont_FontWritingDirectionConfiguration
 *  @line
 *  @skipline Font writing direction configuration
 *  @until writingDirection
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_FONT_USER_GUIDE_FONT_GET_INFO_2         2.  Antialiasing
 *  The \c GFX_FONT API provides an antialiasing feature which is enabled when the antialiasing attribute is set to true. \n
 *  By default the antialiasing is enabled. \n
 *  Call GFX_FONT_SetAntialiasing() to change this attribute and GFX_FONT_GetAntialiasing()
 *  to retrieve it.
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip void test_CodeFont_FontAntiAliasConfiguration
 *  @line
 *  @skipline Font anti-alias configuration
 *  @until antiAlias
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_FONT_USER_GUIDE_FONT_GET_INFO_3         3.  Encoding
 *  The encoding attribute stands for the method used for converting bytes to characters. \n
 *  By default the ::SYSTEMSTRING_ENCODING_UTF8 is used. \n
 *  This attribute can be changed with GFX_FONT_SetEncoding() and retrieved with GFX_FONT_GetEncoding().
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip void test_CodeFont_FontEncodingConfiguration
 *  @line
 *  @skipline Font encoding configuration
 *  @until encoding
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_FONT_USER_GUIDE_FONT_GET_INFO_4         4.  Anchor Type
 *
 *  The ::GFX_FONT_Anchor attribute controls how the text will be positionned regarding to the line baseline.
 *
 *  When set to ::GFX_FONT_AnchorHorizontalBaseline, the layout \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_3 "adjust_y" metric is considered which is not the case for ::GFX_FONT_AnchorTopLeft.
 *
 *    @image html test_font_anchortype_baseline.png  "Figure3 : Text drawn using GFX_FONT_AnchorHorizontalBaseline"
 *    @image html test_font_anchortype_topleft.png  "Figure4 : Text drawn using GFX_FONT_AnchorTopLeft"
 *
 *  By default ::GFX_FONT_AnchorTopLeft is used. \n
 *  This value can be set with GFX_FONT_SetAnchortype() and retrieved with GFX_FONT_GetAnchortype().
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip doxygen marker for myGetAnchorType
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return anchorType;
 *  @until }
 *  @skip void test_CodeFont_FontAnchorTypeConfiguration
 *  @line
 *  @skipline Font anchor type configuration
 *  @until anchorType
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_FONT_USER_GUIDE_FONT_GET_INFO_5         5.  Metrics
 *
 *  @subsection GFX_FONT_USER_GUIDE_FONT_GET_INFO_5_1    5.1 Definitions
 *
 *  Several font metrics are defined in order to facilitate the use of fonts. \n
 *  Some of them are defined for all glyphs of a given face font, and others depend on each glyph. \n
 *  The metrics referenced in the ::GFX_FONT_Font object are relevant to all the font face glyphs.
 *  That is, these metrics are the same for all font glyphs and are independent from the size, style and so one.
 *
 *   \li \b Ascent:
 *        The distance from the baseline to the top of most alphanumeric characters.
 *        Some characters in the font may extend above this distance.
 *        It is a positive value, due to the grid's orientation with the Y axis going upwards.
 *   \li \b Descent:
 *        The distance from the baseline to the bottom of most alphanumeric characters.
 *        Some characters in the font may extend below this distance.
 *        This is a negative value, due to the grid's orientation.
 *   \li \b Height:
 *        The standard height of a line of text in this font.
 *        It is the distance that must be placed between two lines of text.
 *   \li \b Leading:
 *        The space above the font's ascent which may include accents or other marks.
 *        The baseline-to-baseline distance should be computed as:
 *        Height = ascent - descent + leading
 *
 *  All previous metrics can be get with GFX_FONT_GetMetrics().
 *
 *  The position of metrics is almost always the same for font files but there are some fonts which don't respect those rules.
 *
 *  @image html test_font_metrics.png  "Figure5 : Face metrics"
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip void test_CodeFont_FontMetrics
 *  @line
 *  @skipline Font metrics
 *  @until metrics
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @section GFX_FONT_USER_GUIDE_FONT_GET_INFO_5_2       5.2 Bounding Box
 *
 *  The bounding box is an imaginary box that encloses all glyphs from the font,
 *  usually as tightly as possible. \n
 *  It is represented by four fields, namely \c xMin, \c yMin, \c xMax and \c yMax. \n
 *  GFX_FONT_GetBoundingBox() enables to access a ::GFX_FONT_BoundingBox object that contains all these values.
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip void test_CodeFont_FontBoundingBox
 *  @line
 *  @skipline Font bounding box
 *  @until bbox
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @}
 */
/**
 *  @page GFX_FONT_USER_GUIDE_CREATE_LAYOUT              Font layout creation and configuration
 *  @{
 *
 *  A layout object is a set of glyphs which represent the string with the selected font face,
 *  character height, width and style. \n
 *  It knows the string bounding box and all glyphs positions and sizes. It is ready to be rendered.
 *
 *  Before creating a font layout ::GFX_FONT_Layout, a font list ::GFX_FONT_List and a font object ::GFX_FONT_Font
 *  must have been created and configured.
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_1
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_1_1
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_1_2
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_1_3
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_1_4
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_2
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_3
 *
 *  To avoid memory leaks, the user should free the ressources used by a font layout object
 *  by calling GFX_FONT_LAYOUT_Destroy().
 *
 *  @section GFX_FONT_USER_GUIDE_CREATE_LAYOUT_1         1.  Creation of a font layout
 *  A font layout can be created either by using a char* string or a SYSTEM_STRING string,
 *  and it may contain several segments.
 *
 *  @subsection GFX_FONT_USER_GUIDE_CREATE_LAYOUT_1_1    1.1 Creation of a font layout from a char* string
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip doxygen marker for myGetString
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myString;
 *  @until }
 *  @skip void test_CodeFont_FontLayoutCreate
 *  @line
 *  @skipline Font layout creation from a string
 *  @until length
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @subsection GFX_FONT_USER_GUIDE_CREATE_LAYOUT_1_2    1.2 Creation of a font layout from a SYSTEM_STRING string
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip doxygen marker for myGetString
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myString;
 *  @until }
 *  @skip void test_CodeFont_FontSystemStringLayoutCreate
 *  @line
 *  @skipline Font layout creation from a SYSTEMSTRING
 *  @until length
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @subsection GFX_FONT_USER_GUIDE_CREATE_LAYOUT_1_3    1.1 Creation of a font layout from a segmented char* string
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip doxygen marker for myGetSegmentedString
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myString;
 *  @until }
 *  @skip void test_CodeFont_FontLayoutCreateSegmented
 *  @line
 *  @skipline Font layout creation from a segmented string
 *  @until segmentFirst
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @subsection GFX_FONT_USER_GUIDE_CREATE_LAYOUT_1_4    1.2 Creation of a font layout from a segmented SYSTEM_STRING string
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip doxygen marker for myGetSegmentedString
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myString;
 *  @until }
 *  @skip void test_CodeFont_FontSystemStringLayoutCreateSegmented
 *  @line
 *  @skipline Font layout creation from a segmented SYSTEMSTRING
 *  @until segmentFirst
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @section GFX_FONT_USER_GUIDE_CREATE_LAYOUT_2         2.  Changing the text of a font layout
 *  The text used by a font layout can be changed with GFX_FONT_LAYOUT_SetText().
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip doxygen marker for myGetString
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myString;
 *  @until }
 *  @skip void test_CodeFont_FontLayoutSetText
 *  @line
 *  @skipline Configuration of the text of a font layout
 *  @until length
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_FONT_USER_GUIDE_CREATE_LAYOUT_3         3.  Font layout Get Bounds
 *  The font layout object contains metrics that are layout and glyph dependent, such as:
 *    \li \b adjust_x: The horizontal distance from the current pen position to the glyph's left bounding box edge.
 *    \li \b adjust_y: The vertical distance from the baseline to the top of the glyph's bounding box.
 *    \li \b advance_x: The horizontal distance (in pixels) by which the current pen position is
 *                      moved from one character to the next in a line of text. \n
 *                      The advance of a string is not necessarily the sum of the advances of its characters.
 *    \li \b advance_y: The vertical distance (in pixels) by which the current pen position is
 *                      moved from one character to the next in a line of text when vertical rendering.
 *
 *  @image html test_font_layout_bounds.png  "Figure6 : Glyphs metrics"
 *
 *  These attributes can be retrieved with GFX_FONT_LAYOUT_GetBounds().
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip doxygen marker for myGetString
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myString;
 *  @until }
 *  @skip void test_CodeFont_FontLayoutGetBounds
 *  @line
 *  @skipline Bounds of a font layout
 *  @until length
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @}
 */
/** @page GFX_FONT_USER_GUIDE_CREATE_RENDERER            Font renderer creation and configuration
 *  @{
 *
 *  A renderer object ::GFX_FONT_Renderer is able to parse a layout ::GFX_FONT_Layout in order to generate
 *  spans, which are then sent to a ::GFX_SPANSINK interface. \n
 *  This object is used to render a text through a layout object into a target.
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_1
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_2
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_3
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_4
 *
 *  @section GFX_FONT_USER_GUIDE_CREATE_RENDERER_1       1.  Creating a font renderer
 *  To avoid memory leaks, the user should free the ressources used by a font renderer object
 *  by calling GFX_FONT_RENDERER_Destroy().
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip void test_CodeFont_FontRendererCreate
 *  @line
 *  @skipline Font renderer creation
 *  @until renderer
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_FONT_USER_GUIDE_CREATE_RENDERER_2       2.  Setting the target of a font renderer
 *  The target to be set is the target used for rendering character pixels. \n
 *  Usually this target is a ::GFX_PAINTER. \n
 *  The renderer target can be set with GFX_FONT_RENDERER_SetTarget().
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetTarget
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myTarget;
 *  @until }
 *  @skip void test_CodeFont_FontRendererSetTarget
 *  @line
 *  @skipline Set the target
 *  @until renderer
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_FONT_USER_GUIDE_CREATE_RENDERER_3       3.  Setting the clipping region of a font renderer
 *  The renderer clipping region is used in order to limit glyph processing. \n
 *  If a glyph is not in the bounding box of the clip region, then it will not be rendered. \n
 *  If a glyph is inside the clip region bounding box, then spans are generated and clipped to the
 *  region area before sending to the ::GFX_SPANSINK interface. \n
 *  The renderer clipping region can be set with GFX_FONT_RENDERER_SetClippingRegion().
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip doxygen marker for myGetTarget
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myTarget;
 *  @until }
 *  @skip doxygen marker for myGetRegion
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myRegion;
 *  @until }
 *  @skip void test_CodeFont_FontRendererSetClippingRegion
 *  @line
 *  @skipline Set the clipping region
 *  @until renderer
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_FONT_USER_GUIDE_CREATE_RENDERER_4       4.  Setting on some font renderer effects
 *
 *  The \c GFX \c FONT \c Renderer API provides a feature to draw text with some drawing effects.
 *  The current available effects are :
 *    \li \ref GFX_FONT_RendererEffect_Normal "Normal effect", a normal rendered text.
 *    \li \ref GFX_FONT_RendererEffect_Tracing "Tracing effect", a tracing rendered text.
 *    \li \ref GFX_FONT_RendererEffect_Shadow "Shadow effect", a shadowed rendered text.
 *    \li \ref GFX_FONT_RendererEffect_Embossed "Embossed effect", an embossed rendered text.
 *    \li \ref GFX_FONT_RendererEffect_Suraround "Suraround effect", a contoured rendered text.
 *
 *  @image html test_font_renderer_effects.png  "Figure6 : Font Renderer Effects"
 *
 *  By default the ::GFX_FONT_RendererEffect_Normal is used. \n
 *  The renderer effect can be set with GFX_FONT_RENDERER_SetEffect() and retrived with
 *  GFX_FONT_RENDERER_GetEffect(). \n
 *  The color of the effect part (for example the text countour when using ::GFX_FONT_RendererEffect_Suraround)
 *  can be changed as well with GFX_FONT_RENDERER_SetEffectPixel() and retrieved with GFX_FONT_RENDERER_GetEffectPixel().
 *  The pixel passed has to be formated as specified by the target of the renderer. \n
 *  The size of the effect can also be set with GFX_FONT_RENDERER_SetEffectSize() and retrieved with GFX_FONT_RENDERER_GetEffectSize().
 *
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip fcntl.h
 *  @until MY_EFFECT_PIXEL
 *  @skip doxygen marker for myGetTarget
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myTarget;
 *  @until }
 *  @skip void test_CodeFont_FontRendererEffects
 *  @line
 *  @skipline Use of renderer effects
 *  @until renderer
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @}
 */
/**
 *  @page GFX_FONT_USER_GUIDE_DRAWING                    Draw String
 *  @{
 *
 *  To draw a text, you should proceed by steps:
 *     \li \ref GFX_FONT_USER_GUIDE_LIBRARY_1 "Initialize the font library",
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_1_1 "Create a font list",
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_1_2 "Load one or several font file(s) into the font list",
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_1 "Create a font object",
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2 "Possibly configure your font object",
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT "Create a layout object",
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_1 "Create a font renderer",
 *     \li \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_2 "Set a target to the renderer object",
 *     \li Call GFX_FONT_RENDERER_DrawText().
 *
 *  It is the responsibility of the application to make sure that the layout of the text will
 *  fit within the target's dimension. If not, the application is to
 *  \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_3 "clip" the layout.
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_FONT_USER_GUIDE_DRAWING_1
 *     \li \ref GFX_FONT_USER_GUIDE_DRAWING_2
 *     \li \ref GFX_FONT_USER_GUIDE_DRAWING_3
 *     \li \ref GFX_FONT_USER_GUIDE_DRAWING_4
 *     \li \ref GFX_FONT_USER_GUIDE_DRAWING_5
 *     \li \ref GFX_FONT_USER_GUIDE_DRAWING_6
 *
 *  @section GFX_FONT_USER_GUIDE_DRAWING_1               1.  Drawing of a string
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip fcntl.h
 *  @until MY_EFFECT_PIXEL
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip doxygen marker for myGetString
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myString;
 *  @until }
 *  @skip doxygen marker for myGetTarget
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myTarget;
 *  @until }
 *  @skip void test_CodeFont_DrawString_1
 *  @line
 *  @skipline Draw String Example 1
 *  @until length
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_Create
 *  @until SYSTEM_STATUS_IS_OK
 *  @skip Retrieve the target
 *  @until GFX_FONT_LAYOUT_Destroy
 *  @until }
 *  @until }
 *  @line (to move to next empty line)
 *  @skip }
 *  @line (to move to next empty line)
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @image html test_font_example1.png  "Figure 1: Drawing of a string"
 *
 *  @section GFX_FONT_USER_GUIDE_DRAWING_2               2.  Drawing of two strings with a single layout
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip fcntl.h
 *  @until MY_EFFECT_PIXEL
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip doxygen marker for myGetString
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myString;
 *  @until }
 *  @skip doxygen marker for myGetTarget
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myTarget;
 *  @until }
 *  @skip void test_CodeFont_DrawString_2
 *  @line
 *  @skipline Draw String Example 2
 *  @until length
 *  @line
 *  @skipline Always initialize
 *  @until Now the list is created
 *  @skip Retrieve the target
 *  @until GFX_FONT_RENDERER_Destroy
 *  @until }
 *  @until }
 *  @line (to move to next empty line)
 *  @skip }
 *  @line (to move to next empty line)
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @image html test_font_example2.png  "Figure 2: Drawing of two strings with a single layout"
 *
 *  @section GFX_FONT_USER_GUIDE_DRAWING_3               3.  Drawing of strings of different font attributes with a single layout
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip fcntl.h
 *  @until MY_EFFECT_PIXEL
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip doxygen marker for myGetString
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myString;
 *  @until }
 *  @skip doxygen marker for myGetTarget
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myTarget;
 *  @until }
 *  @skip void test_CodeFont_DrawString_3
 *  @line
 *  @skipline Draw String Example 3
 *  @until length
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_LIST_AddFile
 *  @until SYSTEM_STATUS_IS_OK
 *  @skip Retrieve the target
 *  @until GFX_FONT_RENDERER_Destroy
 *  @until }
 *  @until }
 *  @line (to move to next empty line)
 *  @skip }
 *  @line (to move to next empty line)
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @image html test_font_example3.png  "Figure 3: Drawing of strings of different font attributes with a single layout"
 *
 *  @section GFX_FONT_USER_GUIDE_DRAWING_4               4.  Drawing of strings with renderer effects
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip fcntl.h
 *  @until MY_EFFECT_PIXEL
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip doxygen marker for myGetString
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myString;
 *  @until }
 *  @skip doxygen marker for myGetTarget
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myTarget;
 *  @until }
 *  @skip void test_CodeFont_DrawString_4
 *  @line
 *  @skipline Draw String Example 4
 *  @until length
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_LIST_AddFile
 *  @until SYSTEM_STATUS_IS_OK
 *  @skip Retrieve the target
 *  @until GFX_FONT_RENDERER_Destroy
 *  @until }
 *  @until }
 *  @line (to move to next empty line)
 *  @skip }
 *  @line (to move to next empty line)
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @image html test_font_example4.png  "Figure 4: Drawing of strings with renderer effects"
 *
 *  @section GFX_FONT_USER_GUIDE_DRAWING_5               5.  Drawing of segmented strings
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip fcntl.h
 *  @until MY_EFFECT_PIXEL
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip doxygen marker for myGetSegmentedString
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myString;
 *  @until }
 *  @skip doxygen marker for myGetTarget
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myTarget;
 *  @until }
 *  @skip void test_CodeFont_DrawString_5
 *  @line
 *  @skipline Draw String Example 5
 *  @until segmentFirst
 *  @line
 *  @skipline Always initialize
 *  @until status = GFX_FONT_Create
 *  @until SYSTEM_STATUS_IS_OK
 *  @skip Retrieve the target
 *  @until GFX_FONT_LAYOUT_Destroy
 *  @until }
 *  @until }
 *  @line (to move to next empty line)
 *  @skip }
 *  @line (to move to next empty line)
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @image html test_font_example5.png  "Figure 5: Drawing of segmented strings"
 *
 *  @section GFX_FONT_USER_GUIDE_DRAWING_6               6.  Drawing of strings with non usual encoding: arabic strings
 *  @dontinclude test_font.c
 *  @until gfx_font
 *  @skip fcntl.h
 *  @until MY_EFFECT_PIXEL
 *  @skip doxygen marker for myGetFontFilePath
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myPath;
 *  @until }
 *  @skip doxygen marker for myGetFontFamilyName
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myFamilyName;
 *  @until }
 *  @skip doxygen marker for myGetStyle
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myStyle;
 *  @until }
 *  @skip doxygen marker for myGetString
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myString;
 *  @until }
 *  @skip doxygen marker for myGetTarget
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return myTarget;
 *  @until }
 *  @skip void test_CodeFont_DrawString_6
 *  @line
 *  @skipline Draw String Example 6
 *  @until length1
 *  @line
 *  @skipline Always initialize
 *  @until GFX_FONT_SetWritingDirection
 *  @until SYSTEM_STATUS_IS_OK
 *  @skip Retrieve the target
 *  @until GFX_FONT_LAYOUT_Destroy
 *  @until }
 *  @until }
 *  @line (to move to next empty line)
 *  @skip }
 *  @line (to move to next empty line)
 *  @skip }
 *  @until GFX_FONT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @image html test_font_example6.png  "Figure6 : Drawing of strings with non usual encoding: arabic strings"
 *
 * @}
 */



/**
 *  @addtogroup GFX_FONT
 *  @{
 *
 * The \c GFX_FONT interface is a font engine that provides support for Bitmaps,
 * PFR and TrueType font file formats and text rendering.
 *
 * The interface is based on the ::GFX_SPANSINK interface to render strings.
 *
 * Main features:
 *   \li Use FreeType2, therefore it support Bitmaps, PFR and TrueType font file formats.
 *   \li Bi-directional rendering (text that combines English and Arabic for instance).
 *   \li Any written direction: top to bottom, bottom to top, left to right, right to left.
 *   \li Support different encoding style (UTF8, UTF16, various JIS & GB2312...)
 *   \li Anti-aliasing.
 *   \li Automatic style generation (i.e. can transform a plain font into a bold font).
 *
 * Main operations are:
 *   \li \ref GFX_FONT_FlushCaches "Flush the caches and terminate the interface".
 *   \li \ref GFX_FONT_LIST_Create "Create" and \ref GFX_FONT_LIST_Destroy "Destroy" a font file list.
 *   \li \ref GFX_FONT_LIST_Duplicate "Duplicate" a font file list.
 *   \li \ref GFX_FONT_LIST_AddFile "Add" and \ref GFX_FONT_LIST_RemoveFile "Remove" a file into and from a font file list.
 *   \li \ref GFX_FONT_LIST_AddFontFromMem "Add font list from memory."
 *   \li \ref GFX_FONT_LIST_GetFamilies "Get" and \ref GFX_FONT_LIST_ReleaseFamilies "Release" a font family's names present in a font list.
 *   \li \ref GFX_FONT_LIST_GetFamilyStyles "Get" and \ref GFX_FONT_LIST_ReleaseFamilyStyles "Release" a font styles for a font family.
 *   \li \ref GFX_FONT_Create "Create", \ref GFX_FONT_Copy "Copy", \ref GFX_FONT_Duplicate "Duplicate" and \ref GFX_FONT_Destroy "Destroy" a font.
 *   \li \ref GFX_FONT_SetName "Set the name and style" of a font.
 *   \li \ref GFX_FONT_GetStyle "Get" and \ref GFX_FONT_SetStyle "Set" the style of a font.
 *   \li \ref GFX_FONT_GetWritingDirection "Get" and \ref GFX_FONT_SetWritingDirection "Set" the writing direction of a font.
 *   \li \ref GFX_FONT_GetAntialiasing "Get" and \ref GFX_FONT_SetAntialiasing "Set" the anti-aliasing of a font.
 *   \li \ref GFX_FONT_GetEncoding "Get" and \ref GFX_FONT_SetEncoding "Set" the encoding of a font.
 *   \li \ref GFX_FONT_GetAspectRatio "Get" and \ref GFX_FONT_SetAspectRatio "Set" the aspect ratio of a font.
 *   \li \ref GFX_FONT_GetAspectRatioDouble "Get" and \ref GFX_FONT_SetAspectRatioDouble "Set" the aspect ratio of a font as a formula value.
 *   \li \ref GFX_FONT_GetCharacterWidth "Get" and \ref GFX_FONT_SetCharacterWidth "Set" the character width of a font.
 *   \li \ref GFX_FONT_GetCharacterHeight "Get" and \ref GFX_FONT_SetCharacterHeight "Set" the character height of a font.
 *   \li \ref GFX_FONT_GetCharacterSize "Get" and \ref GFX_FONT_SetCharacterSize "Set" the character size of a font.
 *   \li \ref GFX_FONT_GetAnchortype "Get" and \ref GFX_FONT_SetAnchortype "Set" the rendering anchor type of a font.
 *   \li \ref GFX_FONT_GetMetrics "Get the metrics" of a font.
 *   \li \ref GFX_FONT_GetBoundingBox "Get the bounding box" of a font.
 *   \li \ref GFX_FONT_SetLetterSpacing "Set" and \ref GFX_FONT_GetLetterSpacing "Get" letter spacing.
 *   \li \ref GFX_FONT_LAYOUT_Create "Create" a text layout representing a text laid-out string.
 *   \li \ref GFX_FONT_LAYOUT_CreateFromSegments "Create" a text layout representing a text laid-out string from segments.
 *   \li \ref GFX_FONT_LAYOUT_SYSTEMSTRING_Create "Create" a text layout representing a text laid-out string.
 *   \li \ref GFX_FONT_LAYOUT_SYSTEMSTRING_CreateFromSegments "Create" a text layout representing a text laid-out string from segments.
 *   \li \ref GFX_FONT_LAYOUT_SetText "Set text to a layout object."
 *   \li \ref GFX_FONT_LAYOUT_Destroy "Destroy" a text layout.
 *   \li \ref GFX_FONT_LAYOUT_GetBounds "Get the bounds" of a text layout.
 *   \li \ref GFX_FONT_RENDERER_Create "Create" and \ref GFX_FONT_RENDERER_Destroy "Destroy" a renderer object.
 *   \li \ref GFX_FONT_RENDERER_SetClippingRegion "Set the clipping region" of a renderer object.
 *   \li \ref GFX_FONT_RENDERER_SetEffect "Set" and \ref GFX_FONT_RENDERER_GetEffect "Get" the effect of a renderer object.
 *   \li \ref GFX_FONT_RENDERER_SetEffectPixel "Set" and \ref GFX_FONT_RENDERER_GetEffectPixel "Get" the effect colour used by a renderer object.
 *   \li \ref GFX_FONT_RENDERER_SetEffectSize "Set" and \ref GFX_FONT_RENDERER_GetEffectSize "Get" the effect size of a renderer object.
 *   \li \ref GFX_FONT_RENDERER_SetTarget "Set the low level rendering interface" which will be used during rendering.
 *   \li \ref GFX_FONT_RENDERER_DrawText "Draw" a text layout (through the ::GFX_SPANSINK interface).
 *
 * Code examples of these operations are given in the \ref GFX_FONT_USER_GUIDE "user guide".
 *
 * A layout object is a set of glyphs which represent the string with the selected font
 * face, character height and width and style. It knows the string bounding box and all
 * glyphs positions and sizes. It is ready to be rendered.
 *
 * A renderer object is able to parse a layout in order to generates spans, sent through
 * the ::GFX_SPANSINK interface. For each line of the layout bounding box, the renderer
 * goes through each glyph to generate spans. To avoid too many calls to the methods of
 * the ::GFX_SPANSINK interface, spans are cached within the renderer.
 * The renderer takes into account a clip region in order to limit glyph processing.
 * If a glyph is not within the bounding box of the clip region, then it will not be
 * rendered. If a glyph is inside the clip region bounding box, then spans are generated
 * and clipped to the region area before they are sent.
 */


/**
 * @name Component return codes
 * @{
 */
#define GFX_FONT_STATUS_OK                            SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_FONT_IF_ID, SEVERITY_NONE,   0)                                  /*!< @brief No error */
#define GFX_FONT_STATUS_BAD_ARGUMENT                  SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_FONT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_ARGUMENT)            /*!< @brief \ref GFX_STATUS_BAD_ARGUMENT "Bad argument" */
#define GFX_FONT_STATUS_BAD_VALUE                     SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_FONT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_VALUE)               /*!< @brief \ref GFX_STATUS_BAD_VALUE "Bad value" */
#define GFX_FONT_STATUS_EMPTY_FONT_LIST               SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_FONT_IF_ID, SEVERITY_SEVERE, 31)                                 /*!< @brief the font list is empty,no font file loaded */
#define GFX_FONT_STATUS_ERROR                         SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_FONT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_ERROR)                   /*!< @brief \ref GFX_STATUS_ERROR "Some error occurred" */
#define GFX_FONT_STATUS_INTERNAL                      SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_FONT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_INTERNAL)                /*!< @brief \ref GFX_STATUS_INTERNAL "Internal error" */
#define GFX_FONT_STATUS_LIBRARY_NOT_INITILIAZED       SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_FONT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_LIBRARY_NOT_INITILIAZED) /*!< @brief \ref GFX_STATUS_LIBRARY_NOT_INITILIAZED "the font library is not initialized" */
#define GFX_FONT_STATUS_MEMORY                        SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_FONT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_MEMORY)                  /*!< @brief \ref GFX_STATUS_MEMORY "Memory error" */
#define GFX_FONT_STATUS_NOT_FOUND                     SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_FONT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_FOUND)               /*!< @brief \ref GFX_STATUS_NOT_FOUND "Not found" */
#define GFX_FONT_STATUS_NOT_IMPLEMENTED               SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_FONT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_IMPLEMENTED)         /*!< @brief \ref GFX_STATUS_NOT_IMPLEMENTED "Not Implemented" */
#define GFX_FONT_STATUS_NOT_SUPPORTED                 SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_FONT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_SUPPORTED)           /*!< @brief \ref GFX_STATUS_NOT_SUPPORTED "Request is not supported" */
#define GFX_FONT_STATUS_NULL_FONT                     SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_FONT_IF_ID, SEVERITY_SEVERE, 32)                                 /*!< @brief the font is null  */
#define GFX_FONT_STATUS_NULL_FONT_LIST                SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_FONT_IF_ID, SEVERITY_SEVERE, 33)                                 /*!< @brief the font list is null  */
#define GFX_FONT_STATUS_UNDEFINED                     SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_FONT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_UNDEFINED)               /*!< @brief \ref GFX_STATUS_UNDEFINED "Undefined" */

/** @} */

/**
 * @brief Use to identify a list of font files.
 *
 */
typedef  struct  GFX_FONT_ListTag_*     GFX_FONT_List;
/**
 * @brief A font object, identifying all font parameters used for rendering.
 *
 */
typedef  struct  GFX_FONT_FontTag_*     GFX_FONT_Font;



/**
 * @brief Font style
 *
 */
#define GFX_FONT_StyleRegular         0UL          /*!< @brief "normal" style */
#define GFX_FONT_StyleBold              (((uint32_t)(1U)) << 0)   /*!< @brief "bold" or "emboldened" style */
#define GFX_FONT_StyleItalic              (((uint32_t)(1U)) << 1)   /*!< @brief "italic" or "oblique" style */
#define GFX_FONT_StyleBoldItalic       (GFX_FONT_StyleBold | GFX_FONT_StyleItalic) /*!< @brief this style combines "bold" and "italic" */
#define GFX_FONT_StyleUnderline       (((uint32_t)(1U)) << 2)   /*!< @brief Used to indicate that we want to underline the rendered text */
#define GFX_FONT_StyleStrike             (((uint32_t)(1U)) << 3)   /*!< @brief used to indicate that we want to strike through the rendered text */
#define GFX_FONT_StyleUNDEF           (((uint32_t)(1U)) << 4)
typedef uint32_t GFX_FONT_Style;                /*!< @brief The font style */

#define GFX_FONT_StyleLastValue    0xFFFFFFFFUL /* deprecated value. Do not use. Will soon be removed from API */


/**
 * @brief An enumeration type used to indicate the location of the
 *        text cursor relative to the text baseline.
 *
 */
typedef enum
{
  GFX_FONT_AnchorUNDEF = 0,
  GFX_FONT_AnchorHorizontalBaseline,  /**< the cursor is placed right on the horizontal baseline.
                                       *     This means that the text is usually placed above the
                                       *     cursor location.*/
  GFX_FONT_AnchorTopLeft,             /**< the cursor is placed above the baseline, at a distance
                                       *       equal to the text's ascender. This convention is used,
                                       *       for example, on Windows or typically with legacy bitmap
                                       *       font libraries. */
  GFX_FONT_AnchorLastValue

} GFX_FONT_Anchor;


/**
 * @brief Writing directions
 *
 */
typedef enum
{
  GFX_FONT_WDUNDEF = 0,
  GFX_FONT_WD_Left2Right,              /*!< @brief left to right */
  GFX_FONT_WD_Right2Left,              /*!< @brief right to left */
  GFX_FONT_WD_Top2Bottom,              /*!< @brief top to bottom */
  GFX_FONT_WD_Left2RightMirrored,      /*!< @brief right mirrored */
  GFX_FONT_WD_Right2LeftBidirectional, /*!< @brief right to left Bidirectional*/
  GFX_FONT_WDLastValue
} GFX_FONT_WritingDirection;

/**
 * @brief Font aspect ratio
 *
 */
typedef enum
{
  GFX_FONT_AspectRatioUNDEF = 0,
  GFX_FONT_AspectRatio_1_1,           /*!< @brief square pixels     1:1  */
  GFX_FONT_AspectRatio_4_3,           /*!< @brief PAL video format  4:3  */
  GFX_FONT_AspectRatio_14_9,          /*!< @brief PAL video format  14:9 */
  GFX_FONT_AspectRatio_16_9,          /*!< @brief PAL video format  16:9 */
  GFX_FONT_AspectRatio_4_3_NTSC,      /*!< @brief NTSC video format 4:3  */
  GFX_FONT_AspectRatio_14_9_NTSC,     /*!< @brief NTSC video format 14:9 */
  GFX_FONT_AspectRatio_16_9_NTSC,     /*!< @brief NTSC video format 16:9 */
  GFX_FONT_AspectRatioLastValue
} GFX_FONT_AspectRatio;

/**
 * @brief Effects for text rendering
 *
 */
typedef enum
{
  GFX_FONT_RendererEffectUNDEF = 0,
  GFX_FONT_RendererEffect_Normal,       /*!< @brief normal rendered text*/
  GFX_FONT_RendererEffect_Shadow,       /*!< @brief shadowed rendered text*/
  GFX_FONT_RendererEffect_Tracing,      /*!< @brief tracing rendered text*/
  GFX_FONT_RendererEffect_Embossed,     /*!< @brief embossed rendered text*/
  GFX_FONT_RendererEffect_Suraround,    /*!< @brief contoured rendered text*/
  GFX_FONT_RendererEffectLastValue
} GFX_FONT_RendererEffect;

/**
 * @brief Unit for Letter Spacing
 *
 */
typedef enum
{
  GFX_FONT_LetterSpacingUnitUNDEF = 0,
  GFX_FONT_LetterSpacingUnitEM_Size,
  GFX_FONT_LetterSpacingUnitPixel,
  GFX_FONT_LetterSpacingUnitLastValue
} GFX_FONT_LetterSpacingUnit ;


/**
 * @brief A structure used to represent the bounds of a given rendered text string
 *
 */
typedef struct GFX_FONT_BoundsTag_
{
  int32_t  adjust_x;  /*!< @brief The horizontal distance from the cursor origin to the text
                        bitmap's left-most pixel */
  int32_t  adjust_y;  /*!< @brief The vertical distance from the cursor origin (i.e. the baseline)
                        to the text bitmap's top-most pixel. Positive values indicate downwards Y */
  int32_t  width;     /*!< @brief Width in pixels of the text bitmap */
  int32_t  height;    /*!< @brief Height in pixels of the text bitmap */
  int32_t  advance_x; /*!< @brief The horizontal cursor advance for this text string */
  int32_t  advance_y; /*!< @brief The vertical cursor advance for this text string. Positive values
                        indicate downwards Y. */

}GFX_FONT_Bounds;


/**
 * @brief  A structure used to hold the metrics in pixels of a given font
 *
 *  @note  This metric holds information about the entire font and not single characters.
 *         Some specific characters can extend beyond the ascent or the descent.
 *
 */
typedef  struct GFX_FONT_MetricsTag_
{
    int32_t  ascent;   /*!< @brief It is defined as the distance between the baseline and the highest
                         pixel from any character in the font at the current size. It is expressed in pixels.*/
    int32_t  descent;  /*!< @brief It is defined as the distance between the baseline and the lowest
                        pixel from any character in the font at the current size. It is expressed in pixels.*/
    int32_t  height;   /*!< @brief  The text height which is different from the size fixed on the font object.*/
    int32_t  leading;  /*!< @brief  The text leading which is equal to height-(ascent+descent)*/

} GFX_FONT_Metrics;


/**
 * @brief A structure used to represent an imaginary box that encloses all glyphs from the font
 *
 */
typedef struct GFX_FONT_BoundingBoxTag_
{
  int32_t  xMin;   /*!< @brief x coordinate of the top left corner of the box */
  int32_t  xMax;   /*!< @brief x coordinate of the first pixel after the bottom right corner of the box */
  int32_t  yMin;   /*!< @brief y coordinate of the top left corner of the box */
  int32_t  yMax;   /*!< @brief y coordinate of the first pixel after the bottom right corner of the box */

}GFX_FONT_BoundingBox;

/**
 *  @addtogroup GFX_FONT_CONTROL
 *  @{
 */


/** @cond PRIVATE_API */
/**
 * @brief Returns the GFX Font version string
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
extern SYSTEM_STATUS GFX_FONT_GetVersionString (char *pStaticVersionString);
/** @endcond */ /* PRIVATE_API */


/**
 * @brief Initialises the font engine
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_Term(), \ref GFX_FONT_USER_GUIDE_LIBRARY_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_Init( void );


/**
 * @brief Terminates the font engine.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_Init(), \ref GFX_FONT_USER_GUIDE_LIBRARY_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_Term( void );


/**
 * @brief Flush all font engine caches.
 *        This function can be used to flush all font engine caches. This
 *        is typically called when a virtual machine runs low on memory, and wants to
 *        maximize its usage.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa \ref GFX_FONT_USER_GUIDE_LIBRARY_1 "Code examples"
 */
 extern SYSTEM_STATUS GFX_FONT_FlushCaches( void );

/** @} */

/**
 *  @addtogroup GFX_FONT_LIST
 *  @{
 */


/**
 * @brief Create a font files list object.
 *
 * @param[in] list A pointer used to return the new object. Must be non \e NULL.
 *                 The new object, if non \e NULL, must be destroyed with GFX_FONT_LIST_Destroy().
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_LIST_Duplicate(), GFX_FONT_LIST_Destroy(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_1_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_LIST_Create( GFX_FONT_List *list );

/**
 * @brief Destroy a font files list object.
 *
 * @param[in] list A fonts files list object.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_LIST_Create(), GFX_FONT_LIST_Duplicate(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_1_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_LIST_Destroy( GFX_FONT_List list );

/**
 * @brief Duplicate a font files list object.
 *
 * @param[in] listSource      The list to duplicate.
 * @param[in] listDestination A pointer used to return the new object.
 *                            If non \e NULL, the new object must be destroyed
 *                            with GFX_FONT_LIST_Destroy().
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_LIST_Create(), GFX_FONT_LIST_Destroy(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_LIST_Duplicate( GFX_FONT_List listSource, GFX_FONT_List *listDestination );

/**
 * @brief Add a font files in list.
 *
 * @param[in] list      A fonts files list object.
 * @param[in] filename  A font file name.
 *
 * @note One font list can reference up to 20 files, if this number is  reached
 *       use another font list
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_LIST_RemoveFile(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_1_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_LIST_AddFile( GFX_FONT_List list, char *filename );

/**
 * @brief Add a font to list from memory.
 *
 * @param[in] list           A fonts files list object.
 * @param[in] filename       A font file name.
 * @param[in] fontBuffer     A pointer to the buffer where font is stored.
 * @param[in] fontSize       Size of the buffer.
 * @param[in] buffWithClient Mentions whether the pointer passed by the client is
 *                           valid till the font is destroyed or removed. 
 *
 * @note One font list can reference up to 20 files, if this number is  reached
 *       use another font list
 * @note When a client invokes this API with buffWithClient as true,GFX expects
 *       the client to retain the buffer till the font is removed or destroyed.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_LIST_RemoveFile() 
 */
extern SYSTEM_STATUS GFX_FONT_LIST_AddFontFromMem( GFX_FONT_List list, char *filename, const uint8_t *fontBuffer, uint32_t fontSize, bool buffWithClient );

/**
 * @brief Remove a font files from list.
 *
 * @param[in,out] list      A fonts files list object.
 * @param[in]     filename  A font file name.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_LIST_AddFile(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_1_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_LIST_RemoveFile( GFX_FONT_List list, char *filename );


/**
 * @brief Get font family's names present in a font list.
 *
 * @param[in]     list    A fonts files list object.
 * @param[in,out] array   An array of family name (char *). Shall be free with GFX_FONT_LIST_ReleaseFamilies().
 * @param[in,out] number  The number of families names in array.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_LIST_ReleaseFamilies(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_3_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_LIST_GetFamilies( GFX_FONT_List list, char ***array, int32_t *number );

/**
 * @brief Release a family's names array allocated by GFX_FONT_LIST_GetFamilies().
 *
 * @param[in] list A fonts files list object.
 * @param[in,out] array The array to free.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_LIST_GetFamilies(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_3_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_LIST_ReleaseFamilies( GFX_FONT_List list, char **array);


/**
 * @brief Get font styles for a font family name.
 *
 * @param[in]     list A fonts files list object.
 * @param[in]     family A family name.
 * @param[in,out] array An array of font styles. Shall be free with GFX_FONT_LIST_ReleaseFamilyStyles().
 * @param[in,out] number The number of families names in array.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_LIST_ReleaseFamilyStyles(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_3_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_LIST_GetFamilyStyles( GFX_FONT_List   list,
                                                    char           *family,
                                                    GFX_FONT_Style **array,
                                                    int32_t        *number );

/**
 * @brief Release a families font style array allocated by GFX_FONT_LIST_GetFamilyStyles().
 *
 * @param[in] list A fonts files list object.
 * @param[in,out] array The array to free.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_LIST_GetFamilyStyles(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_LIST_3_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_LIST_ReleaseFamilyStyles( GFX_FONT_List list, GFX_FONT_Style *array);

/** @} */

/**
 *  @addtogroup GFX_FONT_FONT
 *  @{
 */


/**
 * @brief Create a font object and load the appropriate font name  and style.
 *
 * @param[in] font      A font object.
 * @param[in] list      A font list.
 * @param[in] fontName  A font name ( for example "Arial", "Arial Regular" and "/fonts/arial.ttf" will all work) .
 * @param[in] style     A GFX_FONT style.
 *
 * @retval ::GFX_FONT_STATUS_OK            OK.
 * @retval ::GFX_FONT_STATUS_BAD_ARGUMENT  KO. The font list is NULL or empty, the fontName is NULL,or the style is not valid
 * @retval ::GFX_FONT_STATUS_ERROR         KO. The font library is not initialized or another error occurred
 * @retval value                           KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa GFX_FONT_Destroy(), GFX_FONT_Copy(), GFX_FONT_Duplicate(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_1_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_Create( GFX_FONT_Font  *font,
                                      GFX_FONT_List   list,
                                      char           *fontName,
                                      GFX_FONT_Style  style );

/**
 * @brief Destroy a font object.
 *
 * @param[in] font A font object.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_Create(), GFX_FONT_Copy(), GFX_FONT_Duplicate(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_1_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_Destroy( GFX_FONT_Font font );

/**
 * @brief Copy a font state into another.
 *
 * @param[in]     source      Source font object.
 * @param[in,out] destination Destination font object.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_Create(), GFX_FONT_Duplicate(), GFX_FONT_Destroy(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_1_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_Copy( GFX_FONT_Font source, GFX_FONT_Font destination );


/**
 * @brief Duplicate a font state object.
 *
 * @param[in] fontSource      The font to duplicate.
 * @param[in] fontDestination A pointer used to return the new object.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_Destroy(), GFX_FONT_Copy(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_1_3 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_Duplicate( GFX_FONT_Font fontSource, GFX_FONT_Font *fontDestination );

/**
 * @brief Set a font name and a font style
 *
 * @param[in] font      A font object.
 * @param[in] list      A font list.
 * @param[in] fontName  A font name ( for example "Arial", "Arial Regular" and "/fonts/arial.ttf" are all valid) .
 * @param[in] style     A GFX_FONT style.
 *
 * @retval ::GFX_FONT_STATUS_OK            OK.
 * @retval ::GFX_FONT_STATUS_BAD_ARGUMENT  KO. The font list is NULL or empty, the font is NULL, the fontName is NULL, or the style is not valid
 * @retval ::GFX_FONT_STATUS_ERROR         KO. The font library is not initialized or another error occurred
 * @retval value                           KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_SetName   ( GFX_FONT_Font   font,
                                          GFX_FONT_List   list,
                                          char           *fontName,
                                          GFX_FONT_Style  style );

/**
 * @brief Set a font style.
 *
 * @param[in] font  A font object.
 * @param[in] style A font style.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_GetStyle(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_SetStyle( GFX_FONT_Font font, GFX_FONT_Style style );

/**
 * @brief Get a font style.
 *
 * @param[in] font  A font object.
 * @param[in] style A font style name pointer used to return value.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_SetStyle(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_GetStyle( GFX_FONT_Font font, GFX_FONT_Style *style );

/**
 * @brief Set a font writing direction.
 *
 * @param[in] font      A font object.
 * @param[in] direction A writing direction.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_GetWritingDirection(), \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_SetWritingDirection( GFX_FONT_Font font, GFX_FONT_WritingDirection direction );

/**
 * @brief Get a font writing direction.
 *
 * @param[in] font A font object.
 * @param[in] direction A pointer used to return value.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_SetWritingDirection(), \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_GetWritingDirection( GFX_FONT_Font font, GFX_FONT_WritingDirection *direction );

/**
 * @brief Set if anti-aliasing will be used during rendering.
 *
 * @param[in] font         A font object.
 * @param[in] antialiasing \c true if you need antialiasing text rendering.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_GetAntialiasing(), \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_SetAntialiasing( GFX_FONT_Font font, bool antialiasing );

/**
 * @brief Get the antialising state.
 *
 * @param[in] font         A font object.
 * @param[in] antialiasing A pointer used to return value.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_SetAntialiasing(), \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_GetAntialiasing( GFX_FONT_Font font, bool *antialiasing );

/**
 * @brief Set a font encoding.
 *
 * @param[in] font     A font object.
 * @param[in] encoding An encoding.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_GetEncoding(), \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_3 "Code examples"
 */
#if 0 //TTML: commented since it is not used
extern SYSTEM_STATUS GFX_FONT_SetEncoding( GFX_FONT_Font font, SYSTEMSTRING_Encoding encoding );

/**
 * @brief Get a font encoding.
 *
 * @param[in] font     A font object.
 * @param[in] encoding A pointer used to return value.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_SetEncoding(), \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_3 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_GetEncoding( GFX_FONT_Font font, SYSTEMSTRING_Encoding *encoding );
#endif //TTML: commented since it is not used

/**
 * @brief Set a font aspect ratio.
 *
 * @param[in] font        A font object.
 * @param[in] aspectRatio A font aspect ratio.
 *
 * @note The aspect ratio is only relevant to GFX_FONT_SetCharacterSize call.
 *       Calls to GFX_FONT_SetCharacterWidth or GFX_FONT_SetCharacterHeight do not
 *       use the aspect ratio.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_GetAspectRatio(), GFX_FONT_SetAspectRatioDouble(),
 *     GFX_FONT_GetAspectRatioDouble(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_3 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_SetAspectRatio( GFX_FONT_Font font, GFX_FONT_AspectRatio aspectRatio );

/**
 * @brief Get a font aspect ratio.
 *
 * @param[in] font        A font object.
 * @param[in] aspectRatio A pointer used to return value.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_SetAspectRatio(), GFX_FONT_SetAspectRatioDouble(),
 *     GFX_FONT_GetAspectRatioDouble(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_3 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_GetAspectRatio( GFX_FONT_Font font, GFX_FONT_AspectRatio *aspectRatio );


/**
 * @brief Set a font aspect ratio value.
 *
 * @param[in] font              A font object.
 * @param[in] aspectRatio       A font aspect ratio calculated using the formula
 *                              below: \n
 *                              for a:b aspect ratio (for example 4:3 or 16:9)
 *                              the aspectRatioDouble = (a/b) * (576/720)
 *
 * @note if we use  GFX_FONT_SetCharacterWidth and GFX_FONT_SetCharacterHeight
 *       the positionning of aspectratio_double field will have no effect,use
 *       GFX_FONT_SetCharacterSize for that
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_SetAspectRatio(), GFX_FONT_GetAspectRatio(),
 *     GFX_FONT_GetAspectRatioDouble(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_3 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_SetAspectRatioDouble( GFX_FONT_Font font, double aspectRatio );

/**
 * @brief Get a font aspect ratio value.
 *
 * @param[in] font        A font object.
 * @param[in] aspectRatio A pointer used to return value.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_SetAspectRatio(), GFX_FONT_GetAspectRatio(),
 *     GFX_FONT_SetAspectRatioDouble(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_3 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_GetAspectRatioDouble( GFX_FONT_Font font, double *aspectRatio );

/**
 * @brief Set the pixel value used for rendering.
 *
 * @param[in] font  A font object.
 * @param[in] pixel A pixel value used to render text.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @deprecated
 *  This function should not be called anymore. Use the \e pixel argument of GFX_FONT_RENDERER_DrawText().
 */
extern SYSTEM_STATUS GFX_FONT_SetPixel( GFX_FONT_Font font, uint32_t pixel );

/**
 * @brief Get pixel value used for rendering.
 *
 * @param[in] font  A font object.
 * @param[in] pixel A pointer used to return value.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @deprecated
 *  This function should not be called anymore. 
 */
extern SYSTEM_STATUS GFX_FONT_GetPixel( GFX_FONT_Font font, uint32_t *pixel );

/**
 * @brief Set the pixel value used for rendering.
 *        The character width will be multiplied by the aspect ratio to
 *        determine the exact nominal size in pixels of characters
 *
 * @param[in] font  A font object.
 * @param[in] width Nominal character height in pixels
 *
 * @note When functions GFX_FONT_SetCharacterWidth and GFX_FONT_SetCharacterHeight
 *       are used instead of GFX_FONT_SetCharacterSize, the aspect ratio used for rendering
 *       will be by default 1:1 even if aspect ratio field is modified later.
 *
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_GetCharacterWidth(), GFX_FONT_SetCharacterHeight(),
 *     GFX_FONT_GetCharacterHeight(), GFX_FONT_SetCharacterSize(),
 *     GFX_FONT_GetCharacterSize(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_SetCharacterWidth( GFX_FONT_Font font, int32_t width );

/**
 * @brief Get pixel value used for rendering.
 *
 * @param[in] font  A font object.
 * @param[in] width A pointer used to return value.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_SetCharacterWidth(), GFX_FONT_SetCharacterHeight(),
 *     GFX_FONT_GetCharacterHeight(), GFX_FONT_SetCharacterSize(),
 *     GFX_FONT_GetCharacterSize(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_GetCharacterWidth( GFX_FONT_Font font, int32_t *width );

/**
 * @brief Set the pixel value used for rendering.
 *
 * @param[in] font   A font object.
 * @param[in] height Nominal character height in pixels
 *
 * @note When functions GFX_FONT_SetCharacterWidth and GFX_FONT_SetCharacterHeight
 *       are used instead of GFX_FONT_SetCharacterSize, the aspect ratio used for rendering
 *       will be by default 1:1 even if aspect ratio field is modified later.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_GetCharacterWidth(), GFX_FONT_SetCharacterWidth(),
 *     GFX_FONT_GetCharacterHeight(), GFX_FONT_SetCharacterSize(),
 *     GFX_FONT_GetCharacterSize(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_SetCharacterHeight( GFX_FONT_Font font, int32_t height );

/**
 * @brief Get pixel value used for rendering.
 *
 * @param[in] font   A font object.
 * @param[in] height A pointer used to return value.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_GetCharacterWidth(), GFX_FONT_SetCharacterWidth(),
 *     GFX_FONT_SetCharacterHeight(), GFX_FONT_SetCharacterSize(),
 *     GFX_FONT_GetCharacterSize(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_GetCharacterHeight( GFX_FONT_Font font, int32_t *height );


/**
 * @brief Set the character size value used for rendering.
 *
 * @param[in] font   A font object.
 * @param[in] size   Nominal character size in pixels
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_GetCharacterWidth(), GFX_FONT_SetCharacterWidth(),
 *     GFX_FONT_SetCharacterHeight(), GFX_FONT_GetCharacterHeight(),
 *     GFX_FONT_GetCharacterSize(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_SetCharacterSize( GFX_FONT_Font font, uint32_t size );


/**
 * @brief Get the pixel value used for rendering.
 *
 * @param[in] font   A font object.
 * @param[in] size   A pointer used to return value
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_GetCharacterWidth(), GFX_FONT_SetCharacterWidth(),
 *     GFX_FONT_SetCharacterHeight(), GFX_FONT_GetCharacterHeight(),
 *     GFX_FONT_SetCharacterSize(), \ref GFX_FONT_USER_GUIDE_CREATE_FONT_2_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_GetCharacterSize( GFX_FONT_Font font, uint32_t *size );

/**
 * @brief Set the anchor type used for rendering.
 *
 * @param[in] font        A font object.
 * @param[in] anchor_type
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_GetAnchortype(), \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_4 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_SetAnchortype( GFX_FONT_Font font, GFX_FONT_Anchor anchor_type );

/**
 * @brief Get the anchor type used for rendering.
 *
 * @param[in] font        A font object.
 * @param[in] anchor_type A pointer used to return value
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_SetAnchortype(), \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_4 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_GetAnchortype( GFX_FONT_Font font, GFX_FONT_Anchor *anchor_type );


/**
 * @brief Get the metrics of a font object.
 *
 * @param[in]     font     A font object.
 * @param[in,out] metrics  A pointer on a metrics structure used to return information.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_GetBoundingBox(), \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_5_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_GetMetrics( GFX_FONT_Font font, GFX_FONT_Metrics *metrics );


/**
 * @brief Get the metrics of a font object.
 *
 * @param[in]     font   A font object.
 * @param[in,out] bbox   A pointer on a bounding box structure used to return information.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_GetMetrics(), \ref GFX_FONT_USER_GUIDE_FONT_GET_INFO_5_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_GetBoundingBox( GFX_FONT_Font font, GFX_FONT_BoundingBox *bbox );

/**
 * @brief Add a fixed value between characters during layout computation.
 *
 * @param[in]     font              A font object.
 * @param[in]     unit              Unit on which the spacing will be computed
 * @param[in]     numerator     integer value
 * @param[in]     denominator   integer value
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_GetLetterSpacing()
 */
extern SYSTEM_STATUS
GFX_FONT_SetLetterSpacing( GFX_FONT_Font  font,
                          GFX_FONT_LetterSpacingUnit            unit,
                          int32_t           numerator,
                          int32_t           denominator);

/**
 * @brief Get the Letter spacing value set for the font
 *
 * @param[in]     font              A font object.
 * @param[in]     unit              A pointer used to return value
 * @param[in]     numerator     A pointer used to return value
 * @param[in]     denominator   A pointer used to return value
 * @param[in]     letterspace A pointer used to return value
 * @retval value    A ::SYSTEM_STATUS.
 * 
 * @sa GFX_FONT_SetLetterSpacing()
 */
extern SYSTEM_STATUS
GFX_FONT_GetLetterSpacing( GFX_FONT_Font  font,
                          GFX_FONT_LetterSpacingUnit            *unit,
                          int32_t           *numerator,
                          int32_t           *denominator,
                          int32_t           *letterspace);


/** @} */


/**
 *  @addtogroup GFX_FONT_LAYOUT
 *  @{
 */

/**
 * @brief Text segment definition. Segment may be used to render
 * several parts of a string with different font style and colour.
 *
 */
typedef struct GFX_FONT_SegmentTag
{
  GFX_FONT_Style                 style;       /*!< @brief Style of the segment. */
  uint32_t                       foreground;  /*!< @brief Colour of the segment. */
  uint16_t                       index;       /*!< @brief Index of the segment. */
  uint16_t                       length;      /*!< @brief Length of the segment. */
  struct GFX_FONT_SegmentTag    *next;        /*!< @brief Pointer to the next segment. */

} GFX_FONT_Segment;

/**
 *   @brief An opaque handle to a "font text" object, used to
 *   represent laid-out text visual data.
 */
typedef struct GFX_FONT_LayoutTag  *GFX_FONT_Layout;

/**
 * @brief
 *   Create a new text layout object representing a text laid-out string
 *
 * @param[in]     font        A font context
 * @param[in]     string      address of text string in memory
 * @param[in]     stringSize  the "pseudo-size" of the string. see below
 * @param[in,out] pLayout     new layout object. NULL in case of error
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @note
 *   The meaning of the 'size' field depends on the font's current
 *   text encoding. it can be one of the following:
 *
 *   - the size in _bytes_ of the string
 *   - the number of _characters_ in the string
 *   - -1 for zero-terminated C strings (latin-1, iso-arabic & utf8z only!!)
 *
 * @sa GFX_FONT_LAYOUT_CreateFromSegments(), GFX_FONT_LAYOUT_SYSTEMSTRING_Create(),
 *     GFX_FONT_LAYOUT_SYSTEMSTRING_CreateFromSegments(), GFX_FONT_LAYOUT_Destroy(),
 *     \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_1_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_LAYOUT_Create( GFX_FONT_Font     font,
                                             const void*       string,
                                             int32_t           stringSize,
                                             GFX_FONT_Layout  *pLayout );


/**
 * @brief
 *   Create a new text layout object representing a text laid-out string
 *   from several text segments.
 *
 * @param[in]     font         A font context
 * @param[in]     string       address of text string in memory
 * @param[in]     stringSize   the "pseudo-size" of the string. see below
 * @param[in]     segmentFirst Pointer to the first string segment.
 * @param[in]     segmentLast  Pointer to the last string segment.
 * @param[in,out] pLayout      new layout object. NULL in case of error
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @note
 *   The meaning of the 'size' field depends on the font's current
 *   text encoding. it can be one of the following:
 *
 *   - the size in _bytes_ of the string
 *   - the number of _characters_ in the string
 *   - -1 for zero-terminated C strings (latin-1, iso-arabic & utf8z only!!)
 *
 * @sa GFX_FONT_LAYOUT_Create(), GFX_FONT_LAYOUT_SYSTEMSTRING_Create(),
 *     GFX_FONT_LAYOUT_SYSTEMSTRING_CreateFromSegments(), GFX_FONT_LAYOUT_Destroy(),
 *     \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_1_3 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_LAYOUT_CreateFromSegments( GFX_FONT_Font     font,
                                                         const void*       string,
                                                         int32_t           stringSize,
                                                         GFX_FONT_Segment *segmentFirst,
                                                         GFX_FONT_Segment *segmentLast,
                                                         GFX_FONT_Layout  *pLayout );


/**
 * @brief
 *   Create a new text layout object representing a text laid-out string
 *
 * @param[in] font A font context
 * @param[in] handle a system string handle
 * @param[in] encoding the encoding of the string. see below
 * @param[in,out] pLayout new layout object. NULL in case of error
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @note
 *   The encoding enables to calculate the size of the string
 *   which can be one of the following:
 *
 *   - the size in _bytes_ of the string
 *   - the number of _characters_ in the string
 *   - -1 for zero-terminated C strings (latin-1, iso-arabic & utf8z only!!)
 *
 * @sa GFX_FONT_LAYOUT_Create(), GFX_FONT_LAYOUT_CreateFromSegments(),
 *     GFX_FONT_LAYOUT_SYSTEMSTRING_CreateFromSegments(), GFX_FONT_LAYOUT_Destroy(),
 *     \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_1_2 "Code examples"
 */
#if 0 //TTML: commented since it is not used
extern SYSTEM_STATUS GFX_FONT_LAYOUT_SYSTEMSTRING_Create( GFX_FONT_Font          font,
                                                          SYSTEMSTRING_Handle    handle,
                                                          SYSTEMSTRING_Encoding  encoding,
                                                          GFX_FONT_Layout       *pLayout );


/**
 * @brief
 *   Create a new text layout object representing a text laid-out string
 *   from several text segments.
 *
 * @param[in] font A font context
 * @param[in] handle a system string handle
 * @param[in] encoding the encoding of the string. see below
 * @param[in] segmentFirst Pointer to the first string segment.
 * @param[in] segmentLast Pointer to the last string segment.
 * @param[in,out] pLayout new layout object. NULL in case of error
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @note
 *   The encoding enables to calculate the size of the string
 *   which can be one of the following:
 *
 *   - the size in _bytes_ of the string
 *   - the number of _characters_ in the string
 *   - -1 for zero-terminated C strings (latin-1, iso-arabic & utf8z only!!)
 *
 * @sa GFX_FONT_LAYOUT_Create(), GFX_FONT_LAYOUT_CreateFromSegments(),
 *     GFX_FONT_LAYOUT_SYSTEMSTRING_Create(), GFX_FONT_LAYOUT_Destroy(),
 *     \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_1_4 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_LAYOUT_SYSTEMSTRING_CreateFromSegments( GFX_FONT_Font          font,
                                                                      SYSTEMSTRING_Handle    handle,
                                                                      SYSTEMSTRING_Encoding  encoding,
                                                                      GFX_FONT_Segment      *segmentFirst,
                                                                      GFX_FONT_Segment      *segmentLast,
                                                                      GFX_FONT_Layout       *pLayout );

#endif //TTML: commented since it is not used

/**
 * @brief Set text to a layout object.
 *
 * @param[in] layout     A font layout object.
 * @param[in] font       A font context
 * @param[in] string     Address of text string in memory.
 * @param[in] stringSize The "pseudo-size" of the string.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_LAYOUT_SetText( GFX_FONT_Layout layout,
                                              GFX_FONT_Font   font,
                                              const void*     string,
                                              int32_t         stringSize);


/**
 * @brief Destroy a text layout object.
 *
 * @param[in] layout A font layout object.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_LAYOUT_Create(), GFX_FONT_LAYOUT_CreateFromSegments(),
 *     GFX_FONT_LAYOUT_SYSTEMSTRING_Create(), GFX_FONT_LAYOUT_SYSTEMSTRING_CreateFromSegments(),
 *     \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_1_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_LAYOUT_Destroy( GFX_FONT_Layout layout );


/**
 * @brief Get the bounds of a text layout object.
 *
 * @param[in]     layout   A font layout object.
 * @param[in,out] bounds   A pointer on a bounds structure used to return information.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa \ref GFX_FONT_USER_GUIDE_CREATE_LAYOUT_3 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_LAYOUT_GetBounds( GFX_FONT_Layout layout, GFX_FONT_Bounds *bounds );



/** @} */

/**
 *  @addtogroup GFX_FONT_RENDERER
 *  @{
 */

/**
 * @brief An opaque pointer to a text renderer object, used to "draw"
 *    GFX_FONT_Layout object into various kinds of surfaces
 */
typedef struct GFX_FONT_RendererTag* GFX_FONT_Renderer;

/**
 * @brief Create a renderer object.
 *
 * @param[in] renderer A pointer used to return the new object.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_RENDERER_Destroy(), \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_RENDERER_Create( GFX_FONT_Renderer *renderer );

/**
 * @brief Destroy a renderer object.
 *
 * @param[in] renderer A text layout renderer object.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_RENDERER_Create(), \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_RENDERER_Destroy( GFX_FONT_Renderer renderer );

/**
 * @brief Set a clipping region to the renderer.
 *        The region is used as a stencil.
 *
 * @param[in] renderer A renderer object.
 * @param[in] region A pixel region used to clip text drawing.
 *            If NULL, unset the clipping region.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_3 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_RENDERER_SetClippingRegion( GFX_FONT_Renderer renderer, GFX_REGION_Region region );

/**
 * @brief Set an effect to the renderer.
 *
 *
 * @param[in] renderer A renderer object.
 * @param[in] effect   A renderer effect
 *
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_RENDERER_GetEffect(), \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_4 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_RENDERER_SetEffect( GFX_FONT_Renderer renderer, GFX_FONT_RendererEffect effect );
/**
 * @brief Get a renderer effect.
 *
 *
 * @param[in] renderer A renderer object.
 * @param[in] effect   A pointer used to return value
 *
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_RENDERER_GetEffect(), \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_4 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_RENDERER_GetEffect( GFX_FONT_Renderer renderer, GFX_FONT_RendererEffect *effect );


 /**
 * @brief Set an effect colour used by the renderer
 * for text rendering
 *
 *
 * @param[in] renderer A renderer object.
 * @param[in] pixel    A pixel colour
 *
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_RENDERER_GetEffectPixel(), \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_4 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_RENDERER_SetEffectPixel( GFX_FONT_Renderer renderer, uint32_t pixel );

/**
 * @brief Get an effect colour used by this renderer
 *
 *
 * @param[in] renderer A renderer object.
 * @param[in] pixel   A pointer used to return value
 *
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_RENDERER_SetEffectPixel(), \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_4 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_RENDERER_GetEffectPixel( GFX_FONT_Renderer renderer, uint32_t *pixel );

/**
 * @brief Set a renderer effect size
 *
 *
 * @param[in] renderer A renderer object.
 * @param[in] size     A pixel size
 *
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_RENDERER_GetEffectSize(), \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_4 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_RENDERER_SetEffectSize( GFX_FONT_Renderer renderer, uint32_t size );

/**
 * @brief Get a renderer effect size
 *
 *
 * @param[in] renderer A renderer object.
 * @param[in] size     A pointer used to return value
 *
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_FONT_RENDERER_SetEffectSize(), \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_4 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_RENDERER_GetEffectSize( GFX_FONT_Renderer renderer, uint32_t *size );

/**
 * @brief Set the low level rendering interface which will be used
 *        during rendering.
 *
 * @param[in] renderer      A renderer object.
 * @param[in] spanSink      Low level rendering interface.
 * @param[in] targetWidth   Target clipping width. \e -1 for unlimited.
 * @param[in] targetHeight  Target clipping height. \e -1 for unlimited.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa \ref GFX_FONT_USER_GUIDE_CREATE_RENDERER_2 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_RENDERER_SetTarget( GFX_FONT_Renderer      renderer,
                                                  GFX_SPANSINK_SpanSink *spanSink,
                                                  int32_t                targetWidth,
                                                  int32_t                targetHeight );

/**
 * @brief Render a text layout.
 *        The spansink target interface will be called during rendering.
 *
 * @param[in] renderer  A renderer object.
 * @param[in] layout    A text layout.
 * @param[in] x         X coordinate of the beginning of the text.
 * @param[in] y         Y coordinate of the beginning of the text.
 * @param[in] pixel     A pixel value used to render text.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa \ref GFX_FONT_USER_GUIDE_DRAWING_1 "Code examples"
 */
extern SYSTEM_STATUS GFX_FONT_RENDERER_DrawText( GFX_FONT_Renderer  renderer,
                                                 GFX_FONT_Layout    layout,
                                                 int32_t            x,
                                                 int32_t            y,
                                                 uint32_t           pixel );

/** @} */

/** @} */

#ifdef __cplusplus
};
#endif

#endif /* GFX_FONT_H_ */
