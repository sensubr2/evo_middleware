/* Copyright © 2005 : NDS Ltd
 *
 *   PROPRIETARY & CONFIDENTIAL
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/


#ifdef ENABLE_TTML_SUBTITLES
#include "fusion2core.h"
#endif

#ifndef ENABLE_TTML_SUBTITLES
#include <string.h>

#include <system_common.h>
#include <systemconfig.h>

#include "CWB_friend.h"
#include "LongLong.h"
#include "MhwBufferRW.h"


#include "cappres_subt_track.h"
#include "cappres_friend.h"
#include "cappres_internal.h"
#include "cappres_horizontal_subt_player.h"
#include "cappres_horizontal_subt_display.h"
#include "cappres_horizontal_subt_profile_manager.h"
#include "gfx_painter.h"
#include "gfx_font.h"
#include "gfx_image.h"
#include "gfx_surface.h"
#else /* ENABLE_TTML_SUBTITLES is defined */
#include <string.h>
#include "system_common.h"

#include "cwb_friend.h"
#include "longlong.h"
#include "cappres_subt_track.h"
#include "cappres_friend.h"
#include "cappres_horizontal_subt_player.h"
#include "cappres_horizontal_subt_display.h"
#include "cappres_horizontal_subt_profile_manager.h"
#include "gfx_painter.h"
#include "gfx_font.h"
#include "gfx_image.h"
#include "gfx_surface.h"
#endif


#define FRAME_WIDTH     (720U)
#define FRAME_HEIGHT    (576U)
#define FILE_MAX_PATH_LENGTH  (100U)

#define DEFAULT_FONT_COLOR               (0xFFFF00FF) /*Pink*/
#define DEFAULT_FONT_BACKGROUNDCOLOR     (0x00000000)
#define DEFAULT_FONT_HEIGHT             (20U)
#define DEFAULT_FONT_WIDTH              (14U)
#define DEFAULT_FONT_VERT_GAP         (20)
#define DEFAULT_BOTTOM_BOUNDRY      (400U)
#define DEFAULT_ALIGNMENT                 (CAPPRES_HORI_SUBT_ALIGN_CENTRE)

uint32_t gFontColor             = (uint32_t)DEFAULT_FONT_COLOR;
uint32_t gFontHeight            = DEFAULT_FONT_HEIGHT;
uint32_t gFontWidth             = DEFAULT_FONT_WIDTH;
int32_t  gFontVertSpace         = DEFAULT_FONT_VERT_GAP;
uint32_t gBottomBoundry         = DEFAULT_BOTTOM_BOUNDRY;
uint32_t gHoriSubtAlignment     = DEFAULT_ALIGNMENT;
uint32_t gBackGroundColor       = DEFAULT_FONT_BACKGROUNDCOLOR;
bool     gAddWhiteSpace         = false;
bool     gTtmlUseSystemPts      = true;

bool gCAPPRES_GFXFontInitialised = false;

GFX_FONT_Font              gfontObject_StyleRegular = NULL;
GFX_FONT_List               gs_font_list = NULL;
GFX_FONT_Renderer       gs_font_renderer = NULL;
GFX_PAINTER_Painter     gs_font_painter = NULL;
GFX_FONT_Style *gstyles = NULL;
char gfont_file_path[FILE_MAX_PATH_LENGTH];

uint32_t gStringLength = (uint32_t)FILE_MAX_PATH_LENGTH;
char** gfamilies = NULL;

#define HORIZONTAL_SUBT_FONT_CONFIG_SECTION_NAME "HORI_SUBT_FONT_CONFIG"
#define HORIZONTAL_SUBT_CONFIG_SECTION_NAME "HORI_SUBT_CONFIG"

SYSTEMUTIL_THR_Mutex_t      cappres_horizontal_subt_display_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;  /* The mutex for the display calls */
/*****************************************************************************/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*--------------    HORIZONTAL SUBTITLE    ----------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*****************************************************************************/
/*---------------------------------------------------------------------------*/
SYSTEM_STATUS CAPPRES_HorizontalSubtReadFontConfiguration(void);
void CAPPRES_HorizontalSubtDestroyRendererTarget( void );
SYSTEM_STATUS CAPPRES_HorizontalSubtCreateRendererTarget( void );
void CAPPRES_HorizontalSubtDestroyFontObject( void );
SYSTEM_STATUS CAPPRES_HorizontalSubtCreateFontObject( void );

#if 0
#define DIAG_DECLARE_FUNCTION(aFunctionName) printf("\nCAPPRES: Entered "); printf (aFunctionName); printf("\n")
#define DIAG_LOG_FN_ENTRY(a) printf("\n");
#define DIAG_LOG_FN_EXIT(a, b) printf("\nCAPPRES: Exit "); printf (b); printf("\n");
#define DIAG_LOG_WARN(x,y) printf("\nCAPPRES_WARN: ");printf y; printf("\n");
#define DIAG_LOG_FATAL(x,y) printf("\nCAPPRES_FATAL: ");printf y; printf("\n");
#define DIAG_LOG_INFO(x,y) printf("\nCAPPRES_INFO: ");printf y; printf("\n");
#define DIAG_LOG_ERROR(x,y) printf("\nCAPPRES_ERROR: ");printf y; printf("\n");
#endif

/*---------------------------------------------------------------------------*/
void
CAPPRES_HORI_SUBT_DisplayStop(CAPPRES_SUBT_TRACK_Player aPlayer)
{
  SYSTEM_STATUS         status    = CAPPRES_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_DisplayStop");

  /* Checking the validity of Pointer parameter*/
  if(NULL == aPlayer)
  {
    CAPPRES_PRINT_E((" Parameter passed = NULL, Exiting the function"));
    return;
  }

  status = SYSTEMUTIL_THR_MutexLock (&cappres_horizontal_subt_display_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    /* Free memory associated to subtitles pages */
#ifndef ENABLE_TTML_SUBTITLES
    if(aPlayer->displayPageUnderConstruction->clientPage)
    {
      (void) aPlayer->display->pageDestroy(aPlayer->display->displayContext,aPlayer->displayPageUnderConstruction->clientPage);
      aPlayer->displayPageUnderConstruction->clientPage = NULL;
    }

   (void) aPlayer->display->pageSwapCurrent((void*)aPlayer->display->displayContext,(void*)aPlayer->displayPageCurrent->clientPage,NULL);

    if(aPlayer->displayPageCurrent->clientPage)
    {
      (void) aPlayer->display->pageDestroy(aPlayer->display->displayContext,aPlayer->displayPageCurrent->clientPage);
      aPlayer->displayPageCurrent->clientPage = NULL;
    }
#else
    EraseTtmlPage(aPlayer->display->displayContext);
#endif
   (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_horizontal_subt_display_mutex);
  }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_DisplayStop");

  return;
}


/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*-------    horizontal decoder display interface implementation   ------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/

void
CAPPRES_DisplayHorizontalSubtStartFunc(  void*   display,
                              size_t  pts_hi,
                              size_t  pts_lo,
                              int     num_bitmaps)
{
  CAPPRES_SUBT_TRACK_Player    aPlayer = (CAPPRES_SUBT_TRACK_Player)display;
  SYSTEM_STATUS              status  = CAPPRES_SUBT_TRACK_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DisplayHorizonSubtStartFunc");

  /* Checking the validity of Pointer parameter*/
  if(NULL == aPlayer)
  {
    CAPPRES_PRINT_E((" Parameter passed = NULL, Exiting the function"));
    return;
  }

  status = SYSTEMUTIL_THR_MutexLock (&cappres_horizontal_subt_display_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    aPlayer->displayPageUnderConstruction->clientPage = (void *)aPlayer->display->pageCreate(aPlayer->display->displayContext,(int32_t)num_bitmaps);

    /* Store Presentation Time Stamp */
    aPlayer->displayPageUnderConstruction->pts = intint2ll(pts_hi, pts_lo);

    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_horizontal_subt_display_mutex);
  }
  CAPPRES_PRINT_FN_EXIT("CAPPRES_DisplayHorizontalSubtStartFunc");
  return;
}


/*---------------------------------------------------------------------------*/


/********************************************************************/
void
CAPPRES_DisplayHorizontalSubtBitmapFunc( void*                 display,
                                int                   x,
                                int                   y,
                                int                   w,
                                int                   h,
                                GFX_FONT_Layout layout,
                                uint32_t fontColor,
                                uint32_t backgroundColor,
                                int32_t  adjustY)
{
  CAPPRES_SUBT_TRACK_Player        aPlayer   = (CAPPRES_SUBT_TRACK_Player)display;
#ifndef ENABLE_TTML_SUBTITLES
  int32_t*                         ptr_data = NULL;
  int32_t                          nb_byte_p_line;
  SYSTEM_STATUS                    status    = CAPPRES_SUBT_TRACK_STATUS_OK;
  GFX_FONT_Metrics                 metrics;
  GFX_REGION_Region                aRegion;
#endif

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DisplayHorizontalSubtBitmapFunc");

  /* Checking the validity of Pointer parameter*/
  if(NULL == aPlayer)
  {
    CAPPRES_PRINT_E((" Parameter passed = NULL, Exiting the function"));
    return;
  }

#ifndef ENABLE_TTML_SUBTITLES
  status = SYSTEMUTIL_THR_MutexLock (&cappres_horizontal_subt_display_mutex);

  if (SYSTEM_STATUS_IS_OK (status))
  {
    CAPPRES_PRINT_I(("layout x:[%d] y:[%d] w:[%d] h:[%d] adjustY:[%d]", x,y,w,h,adjustY));

    if(!SYSTEM_STATUS_IS_OK(GFX_FONT_GetMetrics(gfontObject_StyleRegular,&metrics)))
    {
        CAPPRES_PRINT_E(("GFX_FONT_GetMetrics failed"));
        metrics.ascent = 0;
    }
    CAPPRES_PRINT_I(("ascent:[%d]",metrics.ascent));
    CAPPRES_PRINT_I(("descent:[%d]",metrics.descent));
    CAPPRES_PRINT_I(("height:[%d]",metrics.height));
    CAPPRES_PRINT_I(("leading:[%d]",metrics.leading));

    if (aPlayer->displayPageUnderConstruction->clientPage)
    {
        (void) aPlayer->display->bitmapCreate(aPlayer->display->displayContext,aPlayer->displayPageUnderConstruction->clientPage,(int32_t)x,(int32_t)y,(uint16_t)w,(uint16_t)h,&ptr_data,&nb_byte_p_line);

        if (ptr_data != NULL)
        {

            int32_t i32DataSize = nb_byte_p_line * h;
            int32_t i=0;

            CAPPRES_PRINT_I(("i32DataSize=[0x%x]",i32DataSize));

            for(i=0;i<(i32DataSize/4);i++) /*TODO: proper loop condition?*/
            {
                ptr_data[i] = (int32_t)backgroundColor; /*TODO need to take care of ARGB formats?*/
            }

            if (!SYSTEM_STATUS_IS_OK(GFX_PAINTER_SetBitmap (gs_font_painter, (void*)ptr_data, aPlayer->pixelFormat, (uint16_t)w, (uint16_t)h, (uint32_t)nb_byte_p_line)))
            {
                CAPPRES_PRINT_W(("Cannot GFX_PAINTER_SetBitmap"));
            }
            else
            {
                if (NULL != (aRegion = GFX_REGION_Create()))
                {
                    if (!SYSTEM_STATUS_IS_OK(GFX_REGION_SetRegionToRect(aRegion, 0, 0, w, h)))
                    {
                        CAPPRES_PRINT_E(("GFX_REGION_SetRegionToRect is getting falied"));
                    }
                    else if (!SYSTEM_STATUS_IS_OK(GFX_FONT_RENDERER_SetClippingRegion(gs_font_renderer, aRegion)))
                    {
                        CAPPRES_PRINT_E(("GFX_FONT_RENDERER_SetClippingRegion is getting falied"));
                    }
                    else if (!SYSTEM_STATUS_IS_OK(GFX_FONT_RENDERER_DrawText(gs_font_renderer, layout, 0, adjustY, fontColor)))
                    {
                        CAPPRES_PRINT_E(("GFX_FONT_RENDERER_DrawText is getting failed"));
                    }
                    else
                    {
                        /*misra*/
                    }

                    (void)GFX_REGION_Destroy(aRegion);
                }
                else
                {
                    CAPPRES_PRINT_E(("GFX_REGION_Create is getting failed"));
                }
            }
        }
    }
    else
    {
        CAPPRES_PRINT_E(("Client Page NULL :Not allocate bitmap CAPPRES_DisplayHorizontalSubtBitmapFunc32"));
    }

    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_horizontal_subt_display_mutex);
  }

 (void)GFX_FONT_LAYOUT_Destroy(layout);
#endif

 CAPPRES_PRINT_FN_EXIT("CAPPRES_DisplayHorizontalSubtBitmapFunc32");

 return;
}

#ifdef ENABLE_TTML_SUBTITLES
void CAPPRES_HORI_SUBT_Display_TTML_Text ( void* display,
                                                    CAPPRES_HORI_SUBT_TTML_BITMAP_INFO_P pDisplayInfo,
                                                    uint32_t regionBitmapCount,
                                                    uint8_t totalRows)
{
  CAPPRES_SUBT_TRACK_Player        aPlayer   = (CAPPRES_SUBT_TRACK_Player)display;
  SYSTEM_STATUS                    status    = CAPPRES_SUBT_TRACK_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_Display_TTML_Text");
  if(NULL == aPlayer)
  {
    CAPPRES_PRINT_E((" Parameter passed = NULL, Exiting the function"));
    return;
  }

  status = SYSTEMUTIL_THR_MutexLock (&cappres_horizontal_subt_display_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    DrawTtmlPage(aPlayer->display->displayContext, pDisplayInfo, regionBitmapCount, (USHORT)totalRows);

    (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_horizontal_subt_display_mutex);
  }

 CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_Display_TTML_Text");
 return;
}
#endif

void
CAPPRES_DisplayHorizontalSubtBitmapPNGFunc( void* display,
                                int                   x,
                                int                   y,
                                int                   w,
                                int                   h,
                                uint8_t               *pngBinData,
                                uint32_t              pngBinDataLen)

{
#ifndef ENABLE_TTML_SUBTITLES
    CAPPRES_SUBT_TRACK_Player  aPlayer   = (CAPPRES_SUBT_TRACK_Player)display;
    int32_t*                   ptr_data;
    int32_t                    nb_byte_p_line;
    int32_t                    i32DataSize;
    SYSTEM_STATUS              status    = CAPPRES_SUBT_TRACK_STATUS_OK;
#endif

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_DisplayHorizontalSubtBitmapPNGFunc");

#ifndef ENABLE_TTML_SUBTITLES
    status = SYSTEMUTIL_THR_MutexLock (&cappres_horizontal_subt_display_mutex);

    if (SYSTEM_STATUS_IS_OK (status))
    {
        if (aPlayer->displayPageUnderConstruction->clientPage)
        {
            if (pngBinData != NULL)
            {
                GFX_IMAGE_Image pngImage = NULL;

                (void) aPlayer->display->bitmapCreate(aPlayer->display->displayContext,aPlayer->displayPageUnderConstruction->clientPage,(int32_t)x,(int32_t)y,(uint16_t)w,(uint16_t)h,&ptr_data,&nb_byte_p_line);

                if(ptr_data != NULL)
                {

                    i32DataSize = nb_byte_p_line * h;

                    memset ( (void*)ptr_data, 0x00, (size_t)(i32DataSize) );

                    if ((status = GFX_IMAGE_GfxCreate(GFX_PIXEL_FORMAT_ARGB32_8888,GFX_CLUT_HANDLE_INVALID,&pngImage)) != GFX_IMAGE_STATUS_OK)
                    {
                        CAPPRES_PRINT_E(("Cannot GFX_IMAGE_GfxCreate status=0x%X",status));
                    }
                    else
                    {
                        if((status = GFX_IMAGE_SetData(pngImage, (uint8_t *)ptr_data, nb_byte_p_line)) != GFX_IMAGE_STATUS_OK)
                        {
                            CAPPRES_PRINT_E(("Cannot GFX_IMAGE_SetData ststus=0x%X",status));
                        }
                        else if((status = GFX_IMAGE_AddData(pngImage,pngBinData,pngBinDataLen)) != GFX_IMAGE_STATUS_OK)
                        {
                            CAPPRES_PRINT_E(("Cannot GFX_IMAGE_AddData status=0x%X",status));
                        }
                        else if((status = GFX_IMAGE_Resume(pngImage)) != GFX_IMAGE_STATUS_OK)
                        {
                            CAPPRES_PRINT_E(("Cannot GFX_IMAGE_Resume status=0x%X",status));
                        }
                        else
                        {
                            CAPPRES_PRINT_I(("Image decode sucess"));
                        }

                        if ((status = GFX_IMAGE_Destroy(pngImage)) != GFX_IMAGE_STATUS_OK)
                        {
                            CAPPRES_PRINT_E(("Cannot GFX_IMAGE_Destroy status=0x%X",status));
                        }
                    }
                }
            }
        }

        (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_horizontal_subt_display_mutex);
    }
#endif

    CAPPRES_PRINT_FN_EXIT("CAPPRES_DisplayHorizontalSubtBitmapPNGFunc");
}
/*---------------------------------------------------------------------------*/
void
CAPPRES_DisplayHorizontalSubtEndFunc( void*   display )
{
  CAPPRES_SUBT_TRACK_Player          aPlayer   = (CAPPRES_SUBT_TRACK_Player)display;
  SYSTEM_STATUS                    status    = CAPPRES_SUBT_TRACK_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DisplayHorizonSubtEndFunc");

  /* Checking the validity of Pointer parameter*/
  if(NULL == aPlayer)
  {
    CAPPRES_PRINT_E((" Parameter passed = NULL, Exiting the function"));
    return;
  }

  status = SYSTEMUTIL_THR_MutexLock (&cappres_horizontal_subt_display_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    /* Swap pages to display the new one */
    (void) aPlayer->display->pageSwapCurrent(aPlayer->display->displayContext,aPlayer->displayPageCurrent->clientPage, aPlayer->displayPageUnderConstruction->clientPage);
    /* Destroy the old one */
    /*CAPPRES_DisplayPageBitmapsDestroy(aPlayer,aPlayer->displayPageCurrent); */
    if(aPlayer->displayPageCurrent->clientPage)
    {
      (void) aPlayer->display->pageDestroy(aPlayer->display->displayContext,aPlayer->displayPageCurrent->clientPage);
      aPlayer->displayPageCurrent->clientPage = NULL;
    }

    /* Make the new one the current one */
    aPlayer->displayPageCurrent[0] = aPlayer->displayPageUnderConstruction[0];

    aPlayer->displayPageUnderConstruction->clientPage = 0;

  (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_horizontal_subt_display_mutex);
  }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_DisplayHorizontalSubtEndFunc");

  return;
}

SYSTEM_STATUS CAPPRES_HorizontalSubtOpenFontObject( void )
{
    SYSTEM_STATUS status = CAPPRES_SUBT_TRACK_STATUS_ERROR;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HorizontalSubtOpenFontObject");

    if (gCAPPRES_GFXFontInitialised)
    {
        CAPPRES_PRINT_W(("Entry CAPPRES_HorizontalSubtOpenFontObject Is already initlaised:[%d]",gCAPPRES_GFXFontInitialised));
        status = CAPPRES_SUBT_TRACK_STATUS_OK;
    }
#ifndef ENABLE_TTML_SUBTITLES
    else if (!SYSTEM_STATUS_IS_OK (CAPPRES_HorizontalSubtReadFontConfiguration ()))
    {
        CAPPRES_PRINT_E (("CAPPRES_HorizontalSubtReadFontConfiguration  Failure"));
    }
    else if (!SYSTEM_STATUS_IS_OK (CAPPRES_HorizontalSubtCreateFontObject()))
    {
        CAPPRES_PRINT_E (("CAPPRES_HorizontalSubtCreateFontObject Failure"));
        CAPPRES_HorizontalSubtDestroyFontObject ();
    }
    else if (!SYSTEM_STATUS_IS_OK (CAPPRES_HorizontalSubtCreateRendererTarget()))
    {
        CAPPRES_PRINT_E (("CAPPRES_HorizontalSubtCreateRendererTarget Failure"));
        CAPPRES_HorizontalSubtDestroyRendererTarget();
        CAPPRES_HorizontalSubtDestroyFontObject ();
    }
#endif
    else if (!SYSTEM_STATUS_IS_OK (CAPPRES_HORI_SUBT_CreateResource()))
    {
        CAPPRES_PRINT_E (("CAPPRES_HORI_SUBT_CreateResource FAILS "));
        CAPPRES_HorizontalSubtDestroyRendererTarget();
        CAPPRES_HorizontalSubtDestroyFontObject ();
    }
//#endif
    else
    {
        gCAPPRES_GFXFontInitialised = true;
            status = CAPPRES_SUBT_TRACK_STATUS_OK;
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HorizontalSubtOpenFontObject");

    return status;
}

SYSTEM_STATUS CAPPRES_HorizontalSubtCreateFontObject( void )
{
    SYSTEM_STATUS status    = CAPPRES_STATUS_ERROR;
#ifndef ENABLE_TTML_SUBTITLES
    int32_t nb_gfamilies    = 0;
    int32_t stylesNumber    = 0;
    uint8_t StyleIndex      = 0U;
    uint8_t FamilyIndex     = 0U;
    uint8_t ui8count        = 0U;
    GFX_FONT_Metrics        metrics;
#endif

    /*uint32_t FontSize = 0;
    GFX_FONT_BoundingBox font_box;*/

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HorizontalSubtCreateFontObject");

#ifndef ENABLE_TTML_SUBTITLES
    if (!SYSTEM_STATUS_IS_OK (GFX_FONT_Init()))
    {
        CAPPRES_PRINT_E (("GFX_FONT_Init Failure"));
    }
    else if (!SYSTEM_STATUS_IS_OK (GFX_FONT_LIST_Create(&gs_font_list)))
    {
        CAPPRES_PRINT_E (("GFX_FONT_LIST_Create Failure"));
    }
    else if (!SYSTEM_STATUS_IS_OK (GFX_FONT_LIST_AddFile(gs_font_list, gfont_file_path)))
    {
        CAPPRES_PRINT_E (("GFX_FONT_LIST_AddFile Failure"));
    }
    else if (!SYSTEM_STATUS_IS_OK (GFX_FONT_LIST_GetFamilies(gs_font_list, &gfamilies, &nb_gfamilies)))
    {
        CAPPRES_PRINT_E(("Cannot get gfamilies"));
    }
    else
    {
        if (nb_gfamilies > 0)
        {
            FamilyIndex = 0U;
            CAPPRES_PRINT_I(("familyname[%d]:[%s]", FamilyIndex, gfamilies[FamilyIndex]));

            if (!SYSTEM_STATUS_IS_OK (GFX_FONT_LIST_GetFamilyStyles (gs_font_list, gfamilies[FamilyIndex], &gstyles, &stylesNumber)))
            {
                CAPPRES_PRINT_E((" Cannot retrive family Styles"));
            }
            else if ( stylesNumber == 0)
            {
                CAPPRES_PRINT_E((" No Styles available in the file %s", gfont_file_path));
            }
            else
            {
                CAPPRES_PRINT_I((" familyname[%d]:[%s] stylesNumber:[%d]", FamilyIndex, gfamilies[FamilyIndex],stylesNumber));

                for (ui8count = 0U; ui8count < (uint8_t)stylesNumber; ui8count ++ )
                {
                    CAPPRES_PRINT_E(("supported styles[%d]:[%d]", ui8count, gstyles[ui8count]));
                    if (gstyles[ui8count] == GFX_FONT_StyleRegular)
                    {
                        StyleIndex = ui8count;
                        break;
                    }
                }
                if (!SYSTEM_STATUS_IS_OK ((GFX_FONT_Create(&gfontObject_StyleRegular, gs_font_list, gfamilies[FamilyIndex], gstyles[StyleIndex]))) )
                {
                    CAPPRES_PRINT_E((" Cannot  Create Font objects for family:[%s] with style:[%d]", gfamilies[FamilyIndex], gstyles[StyleIndex]));
                }
                else
                {
                    status = GFX_FONT_SetCharacterHeight (gfontObject_StyleRegular, (int32_t)(gFontHeight));
                    if (!SYSTEM_STATUS_IS_OK(status))
                    {
                        CAPPRES_PRINT_W((" Cannot SetCharacterHeight"));
                    }
                    status = GFX_FONT_SetCharacterWidth (gfontObject_StyleRegular, (int32_t)gFontWidth);
                    if (!SYSTEM_STATUS_IS_OK(status))
                    {
                        CAPPRES_PRINT_W(("Cannot SetCharacterWidth"));
                    }

                    status = GFX_FONT_GetMetrics(gfontObject_StyleRegular,&metrics);
                    if(!SYSTEM_STATUS_IS_OK(status))
                    {
                        CAPPRES_PRINT_W(("GFX_FONT_GetMetrics failed"));
                    }
                    else
                    {
                        gFontHeight = (uint32_t)(metrics.ascent) - (uint32_t)(metrics.descent);
                    }
                }
                status = CAPPRES_STATUS_OK;
            }
        }
        else
        {
            CAPPRES_PRINT_E(("No Font Family available in the file %s", gfont_file_path));
        }
    }
#endif
    CAPPRES_PRINT_FN_EXIT("CAPPRES_HorizontalSubtCreateFontObject");
    return status;
}


void CAPPRES_HorizontalSubtDestroyFontObject( void )
{

    CAPPRES_PRINT_FN_ENTRY(("CAPPRES_HorizontalSubtDestroyFontObject"));

#ifndef ENABLE_TTML_SUBTITLES
    if (gs_font_list != NULL)
    {
        if (gfontObject_StyleRegular!=NULL)
        {
            (void) GFX_FONT_Destroy (gfontObject_StyleRegular);
            gfontObject_StyleRegular = NULL;
        }

        if (gstyles!=NULL)
        {
        (void) GFX_FONT_LIST_ReleaseFamilyStyles (gs_font_list, gstyles);
            gstyles = NULL;
        }

        if (gfamilies!=NULL)
        {
        (void) GFX_FONT_LIST_ReleaseFamilies (gs_font_list, gfamilies);
            gfamilies= NULL;
        }

        (void) GFX_FONT_LIST_RemoveFile (gs_font_list, gfont_file_path);

        (void) GFX_FONT_LIST_Destroy (gs_font_list);
        gs_font_list = NULL;
    }

#if 0
    /* Flush the font library caches */
    (void) GFX_FONT_FlushCaches ();
#endif

    /* Terminate the library */
    (void) GFX_FONT_Term ();
#endif

}

SYSTEM_STATUS CAPPRES_HorizontalSubtCreateRendererTarget( void )
{
        SYSTEM_STATUS status = CAPPRES_STATUS_ERROR;
    CAPPRES_PRINT_FN_ENTRY(("CAPPRES_HorizontalSubtCreateRendererTarget"));

#ifndef ENABLE_TTML_SUBTITLES
    if (!SYSTEM_STATUS_IS_OK (GFX_FONT_RENDERER_Create(&gs_font_renderer)))
        {
        CAPPRES_PRINT_E(("GFX_FONT_RENDERER_Create Failure"));
        }
    else
    {
        gs_font_painter = GFX_PAINTER_Create (&status);
        if ((gs_font_painter != NULL) && (SYSTEM_STATUS_IS_OK(status)))
        {
            void* pTempPainterPointer = (void*)gs_font_painter;
            GFX_PAINTER_SetSpanSinkAntiAlias(gs_font_painter, true);

            if (!SYSTEM_STATUS_IS_OK (GFX_FONT_RENDERER_SetTarget(gs_font_renderer, (GFX_SPANSINK_SpanSink*) pTempPainterPointer,    -1, -1)))
            {
                CAPPRES_PRINT_E(("GFX_FONT_RENDERER_SetTarget Failure"));
            }
            else
            {
                status = CAPPRES_STATUS_OK;
            }
        }
    }
#endif

    return status;
}

void CAPPRES_HorizontalSubtDestroyRendererTarget( void )
{
#ifndef ENABLE_TTML_SUBTITLES
    if ( gs_font_renderer != NULL)
    {
        if (gs_font_painter)
        {
            (void) GFX_PAINTER_Destroy (gs_font_painter);
            gs_font_painter = NULL;
        }

        (void) GFX_FONT_RENDERER_Destroy (gs_font_renderer);
        gs_font_renderer = NULL;
    }
#endif
}


#ifndef ENABLE_TTML_SUBTITLES
SYSTEM_STATUS CAPPRES_HorizontalSubtReadFontConfiguration(void)
{
    SYSTEMCONFIG_HANDLE configHandle;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_ReadFontConfiguration");

    if (!SYSTEM_STATUS_IS_OK (SYSTEMCONFIG_OpenFile (CAPPRES_CONFIG_FILE_NAME, &configHandle)))
    {
        CAPPRES_PRINT_E (("Unable to Open the config file %s", CAPPRES_CONFIG_FILE_NAME));
        return CAPPRES_STATUS_ERROR;
    }
    else
    {
        if (!(SYSTEM_STATUS_IS_OK (SYSTEMCONFIG_GetStringValue (configHandle, HORIZONTAL_SUBT_FONT_CONFIG_SECTION_NAME, "FONT_FILE_PATH", &gStringLength, gfont_file_path))))
        {
            CAPPRES_PRINT_W (("Section - FONT_FILE_PATH (not found in config file %s)", CAPPRES_CONFIG_FILE_NAME));
            (void ) SYSTEMCONFIG_CloseFile (configHandle);
            return CAPPRES_STATUS_ERROR;
        }
        if (!(SYSTEM_STATUS_IS_OK (SYSTEMCONFIG_GetIntegerValue (configHandle, HORIZONTAL_SUBT_FONT_CONFIG_SECTION_NAME, "FONT_HEIGHT", &gFontHeight))))
        {
            CAPPRES_PRINT_W (("Section - FONT_HEIGHT (not found in config file %s)", CAPPRES_CONFIG_FILE_NAME));
            gFontHeight = DEFAULT_FONT_HEIGHT;
        }
        if (!(SYSTEM_STATUS_IS_OK (SYSTEMCONFIG_GetIntegerValue (configHandle, HORIZONTAL_SUBT_FONT_CONFIG_SECTION_NAME, "FONT_WIDTH", &gFontWidth))))
        {
            CAPPRES_PRINT_W (("Section - FONT_WIDTH (not found in config file %s)", CAPPRES_CONFIG_FILE_NAME));
            gFontWidth = DEFAULT_FONT_WIDTH;
        }
        if (!(SYSTEM_STATUS_IS_OK (SYSTEMCONFIG_GetIntegerValue (configHandle, HORIZONTAL_SUBT_FONT_CONFIG_SECTION_NAME, "BOTTOM_BOUNDRY", &gBottomBoundry))))
        {
            CAPPRES_PRINT_W (("Section - BOTTOM_BOUNDRY (not found in config file %s)", CAPPRES_CONFIG_FILE_NAME));
            gBottomBoundry = DEFAULT_BOTTOM_BOUNDRY;
        }
        if (!(SYSTEM_STATUS_IS_OK (SYSTEMCONFIG_GetIntegerValue (configHandle, HORIZONTAL_SUBT_FONT_CONFIG_SECTION_NAME, "VERTICAL_SPACE", (uint32_t*) &gFontVertSpace))))
        {
            CAPPRES_PRINT_W (("Section - VERTICAL_SPACE (not found in config file %s)", CAPPRES_CONFIG_FILE_NAME));
            gFontVertSpace = DEFAULT_FONT_VERT_GAP;
        }
        if (!(SYSTEM_STATUS_IS_OK (SYSTEMCONFIG_GetIntegerValue (configHandle, HORIZONTAL_SUBT_FONT_CONFIG_SECTION_NAME, "FONT_COLOR", &gFontColor))))
        {
            CAPPRES_PRINT_W (("Section - FONT_COLOR (not found in config file %s)", CAPPRES_CONFIG_FILE_NAME));
            gFontColor = DEFAULT_FONT_COLOR;
        }
        if (!(SYSTEM_STATUS_IS_OK (SYSTEMCONFIG_GetIntegerValue (configHandle, HORIZONTAL_SUBT_FONT_CONFIG_SECTION_NAME, "ALIGNMENT", &gHoriSubtAlignment ))))
        {
            CAPPRES_PRINT_W (("Section - ALIGNMENT (not found in config file %s)", CAPPRES_CONFIG_FILE_NAME));
            gHoriSubtAlignment = DEFAULT_ALIGNMENT;
        }
        if (!(SYSTEM_STATUS_IS_OK (SYSTEMCONFIG_GetIntegerValue (configHandle, HORIZONTAL_SUBT_FONT_CONFIG_SECTION_NAME, "BACKGROUND_COLOR", &gBackGroundColor))))
        {
            CAPPRES_PRINT_W (("Section - BACKGROUND_COLOR (not found in config file %s)", CAPPRES_CONFIG_FILE_NAME));
            gBackGroundColor = DEFAULT_FONT_BACKGROUNDCOLOR;
        }
        if (!(SYSTEM_STATUS_IS_OK (SYSTEMCONFIG_GetBooleanValue (configHandle, HORIZONTAL_SUBT_FONT_CONFIG_SECTION_NAME, "ADD_WHITESPACE", &gAddWhiteSpace))))
        {
            CAPPRES_PRINT_W (("Section - ADD_WHITESPACE (not found in config file %s)", CAPPRES_CONFIG_FILE_NAME));
            gAddWhiteSpace = false;
        }
        if (!(SYSTEM_STATUS_IS_OK (SYSTEMCONFIG_GetBooleanValue (configHandle, HORIZONTAL_SUBT_CONFIG_SECTION_NAME, "TTML_USE_SYSTEM_PTS", &gTtmlUseSystemPts))))
        {
            CAPPRES_PRINT_W (("Section - TTML_USE_SYSTEM_PTS (not found in config file %s)", CAPPRES_CONFIG_FILE_NAME));
            gTtmlUseSystemPts = true;
        }

        (void ) SYSTEMCONFIG_CloseFile (configHandle);
    }

    return CAPPRES_STATUS_OK;

}
#endif

void CAPPRES_HorizontalSubtCloseFontObject( void )
{

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HorizontalSubtCloseFontObject");

    if (!gCAPPRES_GFXFontInitialised)
    {
        CAPPRES_PRINT_W(("Entry CAPPRES_HorizontalSubtOpenFontObject Not initlaised:[%d]",gCAPPRES_GFXFontInitialised));
        return;
    }

    (void) CAPPRES_HORI_SUBT_DestroyResource();
    (void )CAPPRES_HorizontalSubtDestroyFontObject();
    (void )CAPPRES_HorizontalSubtDestroyRendererTarget();

     gCAPPRES_GFXFontInitialised = false;

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HorizontalSubtCloseFontObject");
    return;
}

