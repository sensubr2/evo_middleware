/*
    Copyright (c) NDS Limited 2005-2008
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef CAPPRES_COMMON_H_
#define CAPPRES_COMMON_H_

#ifdef __cplusplus
extern "C" {
#endif

#ifndef MH_CORE_4_0_TTXT
//#if !defined (MH_CORE_4_0_TTXT) && !defined (ENABLE_TTML_SUBTITLES)
#include <stdint.h>
#include <system_common.h>
#include <sysinit_common.h>
#include <systemutil_thread.h>
#else
#include "system_common.h"
#include "sysinit_common.h"
#endif
/**
 * @mainpage CAPPRES Graphics
 *
 * CAPPRES Common Header File
 *
 */
/**
 *  @defgroup CAPPRES_COMMON Common definitions and types for Caption Presentation Component.
 *  @ingroup CAPPRES
 *  @addtogroup CAPPRES_COMMON
 *  @{
 */


 /**
 * @name Component Interface Identifier used for return code
 * @{
 */
#define CAPPRES_IF_ID                   2     /*!< @brief Cappres interface. */

/** @} */

/**
 * @name Component return codes
 * @{
 */
#define CAPPRES_STATUS_OK                          SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_IF_ID, SEVERITY_NONE,   0) /*!< @brief Ok. */
#define CAPPRES_STATUS_NULL_POINTER                SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_IF_ID, SEVERITY_SEVERE, 1) /*!< @brief NULL pointer. */
#define CAPPRES_STATUS_BAD_ARGUMENT                SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_IF_ID, SEVERITY_SEVERE, 2) /*!< @brief Bad argument. */
#define CAPPRES_STATUS_ERROR                       SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_IF_ID, SEVERITY_SEVERE, 3) /*!< @brief Error occurs. */
#define CAPPRES_STATUS_MEMORY                      SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_IF_ID, SEVERITY_SEVERE, 4) /*!< @brief No more memory. */
#define CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED     SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_IF_ID, SEVERITY_SEVERE, 5) /*!< @brief the cappres library is not initialized.*/
#define CAPPRES_STATUS_NOEVENT                     SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_IF_ID, SEVERITY_SEVERE, 6) /*!< @brief */
/** @} */


/**
 * @brief  Function used by CAPPRES to notify the client that a new page is processed.
 *         The client creates a new client page object.
 * @param[in]  aDisplayContext     Pointer set in the CAPPRES_DisplayObject by the client.
 *                                  It's used to restore the client context at PageCreateFunc call.
 * @param[in]  aNbBitmap           Nbr of page bitmaps.
 * @retval Pointer to a client page
 */
typedef void* (*PageCreateFunc)(void*   aDisplayContext,int32_t aNbBitmap);


/**
 * @brief  Function used by CAPPRES to request a client page destroy .
 * @param[in]  aDisplayContext     Pointer set in the CAPPRES_DisplayObject by the client.
 *                                  It's used to restore the client context at PageDestroyFunc call.
 * @param[in]  aPage               Pointer to a client page already created by the client at PageCreateFunc call.
 * @retval Nothing
 */
typedef void  (*PageDestroyFunc)(void*   aDisplayContext,void*  aPage);


/**
 * @brief  Function used by CAPPRES to request a bitmap creation.
 *         Bitmap shall not be freed before the pageDestroy call
 *         because the CAPPRES_Player will draw characters into it.
 * @param[in]  aDisplayContext     Pointer set in the CAPPRES_DisplayObject by the client.
 *                                  It's used to restore the client context at BitmapCreateFunc call.
 * @param[in]  aPage               Pointer to a client page already created by the client at PageCreateFunc call.
 * @param[in]  x                   The bitmap top left x-coordinate relative to 0 of the frame.
 *                                  It should be used when the client display the bitmap.
 * @param[in]  y                   The bitmap top left y-coordinate relative to 0 of the frame.
 *                                  It should be used when the client display the bitmap.
 * @param[in]  w                   The bitmap width.
 * @param[in]  h                   The bitmap height.
 * @param[out] aPtrData             A pointer used to return a buffer where to store the bitmap data.
 *                                  The client should allocate this buffer at bitmapCreate call and should free it at pageDestroy call.
 *                                  The buffer should be large enough to store a bitmap with w*h size with the appropriate pixel format
 *                                  provided at the player start.
 *
 * @param[out] aNbrBytePerLine      A pointer used to return the number of bytes in a client bitmap line.
 * @retval Nothing
 */
typedef void  (*BitmapCreateFunc)(void*   aDisplayContext,void* aPage,int32_t x,int32_t y,uint16_t w,uint16_t h,int32_t** aPtrData,int32_t* aNbBytePerLine);


/**
 * @brief  Function used by CAPPRES to notify the client that a new subtitle page is complete and ready to be presented
 
 * @param[in]  aDisplayContext     Pointer set in the CAPPRES_DisplayObject by the client.
 *                                  It's used to restore the client context at PageSwapCurrentFunc call.
 * @param[in]  aCurrentPage        Pointer to the client current subtitle page. This page has been already
 *                                  created by the client at PageCreateFunc call.
 * @param[in]  aNewPage            Pointer to the new subtitle page. This page has been already
 *                                  created by the client at PageCreateFunc call.
 * @retval Nothing
 */
typedef void  (*PageSwapCurrentFunc)(void*   aDisplayContext,void*  aCurrentPage,void*    aNewPage);

/**
 * @brief A structure used to represent CAPPRES display functions.
 *
 */
typedef struct CAPPRES_DISPLAY_ObjectTag
{
     PageCreateFunc           pageCreate;
     PageDestroyFunc          pageDestroy;
     BitmapCreateFunc         bitmapCreate;
     PageSwapCurrentFunc      pageSwapCurrent;
     void*                    displayContext;
} CAPPRES_DISPLAY_Object;

/** @cond PRIVATE_API */
/**  @brief Returns component version string.
  *  @param[out] pStaticVersionString null terminated version string.
  *  @retval #CAPPRES_STATUS_OK
  *  @retval #CAPPRES_STATUS_ERROR
  *  Retrieves the standard component’s version string, whose length cannot 
  *  exceed COMPONENT_MAX_VERSION_STRING_LENGTH.
  */
extern SYSTEM_STATUS CAPPRES_GetVersionString(char* pStaticVersionString);

/**  @brief Component Run Level Change call back.
  *  @param[in] newstate The run level state that the client should change to.
  *  @param[in] handle An identifier unique to the component being addressed.
  *  @retval #CAPPRES_STATUS_OK
  *  @retval #CAPPRES_STATUS_ERROR
  *  Request the component to enter the specified run level.
  */
extern SYSTEM_STATUS CAPPRES_RunLevelRequest(SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle);

/** @endcond */

/** @} 
 */


#ifdef __cplusplus
};
#endif


#endif /* CAPPRES_COMMON_H_ */
