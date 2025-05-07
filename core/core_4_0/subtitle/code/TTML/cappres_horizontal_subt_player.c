#ifdef ENABLE_TTML_SUBTITLES
#include "fusion2core.h"
#endif 

#include "cappres_horizontal_subt_player.h"
#include "cappres_horizontal_subt_display.h"
#include "cappres_horizontal_subt_demux.h"
#include "cappres_horizontal_subt_profile_manager.h"

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS
CAPPRES_HORI_SUBT_PLAYER_Start_p(CAPPRES_SUBT_TRACK_Player *ppstPlayerParam, const CAPPRES_SUBT_TRACK_PlayerStartParamBag *pstPlayerStartParamBagParam)
{
  CAPPRES_SUBT_TRACK_Player     player;
  SYSTEM_STATUS               status = CAPPRES_SUBT_TRACK_STATUS_OK;
  
  CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_PLAYER_Start_p");

  player = (CAPPRES_SUBT_TRACK_Player)cappres_Malloc(sizeof(struct CAPPRES_SUBT_TRACK_PlayerTag));
  if(player == NULL)
  {
      CAPPRES_PRINT_E(("Can't allocate a player"));
      status = CAPPRES_SUBT_TRACK_STATUS_NO_MEMORY;
  }
  else
  {
      memset(player, 0, sizeof(struct CAPPRES_SUBT_TRACK_PlayerTag));

      player->enStreamType= pstPlayerStartParamBagParam->enStreamTypeParam;
      player->pixelFormat = pstPlayerStartParamBagParam->ePixelFormat;
      player->display[0]  = *(pstPlayerStartParamBagParam->pstDisplay);


      status = CAPPRES_HORI_SUBT_InitPlayer(player, pstPlayerStartParamBagParam);

      if(!(SYSTEM_STATUS_IS_OK (status)))
      {
          memset(player, 0, sizeof(struct CAPPRES_SUBT_TRACK_PlayerTag));
          (void) cappres_Free(player);

          CAPPRES_PRINT_E(("InitPlayer: [FAILS]"));
      }
      else
      {
          *(ppstPlayerParam) = (CAPPRES_SUBT_TRACK_Player)player;
          CAPPRES_PRINT_I(("CAPPRES player initialized successfully:[%p]", player));
      }
  } 

  CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_PLAYER_Start_p");
  return status;
}

/*---------------------------------------------------------------------------*/

static SYSTEM_STATUS
CAPPRES_HORI_SUBT_PLAYER_Stop_p(CAPPRES_SUBT_TRACK_Player aPlayer)
{
    SYSTEM_STATUS               status = CAPPRES_SUBT_TRACK_STATUS_OK;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_PLAYER_Stop_p");

    (void) CAPPRES_HORI_SUBT_DemuxStop(aPlayer);
    (void) CAPPRES_HORI_SUBT_TermPlayer(aPlayer);
    (void) cappres_Free(aPlayer);

    CAPPRES_PRINT_I(("Term player:[%p] Free [SUCCESS]", aPlayer));

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_PLAYER_Stop_p");

    return status;
}

/*---------------------------------------------------------------------------*/
/*              Extern APIs, Exposed to the client                                    */
/*---------------------------------------------------------------------------*/
SYSTEM_STATUS
CAPPRES_SUBT_TRACK_PLAYER_Start(CAPPRES_SUBT_TRACK_Player *ppstPlayerParam, CAPPRES_SUBT_TRACK_PlayerStartParamBag *pstPlayerStartParamBagParam)
{

  SYSTEM_STATUS   status = CAPPRES_SUBT_TRACK_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_SUBT_TRACK_PLAYER_Start");

    if (!cappres_is_initialized)
    {
        CAPPRES_PRINT_E(("CAPPRES library not initialized"));
        status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
    }
    else if (pstPlayerStartParamBagParam == NULL)
    {
        CAPPRES_PRINT_E(("aPlayerStartParam NULL PARAMTER"));
        status = CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER;
    }
    else if (ppstPlayerParam == NULL)
    {
        CAPPRES_PRINT_E(("aPlayer NULL PARAMTER"));
        status = CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER;
    }
    else if (pstPlayerStartParamBagParam->pstDisplay == NULL)
    {
        CAPPRES_PRINT_E(("Invalid NULL Display Object"));
        status = CAPPRES_SUBT_TRACK_STATUS_NULL_DISPLAY;
    }
    else if ( (pstPlayerStartParamBagParam->ePixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_ARGB16_4444) &&
       (pstPlayerStartParamBagParam->ePixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_ARGB32_8888) &&
       (pstPlayerStartParamBagParam->ePixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_ARGB16_4444_PREMULT) &&
       (pstPlayerStartParamBagParam->ePixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_ARGB32_8888_PREMULT) &&
       (pstPlayerStartParamBagParam->ePixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_CLUT8) &&
       (pstPlayerStartParamBagParam->ePixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_RGB16_565)
     )
    {
        CAPPRES_PRINT_E(("Invalid Pixel Format"));
        status = CAPPRES_SUBT_TRACK_STATUS_BAD_PIXEL_FORMAT;
    }
    else if (!SYSTEM_STATUS_IS_OK (CAPPRES_HORI_SUBT_CheckForFormatSupport(pstPlayerStartParamBagParam)))
    {
        CAPPRES_PRINT_E(("Invalid STREAM Type "));
        status = CAPPRES_SUBT_TRACK_STATUS_BAD_STREAM_TYPE;
    }
    else
    {
        pstPlayerStartParamBagParam = pstPlayerStartParamBagParam; /*MISRA 16.7*/
        *(ppstPlayerParam) = NULL;
        CAPPRES_PRINT_I(("Input Param Validation Success"));

        /* Reserve API mutex */
        status = SYSTEMUTIL_THR_MutexLock (&cappres_api_mutex);
        if (SYSTEM_STATUS_IS_OK (status))
        {
            status = CAPPRES_HORI_SUBT_PLAYER_Start_p(ppstPlayerParam, pstPlayerStartParamBagParam);
            if (!SYSTEM_STATUS_IS_OK (status))
            {
                CAPPRES_PRINT_E(("Player Start [FAILS] status:[%X]", status));
            }
            else
            {
                CAPPRES_PRINT_I(("Player Start [SUCCESS]"));
            }

            (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_api_mutex);
        }
    }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_SUBT_TRACK_PLAYER_Start");
    return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_SUBT_TRACK_PLAYER_Stop(CAPPRES_SUBT_TRACK_Player aPlayer)
{
  SYSTEM_STATUS   status = CAPPRES_SUBT_TRACK_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_SUBT_TRACK_PLAYER_Stop");

  if (!cappres_is_initialized)
  {
      CAPPRES_PRINT_E(("CAPPRES library not initialized"));
      status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  }
  else if (aPlayer == NULL)
  {
      CAPPRES_PRINT_E(("The player to stop is NULL"));
      status = CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER;
  }
  else
  {
     
      /* Reserve API mutex */
      status = SYSTEMUTIL_THR_MutexLock (&cappres_api_mutex);
      if (SYSTEM_STATUS_IS_OK (status))
      {
        status = CAPPRES_HORI_SUBT_PLAYER_Stop_p(aPlayer);
        (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_api_mutex);
      }
  }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_SUBT_TRACK_PLAYER_Stop");
  return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_SUBT_TRACK_PLAYER_GetFrameDimension(CAPPRES_SUBT_TRACK_Player aPlayer, uint32_t* aWidth, uint32_t* aHeight)
{
  SYSTEM_STATUS   status = CAPPRES_SUBT_TRACK_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_SUBT_TRACK_PLAYER_GetFrameDimension");

  if( (aWidth != NULL) && (aHeight != NULL) && (aPlayer != NULL) )
  {
    *aWidth  = FRAME_WIDTH; /*720*/
    *aHeight = FRAME_HEIGHT; /*576*/
    aPlayer = aPlayer;
  }
  CAPPRES_PRINT_FN_EXIT("CAPPRES_SUBT_TRACK_PLAYER_GetFrameDimension");
  return status;
}

/*---------------------------------------------------------------------------*/
/*              Extern ParameterBag APIs, Exposed to the client                  */
/*---------------------------------------------------------------------------*/

SYSTEM_STATUS 
CAPPRES_SUBT_TRACK_PlayerStart_InitParamBag(CAPPRES_SUBT_TRACK_PlayerStartParamBag* pstPlayerStartParamBagParam)
{
    SYSTEM_STATUS stReturnStatus = CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER;
    
    CAPPRES_PRINT_FN_ENTRY("CAPPRES_SUBT_TRACK_PlayerStart_InitParamBag");

    if(pstPlayerStartParamBagParam != NULL)
    {
        pstPlayerStartParamBagParam->ui32StreamHandle   = (uint32_t)DEFAULT_STREAM_HANDLE;
        pstPlayerStartParamBagParam->enStreamTypeParam  = CAPPRES_SUBT_TRACK_STREAM_TYPE_NONE;  
        pstPlayerStartParamBagParam->ui32Language       = (uint32_t)DEFAULT_LANGUAGE;
        pstPlayerStartParamBagParam->ePixelFormat       = (uint32_t)DEFAULT_PIXEL_FORMAT;
        pstPlayerStartParamBagParam->pstDisplay         = NULL;
        stReturnStatus = CAPPRES_SUBT_TRACK_STATUS_OK;
    }
    else
    {
        CAPPRES_PRINT_E(("Cannot initialize the parameter bag, Null pointer passed"));
    }
    CAPPRES_PRINT_FN_EXIT("CAPPRES_SUBT_TRACK_PlayerStart_InitParamBag");
    return stReturnStatus;
}

SYSTEM_STATUS 
CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagStreamHandle(CAPPRES_SUBT_TRACK_PlayerStartParamBag* pstPlayerStartParamBagParam, 
                uint32_t ui32StreamHandleParam)
{
    SYSTEM_STATUS stReturnStatus = CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER;
    CAPPRES_PRINT_FN_ENTRY("CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagStreamHandle");

    if(pstPlayerStartParamBagParam != NULL)
    {
        pstPlayerStartParamBagParam->ui32StreamHandle   = ui32StreamHandleParam;
        stReturnStatus = CAPPRES_SUBT_TRACK_STATUS_OK;
    }
    else
    {
        CAPPRES_PRINT_E(("Cannot initialize stream handle in parameter bag, Null pointer passed"));
    }
    
    CAPPRES_PRINT_FN_EXIT("CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagStreamHandle");
    return stReturnStatus;
}

SYSTEM_STATUS 
CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagStreamType(CAPPRES_SUBT_TRACK_PlayerStartParamBag* pstPlayerStartParamBagParam, 
                CAPPRES_SUBT_TRACK_STREAM_TYPE enStreamTypeParam)
{
    SYSTEM_STATUS stReturnStatus = CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER;
    CAPPRES_PRINT_FN_ENTRY("CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagStreamType");

    if(pstPlayerStartParamBagParam != NULL)
    {
        pstPlayerStartParamBagParam->enStreamTypeParam= enStreamTypeParam;
        stReturnStatus = CAPPRES_SUBT_TRACK_STATUS_OK;
    }
    else
    {
        CAPPRES_PRINT_E(("Cannot initialize stream Type in parameter bag, Null pointer passed"));
    }
    CAPPRES_PRINT_FN_EXIT("CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagStreamType");
    return stReturnStatus;
}

SYSTEM_STATUS 
CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagLanguage(CAPPRES_SUBT_TRACK_PlayerStartParamBag* pstPlayerStartParamBagParam, 
                uint32_t ui32LanguageParam)
{
    SYSTEM_STATUS stReturnStatus = CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagLanguage");

    if(pstPlayerStartParamBagParam != NULL)
    {
        pstPlayerStartParamBagParam->ui32Language = ui32LanguageParam;
        stReturnStatus = CAPPRES_SUBT_TRACK_STATUS_OK;
    }
    else
    {
        CAPPRES_PRINT_E(("Cannot initialize Language in parameter bag, Null pointer passed"));
    }
    CAPPRES_PRINT_FN_EXIT("CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagLanguage");
    return stReturnStatus;
}

SYSTEM_STATUS 
CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagPixelFormat(CAPPRES_SUBT_TRACK_PlayerStartParamBag* pstPlayerStartParamBagParam, 
                GFX_PixelFormat ePixelFormatParam)
{
    SYSTEM_STATUS stReturnStatus = CAPPRES_SUBT_TRACK_STATUS_NULL_POINTER;
    CAPPRES_PRINT_FN_ENTRY("CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagPixelFormat");
    if(pstPlayerStartParamBagParam != NULL)
    {
        pstPlayerStartParamBagParam->ePixelFormat = ePixelFormatParam;
        stReturnStatus = CAPPRES_SUBT_TRACK_STATUS_OK;
    }
    else
    {
        CAPPRES_PRINT_E(("Cannot initialize Pixel format in parameter bag, Null pointer passed"));
    }
    CAPPRES_PRINT_FN_EXIT("CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagPixelFormat");
    return stReturnStatus;
}

SYSTEM_STATUS 
CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagDisplayObj(CAPPRES_SUBT_TRACK_PlayerStartParamBag* pstPlayerStartParamBagParam, 
                CAPPRES_DISPLAY_Object    *pstDisplayParam)
{
    SYSTEM_STATUS stReturnStatus = CAPPRES_SUBT_TRACK_STATUS_ERROR;
    CAPPRES_PRINT_FN_ENTRY("CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagDisplayObj");
    if(pstPlayerStartParamBagParam != NULL)
    {
        pstPlayerStartParamBagParam->pstDisplay = pstDisplayParam;
        stReturnStatus = CAPPRES_SUBT_TRACK_STATUS_OK;
    }
    else
    {
        CAPPRES_PRINT_E(("Cannot initialize display object in parameter bag, Null pointer passed"));
    }
    CAPPRES_PRINT_FN_EXIT("CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagDisplayObj");
    return stReturnStatus;
}

