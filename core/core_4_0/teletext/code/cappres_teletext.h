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

#ifndef CAPPRES_TELETEXT_H_
#define CAPPRES_TELETEXT_H_

#ifndef MH_CORE_4_0_TTXT
#include <stdint.h>
#include <cappres_common.h>
#include <gfx_common.h>
#else
#include "cappres_common.h"
#include "gfx_common.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifdef CAPPRES_REMOVE_TELETEXT_API
#error "CAPPRES TELETEXT API has been removed by the profile"
#else
/**
 *  @defgroup CAPPRES_TELETEXT Telextext Caption
 *  @ingroup CAPPRES
 */

/**
 *  @addtogroup CAPPRES_TELETEXT
 *  @{
 */

/**
 * @name Component Interface Identifier used for return code
 * @{
 */
#define CAPPRES_TELETEXT_IF_ID                   0     /*!< @brief Teletext Subtitle Interface.*/

/** @} */

/**
 * @name Component return codes
 * @{
 */
#define CAPPRES_TELETEXT_STATUS_OK                        SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_IF_ID, SEVERITY_NONE,   0) /*!< @brief Ok. */
#define CAPPRES_TELETEXT_STATUS_BAD_PIXEL_FORMAT          SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_IF_ID, SEVERITY_SEVERE, 1) /*!< @brief Bad pixel format. */
#define CAPPRES_TELETEXT_STATUS_BAD_MAG_NBR               SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_IF_ID, SEVERITY_SEVERE, 2) /*!< @brief Bad Magazine Nbr. */
#define CAPPRES_TELETEXT_STATUS_BAD_STREAM_HANDLE         SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_IF_ID, SEVERITY_SEVERE, 3) /*!< @brief Bad Stream Handle. */
#define CAPPRES_TELETEXT_STATUS_BAD_ARGUMENT              SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_IF_ID, SEVERITY_SEVERE, 4) /*!< @brief Bad argument. */
#define CAPPRES_TELETEXT_STATUS_NULL_POINTER              SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_IF_ID, SEVERITY_SEVERE, 5) /*!< @brief NULL pointer. */
#define CAPPRES_TELETEXT_STATUS_ERROR                     SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_IF_ID, SEVERITY_SEVERE, 6) /*!< @brief Error occurs. */
#define CAPPRES_TELETEXT_STATUS_MEMORY                    SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_IF_ID, SEVERITY_SEVERE, 7) /*!< @brief No more memory. */
#define CAPPRES_TELETEXT_STATUS_NULL_DISPLAY              SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_TELETEXT_IF_ID, SEVERITY_SEVERE, 8) /*!< @brief Null display object. */
/** @} */

/**
  * @brief Teletext Player is an opaque structure.
  */
typedef struct CAPPRES_PlayerTag*   CAPPRES_TELETEXT_Player;

/**
 * @brief Initialise the TELETEXT interface of the CAPPRES component.
 *
 *  @retval #CAPPRES_TELETEXT_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_STATUS_ERROR
 */
extern SYSTEM_STATUS CAPPRES_TELETEXT_Init( void );

/**
 * @brief Terminate the TELETEXT interface of the CAPPRES component.
 *
 *  @retval #CAPPRES_TELETEXT_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_STATUS_ERROR
 */
extern SYSTEM_STATUS CAPPRES_TELETEXT_Term( void );


/**
 * @brief Create and Run a Teletext caption player.
 *        The Teletext player will use the stream handle in order to request PES packets
 *        carrying captions that are intended for that destination.
 *        Those PES packets will be filtered by the player according
 *        to their magazine number and page number.
 *
 * @param[in] aStreamHandle       A stream handle used by the player to retrieve PES packet using CAPPROC interface.
 * @param[in] aMagazineNumber     A Teletext magazine number used by the player
 *                                 to filter PES packets.
 * @param[in] aPageNumber         A Teletext page number belonging to the Teletext magazine
 *                                 specified in previous parameter.
 *                                 Used by the player to filter PES packets.
 * @param[in] aPixelFormat        A pixel format, will be used to generate bitmaps in the appropriate format.
 * @param[in] aDisplay            A display object containing pointers to display functions to enable
 *                                 the player to alloc pages, bitmaps and display subtitle pages.
 * @param[out] aPlayer            A non \e NULL pointer to a ::CAPPRES_TELETEXT_Player.
 *                                 Used to store the player that has been created.
 *
 *  @retval #CAPPRES_TELETEXT_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_STATUS_ERROR
 */
 
extern SYSTEM_STATUS
CAPPRES_TELETEXT_PLAYER_Start(uint32_t                 aStreamHandle,
                              int32_t                  aMagazineNumber,
                              int32_t                  aPageNumber,
                              GFX_PixelFormat          aPixelFormat,
                              CAPPRES_DISPLAY_Object   *aDisplay,
                              CAPPRES_TELETEXT_Player  *aPlayer);


/**
 * @brief Stop and destroy a Teletext caption player.
 *        After this call, the player object shall not be used.
 *         
 * @param[in] aPlayer A player object
 *
 *  @retval #CAPPRES_TELETEXT_STATUS_OK
 *  @retval #CAPPRES_TELETEXT_STATUS_ERROR
 */
extern SYSTEM_STATUS
CAPPRES_TELETEXT_PLAYER_Stop( CAPPRES_TELETEXT_Player aPlayer );

 
/**
  *   @brief Returns CAPPRES player rendering frame dimension.
  *          This frame will enclose all bitmaps created by a player when building a subtitle page.
  *  @param[in]  aPlayer   A player object
  *  @param[out] aWidth   A frame width
  *  @param[out] aHeight  A frame height
  *  @retval #CAPPRES_TELETEXT_STATUS_OK
  *  @retval #CAPPRES_TELETEXT_STATUS_ERROR
  */
extern SYSTEM_STATUS CAPPRES_TELETEXT_PLAYER_GetFrameDimension(CAPPRES_TELETEXT_Player aPlayer, int32_t* aWidth, int32_t* aHeight);

/** @}
 */

#endif /*CAPPRES_REMOVE_TELETEXT_API*/

#ifdef __cplusplus
};
#endif


#endif /* CAPPRES_TELETEXT_H_ */
