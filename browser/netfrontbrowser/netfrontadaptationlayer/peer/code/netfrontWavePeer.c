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
*  Task/Module Name    :  Wave Peer
*  File Name           :  netfrontWavePeer.c
*  Author              :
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
#include "apiscrmn.h"


#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "NetFrontP.h"
#include "netappdef.h"
#include "netfunctdec.h"
#include "nfmem.h"
#include "netfrontdialog.h"
#include "nfwavepeer.h"
#include "netfrontpanel.h"
#include "debughelper.h"
#ifdef ENABLE_NF_TESTSUITE
#include "nftestsuite.h"
#endif /* ENABLE_NF_TESTSUITE */
#include "netfrontdebug.h"
#include "nfutil.h"

#ifdef NF_DEBUG
    #define NF_DBG(params)          NF_WAVEPEER_DBG(params)
#else
   #define NF_DBG(params)
#endif

#ifndef NF_GRAPHICS_CAPABILITY
    #define NF_GRAPHICS_CAPABILITY (WAVE_SCREEN_CAPS_DIRECTSCREEN | WAVE_SCREEN_CAPS_FRAMERECT | WAVE_SCREEN_CAPS_FILLARC)
#endif /*NF_GRAPHICS_CAPABILITY*/

#define NF_WAVE_SCREEN_XPOS     (0)
#define NF_WAVE_SCREEN_YPOS     (0)
#define NF_WAVE_SCREEN_WIDTH    (APIDavinci_GetCurrentOSDWidth())
/* Reduce 4 pixels from the actual OSD hieght which will be used by graphics for
   finger printing
   TODO: Change this configuration so that it can be obtained dynamically
   instead of hardcoding */
#define NF_WAVE_SCREEN_HEIGHT   (APIDavinci_GetCurrentOSDHeight() - 4)

#define NF_SYSTEM_FONT_ID       NETFRONT_DEFAULT_SYSTEM_FONT_INDEX
#define NF_CACHED_FONT_MAX          (50)
#define NF_SAFE_CANVAS_MARGINE      (20)

#define MAX_FONT_NAME_LEN           (256)
#define NF_MAX_UCS_CONVERSION_BUF_LEN (512)

#define GET_FONT(f)                 ((f == NF_SYSTEM_FONT_ID)?((ULONG)f_SystemFont):(f))

#define DOUBLE_CODE_ASCII_VALUE         0x22
#define FONT_NAME_NULL                  "NULL"
#define NUM_OF_BYTES_FOR_CHARACTER_SET  1

typedef struct _CACHED_FONT_INFO
{
    UBYTE       name[MAX_FONT_NAME_LEN];
    TFontStyle  style;
    slim_int    charset;
    slim_int    max_width;
    DavinciFont *df;
}CACHED_FONT_INFO;

#ifdef PERFORMANCE_TEST
#define PERFORMANCE_LOG_START(x)    do{ \
                                        ULONG t1 = 0, t2 = 0; \
                                        APIGetOSTime(&t1);\

#define PERFORMANCE_LOG_END(x, y)       if (start > 0) \
                                        { \
                                            APIGetOSTime(&t2); \
                                            y += (t2-t1); \
                                            NF_PRF_DBG((x" - %ld. Total=%ld", \
                                                (t2-t1), y)); \
                                        } \
                                      }while(0);
#else
#define PERFORMANCE_LOG_START(x)
#define PERFORMANCE_LOG_END(x, y)
#endif /* PERFORMANCE_TEST */

/*static function list*/
static STATUS GraphicsInitializeWithNormalCanvas(RECT_AREA  static_menu_area);
#ifdef FEATURE_OVERLAY_APP
static STATUS GraphicsInitializeWithVirtualCanvas(RECT_AREA static_menu_area);
static STATUS CreateVirtualOnScreenCanvas(USHORT x_start, USHORT y_start, USHORT width, USHORT height,DavinciCanvas **canvas );
static STATUS CreateVirtualOffScreenCanvas(USHORT x_start, USHORT y_start, USHORT width, USHORT height,DavinciCanvas **canvas );
#endif /* FEATURE_OVERLAY_APP */
static STATUS CreateOffScreenCanvas(USHORT x_start, USHORT y_start, USHORT width, USHORT height,DavinciCanvas **canvas );
static STATUS CreateOnScreenCanvas(USHORT x_start, USHORT y_start, USHORT width, USHORT height,DavinciCanvas **canvas );
static STATUS SetSystemFont(void);
static void    GetCharSet(slim_int in_charset, ULONG* out_charset);
static void    GetFontStyle(TFontStyle* in_style, ULONG* out_style);
static void    FreeFontNameList(FONT_NAME_LIST* list);
static void    GetFontNameList(slim_char* name, FONT_NAME_LIST** name_list);
static void AddFontToList(_in_ DavinciFont *df, _in_ TFontStyle* style,
    _in_ slim_char* name, _in_ slim_int in_charset);
static void FreeFontList(void);
static BOOLEAN IsFontExist(_in_ UBYTE *fname, _in_out_ ULONG *fid,
    _in_ TFontStyle* style, _in_ slim_int charset);
static BOOLEAN CompareFontName(_in_ UBYTE *cachedFontName, _in_ UBYTE *fname);

static USHORT GetBufferLengthAfterConversion(slim_int charset, slim_char *in_text,
                                             slim_int in_len);

static BOOLEAN ConvertRawString(slim_int incharset, slim_char *in_text, slim_int in_len,
                                UBYTE *disp_buf, USHORT *max_str_len);

slim_int GetCharSetFromFont(slim_int in_font);

static STATUS CreateFontFamily (slim_char *in_fontfamily, ULONG *font_id, TFontStyle *in_fontstyle,
                        FONT_NAME_LIST **font_name_list, slim_int in_charset, BOOLEAN *send_req);
static CACHED_FONT_INFO* GetFontInfo(slim_int in_font);
static STATUS CreateExactMatchFont(FONT_NAME_LIST *in_font_name_list, ULONG font_style,
                        ULONG point_size, ULONG font_encoding, DavinciFont **out_dv_font);

static DavinciCanvas *f_on_screen_canvas  = NULL;
static DavinciCanvas *f_off_screen_canvas = NULL;
static DavinciFont *f_SystemFont  = NULL;
static ULONG f_osd_lock_count     = 0;
static USHORT f_topOfStack        = 0;
static CACHED_FONT_INFO *f_cachedFontStack[NF_CACHED_FONT_MAX];
static USHORT f_ucs_conversion_buf[NF_MAX_UCS_CONVERSION_BUF_LEN + 1] = {0};



#ifdef PERFORMANCE_TEST
static ULONG f_total_blit = 0;
static ULONG f_total_fill_rect = 0;
static ULONG f_total_copy_area = 0;
static ULONG f_total_get_text_width = 0;
static ULONG f_total_draw_text = 0;
static ULONG f_total_get_font_info = 0;
static ULONG f_total_find_font = 0;
static ULONG f_total_graphics_initialize = 0;
static ULONG f_total_graphics_finalize = 0;
static ULONG f_total_get_pixel_map_type = 0;
static ULONG f_total_get_graphics_caps = 0;
static ULONG f_total_lock_screen = 0;
static ULONG f_total_unlock_screen = 0;
static ULONG f_total_fill_arc = 0;
static ULONG f_total_fill_polygon = 0;
static ULONG f_total_inval_rect = 0;
static ULONG f_total_lock_unlock_pixel_map = 0;
static ULONG f_total_frame_arc = 0;
static ULONG f_total_frame_polygon = 0;
static ULONG f_total_frame_rect = 0;
static ULONG f_total_draw_line = 0;
static ULONG f_total_draw_screen_text = 0;
static ULONG f_total_forget_font = 0;
static ULONG f_total_reduce_color = 0;
static ULONG f_total_get_pixel = 0;
extern ULONG start;
#endif

extern void waveClearBuffer(TScreenContext in_screen, TRect *in_rect, TColor in_color);
extern void pixelmapCopyAreaPeer(TWWWPixelMap *in_pixelmap, TRect *in_rect, slim_int in_dx, slim_int in_dy);

/*******************************************************************************
 *  waveGraphicsInitializePeer()
 *    This function is called when creating the screen context specified for \e in_screen.
 *    The initialization process for drawing to the screen is presumed to be executed.
 *    If initialization fails, a drawing process for this screen context is not called.
 *
 * brief    Initializes screen
 *
 * param[in]   in_screen
 *                    Screen context
 *
 * return    Type
 *
 * ret   slim_false
 *             Failed
 * ret   slim_true
 *             Succeeded
 *
 *
 ********************************************************************************/
slim_bool waveGraphicsInitializePeer(TScreenContext in_screen)
{

    STATUS    status           = ERROR;
    slim_bool ret              = slim_false;
    RECT_AREA static_menu_area = {0};


    NF_ENTRY_DBG(("waveGraphicsInitializePeer"));
    NF_PARAM_DBG(("waveGraphicsInitializePeer: in_screen[%d]", in_screen));
    PERFORMANCE_LOG_START ("waveGraphicsInitializePeer");

    NetfrontPanel_GetStaticMenuArea(&static_menu_area);
#ifdef FEATURE_OVERLAY_APP
    if (TRUE == Netfront_IsOverlayApp())
    {
        status = GraphicsInitializeWithVirtualCanvas(static_menu_area);
    }
    else
    {
        status = GraphicsInitializeWithNormalCanvas(static_menu_area);
    }

#else
    status = GraphicsInitializeWithNormalCanvas(static_menu_area);
#endif /*FEATURE_OVERLAY_APP*/

    if (OK == status)
    {
      SetSystemFont();
      ret = slim_true;
    }
    else
    {
        NF_ERROR_DBG(("waveGraphicsInitializePeer: Unable to initialize wave peer"));
    }

    PERFORMANCE_LOG_END("waveGraphicsInitializePeer",
                         f_total_graphics_initialize);
    NF_EXIT_DBG(("waveGraphicsInitializePeer"));
    return ret;
}

/*******************************************************************************
 *  waveGraphicsFinalizePeer()
 *    This function is called when discarding the screen context specified for \e in_screen.
 *    After this function is called, a drawing function for this screen context is not called.
 *
 * brief    Finalizes screen
 *
 * param[in]   in_screen
 *                    Screen context
 *
 * return    void
 *
 *
 ******************************************************************************/
void waveGraphicsFinalizePeer(TScreenContext in_screen)
{

    NF_ENTRY_DBG(("waveGraphicsFinalizePeer"));
    NF_PARAM_DBG(("waveGraphicsFinalizePeer: in_screen[%d]", in_screen));
    PERFORMANCE_LOG_START ("waveGraphicsFinalizePeer");
    if(f_SystemFont != NULL)
    {
       APIDavinci_DestroyFont(&f_SystemFont);
       f_SystemFont = NULL;
    }

    if (f_osd_lock_count > 0)
    {
        while(f_osd_lock_count >0)
        {
            APIDavinci_OnscreenUnlock();
            f_osd_lock_count--;
        }
        f_osd_lock_count = 0;
    }

    FreeFontList();
    if (f_on_screen_canvas != NULL)
    {
        APIDavinci_DestroyCanvas(&f_on_screen_canvas);
    }

    if (f_off_screen_canvas != NULL)
    {
        APIDavinci_DestroyCanvas(&f_off_screen_canvas);
    }

    PERFORMANCE_LOG_END("waveGraphicsFinalizePeer", f_total_graphics_finalize);
    NF_EXIT_DBG(("waveGraphicsFinalizePeer"));
}

/******************************************************************************
 *
 *  waveGetPixelMapTypePeer()
 *
 * brief    TBD
 *
 * param[in]    in_context
 *                    description for this param
 * param[out]   out_type
 *                    description for this param
 * param[out]   out_type_alpha
 *                    description for this param
 *
 * return    void
 *
 *
 *****************************************************************************/
void waveGetPixelMapTypePeer(void *in_context, slim_int *out_type,
                             slim_int *out_type_alpha)
{
    NF_ENTRY_DBG (("waveGetPixelMapTypePeer"));
    NF_PARAM_DBG(("waveGetPixelMapTypePeer: in_context[%d]", in_context));
    PERFORMANCE_LOG_START ("waveGetPixelMapTypePeer");

    *out_type = NETFRONT_PIXELMAP_TYPE;
    *out_type_alpha = NETFRONT_PIXELMAP_TYPE_ALPHA;

    PERFORMANCE_LOG_END("waveGetPixelMapTypePeer", f_total_get_pixel_map_type);
    NF_EXIT_DBG(("waveGetPixelMapTypePeer"));

}

/******************************************************************************
 *
 *  waveGetGraphicsCapsPeer()
 *    This function is called to get the screen width, height, number of bytes per pixel, drawing capability, etc.
 *    when creating the screen context specified for \e in_screen.
 *    When the getting of information fails, a drawing function will not be called for this screen context before
 *    \ref waveGraphicsFinalize() is called.
 *    The value stored in \ref out_caps when this function is called can be ignored.
 *
 * brief    Gets screen drawing capability information
 *
 * param[in]    in_screen
 *                    Screen context
 * param[out]   out_caps
 *                    Pointer to \ref TGraphicsCaps structure where capability
 *                    information of screen is returned
 *
 * return    void
 *
 *
 ******************************************************************************/
void waveGetGraphicsCapsPeer(TScreenContext in_screen, TGraphicsCaps *out_caps)
{
    RECT_AREA static_menu_area = {0};
    RECT_AREA content_area = {0};

    NF_ENTRY_DBG(("waveGetGraphicsCapsPeer"));
    NF_PARAM_DBG(("waveGetGraphicsCapsPeer: in_screen[%d]", in_screen));
    PERFORMANCE_LOG_START ("waveGetGraphicsCapsPeer");

    NetfrontPanel_GetContentBrowserArea(&content_area);
    if (out_caps != slim_nil)
    {
        memset(out_caps, 0, sizeof(TGraphicsCaps));
        NetfrontPanel_GetStaticMenuArea(&static_menu_area);
        /* window's geometry */
        out_caps->fFlag          = NF_GRAPHICS_CAPABILITY ;
        out_caps->fWidth         = content_area.width;
        out_caps->fHeight        = content_area.height;
        out_caps->fBytesPerPixel = BYTE_PER_PIXEL;

        out_caps->fBuffer        = NULL;
        out_caps->fRowBytes      = 0 ;
        out_caps->fScanLineAlign = SCAN_LINE_ALIGN;

        /* We donot have a cursor */
        out_caps->fCursorWidth  = 0;
        out_caps->fCursorHeight = 0;
    }
    else
    {
        NF_ERROR_DBG (("out_caps is null"));
    }

    PERFORMANCE_LOG_END("waveGetGraphicsCapsPeer", f_total_get_graphics_caps);
    NF_EXIT_DBG(("waveGetGraphicsCapsPeer"));
}

/******************************************************************************
 *
 *  waveBitBltPeer()
 *    This function transfers a bitmap in memory held in WAVE to the rectangle specified for in_rect in the
 *    drawing buffer.
 *
 *
 *
 * param[in]   in_screen
 *                    Screen context
 * param[in]   in_src_x
 *                    Upper left x coordinate (coordinate on source bitmap) of source rectangle \n
 *                    0<= in_src_x < in_bitmapwidth
 * param[in]   in_src_y
 *                    Upper left y coordinate (coordinate on source bitmap) of source rectangle \n
 *                    0<= in_src_y < in_bitmapheight
 * param[in]   in_bitmap
 *                    Pointer to source bitmap
 * param[in]   in_mask
 *                    Pointer to mask data of source bitmap
 * param[in]   in_bitmapwidth
 *                    Width of source bitmap (> 0)(pixels)
 * param[in]   in_bitmapheight
 *                    Height of source bitmap (> 0)(pixels)
 * param[in]   in_rect
 *                    Pointer to target rectangle
 *                    - (\e in_rect->fX, \e in_rect->fY) and (\e in_rect->fX + \e in_rect->fWidth,
 *                    - \e in_rect->fY + \e in_rect->fHeight) must be coordinates on screen.
 *
 * return    Nothing
 *
 *
 ******************************************************************************/
void waveBitBltPeer(TScreenContext in_screen, slim_int in_src_x, slim_int in_src_y,
                    void *in_bitmap, void *in_mask,
                    slim_int in_bitmapwidth, slim_int in_bitmapheight,
                    TRect *in_rect)
{
    STATUS  status = ERROR;
    DavinciBlitParam src = {0};
    DavinciBlitParam dst = {0};
    DavinciBitmap bitmap_buf = {0};



    NF_ENTRY_DBG(("waveBitBltPeer"));
    NF_PARAM_DBG(("waveBitBltPeer: in_screen[%d] in_src_x[%d] in_src_y[%d] "
        "in_bitmapwidth[%d] in_bitmapheight[%d] Rect[%d:%d:%d:%d]",
        in_screen, in_src_x, in_src_y, in_bitmapwidth, in_bitmapheight,
        (in_rect)?(in_rect->fX):-1, (in_rect)?(in_rect->fY):-1,
        (in_rect)?(in_rect->fWidth):-1, (in_rect)?(in_rect->fHeight):-1));
    PERFORMANCE_LOG_START ("waveBitBltPeer");

    if ((NULL != f_on_screen_canvas) && (NULL != in_rect))
    {
        src.x = in_src_x;
        src.y = in_src_y;
        src.width = in_rect->fWidth;
        src.height = in_rect->fHeight;

#ifdef STB_EXT_PIXMAP
        src.buffer_type = DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM;
#else
        src.buffer_type = DAVINCI_BUFFER_TYPE_BITMAP;
#endif /* STB_EXT_PIXMAP */
        src.blitMode = BLITMODE_TRANSPARENT_BLEND;
        src.blitParam = 1;

        bitmap_buf.buffer = in_bitmap;
        bitmap_buf.width = in_bitmapwidth;
        bitmap_buf.height = in_bitmapheight;
        bitmap_buf.bytes_per_pixel = BYTE_PER_PIXEL;
        bitmap_buf.bytes_per_scanline = SCAN_LINE_ALIGN;

        src.memory_buffer.bitmap = &bitmap_buf;

        dst.x = in_rect->fX;
        dst.y = in_rect->fY;
        dst.width = in_rect->fWidth;
        dst.height = in_rect->fHeight;
        dst.buffer_type = DAVINCI_BUFFER_TYPE_CANVAS;
        dst.memory_buffer.canvas = f_on_screen_canvas;
        dst.blitMode = BLITMODE_TRANSPARENT_BLEND;
        dst.blitParam = 1;

        status =  APIDavinci_CopyPixels(&src, &dst);
    }
    else
    {
        NF_ERROR_DBG(("f_on_screen_canvas is null"));
    }
    PERFORMANCE_LOG_END("waveBitBltPeer", f_total_blit);

    if (status != OK)
    {
        NF_DBG(("waveBitBltPeer: APIDavinci_CopyPixels returned error - status = %d ", status));
    }
    NF_EXIT_DBG(("waveBitBltPeer"));
}

/******************************************************************************
 *
 *  waveStretchBltPeer()
 *    This function performs the scaling operations of a bitmap in memory held in WAVE to the scaled rectangle specified
 *    from the bitmap to the buffer.
 *
 * param[in]   in_screen
 *                    Screen context
 * param[in]   in_clip
 *                    Pointer to the clip rectangle of the portion of the image
 *                    which should be visible on screen
 * param[in]   in_mask
 *                    Pointer to mask data of source bitmap
 * param[in]   in_bitmapwidth
 *                    Width of source bitmap (> 0)(pixels)
 * param[in]   in_bitmapheight
 *                    Height of source bitmap (> 0)(pixels)
 * param[in]   in_rect
 *                    Pointer to the scaled rectangle to which the bitmap has to be scaled on the screen and display,
 *                    these coordinates are based on the HTML pages as reference.
 * return     Nothing
 *
 ******************************************************************************/

void waveStretchBltPeer(TScreenContext in_screen, TRect *in_rect, void *in_bitmap, void *in_mask,
                        slim_int in_bitmapwidth, slim_int in_bitmapheight, TRect *in_clip)
{
    STATUS  status = ERROR;
    DavinciBlitParam src = {0};
    DavinciBlitParam dst = {0};
    DavinciBitmap bitmap_buf = {0};

    NF_ENTRY_DBG(("waveStretchBltPeer"));
    NF_PARAM_DBG(("waveStretchBltPeer: in_screen[%d]"
        "in_bitmapwidth[%d] in_bitmapheight[%d] Rect[%d:%d:%d:%d]",
        in_screen, in_bitmapwidth, in_bitmapheight,
        (in_rect)?(in_rect->fX):-1, (in_rect)?(in_rect->fY):-1,
        (in_rect)?(in_rect->fWidth):-1, (in_rect)?(in_rect->fHeight):-1));

    PERFORMANCE_LOG_START ("waveStretchBltPeer");
    if ((NULL != f_on_screen_canvas) && (NULL != in_rect))
    {
        /* As clarified from Netfront Engine if both in_rect and in_clip are same then use the bitmap dimensions
           pointer to input/source rectangle is same as bitmap dimensions if clipping is not done
           so coordinates are same as bitmap dimensions */
        src.x = 0;
        src.y = 0;
        src.width = in_bitmapwidth;
        src.height = in_bitmapheight;

#ifdef STB_EXT_PIXMAP
        src.buffer_type = DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM;
#else
        src.buffer_type = DAVINCI_BUFFER_TYPE_BITMAP;
#endif /* STB_EXT_PIXMAP */
        src.blitMode = BLITMODE_TRANSPARENT_BLEND;
        src.blitParam = 1;

        bitmap_buf.buffer = in_bitmap;
        bitmap_buf.width = in_bitmapwidth;
        bitmap_buf.height = in_bitmapheight;
        bitmap_buf.bytes_per_pixel = BYTE_PER_PIXEL;
        bitmap_buf.bytes_per_scanline = SCAN_LINE_ALIGN;

        src.memory_buffer.bitmap = &bitmap_buf;

        dst.x = in_rect->fX;
        dst.y = in_rect->fY;
        dst.width = in_rect->fWidth;
        dst.height = in_rect->fHeight;
        dst.buffer_type = DAVINCI_BUFFER_TYPE_CANVAS;
        dst.memory_buffer.canvas = f_on_screen_canvas;
        dst.blitMode = BLITMODE_TRANSPARENT_BLEND;
        dst.blitParam = 1;

        status =  APIDavinci_CopyPixels(&src, &dst);
        NF_DBG(("waveStretchBltPeer: APIDavinci_CopyPixels - status = %0x ", status));
    }
    else
    {
        NF_ERROR_DBG(("waveStretchBltPeer: f_on_screen_canvas is null"));
    }

    PERFORMANCE_LOG_END("waveStretchBltPeer", f_total_blit);
    if (status != OK)
    {
        NF_ERROR_DBG(("waveStretchBltPeer: APIDavinci_CopyPixels returned error - status = %0x ", status));
    }
    NF_EXIT_DBG(("waveStretchBltPeer"));

}

/******************************************************************************
 *
 *  waveFindFontPeer()
 *
 *    This function searches for a font. \n
 *    It searches for the font that most matches the specified \e in_charset, \e in_fontfamily, and \e in_style, and
 *    returns the font ID if the font is available. Even if there is no font that matches the specified conditions,
 *    an alternate font should be returned. \n
 *    It is desirable that a font that perfectly matches the conditions specified in \e in_charset and
 *    \e in_style->\ref fSize is returned. Other conditions that are not supported by the target system can be
 *    ignored. For example, even if italic is specified as the font style, the normal style can be used. \n
 *    Multiple font families separated by "," may be specified for \e in_fontfamily. In this case, the priority of the
 *    leading font family is the highest and that of the last font family is the lowest. Font families to be
 *    specified for \e in_fontfamily are "serif", "sans-serif", and "monospace", etc. If no font family is
 *    specified, \ref slim_nil is specified for \e in_fontfamily. \n
 *    The number 0 of the font IDs is reserved by WAVE as the system font. The system font corresponding
 *    to the font ID number 0 should be provided immediately after system start. Getting the information of
 *    the font with font ID 0 and drawing using the font must be executable before this function is called.
 *
 *
 *
 * param[in]   in_screen
 *                    Screen context
 * param[in]   in_fontfamily
 *                    Font family of font to search (C string) \n
 *                    If slim_nil is specified, default font family is used.
 * param[in]   in_fontstyle
 *                    Pointer to font style information
 * param[in]   in_charset
 *                    Charset of font \n
 *                    Charset to be specified depends on target system.
 *
 * return    slim_int
 *
 * ret   >=0
 *             Font ID (0 indicates system font)
 *
 *
 ******************************************************************************/
slim_int waveFindFontPeer(TScreenContext in_screen, slim_char *in_fontfamily,
                          TFontStyle *in_fontstyle, slim_int in_charset)
{
    STATUS      status              = ERROR;
    ULONG       font_style               = 0;
    ULONG       font_encoding            = 0;
    ULONG       fid                 = NF_SYSTEM_FONT_ID;
    FONT_NAME_LIST* font_name_list  = NULL;
    DavinciFont *dv_font = NULL;
    BOOLEAN     send_req = FALSE;

    NF_ENTRY_DBG(("waveFindFontPeer"));
    NF_PARAM_DBG(("waveFindFontPeer: in_screen[%d] in_fontfamily[%s] "
        "fFontSize[%d] in_charset[%d]", in_screen, in_fontfamily,
        (in_fontstyle)?in_fontstyle->fFontSize:-1, in_charset));
    PERFORMANCE_LOG_START("waveFindFontPeer");

    CreateFontFamily(in_fontfamily, &fid, in_fontstyle, &font_name_list, in_charset, &send_req);

    if (TRUE == send_req)
    {
        if ((in_fontstyle != NULL) && (font_name_list != NULL))
        {
            GetFontStyle(in_fontstyle, &font_style);
            GetCharSet(in_charset, &font_encoding);

            if(NETFRONT_FONT_EXACT_MATCH == TRUE)
            {
                status = CreateExactMatchFont(font_name_list,
                            font_style,
                            in_fontstyle->fFontSize,
                            font_encoding,
                            &dv_font);
            }
            else
            {
                status = APIDavinci_CreateFontEx(font_name_list,
                            font_style,
                            in_fontstyle->fFontSize,
                            font_encoding,
                            &dv_font);
            }
            FreeFontNameList(font_name_list);
        }
        if (status == OK && NULL != dv_font)
        {
            if(in_fontfamily == NULL)
            {
                AddFontToList(dv_font, in_fontstyle, (slim_char *)FONT_NAME_NULL, in_charset);
            }
            else
            {
                AddFontToList(dv_font, in_fontstyle, in_fontfamily, in_charset);
            }
            fid = (ULONG)dv_font;
        }
        else
        {
            fid = (ULONG)GET_FONT(fid);
            NF_ERROR_DBG (("Unable to add font in the list"));
        }
    }

    PERFORMANCE_LOG_END("waveFindFontPeer", f_total_find_font);
    NF_EXIT_DBG(("waveFindFontPeer"));
    return fid;
}

/******************************************************************************
 *
 *  waveGetFontInfoPeer()
 *    This function returns information of the font specified for \e in_font to \e out_metrics. \n
 *    The ascent and descent of a font, the height (ascent + descent), and the maximum and minimum width
 *    of characters in a font are returned in dots to \e out_metrics. \n
 *    Ascent is the height above the baseline of font, and descent is height below the baseline.
 *
 *
 *
 * param[in]    in_screen
 *                    Screen context
 * param[in]    in_font
 *                    Font ID
 * param[out]   out_metrics
 *                    Pointer to \ref TFontMetrics structure where font information is returned
 *
 * return    void
 *
 *
 ******************************************************************************/

void waveGetFontInfoPeer(TScreenContext in_screen, slim_int in_font,
                         TFontMetrics *out_metrics)
{

    DavinciFont *df = NULL;
    CACHED_FONT_INFO *font_info = slim_nil;

    /* At the time of retrieving Font Metrics width is not available as of now
       from Graphics,
       So,assumption is "W" is the max width character in English character set,
       Now,all languages are using English character set only, so width of "W"
       will be set as max width.
       In future if any other character set support come need to modify this.
    */
    UBYTE string[2] = "W";
    LONG width = 0;
    STATUS status = ERROR;

    NF_ENTRY_DBG(("waveGetFontInfoPeer"));
    NF_PARAM_DBG(("waveGetFontInfoPeer: in_screen[%d] in_font[%d]", in_screen, in_font));
    PERFORMANCE_LOG_START ("waveGetFontInfoPeer");

    if (out_metrics != NULL)
    {
        memset(out_metrics, 0, sizeof(TFontMetrics));
        df = (DavinciFont*)GET_FONT(in_font);
        if(df)
        {
            out_metrics->fAscent   = (slim_int) df->metrics.ascent;
            out_metrics->fDescent  = (slim_int)df->metrics.descent;
            out_metrics->fHeight   = (slim_int)df->metrics.ascent + df->metrics.descent;

            font_info = GetFontInfo(in_font);
            if ((font_info != slim_nil) && (font_info->max_width != 0))
            {
                out_metrics->fMaxWidth = font_info->max_width;
            }
            else
            {
                status = APIDavinci_FontStringWidth(df, string, &width);
                if (status == OK)
                {
                    out_metrics->fMaxWidth = width;
                }
                else
                {
                    NF_ERROR_DBG(("Unable to get font string info,assume maxwidth "
                        "is equal to max height"));
                    out_metrics->fMaxWidth = out_metrics->fHeight;
                }

                if (font_info)
                {
                    font_info->max_width = out_metrics->fMaxWidth;
                }
            }
        }
    }
    else
    {
        NF_ERROR_DBG (("out_metrics is null"));
    }
    PERFORMANCE_LOG_END("waveGetFontInfoPeer", f_total_get_font_info);
    NF_EXIT_DBG(("waveGetFontInfoPeer"));
}

/******************************************************************************
 *
 *  waveLockScreenPeer()
 *
 *    This function suspends the reflection of the contents of the drawing buffer to the actual screen.\n
 *    The reflection to the actual screen such as CRT and LCD is resumed by \ref waveUnlockScreenPeer()
 *    call.
 *    This function is used together with \ref waveUnlockScreenPeer(). For \e in_hint of these two functions, the
 *    factor of the lock process is specified. These functions can be called in a nested fashion with different
 *    factors. Usually, the drawing result is reflected to the screen when the "number of lock - number of
 *    unlock = 0". \n
 *    Values set for \e in_hint and their factors are as follows:
 *    - \ref WAVE_LOCK_SCREEN_PAINT
 *    - \ref WAVE_LOCK_SCREEN_UPDATE
 *    - \ref WAVE_LOCK_SCREEN_PROGRESS
 *
 *
 *
 * param[in]   in_context
 *                    Screen context
 * param[in]   in_hint
 *                    Factor of lock process occurrence
 *                    - \ref WAVE_LOCK_SCREEN_PAINT Lock before drawing by normal drawing event
 *                    - \ref WAVE_LOCK_SCREEN_UPDATE Lock before drawing by immediate drawing event
 *                    - \ref WAVE_LOCK_SCREEN_PROGRESS Lock before application progress execution
 *
 * return    void
 *
 *
 ******************************************************************************/

void waveLockScreenPeer(TScreenContext in_screen, slim_int in_hint)
{
    STATUS status = ERROR;
    USHORT timeout = 0;
    NF_ENTRY_DBG(("waveLockScreenPeer"));
    NF_PARAM_DBG(("waveLockScreenPeer: in_screen[%d] in_hint[%d]", in_screen, in_hint));
    PERFORMANCE_LOG_START ("waveLockScreenPeer");
    if (f_on_screen_canvas != NULL)
    {
        status = APIDavinci_OnscreenLock (timeout);
        if (status == OK)
        {
            f_osd_lock_count++;
            NF_DBG (("Screen lock successful"));
        }
        else
        {
            NF_ERROR_DBG (("Error in screen lock"));
        }
    }
    PERFORMANCE_LOG_END("waveLockScreenPeer", f_total_lock_screen);
    NF_EXIT_DBG(("waveLockScreenPeer"));
}

/*******************************************************************************
 *  waveLockScreenPeer()
 *
 *    This function suspends the reflection of the contents of the drawing buffer to the actual screen.\n
 *    The reflection to the actual screen such as CRT and LCD is resumed by \ref waveUnlockScreenPeer()
 *    call.
 *    This function is used together with \ref waveUnlockScreenPeer(). For \e in_hint of these two functions, the
 *    factor of the lock process is specified. These functions can be called in a nested fashion with different
 *    factors. Usually, the drawing result is reflected to the screen when the "number of lock - number of
 *    unlock = 0". \n
 *    Values set for \e in_hint and their factors are as follows:
 *    - \ref WAVE_LOCK_SCREEN_PAINT
 *    - \ref WAVE_LOCK_SCREEN_UPDATE
 *    - \ref WAVE_LOCK_SCREEN_PROGRESS
 *
 *
 *
 * param[in]   in_context
 *                    Screen context
 * param[in]   in_hint
 *                    Factor of lock process occurrence
 *                    - \ref WAVE_LOCK_SCREEN_PAINT Lock before drawing by normal drawing event
 *                    - \ref WAVE_LOCK_SCREEN_UPDATE Lock before drawing by immediate drawing event
 *                    - \ref WAVE_LOCK_SCREEN_PROGRESS Lock before application progress execution
 *
 * return    void
 *
 *
 ******************************************************************************/
void waveUnlockScreenPeer(TScreenContext in_screen, slim_int in_hint)
{
    STATUS status = ERROR;

    NF_ENTRY_DBG(("waveUnlockScreenPeer"));
    NF_PARAM_DBG(("waveUnlockScreenPeer: in_screen[%d] in_hint[%d]", in_screen, in_hint));
    PERFORMANCE_LOG_START ("waveUnlockScreenPeer");
    if (f_on_screen_canvas != NULL)
    {
        status = APIDavinci_OnscreenUnlock ();
        if (status == OK)
        {
            /* Keep this implementation for saftey purpose if NetFront does not
               clear all the locks, Adaptation layer can still take care of it */
            f_osd_lock_count--;
        }
        else
        {
            NF_ERROR_DBG (("Error in screen Unlock"));
        }
    }
    PERFORMANCE_LOG_END("waveUnlockScreenPeer", f_total_unlock_screen);
    NF_EXIT_DBG(("waveUnlockScreenPeer"));
}


/******************************************************************************

 *  waveFillRectPeer()
 *
 *    The rectangle specified for \e in_rect in the drawing buffer is filled with the color specified for \e in_color. \n
 *    Since the clipping process is executed inside WAVE in advance, a clipping process with this function is
 *    unnecessary. \n
 *    This function is called only on screens (\ref TScreen) initialized for the DIRECT drawing method. \n
 *
 * brief    Fills rectangle
 *
 * param[in]   in_screen
 *                    Screen context
 * param[in]   in_rect
 *                    Pointer to rectangle to draw
 * param[in]   in_color
 *                    Color for filling (32-bit color)
 *
 * return    void
 *
 *
 ******************************************************************************/
void waveFillRectPeer(TScreenContext in_screen, TRect *in_rect,
                      TColor in_color)
{

    STATUS status = ERROR;

    NF_ENTRY_DBG(("waveFillRectPeer"));
    NF_PARAM_DBG(("waveFillRectPeer: in_screen[%d] in_rect[%d:%d:%d:%d] in_color[0X%08x]",
        in_screen, (in_rect)?(in_rect->fX):-1, (in_rect)?(in_rect->fY):-1,
        (in_rect)?(in_rect->fWidth):-1,(in_rect)?(in_rect->fHeight):-1, in_color));
    PERFORMANCE_LOG_START ("waveFillRectPeer");

    if ((NULL != f_on_screen_canvas) && (NULL != in_rect))
    {
        status = APIDavinci_SetBrushColorRGBA( f_on_screen_canvas, in_color );

        /* Translucent color - non opaque and not completely transparent
           Alpha value should range from 0x01 to 0xFE */
        if (IS_TRANSLUCENT_COLOR(in_color))
        {
            /* Shade rect blends the alpha value on the OSD which creates the
               effect of a tranlucent color drawn on top of the existing
               content */
            status |= APIDavinci_ShadeRect(f_on_screen_canvas, in_rect->fX, in_rect->fY,
                        in_rect->fWidth, in_rect->fHeight);
        }
        else
        {
            /* Fill rect fill the complete are will the given color */
            status |= APIDavinci_FillRect(f_on_screen_canvas, in_rect->fX, in_rect->fY,
                        in_rect->fWidth, in_rect->fHeight);
        }
#ifdef ENABLE_NF_TESTSUITE
        NFTESTSUITE_WriteRectInfo(in_rect, in_color);
#endif /* ENABLE_NF_TESTSUITE */
    }
    else
    {
        NF_ERROR_DBG(("f_on_screen_canvas is null "));
    }

    PERFORMANCE_LOG_END("waveFillRectPeer", f_total_fill_arc);
    NF_EXIT_DBG(("waveFillRectPeer"));
}

/******************************************************************************
 *
 *  waveCopyAreaPeer()
 *
 *    This function copies a bitmap in the rectangular area specified for \e in_rect in the drawing buffer.
 *
 *   Copies content in rectangular area of drawing buffer
 *
 * param[in]   in_screen
 *                    Screen context
 * param[in]   in_rect
 *                    Pointer to rectangle to copy (rectangle surrounding copy source and destination)
 * param[in]   in_dx
 *                    Amount of movement in horizontal direction
 * param[in]   in_dy
 *                    Amount of movement in vertical direction
 *
 * return    void
 *
 *
 ******************************************************************************/
void waveCopyAreaPeer(TScreenContext in_screen, TRect *in_rect,
                      slim_int in_dx, slim_int in_dy)
{
    STATUS status = ERROR;

    /* destination rectangle co-ordinate  */
    slim_int dx1 = 0;
    slim_int dy1 = 0;
    slim_int dx2 = 0;
    slim_int dy2 = 0;

    /* source recatangle co-ordinate */
    slim_int sx1 = 0;
    slim_int sy1 = 0;
    slim_int sx2 = 0;
    slim_int sy2 = 0;

    NF_ENTRY_DBG(("waveCopyAreaPeer"));
    NF_PARAM_DBG(("waveCopyAreaPeer: in_screen[%d] in_rect[%d:%d:%d:%d] in_dx[%d] in_dy[%d]",
        in_screen,(in_rect)?(in_rect->fX):-1, (in_rect)?(in_rect->fY):-1,
        (in_rect)?(in_rect->fWidth):-1,(in_rect)?(in_rect->fHeight):-1, in_dx, in_dy));
    PERFORMANCE_LOG_START ("waveCopyAreaPeer");

    if ((f_on_screen_canvas != NULL) && (NULL != in_rect))
    {
        NF_DBG(("waveCopyAreaPeer: Rect[%d:%d:%d:%d] in_dx[%d] in_dy[%d]",
        in_rect->fX, in_rect->fY, in_rect->fWidth, in_rect->fHeight, in_dx, in_dy));
        dx1 = in_rect->fX;
        dy1 = in_rect->fY;
        dx2 = in_rect->fX + in_rect->fWidth;
        dy2 = in_rect->fY + in_rect->fHeight;

        sx1 = in_rect->fX;
        sy1 = in_rect->fY;
        sx2 = in_rect->fX + in_rect->fWidth;
        sy2 = in_rect->fY + in_rect->fHeight;

        if(in_dx > 0)
        {
            dx1 += in_dx;
            sx2 -= in_dx;
        }
        else if (in_dx < 0)
        {
            dx2 += in_dx;
            sx1 -= in_dx;
        }
        else if(in_dy > 0)
        {
            dy1 += in_dy;
            sy2 -= in_dy;
        }
        else if (in_dy < 0)
        {
            dy2 += in_dy;
            sy1 -= in_dy;
        }

        status = APIDavinci_Blit (f_on_screen_canvas, dx1, dy1, dx2, dy2,
                                  f_on_screen_canvas, sx1, sy1, sx2, sy2,
                                  0, BLITMODE_NO_TRANSPARENT);
    }
    else
    {
        NF_ERROR_DBG(("Invalid parameter Rect[%p] Canvas[%p]",in_rect,
                            f_on_screen_canvas));
    }

    PERFORMANCE_LOG_END("waveCopyAreaPeer", f_total_copy_area);
    NF_EXIT_DBG(("waveCopyAreaPeer"));

}

/*******************************************************************************
 *  waveFillArcPeer()
 *
 *    This function fills the inside of an arc. \n
 *    It fills the inside of the area surrounded by the arc from \e in_angle_from to \e in_angle_relative of the ellipse
 *    inscribed in \e in_rect and the two straight lines from the centroid of the arc.
 *    Drawing is not allowed outside of the clipping rectangle specified for \e in_clip.
 *    This function is called only on screens (TScreen) initialized for the DIRECT drawing method.
 *    If this function is not implemented in WAVE Peer, alternative functions provided in WAVE can be used.
 *    When this function is implemented, WAVE_SCREEN_CAPS_FILLARC should be set for fFlag of the
 *    TGraphicsCaps structure in the target screen context. Note that if this flag is not set, this function is
 *    not called.
 *
 *
 *
 * param[in]   in_screen
 *                    Screen context
 * param[in]   in_rect
 *                    Pointer to rectangle circumscribing arc to draw
 * param[in]   in_angle_from
 *                    Angle from which drawing starts (0–360)
 * param[in]   in_angle_relative
 *                    Angle at which drawing ends (angle relative to start angle)
 * param[in]   in_clip
 *                    Pointer to clipping rectangle
 * param[in]   in_color
 *                    Drawing color (32-bit color)
 *
 * return    void
 *
 *
 ******************************************************************************/
void waveFillArcPeer(TScreenContext in_screen, TRect *in_rect,
                     slim_int in_angle_from, slim_int in_angle_relative,
                     TRect *in_clip, TColor in_color)
{

    STATUS status = ERROR;
    NF_ENTRY_DBG(("waveFillArcPeer"));
    NF_PARAM_DBG(("waveFillArcPeer:in_screen[%d] in_rect[%d:%d:%d:%d] in_angle_from[%d] in_angle_relative[%d]"
                  "in_clip[%d:%d:%d:%d], in_color[0X%08X]",
                  in_screen,(in_rect)?(in_rect->fX):-1, (in_rect)?(in_rect->fY):-1,
                  (in_rect)?(in_rect->fWidth):-1,(in_rect)?(in_rect->fHeight):-1,
                  in_angle_from,in_angle_relative,(in_clip)?(in_clip->fX):-1,
                  (in_clip)?(in_clip->fY):-1,(in_clip)?(in_clip->fWidth):-1,
                  (in_clip)?(in_clip->fHeight):-1,in_color));
    PERFORMANCE_LOG_START ("waveFillArcPeer");

    if ((f_on_screen_canvas != NULL) && (in_rect != NULL) && (in_clip != NULL))
    {

        status  = APIDavinci_SetBrushColorRGBA( f_on_screen_canvas, in_color );
        status |= APIDavinci_SetClip(f_on_screen_canvas, in_clip->fX,in_clip->fY, in_clip->fWidth, in_clip->fHeight);
        status |= APIDavinci_FillArc(f_on_screen_canvas, in_rect->fX,in_rect->fY,in_rect->fWidth,in_rect->fHeight, in_angle_from, in_angle_relative);
        status |= APIDavinci_ResetClipArea(f_on_screen_canvas);
    }
    else
    {
        NF_ERROR_DBG(("f_on_screen_canvas is null"));
    }
#ifdef ENABLE_NF_TESTSUITE
    NFTESTSUITE_WriteArcInfo(in_rect, in_angle_from, in_angle_relative);
#endif /*ENABLE_NF_TESTSUITE*/
    PERFORMANCE_LOG_END("waveFillArcPeer", f_total_fill_arc);
    NF_EXIT_DBG(("waveFillArcPeer"));
}


/******************************************************************************
 *
 *  waveGetTextWidthPeer()
 *
 *    Full description for this function
 *    You may use a multiline description here
 *
 *
 *
 * param[in,out]   in_screen
 *                    Screen context
 * param[in,out]   in_text
 *                    Character string (substring)
 * param[in,out]   in_len
 *                    Length of in_text (>=0) (bytes)
 * param[in,out]   in_font
 *                    Font ID
 *
 * return    slim_int
 *
 * ret   0
 *             Error
 * ret   >0
 *             String width (pixels)
 *
 *
******************************************************************************/
slim_int waveGetTextWidthPeer(TScreenContext in_screen, slim_char *in_text,
                              slim_int in_len, slim_int in_font)
{
    LONG width = 0;
    STATUS status = ERROR ;
    DavinciFont *df = NULL;
    UBYTE *disp_buf = NULL;
    USHORT max_str_len = 0;
    slim_int charset = NETFRONT_CHAR_SET;

    PERFORMANCE_LOG_START("waveGetTextWidthPeer");

    if ((in_len >0) && (f_on_screen_canvas != NULL))
    {
        charset = GetCharSetFromFont(in_font);
        max_str_len = GetBufferLengthAfterConversion(charset,in_text, in_len);
        if (max_str_len != 0)
        {
            disp_buf = NetfrontMemory_Malloc(max_str_len);
            if (disp_buf != NULL)
            {
                memset(disp_buf, 0, max_str_len);
                if (ConvertRawString(charset,in_text, in_len, disp_buf, &max_str_len) == TRUE)
                {
                    df = (DavinciFont*)GET_FONT(in_font);
                    status = APIDavinci_FontStringWidth(df, disp_buf, &width);
                    NF_DBG(("waveGetTextWidthPeer: APIDavinci_FontStringWidth: width[%d] status[0x%x]", width, status));
                }
                else
                {
                    NF_ERROR_DBG(("waveGetTextWidthPeer: Error in String Conversion "));
                }
                NetfrontMemory_Free(disp_buf);
            }
            else
            {
                NF_ERROR_DBG(("waveGetTextWidthPeer: Unable to alloc mem of size [%d]", max_str_len));
            }
        }
        else
        {
            NF_ERROR_DBG(("waveGetTextWidthPeer: String conversion resulted in 0 size "));
        }
    }
    else
    {
        NF_ERROR_DBG(("waveGetTextWidthPeer: Invalid Input in_len[%d] canvas[%p]", in_len, f_on_screen_canvas));
    }

    PERFORMANCE_LOG_END("waveGetTextWidthPeer", f_total_get_text_width);
    NF_EXIT_DBG(("waveGetTextWidthPeer"));
    return width;
}


/******************************************************************************
*
*  waveDrawTextPeer()
*
*    This function draws a string at a specified position in the drawing buffer.
*
*
*
* param[in,out]   in_screen
*                    Screen context
* param[in,out]   in_x
*                    Left x coordinate of string \n
*                    Negative number can be specified
* param[in,out]   in_y
*                    y coordinate of ascender line of string \n
*                    Negative number can be specified
* param[in,out]   in_text
*                    String to draw (substring)
* param[in,out]   in_len
*                    Length of in_text (>=0) (bytes)
* param[in,out]   in_color
*                    Drawing color (32-bit color)
* param[in,out]   in_font
*                    Font ID of font to use
* param[in,out]   in_clip
*                    Pointer to clipping rectangle \n
*                    (in_clip->fX, in_clip->fY) and (in_clip->fX + in_clip->fWidth, \n
*                    in_clip->fY + in_clip->fHeight) must be coordinates on screen.
*
* return    void
*
*
******************************************************************************/
void waveDrawTextPeer(TScreenContext in_screen, slim_int in_x, slim_int in_y,
                      slim_char *in_text, slim_int in_len, TColor in_color,
                      slim_int in_font, TRect *in_clip)
{

    NF_ENTRY_DBG(("waveDrawTextPeer:"));

    NF_PARAM_DBG(("waveDrawTextPeer:in_screen[%d] in_x[%d] in_y[%d] "
                  "in_len[%d] in_color[0X%08X] in_font[%d] Clip[%d:%d:%d:%d]",
                  in_screen,in_x, in_y,in_len,in_color,in_font,
                  (in_clip)?in_clip->fX:-1,(in_clip)?in_clip->fY:-1,
                  (in_clip)?in_clip->fWidth:-1,(in_clip)?in_clip->fHeight:-1));

    if ((f_on_screen_canvas != NULL) && (in_text != NULL) && (in_clip != NULL))
    {

        NetFrontWavePeer_DrawText(f_on_screen_canvas, in_x, in_y, in_text, in_len,
                                  in_color, in_font, in_clip);
    }

    NF_EXIT_DBG(("waveDrawTextPeer"));
}


void NetFrontWavePeer_DrawText(DavinciCanvas* dest_canvas, slim_int in_x, slim_int in_y,
                               slim_char *in_text, slim_int in_len, TColor in_color,
                               slim_int in_font, TRect *in_clip)
{
    STATUS status = OK;
    UBYTE *disp_buf = NULL;
    DavinciFont *df = NULL;
    USHORT max_str_len = 0;
    slim_int charset = NETFRONT_CHAR_SET;

    NF_PRINT_TEXT("NetFrontWavePeer_DrawText: Input", in_text, in_len);

    PERFORMANCE_LOG_START("NetFrontWavePeer_DrawText");

    if (in_len >0)
    {
        charset = GetCharSetFromFont(in_font);
        max_str_len = GetBufferLengthAfterConversion(charset, in_text, in_len);
        if (max_str_len != 0)
        {
            disp_buf = NetfrontMemory_Malloc(max_str_len);
            if (disp_buf != NULL)
            {
                memset(disp_buf, 0, max_str_len);
                if (ConvertRawString(charset, in_text, in_len, disp_buf, &max_str_len) == TRUE)
                {
                    df = (DavinciFont*)GET_FONT(in_font);
                    status = APIDavinci_SetFont(dest_canvas, df);

                    status |= APIDavinci_SetTextColorRGBA(dest_canvas, in_color);
                    status |= APIDavinci_SetClip(dest_canvas, in_clip->fX ,
                                                 in_clip->fY, in_clip->fWidth, in_clip->fHeight);

                    status |= APIDavinci_DrawText(dest_canvas, disp_buf, in_x, in_y);
                    status |= APIDavinci_ResetClipArea(dest_canvas);
#ifdef ENABLE_NF_TESTSUITE
                    NFTESTSUITE_WriteTextInfo(in_x, in_y, in_text, in_len, in_color, charset, df, in_clip);
#endif /*ENABLE_NF_TESTSUITE*/
                }
                else
                {
                    NF_ERROR_DBG(("NetFrontWavePeer_DrawText: Error in String Conversion "));
                }
                NetfrontMemory_Free(disp_buf);
            }
            else
            {
                NF_ERROR_DBG(("NetFrontWavePeer_DrawText: Unable to alloc mem of size [%d]", max_str_len));
            }
        }
        else
        {
            NF_ERROR_DBG(("NetFrontWavePeer_DrawText: String conversion resulted in 0 size "));
        }
    }
    else
    {
        NF_ERROR_DBG(("NetFrontWavePeer_DrawText: Invalid Input in_len [%d]", in_len));
    }

    PERFORMANCE_LOG_END("NetFrontWavePeer_DrawText", f_total_draw_text);
    NF_EXIT_DBG(("NetFrontWavePeer_DrawText"));
}

/******************************************************************************
 *
 *  pixelmapCopyAreaPeer()
 *
 *    TBD
 *
 *
 * \param[in]   in_pixelmap
 *                    TBD
 * \param[in]   in_rect
 *                    TBD
 * \param[in]   in_dx
 *                    TBD
 * \param[in]   in_dy
 *                    TBD
 * \param[in]   in_clip
 *                    TBD
 * \param[in]   in_color
 *                    TBD
 *
 * return    void
 *
 *
 ******************************************************************************/
void pixelmapCopyAreaPeer(TWWWPixelMap *in_pixelmap, TRect *in_rect, slim_int in_dx, slim_int in_dy)
{
    NF_PARAM_DBG(("pixelmapCopyAreaPeer:in_pixelmap[0X%08X] in_rect[%d %d %d %d] in_dx[%d] in_dy[%d]",
                  in_pixelmap,(in_rect)?in_rect->fX:-1,(in_rect)?in_rect->fY:-1,
                  (in_rect)?in_rect->fWidth:-1,(in_rect)?in_rect->fHeight:-1,in_dx,in_dy));
}
/******************************************************************************
 *
 *  waveFillPolygonPeer()
 *
 *    This function fills the inside of a polygon. \n
 *    The number of vertices n is specified for \e in_count, and coordinates of each vertex are specified for
 *    \e in_points in the order x0, y0, x1, y1,... xn-1, yn-1. The coordinates of vertices to be actually drawn are
 *    the coordinates with \e in_xoff and \e in_yoff added to each vertex in \e in_points. \n
 *    The polygon is always closed. In short, the line segment connecting the last vertex and the first vertex
 *    is drawn as a part of the polygon. \n
 *    Drawing is not allowed outside of the clipping rectangle specified for \e in_clip. \n
 *    This function is called only on screens (TScreen) initialized for the DIRECT drawing method. \n
 *    If this function is not implemented in WAVE Peer, alternative functions provided in WAVE can be used. \n
 *    When this function is implemented, WAVE_SCREEN_CAPS_FILLPOLYGON should be set for fFlag of
 *    the TGraphicsCaps structure in the target screen context. Note that if this flag is not set, this function
 *    is not called.
 *
 *
 *
 * param[in]   in_screen
 *                    Screen context
 * param[in]   in_count
 *                    Number of vertices in polygon
 * param[in]   in_points
 *                    Pointer to vertex coordinates (number of elements is equal to number of vertices x 2)
 * param[in]   in_clip
 *                    Pointer to clipping rectangle
 * param[in]   in_color
 *                    Drawing color (32-bit color)
 * param[in]   in_xoff
 *                    Offset x coordinate of each vertex
 * param[in]   in_yoff
 *                    Offset y coordinate of each vertex
 *
 * return    Nothing
 *
 *
 ******************************************************************************/
void waveFillPolygonPeer(TScreenContext in_screen, slim_int in_count,
                         slim_int *in_points, TRect *in_clip, TColor in_color,
                         slim_int in_xoff, slim_int in_yoff)
{
    NF_ENTRY_DBG (("waveFillPolygonPeer"));
    NF_PARAM_DBG(("waveFillPolygonPeer: in_screen[%d] in_count[%d] in_points[0X%08X]"
                  "in_clip [%d:%d:%d:%d], in_color [0x%x], in_xoff[%d],in_yoff[%d]",
                  in_screen,in_count,in_points,(in_clip)?in_clip->fX:-1,
                  (in_clip)?in_clip->fY:-1,(in_clip)?in_clip->fWidth:-1,(in_clip)?in_clip->fHeight:-1,
                  in_color,in_xoff,in_yoff));
    PERFORMANCE_LOG_START ("waveFillPolygonPeer");
    PERFORMANCE_LOG_END("waveFillPolygonPeer", f_total_fill_polygon);
    NF_EXIT_DBG(("waveFillPolygonPeer"));
}


/******************************************************************************
 *
 *  NetfrontSwapBetweenOnscreenAndOffScreenArea()
 *
 *  This function used to copy the containt from onscreen to offscreen and vice-versa
 *
 *
 * param[in]   x_1
 *                    x co-ordinate of left
 * param[in]   y_1
 *                    y co-ordinate of left
 * param[in]   x_2
 *                    x co-ordinate of digonaly right
 * param[in]   y_2
 *                    y co-ordinate of digonaly right
 * param[in]   putToOnScreen
 *                    copy the containt to onscreen
 *
 * return    void
 *
 *
 ******************************************************************************/
#ifdef NF_USE_OFF_SCREEN_CANVAS
void NetfrontSwapBetweenOnscreenAndOffScreenArea(int x_1, int y_1, int x_2, int y_2, int putToOnScreen)
{

    STATUS status;
    NF_ENTRY_DBG (("NetfrontSwapBetweenOnscreenAndOffScreenArea"));

    if (f_on_screen_canvas != NULL)
    {
        if(putToOnScreen == 0)
        {
            status = APIDavinci_Blit(f_off_screen_canvas, x_1,y_1,x_1 + x_2 ,y_1 + y_2,
                                     f_on_screen_canvas,x_1,y_1,x_1 + x_2 ,y_1 + y_2,
                                     0, 0);
        }
        else
        {
            status = APIDavinci_Blit(f_on_screen_canvas,x_1,y_1,x_1 + x_2 ,y_1 + y_2,
                                     f_off_screen_canvas, x_1,y_1,x_1 + x_2 ,y_1 + y_2,
                                     0, 0);
        }
    }
    else
    {
        NF_ERROR_DBG(("f_on_screen_canvas is null"));
    }

    NF_EXIT_DBG(("NetfrontSwapBetweenOnscreenAndOffScreenArea"));

}

#endif /*NF_USE_OFF_SCREEN_CANVAS*/

/******************************************************************************
 *
 *  NetfrontSwapBetweenOnscreenAndDynamicCanvas()
 *
 *  This function used to copy the containt from onscreen to offscreen and vice-versa
 *
 *
 * param[in]   x_1
 *                    x co-ordinate of left
 * param[in]   y_1
 *                    y co-ordinate of left
 * param[in]   x_2
 *                    x co-ordinate of digonaly right
 * param[in]   y_2
 *                    y co-ordinate of digonaly right
 * param[in]   putToOnScreen
 *                    copy the containt to onscreen
 * param[in]   **canvas
 *                    address of dynamic canvas
 *
 * return    void
 *
 *
 ******************************************************************************/
void NetfrontSwapBetweenOnscreenAndDynamicCanvas(ULONG x_1, ULONG y_1, ULONG x_2, ULONG y_2,
                                                 BOOLEAN putToOnScreen, DavinciCanvas **canvas)
{

    STATUS status = ERROR;
    NF_ENTRY_DBG (("NetfrontSwapBetweenOnscreenAndDynamicCanvas"));

    if (f_on_screen_canvas != NULL)
    {
        if(putToOnScreen == FALSE)
        {
            status = APIDavinci_Blit(f_on_screen_canvas ,x_1,y_1,x_2 ,y_2,
                                     *canvas,0,0,x_2-x_1 ,y_2-y_1,
                                      0, 0);
            APIDavinci_DestroyCanvas(canvas);
        }
        else
        {
            status = APIDavinci_CreateCanvas((UBYTE *)"DYNAMIC_MEMORY",0, 0,x_2 -x_1,y_2-y_1 , canvas);
            status = APIDavinci_Blit(*canvas,0,0,x_2-x_1 ,y_2-y_1,
                                     f_on_screen_canvas, x_1,y_1,x_2 ,y_2,
                                     0, 0);
        }
    }
    else
    {
        NF_ERROR_DBG(("f_on_screen_canvas is null"));
    }
    NF_EXIT_DBG (("NetfrontSwapBetweenOnscreenAndDynamicCanvas"));

}


/******************************************************************************
 *
 *  NetFrontWavePeer_GetOnScreenCanvas()
 *
 *  This function return the reference of onscreen canvas
 *
 * return  DavinciCanvas
 *         address of canvas if success otherwise null
 *
 *
 ******************************************************************************/

DavinciCanvas* NetFrontWavePeer_GetOnScreenCanvas(void)
{

    DavinciCanvas *canvas = NULL;
    NF_ENTRY_DBG (("NetFrontWavePeer_GetOnScreenCanvas"));
    if(f_on_screen_canvas != NULL)
    {
        canvas = f_on_screen_canvas;
    }
    else
    {
        NF_ERROR_DBG(("f_on_screen_canvas is null"));
    }
    NF_EXIT_DBG (("NetFrontWavePeer_GetOnScreenCanvas"));
    return canvas;
}

/*
 *
 *  Given bellow functions are currently stub. implement them based on requirment.
 *
 */

/*******************************************************************************
 *  waveInvalRectPeer()
 *
 *    This function notifies WAVE Peer of a re-drawn area among the bitmaps in the drawing buffer, that is,
 *    an area that needs to be reflected on the actual screen.\n
 *    The notified area is reflected on the actual screen by calling \ref waveUnlockScreenPeer(). WAVE
 *    Peer must retain the notified area until \ref waveUnlockScreenPeer() is called.\n
 *    This function is used to reduce the time necessary for updating the screen, reflecting only the notified
 *    area on the actual screen.\n
 *    This function is called only on the screen (\ref TScreen) initialized for the MEMMAP drawing method.\n
 *    When generating a screen with \ref TWave_Screen_New(), specify \ref WAVE_SCREEN_FLAG_NODIRTY for
 *    \e in_flag. This function is not called if
 *    \ref WAVE_SCREEN_FLAG_NODIRTY is not specified.\n
 *    \note To implement this function, \ref waveLockScreenPeer() and \ref waveUnlockScreenPeer() must be
 *    also implemented. If these are not implemented, drawing in WAVE cannot be reflected on the screen.
 *
 *
 *
 * param[in]   in_context
 *                    Screen context
 * param[in]   in_rect
 *                    Pointer to rectangle to be disabled
 *
 * return    void
 *
 *
 ******************************************************************************/
 void waveInvalRectPeer(TScreenContext in_context, TRect* in_rect)
 {
    NF_ENTRY_DBG(("waveInvalRectPeer"));
    NF_PARAM_DBG(("waveInvalRectPeer:in_context[0X%08X] in_rect[%d:%d:%d:%d]",
                  in_context,(in_rect)?in_rect->fX:-1,(in_rect)?in_rect->fY:-1,
                  (in_rect)?in_rect->fWidth:-1,(in_rect)?in_rect->fHeight:-1));
     PERFORMANCE_LOG_START ("waveInvalRectPeer");
     PERFORMANCE_LOG_END("waveInvalRectPeer", f_total_inval_rect);
     NF_EXIT_DBG(("waveInvalRectPeer"));
 }

 /******************************************************************************
  *
  *  waveLockUnlockPixelMapPeer()
  *
  *    If \e in_lock is \ref slim_true, this function locks the drawing area of the target screen context and returns
  *    the pointer to the pixel information.\n
  *    Locking of pixel map must not have failed.\n
  *    If \e in_lock is slim_false, this function unlocks the drawing area of the target screen context.\n
  *    This function is called only on the screen (\ref TScreen) initialized for the MEMMAP drawing method.\n
  *    When this function is implemented, \ref WAVE_SCREEN_CAPS_LOCKUNLOCKPIXEL should be set for
  *    \ref fFlag of the \ref TGraphicsCaps structure in the target screen context.\n
  *    Note that if this flag is not set, this function is not called.
  *
  *
  *
  * param[in]    in_context
  *                    Screen context
  * param[in]    in_screen_buffer
  *                    Pointer to screen buffer \n
  *                    fBuffer value of TGraphicsCaps structure is passed
  * param[out]   out_mask
  *                    Pointer to mask information \n
  *                    Not used when in_lock is slim_false.
  * param[out]   out_palette
  *                    Pointer to palette information \n
  *                    Not used when in_lock is slim_false
  * param[in]    in_lock
  *                    Locks (slim_true)/Unlocks (slim_false)
  *
  * return    Pointer to pixel information
  *
  * ret    slim_nil
  *             in_lock is slim_false
  *
  *
  ******************************************************************************/
 void* waveLockUnlockPixelMapPeer(TScreenContext in_context, void* in_screen_buffer,
                                  void** out_mask, void** out_palette,
                                  slim_bool in_lock)
 {
    NF_ENTRY_DBG(("waveLockUnlockPixelMapPeer"));
    NF_PARAM_DBG(("waveLockUnlockPixelMapPeer: in_context[0X%08X] in_screen_buffer[0X%08X]"
                  "out_mask[0X%08X] out_palette[0X%08X] in_lock[%d]",
                  in_context,in_screen_buffer,out_mask,out_palette,in_lock));
    PERFORMANCE_LOG_START ("waveLockUnlockPixelMapPeer");
    PERFORMANCE_LOG_END("waveLockUnlockPixelMapPeer",
                        f_total_lock_unlock_pixel_map);
    NF_EXIT_DBG(("waveLockUnlockPixelMapPeer"));
    return NULL;
 }


/******************************************************************************
*
*  waveFrameArcPeer()
*
*    This function draws the frame of arc. \n
*    It draws the arc from \e in_angle_from to \e in_angle_relative of the ellipse inscribed in \e in_rect in a
*    counterclockwise direction. \n
*    Drawing is not allowed outside of the clipping rectangle specified for \e in_clip. _n
*    This function is called only on screens (TScreen) initialized for the DIRECT drawing method. \n
*    If this function is not implemented in WAVE Peer, alternative functions provided in WAVE can be used. \n
*    When this function is implemented, WAVE_SCREEN_CAPS_FRAMEARC should be set in fFlag of the
*    TGraphicsCaps structure in the target screen context. Note that if this flag is not set, this function is
*    not called.
*
*
*
* param[in]   in_screen
*                    Screen context
* param[in]   in_rect
*                    Pointer to rectangle circumscribing arc to draw
* param[in]   in_angle_from
*                    Angle from which drawing starts (0–360)
* param[in]   in_angle_relative
*                    Angle at which drawing ends (angle relative to start angle)
* param[in]   in_clip
*                    Pointer to clipping rectangle
* param[in]   in_color
*                    Drawing color (32-bit color)
*
* return    void
*
*
******************************************************************************/
void waveFrameArcPeer(TScreenContext in_screen,
                      TRect *in_rect,
                      slim_int in_angle_from, slim_int in_angle_relative,
                      TRect *in_clip, TColor in_color)
{
    NF_ENTRY_DBG(("waveFrameArcPeer"));
    NF_PARAM_DBG(("waveFrameArcPeer: in_screen[%d] in_rect[%d:%d:%d:%d]"
                  "in_angle_from[%d] in_angle_relative[%d] in_clip [%d:%d:%d:%d] in_color [0X%08X]",
        in_screen,(in_rect)?in_rect->fX:-1,(in_rect)?in_rect->fY:-1,(in_rect)?in_rect->fWidth:-1,
        (in_rect)?in_rect->fHeight:-1,in_angle_from,in_angle_relative,
        (in_clip)?in_clip->fX:-1,(in_clip)?in_clip->fY:-1,(in_clip)?in_clip->fWidth:-1,
        (in_clip)?in_clip->fHeight:-1,in_color));
    PERFORMANCE_LOG_START ("waveFrameArcPeer");

    PERFORMANCE_LOG_END("waveFrameArcPeer", f_total_frame_arc);
    NF_EXIT_DBG(("waveFrameArcPeer"));
}

/******************************************************************************
 *
 *  waveFramePolygonPeer()
 *
 *    This function draws the frame of a polygon. \n
 *    The number of vertices n is specified for \e in_count, and coordinates of each vertex are specified for
 *    \e in_points in the order x0, y0, x1, y1,... xn-1, yn-1. The coordinates of vertices to be actually drawn are
 *    the coordinates with \e in_xoff and \e in_yoff added to each vertex in \e in_points. \n
 *    If \ref slim_true is specified for \e in_rule, a closed polygon is drawn. In short, it draws the line segment
 *    connecting the last vertex and the first vertex. \n
 *    Drawing is not allowed outside of the clipping rectangle specified for \e in_clip. \n
 *    This function is called only on screens (TScreen) initialized for the DIRECT drawing method. \n
 *    If this function is not implemented in WAVE Peer, alternative functions provided in WAVE can be used. \n
 *    When this function is implemented, WAVE_SCREEN_CAPS_FRAMEPOLYGON should be set for fFlag of
 *    the TGraphicsCaps structure in the target screen context. Note that if this flag is not set, this function
 *    is not called.
 *
 *
 *
 * param[in,out]   in_screen
 *                    Screen context
 * param[in,out]   in_count
 *                    Number of vertices in polygon
 * param[in,out]   in_points
 *                    Pointer to vertex coordinates (number of elements is equal to number of vertices x 2)
 * param[in,out]   in_rule
 *                    Closes (slim_true)/Does not close (slim_false) polygon
 * param[in,out]   in_clip
 *                    Pointer to clipping rectangle
 * param[in,out]   in_color
 *                    Drawing color (32-bit color)
 * param[in,out]   in_xoff
 *                    Offset x coordinate of each vertex
 * param[in,out]   in_yoff
 *                    Offset y coordinate of each vertex
 *
 * return    void
 *
 *
 ******************************************************************************/
 void waveFramePolygonPeer(TScreenContext in_screen,
                           slim_int in_count, slim_int *in_points, slim_int in_rule,
                           TRect *in_clip, TColor in_color,
                           slim_int in_xoff, slim_int in_yoff)
 {
    NF_ENTRY_DBG(("waveFramePolygonPeer"));
    NF_PARAM_DBG(("waveFramePolygonPeer: in_screen[%d] in_count[%d] in_points[0X%08X]"
                  "in_rule[%d] in_clip [%d:%d:%d:%d] in_color [0x%x],in_xoff[%d], in_yoff[%d]",
                  in_screen,in_count,in_points,in_rule,(in_clip)?in_clip->fX:-1,
                  (in_clip)?in_clip->fY:-1,(in_clip)?in_clip->fWidth:-1,(in_clip)?in_clip->fHeight:-1,
                  in_color,in_xoff,in_yoff));

    PERFORMANCE_LOG_START ("waveFramePolygonPeer");
    PERFORMANCE_LOG_END("waveFramePolygonPeer", f_total_frame_polygon);
    NF_EXIT_DBG(("waveFramePolygonPeer"));
 }

/*******************************************************************************
 *  waveFrameRectPeer()
 *
 *    This function draws the frame inside of the rectangle specified for \e in_rect with the thickness specified
 *    for \e in_thick. Drawing is not allowed outside of the clipping rectangle specified for \e in_clip. \n
 *    This function is called only on screens (TScreen) initialized for the DIRECT drawing method. \n
 *    If this function is not implemented in WAVE Peer, alternative functions provided in WAVE can be used. \n
 *    When this function is implemented, \ref WAVE_SCREEN_CAPS_FRAMERECT should be set for fFlag of the
 *    \ref TGraphicsCaps structure in the target screen context. Note that if this flag is not set, this function is
 *    not called.
 *
 *
 *
 * param[in]   in_screen
 *                    Screen context
 * param[in]   in_rect
 *                    Pointer to rectangle to draw
 * param[in]   in_clip
 *                    Pointer to clipping rectangle
 * param[in]   in_color
 *                    Drawing color (32-bit color)
 * param[in]   in_thick
 *                    Thickness of frame to draw
 *
 * return    void
 *
 *
 ******************************************************************************/
 void waveFrameRectPeer(TScreenContext in_screen, TRect *in_rect, TRect *in_clip,
                        TColor in_color, slim_int in_thick)
 {


    STATUS status = ERROR;
    LONG curent_line_width = 1;
    NF_ENTRY_DBG(("waveFrameRectPeer"));
    NF_PARAM_DBG(("waveFrameRectPeer: in_screen[%d] in_rect[%d:%d:%d:%d] "
                  "in_clip [%d:%d:%d:%d], in_color [0X%08X] in_thick[%d] ",
        in_screen,(in_rect)?in_rect->fX:-1,(in_rect)?in_rect->fY:-1,(in_rect)?in_rect->fWidth:-1,
        (in_rect)?in_rect->fHeight:-1,(in_clip)?in_clip->fX:-1,(in_clip)?in_clip->fY:-1,
        (in_clip)?in_clip->fWidth:-1,(in_clip)?in_clip->fHeight:-1,in_color,in_thick));
    PERFORMANCE_LOG_START ("waveFrameRectPeer");

    if ((f_on_screen_canvas != NULL) && (in_rect != NULL) && (in_clip != NULL))
    {
        status  = APIDavinci_SetGraphicColorRGBA( f_on_screen_canvas, in_color );
        status |= APIDavinci_GetLineWidth( f_on_screen_canvas, &curent_line_width );
        status |= APIDavinci_SetLineWidth(f_on_screen_canvas, in_thick );
        status |= APIDavinci_SetClip(f_on_screen_canvas, in_clip->fX,in_clip->fY, in_clip->fWidth, in_clip->fHeight);
        status |= APIDavinci_DrawRect(f_on_screen_canvas, in_rect->fX,in_rect->fY,in_rect->fWidth,in_rect->fHeight);
        status |= APIDavinci_ResetClipArea(f_on_screen_canvas);
        status |= APIDavinci_SetLineWidth(f_on_screen_canvas, curent_line_width );
    }
    else
    {
        NF_ERROR_DBG(("waveFrameRectPeer: f_on_screen_canvas is null"));
    }
    PERFORMANCE_LOG_END("waveFrameRectPeer", f_total_frame_rect);
    NF_EXIT_DBG(("waveFrameRectPeer"));
 }

 /*******************************************************************************
  *  waveDrawLinePeer()
  *
  *    This function draws line segment. \n
  *    Not only horizontal and vertical lines, but line segments with an arbitrary incline are also specified. \n
  *    Drawing is not allowed outside of the clipping rectangle specified for \e in_clip. \n
  *    Note that the end point coordinates are not included in the line segment. \n
  *    This function is called only on screens (TScreen) initialized for the DIRECT drawing method. \n
  *    If this function is not implemented in WAVE Peer, alternative functions provided in WAVE can be used. \n
  *    When this function is implemented, \ref WAVE_SCREEN_CAPS_DRAWLINE should be set for fFlag of the
  *    \ref TGraphicsCaps structure in the target screen context. Note that if this flag is not set, this function is
  *    not called.
  *
  *
  *
  * param[in,out]   in_screen
  *                    Screen context
  * param[in,out]   in_x1
  *                    x coordinate of start point of line segment to draw
  * param[in,out]   in_y1
  *                    y coordinate of start point of line segment to draw
  * param[in,out]   in_x2
  *                    x coordinate of end point of line segment to draw
  * param[in,out]   in_y2
  *                    y coordinate of end point of line segment to draw
  * param[in,out]   in_clip
  *                    Pointer to clipping rectangle
  * param[in,out]   in_color
  *                    Drawing color (32-bit color)
  *
  * return    void
  *
  *
  ******************************************************************************/
 void waveDrawLinePeer(TScreenContext in_screen, slim_int in_x1, slim_int in_y1,
                       slim_int in_x2, slim_int in_y2,
                       TRect *in_clip, TColor in_color)
 {
    STATUS status = ERROR;
    NF_ENTRY_DBG(("waveDrawLinePeer"));
    NF_PARAM_DBG(("waveDrawLinePeer: in_screen[%d] in_x1[%d], in_y1[%d], in_x2[%d], in_y2[%d]"
                  "in_clip [%d:%d:%d:%d], in_color [0X%08X]",
                  in_screen,in_x1,in_y1,in_x2,in_y2,(in_clip)?in_clip->fX:-1,(in_clip)?in_clip->fY:-1,
                  (in_clip)?in_clip->fWidth:-1,(in_clip)?in_clip->fHeight:-1,in_color));

    if ((f_on_screen_canvas != NULL) && (in_clip != NULL))
    {
        status  = APIDavinci_SetGraphicColorRGBA( f_on_screen_canvas, in_color );

        status |= APIDavinci_SetClip(f_on_screen_canvas, in_clip->fX,in_clip->fY, in_clip->fWidth, in_clip->fHeight);

        status |= APIDavinci_DrawLine( f_on_screen_canvas, in_x1,  in_y1, in_x2, in_y2 );
        status |= APIDavinci_ResetClipArea(f_on_screen_canvas);
    }
    else
    {
        NF_ERROR_DBG(("waveDrawLinePeer: f_on_screen_canvas is null"));
    }



    PERFORMANCE_LOG_START ("waveDrawLinePeer");
    PERFORMANCE_LOG_END("waveDrawLinePeer", f_total_draw_line);
    NF_EXIT_DBG(("waveDrawLinePeer"));
 }

 /******************************************************************************
  *  waveDrawScreenTextPeer()
  *
  *    This function draws (overwrites) a string in the bitmap in memory specified for \e inout_bitmap held in
  *    WAVE, and returns the result to inout_bitmap.
  *
  *
  *
  * param[in]   in_screen
  *                    Screen context
  * param[in,out]   inout_bitmap
  *                    Pointer to bitmap to draw string on
  * param[in]   in_rowbytes
  *                    Number of bytes per row of bitmap held in WAVE (>0)
  * param[in]   in_x
  *                    Left x coordinate of string \n
  *                    Negative number can be specified
  * param[in]   in_y
  *                    y coordinate of ascender line of string \n
  *                    Negative number can be specified
  * param[in]   in_text
  *                    String to draw (substring)
  * param[in]   in_len
  *                    Length of in_text (>=0) (bytes)
  * param[in]   in_color
  *                    Drawing color (32-bit color)
  * param[in]   in_font
  *                    Font ID of font to use
  * param[in]   in_clip
  *                    Pointer to clipping rectangle \n
  *                    (in_clip->fX, in_clip->fY) and (in_clip->fX + in_clip->fWidth, \n
  *                    in_clip->fY + in_clip->fHeight) must be coordinates on screen.
  *
  * return    void
  *
  *
  ******************************************************************************/
 void waveDrawScreenTextPeer(TScreenContext in_screen,
                             void *inout_bitmap, slim_int in_rowbytes,
                             slim_int in_x, slim_int in_y,
                             slim_char *in_text, slim_int in_len,
                             TColor in_color,
                             slim_int in_font,
                             TRect *in_clip)
 {
    NF_ENTRY_DBG(("waveDrawScreenTextPeer"));
    NF_PARAM_DBG(("waveDrawScreenTextPeer: in_screen[%d] inout_bitmap[0X%08X]"
                  "in_rowbytes[%d] in_x[%d] in_y[%d] in_text[%s] in_len[%d]"
                  "in_color [0x%x] in_font[%d] in_clip [%d:%d:%d:%d]",
                  in_screen,inout_bitmap,in_rowbytes,in_x,in_y,in_text,in_len,
                  in_font,(in_clip)?in_clip->fX:-1,(in_clip)?in_clip->fY:-1,
                  (in_clip)?in_clip->fWidth:-1,(in_clip)?in_clip->fHeight:-1,in_color));
    PERFORMANCE_LOG_START ("waveDrawScreenTextPeer");
    PERFORMANCE_LOG_END("waveDrawScreenTextPeer", f_total_draw_screen_text);
    NF_EXIT_DBG(("waveDrawScreenTextPeer"));
 }


/*******************************************************************************
 *  waveForgetFontPeer()
 *
 *    TBD
 *
 *
 *
 * param[in]   in_font
 *                    description for this param
 *
 * return    void
 *
 *
 ******************************************************************************/
 void waveForgetFontPeer(slim_int in_font)
 {

    NF_ENTRY_DBG(("waveForgetFontPeer"));
    NF_PARAM_DBG(("waveForgetFontPeer: in_font[%d]",in_font));
    PERFORMANCE_LOG_START ("waveForgetFontPeer");
    PERFORMANCE_LOG_END("waveForgetFontPeer", f_total_forget_font);
    NF_EXIT_DBG(("waveForgetFontPeer"));
 }

/*******************************************************************************
*  waveReduceColorPeer()
*
*    This function executes the color reduction process corresponding to the screen context specified for
*    \e in_screen. \n
*    It is used only for conversion to the color depth of \ref TScreen. For example, when \ref TScreen has been
*    initialized with a color depth of 8-bit, this function processes the color reduction from 32-bit to 8-bit only.
*    The color reduction method depends on the target system and is determined separately.
*    This function is called only on screens (\ref TScreen) initialized for the INDIRECT drawing method.
*
*
*
* param[in]   in_screen
*                    Screen context
* param[in]   in_color
*                    32-bit color to reduce
*
* return    Reduced colors
*
*
******************************************************************************/
TColor waveReduceColorPeer(TScreenContext in_screen, TColor in_color)
{
   /*Stub function, No need to implement*/
    NF_ENTRY_DBG(("waveReduceColorPeer"));
    NF_PARAM_DBG(("waveReduceColorPeer :in_screen[%d] in_color[0X%08X]",in_screen,in_color));
    PERFORMANCE_LOG_START ("waveReduceColorPeer");
    PERFORMANCE_LOG_END("waveReduceColorPeer", f_total_reduce_color);
    NF_EXIT_DBG(("waveReduceColorPeer"));
    return in_color;
}

void waveGetPixelsPeer(TScreenContext in_screen, slim_int in_src_x, slim_int in_src_y, void *out_bitmap, slim_int in_rowbytes, TRect *in_rect)
{
    NF_ENTRY_DBG(("waveGetPixelsPeer"));
    NF_PARAM_DBG(("waveGetPixelsPeer: in_screen[%d] in_src_x[%d] in_src_y[%d]"
                  "out_bitmap[0X%08X] in_rowbytes[%d] in_Rect [%d:%d:%d:%d]",
                  in_screen,in_src_x,in_src_y,out_bitmap,in_rowbytes,(in_rect)?in_rect->fX:-1,
                  (in_rect)?in_rect->fY:-1,(in_rect)?in_rect->fWidth:-1,(in_rect)?in_rect->fHeight:-1));
    PERFORMANCE_LOG_START ("waveGetPixelsPeer");
    PERFORMANCE_LOG_END("waveGetPixelsPeer",f_total_get_pixel);
    NF_EXIT_DBG(("waveGetPixelsPeer"));
}

void
slimPixelMapOptimizePeer( slim_int in_from_type, slim_int in_width, slim_int in_height,
    slim_byte *inout_pixels, slim_byte *inout_mask, slim_byte *in_palette, slim_int in_to_type )
{

}


void waveClearBuffer(TScreenContext in_screen, TRect *in_rect, TColor in_color)
{
    /* In NF4.2, this peer implmentation is removed due to observing
     * clearing issues in test application. Ref Ticket id:[2012071810000029]*/
    NF_ENTRY_DBG(("waveClearBuffer"));

    NF_EXIT_DBG(("waveClearBuffer"));
}


 /*
  *
  * performance test related API
  *
  */

#ifdef PERFORMANCE_TEST
void printWaveTotal(void)
{
    if(start > 0)
    {
        NF_PRF_DBG(("Wave Blit Total = %ld\n", f_total_blit));
        NF_PRF_DBG(("Wave Fill Rect Total = %ld\n", f_total_fill_rect));
        NF_PRF_DBG(("Wave Copy Area Total = %ld\n", f_total_copy_area));
        NF_PRF_DBG(("Wave Draw Text = %ld\n", f_total_draw_text));

        NF_PRF_DBG(("Wave Get Text Width Total = %ld\n", f_total_get_text_width));
        NF_PRF_DBG(("Wave Find Font = %ld\n", f_total_find_font));
        NF_PRF_DBG(("Wave Get Font Info Total = %ld\n", f_total_get_font_info));

        NF_PRF_DBG(("Wave Graphics Initialize Total = %ld\n",
                    f_total_graphics_initialize));
        NF_PRF_DBG(("Wave Graphics Finalize Total = %ld\n",
                    f_total_graphics_finalize));
        NF_PRF_DBG(("Wave Get Pixel Map Type Total = %ld\n",
                    f_total_get_pixel_map_type));
        NF_PRF_DBG(("Wave Get Graphics Caps Total = %ld\n",
                    f_total_get_graphics_caps));

        NF_PRF_DBG(("Wave Lock Screen Total = %ld\n", f_total_lock_screen));
        NF_PRF_DBG(("Wave Unlock Screen Total = %ld\n", f_total_unlock_screen));
        NF_PRF_DBG(("Wave Fill Arc Total = %ld\n", f_total_fill_arc));
        NF_PRF_DBG(("Wave Fill Polygon Text = %ld\n", f_total_fill_polygon));

        NF_PRF_DBG(("Wave Invalid Rect Total = %ld\n", f_total_inval_rect));
        NF_PRF_DBG(("Wave Lock Unlock Pixel Map = %ld\n",
                    f_total_lock_unlock_pixel_map));
        NF_PRF_DBG(("Wave Frame Arc Total = %ld\n", f_total_frame_arc));

        NF_PRF_DBG(("Wave Frame Polygon Total = %ld\n", f_total_frame_polygon));
        NF_PRF_DBG(("Wave Frame Rect Total = %ld\n", f_total_frame_rect));
        NF_PRF_DBG(("Wave Draw Line Total = %ld\n", f_total_draw_line));
        NF_PRF_DBG(("Wave Draw Screen Text = %ld\n", f_total_draw_screen_text));

        NF_PRF_DBG(("Wave Forget Font Total = %ld\n", f_total_forget_font));
        NF_PRF_DBG(("Wave Reduce Color Map = %ld\n",
                    f_total_reduce_color));
        NF_PRF_DBG(("Wave Get Pixel Total = %ld\n", f_total_get_pixel));


        f_total_blit = 0;
        f_total_fill_rect = 0;
        f_total_copy_area = 0;
        f_total_draw_text = 0;
        f_total_get_text_width = 0;
        f_total_find_font = 0;
        f_total_get_font_info = 0;
        f_total_graphics_initialize = 0;
        f_total_graphics_finalize = 0;
        f_total_get_pixel_map_type = 0;
        f_total_get_graphics_caps = 0;
        f_total_lock_screen = 0;
        f_total_unlock_screen = 0;
        f_total_fill_arc = 0;
        f_total_fill_polygon = 0;
        f_total_inval_rect = 0;
        f_total_lock_unlock_pixel_map = 0;
        f_total_frame_arc = 0;
        f_total_frame_polygon = 0;
        f_total_frame_rect = 0;
        f_total_draw_line = 0;
        f_total_draw_screen_text = 0;
        f_total_forget_font = 0;
        f_total_reduce_color = 0;
        f_total_get_pixel = 0;
    }
}
#endif


static STATUS GraphicsInitializeWithNormalCanvas(RECT_AREA  static_menu_area)
{
    STATUS status = ERROR;
    USHORT  x_start = 0, y_start = 0, width = 0, height = 0;
    RECT_AREA content_area = {0};

    NetfrontPanel_GetContentBrowserArea(&content_area);
    x_start = content_area.xpos;
    y_start = content_area.ypos;
    width   = content_area.width;
    height  = content_area.height;

    status = CreateOffScreenCanvas(x_start, y_start, width, height,
             &f_off_screen_canvas);

    status = CreateOnScreenCanvas(x_start, y_start, width, height, &f_on_screen_canvas);


    return status;
}

#ifdef FEATURE_OVERLAY_APP
static STATUS GraphicsInitializeWithVirtualCanvas(RECT_AREA  static_menu_area)
{
    STATUS status = ERROR;
    USHORT  x_start = 0, y_start = 0, width = 0, height = 0;
    TAG on_screen_tag = 0;
    BOOLEAN is_overlay_app_use_off_screen_canvas = FALSE;

    NetFrontEng_GetFGAreaTag(&on_screen_tag);
    status = APIGetAreaPos(on_screen_tag, &x_start, &y_start, &width, &height);

    if (status == OK)
    {
        /* Area can start at any location, but create the canvas start at
         *(0,0) - Actual location in onscreen will taken care by graphics
         */

        x_start = 0;
        y_start = 0;

        APPMGRInvokeOperation(APPMGR_CB_IS_OVERLAY_APP_USE_OFF_SCREEN,
                                         &is_overlay_app_use_off_screen_canvas);
        if (is_overlay_app_use_off_screen_canvas)
        {
            status = CreateVirtualOffScreenCanvas(x_start, y_start, width, height,
                        &f_off_screen_canvas);
        }

        if (NetfrontPanel_IsWidgetApplication() == FALSE)
        {
            NF_DBG(("waveGraphicsInitializePeer: Creating Canvas for Widget"
                    " Application Mode (Overlay)"));
            /* TODO: get content panel dimensions and calculate */
            y_start += static_menu_area.height;
            height -= static_menu_area.height;
        }

        status = CreateVirtualOnScreenCanvas(x_start, y_start, width, height, &f_on_screen_canvas);

        NF_DBG(("waveGraphicsInitializePeer: Virtual ON: Area "
            "[%d:%d:%d:%d] status [%d] ", x_start, y_start, width,
            height, status));
    }


    return status;
}


static STATUS CreateVirtualOnScreenCanvas(USHORT x_start, USHORT y_start, USHORT width, USHORT height,DavinciCanvas **canvas )
{
    STATUS status = ERROR;

    if(canvas != NULL)
    {
        status = APIDavinci_CreateCanvas((UBYTE *)"VIRTUAL_ONSCREEN",x_start, y_start, width, height, canvas);
        NF_DBG(("CreateVirtualOnScreenCanvas: Virtual OFF: Area "
              "[%d:%d:%d:%d] status [%d] ", x_start, y_start, width, height, status));
    }
    else
    {
        NF_ERROR_DBG(("canvas is null"));
    }

    return status;
}

static STATUS CreateVirtualOffScreenCanvas(USHORT x_start, USHORT y_start, USHORT width, USHORT height,DavinciCanvas **canvas )
{
    STATUS status = ERROR;


    if(canvas != NULL)
    {
        status = APIDavinci_CreateCanvas((UBYTE *)"VIRTUAL_OFFSCREEN",x_start, y_start, width, height, canvas);
        NF_DBG(("CreateVirtualOffScreenCanvas: Virtual OFF: Area "
              "[%d:%d:%d:%d] status [%d] ", x_start, y_start, width, height, status));
    }
    else
    {
        NF_ERROR_DBG(("canvas is null"));
    }

    return status;
}
#endif /* FEATURE_OVERLAY_APP*/
static STATUS CreateOnScreenCanvas(USHORT x_start, USHORT y_start, USHORT width, USHORT height,DavinciCanvas **canvas )
{
    STATUS status = ERROR;

    if(canvas != NULL)
    {
        status = APIDavinci_CreateCanvas((UBYTE *)"VISIBLE_SCREEN",x_start, y_start, width, height, canvas);
        NF_DBG(("CreateOnScreenCanvas: Virtual OFF: Area "
              "[%d:%d:%d:%d] status [%d] ", x_start, y_start, width, height, status));
    }
    else
    {
        NF_ERROR_DBG(("canvas is null"));
    }

    return status;
}



static STATUS CreateOffScreenCanvas(USHORT x_start, USHORT y_start, USHORT width, USHORT height,DavinciCanvas **canvas )
{
    STATUS status = ERROR;

    if(canvas != NULL)
    {
        status = APIDavinci_CreateCanvas((UBYTE *)"OFF_SCREEN",x_start, y_start, width, height, canvas);
        NF_DBG(("CreateOffScreenCanvas: Virtual OFF: Area "
                  "[%d:%d:%d:%d] status [%d] ", x_start, y_start, width, height, status));
    }
    else
    {
        NF_ERROR_DBG(("canvas is null"));
    }
    return status;
}

static STATUS SetSystemFont(void)
{
   STATUS status = ERROR;
   UBYTE pointSize;
   UBYTE charSet;
   UBYTE *fontFaceName;

   status = APPMGRGetFontDetails(NF_SYSTEM_FONT_ID,&pointSize, &charSet, &fontFaceName);
   if(status == OK)
   {
     status = APIDavinci_CreateFont(fontFaceName, (pointSize <= 0 ? NETFRONT_DEFAULT_SYSTEM_FONT_SIZE : pointSize), &f_SystemFont);
     if(status != OK)
     {
           f_SystemFont = NULL;
     }

   }


   return status;
}

UBYTE NetFrontWavePeer_GetBytesPerPixel(void)
{
    STATUS          status          = OK;
    COLOUR_DEPTH    colour_depth    = {0};
    UBYTE bpp =0;
    /*status = */ APIDavinci_GetColourDepth(&colour_depth);


    if(status == OK)
    {
        switch(colour_depth)
        {
            case FOUR_COLOURS:
            case SIXTEEN_COLOURS:
            case TWO_FIVE_SIX_COLOURS:
                bpp = 1; /* one byte per pixel, for upto 256 colors */
                break;
            case SIXTEEN_BIT_COLOURS:
                bpp = 2;    /* 16 Bit color i.e. 2 bytes  per pixel */
                break;
            case TWENTYFOUR_BIT_COLOURS:
                bpp = 3; /* 24 Bit color i.e. 3 bytes  per pixel */
                break;
            case THIRTYTWO_BIT_COLOURS:
                bpp = 4; /* 32 Bit color i.e. 4 bytes  per pixel */
                break;
        }
    }


    return bpp;
}

static void FreeFontList(void)
{
   USHORT i = 0;


   for(i = 0; i < f_topOfStack; i++)
   {
      if(f_cachedFontStack[i]->df != NULL)
      {
         APIDavinci_DestroyFont(&(f_cachedFontStack[i]->df));
      }
      NetfrontMemory_Free(f_cachedFontStack[i]);
   }
   f_topOfStack = 0;

}

static void AddFontToList(_in_ DavinciFont *df, _in_ TFontStyle* style,
    _in_ slim_char* name, _in_ slim_int in_charset)
{
    CACHED_FONT_INFO *fontInfo = NULL;
    USHORT len = 0;


    fontInfo = (CACHED_FONT_INFO*)NetfrontMemory_Malloc(sizeof(CACHED_FONT_INFO));
    if(fontInfo != NULL)
    {
        NF_DBG(("AddFontToList: f_topOfStack = %d", f_topOfStack));
       memset(fontInfo, 0, sizeof(CACHED_FONT_INFO));

        if(f_topOfStack == NF_CACHED_FONT_MAX)
        {
            USHORT i = 0;
            NetfrontMemory_Free(f_cachedFontStack[0]);
            for(i = 0; i < f_topOfStack - 1; i++)
            {
                f_cachedFontStack[i] = f_cachedFontStack[i+1];
            }
            f_topOfStack--;
        }

        if(f_topOfStack < NF_CACHED_FONT_MAX)
        {
            f_cachedFontStack[f_topOfStack] = fontInfo;
            len= strlen((char *)name) + 1;
            APIStrCpy(f_cachedFontStack[f_topOfStack]->name, name);
            f_cachedFontStack[f_topOfStack]->name[len-1] = '\0';
            f_cachedFontStack[f_topOfStack]->df      = df;
            f_cachedFontStack[f_topOfStack]->style      = *style;
            f_cachedFontStack[f_topOfStack]->charset = in_charset;
            f_cachedFontStack[f_topOfStack]->max_width = 0;
            f_topOfStack++;
        }
    }

}

static BOOLEAN CompareFontName(_in_ UBYTE *cachedFontName, _in_ UBYTE *fname)
{
    SHORT i = 0;
    BOOLEAN         isFontNameSame = FALSE;



    while(cachedFontName[i] !='\0' && fname[i] != '\0')
    {
        if(tolower(cachedFontName[i]) != tolower(fname[i]))
        {
            i = -1;
            break;
        }
        i++;
    }
    if(i!= -1 && (cachedFontName[i] == '\0' && fname[i] == '\0'))
    {
        isFontNameSame = TRUE;
    }

    return isFontNameSame;
}
/*******************************************************************************
 *
 *  To Do : Include font weight parameter for comparasion
 *  f_cachedFontStack[stackIterator]->style.fFontWeight == style->fFontWeight
 *
 ******************************************************************************/
static BOOLEAN IsFontExist(_in_ UBYTE *fname, _in_out_ ULONG *fid,
    _in_ TFontStyle* style, _in_ slim_int charset)
{
    CACHED_FONT_INFO *fontInfo = NULL;
    BOOLEAN         isFontFound = FALSE;
    SHORT stackIterator = f_topOfStack - 1;


    while ((stackIterator >= 0))
    {
        if (f_cachedFontStack[stackIterator]->name != '\0')
        {
            if (CompareFontName(f_cachedFontStack[stackIterator]->name, fname))
            {
                if ((f_cachedFontStack[stackIterator]->style.fFontSize == style->fFontSize) &&
                    (f_cachedFontStack[stackIterator]->style.fFontStyle == style->fFontStyle) &&
                    (f_cachedFontStack[stackIterator]->charset == charset))
                {
                    /* Matching font found so copy the font to temporary
                       location and push the entire fonts downwards
                       to free the topmost location */
                    if (stackIterator != (f_topOfStack - 1))
                    {
                        USHORT i = 0;
                        fontInfo = f_cachedFontStack[stackIterator];
                        for(i = stackIterator; i < f_topOfStack - 1; i++)
                        {
                            f_cachedFontStack[i] = f_cachedFontStack[i+1];
                        }
                        f_cachedFontStack[f_topOfStack - 1] = fontInfo;
                    }
                    isFontFound = TRUE;
                    break;
                }

            }

        }
        stackIterator--;
    }
    *fid = isFontFound ?(ULONG) f_cachedFontStack[f_topOfStack - 1]->df: NF_SYSTEM_FONT_ID;

    return isFontFound;
}

#define FONT_NAME_TOKENIZER_STRING (",\"")

static void GetFontNameList(slim_char* name, FONT_NAME_LIST** name_list)
{
    UBYTE*          token       = NULL;
    FONT_NAME_LIST* head        = (FONT_NAME_LIST*)NetfrontMemory_Malloc(sizeof(FONT_NAME_LIST));
    FONT_NAME_LIST* prev        = NULL;
    FONT_NAME_LIST* curr        = NULL;
    UBYTE*          font_name   = NULL;
    USHORT          token_len   = 0;
    UBYTE temp_name[MAX_FONT_NAME_LEN + 1] = {0};


    if (head != NULL)
    {
        head->name = NULL;
        head->next = NULL;
    }

    APIStrLen(name, &token_len);
    /* APIStrLen will always consider NULL character, so if length is 1
       then it is not a valid string */
    if (token_len > 1)
    {
        if (token_len > MAX_FONT_NAME_LEN)
        {
            NF_ERROR_DBG(("GetFontNameList: Length of the string is more than "
                "buffer, so truncating the string - len [%d]", token_len));
            token_len = MAX_FONT_NAME_LEN;
        }

        if (APIStrnCpy(temp_name, name, token_len) == NOT_OK)
        {
        	temp_name[token_len] = '\0';
        }

        /* TODO: Why not passing direclty 'name'? why stack var is needed? */
        token = (UBYTE *)strtok((char *)temp_name, (const char *)FONT_NAME_TOKENIZER_STRING);
        if ((head != NULL) && (token != NULL))
        {
            APIStrLen(token, &token_len);
            /* APIStrLen will always consider NULL character, so if length is 1
               then it is not a valid string */
            if (token_len > 1)
            {
                /* Add +1 for the lenght for safer buffer */
                font_name = (UBYTE*)NetfrontMemory_Malloc(token_len + 1);
            }

            if (font_name != NULL)
            {
                APIStrCpy(font_name, token);
                head->name  = font_name;
                head->next  = NULL;
                prev        = head;
                font_name   = NULL;
            }
        }

        while (1)
        {
            token = (UBYTE *)strtok((char *)NULL, (const char *)FONT_NAME_TOKENIZER_STRING);
            if (token == NULL)
            {
                break;
            }

            /* Ignore the white spaces in the start of the name */
            while (*token != '\0')
            {
                if (*token == ' ')
                {
                    token++;
                }
                else
                {
                    break;
                }
            }

            /* If the token has only white spaces, ignore the current token and
               continue to the next token */
            if (*token != '\0')
            {
                continue;
            }

            curr = (FONT_NAME_LIST*)NetfrontMemory_Malloc(sizeof(FONT_NAME_LIST));
            if(curr != NULL)
            {
                token_len = 0;
                APIStrLen(token, &token_len);

                /* APIStrLen will always consider NULL character, so if length is 1
                   then it is not a valid string */
                if (token_len > 1)
                {
                    /* Add +1 for the lenght for safer buffer */
                    font_name = (UBYTE*)NetfrontMemory_Malloc(token_len + 1);
                }

                if ((NULL != font_name) && (NULL != prev))
                {
                    APIStrCpy(font_name, token);
                    prev->next  = curr;
                    curr->name  = font_name;
                    curr->next  = NULL;
                    prev        = curr;
                    font_name   = NULL;
                }
            }
        }
    }
    else
    {
        NF_FATAL_DBG(("GetFontNameList: Font Name string is expected not be "
            "only null character"));
    }
    *name_list = head;

}

static void FreeFontNameList(FONT_NAME_LIST* list)
{
    FONT_NAME_LIST* next = NULL;


    while(list != NULL)
    {
        next = list->next;

        NetfrontMemory_Free(list->name);
        NetfrontMemory_Free(list);
        list = next;
    }

}

static void GetFontStyle(TFontStyle* in_style, ULONG* out_style)
{


   switch (in_style->fFontWeight)
   {
       case SLIM_FONT_WEIGHT_100:
       case SLIM_FONT_WEIGHT_200:
       case SLIM_FONT_WEIGHT_300:
       case SLIM_FONT_WEIGHT_400 /* =SLIM_FONT_WEIGHT_NORMAL */:
       case SLIM_FONT_WEIGHT_500:
       case SLIM_FONT_WEIGHT_600:
           *out_style |= FONTSTYLE_PLAIN;
           break;
       case SLIM_FONT_WEIGHT_700 /* =SLIM_FONT_WEIGHT_BOLD */:
       case SLIM_FONT_WEIGHT_800:
       case SLIM_FONT_WEIGHT_900:
           *out_style |= FONTSTYLE_BOLD;
           break;
       default:
           *out_style |= FONTSTYLE_PLAIN;
           break;
    }

    if(in_style->fFontStyle == SLIM_FONT_STYLE_ITALIC)
    {
        *out_style |= FONTSTYLE_ITALIC;
    }

}

static void GetCharSet(slim_int in_charset, ULONG* out_charset)
{


    switch(in_charset)
    {

        /* Korean */
        case SLIM_CHARSET_EUC_KR:
        case SLIM_CHARSET_UHC:
            *out_charset = CHARSET_KOREAN;
            break;

        /* Chinese */
        case SLIM_CHARSET_GB2312:
            *out_charset = CHARSET_GB2312;
            break;
        case SLIM_CHARSET_BIG5:
            *out_charset = CHARSET_BIG5_TRADITIONAL_CHINESE;
            break;

        /* Cyrillic */
        case SLIM_CHARSET_ISO_8859_5:
        case SLIM_CHARSET_WINDOWS_1251:
        case SLIM_CHARSET_KOI8_R:
            *out_charset = CHARSET_CYRILLIC;
            break;

        /* Greek */
        case SLIM_CHARSET_ISO_8859_7:
        case SLIM_CHARSET_WINDOWS_1253:
            *out_charset = CHARSET_GREEK;
            break;

        /* Arabic */
        case SLIM_CHARSET_ISO_8859_6:
        case SLIM_CHARSET_WINDOWS_1256:
            *out_charset = CHARSET_ARABIC;
            break;

        /* Thai */
        case SLIM_CHARSET_WINDOWS_874:
            *out_charset = CHARSET_THAI;
            break;

        /* UTF 8 */
        case SLIM_CHARSET_UTF_8:
            *out_charset = CHARSET_UTF8;
            break;

        default:
            *out_charset = CHARSET_ANSI;
            break;
    }

}

static CACHED_FONT_INFO* GetFontInfo(slim_int in_font)
{
    CACHED_FONT_INFO* font_info = slim_nil;
    slim_int font_index= 0;

    for (font_index = 0; font_index < f_topOfStack; font_index++)
    {
        if (f_cachedFontStack[font_index]->df == (DavinciFont*)in_font)
        {
            font_info = f_cachedFontStack[font_index];
            break;
        }
    }

    return font_info;
}


slim_int GetCharSetFromFont(slim_int in_font)
{
    slim_int charset = NETFRONT_CHAR_SET;
    slim_int font_index= 0;

    for (font_index = 0; font_index < f_topOfStack; font_index++)
    {
        if (f_cachedFontStack[font_index]->df == (DavinciFont*)in_font)
        {
            charset = f_cachedFontStack[font_index]->charset;
            break;
        }
    }

    return charset;
}

static USHORT GetBufferLengthAfterConversion(slim_int charset, slim_char *in_text,
    slim_int in_len)
{
    USHORT disp_buf_len = in_len;


    switch (charset)
    {
        case SLIM_CHARSET_UTF_8:
        case SLIM_CHARSET_GB2312:

            /* Add buffer for prefix and NULL character in unicode format */
            disp_buf_len = (in_len + 1 + 1) * 2;
            break;
        default:
            disp_buf_len = in_len + 1;
            break;
    }


    NF_DBG(("GetBufferLengthAfterConversion: in_len[%d] "
        " charset[%d] disp_buf_len[%d]", in_len, charset, disp_buf_len));

    return disp_buf_len;
}

static BOOLEAN ConvertRawString(slim_int incharset, slim_char *in_text, slim_int in_len,
                                UBYTE *disp_buf, USHORT *max_str_len)
{
    USHORT* char_arr = NULL;
    USHORT char_arr_count = 1024;
    USHORT disp_buf_index = 0;
    USHORT char_arr_index = 0;
    BOOLEAN is_mem_allocated = FALSE;
    BOOLEAN status = TRUE;
    ULONG outcharset = 0;


    if (in_len < NF_MAX_UCS_CONVERSION_BUF_LEN) /* array will be USHORT */
    {
        char_arr = f_ucs_conversion_buf;
    }
    else
    {
        char_arr = NetfrontMemory_Malloc((in_len + 1) * sizeof(USHORT));
        is_mem_allocated = TRUE;
    }

    if (char_arr != NULL)
    {
        GetCharSet(incharset, &outcharset);
        if (outcharset == CHARSET_UTF8)
        {
            disp_buf[disp_buf_index++] = CHARSET_UNICODE;
            if (NFUTIL_ConvertUTF8toUnicode((UBYTE*)in_text, in_len,
                char_arr, &char_arr_count) == TRUE)
            {
                for (char_arr_index = 0; char_arr_index < char_arr_count; char_arr_index++)
                {
                    disp_buf[disp_buf_index++] = (char_arr[char_arr_index] & 0xff00) >> 8;
                    disp_buf[disp_buf_index++] = (char_arr[char_arr_index] & 0xff);
                }
                NF_PRINT_HEX("ConvertRawString: Output", disp_buf, disp_buf_index);
            }
            else
            {
                NF_ERROR_DBG(("ConvertRawString: Failure in UTF8 to UCS2 Conversion"));
                status = FALSE;
            }
        }
        else if (outcharset == CHARSET_GB2312)
        {
            UBYTE   *src_string = NULL;

            src_string      = (UBYTE*) char_arr;
            src_string[0]   = CHARSET_GB2312;

            memcpy ((src_string + NUM_OF_BYTES_FOR_CHARACTER_SET), in_text, in_len);

            NFUTIL_ConvertGB2312ToUnicode (src_string, in_len, disp_buf);

            NF_PRINT_HEX("ConvertRawString: Output", disp_buf, in_len);
        }
        else if (outcharset == CHARSET_ANSI)
        {
            memcpy(disp_buf, in_text, in_len);
            disp_buf[in_len] = '\0';
            NF_PRINT_HEX("ConvertRawString: Output", disp_buf, in_len);
        }
        else
        {
            NF_ERROR_DBG ((" charset [%d] not supported",outcharset));
            status = FALSE;
        }

        if ((is_mem_allocated == TRUE) && (char_arr != NULL))
        {
            NetfrontMemory_Free(char_arr);
            char_arr = NULL;
        }
    }
    else
    {
        NF_ERROR_DBG (("Char_arr is null"));
        status = FALSE;
    }

    return status;
}

static STATUS CreateFontFamily (slim_char *in_fontfamily, ULONG *font_id, TFontStyle *in_fontstyle,
                        FONT_NAME_LIST **font_name_list, slim_int in_charset, BOOLEAN *send_req)
{
    slim_char       *out_fontfamily = NULL;
    FONT_NAME_LIST  *font_list      = NULL;
    UBYTE           *font_name      = NULL;
    USHORT          max_str_len     = 0;
    STATUS          status          = ERROR,
                    count           = 0,
                    str_length      = 0;
    BOOLEAN         is_font_found   = FALSE;

    *send_req       = FALSE;

    if (NULL == in_fontfamily)
    {
        is_font_found = IsFontExist((UBYTE *)FONT_NAME_NULL, font_id, in_fontstyle, in_charset);
        if (FALSE == is_font_found)
        {
            *send_req = TRUE;
            GetFontNameList ((slim_char *)f_SystemFont->fontName, font_name_list);
        }
        else
        {
            status = OK;
        }
    }
    else
    {
        is_font_found = IsFontExist(in_fontfamily, font_id, in_fontstyle, in_charset);
        if (FALSE == is_font_found)
        {
            *send_req       = TRUE;
            out_fontfamily  = NetfrontMemory_Malloc (strlen((char *)in_fontfamily)+1);
            if (NULL != out_fontfamily)
            {
                memset (out_fontfamily, 0, strlen((char *)in_fontfamily)+1);
                while ('\0' != in_fontfamily[count])
                {
                    if (DOUBLE_CODE_ASCII_VALUE != in_fontfamily[count])
                    {
                        out_fontfamily[str_length] = in_fontfamily[count];
                        ++str_length;
                    }
                    ++count;
                }

                GetFontNameList (out_fontfamily, font_name_list);
                font_list = *font_name_list;
                while (NULL != font_list)
                {
                    max_str_len = GetBufferLengthAfterConversion (in_charset, font_list->name, strlen((char *)font_list->name));
                    if (0 != max_str_len)
                    {
                        font_name = NetfrontMemory_Malloc (sizeof(UBYTE) * max_str_len);
                        if (NULL != font_name)
                        {
                            memset (font_name, 0, max_str_len);
                            if (TRUE == ConvertRawString (in_charset, font_list->name,
                                strlen((char *)font_list->name), font_name, &max_str_len))
                            {
                                NetfrontMemory_Free (font_list->name);
                                font_list->name = font_name;
                            }
                        }
                        else
                        {
                            NF_ERROR_DBG(("CreateFontFamily: Unable to alloc mem of size [%d]", (sizeof(UBYTE) * max_str_len)));
                        }
                    }
                    else
                    {
                        NF_ERROR_DBG(("CreateFontFamily: Invalid length [max_str_len:%d]", max_str_len));
                    }
                    font_list = font_list->next;
                }

                NetfrontMemory_Free(out_fontfamily);
                out_fontfamily = NULL;
            }
            else
            {
                NF_ERROR_DBG(("CreateFontFamily: Unable to alloc mem of size [%d]", (strlen((char *)in_fontfamily)+1)));
            }
        }
        else
        {
            status = OK;
        }
    }

    return (status);
}

static STATUS CreateExactMatchFont(FONT_NAME_LIST *in_font_name_list, ULONG in_font_style, ULONG point_size, ULONG in_font_encoding, DavinciFont **out_dv_font)
{
    STATUS      status              = ERROR;
    UBYTE       default_point_size  = 0;
    UBYTE       default_charset     = 0;
    FontData    font_data           ={0};
    FONT_NAME_LIST default_font_name_list  = {0};

    font_data.fontNames = in_font_name_list;
    font_data.fontStyle = in_font_style;
    font_data.pointSize = point_size;
    font_data.charSet   = in_font_encoding;
    font_data.matchCriteria = FONT_MATCH_EXACT;
    font_data.returnResult = out_dv_font;

    status = APIDavinci_CreateFontV1(&font_data);

    if(NULL == *out_dv_font || ERR_DAVINCI_OK != status)
    {
        /*try to create font with default font name and charset*/
        default_font_name_list.next = NULL;
        status = APPMGRGetFontDetails(NF_SYSTEM_FONT_ID, &default_point_size, &default_charset, &(default_font_name_list.name));

        if(OK == status)
        {
            font_data.fontNames = &default_font_name_list;
            font_data.charSet   = default_charset;
            status = APIDavinci_CreateFontV1(&font_data);

            if(NULL == *out_dv_font || ERR_DAVINCI_OK != status)
            {
                /*try to create font with default values of font name, charset and pointsize*/
                default_point_size = default_point_size <= 0 ? NETFRONT_DEFAULT_SYSTEM_FONT_SIZE : default_point_size;
                font_data.pointSize = default_point_size;
                status = APIDavinci_CreateFontV1(&font_data);
                if(ERR_DAVINCI_OK != status)
                {
                    NF_DBG(("CreateExactMatchFont: APIDavinci_CreateFontV1 returned error - status = %d ", status));
                }
            }
            else
            {
                NF_DBG(("CreateExactMatchFont: APIDavinci_CreateFontV1 returned error - status = %d ", status));
            }
        }
        else
        {
            NF_DBG(("CreateExactMatchFont: APIDavinci_CreateFontV1 returned error - status = %d ", status));
        }
    }
    else
    {
        NF_DBG(("CreateExactMatchFont: APIDavinci_CreateFontV1 returned error - status = %d ", status));
    }
    return status;
}


