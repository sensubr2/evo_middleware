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
#ifndef GFX_SURFACE_H_
#define GFX_SURFACE_H_

#include <gfx_clut.h>

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @if STANDALONE_ICD
 *   @mainpage GFX_SURFACE GFX_SURFACE Interface
 *
 *   @par Darwin Platform Components
 *   - @ref GFX_SURFACE
 * @endif
 */


/**
 * @if STANDALONE_ICD
 *   @defgroup GFX_SURFACE              GFX_SURFACE (Surface Management)
 *   @ingroup GFX
 * @endif
 */


/**
 *  @page GFX_SURFACE_USER_GUIDE GFX_SURFACE User Guide
 *  @{
 *
 *  This user guide will help you with:
 *     \li \ref GFX_SURFACE_USER_GUIDE_INIT     "Initializing the \e GFX_SURFACE library".
 *     \li \ref GFX_SURFACE_USER_GUIDE_MEMORY   "Set the size of the contiguous memory".
 *     \li \ref GFX_SURFACE_USER_GUIDE_CREATION "Create and configure CLUT and non-CLUT surfaces".
 *     \li \ref GFX_SURFACE_USER_GUIDE_GET_INFO "Get surface information and data".
 *
 *  @}
 */
/**
 *  @page GFX_SURFACE_USER_GUIDE_INIT                GFX_SURFACE library initialization
 *  @{
 *
 *  The \c GFX_SURFACE library should always be initialized before any use of one of the \c GFX_SURFACE \c API functions. \n
 *  Once this initialization has been performed, the user may use the \c GFX_SURFACE library.
 *
 *  @dontinclude test_surface.c
 *  @until gfx_surface
 *  @skip void test_Code_LiBManagement
 *  @line
 *  @skipline Initialization
 *  @until status
 *  @line
 *  @skipline Always initialize
 *  @until GFX_SURFACE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @}
 */
/**
 *  @page GFX_SURFACE_USER_GUIDE_MEMORY                 GFX_SURFACE contiguous memory settings
 *
 *  The size of the contiguous memory is initialized to the value set in the \e GFX configuration
 *  file.
 *  However, it is possible to override that value, once the \e GFX_SURFACE interface has been
 *  \ref GFX_SURFACE_Init "initialized" and provided that no object has been created from the
 *  contiguous memory yet (\ref GFX_SURFACE_CreateFromMemory "surface" or
 *  \ref GFX_IMAGE_CreateFromContinuousMemory "image").
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_SURFACE_USER_GUIDE_MEMORY_1
 *
 *  @section GFX_SURFACE_USER_GUIDE_MEMORY_1            1   Setting a new size to the contiguous memory
 *  @dontinclude test_surface.c
 *  @until gfx_surface
 *  @skip doxygen marker for myGetContiguousMemorySize
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeSur_SetContiguousMemory
 *  @line
 *  @skipline Setting
 *  @until contiguousMemorySize
 *  @line
 *  @skipline Initialize
 *  @until GFX_SURFACE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @}
 */
/**
 *  @page GFX_SURFACE_USER_GUIDE_CREATION               GFX_SURFACE creation
 *
 *  A \c GFX_SURFACE may be created either from a CDI surface or from the
 *  contiguous memory device.
 *  When creating a \c GFX_SURFACE, its dimensions and its pixel format must be specified.
 *  These will not be able to change throughout the lifetime of the \c GFX_SURFACE.
 *  For CLUT \c GFX_SURFACE, the clut must also be passed on to the \c GFX_SURFACE.
 *  However, the clut may dynamically be changed once the \c GFX_SURFACE is created.
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_SURFACE_USER_GUIDE_CREATION_1
 *     \li \ref GFX_SURFACE_USER_GUIDE_CREATION_1_1
 *     \li \ref GFX_SURFACE_USER_GUIDE_CREATION_1_2
 *     \li \ref GFX_SURFACE_USER_GUIDE_CREATION_2
 *     \li \ref GFX_SURFACE_USER_GUIDE_CREATION_2_1
 *     \li \ref GFX_SURFACE_USER_GUIDE_CREATION_2_2
 *
 *  \n
 *  \n
 *
 *  @section GFX_SURFACE_USER_GUIDE_CREATION_1          1   Creation of non CLUT GFX_SURFACE
 *  @subsection GFX_SURFACE_USER_GUIDE_CREATION_1_1     1.1 Creation from a CDI surface Id
 *  @dontinclude test_surface.c
 *  @until gfx_surface
 *  @skip doxygen marker for myGetNonClutSurfaceIdItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeSur_CreationFromId
 *  @line
 *  @skipline Creation
 *  @until surfaceId
 *  @line
 *  @skipline Initialize
 *  @until GFX_SURFACE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @subsection GFX_SURFACE_USER_GUIDE_CREATION_1_2     1.2 Creation from the contiguous memory
 *  @dontinclude test_surface.c
 *  @until gfx_surface
 *  @skip doxygen marker for myGetNonClutSurfaceMemoryItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeSur_CreationFromMemory
 *  @line
 *  @skipline Creation
 *  @until height
 *  @line
 *  @skipline Initialize
 *  @until GFX_SURFACE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_SURFACE_USER_GUIDE_CREATION_2          2   Creation of CLUT GFX_SURFACE
 *  @subsection GFX_SURFACE_USER_GUIDE_CREATION_2_1     2.1 Creation from a CDI surface Id
 *  @dontinclude test_surface.c
 *  @until gfx_surface
 *  @skip doxygen marker for myGetClutSurfaceIdItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeSur_CreationClutFromId
 *  @line
 *  @skipline Creation
 *  @until surfaceId
 *  @line
 *  @skipline Initialize
 *  @until GFX_SURFACE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @subsection GFX_SURFACE_USER_GUIDE_CREATION_2_2     2.2 Creation from the contiguous memory
 *  @dontinclude test_surface.c
 *  @until gfx_surface
 *  @skip doxygen marker for myGetClutSurfaceMemoryItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeSur_CreationClutFromMemory
 *  @line
 *  @skipline Creation
 *  @until myClut
 *  @line
 *  @skipline Initialize
 *  @until GFX_SURFACE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *
 *  @}
 */
/**
 *  @page GFX_SURFACE_USER_GUIDE_GET_INFO               Getting information about a GFX_SURFACE
 *
 *  This chapter contains the following sections:
 *     \li \ref GFX_SURFACE_USER_GUIDE_GET_INFO_1
 *     \li \ref GFX_SURFACE_USER_GUIDE_GET_INFO_2
 *
 *  @section GFX_SURFACE_USER_GUIDE_GET_INFO_1          1 General GFX_SURFACE information
 *  @dontinclude test_surface.c
 *  @until gfx_surface
 *  @skip doxygen marker for myGetClutSurfaceIdItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeSur_GetGeneralInfo
 *  @line
 *  @skipline Get general
 *  @until surfaceId
 *  @line
 *  @skipline Initialize
 *  @until GFX_SURFACE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 *  @section GFX_SURFACE_USER_GUIDE_GET_INFO_2          2 Data of a GFX_SURFACE
 *  @dontinclude test_surface.c
 *  @until gfx_surface
 *  @skip doxygen marker for myGetNonClutSurfaceMemoryItems
 *  @line (to move to next empty line)
 *  @until Add your own code
 *  @line {
 *  @skip doxygen marker
 *  @skip }
 *  @until return status;
 *  @until }
 *  @skip void test_CodeSur_GetData
 *  @line
 *  @skipline Get Data from
 *  @until height
 *  @line
 *  @skipline Initialize
 *  @until GFX_SURFACE_Term
 *  @line }
 *  @line
 *  @skip return
 *  @until }
 *
 * @}
 */


/**
 *  @addtogroup GFX_SURFACE
 *  @{
 *
 * The \c GFX_SURFACE interface implements a CDI surface proxy.
 * It provides a shared access to the CDI surface devices.
 * It also makes use of the contiguous memory device.
 *
 * Conceptually, a \c GFX_SURFACE may be a CDI surface or a bitmap allocated within the memory of
 * a CDI contiguous memory device. Each type of \c GFX_SURFACE is created with a different API function.
 * In both cases, the memory is physically contiguous (not managed by the MMU) and both
 * types of surface can be used directly by all API functions that take a \c GFX_SURFACE as
 * argument.
 *
 * Drawing in a \c GFX_SURFACE can be performed in several ways:
 *    \li Surfaces can be used as the \ref GFX_PAINTER_SetGFX_Surface "target" of a ::GFX_PAINTER (software rendering).
 *        All drawing operations applied to such a ::GFX_PAINTER are then done on the surface.
 *        See the \ref GFX_PAINTER_USER_GUIDE "GFX_PAINTER user guide" for code examples.
 *    \li Surfaces can be used as the destination of a ::GFX_BLITTER operation (hardware rendering).
 *        See the \ref GFX_BLITTER_USER_GUIDE "GFX_BLITTER user guide" for code examples.
 *    \li Direct drawing can be performed on a \c GFX_SURFACE.
 *
 * Furthermore, a \c GFX_SURFACE can be used as the source of a ::GFX_PAINTER operation or
 * of a ::GFX_BLITTER operation.
 *
 * Main \c GFX_SURFACE operations are:
 *   \li \ref GFX_SURFACE_SetContiguousMemorySize "Set the size of the contiguous memory".
 *   \li \ref GFX_SURFACE_CreateFromMemory "Create a \c GFX_SURFACE from the contiguous memory".
 *   \li \ref GFX_SURFACE_CreateFromId "Create a \c GFX_SURFACE from a CDI surface".
 *   \li \ref GFX_SURFACE_CreateSurface "Create a EGL Surface that can be used as an texture image by OPenGLES"
 *   \li \ref GFX_SURFACE_CreateVideo "Create a \c VIDEO SURFACE from a CDI surface".
 *   \li \ref GFX_SURFACE_Destroy "Destroy" a \c GFX_SURFACE.
 *   \li \ref GFX_SURFACE_GetSurfaceId "Get the CDI surface Id" of a \c GFX_SURFACE.
 *   \li \ref GFX_SURFACE_GetGFX_Clut "Get" and \ref GFX_SURFACE_SetGFX_Clut "Set" the ::GFX_CLUT of a \c GFX_SURFACE.
 *   \li \ref GFX_SURFACE_GetDimension "Get" and GFX_SURFACE_SetDimension "set" the dimensions of a \c GFX_SURFACE.
 *   \li \ref GFX_SURFACE_GetPixelFormat "Get the pixel format" of a \c GFX_SURFACE.
 *   \li \ref GFX_SURFACE_GetData "Get the data" of a \c GFX_SURFACE.
 *
 * Code examples of these operations are given in the \ref GFX_SURFACE_USER_GUIDE "user guide".
 */

/** @brief Handle to a private GFX_SURFACE object.
 *
 * The object itself is private and its fields should not be directly accessed.
 */
typedef struct GFX_SURFACE_SurfaceRecTag *GFX_SURFACE_Surface;


/**
 * @name Component return codes
 * @{
 */
#define GFX_SURFACE_STATUS_OK             SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SURFACE_IF_ID, SEVERITY_NONE,   0)                         /*!< @brief No error */
#define GFX_SURFACE_STATUS_BAD_ARGUMENT   SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SURFACE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_ARGUMENT)   /*!< @brief \ref GFX_STATUS_BAD_ARGUMENT "Bad argument" */
#define GFX_SURFACE_STATUS_BAD_STATE      SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SURFACE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_BAD_STATE)      /*!< @brief \ref GFX_STATUS_BAD_STATE "Bad state" */
#define GFX_SURFACE_STATUS_CDI            SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SURFACE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_CDI)            /*!< @brief \ref GFX_STATUS_CDI "CDI error" */
#define GFX_SURFACE_STATUS_CONTIGUOUS_MEM SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SURFACE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_CONTIGUOUS_MEM) /*!< @brief \ref GFX_STATUS_CONTIGUOUS_MEM "Contiguous memory error" */
#define GFX_SURFACE_STATUS_INTERNAL       SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SURFACE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_INTERNAL)       /*!< @brief \ref GFX_STATUS_INTERNAL "Internal error" */
#define GFX_SURFACE_STATUS_MEMORY         SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SURFACE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_MEMORY)         /*!< @brief \ref GFX_STATUS_MEMORY "Memory error" */
#define GFX_SURFACE_STATUS_NOT_SUPPORTED  SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SURFACE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_SUPPORTED)  /*!< @brief \ref GFX_STATUS_NOT_SUPPORTED "Not supported" */
#define GFX_SURFACE_STATUS_NULL_POINTER   SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SURFACE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NULL_POINTER)   /*!< @brief \ref GFX_STATUS_NULL_POINTER "Null pointer" */
#define GFX_SURFACE_STATUS_NOT_FOUND   	  SYSTEM_MAKE_COMPONENT_STATUS(GFX_COMP_ID, GFX_SURFACE_IF_ID, SEVERITY_SEVERE, GFX_STATUS_NOT_FOUND)  	   /*!< @brief \ref GFX_STATUS_NOT_FOUND "Not Found" */
/** @} */

/**
 * @name Component attributes
 * @{
 */
/* Config attributes */
#define GFX_SURFACE_ATTR_UNDEF                                          (0x000000U)
#define GFX_SURFACE_ATTR_WIDTH                                          (0xF00000U)
#define GFX_SURFACE_ATTR_HEIGHT                                         (0xF00021U)
#define GFX_SURFACE_ATTR_PIXEL_FORMAT                                   (0xF00022U)
#define GFX_SURFACE_ATTR_EGL_IMAGE_SRC                                  (0xF00023U)
#define GFX_SURFACE_ATTR_TYPE                                           (0xF00024U)
#define GFX_SURFACE_ATTR_CDI_SURFACE_ID                                 (0xF00025U)
#define GFX_SURFACE_ATTR_NATIVEPIXMAP_CROSSPROCESSID                    (0xF00026U) /* Deprecated , please use GFX_SURFACE_ATTR_CROSSPROCESSID */
#define GFX_SURFACE_ATTR_CROSSPROCESSID					(0xF00026U)		/**/
#define GFX_SURFACE_ATTR_VIEWPORT_ATTACHMENT                            (0xF00027U) /* Shall be true for for native pixmap when direct attachment is supported*/
#define GFX_SURFACE_ATTR_NONE                                           (0xF000FFU) /* Attrib list terminator */
/** @} */

#define GFX_SURFACE_ATTR_TYPE_BITMAP       (0x4U) /* Surface Type Attribute of EGL Surface, this could be also a cross process surface */
#define GFX_SURFACE_ATTR_TYPE_VIDEO        (0x8U) /* Surface Type Attribute of Video Surface */
#define GFX_SURFACE_ATTR_TYPE_STREAM_SINK  (0x20U)/* Surface Type Attribute of Stream Sink Source Surface */

/**
 * @name Surface properties
 * @{
 */
/* Surface properties */
#define GFX_SURFACE_PROP_UNDEF         							(0x000000U)
#define GFX_SURFACE_PROP_UINT32_STEREO_MODE   					(0x000001U)  /*!< @brief Used to specify the stereo mode of the surface */
#define GFX_SURFACE_PROP_UINT32_CDI_SURFACE_ID  				(0x000002U)  /*!< @brief Used to update dynamically a CDI surface ID of a video surface */
#define GFX_SURFACE_PROP_UINT32_PIXEL_FORMAT    				(0x000003U)  /*!< @brief Used to update dynamically a pixel format of a video surface */
#define GFX_SURFACE_PROP_UINT32_NATIVEPIXMAP_CROSSPROCESSID 	(0x000004U)  /*!< @brief Used to retrieve or set native pixmap cross process id */
#define GFX_SURFACE_PROP_UINT32_CROSS_PROCESS_ID 				(0x000005U)  /*!< @brief Used to retrieve or set cross process id actually assigned to surface*/
/** @} */


/**
 * @name Stereo mode properties, @see #GFX_SURFACE_PROP_STEREO_MODE
 * @{
 */
/* Surface properties */
#define GFX_SURFACE_STEREO_MODE_UNDEF         (0x00000000U) /*!< @brief Stereo mode undefined */
#define GFX_SURFACE_STEREO_MODE_NONE          (0xFF000001U) /*!< @brief Stereo mode none : only one image is drawn into the surface  */
#define GFX_SURFACE_STEREO_MODE_SIDE_BY_SIDE  (0xFF000002U) /*!< @brief Stereo mode side by side : the left and right images are drawn on half left and right surface side*/
#define GFX_SURFACE_STEREO_MODE_TOP_BOTTOM    (0xFF000004U) /*!< @brief Stereo mode top bottom : the left and right images are drawn on half top and bottom surface side*/
/** @} */


/** @cond PRIVATE_API */
/**
 * @brief Returns the GFX Surface version string.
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
extern SYSTEM_STATUS GFX_SURFACE_GetVersionString (char *pStaticVersionString);
/** @endcond */ /* PRIVATE_API */


/**
 * @brief Initialises the SURFACE library.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_SURFACE_Term(), \ref GFX_SURFACE_USER_GUIDE_INIT "Code examples".
 */
extern SYSTEM_STATUS GFX_SURFACE_Init (void);


/**
 * @brief Terminates the SURFACE library.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_SURFACE_Init(), \ref GFX_SURFACE_USER_GUIDE_INIT "Code examples".
 */
extern SYSTEM_STATUS GFX_SURFACE_Term (void);


/**
 * @brief Create a GFX Surface from a surface device name.
 *
 * The returned \b aSurface, if valid, must be destroyed with GFX_SURFACE_Destroy().
 *
 * @param[in]     aSurfaceDeviceName A pointer to a C-string holding the name of the surface device. Must be non \e NULL.
 * @param[in]     aPixelFormat       A valid pixel format.
 * @param[in]     aWidth             The width, in pixels, of the surface. Must be non \e 0.
 * @param[in]     aHeight            The height, in pixels, of the surface. Must be non \e 0.
 * @param[in]     aClut              A valid clut. Must be non \e NULL if \a aPixelFormat is a clut format.
 * @param[in]     aNbColor           The number of colors entries of the clut \a aClut. Must be strictly greater than \e 0 if \a aPixelFormat is a clut format.
 * @param[in]     aClutFormat        The type of the clut \a aClut.
 * @param[in,out] aSurface           A pointer to a ::GFX_SURFACE_Surface. Must be non \e NULL. Used to return the new GFX Surface.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @warning
 *   Depending on the pixel format \a aPixelFormat, alignment constraints may apply and
 *   limit the set of valid values of \a aWidth and \a aHeight.
 *
 * @sa GFX_SURFACE_Destroy(), GFX_SURFACE_CreateFromId(), GFX_SURFACE_CreateFromMemory()
 *
 * @deprecated
 *  This function should not be called anymore. Use GFX_SURFACE_CreateFromId() instead.
 */
extern SYSTEM_STATUS GFX_SURFACE_Create (const char *aSurfaceDeviceName, GFX_PixelFormat aPixelFormat, uint16_t aWidth, uint16_t aHeight, const uint8_t *aClut, uint32_t aNbColor, GFX_ClutFormat aClutFormat, GFX_SURFACE_Surface *aSurface);


/**
 * @brief Create a GFX Surface from a surface Id.
 *
 * The returned \b aSurface, if valid, must be destroyed with GFX_SURFACE_Destroy().
 *
 * @param[in]     aSurfaceId         An id of surface.
 * @param[in]     aPixelFormat       A valid pixel format.
 * @param[in]     aWidth             The width, in pixels, of the surface. Must be non \e 0.
 * @param[in]     aHeight            The height, in pixels, of the surface. Must be non \e 0.
 * @param[in,out] aSurface           A pointer to a ::GFX_SURFACE_Surface. Must be non \e NULL. Used to return the new GFX Surface.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @warning
 *   Depending on the pixel format \a aPixelFormat, alignment constraints may apply and
 *   limit the set of valid values of \a aWidth and \a aHeight.
 *
 * @sa GFX_SURFACE_Destroy(), GFX_SURFACE_Create(), GFX_SURFACE_CreateFromMemory(),
 *     \ref GFX_SURFACE_USER_GUIDE_CREATION "Code examples"
 *
 */
extern SYSTEM_STATUS GFX_SURFACE_CreateFromId (uint8_t aSurfaceId, GFX_PixelFormat aPixelFormat, uint16_t aWidth, uint16_t aHeight, GFX_SURFACE_Surface *aSurface);

/**
 * @brief Create a EGL Surface that can be used as an texture image by OPenGLES.
 *
 * The returned \b aSurface, if valid, must be destroyed with GFX_SURFACE_Destroy().
 *
 * @param[in]     aSurfaceId         An id of surface.
 * @param[in]     aAttrs             Array of attributes.
                        This aAttrs should contain this mask followed by values.\n
                        GFX_SURFACE_ATTR_WIDTH\n
                        GFX_SURFACE_ATTR_HEIGHT\n
                        GFX_SURFACE_ATTR_PIXEL_FORMAT\n
                        GFX_SURFACE_ATTR_EGL_IMAGE_SRC\n
                        GFX_SURFACE_ATTR_TYPE\n
 * @param[in,out] aEGLSurface         A pointer to a ::EGLSurface. Must be non \e NULL. Used to return the new surface that can be used directly by OpenGLES.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @warning
 *   Usually the needed parameters in aAttrs array are the pixel format \a aPixelFormat, alignment constraints may apply and
 *   limit the set of valid values of \a aWidth and \a aHeight.
 *
 * @sa GFX_SURFACE_Destroy(), GFX_SURFACE_Create(), GFX_SURFACE_CreateFromMemory(),
 *
 */
extern SYSTEM_STATUS GFX_SURFACE_CreateSurface (uint32_t *aAttrs, GFX_SURFACE_Surface *aSurface);


/**
 * @brief Create a GFX Surface from contiguous memory.
 *
 * The returned \b aSurface, if valid, must be destroyed with GFX_SURFACE_Destroy().
 *
 * @param[in]     aPixelFormat       A valid pixel format.
 * @param[in]     aWidth             The width, in pixels, of the surface. Must be non \e 0.
 * @param[in]     aHeight            The height, in pixels, of the surface. Must be non \e 0.
 * @param[in,out] aSurface           A pointer to a ::GFX_SURFACE_Surface. Must be non \e NULL. Used to return the new GFX Surface.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @warning
 *   Depending on the pixel format \a aPixelFormat, alignment constraints may apply and
 *   limit the set of valid values of \a aWidth and \a aHeight.
 *
 * @sa GFX_SURFACE_Destroy(), GFX_SURFACE_CreateFromId(), GFX_SURFACE_Create(),
 *     \ref GFX_SURFACE_USER_GUIDE_CREATION "Code examples"
 */
extern SYSTEM_STATUS GFX_SURFACE_CreateFromMemory (GFX_PixelFormat aPixelFormat, uint16_t aWidth, uint16_t aHeight, GFX_SURFACE_Surface *aSurface);

/**
 * @brief Create a video Surface from a given surface Id.
 *@note This input surface id should be the video surface id.
 * The returned \b aSurface, if valid, must be destroyed with GFX_SURFACE_Destroy().
 *
 * @param[in]     cdiSurfaceId                 the cdi video surface.
 * @param[in]     aPixelFormat                 A valid pixel format.
 * @param[in,out] aSurface           A pointer to a ::GFX_SURFACE_Surface. Must be non \e NULL. Used to return the new GFX Surface.
 *
 * @return ::SYSTEM_STATUS.
 *
 * @sa GFX_SURFACE_Destroy()
 */
extern SYSTEM_STATUS GFX_SURFACE_CreateVideo(uint8_t cdiSurfaceId, GFX_PixelFormat aPixelFormat, GFX_SURFACE_Surface *aSurface);

/**
 * @brief Set the size of the contiguous memory size.
 *
 * @param[in] aSize        The size in bytes. Must be non \e 0.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @warning
 *  This function must be called before any object is created from the contiguous
 *  memory or it will fail.
 *
 * @warning
 *  The actual size of the contiguous memory will be the smallest size that is larger
 *  than or equal to \a aSize and that fits hardware alignment and size constraints.
 *
 * @sa GFX_SURFACE_CreateFromMemory(),
 *     \ref GFX_SURFACE_USER_GUIDE_MEMORY "Code examples"
 *
 */
extern SYSTEM_STATUS GFX_SURFACE_SetContiguousMemorySize (uint32_t aSize);


/**
 * @brief Set the clut of a GFX Surface.
 *
 * @param[in] aSurface     A valid clut GFX surface. Must be non \e NULL
 * @param[in] aClut        A valid clut. Must be non \e NULL.
 * @param[in] aNbColor     The number of colors entries of the clut \a aClut. Must be strictly greater than \e 0.
 * @param[in] aClutFormat  The type of the clut \a aClut.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_SURFACE_SetGFX_Clut()
 *
 * @deprecated
 *  This function should not be called anymore. Use GFX_SURFACE_SetGFX_Clut() instead.
 *
 */
extern SYSTEM_STATUS GFX_SURFACE_SetClut (GFX_SURFACE_Surface aSurface, const uint8_t *aClut, uint32_t aNbColor, GFX_ClutFormat aClutFormat);


/**
 * @brief Set the GFX_Clut of a GFX Surface.
 *
 * @param[in] aSurface     A valid clut GFX surface. Must be non \e NULL
 * @param[in] aClutHandle  A valid ::GFX_CLUT_ClutHandle. Must be non \e ::GFX_CLUT_HANDLE_INVALID.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa \ref GFX_SURFACE_USER_GUIDE_CREATION_2 "Code examples"
 *
 */
extern SYSTEM_STATUS GFX_SURFACE_SetGFX_Clut (GFX_SURFACE_Surface aSurface, GFX_CLUT_ClutHandle aClutHandle);



/**
 * @brief Set the dimension of a GFX Surface. Applicable only in the case of VIDEO Surface
 *
 * @param[in]  aSurface A valid GFX surface. Must be non \e NULL.
 * @param[in] aWidth   The width of the surface.
 * @param[in] aHeight  The height of the surface.
 *
 * @retval value    A ::SYSTEM_STATUS.
  *
 */
extern SYSTEM_STATUS GFX_SURFACE_SetDimension (GFX_SURFACE_Surface aSurface, uint16_t aWidth, uint16_t aHeight);


/**
 * @brief Get the dimension of a GFX Surface.
 *
 * @param[in]  aSurface A valid GFX surface. Must be non \e NULL.
 * @param[out] aWidth   The width of the surface.
 * @param[out] aHeight  The height of the surface.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa \ref GFX_SURFACE_USER_GUIDE_GET_INFO_1 "Code examples"
 *
 */
extern SYSTEM_STATUS GFX_SURFACE_GetDimension (GFX_SURFACE_Surface aSurface, uint16_t* aWidth, uint16_t* aHeight);


/**
 * @brief Get the pixel format of a GFX Surface.
 *
 * @param[in]  aSurface     A valid GFX surface. Must be non \e NULL.
 * @param[out] aPixelFormat The pixel format of the surface.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa \ref GFX_SURFACE_USER_GUIDE_GET_INFO_1 "Code examples"
 *
 */
extern SYSTEM_STATUS GFX_SURFACE_GetPixelFormat (GFX_SURFACE_Surface aSurface, GFX_PixelFormat* aPixelFormat);


/**
 * @brief Get the clut of a GFX Surface.
 *
 * If the surface has a clut, return the clut (not a copy), \e NULL otherwise.
 *
 * @param[in]  aSurface     A valid GFX surface. Must be non \e NULL.
 * @param[out] aClut        the clut of the surface.
 * @param[out] aNbColor     The number of colors entries of the clut \a aClut. Must be strictly greater than \e 0.
 * @param[out] aClutFormat  The type of the clut \a aClut.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa GFX_SURFACE_GetGFX_Clut()
 *
 * @deprecated
 *  This function should not be called anymore. Use GFX_SURFACE_GetGFX_Clut() instead.
 *
 */
extern SYSTEM_STATUS GFX_SURFACE_GetClut (GFX_SURFACE_Surface aSurface, uint8_t **aClut, uint32_t* aNbColor, GFX_ClutFormat* aClutFormat);


/**
 * @brief Get the GFX_Clut of a GFX Surface.
 *
 * If the surface has a clut, return the GFX_Clut, \e ::GFX_CLUT_HANDLE_INVALID otherwise.
 *
 * @param[in]  aSurface     A valid GFX surface. Must be non \e NULL.
 * @param[out] aClutHandle  the ::GFX_CLUT_ClutHandle of the surface.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa \ref GFX_SURFACE_USER_GUIDE_GET_INFO_1 "Code examples"
 *
 */
extern SYSTEM_STATUS GFX_SURFACE_GetGFX_Clut (GFX_SURFACE_Surface aSurface, GFX_CLUT_ClutHandle *aClutHandle);


/**
 * @brief Get the data of a GFX Surface.
 *
 * The returned base adress might be \e NULL if the surface can not be mapped on
 * an accessible memory block.
 *
 * @param[in]  aSurface        A valid mapped GFX surface. Must be non \e NULL.
 * @param[out] aDataAddr       The base address of the memory used by the surface. Must be non \e NULL.
 * @param[out] aNbBytesPerLine The size in bytes of one line of the memory by the surface. Must be non \e NULL.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa \ref GFX_SURFACE_USER_GUIDE_GET_INFO_2 "Code examples"
 *
 */
extern SYSTEM_STATUS GFX_SURFACE_GetData (GFX_SURFACE_Surface aSurface, void** aDataAddr, uint32_t* aNbBytesPerLine);

/**
 * @brief Get the id of a GFX Surface.
 *
 * @note
 * \a aSurface must have been created from a CDI surface. If not, an error is returned.
 *
 * @param[in]  aSurface     A valid GFX surface. Must be non \e NULL.
 * @param[out] aSurfaceId   The Id of the CDI surface which \a aSurface has been created from.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 * @sa \ref GFX_SURFACE_USER_GUIDE_GET_INFO_1 "Code examples"
 *
 */
extern SYSTEM_STATUS GFX_SURFACE_GetSurfaceId (GFX_SURFACE_Surface aSurface, uint8_t* aSurfaceId);

/**
 * @brief Set a property to a surface.
 *
 * @param[in]  aSurface     A valid GFX surface. Must be non \e NULL.
 * @param[in]  prop         surface property.
 * @param[in]  value        value to be applied.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 */
extern SYSTEM_STATUS GFX_SURFACE_SetProperty (GFX_SURFACE_Surface aSurface, uint32_t prop, uint32_t value);

/**
 * @brief Get a property from a surface.
 *
 * @param[in]  aSurface     A valid GFX surface. Must be non \e NULL.
 * @param[in]  prop         surface property.
 * @param[in]  *value       return value.
 *
 * @retval value    A ::SYSTEM_STATUS.
 *
 */
extern SYSTEM_STATUS GFX_SURFACE_GetProperty (GFX_SURFACE_Surface aSurface, uint32_t prop, uint32_t *value);

/**
 * @brief Destroy the GFX Surface \c aSurface.
 *
 * Free the resources used by \a aSurface.
 *
 * @param[in] aSurface   A valid Surface handle. Must be non \e NULL.
 *
 * @post
 *   \a aSurface should not be used after that call.
 *
 * @sa GFX_SURFACE_Create(),
 *     \ref GFX_SURFACE_USER_GUIDE_CREATION "Code examples"
 */
extern void GFX_SURFACE_Destroy (GFX_SURFACE_Surface aSurface);

/** @} */

#ifdef __cplusplus
};
#endif

#endif  /* GFX_SURFACE_H_ */
