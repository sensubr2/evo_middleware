#ifdef MH_CORE_4_0_TTXT
#include "fusion2core.h"
#endif
#include "cappres_magazine_friend.h"
#include "cappres_magazine.h"
#include "cappres_friend.h"
#include "ttx_idp_main.h"
#include "systemutil_ctx.h"

/*****************************************************************************/
#ifdef MH_CORE_4_0_TTXT
extern SYSTEMUTIL_CTX_Context     cappres_player_systemutil_context; 
#endif

const uint8_t cappres_magazine_palette [4*NB_COLORS] =
{
  (uint8_t)255,  (uint8_t)0,   (uint8_t)0,   (uint8_t)0,
  (uint8_t)255,(uint8_t)255,   (uint8_t)0,   (uint8_t)0,
  (uint8_t)255,  (uint8_t)0, (uint8_t)255,   (uint8_t)0,
  (uint8_t)255,(uint8_t)255, (uint8_t)255,   (uint8_t)0,
  (uint8_t)255,  (uint8_t)0,   (uint8_t)0, (uint8_t)255,
  (uint8_t)255,(uint8_t)255,   (uint8_t)0, (uint8_t)255,
  (uint8_t)255,  (uint8_t)0, (uint8_t)255, (uint8_t)255,
  (uint8_t)255,(uint8_t)255, (uint8_t)255, (uint8_t)255,
  (uint8_t)0,  (uint8_t)0,   (uint8_t)0,   (uint8_t)0
#ifdef MH_CORE_4_0_TTXT
/* duplicated the black color, as the black is in 0th index and the bitmap api will not draw that index */
  ,(uint8_t)255,  (uint8_t)0,  (uint8_t)0,  (uint8_t)0
#endif
};

/* CAUTION: Be cautious while comparing the updates from France team */
/* graphics allows us to draw only upto the height of 572 pixels. Otherwise it returns error */
#if ((defined MH_CORE_4_0_TTXT) && (! defined GRAPHICS_USE_COVERT_FP_AREA))
#define MAX_OSD_WIDTH   (720)
#define MAX_OSD_HEIGHT  (572)
#else
#define MAX_OSD_WIDTH   (720)
#define MAX_OSD_HEIGHT  (576)
#endif


/******************************************************************************/
/*         CAPPRES_MAGAZINE interface  Init and Term                          */
/******************************************************************************/

SYSTEMUTIL_THR_Mutex_t     cappres_magazine_api_mutex      = SYSTEMUTIL_THR_MUTEX_INITIALIZER;   /* The mutex for the API calls */
SYSTEMUTIL_THR_Mutex_t     cappres_magazine_init_mutex     = SYSTEMUTIL_THR_MUTEX_INITIALIZER;   /* The mutex for the initialization calls */
bool                       cappres_magazine_is_initialized = false;

#ifndef MH_CORE_4_0_TTXT
static uint32_t            cappres_magazine_init_counter   = (uint32_t)0;                           /* A counter of library's initializations */
#endif /* !MH_CORE_4_0_TTXT */

/*-------------------------------------------------------*/
static void *cappres_Malloc (uint32_t aSize) {
  return CAPPRES_Alloc(aSize);
}
/*-------------------------------------------------------*/
static SYSTEM_STATUS cappres_Free (void *aPtr) {
  CAPPRES_Free(aPtr);
  return OK;
}
/*-------------------------------------------------------*/
static int cappres_PrintMsg (char *aMsg) {
  CAPPRES_PRINT_FN_ENTRY ("cappres_PrintMsg");
  CAPPRES_PRINT_I (("%s", aMsg));
  CAPPRES_PRINT_FN_EXIT (0);
  (void)aMsg;
  return 0;
}
/*-------------------------------------------------------*/
static int cappres_PrintError (char *aMsg) {
  CAPPRES_PRINT_FN_ENTRY ("cappres_PrintError");
  CAPPRES_PRINT_E (("%s", aMsg));
  CAPPRES_PRINT_FN_EXIT (0);
  (void)aMsg;
  return 0;
}

/*****************************************************************************/

SYSTEM_STATUS CAPPRES_MAGAZINE_Init( void )
{
  SYSTEM_STATUS status = CAPPRES_STATUS_OK;

#ifndef MH_CORE_4_0_TTXT
  status = SYSTEMUTIL_THR_Init();
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_init_mutex);
    if (SYSTEM_STATUS_IS_OK (status))
    {
      if (cappres_magazine_init_counter == (uint32_t)0)
      {
          status = SYSTEMUTIL_THR_Init();   if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_systemutil_thr_init;}
          status = SYSTEMUTIL_RBTREE_Init();if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_systemutil_rbtree_init;}
          status = DIAG_LOG_Init ();        if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_diag_log_init;}
          status = SYSTEMALARM_Init();      if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_system_alarm_init;}
          status = CAPPROC_DELIVER_Init();  if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_capproc_delivery_init;}
          status = CAPPRES_CONFIG_Init();   if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_cappres_magazine_config_init;}

          status = SYSTEMUTIL_CTX_ContextCreate ( &cappres_player_systemutil_context,
                                                  cappres_Malloc,
                                                  cappres_Free,
                                                  cappres_PrintMsg,
                                                  cappres_PrintError);
          if (!SYSTEM_STATUS_IS_OK (status)) {goto failed_system_util_context_init;}

          goto init_ok;

failed_system_util_context_init:
          (void) CAPPRES_CONFIG_Term ();
failed_cappres_magazine_config_init:
          (void) CAPPROC_DELIVER_Term ();
failed_capproc_delivery_init:
          (void) SYSTEMALARM_Term ();
failed_system_alarm_init:
          (void) DIAG_LOG_Term ();
failed_diag_log_init:
          (void) SYSTEMUTIL_RBTREE_Term;
failed_systemutil_rbtree_init:
          (void) SYSTEMUTIL_THR_Term ();
failed_systemutil_thr_init:
init_ok:
          cappres_magazine_is_initialized = true;
      }

      if (SYSTEM_STATUS_IS_OK (status)) {
        /* Counter is incremented only if initialization was successful the first time */
        cappres_magazine_init_counter++;
      }

      (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_init_mutex);
    }

    (void)SYSTEMUTIL_THR_Term();
  }

#else
    if (!cappres_magazine_is_initialized)
    {
        status = SYSTEMUTIL_CTX_ContextCreate ( &cappres_player_systemutil_context,
                                                cappres_Malloc,
                                                cappres_Free,
                                                cappres_PrintMsg,
                                                cappres_PrintError);

        if (SYSTEM_STATUS_IS_OK (status))
        {
            status = SYSTEMUTIL_THR_MutexInit( &cappres_magazine_api_mutex,
                                               NULL,
                                               NULL );
            if (SYSTEM_STATUS_IS_OK (status))
            {
                cappres_magazine_is_initialized = true;
            }
        }
    }
#endif

  return status;
}




/*****************************************************************************/
SYSTEM_STATUS CAPPRES_MAGAZINE_Term( void )
{
#ifndef MH_CORE_4_0_TTXT
   SYSTEM_STATUS status = CAPPRES_STATUS_OK;

  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_init_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {

    if (cappres_magazine_init_counter > (uint32_t)0)
    {
      cappres_magazine_init_counter--;
      if (cappres_magazine_init_counter == (uint32_t)0)
      {
          cappres_magazine_is_initialized = false;
          (void) CAPPRES_CONFIG_Term ();
          (void) CAPPROC_DELIVER_Term ();
          (void) SYSTEMALARM_Term ();
          (void) DIAG_LOG_Term ();
          (void) SYSTEMUTIL_CTX_ContextDestroy (cappres_player_systemutil_context);
          (void) SYSTEMUTIL_RBTREE_Term ();
          (void) SYSTEMUTIL_THR_Term ();
      }
    }
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_init_mutex);
  }

  return status;
#else
  if (cappres_magazine_is_initialized)
  {  
      cappres_magazine_is_initialized = false;
      (void) SYSTEMUTIL_THR_MutexDestroy(&cappres_magazine_api_mutex);
      (void) SYSTEMUTIL_CTX_ContextDestroy (cappres_player_systemutil_context);
  }

  return OK;
#endif
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_StartWithStreamHandle( uint32_t                          aStreamHandle,
                                               GFX_PixelFormat                   aPixelFormat,
                                               CAPPRES_MAGAZINE_DISPLAY_Object   *aDisplay,
                                               CAPPRES_MAGAZINE_Player           *aPlayer)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_StartWithLocator");

  *aPlayer = NULL;

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if ( aDisplay == NULL)
  {
  CAPPRES_PRINT_E(("ERROR Invalid NULL Display Object"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_DISPLAY;
  goto Exit;
  }
  
  if ( (aDisplay->bitmapAlloc == NULL) ||
      (aDisplay->bitmapDestroy == NULL) ||
      (aDisplay->bitmapDraw == NULL) ||
      (aDisplay->fill == NULL) ||
      (aDisplay->displayContext == NULL) )
  {
  CAPPRES_PRINT_E(("ERROR Invalid NULL Display Object"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_DISPLAY;
  goto Exit;
  }

  if ( (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_ARGB16_4444) &&
       (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_ARGB32_8888) &&
       (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_CLUT8) &&
       (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_RGB16_565)
     )
  {
  CAPPRES_PRINT_E(("ERROR Invalid Pixel Format"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_PIXEL_FORMAT;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = CAPPRES_MAGAZINE_PLAYER_StartWithStreamHandle_p( aStreamHandle,
                                                              aPixelFormat,
                                                              aDisplay,
                                                              aPlayer);
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_StartWithLocator");
  return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_StartInSubtitleModeWithStreamHandle( uint32_t                           aStreamHandle,
                                                             GFX_PixelFormat                    aPixelFormat,
                                                             CAPPRES_MAGAZINE_DISPLAY_Object    *aDisplay,
                                                             int32_t                            aPageNumber,
                                                             int32_t                            aMagNumber,
                                                             CAPPRES_MAGAZINE_Player            *aPlayer)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_StartWithLocator");

  *aPlayer = NULL;

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if ((aMagNumber < 0) || (aMagNumber > 7))
  {
  CAPPRES_PRINT_E(("ERROR Invalid Magazine Number"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_MAG_NBR;
  goto Exit;
  }

  if ((aPageNumber < 0) || (aPageNumber > 99))
  {
  CAPPRES_PRINT_E(("ERROR Invalid Page Number"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_PAGE_NBR;
  goto Exit;
  }

  if ( aDisplay == NULL)
  {
  CAPPRES_PRINT_E(("ERROR Invalid NULL Display Object"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_DISPLAY;
  goto Exit;
  }

  if ((aDisplay->bitmapAlloc == NULL) ||
      (aDisplay->bitmapDestroy == NULL) ||
      (aDisplay->bitmapDraw == NULL) ||
      (aDisplay->fill == NULL) ||
      (aDisplay->displayContext == NULL) )
  {
  CAPPRES_PRINT_E(("ERROR Invalid NULL Display Object"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_DISPLAY;
  goto Exit;
  }

  if ( (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_ARGB16_4444) &&
       (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_ARGB32_8888) &&
       (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_CLUT8) &&
       (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_RGB16_565)
     )
  {
  CAPPRES_PRINT_E(("ERROR Invalid Pixel Format"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_PIXEL_FORMAT;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = CAPPRES_MAGAZINE_PLAYER_StartInSubtitleModeWithStreamHandle_p(aStreamHandle,
                                                                           aPixelFormat,
                                                                           aDisplay,
                                                                           aPageNumber,
                                                                           aMagNumber,
                                                                           aPlayer );
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_StartWithLocator");
  return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_Start(GFX_PixelFormat                   aPixelFormat,
                              CAPPRES_MAGAZINE_DISPLAY_Object   *aDisplay,
                              CAPPRES_MAGAZINE_Player           *aPlayer)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_Start");

  *aPlayer = NULL;

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if ( aDisplay == NULL)
  {
  CAPPRES_PRINT_E(("ERROR Invalid NULL Display Object"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_DISPLAY;
  goto Exit;
  }

  if ((aDisplay->bitmapAlloc == NULL) ||
      (aDisplay->bitmapDestroy == NULL) ||
      (aDisplay->bitmapDraw == NULL) ||
      (aDisplay->fill == NULL) ||
      (aDisplay->displayContext == NULL) )
  {
  CAPPRES_PRINT_E(("ERROR Invalid NULL Display Object"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_DISPLAY;
  goto Exit;
  }

  if ( (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_ARGB16_4444) &&
       (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_ARGB32_8888) &&
       (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_CLUT8) &&
       (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_RGB16_565)
     )
  {
  CAPPRES_PRINT_E(("ERROR Invalid Pixel Format"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_PIXEL_FORMAT;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = CAPPRES_MAGAZINE_PLAYER_Start_p( aPixelFormat,
                                              aDisplay,
                                              aPlayer);
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_Start");
  return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_StartInSubtitleMode(GFX_PixelFormat                   aPixelFormat,
                                            CAPPRES_MAGAZINE_DISPLAY_Object   *aDisplay,
                                            int32_t                           aPageNumber,
                                            int32_t                           aMagNumber,
                                            CAPPRES_MAGAZINE_Player           *aPlayer)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_StartInSubtitleMode");

  *aPlayer = NULL;

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }


  if ((aMagNumber < 0) || (aMagNumber > 7))
  {
  CAPPRES_PRINT_E(("ERROR Invalid Magazine Number"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_MAG_NBR;
  goto Exit;
  }

  if ((aPageNumber < 0) || (aPageNumber > 99))
  {
  CAPPRES_PRINT_E(("ERROR Invalid Page Number"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_PAGE_NBR;
  goto Exit;
  }

  if ( aDisplay == NULL)
  {
  CAPPRES_PRINT_E(("ERROR Invalid NULL Display Object"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_DISPLAY;
  goto Exit;
  }

  if ((aDisplay->bitmapAlloc == NULL) ||
      (aDisplay->bitmapDestroy == NULL) ||
      (aDisplay->bitmapDraw == NULL) ||
      (aDisplay->fill == NULL) ||
      (aDisplay->displayContext == NULL) )
  {
  CAPPRES_PRINT_E(("ERROR Invalid NULL Display Object"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_DISPLAY;
  goto Exit;
  }

  if ( (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_ARGB16_4444) &&
       (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_ARGB32_8888) &&
       (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_CLUT8) &&
       (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_RGB16_565)
     )
  {
  CAPPRES_PRINT_E(("ERROR Invalid Pixel Format"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_PIXEL_FORMAT;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = CAPPRES_MAGAZINE_PLAYER_StartInSubtitleMode_p( aPixelFormat,
                                                            aDisplay,
                                                            aPageNumber,
                                                            aMagNumber,
                                                            aPlayer);
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_StartInSubtitleMode");
  return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_StartWithStreamHandleInitialPage( uint32_t                          aStreamHandle,
                                                          GFX_PixelFormat                   aPixelFormat,
                                                          CAPPRES_MAGAZINE_DISPLAY_Object   *aDisplay,
                                                          int32_t                            aPageNumber,
                                                          int32_t                            aMagNumber,
                                                          CAPPRES_MAGAZINE_Player           *aPlayer)
                                                          
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_StartWithStreamHandleInitialPage");

  *aPlayer = NULL;

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }


  if ((aMagNumber < 0) || (aMagNumber > 7))
  {
  CAPPRES_PRINT_E(("ERROR Invalid Magazine Number"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_MAG_NBR;
  goto Exit;
  }

  if ((aPageNumber < 0) || (aPageNumber > 99))
  {
  CAPPRES_PRINT_E(("ERROR Invalid Page Number"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_PAGE_NBR;
  goto Exit;
  }

  if ( aDisplay == NULL)
  {
  CAPPRES_PRINT_E(("ERROR Invalid NULL Display Object"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_DISPLAY;
  goto Exit;
  }

  if ((aDisplay->bitmapAlloc == NULL) ||
      (aDisplay->bitmapDestroy == NULL) ||
      (aDisplay->bitmapDraw == NULL) ||
      (aDisplay->fill == NULL) ||
      (aDisplay->displayContext == NULL) )
  {
  CAPPRES_PRINT_E(("ERROR Invalid NULL Display Object"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_DISPLAY;
  goto Exit;
  }

  if ( (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_ARGB16_4444) &&
       (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_ARGB32_8888) &&
       (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_CLUT8) &&
       (aPixelFormat != (GFX_PixelFormat)GFX_PIXEL_FORMAT_RGB16_565)
     )
  {
  CAPPRES_PRINT_E(("ERROR Invalid Pixel Format"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_PIXEL_FORMAT;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = CAPPRES_MAGAZINE_PLAYER_StartWithStreamHandleInitialPage_p( aStreamHandle,
                                                                         aPixelFormat,
                                                                         aDisplay,
                                                                         aPageNumber,
                                                                         aMagNumber,
                                                                         aPlayer);
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_StartWithStreamHandleInitialPage");
  return status;

}
/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_Stop(CAPPRES_MAGAZINE_Player  aPlayer)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_Stop");

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if (aPlayer == NULL)
  {
  CAPPRES_PRINT_E(("ERROR The player to stop is NULL"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = CAPPRES_MAGAZINE_PLAYER_Stop_p(aPlayer);
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_Stop");
  return status;
}

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_FlushCache(CAPPRES_MAGAZINE_Player  aPlayer)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_FlushCache");

  (void) aPlayer;
  
  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if (aPlayer == NULL)
  {
  CAPPRES_PRINT_E(("ERROR The player to stop is NULL"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = CAPPRES_DRIVER_FlushCache(aPlayer->driver);
    (void) PrepareCache(aPlayer->idpPlayer);
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_FlushCache");
  return status;
}
/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SendPES(CAPPRES_MAGAZINE_Player  aPlayer,uint8_t*   aPes,uint8_t*   aPesLimit,ClockValue  aCurrent_STC)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_SendPES");

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if ((aPlayer == NULL) ||(aPes == NULL) ||(aPesLimit == NULL) )
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = CAPPRES_MAGAZINE_PLAYER_SendPES_p(aPlayer,aPes,aPesLimit,aCurrent_STC);
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_SendPES");
  return status;
}

#if 0
SYSTEM_STATUS   CAPPRES_MAGAZINE_PLAYER_SendTP(CAPPRES_MAGAZINE_Player  aPlayer,uint8_t*   aTP);
SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SendTP(CAPPRES_MAGAZINE_Player  aPlayer,uint8_t*   aTP)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_SendTP");

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if ((aPlayer == NULL) ||(aTP == NULL))
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    /*todo*/
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_SendTP");
  return status;
}
#endif
/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SelectPage(CAPPRES_MAGAZINE_Player  aPlayer,int32_t   aPage)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_SelectPage");

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if (aPlayer == NULL)
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

  if ((aPage < 100) || (aPage > 899))
  {
  CAPPRES_PRINT_E(("ERROR Invalid Page Number"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_PAGE_NBR;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = CAPPRES_MAGAZINE_PLAYER_SelectPage_p(aPlayer, aPage);
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_SelectPage");
  return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SelectMagazineAndPage(CAPPRES_MAGAZINE_Player  aPlayer,int32_t   aPageNumber,int32_t   aMagNumber)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_SelectMagazineAndPage");

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if (aPlayer == NULL)
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

  if ((aMagNumber < 0) || (aMagNumber > 7))
  {
  CAPPRES_PRINT_E(("ERROR Invalid Magazine Number"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_MAG_NBR;
  goto Exit;
  }
  
  if ((aPageNumber < 0) || (aPageNumber > 99))
  {
  CAPPRES_PRINT_E(("ERROR Invalid Page Number"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_PAGE_NBR;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = CAPPRES_MAGAZINE_PLAYER_SelectMagazineAndPage_p(aPlayer,aPageNumber,aMagNumber);
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_SelectMagazineAndPage");
  return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_ActivateDisplay(CAPPRES_MAGAZINE_Player  aPlayer,bool   aFlag)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_ActivateDisplay");

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if (aPlayer == NULL)
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = CAPPRES_MAGAZINE_PLAYER_ActivateDisplay_p( aPlayer,aFlag);
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_ActivateDisplay");
  return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_NavigatePage(CAPPRES_MAGAZINE_Player  aPlayer,CAPPRES_MAGAZINE_Navigation   aNav)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_NavigatePage");

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if (aPlayer == NULL)
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

  if ( (aNav != CAPPRES_MAGAZINE_NavigationNextPage) &&
       (aNav != CAPPRES_MAGAZINE_NavigationPreviousPage) &&
       (aNav != CAPPRES_MAGAZINE_NavigationNextSubPage) &&
       (aNav != CAPPRES_MAGAZINE_NavigationPreviousSubPage) &&
       (aNav != CAPPRES_MAGAZINE_NavigationRed) &&
       (aNav != CAPPRES_MAGAZINE_NavigationGreen) &&
       (aNav != CAPPRES_MAGAZINE_NavigationYellow) &&
       (aNav != CAPPRES_MAGAZINE_NavigationBlue)
     )
  {
  CAPPRES_PRINT_E(("ERROR Navigation mode"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_BAD_PIXEL_FORMAT;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = CAPPRES_MAGAZINE_PLAYER_NavigatePage_p(aPlayer,aNav);
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_NavigatePage");
  return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SetRolling(CAPPRES_MAGAZINE_Player  aPlayer,bool   aFlag)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_SetRolling");

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if (aPlayer == NULL)
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = CAPPRES_MAGAZINE_PLAYER_SetRolling_p(aPlayer,aFlag);
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_SetRolling");
  return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SetConceal(CAPPRES_MAGAZINE_Player  aPlayer,bool   aFlag)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_SetConceal");

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if (aPlayer == NULL)
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = CAPPRES_MAGAZINE_PLAYER_SetConceal_p(aPlayer,aFlag);
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_SetConceal");
  return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_SetTransparentBackground(CAPPRES_MAGAZINE_Player  aPlayer,bool   aFlag)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_SetTransparentBackground");

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if (aPlayer == NULL)
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = CAPPRES_MAGAZINE_PLAYER_SetTransparentBackground_p(aPlayer,aFlag);
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_SetTransparentBackground");
  return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_GetFrameDimension(CAPPRES_MAGAZINE_Player  aPlayer,int32_t* w,int32_t* h)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_GetFrameSize");

  (void) aPlayer;
  
  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if (aPlayer == NULL)
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

  *w = MAX_OSD_WIDTH;
  *h = MAX_OSD_HEIGHT;

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_GetFrameSize");
  return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_GetClut(CAPPRES_MAGAZINE_Player  aPlayer,uint8_t**  aClut,uint32_t* nbColors,GFX_ClutFormat* aClutFormat)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_GetClut");

  (void) aPlayer;
  
  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if (aPlayer == NULL)
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

  *aClut = (uint8_t*)cappres_magazine_palette;
  *nbColors = (uint32_t)NB_COLORS;
  *aClutFormat  = GFX_ClutFormatARGB;
  
  Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_GetClut");
  return status;
}
/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_GetRolling(CAPPRES_MAGAZINE_Player  aPlayer,bool   *aFlag)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_GetRolling");

  (void) aPlayer;
  
  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if (aPlayer == NULL)
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

   *aFlag = !(aPlayer->idpPlayer->N_TLTNUM_halt_mode);
  
  Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_GetRolling");
  return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_GetConceal(CAPPRES_MAGAZINE_Player  aPlayer,bool   *aFlag)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_GetConceal");

  (void) aPlayer;
  
  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if (aPlayer == NULL)
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

  *aFlag = aPlayer->idpPlayer->N_TLTNUM_conceal_mode;
  
  Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_GetConceal");
  return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_GetTransparentBackground(CAPPRES_MAGAZINE_Player  aPlayer,bool   *aFlag)
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_GetTransparentBackground");

  (void) aPlayer;
  
  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if (aPlayer == NULL)
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

  *aFlag = aPlayer->idpPlayer->N_TLTNUM_transparent_mode;
  
  Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_GetTransparentBackground");
  return status;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS
CAPPRES_MAGAZINE_PLAYER_DisplayPageNum(CAPPRES_MAGAZINE_Player  aPlayer,const char * aPageNum)
{
   SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MAGAZINE_PLAYER_DisplayPageNum");

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if (aPlayer == NULL)
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }
  
  if (aPageNum == NULL)
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

  /* Reserve API mutex */
  status = SYSTEMUTIL_THR_MutexLock (&cappres_magazine_api_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    status = CAPPRES_MAGAZINE_PLAYER_DisplayPageNum_p(aPlayer,aPageNum);
    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_magazine_api_mutex);
  }

  Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MAGAZINE_PLAYER_DisplayPageNum");
  return status;
}

#ifdef MH_CORE_4_0_TTXT
/***************************************************************************
 Function Name  : RedrawCurrentPage
 Description    : A function to re-draw the currently displayed magazine page
 Parameters    :    IN: CAPPRES_MAGAZINE_Player
 Changes : None
 Returns:       : SYSTEM_STATUS
 ***************************************************************************/
SYSTEM_STATUS RedrawCurrentPage(CAPPRES_MAGAZINE_Player  aPlayer )
{
  SYSTEM_STATUS   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("RedrawCurrentPage");

  if (!cappres_magazine_is_initialized)
  {
  CAPPRES_PRINT_E(("ERROR CAPPRES library not initialized"));
  status = CAPPRES_STATUS_LIBRARY_NOT_INITILIAZED;
  goto Exit;
  }

  if (aPlayer == NULL)
  {
  CAPPRES_PRINT_E(("ERROR NULL Parameter"));
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
  goto Exit;
  }

    status = ClearOSDAndDrawCurrentPage(aPlayer);

Exit:
  CAPPRES_PRINT_FN_EXIT("RedrawCurrentPage");

  return status;
}
#endif

