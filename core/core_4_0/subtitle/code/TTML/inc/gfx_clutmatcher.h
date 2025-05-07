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
#ifndef GFX_CLUTMATCHER_H_
#define GFX_CLUTMATCHER_H_

#include <stdbool.h>
#ifndef ENABLE_TTML_SUBTITLES
#include <system_common.h>
#endif
#include <gfx_common.h>

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @if STANDALONE_ICD
 *   @mainpage GFX_CLUTMATCHER GFX_CLUTMATCHER Interface
 *
 *   @par Darwin Platform Components
 *   - @ref GFX_CLUTMATCHER
 * @endif
 */


/**
 * @if STANDALONE_ICD
 *   @defgroup GFX_CLUTMATCHER          GFX_CLUTMATCHER (ClutMatcher Management)
 *   @ingroup GFX
 * @endif
 */


/**
 *  @page GFX_CLUTMATCHER_USER_GUIDE GFX_CLUTMATCHER User Guide
 *  @{
 *
 *  This user guide will help you with:
 *     \li \ref GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_1 "Initializing" the \e GFX_CLUTMATCHER library.
 *     \li \ref GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_2 "Creating" a GFX_CLUTMATCHER.
 *     \li \ref GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_3 "Changing the clut" of a GFX_CLUTMATCHER.
 *     \li \ref GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_4 "Finding a color" in a GFX_CLUTMATCHER.
 *     \li \ref GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_5 "Get the clut" of a GFX_CLUTMATCHER.
 *
 *
 *  @}
 */
/**
 *  @page GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_1                GFX_CLUT library initialization
 *  @{
 *
 *  The \c GFX_CLUTMATCHER library should always be initialized before any use of one of the \c GFX_CLUTMATCHER \c API functions. \n
 *  Once this initialization has been performed, the user may use the \c GFX_CLUTMATCHER library.
 *
 *  @dontinclude test_clutmatcher.c
 *  @until gfx_clutmatcher
 *  @skip void test_CodeCluM_LiBManagement
 *  @line
 *  @skipline Initialization
 *  @until status
 *  @line
 *  @skipline Always initialize
 *  @until GFX_CLUTMATCHER_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @}
 */
/**
 *  @page GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_2             GFX_CLUTMATCHER creation
 *
 *  A \e GFX_CLUTMATCHER object is created from:
 *      \li an array of bytes specifying the RGBA values of the clut entries,
 *      \li the number of entries in that array,
 *      \li the format used to encode these entries.
 *
 *  @warning
 *  The array is an array of bytes and does not depend on the endianness of the STB. \n
 *  The ::GFX_ClutFormat formats used only determine which channel comes first.
 *
 *  @dontinclude test_clutmatcher.c
 *  @until gfx_clutmatcher
 *  @skip doxygen marker for myGetClutItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeCluM_Create
 *  @line
 *  @skipline Creation
 *  @until myClut
 *  @line
 *  @skipline Always initialize
 *  @until GFX_CLUTMATCHER_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @}
 */
/**
 *  @page GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_3             GFX_CLUTMATCHER clut management
 *
 *  The clut used by a \e GFX_CLUTMATCHER can be changed dynamically with GFX_CLUTMATCHER_Reset().
 *
 *  @dontinclude test_clutmatcher.c
 *  @until gfx_clutmatcher
 *  @skip doxygen marker for myGetClutItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeCluM_Reset
 *  @line
 *  @skipline Reset
 *  @until myClut
 *  @line
 *  @skipline Always initialize
 *  @until GFX_CLUTMATCHER_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 * @}
 */
/**
 *  @page GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_4             GFX_CLUTMATCHER finding colors
 *
 *  The \e GFX_CLUTMATCHER interface allows to find the entry of a clut according to
 *  its alpha, red, green and blue channels. \n
 *  There are two possible algorithms to perform that query:
 *     \li a thorough and precise search that will return the exact color
 *         if it belongs to the clut, or the closest color found if not.
 *     \li a faster search but that will return a good though maybe not the exact color.
 *         Indeed, how good is the return color depends on the color that is searched
 *         for and on the colors defined in the clut.
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_4_1
 *     \li \ref GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_4_2
 *
 *
 *  @section GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_4_1        4.1 Fast search of a close color
 *
 *  The \e GFX_CLUTMATCHER can be used to find the entry in a clut that matches some
 *  ARGB definition. \n
 *  There is no guarantee that the returned color is the exact defined color, but an acceptable
 *  one. The benefit of using a \e GFX_CLUTMATCHER is that it returns acceptable colors faster
 *  than exact colors that would be returned after a thorough parsing of the clut, and that the
 *  \e GFX_CLUTMATCHER object can be shared. \n
 *  The \e GFX_CLUTMATCHER object caches the returned colors. So while the first use of the
 *  \e GFX_CLUTMATCHER may take some time, further uses for that same color is very fast.
 *
 *  @dontinclude test_clutmatcher.c
 *  @until gfx_clutmatcher
 *  @skip doxygen marker for myGetClutItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeCluM_FindRGBA
 *  @line
 *  @skipline Find
 *  @until myClut
 *  @line
 *  @skipline Always initialize
 *  @until GFX_CLUTMATCHER_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_4_2        4.1 Thorough search of the closest color
 *
 *  @dontinclude test_clutmatcher.c
 *  @until gfx_clutmatcher
 *  @skip doxygen marker for myGetClutItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeCluM_FindClosestRGBA
 *  @line
 *  @skipline Find
 *  @until myClut
 *  @line
 *  @skipline Always initialize
 *  @until GFX_CLUTMATCHER_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 * @}
 */
/**
 *  @page GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_5             GFX_CLUTMATCHER Get the clut
 *
 *  It is possible to retrieve the clut that has been passed on to a clutmatcher by calling GFX_CLUTMATCHER_GetClut(). \n
 *  The returned clut should not be modified nor freed, but it can safely be passed on to other GFX API functions. \n
 *  Please note that the structure of the returned clut (that is the \ref GFX_ClutFormat "clut pixel format") may be different from
 *  the one used by the clut passed on at creation time.
 *
 *  @dontinclude test_clutmatcher.c
 *  @until gfx_clutmatcher
 *  @skip doxygen marker for myGetClutItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeCluM_GetClut
 *  @line
 *  @skipline Get
 *  @until myClut
 *  @line
 *  @skipline Always initialize
 *  @until GFX_CLUTMATCHER_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 * @}
 */


/**
 *  @addtogroup GFX_CLUTMATCHER
 *  @{
 *
 * \c GFX_CLUTMATCHER is an interface that allows fast conversion between a color
 * defined by its red, green, blue and alpha components to a color in a Color
 * Look Up Table (clut).
 *
 * There is no guarantee that the converted color is the closest color that an exhaustive
 * search in the clut would returned, even in the case where the specified color
 * is in the clut, but the search has been designed to be faster.
 *
 * Main operations are:
 *   \li \ref GFX_CLUTMATCHER_Create "Create" and \ref GFX_CLUTMATCHER_Destroy "Destroy" a ClutMatcher.
 *   \li \ref GFX_CLUTMATCHER_Reset "Reset" a ClutMatcher.
 *   \li \ref GFX_CLUTMATCHER_FindRGBA "Find a color by its ARGB components".
 *   \li \ref GFX_CLUTMATCHER_FindClosestColorRGBA "Find the closest color by its ARGB components".
 *   \li \ref GFX_CLUTMATCHER_GetClut "Get the clut" of a ClutMatcher.
 *
 * Code examples of these operations are given in the \ref GFX_CLUTMATCHER_USER_GUIDE "user guide".
 *
 */

/** @brief Define the ClutMatcher object.

  The object itself is private and its fields should not be directly accessed.
*/
typedef struct GFX_CLUTMATCHER_ClutMatcherTag GFX_CLUTMATCHER_ClutMatcher;


/**
 * @name Component return codes
 * @{
 */
#define GFX_CLUTMATCHER_STATUS_OK               SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUTMATCHER_IF_ID, SEVERITY_NONE,   0)                        /*!< @brief No error */
#define GFX_CLUTMATCHER_STATUS_NO_WORK          SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUTMATCHER_IF_ID, SEVERITY_NONE,   GFX_STATUS_NO_WORK)       /*!< @brief \ref GFX_STATUS_NO_WORK "No work to do". Not an error. */
#define GFX_CLUTMATCHER_STATUS_BAD_ARGUMENT     SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUTMATCHER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_ARGUMENT)  /*!< @brief \ref GFX_STATUS_BAD_ARGUMENT "Bad argument" */
#define GFX_CLUTMATCHER_STATUS_BAD_VALUE        SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUTMATCHER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_VALUE)     /*!< @brief \ref GFX_STATUS_BAD_VALUE "Bad value" */
#define GFX_CLUTMATCHER_STATUS_ERROR            SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUTMATCHER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_ERROR)         /*!< @brief \ref GFX_STATUS_ERROR "Some error occurred" */
#define GFX_CLUTMATCHER_STATUS_INTERNAL         SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUTMATCHER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_INTERNAL)      /*!< @brief \ref GFX_STATUS_INTERNAL "Internal error" */
#define GFX_CLUTMATCHER_STATUS_MEMORY           SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUTMATCHER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_MEMORY)        /*!< @brief \ref GFX_STATUS_MEMORY "Memory error" */
#define GFX_CLUTMATCHER_STATUS_NOT_FOUND        SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUTMATCHER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_FOUND)     /*!< @brief \ref GFX_STATUS_NOT_FOUND "Not found" */
#define GFX_CLUTMATCHER_STATUS_NOT_SUPPORTED    SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUTMATCHER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_SUPPORTED) /*!< @brief \ref GFX_STATUS_NOT_SUPPORTED "Request is not supported" */
#define GFX_CLUTMATCHER_STATUS_NULL_POINTER     SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUTMATCHER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NULL_POINTER)  /*!< @brief \ref GFX_STATUS_NULL_POINTER "NULL pointer" */
#define GFX_CLUTMATCHER_STATUS_UNDEFINED        SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUTMATCHER_IF_ID, SEVERITY_SEVERE, GFX_STATUS_UNDEFINED)     /*!< @brief \ref GFX_STATUS_UNDEFINED "Undefined" */

/** @} */

/*-----------------------------------------------------------------------------*/
/* Public interface */

/** @cond PRIVATE_API */
/**
 * @brief Returns the GFX Clutmatcher version string
 *
 * Retrieves the standard component's vertsion string, whose length cannot
 * exceed ::COMPONENT_MAX_VERSION_STRING_LENGTH.
 *
 * @param[out] pStaticVersionString   A Null terminated version string.
 *
 * @deprecated
 *   This function should not be called anymore. Use GFX_GetVersionString().
 *
 * @retval value   A ::SYSTEM_STATUS.
 */
extern SYSTEM_STATUS GFX_CLUTMATCHER_GetVersionString (char *pStaticVersionString);
/** @endcond */ /* PRIVATE_API */


/**
 * @brief Initialises the ClutMatcher library.
 *
 * @retval value   A ::SYSTEM_STATUS.
 *
 * @sa GFX_CLUTMATCHER_Term(), \ref GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_1 "Code examples".
 */
extern SYSTEM_STATUS GFX_CLUTMATCHER_Init (void);


/**
 * @brief Terminates the ClutMatcher library.
 *
 * @retval value   A ::SYSTEM_STATUS.
 *
 * @sa GFX_CLUTMATCHER_Init(), \ref GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_1 "Code examples".
 */
extern SYSTEM_STATUS GFX_CLUTMATCHER_Term (void);


/** @brief Create a \c GFX_CLUTMATCHER_ClutMatcher from a table of ARGB colors.
 *
 * The returned ClutMatcher, if valid, must be destroyed with GFX_CLUTMATCHER_Destroy().
 *
 * @param[in]  aNbColor    The number of colors in the table \a aPalette. Must be in the range [0,256].
 * @param[in]  aPalette    The table of ARGB colors. Must be non \e NULL.
 * @param[in]  aClutFormat A valid clut format defining the format of \a aPalette.
 *
 * @retval NULL       KO. A memory error occurred, or \a aPalette is \e NULL, or \a aClutFormat is not valid.
 * @retval pointer    OK. The GFX_CLUTMATCHER_ClutMatcher created.
 *
 * @sa GFX_CLUTMATCHER_Destroy(), \ref GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_2 "Code examples".
 */
extern GFX_CLUTMATCHER_ClutMatcher* GFX_CLUTMATCHER_Create (uint32_t aNbColor, const uint8_t* aPalette, GFX_ClutFormat aClutFormat);


/** @brief Reset a \c GFX_CLUTMATCHER_ClutMatcher.
 *
 * This function should be called whenever the content of the clut has been changed.
 *
 * @param[in]  aClutMatcher    A valid \c GFX_CLUTMATCHER_ClutMatcher. Must be non \e NULL.
 * @param[in]  aNbColor        The number of colors in the table \a aPalette. Must be in the range [0,256].
 * @param[in]  aPalette        The table of ARGB colors. Must be non \e NULL.
 * @param[in]  aClutFormat     A valid clut format defining the format of \a aPalette.
 *
 * @retval ::GFX_CLUTMATCHER_STATUS_OK                  OK.
 * @retval ::GFX_CLUTMATCHER_STATUS_NULL_POINTER        KO. \a aClutMatcher or \a aPalette is \e NULL.
 * @retval ::GFX_CLUTMATCHER_STATUS_NOT_SUPPORTED       KO. The pixel format \a aClutFormat is not supported.
 * @retval ::GFX_CLUTMATCHER_STATUS_BAD_ARGUMENT        KO. \a aNbColor is \e 0.
 * @retval Other                                        KO. A ::SYSTEM_STATUS otherwise.
 *
 * @sa \ref GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_3 "Code examples".
 *
 */
extern SYSTEM_STATUS GFX_CLUTMATCHER_Reset (GFX_CLUTMATCHER_ClutMatcher *aClutMatcher, uint32_t aNbColor, const uint8_t* aPalette, GFX_ClutFormat aClutFormat);


/** @brief Destroy a \c GFX_CLUTMATCHER_ClutMatcher.
 *
 * Free the resources used by \a aClutMatcher.
 *
 * @param[in,out]  aClutMatcher    A valid \c GFX_CLUTMATCHER_ClutMatcher. Must be non \e NULL.
 *
 * @post
 *   \a aClutMatcher should not be used after that call.
 *
 * @sa GFX_CLUTMATCHER_Create(), \ref GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_2 "Code examples".
 */
extern void GFX_CLUTMATCHER_Destroy (GFX_CLUTMATCHER_ClutMatcher *aClutMatcher);

/** @brief Destroy a \c GFX_CLUTMATCHER_DestroyCells.
 *
 * Free the clutmatcher cells used by \a aClutMatcher.
 *
 * @param[in,out]  aClutMatcher    A valid \c GFX_CLUTMATCHER_DestroyCells. Must be non \e NULL.
 *
 * @sa GFX_CLUTMATCHER_Create(), \ref GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_2 "Code examples".
 */
extern void GFX_CLUTMATCHER_DestroyCells (GFX_CLUTMATCHER_ClutMatcher *aClutMatcher);


/** @brief Look for a color in a \c GFX_CLUTMATCHER_ClutMatcher.
 *
 * Look for the specified color into the clut given at creation time and return the index
 * of a color close to the specified color. \n
 * There is no guarantee that the returned color is the closest color requested, even
 * in the case where the specified color is in the clut, but the call is faster than
 * parsing the whole table.
 *
 * @param[in]  aClutMatcher    A valid \c GFX_CLUTMATCHER_ClutMatcher. Must be non \e NULL.
 * @param[in]  aRed            Red value of the color to look for.
 * @param[in]  aGreen          Green value of the color to look for.
 * @param[in]  aBlue           Blue value of the color to look for.
 * @param[in]  aAlpha          Alpha value of the color to look for.
 *
 * @retval value   The index of the color found.
 *
 * @sa GFX_CLUTMATCHER_FindClosestColorRGBA(), \ref GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_4_1 "Code examples".
 */
extern uint8_t GFX_CLUTMATCHER_FindRGBA (GFX_CLUTMATCHER_ClutMatcher *aClutMatcher, uint8_t aRed, uint8_t aGreen, uint8_t aBlue, uint8_t aAlpha);


/**
 * @brief Look for a color from its red, green, blue and alpha componants in a table of ARGB colors.
 *
 * @param[in]  aClut        A non \e NULL pointer to the table of ARGB colors.
 * @param[in]  aClutFormat  A valid clut format defining the format of \a aPalette.
 * @param[in]  aNbColor     The number of colors in the table \a aPalette. Must be in the range [0,256].
 * @param[in]  aRed         The \e red composant of the color to look for.
 * @param[in]  aGreen       The \e green composant of the color to look for.
 * @param[in]  aBlue        The \e blue composant of the color to look for.
 * @param[in]  aAlpha       The \e alpha composant of the color to look for.
 *
 * @retval value    The index in the clut of a color that is either the exact color as
 *                  it has been specified by \a aRed, \a aGreen, \a aBlue and \a aAlpha,
 *                  if that color is part of the clut, of the closest color that has been found.
 *
 *
 * @sa GFX_CLUTMATCHER_FindRGBA(), \ref GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_4_2 "Code examples".
 */
extern uint8_t GFX_CLUTMATCHER_FindClosestColorRGBA (const uint8_t *aClut, GFX_ClutFormat aClutFormat, uint32_t aNbColor, uint8_t aRed, uint8_t aGreen, uint8_t aBlue, uint8_t aAlpha);


/**
 * @brief Return the clut of a ClutMatcher object.
 *
 * @param[in]  aClutMatcher A valid ::GFX_CLUTMATCHER_ClutMatcher.
 * @param[out] aNbColor     A pointer to a non \e NULL ::uint32_t. Used to return the number of entries in \a aClut.
 * @param[out] aClutFormat  A pointer to a non \e NULL ::GFX_ClutFormat. Used to return the pixel format of \a aClut.
 *
 * @retval pointer   If non \e NULL, the clut of \a aClutMatcher.
 *
 *
 * @sa \ref GFX_CLUTMATCHER_USER_GUIDE_USE_CASE_5 "Code examples".
 */
extern const uint8_t* GFX_CLUTMATCHER_GetClut (GFX_CLUTMATCHER_ClutMatcher *aClutMatcher, uint32_t *aNbColor, GFX_ClutFormat *aClutFormat);

/** @} *//* group GFX_CLUTMATCHER */


#ifdef __cplusplus
};
#endif


#endif /* GFX_CLUTMATCHER_H_ */
