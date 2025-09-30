/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Netfront Opacity
*  File Name           :  netfrontopacity.c
*  Author              :  DeepjyotiS
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apitype.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"

#include "appmgr.h"
#include "davinciapi.h"
#include "api_dvci.h"


#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "NetFrontP.h"
#include "netappdef.h"
#include "netfunctdec.h"
#include "netfrontmemory.h"
#include "netfrontdialog.h"
#include "nfwavepeer.h"
#include "netfrontpanel.h"
#include "debughelper.h"
#include "netfrontdebug.h"
#include "nfopacity.h"

/* The Complete file is under feature diversity - SLIM_CONFIG_CSS_LEVEL_3_OPACITY */
#ifdef SLIM_CONFIG_CSS_LEVEL_3_OPACITY

#ifdef NF_DEBUG
   #define NF_DBG(params)        NF_OPACITY_DBG(params)
#else
   #define NF_DBG(params)
#endif



/* Defines */
#define SIDES_IN_TRAPEZIUM          (4)

/* Functions */

TPWSOffScreen NetFrontOpacity_OffScrWaveGetOffScreen(TAWSPane in_pane, slim_int in_width, slim_int in_height);

void NetFrontOpacity_OffScrWaveReleaseOffScreen(TPWSOffScreen in_offscreen);

void NetFrontOpacity_OffScrWaveDrawText(TPWSOffScreen in_offscreen, TAWSFont in_font,
                                        slim_char *in_s, slim_int in_len, slim_int in_charset,
                                        slim_int in_x, slim_int in_y, slim_int in_width,
                                        slim_int in_height, TColor in_color, slim_int in_mode);

void NetFrontOpacity_OffScrWaveFillRect(TPWSOffScreen in_offscreen, TRect *in_r, TColor in_color);

void NetFrontOpacity_OffScrWaveBitBlt(TPWSOffScreen in_offscreen,
                                      TWWWPixelMap *in_pixmap, TRect *in_r,
                                      slim_int in_src_x, slim_int in_src_y);

void NetFrontOpacity_OffScrWaveAlphaBlendOffScreens(TPWSOffScreen in_dest_offscreen,
                                                   TPWSOffScreen in_src_offscreen,
                                                   TRect *in_r, slim_int in_src_x,
                                                   slim_int in_src_y, slim_int in_alpha);

void NetFrontOpacity_OffScrWaveTilePixelMap(TPWSOffScreen in_offscreen,
                                            TWWWPixelMap *in_pixmap, TRect *in_r,
                                            slim_int in_pos_x, slim_int in_pos_y,
                                            slim_bool in_repeat_x, slim_bool in_repeat_y);

void NetFrontOpacity_OffScrWaveDrawBorder(TPWSOffScreen in_offscreen,
                                          TRect *in_outer_r, TRect *in_inner_r,
                                          TColor *in_color, slim_int *in_style);

void NetFrontOpacity_OffScrWaveGetClipRect(TPWSOffScreen in_offscreen, TRect *out_r);

void NetFrontOpacity_OffScrWaveSetClipRect(TPWSOffScreen in_offscreen, TRect *in_r);

void NetFrontOpacity_OffScrWaveDrawFocusOutline(TPWSOffScreen in_offscreen,
                                                TRect *in_r, slim_int in_size);

void NetFrontOpacity_OffScrWaveDrawSymbolMarker(TPWSOffScreen in_offscreen,
                                                TAWSFont in_font, slim_int in_symbol,
                                                TRect *in_r, TColor in_color);

void NetFrontOpacity_WaveAlphaBlendOffScreenToOnscreen(TAWSPane in_pane, TAWSDrawContext in_dc,
                                                 TPWSOffScreen in_offscreen, TRect *in_r, slim_int in_src_x,
                                                 slim_int in_src_y, slim_int in_alpha);


/* Internal functions */
static void DrawSquareSymbolMarker(DavinciCanvas *canvas, TRect *in_rect, TColor color_value);
static void DrawDiscSymbolMarker(DavinciCanvas *canvas, TRect *in_rect, TColor color_value);
static void DrawCircleSymbolMarker(DavinciCanvas *canvas, TRect *in_rect, TColor color_value);
static void DrawSolidBorderRect(DavinciCanvas *offscr_canvas, TRect *in_outer_r,
                                TRect *in_inner_r, TColor *in_color);

/* Global variables */
static DavinciCanvas *f_on_screen_canvas  = NULL;

static TPWSOffScreenInterface f_off_screen_interface = {
                                                NetFrontOpacity_OffScrWaveGetOffScreen,
                                                NetFrontOpacity_OffScrWaveReleaseOffScreen,
                                                NetFrontOpacity_OffScrWaveDrawText,
                                                NetFrontOpacity_OffScrWaveFillRect,
                                                NetFrontOpacity_OffScrWaveBitBlt,
                                                NetFrontOpacity_OffScrWaveAlphaBlendOffScreens,
                                                NetFrontOpacity_OffScrWaveTilePixelMap,
                                                NetFrontOpacity_OffScrWaveDrawBorder,
                                                NetFrontOpacity_OffScrWaveGetClipRect,
                                                NetFrontOpacity_OffScrWaveSetClipRect,
                                                NetFrontOpacity_OffScrWaveDrawFocusOutline,
                                                NetFrontOpacity_OffScrWaveDrawSymbolMarker
                                                };



void NetFrontOpacity_Initialize(NF_ENGINE_DATA_TYPE_EFront appEzFront)
{
    TPWSInterface *pws_if = NULL;
    TPWSEmbedInterface *embed_if = NULL;
    sEBL *iself = NULL;

    NF_ENTRY_DBG(("NetFrontOpacity_Initialize"));

    iself = slim_handle_lock(appEzFront);
    pws_if = &iself->fPWSInterface;
    embed_if = &iself->fEmbedIF;
    pws_if->fAlphaBlendOffScreenProc = NetFrontOpacity_WaveAlphaBlendOffScreenToOnscreen;

    TPWSGlobalContext_SetPWSInterface(iself->browserLib->fBrowser->fPlateGlobalContext,
                                      pws_if, embed_if, &f_off_screen_interface);

    f_on_screen_canvas = NetFrontWavePeer_GetOnScreenCanvas();
    if (f_on_screen_canvas == NULL)
    {
        NF_ERROR_DBG(("NetFrontOpacity_Initialize: f_on_screen_canvas is NULL"));
    }
    slim_handle_unlock(appEzFront);

    NF_DBG(("NetFrontOpacity_Initialize: Initialization done"));
    NF_EXIT_DBG(("NetFrontOpacity_Initialize"));
}

void NetFrontOpacity_Finalize(void)
{
    NF_ENTRY_DBG(("NetFrontOpacity_Finalize"));

    f_on_screen_canvas = NULL;

    NF_DBG(("NetFrontOpacity_Finalize: Finalize done"));
    NF_EXIT_DBG(("NetFrontOpacity_Finalize"));
}

TPWSOffScreen NetFrontOpacity_OffScrWaveGetOffScreen(TAWSPane in_pane, slim_int in_width, slim_int in_height)
{
    DavinciCanvas *return_canvas = NULL;
    STATUS status = ERROR;

    NF_ENTRY_DBG(("NetFrontOpacity_OffScrWaveGetOffScreen"));

    status  = APIDavinci_CreateCanvas((UBYTE *)"DYNAMIC_MEMORY", 0, 0, in_width, in_height, &return_canvas);
    if (status != OK)
    {
        NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveGetOffScreen: APIDavinci_CreateCanvas returned error [%d]",
                      status));
    }
    else
    {
       APIDavinci_SetClip(return_canvas, 0, 0, in_width, in_height);
    }

    NF_DBG(("NetFrontOpacity_OffScrWaveGetOffScreen: dynamic canvas [%p] for width [%d] and height [%d] created",
            return_canvas, in_width, in_height));
    NF_EXIT_DBG(("NetFrontOpacity_OffScrWaveGetOffScreen"));

    return (TPWSOffScreen) (return_canvas);
}

void NetFrontOpacity_OffScrWaveReleaseOffScreen(TPWSOffScreen in_offscreen)
{
    DavinciCanvas *canvas = (DavinciCanvas *)in_offscreen;
    STATUS status = ERROR;

    NF_ENTRY_DBG(("NetFrontOpacity_OffScrWaveReleaseOffScreen"));
    if (canvas != NULL)
    {
        status  = APIDavinci_DestroyCanvas(&canvas);
        if (status != OK)
        {
            NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveReleaseOffScreen: APIDavinci_DestroyCanvas returned error [%d]",
                          status));
        }
    }
    else
    {
        NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveReleaseOffScreen: Invalid Parameters"));
    }
    NF_EXIT_DBG(("NetFrontOpacity_OffScrWaveReleaseOffScreen"));
}

void NetFrontOpacity_OffScrWaveDrawText(TPWSOffScreen in_offscreen, TAWSFont in_font,
                                        slim_char *in_s, slim_int in_len, slim_int in_charset,
                                        slim_int in_x, slim_int in_y, slim_int in_width,
                                        slim_int in_height, TColor in_color, slim_int in_mode)
{
    DavinciCanvas *canvas = (DavinciCanvas *)in_offscreen;
    STATUS status = OK;
    TRect in_clip = {0};
    TRect existing_clip = {0};
    TFont font = WAVE_PWS_AWSFONT_TO_WAVEFONT(in_font);
    BOOLEAN is_present = FALSE;

    NF_ENTRY_DBG(("NetFrontOpacity_OffScrWaveDrawText"));

    in_clip.fX      = in_x;
    in_clip.fY      = in_y;
    in_clip.fWidth  = in_width;
    in_clip.fHeight = in_height;

    if ((canvas != NULL) && (in_s != NULL))
    {
        NF_PARAM_DBG(("NetFrontOpacity_OffScrWaveDrawText: in_offscreen [%p], in_s [%s], in_len [%d],"
                      "in_x [%d], in_y [%d], in_width [%d], in_height [%d], in_color [0x%x]",
                      in_offscreen, in_s, in_len, in_x, in_y, in_width, in_height));

        status = APIDavinci_GetClip(canvas, (LONG*) &existing_clip.fX, (LONG*) &existing_clip.fY,
                                    (LONG*) &existing_clip.fWidth, (LONG*) &existing_clip.fHeight, &is_present);

        NetFrontWavePeer_DrawText(canvas, in_x, in_y, in_s, in_len, in_color, font, (TRect*) &in_clip);

        if ((status == OK) && (is_present == TRUE))
        {
            status = APIDavinci_SetClip(canvas, existing_clip.fX, existing_clip.fY,
                                        existing_clip.fWidth, existing_clip.fHeight);
        }
    }
    else
    {
        NF_DBG(("NetFrontOpacity_OffScrWaveDrawText: Invalid Parameters"));
    }

    NF_EXIT_DBG(("NetFrontOpacity_OffScrWaveDrawText"));
}

void NetFrontOpacity_OffScrWaveFillRect(TPWSOffScreen in_offscreen, TRect *in_r, TColor in_color)
{
    STATUS status = ERROR;
    DavinciCanvas *offscr_canvas = (DavinciCanvas *)in_offscreen;

    NF_ENTRY_DBG(("NetFrontOpacity_OffScrWaveFillRect"));

    if ((in_r != NULL) && (offscr_canvas != NULL))
    {
        NF_PARAM_DBG(("NetFrontOpacity_OffScrWaveFillRect: Requested fill rect on canvas [%p]", offscr_canvas));
        NF_PARAM_DBG(("NetFrontOpacity_OffScrWaveFillRect: Color -> [0x%x],"
                      "Rect -> x [%d], y [%d], width [%d], height [%d]",
                      in_color, in_r->fX, in_r->fY, in_r->fWidth, in_r->fHeight));

        status = APIDavinci_SetBrushColorRGBA(offscr_canvas, in_color);
        if(IS_TRANSLUCENT_COLOR(in_color))
        {
            status |= APIDavinci_ShadeRect(offscr_canvas, in_r->fX, in_r->fY, in_r->fWidth, in_r->fHeight);
        }
        else
        {
            status |= APIDavinci_FillRect(offscr_canvas, in_r->fX, in_r->fY, in_r->fWidth, in_r->fHeight);

        }
    }
    else
    {
         NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveFillRect: Invalid Parameters"));
    }
    NF_DBG(("NetFrontOpacity_OffScrWaveFillRect: Returning status [%d]", status));
    NF_EXIT_DBG(("NetFrontOpacity_OffScrWaveFillRect"));
}

void NetFrontOpacity_OffScrWaveBitBlt(TPWSOffScreen in_offscreen, TWWWPixelMap *in_pixmap,
                                      TRect *in_r, slim_int in_src_x, slim_int in_src_y)
{
    STATUS  status = ERROR;
    DavinciCanvas *offscr_canvas = (DavinciCanvas *)in_offscreen;
    DavinciBlitParam src = {0};
    DavinciBlitParam dst = {0};
    DavinciBitmap bitmap_buf = {0};
    void *pixmap_data = NULL;
    void *outmask = NULL;
    void *pallete = NULL;

    NF_ENTRY_DBG(("NetFrontOpacity_OffScrWaveBitBlt"));

    if ((in_offscreen != NULL) && (in_pixmap != NULL) && (in_r != NULL))
    {
        NF_PARAM_DBG(("NetFrontOpacity_OffScrWaveBitBlt: Blit requested on canvas [%p] from pixmap structure [%p]",
                     in_offscreen, in_pixmap));
        NF_PARAM_DBG(("NetFrontOpacity_OffScrWaveBitBlt: Dst clip area -> x [%d], y [%d], width [%d], height [%d]",
                     in_r->fX, in_r->fY, in_r->fWidth, in_r->fHeight));
        NF_PARAM_DBG(("NetFrontOpacity_OffScrWaveBitBlt: Src -> x [%d], y [%d], width [%d], height [%d]",
                     in_src_x, in_src_y, in_pixmap->fWidth, in_pixmap->fHeight));

        pixmap_data = TWWWPixelMap_LockPixel(in_pixmap, &outmask, &pallete);

        src.x = in_src_x;
        src.y = in_src_y;
        src.width = in_pixmap->fWidth;
        src.height = in_pixmap->fHeight;
        src.buffer_type = DAVINCI_BUFFER_TYPE_BITMAP;
        src.blitMode = BLITMODE_TRANSPARENT_BLEND;
        src.blitParam = 1;

        bitmap_buf.buffer = pixmap_data;
        bitmap_buf.width = in_pixmap->fWidth;
        bitmap_buf.height = in_pixmap->fHeight;
        bitmap_buf.bytes_per_pixel = BYTE_PER_PIXEL;
        bitmap_buf.bytes_per_scanline = SCAN_LINE_ALIGN;

        src.memory_buffer.bitmap = &bitmap_buf;

        dst.x = in_r->fX;
        dst.y = in_r->fY;
        dst.width = in_r->fWidth;
        dst.height = in_r->fHeight;
        dst.buffer_type = DAVINCI_BUFFER_TYPE_CANVAS;
        dst.memory_buffer.canvas = offscr_canvas;
        dst.blitMode = BLITMODE_TRANSPARENT_BLEND;
        dst.blitParam = 1;

        status = APIDavinci_CopyPixels(&src, &dst);
        if (status != OK)
        {
            NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveBitBlt: APIDavinci_CopyPixels returned error [%d]", status));
        }
        TWWWPixelMap_UnlockPixel(in_pixmap);
    }
    else
    {
        NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveBitBlt: Invalid Parameters [%d]", status));
    }
    NF_DBG(("NetFrontOpacity_OffScrWaveBitBlt: Returning status [%d]", status));
    NF_EXIT_DBG(("NetFrontOpacity_OffScrWaveBitBlt"));
 }


void NetFrontOpacity_OffScrWaveAlphaBlendOffScreens(TPWSOffScreen in_dest_offscreen,
                                                    TPWSOffScreen in_src_offscreen,
                                                    TRect *in_r, slim_int in_src_x,
                                                    slim_int in_src_y, slim_int in_alpha)
{
    DavinciCanvas *dest_canvas = (DavinciCanvas *)in_dest_offscreen;
    DavinciCanvas *source_canvas = (DavinciCanvas *)in_src_offscreen;
    STATUS status = ERROR;

    NF_ENTRY_DBG(("NetFrontOpacity_OffScrWaveAlphaBlendOffScreens"));
    if ((dest_canvas != NULL) && (source_canvas != NULL) && (in_r != NULL))
    {
        NF_PARAM_DBG(("NetFrontOpacity_OffScrWaveAlphaBlendOffScreens: Requested -> src canvas [%p],"
                      "dst canvas [%p]", source_canvas, dest_canvas));

        NF_PARAM_DBG(("NetFrontOpacity_OffScrWaveAlphaBlendOffScreens: Dst clip area -> x [%d], y [%d],"
                      "width [%d], height [%d]", in_r->fX, in_r->fY, in_r->fWidth, in_r->fHeight));

        NF_PARAM_DBG(("NetFrontOpacity_OffScrWaveAlphaBlendOffScreens: Src -> x [%d], y [%d], alpha [%d]\n",
                      in_src_x, in_src_y, in_alpha));

        status = APIDavinci_Blit(dest_canvas, in_r->fX, in_r->fY, in_r->fX + in_r->fWidth, in_r->fY + in_r->fHeight,
                                 source_canvas, in_src_x, in_src_y, in_src_x + source_canvas->clipW,
                                 in_src_y + source_canvas->clipH, in_alpha, BLITMODE_ADJUST_ALPHA);
        if (status != OK)
        {
            NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveAlphaBlendOffScreens: APIDavinci_CopyPixels"
                          "returned error [%d]", status));
        }
    }
    else
    {
        NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveAlphaBlendOffScreens: Invalid Parameters [%d]", status));
    }
    NF_DBG(("NetFrontOpacity_OffScrWaveAlphaBlendOffScreens: Returning status [%d]", status));
    NF_EXIT_DBG(("NetFrontOpacity_OffScrWaveAlphaBlendOffScreens"));
}

/*** PS: This function implementation is taken from NF Engine ***/
void NetFrontOpacity_OffScrWaveTilePixelMap(TPWSOffScreen in_offscreen,
                                            TWWWPixelMap *in_pixmap, TRect *in_r,
                                            slim_int in_pos_x, slim_int in_pos_y,
                                            slim_bool in_repeat_x, slim_bool in_repeat_y)
{
    TRect r, rr;
    slim_int x_tail, y_tail;

    NF_ENTRY_DBG(("NetFrontOpacity_OffScrWaveTilePixelMap"));

    if (in_pixmap->fWidth == 0 || in_pixmap->fHeight == 0)
        return;
    if (in_repeat_x){
        if (in_pos_x >= 0)
            in_pos_x = SLIM_POSITIVE_MOD(in_pos_x, in_pixmap->fWidth);
        else
            in_pos_x = in_pixmap->fWidth - SLIM_POSITIVE_MOD(-in_pos_x, in_pixmap->fWidth);
        if (in_pos_x != 0)
            in_pos_x -= in_pixmap->fWidth;
    }
    if (in_repeat_y){
        if (in_pos_y >= 0)
            in_pos_y = SLIM_POSITIVE_MOD(in_pos_y, in_pixmap->fHeight);
        else
            in_pos_y = in_pixmap->fHeight - SLIM_POSITIVE_MOD(-in_pos_y, in_pixmap->fHeight);
        if (in_pos_y != 0)
            in_pos_y -= in_pixmap->fHeight;
    }
    r.fWidth = in_pixmap->fWidth; r.fHeight = in_pixmap->fHeight;
    x_tail = in_r->fX + in_r->fWidth; y_tail = in_r->fY + in_r->fHeight;
    for (r.fY = in_pos_y + in_r->fY; r.fY < y_tail; r.fY += r.fHeight){
        for (r.fX = in_pos_x + in_r->fX; r.fX < x_tail; r.fX += r.fWidth){
            TRect_IntersectRect(&r, in_r, &rr);
            /* Blit contents from pixmal to offscreen */
            NetFrontOpacity_OffScrWaveBitBlt(in_offscreen, in_pixmap, &rr, rr.fX - r.fX, rr.fY - r.fY);
            if (!in_repeat_x)
                break;
        }
        if (!in_repeat_y)
            break;
    }

    NF_EXIT_DBG(("NetFrontOpacity_OffScrWaveTilePixelMap"));
}

void NetFrontOpacity_OffScrWaveDrawBorder(TPWSOffScreen in_offscreen,
                                          TRect *in_outer_r, TRect *in_inner_r,
                                          TColor *in_color, slim_int *in_style)
{
    DavinciCanvas *offscr_canvas = (DavinciCanvas *)in_offscreen;

    NF_ENTRY_DBG(("NetFrontOpacity_OffScrWaveDrawBorder"));

    if ((offscr_canvas != NULL) && (in_outer_r != NULL) && (in_inner_r != NULL) &&
       (in_color != NULL) && (in_style != NULL))
    {
        NF_PARAM_DBG(("NetFrontOpacity_OffScrWaveDrawBorder: Outer rect -> x [%d], y [%d], width [%d], height [%d]",
                      in_outer_r->fX, in_outer_r->fY, in_outer_r->fWidth, in_outer_r->fHeight));
        NF_PARAM_DBG(("NetFrontOpacity_OffScrWaveDrawBorder: Inner rect -> x [%d], y [%d], width [%d], height [%d]",
                      in_inner_r->fX, in_inner_r->fY, in_inner_r->fWidth, in_inner_r->fHeight));

       /*  The following border styles are not supported for any side as of now:
        *  SLIM_STYLE_ENUM_NONE, SLIM_STYLE_ENUM_HIDDEN, SLIM_STYLE_ENUM_DOTTED
        *  SLIM_STYLE_ENUM_DASHED, SLIM_STYLE_ENUM_DOUBLE, SLIM_STYLE_ENUM_OUTSET
        *  SLIM_STYLE_ENUM_GROOVE, SLIM_STYLE_ENUM_RIDGE, SLIM_STYLE_ENUM_INSET
        */

        DrawSolidBorderRect(offscr_canvas, in_outer_r, in_inner_r, in_color);
    }
    else
    {
        NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveDrawBorder: Invalid Parameters"));
    }

    NF_EXIT_DBG(("NetFrontOpacity_OffScrWaveDrawBorder"));
}

static void DrawSolidBorderRect(DavinciCanvas *offscr_canvas, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color)
{
    STATUS  status = ERROR;

    LONG nPoints = SIDES_IN_TRAPEZIUM;
    LONG xPoints[SIDES_IN_TRAPEZIUM] = {0, 0, 0, 0};
    LONG yPoints[SIDES_IN_TRAPEZIUM] = {0, 0, 0, 0};

    ULONG color_top = *in_color;
    ULONG color_bottom = *(in_color + 2);
    ULONG color_left = *(in_color + 3);
    ULONG color_right = *(in_color + 1);

    NF_ENTRY_DBG(("DrawSolidBorderRect"));

    /* Draw Top */
    status = APIDavinci_SetBrushColorRGBA(offscr_canvas, color_top);
    if (status != OK)
    {
        NF_DBG(("DrawSolidBorderRect: APIDavinci_SetBrushColorRGBA returned error [%d]", status));
    }

    xPoints[0]= in_outer_r->fX;
    xPoints[1]= in_inner_r->fX;
    xPoints[2]= in_inner_r->fX + in_inner_r->fWidth;
    xPoints[3]= in_outer_r->fX + in_outer_r->fWidth;

    yPoints[0]= in_outer_r->fY;
    yPoints[1]= in_inner_r->fY;
    yPoints[2]= in_inner_r->fY;
    yPoints[3]= in_outer_r->fY;

    status = APIDavinci_DrawPolygon(offscr_canvas, nPoints, xPoints, yPoints);
    if (status != OK)
    {
        NF_DBG(("DrawSolidBorderRect: APIDavinci_DrawPolygon returned error [%d]", status));
    }

    /* Draw Right */
    status = APIDavinci_SetBrushColorRGBA(offscr_canvas, color_right);
    if (status != OK)
    {
        NF_DBG(("DrawSolidBorderRect: APIDavinci_SetBrushColorRGBA returned error [%d]", status));
    }

    xPoints[0]= in_outer_r->fX + in_outer_r->fWidth;
    xPoints[1]= in_inner_r->fX + in_inner_r->fWidth;
    xPoints[2]= in_inner_r->fX + in_inner_r->fWidth;
    xPoints[3]= in_outer_r->fX + in_outer_r->fWidth;

    yPoints[0]= in_outer_r->fY;
    yPoints[1]= in_inner_r->fY;
    yPoints[2]= in_inner_r->fY + in_inner_r->fHeight;
    yPoints[3]= in_outer_r->fY + in_outer_r->fHeight;

    status = APIDavinci_DrawPolygon(offscr_canvas, nPoints, xPoints, yPoints);
    if (status != OK)
    {
        NF_DBG(("DrawSolidBorderRect: APIDavinci_DrawPolygon returned error [%d]", status));
    }

    /* Draw Bottom */
    status = APIDavinci_SetBrushColorRGBA(offscr_canvas, color_bottom);
    if (status != OK)
    {
        NF_DBG(("DrawSolidBorderRect: APIDavinci_SetBrushColorRGBA returned error [%d]", status));
    }

    xPoints[0]= in_outer_r->fX;
    xPoints[1]= in_inner_r->fX;
    xPoints[2]= in_inner_r->fX + in_inner_r->fWidth;
    xPoints[3]= in_outer_r->fX + in_outer_r->fWidth;

    yPoints[0]= in_outer_r->fY + in_outer_r->fHeight;
    yPoints[1]= in_inner_r->fY + in_inner_r->fHeight;
    yPoints[2]= in_inner_r->fY + in_inner_r->fHeight;
    yPoints[3]= in_outer_r->fY + in_outer_r->fHeight;

    status = APIDavinci_DrawPolygon(offscr_canvas, nPoints, xPoints, yPoints);
    if (status != OK)
    {
        NF_DBG(("DrawSolidBorderRect: APIDavinci_DrawPolygon returned error [%d]", status));
    }

    /* Draw Left */
    status = APIDavinci_SetBrushColorRGBA(offscr_canvas, color_left);
    if (status != OK)
    {
        NF_DBG(("DrawSolidBorderRect: APIDavinci_SetBrushColorRGBA returned error [%d]", status));
    }

    xPoints[0]= in_outer_r->fX;
    xPoints[1]= in_inner_r->fX;
    xPoints[2]= in_inner_r->fX;
    xPoints[3]= in_outer_r->fX;

    yPoints[0]= in_outer_r->fY;
    yPoints[1]= in_inner_r->fY;
    yPoints[2]= in_inner_r->fY + in_inner_r->fHeight;
    yPoints[3]= in_outer_r->fY + in_outer_r->fHeight;

    status = APIDavinci_DrawPolygon(offscr_canvas, nPoints, xPoints, yPoints);
    if (status != OK)
    {
        NF_DBG(("DrawSolidBorderRect: APIDavinci_DrawPolygon returned error [%d]", status));
    }

    NF_EXIT_DBG(("DrawSolidBorderRect"));
}

void NetFrontOpacity_OffScrWaveGetClipRect(TPWSOffScreen in_offscreen, TRect *out_r)
{
    STATUS  status = ERROR;
    LONG x_val = 0;
    LONG y_val = 0;
    LONG width = 0;
    LONG height = 0;
    BOOLEAN is_present = FALSE;
    DavinciCanvas *offscr_canvas = (DavinciCanvas *)in_offscreen;

    NF_ENTRY_DBG(("NetFrontOpacity_OffScrWaveGetClipRect"));
    if ((out_r != NULL) && (offscr_canvas != NULL))
    {
        NF_PARAM_DBG(("NetFrontOpacity_OffScrWaveGetClipRect: Get clip requested for canvas [%p]", offscr_canvas));
        status = APIDavinci_GetClip(offscr_canvas, &x_val, &y_val, &width, &height, &is_present);
        if (status != OK)
        {
             NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveGetClipRect: APIDavinci_GetClip returned error [%d]", status));
        }
        else
        {
            if (is_present == FALSE)
            {
                out_r->fX = 0;
                out_r->fY = 0;
                out_r->fWidth = 0;
                out_r->fHeight = 0;
                NF_DBG(("NetFrontOpacity_OffScrWaveGetClipRect: No clip set previously"));
            }
            else
            {
                out_r->fX = x_val;
                out_r->fY = y_val;
                out_r->fWidth = width;
                out_r->fHeight = height;
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveGetClipRect: Invalid Parameters [%d]", status));
    }

    NF_DBG(("NetFrontOpacity_OffScrWaveGetClipRect: Clip area returned -> x [%d], y [%d],"
            "width [%d], height [%d]", out_r->fX, out_r->fY, out_r->fWidth, out_r->fHeight));

    NF_DBG(("NetFrontOpacity_OffScrWaveGetClipRect: Returning status [%d]", status));
    NF_EXIT_DBG(("NetFrontOpacity_OffScrWaveGetClipRect"));
}

void NetFrontOpacity_OffScrWaveSetClipRect(TPWSOffScreen in_offscreen, TRect *in_r)
{
    STATUS  status = ERROR;
    DavinciCanvas *offscr_canvas = (DavinciCanvas *)in_offscreen;

    NF_ENTRY_DBG(("NetFrontOpacity_OffScrWaveSetClipRect"));
    if ((in_r != NULL) && (offscr_canvas != NULL))
    {

        NF_PARAM_DBG(("NetFrontOpacity_OffScrWaveSetClipRect: Set clip requested for canvas [%p]", offscr_canvas));
        NF_PARAM_DBG(("NetFrontOpacity_OffScrWaveSetClipRect: Clip area -> x [%d], y [%d], width [%d], height [%d]",
                      in_r->fX, in_r->fY, in_r->fWidth, in_r->fHeight));

        status = APIDavinci_SetClip(offscr_canvas, in_r->fX, in_r->fY, in_r->fWidth, in_r->fHeight);
        if (status != OK)
        {
             NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveSetClipRect: APIDavinci_SetClip returned error [%d]", status));
        }
    }
    else
    {
        NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveSetClipRect: Invalid Parameters [%d]", status));
    }
    NF_DBG(("NetFrontOpacity_OffScrWaveSetClipRect: Returning status [%d]", status));
    NF_EXIT_DBG(("NetFrontOpacity_OffScrWaveSetClipRect"));
}


void NetFrontOpacity_OffScrWaveDrawFocusOutline(TPWSOffScreen in_offscreen, TRect *in_r, slim_int in_size)
{
    STATUS  status = ERROR;
    DavinciCanvas *offscr_canvas = (DavinciCanvas *)in_offscreen;
    TColor color_val = NETFRONT_FOCUS_OUTLINE_COLOR_ARGB;

    NF_ENTRY_DBG(("NetFrontOpacity_OffScrWaveDrawFocusOutline"));
    if ((in_r != NULL) && (offscr_canvas != NULL))
    {
        status = APIDavinci_SetLineWidth(offscr_canvas, in_size);
        if (status != OK)
        {
            NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveDrawFocusOutline: APIDavinci_SetLineWidth"
                          "returned error [%d]", status));
        }
        status = APIDavinci_SetGraphicColorRGBA(offscr_canvas, color_val);
        if (status != OK)
        {
            NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveDrawFocusOutline: APIDavinci_SetGraphicColorRGBA"
                          "returned error [%d]", status));
        }
        status = APIDavinci_DrawRect(offscr_canvas, in_r->fX - in_size, in_r->fY - in_size,
                                    (in_r->fWidth + (2 * in_size)), (in_r->fHeight + (2 * in_size)));
        if (status != OK)
        {
            NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveDrawFocusOutline: APIDavinci_DrawRect"
                          "returned error [%d]", status));
        }
    }
    else
    {
        NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveDrawFocusOutline: Invalid Parameters [%d]", status));
    }
    NF_DBG(("NetFrontOpacity_OffScrWaveDrawFocusOutline: Returning status [%d]", status));
    NF_EXIT_DBG(("NetFrontOpacity_OffScrWaveDrawFocusOutline"));
}


void NetFrontOpacity_OffScrWaveDrawSymbolMarker(TPWSOffScreen in_offscreen, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color)
{
    STATUS  status = ERROR;
    DavinciCanvas *offscr_canvas = (DavinciCanvas *)in_offscreen;

    NF_ENTRY_DBG(("NetFrontOpacity_OffScrWaveDrawSymbolMarker"));
    if ((in_r != NULL) && (offscr_canvas != NULL))
    {
        /* Decide the focus border color */
        switch(in_symbol)
        {
            case SLIM_STYLE_ENUM_DISC:
                NF_DBG(("NetFrontOpacity_OffScrWaveDrawSymbolMarker: Disc symbol marker"));
                DrawDiscSymbolMarker(offscr_canvas, in_r, in_color);
                break;

            case SLIM_STYLE_ENUM_CIRCLE:
                NF_DBG(("NetFrontOpacity_OffScrWaveDrawSymbolMarker: Circle symbol marker"));
                DrawCircleSymbolMarker(offscr_canvas, in_r, in_color);
                break;

            case SLIM_STYLE_ENUM_SQUARE:
                 NF_DBG(("NetFrontOpacity_OffScrWaveDrawSymbolMarker: Square symbol marker"));
                 DrawSquareSymbolMarker(offscr_canvas, in_r, in_color);
                 break;

            default:
                NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveDrawSymbolMarker: Invalid style parameter"));
                status = ERROR;
                break;
        }
    }
    else
    {
        NF_ERROR_DBG(("NetFrontOpacity_OffScrWaveDrawSymbolMarker: Invalid Parameters [%d]", status));
    }
    NF_DBG(("NetFrontOpacity_OffScrWaveDrawSymbolMarker: Returning status [%d]", status));
    NF_EXIT_DBG(("NetFrontOpacity_OffScrWaveDrawSymbolMarkerssss"));
}


static void DrawSquareSymbolMarker(DavinciCanvas *canvas, TRect *in_rect, TColor color_value)
{
    STATUS status = ERROR;

    NF_ENTRY_DBG(("DrawSquareSymbolMarker"));
    status = APIDavinci_SetBrushColorRGBA(canvas, color_value);
    if (status != OK)
    {
        NF_ERROR_DBG(("DrawSquareSymbolMarker: APIDavinci_SetBrushColorRGBA returned error [%d]", status));
    }
    status = APIDavinci_FillRect(canvas, in_rect->fX, in_rect->fY, in_rect->fWidth, in_rect->fHeight);
    if (status != OK)
    {
        NF_ERROR_DBG(("DrawSquareSymbolMarker: APIDavinci_FillRect returned error [%d]", status));
    }
    NF_EXIT_DBG(("DrawSquareSymbolMarker"));
}

static void DrawDiscSymbolMarker(DavinciCanvas *canvas, TRect *in_rect, TColor color_value)
{
    STATUS status = ERROR;
    LONG start_angle = 0;
    LONG arc_angle = 360;

    NF_ENTRY_DBG(("DrawDiscSymbolMarker"));
    status = APIDavinci_SetBrushColorRGBA(canvas, color_value);
    if (status != OK)
    {
        NF_ERROR_DBG(("DrawDiscSymbolMarker: APIDavinci_SetBrushColorRGBA returned error [%d]", status));
    }
    status = APIDavinci_FillArc(canvas, in_rect->fX, in_rect->fY, in_rect->fWidth,
                                in_rect->fHeight, start_angle, arc_angle);
    if (status != OK)
    {
        NF_ERROR_DBG(("DrawDiscSymbolMarker: APIDavinci_FillArc returned error [%d]", status));
    }
    NF_EXIT_DBG(("DrawDiscSymbolMarker"));
}

static void DrawCircleSymbolMarker(DavinciCanvas *canvas, TRect *in_rect, TColor color_value)
{
    STATUS status = ERROR;
    LONG start_angle = 0;
    LONG arc_angle = 360;

    NF_ENTRY_DBG(("DrawCircleSymbolMarker"));
    status = APIDavinci_SetGraphicColorRGBA(canvas, color_value);
    if (status != OK)
    {
        NF_ERROR_DBG(("DrawCircleSymbolMarker: APIDavinci_SetGraphicColorRGBA returned error [%d]", status));
    }
    status = APIDavinci_DrawArc(canvas, in_rect->fX, in_rect->fY, in_rect->fWidth,
                                in_rect->fHeight, start_angle, arc_angle);
    if (status != OK)
    {
        NF_ERROR_DBG(("DrawCircleSymbolMarker: APIDavinci_DrawArc returned error [%d]", status));
    }
    NF_EXIT_DBG(("DrawCircleSymbolMarker"));
}

void NetFrontOpacity_WaveAlphaBlendOffScreenToOnscreen(TAWSPane in_pane, TAWSDrawContext in_dc,
                                                       TPWSOffScreen in_offscreen, TRect *in_r,
                                                       slim_int in_src_x, slim_int in_src_y, slim_int in_alpha)
{
    STATUS status = ERROR;
    DavinciCanvas *canvas = (DavinciCanvas *)in_offscreen;

    NF_ENTRY_DBG(("NetFrontOpacity_WaveAlphaBlendOffScreenToOnscreen"));
    if((canvas != NULL) && (f_on_screen_canvas != NULL))
    {

       NF_PARAM_DBG(("NetFrontOpacity_WaveAlphaBlendOffScreenToOnscreen: Blitting  -> src canvas [%p],"
                     "dst canvas [%p]", canvas, f_on_screen_canvas));
       NF_PARAM_DBG(("NetFrontOpacity_WaveAlphaBlendOffScreenToOnscreen: Src -> x [%d], y [%d]", in_src_x, in_src_y));
       NF_PARAM_DBG(("NetFrontOpacity_WaveAlphaBlendOffScreenToOnscreen: Dest rect -> x [%d],"
                     "y [%d], width [%d], height [%d]", in_r->fX, in_r->fY, in_r->fWidth, in_r->fHeight));

       status = APIDavinci_Blit(f_on_screen_canvas, in_r->fX, in_r->fY,
                                in_r->fX + in_r->fWidth, in_r->fY + in_r->fHeight,
                                canvas,in_src_x, in_src_y, in_src_x + canvas->clipW,
                                in_src_y + canvas->clipH,
                                in_alpha, BLITMODE_ADJUST_ALPHA);

        NF_DBG(("NetFrontOpacity_WaveAlphaBlendOffScreenToOnscreen: Parameters to APIDavinci_Blit:"));
        NF_DBG(("Source: Canvas [%p], sx1 [%d], sy1 [%d], sx2 [%d], sy2 [%d]",
                canvas, in_src_x, in_src_y, in_src_x + canvas->clipW, in_src_y + canvas->clipH));
        NF_DBG(("Destination: Canvas [%p], dx1 [%d], dy1 [%d], dx2 [%d], dy2 [%d]",
        f_on_screen_canvas, in_r->fX, in_r->fY, in_r->fX + in_r->fWidth, in_r->fY + in_r->fHeight));

        if (status != OK)
        {
            NF_ERROR_DBG(("NetFrontOpacity_WaveAlphaBlendOffScreenToOnscreen: Invalid Parameters [%d]", status));
        }
    }
    else
    {
        NF_ERROR_DBG(("NetFrontOpacity_WaveAlphaBlendOffScreenToOnscreen: Invalid Parameters [%d]", status));
    }
    NF_DBG(("NetFrontOpacity_WaveAlphaBlendOffScreenToOnscreen: Returning status [%d]", status));
    NF_EXIT_DBG(("NetFrontOpacity_WaveAlphaBlendOffScreenToOnscreen"));
}

#endif  /* SLIM_CONFIG_CSS_LEVEL_3_OPACITY */

