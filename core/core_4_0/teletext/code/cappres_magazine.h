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

#ifndef CAPPRES_TELETEXT_MAGAZINE_H_
#define CAPPRES_TELETEXT_MAGAZINE_H_

#ifndef MH_CORE_4_0_TTXT
#include <stdint.h>
#include <stdbool.h>
#include <cappres_common.h>
#include <gfx_common.h>
#include "clocksync.h"
#else
#include "cappres_common.h"
#include "gfx_common.h"
#endif


#ifdef __cplusplus
extern "C" {
#endif

#ifdef CAPPRES_REMOVE_MAGAZINE_API
#error "CAPPRES MAGAZINE API has been removed by the profile"
#else
/**
 *  @defgroup CAPPRES_TELETEXT_MAGAZINE  Teletext Magazine
 *  @ingroup CAPPRES
 */

/**
 *  @addtogroup CAPPRES_TELETEXT_MAGAZINE
 *  @{
 */

/**
 * @name Component Interface Identifier used for return code
 * @{
 */
#define CAPPRES_TELETEXT_MAGAZINE_IF_ID        3     /*!< @brief Teletext Magazine Interface.*/

/** @} */

/**
 * @name Component return codes
 * @{
 */
#define CAPPRES_TELETEXT_MAGAZINE_STATUS_OK                        SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_MAGAZINE_IF_ID, SEVERITY_NONE,   0) /*!< @brief Ok. */
#define CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_PIXEL_FORMAT          SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_MAGAZINE_IF_ID, SEVERITY_SEVERE, 1) /*!< @brief Bad pixel format. */
#define CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_MAG_NBR               SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_MAGAZINE_IF_ID, SEVERITY_SEVERE, 2) /*!< @brief Bad Magazine Nbr. */
#define CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_PAGE_NBR              SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_MAGAZINE_IF_ID, SEVERITY_SEVERE, 3) /*!< @brief Bad Page Nbr. */
#define CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_ARGUMENT              SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_MAGAZINE_IF_ID, SEVERITY_SEVERE, 4) /*!< @brief Bad argument. */
#define CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER              SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_MAGAZINE_IF_ID, SEVERITY_SEVERE, 5) /*!< @brief NULL pointer. */
#define CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR                     SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_MAGAZINE_IF_ID, SEVERITY_SEVERE, 6) /*!< @brief Error occurs. */
#define CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY                    SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_MAGAZINE_IF_ID, SEVERITY_SEVERE, 7) /*!< @brief No more memory. */
#define CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_DISPLAY              SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_MAGAZINE_IF_ID, SEVERITY_SEVERE, 8) /*!< @brief Null display object. */
#define CAPPRES_TELETEXT_MAGAZINE_STATUS_NOEVENT                   SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_MAGAZINE_IF_ID, SEVERITY_SEVERE, 9) /*!< @brief No event in event buffer. */
/** @} */
/*CQ 788217 - Half page teletext is displayed when invoked from STB side*/
/*This is returned when the required node is not found in the teltext main cache*/
#define CAPPRES_TELETEXT_MAGAZINE_STATUS_NODE_NOT_FOUND            SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_MAGAZINE_IF_ID, SEVERITY_SEVERE, 10) /*!< @brief Node not found in the main teletext cache. */
/**
  * @brief Teltext Magazine Player is an opaque structure.
  */
typedef struct CAPPRES_MAGAZINE_Player_Tag_*   CAPPRES_MAGAZINE_Player;



/**
 * @brief  Function used by CAPPRES Magazine to request a bitmap creation.
 *         Bitmap shall not be freed before the BitmapDestroy call
 *         because the CAPPRES_Player will draw characters into it.
 * @param[in]  aDisplayContext     Pointer set in the CAPPRES_MAGAZINE_DISPLAY_Object by the client.
 *                                  It's used to restore the client context at BitmapAlloc call.
 * @param[in]  w                   The bitmap width.
 * @param[in]  h                   The bitmap height.
 * @param[out] aPtrData             A pointer used to return a buffer where to store the bitmap data.
 *                                  The client should allocate this buffer at BitmapAlloc call and should free it at BitmapDestroy call.
 *                                  The buffer should be large enough to store a bitmap with w*h size with the appropriate pixel format
 *                                  provided at the player start.
 *
 * @param[out] aNbrBytePerLine      A pointer used to return the number of bytes in a client bitmap line.
 *
 * @retval Pointer to the created bitmap
 */
typedef void* (*BitmapAlloc)(void*   aDisplayContext,uint16_t w,uint16_t h,int32_t** aPtrData,int32_t* aNbBytePerLine);


/**
 * @brief  Function used by CAPPRES Magazine to request a bitmap destroy.
 *
 * @param[in]  aDisplayContext.     Pointer set in the CAPPRES_MAGAZINE_DISPLAY_Object by the client.
 *                                  It's used to restore the client context at BitmapDestroy call.
 * @param[in]  aBitmap.             A bitmap to destroy.
 *
 * @retval Nothing.
 */
typedef void  (*BitmapDestroy)(void*   aDisplayContext,void*  aBitmap);


/**
 * @brief  Function used by CAPPRES Magazine to request a bitmap draw.
 *
 * @param[in]  aDisplayContext.     Pointer set in the CAPPRES_MAGAZINE_DISPLAY_Object by the client.
 *                                  It's used to restore the client context at BitmapDraw call.
 * @param[in]  x_src               The source x position.
 * @param[in]  y_src               The source y position.
 * @param[in]  x_dest              The destination x position.
 * @param[in]  y_dest              The destination y position.
 * @param[in]  w_src               The source width.
 * @param[in]  h_src               The source height.
 * @param[in]  aBitmap             A bitmap returned by BitmapAlloc function.
 *
 * @retval Nothing
 */
typedef void  (*BitmapDraw)(void*   aDisplayContext,void*  aBitmap,int32_t x_src,int32_t y_src,uint16_t w_src,uint16_t h_src,int32_t x_dest,int32_t y_dest);

/**
 * @brief  Function used by CAPPRES Magazine to signal that CAPPRES has ended the draw of this bitmap (to signal end of page draw).
 *         If not useful, force it to NULL in the CAPPRES_MAGAZINE_DISPLAY_Object used
 *
 * @param[in]  aDisplayContext.     Pointer set in the CAPPRES_MAGAZINE_DISPLAY_Object by the client.
 *                                  It's used to restore the client context at BitmapBlend call.
 * @param[in]  aBitmap.             A bitmap that drawn is end.
 *
 * @retval Nothing.
 */
typedef void  (*BitmapDrawEnd)(void*   aDisplayContext,void*  aBitmap);

/**
 * @brief  Function used by CAPPRES Magazine to request a fill of a screen part with a pixel color.
 *
 * @param[in]  aDisplayContext     Pointer set in the CAPPRES_MAGAZINE_DISPLAY_Object by the client.
 *                                  It's used to restore the client context at Fill function call.
 * @param[in]  pixel               A pixel color.
 * @param[in]  x                   The top left x-coordinate, relative to 0, of the area to fill.
 * @param[in]  y                   The top left y-coordinate, relative to 0, of the area to fill.
 * @param[in]  w                   A width of an area to fill.
 * @param[in]  h                   A height of an area to fill.
 *
 * @retval Nothing.
 */
typedef void  (*Fill)(void*   aDisplayContext,uint32_t pixel,int32_t x,int32_t y,uint16_t w,uint16_t h);


/**
 * @brief A structure used to represent CAPPRES Magazine display functions.
 *
 */
typedef struct CAPPRES_MAGAZINE_DISPLAY_ObjectTag
{
     BitmapAlloc                bitmapAlloc;
     BitmapDestroy              bitmapDestroy;
     BitmapDraw                 bitmapDraw;
     BitmapDrawEnd              bitmapDrawEnd;
     Fill                       fill;
     void*                      displayContext;
} CAPPRES_MAGAZINE_DISPLAY_Object;


/**
 * @brief Teletext Magazine Page Navigation.
 *
 */
typedef enum
{
  CAPPRES_MAGAZINE_NavigationUNDEF= 0,         /*!< @brief UNITIALIZED values */
  CAPPRES_MAGAZINE_NavigationNextPage,         /*!< @brief Select Next Page*/
  CAPPRES_MAGAZINE_NavigationPreviousPage,     /*!< @brief Select Previous Page*/
  CAPPRES_MAGAZINE_NavigationNextSubPage,      /*!< @brief Select Next Sub Page*/
  CAPPRES_MAGAZINE_NavigationPreviousSubPage,  /*!< @brief Select Previous Sub Page*/
  CAPPRES_MAGAZINE_NavigationRed,              /*!< @brief Select Red link Page*/
  CAPPRES_MAGAZINE_NavigationGreen,            /*!< @brief Select Green link Page*/
  CAPPRES_MAGAZINE_NavigationYellow,           /*!< @brief Select Yellow link Page*/
  CAPPRES_MAGAZINE_NavigationBlue,             /*!< @brief Select Blue link Page*/
  CAPPRES_MAGAZINE_Navigation_LastValue        /*!< @brief Last Value */
} CAPPRES_MAGAZINE_Navigation;


/**
 * @brief Initialises the Teletext Magazine engine
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_Init(void);

/**
 * @brief Terminates the Teletext Magazine engine
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_Term(void);


/**
 * @brief Create and Run a Teletext Magazine player.
 *        The Teletext player will use the destination locator in order to request PES packets
 *        carrying captions that are intended for that destination.
 *
 * @param[in] aStreamHandle       A Stream handle used by the player to retrieve PES packet.
 * @param[in] aPixelFormat        A pixel format, will be used to generate bitmaps in the appropriate format.
 * @param[in] aDisplay            A display object containing pointers to display functions to enable
 *                                 the player to alloc pages, bitmaps and display teletext pages.
 * @param[out] aPlayer            A non \e NULL pointer to a ::CAPPRES_MAGAZINE_Player.
 *                                 Used to store the player that has been created.
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_StartWithStreamHandle( uint32_t                          aStreamHandle,
                                               GFX_PixelFormat                   aPixelFormat,
                                               CAPPRES_MAGAZINE_DISPLAY_Object   *aDisplay,
                                               CAPPRES_MAGAZINE_Player           *aPlayer);

/**
 * @brief Create and Run a Teletext Magazine player.
 *        The Teletext player will use the destination locator in order to request PES packets
 *        carrying captions that are intended for that destination.
 *
 * @param[in] aStreamHandle       A Stream handle used by the player to retrieve PES packet.
 * @param[in] aPixelFormat        A pixel format, will be used to generate bitmaps in the appropriate format.
 * @param[in] aDisplay            A display object containing pointers to display functions to enable
 *                                 the player to alloc pages, bitmaps and display teletext pages.
 * @param[in] aMagNumber          A magazine number valid value in range [0,7].
 * @param[in] aPageNumber         A page number valid value in range [0,99].
 * @param[out] aPlayer            A non \e NULL pointer to a ::CAPPRES_MAGAZINE_Player.
 *                                 Used to store the player that has been created.
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_StartWithStreamHandleInitialPage( uint32_t                          aStreamHandle,
                                                          GFX_PixelFormat                   aPixelFormat,
                                                          CAPPRES_MAGAZINE_DISPLAY_Object   *aDisplay,
                                                          int32_t                            aPageNumber,
                                                          int32_t                            aMagNumber,
                                                          CAPPRES_MAGAZINE_Player           *aPlayer);

/**
 * @brief Create and Run a Teletext Magazine player in subtitle mode.
 *        The Teletext player will use the destination locator in order to request PES packets
 *        carrying captions that are intended for that destination.
 *
 * @param[in] aStreamHandle       A Stream handle used by the player to retrieve PES packet.
 * @param[in] aPixelFormat        A pixel format, will be used to generate bitmaps in the appropriate format.
 * @param[in] aDisplay            A display object containing pointers to display functions to enable
 *                                 the player to alloc pages, bitmaps and display teletext pages.
 * @param[in] aMagNumber          A magazine number valid value in range [0,7].
 * @param[in] aPageNumber         A page number valid value in range [0,99].
 * @param[out] aPlayer            A non \e NULL pointer to a ::CAPPRES_MAGAZINE_Player.
 *                                 Used to store the player that has been created.
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_StartInSubtitleModeWithStreamHandle( uint32_t                           aStreamHandle,
                                                             GFX_PixelFormat                    aPixelFormat,
                                                             CAPPRES_MAGAZINE_DISPLAY_Object    *aDisplay,
                                                             int32_t                            aPageNumber,
                                                             int32_t                            aMagNumber,
                                                             CAPPRES_MAGAZINE_Player            *aPlayer);


/**
 * @brief Create and Run a Teletext Magazine player in manual injection mode. The PES injection shall be done
 *        with CAPPRES_MAGAZINE_PLAYER_SendPES() or CAPPRES_MAGAZINE_PLAYER_SendTP().
 *
 * @param[in] aPixelFormat        A pixel format, will be used to generate bitmaps in the appropriate format.
 * @param[in] aDisplay            A display object containing pointers to display functions to enable
 *                                 the player to alloc pages, bitmaps and display teletext pages.
 * @param[out] aPlayer            A non \e NULL pointer to a ::CAPPRES_MAGAZINE_Player.
 *                                 Used to store the player that has been created.
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_Start(GFX_PixelFormat                   aPixelFormat,
                              CAPPRES_MAGAZINE_DISPLAY_Object   *aDisplay,
                              CAPPRES_MAGAZINE_Player           *aPlayer);
                              

/**
 * @brief Create and Run a Teletext Magazine player in subtitle mode and manual injection mode. The PES injection shall be done
 *        with CAPPRES_MAGAZINE_PLAYER_SendPES() or CAPPRES_MAGAZINE_PLAYER_SendTP().
 *
 * @param[in] aPixelFormat        A pixel format, will be used to generate bitmaps in the appropriate format.
 * @param[in] aDisplay            A display object containing pointers to display functions to enable
 *                                 the player to alloc pages, bitmaps and display teletext pages.
 * @param[in] aMagNumber          A magazine number valid value in range [0,7].
 * @param[in] aPageNumber         A page number valid value in range [0,99].
 * @param[out] aPlayer            A non \e NULL pointer to a ::CAPPRES_MAGAZINE_Player.
 *                                 Used to store the player that has been created.
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_StartInSubtitleMode(GFX_PixelFormat                   aPixelFormat,
                                            CAPPRES_MAGAZINE_DISPLAY_Object   *aDisplay,
                                            int32_t                           aPageNumber,
                                            int32_t                           aMagNumber,
                                            CAPPRES_MAGAZINE_Player           *aPlayer);

/**
 * @brief Stop and destroy a Teletext Magazine player.
 *        After this call, the player object shall not be used.
 *
 * @param[in] aPlayer A player object.
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_Stop(CAPPRES_MAGAZINE_Player  aPlayer);


/**
 * @brief Flush the magazine player cache.
 *
 * @param[in] aPlayer A player object.
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_FlushCache(CAPPRES_MAGAZINE_Player  aPlayer);


/**
 * @brief Inject PES data into the magazine player started in manual injection mode.
 *
 * @param[in] aPlayer    A player object.
 * @param[in] aPes       A pointer to the first PES data byte.
 * @param[in] aPesLimit  A pointer to the last PES data byte.
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SendPES(CAPPRES_MAGAZINE_Player  aPlayer,uint8_t*   aPes,uint8_t*   aPesLimit,ClockValue  aCurrent_STC);


/**
 * @brief Select a Teletext Magazine page.
 *
 * @param[in] aPlayer      A player object.
 * @param[in] aPage        A page number valid value in range [100,899].
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SelectPage(CAPPRES_MAGAZINE_Player  aPlayer,int32_t   aPage);


/**
 * @brief Select a Teletext Magazine page.
 *
 * @param[in] aPlayer      A player object.
 * @param[in] aMagNumber   A magazine number valid value in range [0,7].
 * @param[in] aPageNumber  A page number valid value in range [0,99].
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SelectMagazineAndPage(CAPPRES_MAGAZINE_Player  aPlayer,int32_t   aPageNumber,int32_t   aMagNumber);


/**
 * @brief Acticate/Deactivate Display.
 *
 * @param[in] aPlayer    A player object.
 * @param[in] aFlag      A boolean.When True the teletext page display is activated.
 *                        When False the display inteface is not called, but the player is still processing
 *                        teletext pages.
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_ActivateDisplay(CAPPRES_MAGAZINE_Player  aPlayer,bool   aFlag);


/**
 * @brief Select a Teletext page using a navigation.
 *
 * @param[in] aPlayer    A player object.
 * @param[in] aNav       A CAPPRES_MAGAZINE_Navigation navigation.
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_NavigatePage(CAPPRES_MAGAZINE_Player  aPlayer,CAPPRES_MAGAZINE_Navigation   aNav);

/**
 * @brief Set/Unset Rolling.
 *
 * @param[in] aPlayer    A player object.
 * @param[in] aFlag      A boolean.When True the rolling is activated.
 *                        When False the rolling is desactivated.
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SetRolling(CAPPRES_MAGAZINE_Player  aPlayer,bool   aFlag);

/**
 * @brief Get Rolling flag.
 *
 * @param[in] aPlayer    A player object.
 * @param[in] aFlag      A boolean.When True the rolling is activated.
 *                        When False the rolling is desactivated.
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_GetRolling(CAPPRES_MAGAZINE_Player  aPlayer,bool   *aFlag);

/**
 * @brief Conceal/Reveal hidden characters.
 *
 * @param[in] aPlayer    A player object.
 * @param[in] aFlag      A boolean.When True the Conceal mode is activated.
 *                        When False the Reveal mode is activated.
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SetConceal(CAPPRES_MAGAZINE_Player  aPlayer,bool   aFlag);

/**
 * @brief Get Reveal flag.
 *
 * @param[in] aPlayer    A player object.
 * @param[in] aFlag      A boolean.When True the Conceal mode is activated.
 *                        When False the Reveal mode is activated.
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_GetConceal(CAPPRES_MAGAZINE_Player  aPlayer,bool   *aFlag);


/**
 * @brief Set/Unset Transparent background.
 *
 * @param[in] aPlayer    A player object.
 * @param[in] aFlag      A boolean.If True the magazine page background is transparent,
 *                        else it's opaque.
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SetTransparentBackground(CAPPRES_MAGAZINE_Player  aPlayer,bool   aFlag);

/**
 * @brief Get Transparent background flag.
 *
 * @param[in] aPlayer    A player object.
 * @param[in] aFlag      A boolean.If True the magazine page background is transparent,
 *                        else it's opaque.
 *
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_GetTransparentBackground(CAPPRES_MAGAZINE_Player  aPlayer,bool   *aFlag);

/**  @brief Returns CAPPRES frame size.
  *         This frame will enclose all bitmaps created by CAPPRES player when building a page.
  * @param[in] aPlayer     A player object.
  * @param[out] w          A frame width.
  * @param[out] h          A frame height.
  *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
  *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
  */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_GetFrameDimension(CAPPRES_MAGAZINE_Player  aPlayer,int32_t* w,int32_t* h);


/**  @brief Returns the clut used by magazine engine.
  *         This clut can be used to convert magazine engine colors to client ones.
  * @param[in]  aPlayer        A player object must be non NULL.
  * @param[out] aClut          A clut.
  * @param[out] nbColors       The number of colors within the clut.
  * @param[out] aClutFormat     The type of the clut.
  *
  *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
  *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
  */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_GetClut(CAPPRES_MAGAZINE_Player  aPlayer,uint8_t**  aClut,uint32_t* nbColors,GFX_ClutFormat* aClutFormat);

/**  @brief Displays the page number .
  *   Note that takes into consideration only the three first characters which should be digits.
  * @param[in]  aPlayer        A player object must be non NULL.
  * @param[in]  aPageNum       A page number.
  *
  *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_OK
  *  @retval #CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR
  */
extern SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_DisplayPageNum(CAPPRES_MAGAZINE_Player  aPlayer,const char * aPageNum);

/** @}
 */
#ifdef MH_CORE_4_0_TTXT
extern SYSTEM_STATUS RedrawCurrentPage(CAPPRES_MAGAZINE_Player  aPlayer );
#endif


#endif /*CAPPRES_REMOVE_MAGAZINE_API */

#ifdef __cplusplus
};
#endif

Card32 CAPPRES_MagazineComputePresentationDelay(CAPPRES_TTX_Driver  aDriver, Int64 aPts);

#endif  /*CAPPRES_TELETEXT_MAGAZINE_H_*/

