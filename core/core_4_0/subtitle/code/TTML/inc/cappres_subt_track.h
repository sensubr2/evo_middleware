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

#ifndef CAPPRES_SUBT_TRACK_H_
#define CAPPRES_SUBT_TRACK_H_

#if !defined (MH_CORE_4_0_TTXT) && !defined (ENABLE_TTML_SUBTITLES)
#include <stdint.h>
#endif
#include <cappres_common.h>
#include <gfx_common.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef CAPPRES_REMOVE_SUBT_TRACK_API
#error "CAPPRES SUBTITLE_TRACK API has been removed by the profile"
#else

/**
 *  @defgroup SUBTITLE_TRACK  Caption
 *  @ingroup CAPPRES
 */

/**
 *  @addtogroup CAPPRES_SUBT_TRACK
 *  @{
 */

#define CAPPRES_SUBT_TRACK_IF_ID                   4     /*!< @brief Subtitle Track Interface.*/

/** @} */

/**
 * @name Component return codes
 * @{
 */
#define CAPPRES_SUBT_TRACK_STATUS_OK                        SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_SUBT_TRACK_IF_ID, SEVERITY_NONE,   0) /*!< @brief Ok. */
#define CAPPRES_SUBT_TRACK_STATUS_BAD_PIXEL_FORMAT          SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_SUBT_TRACK_IF_ID, SEVERITY_SEVERE, 1) /*!< @brief Bad pixel format. */
#define CAPPRES_SUBT_TRACK_STATUS_BAD_STREAM_TYPE           SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_SUBT_TRACK_IF_ID, SEVERITY_SEVERE, 2) /*!< @brief Bad Stream Handle. */
#define CAPPRES_SUBT_TRACK_STATUS_BAD_STREAM_HANDLE         SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_SUBT_TRACK_IF_ID, SEVERITY_SEVERE, 3) /*!< @brief Bad Stream Handle. */
#define CAPPRES_SUBT_TRACK_STATUS_BAD_ARGUMENT              SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_SUBT_TRACK_IF_ID, SEVERITY_SEVERE, 4) /*!< @brief Bad argument. */
#define CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER              SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_SUBT_TRACK_IF_ID, SEVERITY_SEVERE, 5) /*!< @brief NULL pointer. */
#define CAPPRES_SUBT_TRACK_STATUS_ERROR                     SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_SUBT_TRACK_IF_ID, SEVERITY_SEVERE, 6) /*!< @brief Error occurs. */
#define CAPPRES_SUBT_TRACK_STATUS_NO_MEMORY                 SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_SUBT_TRACK_IF_ID, SEVERITY_SEVERE, 7) /*!< @brief No more memory. */
#define CAPPRES_SUBT_TRACK_STATUS_NULL_DISPLAY              SYSTEM_MAKE_COMPONENT_STATUS(CAPPRES_COMP_ID, CAPPRES_SUBT_TRACK_IF_ID, SEVERITY_SEVERE, 8) /*!< @brief Null display object. */
/** @} */

/** @brief List of values describing the StreamType of the Subtitle Content.
 */
typedef enum
{
  CAPPRES_SUBT_TRACK_STREAM_TYPE_NONE   = 0,
  CAPPRES_SUBT_TRACK_STREAM_TYPE_SRT    = 1,      /*  SRT */
  CAPPRES_SUBT_TRACK_STREAM_TYPE_TTML   = 2,      /*  TTML */
  CAPPRES_SUBT_TRACK_STREAM_TYPE_WEBVTT = 3       /*  TTML */

} CAPPRES_SUBT_TRACK_STREAM_TYPE;   



/**
  * @brief Subtitle Track Player is an opaque structure.
  */
typedef struct CAPPRES_SUBT_TRACK_PlayerTag*   CAPPRES_SUBT_TRACK_Player;

/**
 * @brief Player Start Parameter bag  containing details to start the player. This parameter bag needs to be created and initialized by the client.
 *  Following functions will be used to Initialize and set the value of the parameters in this parameter bag.
 *
 * SYSTEM_STATUS CAPPRES_SUBT_TRACK_PlayerStart_InitParamBag(); *To initialize parameters with default values.*
 * SYSTEM_STATUS CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagStreamHandle(); *To set the value of the stream handle*
 * SYSTEM_STATUS CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagStreamType(); *To set the value of the stream type*
 * SYSTEM_STATUS CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagLanguage(); *To set the value of the Language*
 * SYSTEM_STATUS CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagPixelFormat(); *To set the value of the pixel format*
 * SYSTEM_STATUS CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagDisplayObj(); * To set the value of the display object *
 * @{
 */
typedef struct CAPPRES_SUBT_TRACK_PlayerStartParamTag
{
    uint32_t    ui32StreamHandle;  /*used by the player to retrieve PES packet using CAPPROC interface.*/
    CAPPRES_SUBT_TRACK_STREAM_TYPE enStreamTypeParam;      /*informing the encoding format of the input subtitle stream to be displayed.*/  
    uint32_t    ui32Language;          /*informing the language of the input subtitle stream to be displayed.*/
    GFX_PixelFormat     ePixelFormat; /*used to generate bitmaps in the appropriate format.*/
    CAPPRES_DISPLAY_Object    *pstDisplay; /*pointers to display functions - to alloc pages, bitmaps and display subtitle pages*/
} CAPPRES_SUBT_TRACK_PlayerStartParamBag;

/**
 * @brief Initialise the parameters of the CAPPRES_SUBT_TRACK_PlayerStartParamBag with the default values
 *
 *@param[out]      PlayerStartParamBag containing parameters need to start to start the player.
 * 
 * @retval #CAPPRES_SUBT_TRACK_STATUS_OK
 * @retval #CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER
 */
extern SYSTEM_STATUS 
CAPPRES_SUBT_TRACK_PlayerStart_InitParamBag(CAPPRES_SUBT_TRACK_PlayerStartParamBag* pstPlayerStartParamBagParam);

/**
 * @brief			Update the value of the Stream Handle parameter of the PlayerStartParamBag. 
 *
 *@param[in]     	PlayerStartParamBag pointer have the address of the parameter bag that needs to be modified
 *
 *@param[in]      	Stream handle value. The appropiate parameter in PlayerStartParamBag needs to be 
 *				modified with this value. 
 *
 * @retval #CAPPRES_SUBT_TRACK_STATUS_OK
 * @retval #CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER
 */
extern SYSTEM_STATUS 
CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagStreamHandle(CAPPRES_SUBT_TRACK_PlayerStartParamBag* pstPlayerStartParamBagParam, 
				uint32_t ui32StreamHandleParam);

/**
 * @brief			Update the value of the StreamType parameter of the PlayerStartParamBag. 
 *
 *@param[in]      	PlayerStartParamBag pointer have the address of the parameter bag that needs to be modified
 *
 *@param[in]      	Stream Type value. The appropiate parameter in PlayerStartParamBag needs to be 
 *				modified with this value. 
 *
 * @retval #CAPPRES_SUBT_TRACK_STATUS_OK
 * @retval #CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER
 */
extern SYSTEM_STATUS 
CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagStreamType(CAPPRES_SUBT_TRACK_PlayerStartParamBag* pstPlayerStartParamBagParam, 
				CAPPRES_SUBT_TRACK_STREAM_TYPE enStreamTypeParam);


/**
 * @brief			Update the value of the Language parameter of the PlayerStartParamBag. 
 *
 *@param[in]      	PlayerStartParamBag pointer have the address of the parameter bag that needs to be modified
 *
 *@param[in]      	Language value. The appropiate parameter in PlayerStartParamBag needs to be 
 *				modified with this value. 
 *
 * @retval #CAPPRES_SUBT_TRACK_STATUS_OK
 * @retval #CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER
 */
extern SYSTEM_STATUS 
CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagLanguage(CAPPRES_SUBT_TRACK_PlayerStartParamBag* pstPlayerStartParamBagParam, 
				uint32_t ui32LanguageParam);

/**
 * @brief 			Update the Pixel format value of the PlayerStartParamBag. 
 *
 *@param[in]     	PlayerStartParamBag pointer have the address of the parameter bag that needs to be modified
 *
 *@param[in]      	Pixel format value. The appropiate parameter in PlayerStartParamBag needs to be 
 *				modified with this value. 
 *
 * @retval #CAPPRES_SUBT_TRACK_STATUS_OK
 * @retval #CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER
 */
extern SYSTEM_STATUS 
CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagPixelFormat(CAPPRES_SUBT_TRACK_PlayerStartParamBag* pstPlayerStartParamBagParam, 
				GFX_PixelFormat ePixelFormatParam);


/**
 * @brief 			Update the display object in the PlayerStartParamBag. This needs to be done before using the parameterbag
 *
 *@param[in]      	PlayerStartParamBag pointer have the address of the parameter bag that needs to be modified
 *
 *@param[in]      	Pixel format value. The appropiate parameter in PlayerStartParamBag needs to be 
 *				modified with this value. 
 *
 * @retval #CAPPRES_SUBT_TRACK_STATUS_OK
 * @retval #CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER
 */
extern SYSTEM_STATUS 
CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagDisplayObj(CAPPRES_SUBT_TRACK_PlayerStartParamBag* pstPlayerStartParamBagParam, 
				CAPPRES_DISPLAY_Object    *pstDisplayParam);


/**
 * @brief Initialise the SUBTITLE_TRACK interface of the CAPPRES component.
 *
 *  @retval #CAPPRES_SUBT_TRACK_STATUS_OK
 *  @retval #CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER
 */
extern SYSTEM_STATUS CAPPRES_SUBT_TRACK_Init( void );

/**
 * @brief Terminate the SUBTITLE_TRACK interface of the CAPPRES component.
 *
 *  @retval #CAPPRES_SUBT_TRACK_STATUS_OK
 *  @retval #CAPPRES_SUBT_TRACK_STATUS_ERROR
 */
SYSTEM_STATUS CAPPRES_SUBT_TRACK_Term( void );

/**
 * @brief Create and Run a SUBTITLE_TRACK player.
 *        The Subtitle Track player will use the stream handle in order to request PES packets
 *        carrying captions that are intended for that destination.
 *        
 * @param[in, out]      a Player start parameter containing details to start the player as inputs
 *                                      and outputs the player object to be referred.
 *
 *  @retval #CAPPRES_SUBT_TRACK_STATUS_OK
 *  @retval #CAPPRES_SUBT_TRACK_STATUS_ERROR
 *  @retval #CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED
 *  @retval #CAPPRES_SUBT_TRACK_STATUS_NULL_DISPLAY
 *  @retval #CAPPRES_SUBT_TRACK_STATUS_BAD_PIXEL_FORMAT
 *  @retval #CAPPRES_SUBT_TRACK_STATUS_NO_MEMORY
 */

extern SYSTEM_STATUS
CAPPRES_SUBT_TRACK_PLAYER_Start(CAPPRES_SUBT_TRACK_Player *player, CAPPRES_SUBT_TRACK_PlayerStartParamBag *pstPlayerStartParamBag);


/**
 *  @brief Stop and destroy a SUBTITLE_TRACK caption player.
 *        After this call, the player object shall not be used.
 *
 *  @param[in] aPlayer A player object
 *
 *  @retval #CAPPRES_SUBT_TRACK_STATUS_OK
 *  @retval #CAPPRES_SUBT_TRACK_STATUS_ERROR
 *  @retval #CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED
 *  @retval #CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER  
 */
extern SYSTEM_STATUS
CAPPRES_SUBT_TRACK_PLAYER_Stop( CAPPRES_SUBT_TRACK_Player aPlayer );


/**
  *  @brief Returns CAPPRES player rendering frame dimension.
  *          This frame will enclose all bitmaps created by a player when building a subtitle page.
  *  @param[in]  aPlayer   A player object
  *  @param[out] aWidth   A frame width
  *  @param[out] aHeight  A frame height
  *  @retval #CAPPRES_SUBT_TRACK_STATUS_OK
  *  @retval #CAPPRES_SUBT_TRACK_STATUS_ERROR
  */
SYSTEM_STATUS CAPPRES_SUBT_TRACK_PLAYER_GetFrameDimension(CAPPRES_SUBT_TRACK_Player aPlayer, uint32_t* aWidth, uint32_t* aHeight);

/** @}
 */

#endif /*CAPPRES_REMOVE_SUBT_TRACK_API*/

#ifdef __cplusplus
};
#endif


#endif /* CAPPRES_SUBT_TRACK_H_ */

