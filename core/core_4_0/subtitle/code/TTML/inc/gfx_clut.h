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
#ifndef GFX_CLUT_H_
#define GFX_CLUT_H_

#include <gfx_clutmatcher.h>

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @if STANDALONE_ICD
 *   @mainpage GFX_CLUT GFX_CLUT Interface
 *
 *   @par Darwin Platform Components
 *   - @ref GFX_CLUT
 * @endif
 */


/**
 * @if STANDALONE_ICD
 *   @defgroup GFX_CLUT          GFX_CLUT (Clut Management)
 *   @ingroup GFX
 * @endif
 */


/**
 *  @page GFX_CLUT_USER_GUIDE GFX_CLUT User Guide
 *  @{
 *
 *  The \e GFX_CLUT object has been created to allow components to share cluts without dealing
 *  with the inner clut format.
 *
 *  This user guide will help you with:
 *     \li \ref GFX_CLUT_USER_GUIDE_USE_CASE_1         "Initializing" the \e GFX_CLUT library.
 *     \li \ref GFX_CLUT_USER_GUIDE_USE_CASE_PREFERRED "Get the preferred clut pixel format"
 *     \li \ref GFX_CLUT_USER_GUIDE_USE_CASE_2         "Creating" a GFX_CLUT.
 *     \li \ref GFX_CLUT_USER_GUIDE_USE_CASE_3         "Using" a GFX_CLUT.
 *     \li \ref GFX_CLUT_USER_GUIDE_USE_CASE_4         "Finding a color by its ARGB definition" in a GFX_CLUT.
 *     \li \ref GFX_CLUT_USER_GUIDE_USE_CASE_5         "Getting the clut" of a GFX_CLUT.
 *     \li \ref GFX_CLUT_USER_GUIDE_USE_CASE_6         "Getting the GFX_CLUTMATCHER" of a GFX_CLUT.
 *     \li \ref GFX_CLUT_USER_GUIDE_USE_CASE_7         "Changing the clut" of a GFX_CLUT.
 *     \li \ref GFX_CLUT_USER_GUIDE_USE_CASE_8         "Testing whether or not the clut has any non full opaque color".
 *
 *
 *  @}
 */
/**
 *  @page GFX_CLUT_USER_GUIDE_USE_CASE_1                GFX_CLUT library initialization
 *  @{
 *
 *  The \c GFX_CLUT library should always be initialized before any use of one of the \c GFX_CLUT \c API functions. \n
 *  Once this initialization has been performed, the user may use the \c GFX_CLUT library.
 *
 *  @dontinclude test_clut.c
 *  @until gfx_clut
 *  @skip void test_CodeClut_LiBManagement
 *  @line
 *  @skipline Initialization
 *  @until status
 *  @line
 *  @skipline Always initialize
 *  @until GFX_CLUT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @}
 */
/**
 *  @page GFX_CLUT_USER_GUIDE_USE_CASE_PREFERRED       GFX Preferred Clut Pixel Format
 *  @{
 *
 *  Cluts in GFX are always saved with the same clut pixel format, no matter the clut
 *  pixel format used for the clut passed on at creation time of a \e GFX_CLUT object.
 *
 *  This clut pixel format is determined at initialization time and depends on the platform.
 *
 *  This value can be retrieved with GFX_GetInternalClutFormat().
 *
 *  @dontinclude test_clut.c
 *  @until gfx_clut
 *  @skip doxygen marker for myGetClutItems
 *  @line (to move to next empty line)
 *  @until to your colors
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeClut_Create
 *  @line
 *  @skipline Creation
 *  @until myClut
 *  @line
 *  @skipline Always initialize
 *  @until Create a GFX Clut
 *  @skip GFX_CLUT_Destroy
 *  @skip }
 *  @line (to move to next empty line)
 *  @until GFX_CLUT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @}
 */
/**
 *  @page GFX_CLUT_USER_GUIDE_USE_CASE_2               GFX_CLUT creation
 *
 *  A \e GFX_CLUT object is created from:
 *      \li an array of bytes specifying the RGBA values of the clut entries,
 *      \li the number of entries in that array,
 *      \li the format used to encode these entries.
 *
 *  @warning
 *  The array is an array of bytes and does not depend on the endianness of the STB. \n
 *  The ::GFX_ClutFormat formats used only determines which channel comes first.
 *
 *  @dontinclude test_clut.c
 *  @until gfx_clut
 *  @skip doxygen marker for myGetClutItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeClut_Create
 *  @line
 *  @skipline Creation
 *  @until myClut
 *  @line
 *  @skipline Always initialize
 *  @until GFX_CLUT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @}
 */
/**
 *  @page GFX_CLUT_USER_GUIDE_USE_CASE_3               GFX_CLUT use
 *
 *  When a \e GFX_CLUT object is shared by several clients, each one of these clients
 *  should reference the \e GFX_CLUT when it receives the clut handle, and dereference
 *  the clut handle when it is no longer used.
 *
 *  The \e GFX_CLUT object will remain valid until all reference calls have not been
 *  canceled by an unreference call.
 *
 *  @dontinclude test_clut.c
 *  @until gfx_clut
 *  @skip doxygen marker for myGetClutItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeClut_Reference
 *  @line
 *  @skipline Use
 *  @until myClut
 *  @line
 *  @skipline Always initialize
 *  @until GFX_CLUT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @}
 */
/**
 *  @page GFX_CLUT_USER_GUIDE_USE_CASE_4               GFX_CLUT color search
 *
 *  @dontinclude test_clut.c
 *  @until gfx_clut
 *  @skip doxygen marker for myGetClutItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeClut_FindRGBA
 *  @line
 *  @skipline Find
 *  @until myClut
 *  @line
 *  @skipline Always initialize
 *  @until GFX_CLUT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 * @}
 */
/**
 *  @page GFX_CLUT_USER_GUIDE_USE_CASE_5               GFX_CLUT internal clut
 *
 *  @dontinclude test_clut.c
 *  @until gfx_clut
 *  @skip doxygen marker for myGetClutItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeClut_GetClut
 *  @line
 *  @skipline Get the clut
 *  @until myClut
 *  @line
 *  @skipline Always initialize
 *  @until GFX_CLUT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 * @}
 */
/**
 *  @page GFX_CLUT_USER_GUIDE_USE_CASE_6               GFX_CLUT internal GFX_CLUTMATCHER object
 *
 *  @dontinclude test_clut.c
 *  @until gfx_clut
 *  @skip doxygen marker for myGetClutItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeClut_GetClutMatcher
 *  @line
 *  @skipline Get the ClutMatcher
 *  @until myClut
 *  @line
 *  @skipline Always initialize
 *  @until GFX_CLUT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 * @}
 */
/**
 *  @page GFX_CLUT_USER_GUIDE_USE_CASE_7               GFX_CLUT clut modifications
 *
 *  @dontinclude test_clut.c
 *  @until gfx_clut
 *  @skip doxygen marker for myGetClutItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeClut_Reset
 *  @line
 *  @skipline Change the clut
 *  @until myClut
 *  @line
 *  @skipline Always initialize
 *  @until GFX_CLUT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 * @}
 */
/**
 *  @page GFX_CLUT_USER_GUIDE_USE_CASE_8               GFX_CLUT test for non full opaque colors
 *
 *  @dontinclude test_clut.c
 *  @until gfx_clut
 *  @skip doxygen marker for myGetClutItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeClut_HasTransparent
 *  @line
 *  @skipline Test whether or not
 *  @until flag
 *  @line
 *  @skipline Always initialize
 *  @until GFX_CLUT_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 * @}
 */


/**
 *  @addtogroup GFX_CLUT
 *  @{
 *
 * \c GFX_CLUT is an interface that allows to share Color Look Up Tables (cluts).
 *
 * Main operations are:
 *   \li \ref GFX_CLUT_Create "Create" and \ref GFX_CLUT_Destroy "Destroy" a Clut.
 *   \li \ref GFX_CLUT_Reference "Reference" and \ref GFX_CLUT_Unreference "Unreference" a Clut.
 *   \li \ref GFX_CLUT_FindRGBA "Find a color" in a Clut.
 *   \li \ref GFX_CLUT_GetClut "Get the clut" of a GFX_CLUT.
 *   \li \ref GFX_CLUT_GetClutMatcher "Get the clutmatcher" of a GFX_CLUT.
 *   \li \ref GFX_CLUT_Reset "Change the clut" of a GFX_CLUT.
 *   \li \ref GFX_CLUT_HasTransparent "Test whether or not the clut has any non full opaque color".
 *
 * Code examples of these operations are given in the \ref GFX_CLUT_USER_GUIDE "user guide".
 *
 */


/**
 * @name Component return codes
 * @{
 */
#define GFX_CLUT_STATUS_OK               SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUT_IF_ID, SEVERITY_NONE,   0)                        /*!< @brief No error */
#define GFX_CLUT_STATUS_BAD_ARGUMENT     SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_ARGUMENT)  /*!< @brief \ref GFX_STATUS_BAD_ARGUMENT "Bad argument" */
#define GFX_CLUT_STATUS_BAD_VALUE        SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_VALUE)     /*!< @brief \ref GFX_STATUS_BAD_VALUE "Bad value" */
#define GFX_CLUT_STATUS_ERROR            SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_ERROR)         /*!< @brief \ref GFX_STATUS_ERROR "Some error occurred" */
#define GFX_CLUT_STATUS_MAX_REACHED      SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_MAX_REACHED)   /*!< @brief \ref GFX_STATUS_MEMORY "Max reached" */
#define GFX_CLUT_STATUS_MEMORY           SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_MEMORY)        /*!< @brief \ref GFX_STATUS_MEMORY "Memory error" */
#define GFX_CLUT_STATUS_NOT_SUPPORTED    SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_SUPPORTED) /*!< @brief \ref GFX_STATUS_NOT_SUPPORTED "Request is not supported" */
#define GFX_CLUT_STATUS_NULL_POINTER     SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NULL_POINTER)  /*!< @brief \ref GFX_STATUS_NULL_POINTER "NULL pointer" */
#define GFX_CLUT_STATUS_UNDEFINED        SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_CLUT_IF_ID, SEVERITY_SEVERE, GFX_STATUS_UNDEFINED)     /*!< @brief \ref GFX_STATUS_UNDEFINED "Undefined" */

/** @} */

/*-----------------------------------------------------------------------------*/
/* Public interface */

/** @brief Handle to a private \e GFX_CLUT_Clut object.
    The object itself is private and its fields should not be directly accessed.
*/
typedef uint32_t GFX_CLUT_ClutHandle;


/** @brief Invalid clut handle.
*/
#define GFX_CLUT_HANDLE_INVALID          0UL


/** @cond PRIVATE_API */
/**
 * @brief Returns the GFX Clut version string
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

extern SYSTEM_STATUS GFX_CLUT_GetVersionString (char *pStaticVersionString);
/** @endcond */ /* PRIVATE_API */


/**
 * @brief Initialises the Clut library.
 *
 * @retval value   A ::SYSTEM_STATUS.
 *
 * @sa GFX_CLUT_Term(), \ref GFX_CLUT_USER_GUIDE_USE_CASE_1 "Code examples".
 */
extern SYSTEM_STATUS GFX_CLUT_Init (void);


/**
 * @brief Terminates the Clut library.
 *
 * @retval value   A ::SYSTEM_STATUS.
 *
 * @sa GFX_CLUT_Init(), \ref GFX_CLUT_USER_GUIDE_USE_CASE_1 "Code examples".
 */
extern SYSTEM_STATUS GFX_CLUT_Term (void);


/**
 * @brief Create a Clut object.
 *
 * Create a new Clut object and increment its internal referecne counter.
 *
 * The created Clut object should be freed with GFX_CLUT_Destroy().
 *
 * @param[in]  aClut        A non \e NULL pointer to the clut entries.
 * @param[in]  aNbColor     The number of clut entries in \a aClut. Must be non \e 0.
 * @param[in]  aClutFormat  The format of \a aClut.
 * @param[out] aClutHandle  A non \e NULL pointer on a ::GFX_CLUT_ClutHandle
 *                          where the handle of the new clut is stored.
 *
 * @retval value   A ::SYSTEM_STATUS.
 *
 * @sa GFX_CLUT_Destroy(), GFX_CLUT_Reference(), GFX_CLUT_Unreference(),
 *     \ref GFX_CLUT_USER_GUIDE_USE_CASE_2 "Code examples".
 */
extern SYSTEM_STATUS GFX_CLUT_Create (const uint8_t *aClut, uint32_t aNbColor, GFX_ClutFormat aClutFormat, GFX_CLUT_ClutHandle *aClutHandle);


/**
 * @brief Destroy a Clut object.
 *
 * Decrease the internal reference counter of \a aClutHandle. If the new value
 * of that counter is \e 0, \a aClutHandle is destroyed and all its allocated
 * resources are freed.
 *
 * @param[in]  aClutHandle  A valid ::GFX_CLUT_ClutHandle.
 *
 * @retval value   A ::SYSTEM_STATUS.
 *
 * @sa GFX_CLUT_Create(), GFX_CLUT_Reference(), GFX_CLUT_Unreference(),
 *     \ref GFX_CLUT_USER_GUIDE_USE_CASE_2 "Code examples".
 */
extern SYSTEM_STATUS GFX_CLUT_Destroy (GFX_CLUT_ClutHandle aClutHandle);


/**
 * @brief Reference a Clut object.
 *
 * Increase the internal reference counter of \a aClutHandle.
 *
 * Every successful call to GFX_CLUT_Reference() for a Clut \a aClutHandle should
 * be followed by a single call to GFX_CLUT_Unreference() for that same Clut when
 * it is not used anymore.
 *
 * @param[in]  aClutHandle  A valid ::GFX_CLUT_ClutHandle.
 *
 * @retval value   A ::SYSTEM_STATUS.
 *
 * @sa GFX_CLUT_Create(), GFX_CLUT_Destroy(), GFX_CLUT_Unreference(),
 *     \ref GFX_CLUT_USER_GUIDE_USE_CASE_3 "Code examples".
 */
extern SYSTEM_STATUS GFX_CLUT_Reference (GFX_CLUT_ClutHandle aClutHandle);


/**
 * @brief Unreference a Clut object.
 *
 * Decrease the internal reference counter of \a aClutHandle. If the new value
 * of that counter is \e 0, \a aClutHandle is destroyed and all its allocated
 * resources are freed.
 *
 * @param[in]  aClutHandle  A valid ::GFX_CLUT_ClutHandle.
 *
 * @retval value   A ::SYSTEM_STATUS.
 *
 * @sa GFX_CLUT_Create(), GFX_CLUT_Destroy(), GFX_CLUT_Reference(),
 *     \ref GFX_CLUT_USER_GUIDE_USE_CASE_3 "Code examples".
 */
extern SYSTEM_STATUS GFX_CLUT_Unreference (GFX_CLUT_ClutHandle aClutHandle);



/**
 * @brief Look for a color from its red, green, blue and alpha componants in a Clut object.
 *
 * @param[in]  aClutHandle  A valid ::GFX_CLUT_ClutHandle.
 * @param[in]  aRed         The \e red composant of the color to look for.
 * @param[in]  aGreen       The \e green composant of the color to look for.
 * @param[in]  aBlue        The \e blue composant of the color to look for.
 * @param[in]  aAlpha       The \e alpha composant of the color to look for.
 *
 * @retval value    The index in the clut of a color as found by GFX_CLUTMATCHER_FindRGBA().
 *                  It may not be the exact color.
 *
 * @sa GFX_CLUTMATCHER_FindRGBA(), GFX_CLUTMATCHER_FindClosestColorRGBA()
 */
extern uint8_t GFX_CLUT_FindRGBA (GFX_CLUT_ClutHandle aClutHandle, uint8_t aRed, uint8_t aGreen, uint8_t aBlue, uint8_t aAlpha);


/**
 * @brief Return the clut of a Clut object.
 *
 * @param[in]  aClutHandle  A valid ::GFX_CLUT_ClutHandle.
 * @param[out] aClut        A pointer to a non \e NULL const ::uint8_t*. Used to return the clut of \a aClutHandle.
 * @param[out] aNbColor     A pointer to a non \e NULL ::uint32_t. Used to return the number of entries in \a aClut.
 * @param[out] aClutFormat  A pointer to a non \e NULL ::GFX_ClutFormat. Used to return the pixel format of \a aClut.
 *
 * @retval value   A ::SYSTEM_STATUS.
 *
 */
extern SYSTEM_STATUS GFX_CLUT_GetClut (GFX_CLUT_ClutHandle aClutHandle, const uint8_t **aClut, uint32_t *aNbColor, GFX_ClutFormat *aClutFormat);


/**
 * @brief Return the ::GFX_CLUTMATCHER_ClutMatcher of a Clut object.
 *
 * @warning
 * The return ::GFX_CLUTMATCHER_ClutMatcher, if non \e NULL, shall not be destroyed nor modified.
 *
 * @param[in]  aClutHandle  A valid ::GFX_CLUT_ClutHandle.
 * @param[out] aClutMatcher A pointer to a non \e NULL ::GFX_CLUTMATCHER_ClutMatcher.
 *                          Used to return the ::GFX_CLUTMATCHER_ClutMatcher associated with \a aClutHandle, if any.
 *
 * @retval value   A ::SYSTEM_STATUS.
 *
 */
extern SYSTEM_STATUS GFX_CLUT_GetClutMatcher (GFX_CLUT_ClutHandle aClutHandle, GFX_CLUTMATCHER_ClutMatcher **aClutMatcher);


/**
 * @brief Replace the clut of a Clut object.
 *
 * @param[in]  aClutHandle  A valid ::GFX_CLUT_ClutHandle.
 * @param[in]  aNbColor     The number of clut entries in \a aClut. Must be non \e 0.
 * @param[in]  aClut        A non \e NULL pointer to the clut entries.
 * @param[in]  aClutFormat  The format of \a aClut.
 *
 * @retval value   A ::SYSTEM_STATUS.
 *
 * @sa GFX_CLUT_Create()
 */
extern SYSTEM_STATUS GFX_CLUT_Reset (GFX_CLUT_ClutHandle aClutHandle, uint32_t aNbColor, const uint8_t* aClut, GFX_ClutFormat aClutFormat);


/**
 * @brief Test whether or not the clut of a Clut object has any non full opaque color.
 *
 * @param[in]  aClutHandle  A valid ::GFX_CLUT_ClutHandle.
 * @param[out] aFlag        A pointer to a non \e NULL ::bool.
 *                          Set to \e false if all the colors of the clut are full opaque.
 *                          Set to \e true if one or more color of the clut is semi opaque or transparent.
 *
 * @retval value   A ::SYSTEM_STATUS.
 *
 */
extern SYSTEM_STATUS GFX_CLUT_HasTransparent (GFX_CLUT_ClutHandle aClutHandle, bool *aFlag);

/** @} *//* group GFX_CLUT */


#ifdef __cplusplus
};
#endif


#endif /* GFX_CLUT_H_ */
