/*
	wave_pws.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/package/wave/wavepws.h>
#include <slim/private/package/wave/focuspol.h>
#include <slim/basis/guibase.h>

#ifndef SLIM_CONFIG_USE_PLATE
#error If you don't use PLATE, you mustn't compile this file.
#endif

/* type */
enum {
	BORDER_RECT_TOP_LEFT_X = 0,
	BORDER_RECT_TOP_LEFT_Y,
	BORDER_RECT_TOP_RIGHT_X,
	BORDER_RECT_TOP_RIGHT_Y,
	BORDER_RECT_BOTTOM_RIGHT_X,
	BORDER_RECT_BOTTOM_RIGHT_Y,
	BORDER_RECT_BOTTOM_LEFT_X,
	BORDER_RECT_BOTTOM_LEFT_Y,
	BORDER_RECT_COORDINATES
};

/* ROM Value */
/*			*/
SLIM_PRIVATE SLIM_ROM TFontDatabaseFont cSlim_WavePWSFontList[] = {
	{ 0, slim_nil, 0, 0, -1, 0, slim_nil, 0, slim_nil, 0, slim_nil, 0, 0, slim_nil, slim_nil, (slim_opaque)0 },
	{ 0, slim_nil, 0, 0, -1, 0, slim_nil, 0, slim_nil, 0, slim_nil, 0, 0, slim_nil, slim_nil, (slim_opaque)1 },
};

SLIM_PRIVATE SLIM_ROM TFontDatabase cSlim_WavePWSFontDB = {
	0,
	{ 0,48, 32, 24, 18, 16, 13, 10, 8 },

	slim_nil, 0,
	(TFontDatabaseFont *)cSlim_WavePWSFontList, SLIM_ARRAYSIZE(cSlim_WavePWSFontList)
};

TAWSFont
WavePWS_FindFont(TAWSPane in_pane, TFontDatabaseFont *in_arg, slim_int in_actualsize,
	slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset)
{
	TGraphics dc;
	TWnd pane = (TWnd)in_pane;
	slim_int font_size;
	TFont font;

	font_size = in_font_style->fFontSize;
	in_font_style->fFontSize = in_actualsize;

	TWnd_CreateTemporaryGraphics(pane, &dc);
	font = TGraphics_FindFont(&dc, in_font_family, in_font_style, in_charset);
	in_font_style->fFontSize = font_size;
	return WAVE_PWS_WAVEFONT_TO_AWSFONT(font);
}

void
WavePWS_ForgetFont(TAWSFont in_font)
{
	waveForgetFontPeer((slim_int)(WAVE_PWS_AWSFONT_TO_WAVEFONT(in_font)));
}

void
WavePWS_GetFontMetricsInfo(TAWSPane in_pane, TAWSFont in_font, TFontMetricsInfo *out_met)
{
	TFontMetrics met;
	TGraphics dc;
	TFont font;

	font = WAVE_PWS_AWSFONT_TO_WAVEFONT(in_font);
	TWnd_CreateTemporaryGraphics((TWnd)in_pane, &dc);
	TGraphics_FontMetrics(&dc, font, &met);
	out_met->fAscent = met.fAscent;
	out_met->fDescent = met.fDescent;
	out_met->fLineHeight = met.fHeight;
	out_met->fXHeight = met.fAscent / 2;
	out_met->fHeight = -1;
}

slim_int
WavePWS_GetCharsWidth(TAWSPane in_pane, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	TGraphics dc;
	TFont font;

	TWnd_CreateTemporaryGraphics((TWnd)in_pane, &dc);
	TGraphics_SetCharset(&dc, in_charset);
	font = WAVE_PWS_AWSFONT_TO_WAVEFONT(in_font);
	return TGraphics_CharsWidth(&dc, font, in_s, 0, in_len);
}

slim_bool
WavePWS_GetFontCharWidthInfo(TAWSPane in_pane, TAWSFont in_font, slim_int in_charset, TFontCharWidthInfo *out_info)
{
#ifdef SLIM_CONFIG_USE_WAVE_PWS_FIXED_CHARWIDTHINFO
	TGraphics g;
	TFont font;

	if (out_info == slim_nil)
		return slim_false;

	TWnd_CreateTemporaryGraphics((TWnd)in_pane, &g);
	font = WAVE_PWS_AWSFONT_TO_WAVEFONT(in_font);

	return wave_pws_make_char_width_info(&g, font, in_charset, out_info);
#else
	return slim_false;
#endif
}

static void
wave_pws_update_polygonal_focus(TWnd in_pane)
{
	TWavePWSContext *pwsctx;
	TBrowser *browser;
	TBrowserWindow * bw;
	TBrowserPane *focused;
	TRegion rgn;
	TWnd wc;

	SLIM_ASSERT(TWnd_IsInstanceOf(in_pane, TWave_PaneCompo_ClassHandle(TWnd_Wave(in_pane))));

	pwsctx = TPaneCompo_WavePWSContext(in_pane);
	if (pwsctx && TWavePWSContext_IsEnabledPolygonalFocus(pwsctx)){
		/* TODO: supress recalculation & redraw */
		browser = TPaneCompo_Browser(in_pane);
		wc = TPaneCompo_WindowCompo(in_pane);
		bw = TWindowCompo_BrowserWindow(wc);
		focused = TBrowserWindow_FocusedPane(bw);

		rgn = TBrowser_Sup_CalcPaneFocusRegion(browser, focused, slim_pix_nil);
		TWindowCompo_SetFocusRegion(wc, rgn);
	}
}

TAWSDrawContext
WavePWS_GetDrawContext(TAWSPane in_pane, TRect *in_r)
{
	TGraphics *g;
	slim_int flag;
	TRect r, cr;
	TWnd pane = (TWnd)in_pane, control;

	g = slim_memory_alloc(sizeof(TGraphics));
	if (g) {
		TWnd_CreateGraphics(pane, g);
		TGraphics_Lock(g, WAVE_LOCK_SCREEN_PAINT);

		if (TWave_Event_IsSuspending(TWnd_Wave(pane))){
			TRegion_MakeEmpty(g->fVisibleRegion);
		}else{
			TWnd_ContentRect(pane, &cr);
			control = TWnd_FirstChild(pane);
			if (control && !TWnd_IsInstanceOf(control, TWnd_ClassHandle(pane))){
				/* update transparent control */
				while (control){
					flag = TWnd_Flag(control);
					if ((flag & WAVE_WNDFLAG_SHOWING) && (flag & WAVE_WNDFLAG_TRANSPARENT)){
						TWnd_InvalFrameRect(control);
						TWnd_FrameRectX(control, &r, pane);
						TRect_IntersectRect(&cr, &r, &r);
						TWnd_ValidateRect(pane, &r);
					}
					control = TWnd_NextSibling(control);
				}
			}
		}
	}
	return (TAWSDrawContext)g;
}

void
WavePWS_ReleaseDrawContext(TAWSPane in_pane, TAWSDrawContext in_dc)
{
	TWnd pane = (TWnd)in_pane;
	TGraphics *g = (TGraphics*)in_dc;
	if (g) {
		wave_pws_update_polygonal_focus(pane);

		TWave_Event_FlushPaintEvent(TWnd_Wave((TWnd)in_pane));
		TGraphics_Unlock(g, WAVE_LOCK_SCREEN_PAINT);
		TWnd_DisposeGraphics(pane, g);
		slim_memory_free(g);
	}
}

void
WavePWS_DrawText(TAWSPane in_pane, TAWSDrawContext in_dc, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info)
{
	TFont font;
	TGraphics *g = (TGraphics *)in_dc;

	font = WAVE_PWS_AWSFONT_TO_WAVEFONT(in_info->fFont);
	TGraphics_SetColor(g, in_info->fColor);
	TGraphics_SetCharset(g, in_info->fCharSet);
	TGraphics_SetFont(g, font);
	TGraphics_DrawChars(g, in_s, 0, in_len, in_info->fX, in_info->fY);
}

void
WavePWS_SetBrowserPane(TAWSPane in_aws_pane, TBrowserPane *in_browser_pane)
{
	TWnd pane = (TWnd)in_aws_pane;
	TPaneCompo_SetBrowserPane(pane, in_browser_pane);
}

void
WavePWS_GetPaneGeometry(TAWSPane in_pane, slim_int *out_width, slim_int *out_height)
{
	TWnd wnd = (TWnd)in_pane;
	TRect r;

	TWnd_ContentRect(wnd, &r);
	*out_width = r.fWidth;
	*out_height = r.fHeight;
}

void
WavePWS_GetPaneVirtualGeometry(TAWSPane in_pane, slim_int *out_width, slim_int *out_height)
{
	TWnd pane = (TWnd)in_pane;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	/*TWnd window;*/
#else
	TWnd window;
#endif
	TBrowserPane *browser_pane;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TBrowserWindow *bw;
#endif

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	TPaneCompo_WindowCompo(pane);
#else
	window = TPaneCompo_WindowCompo(pane);
#endif
	browser_pane = TPaneCompo_BrowserPane(in_pane);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	bw = TBrowserPane_BrowserWindow(browser_pane);
#else
	TBrowserPane_BrowserWindow(browser_pane);
#endif

	TPaneCompo_VirtualGeometry(in_pane, out_width, out_height);
}


void
WavePWS_GetPaneScrollBarSize(TAWSPane in_pane, slim_int *out_vscrollbar_width, slim_int *out_hscrollbar_height)
{
	TWnd pane = (TWnd)in_pane;
	TWave *wave;

	wave = TWnd_Wave(pane);
	*out_vscrollbar_width = TWave_GUIStyle_SystemStyle(wave)->fScroll.fScrollSize;
	*out_hscrollbar_height = TWave_GUIStyle_SystemStyle(wave)->fScroll.fScrollSize;
}

slim_bool
WavePWS_GetPanePosition(TAWSPane in_pane, TAWSPane in_base_pane, slim_int in_flag, slim_int *out_x, slim_int *out_y)
{
	TWnd pane, base_pane, desktop;
	TRect target_rect, base_rect;
	slim_int x, y;

	pane = (TWnd)in_pane;
	base_pane = (TWnd)in_base_pane;
	desktop = TWnd_DesktopWnd(pane);

	/* get target rect */
	if (in_flag & SLIM_AWS_PANEPOS_TARGET_FRAMERECT) {
		TWnd_FrameRectX(pane, &target_rect, desktop);
	} else {
		TWnd_ContentRect(pane, &target_rect);
	}

	/* get base rect */
	if (in_base_pane == slim_nil) {
		TWnd_FrameRectX(desktop, &base_rect, desktop);
	} else if (in_flag & SLIM_AWS_PANEPOS_BASE_FRAMERECT) {
		TWnd_FrameRectX(base_pane, &base_rect, desktop);
	} else {
		TWnd_ContentRect(base_pane, &base_rect);
	}

	/* calculate position */
	if (in_flag & SLIM_AWS_PANEPOS_TARGET_RIGHT) {
		x = target_rect.fX + target_rect.fWidth;
	} else {
		x = target_rect.fX;
	}
	if (in_flag & SLIM_AWS_PANEPOS_TARGET_BOTTOM) {
		y = target_rect.fY + target_rect.fHeight;
	} else {
		y = target_rect.fY;
	}
	if (in_flag & SLIM_AWS_PANEPOS_BASE_RIGHT) {
		x -= base_rect.fX + base_rect.fWidth;
	} else {
		x -= base_rect.fX;
	}
	if (in_flag & SLIM_AWS_PANEPOS_BASE_BOTTOM) {
		y -= base_rect.fY + base_rect.fHeight;
	} else {
		y -= base_rect.fY;
	}
	*out_x = x;
	*out_y = y;

	return slim_true;
}


void
WavePWS_FillRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, TColor in_color)
{
	TGraphics *g = (TGraphics *)in_dc;

	TGraphics_SetColor(g, in_color);
	TGraphics_FillRect(g, in_r);
}

void
WavePWS_BitBlt(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_dest, slim_int in_src_x, slim_int in_src_y)
{
	TGraphics *g = (TGraphics *)in_dc;
	TRect r;

	if (in_dest->fWidth <= 0 || in_dest->fHeight <= 0)
		return;

	TRect_SetXYWH(&r, in_src_x, in_src_y, in_dest->fWidth, in_dest->fHeight);
	TGraphics_BitBlt(g, in_dest, in_pixmap, &r);
}

#ifdef USE_EXT_RESIZE
void
WavePWS_StretchBitBlt(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap,TRect *in_src, TRect *in_dest, slim_int in_src_x, slim_int in_src_y)
{
    TGraphics *g = (TGraphics *)in_dc;
    TRect r;

    if (in_dest->fWidth <= 0 || in_dest->fHeight <= 0)
        return;

    //TRect_SetXYWH(&r, in_src_x, in_src_y, in_dest->fWidth, in_dest->fHeight);
    TGraphics_StretchBlt(g,in_src ,in_dest, in_pixmap, in_dest/*&r*/);
}
#endif  /*USE_EXT_RESIZE*/

#ifdef SLIM_CONFIG_USE_OFFSCREEN
static void
WavePWS_DrawTextToOffScreen(TAWSPane in_pane, TWWWPixelMap *out_pixmap, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info, TRect *in_clip_r)
/*WavePWS_DrawTextToOffScreen(TAWSPane in_pane, TWWWPixelMap *out_pixmap, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color, slim_int in_mode, TRect *in_clip_r)*/
{
	TRect r;
	slim_int rowbytes;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_opaque font;
	slim_int pixmap_type;
#endif
	void *bitmap;

#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	pixmap_type = out_pixmap->fPixelMapType;
	font = in_info->fFont;
#endif
	TRect_SetXYWH(&r, in_info->fX, in_info->fY, in_info->fWidth, in_info->fHeight);
	TRect_IntersectRect(&r, in_clip_r, &r);
	rowbytes = out_pixmap->fRowBytes;
	bitmap = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);
	waveDrawScreenTextPeer(WAVE_SCREEN_CONTEXT_PRIMARY, bitmap, rowbytes, in_info->fX, in_info->fY, in_s, in_len, in_info->fColor, WAVE_PWS_AWSFONT_TO_WAVEFONT(in_info->fFont), &r);
	TWWWPixelMap_UnlockPixel(out_pixmap);
}

#ifndef STB_EXT_OFFSCREEN
/* for externalized offscreens this offscreen alphablending is performed in the peer */

static  slim_int
composite_alpha(slim_int in_fg, slim_int in_bg, slim_int in_alpha)
{
		slim_word t = in_fg * SLIM_COLOR_ALPHA_TO_OPAQUE(in_alpha)
			+ in_bg * SLIM_COLOR_ALPHA_TO_TRANSPARENT(in_alpha) + 128;
		return (t + (t >> 8)) >> 8;
}

#ifdef SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
#define SLIM_COLOR_ARGB12_PEER_ALPHA(c)	((((c) >> 12) & 0x000f) + (((c) >> 8) & 0x00f0))
#endif
#ifdef SLIM_CONFIG_COLOR_ALPHA_OPAQUE
#define SLIM_COLOR_ARGB12_PEER_ALPHA(c) (0xff - ((((c) >> 12) & 0x000f) + (((c) >> 8) & 0x00f0)))
#endif

static slim_int
composite_alpha_argb12(slim_int in_fg, slim_int in_bg, slim_int in_alpha)
{
	return ((composite_alpha((in_fg&0x0f00)>>8,(in_bg&0x0f00)>>8,in_alpha)&0xff))<< 8|
		((composite_alpha((in_fg&0x00f0)>>4,(in_bg&0x00f0)>>4,in_alpha)&0xff))<< 4|
		((composite_alpha((in_fg&0x000f),(in_bg&0x000f),in_alpha)&0xff));
}

void
WavePWS_AlphaBlendOffScreen(TAWSPane in_pane, TAWSDrawContext in_dc, TPWSOffScreen in_offscreen, TRect *in_dest, slim_int in_src_x, slim_int in_src_y, slim_int in_alpha)
{
	TGraphics *g = (TGraphics *)in_dc;
	slim_int x, y, lines, offset, mask_offset, delta, mask_delta, alpha, opacity, opacity256;
	slim_byte *src_mask;
	TColor *src, *dest, fg, bg;
	slim_byte *src16, *dest16;
	TRect r, rect_src, rect_dest;
	TPWSOffScreenCookie cookie;
	TWWWPixelMap pixmap;
	TWave* wave;
#ifdef STB_PATCHES_238
	slim_int src_pix_width;
#endif /* STB_PATCHES_238 */
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&pixmap, 0, sizeof(TWWWPixelMap));
#endif

	if (in_dest->fWidth <= 0 || in_dest->fHeight <= 0)
		return;

	if (in_alpha == SLIM_COLOR_ALPHA_TRANSPARENT) {
		return;
	}
	TRect_SetXYWH(&rect_dest, 0, 0, in_dest->fWidth, in_dest->fHeight);
	
	rect_src.fX = in_dest->fX;
	rect_src.fY = in_dest->fY;
	rect_src.fWidth = in_dest->fWidth;
	rect_src.fHeight = in_dest->fHeight;
	
	TWnd_TransRect(in_pane, &rect_src, TWnd_DesktopWnd(in_pane));
	
	TRect_SetXYWH(&r, in_src_x, in_src_y, in_dest->fWidth, in_dest->fHeight);
	TPWSOffScreen_LockRect(in_offscreen, &r, &cookie);
	
	wave = TWnd_Wave(in_pane);
	TWWWPixelMap_Initialize(&pixmap, &(wave->fWWWPixelMapClassPool));
	switch (TPWSOffScreenCookie_ColorType(&cookie))
	{
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		TWWWPixelMap_SetType(&pixmap, SLIM_WWWPIXMAP_ARGB32);
		break;
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_ARGB12:
		TWWWPixelMap_SetType(&pixmap, SLIM_WWWPIXMAP_ARGB12);
		break;
	}
	TWWWPixelMap_SetSize(&pixmap, in_dest->fWidth, in_dest->fHeight);

	if(TWWWPixelMap_AllocPixels(&pixmap)) {
		
		TGraphics_GetPixels(g, &pixmap, &rect_dest, &rect_src);

		opacity256 = SLIM_COLOR_ALPHA_TO_OPAQUE(in_alpha);
		if (opacity256 >= 128) {
			opacity256++;
		}

		switch (TPWSOffScreenCookie_ColorType(&cookie)) {
		case SLIM_WWWPIXMAP_ARGB32:
			{
#ifdef STB_PATCHES_176
			slim_int beta=0;
			slim_int gamma=0;
#endif /* STB_PATCHES_176 */
			dest = (TColor *)TWWWPixelMap_LockPixel(&pixmap, slim_nil, slim_nil);
			src = (TColor *)TPWSOffScreenCookie_GetNextBlock(&cookie, &lines, &offset);
#ifdef STB_PATCHES_238
			src_pix_width = cookie.fRect.fWidth;
#endif /* STB_PATCHES_238 */
			while (src != slim_nil) {
#ifdef STB_PATCHES_238
				delta = src_pix_width - in_dest->fWidth;
#else
				delta = offset - in_dest->fWidth;
#endif /* STB_PATCHES_238 */
#ifdef STB_EXT_PWS_BLENDING
				/* in direct mode we can perform this blending faster in the graphics peer
				* this function  called only in case external offscreens are not activated */

				if (TGraphics_IsDirectScreen(g)) 
				{
				    waveBitBltPixmap2Screen(src, offset, lines, 0, 0, in_dest, in_alpha);
				} 
				else 
				{
#endif /* STB_EXT_PWS_BLENDING */
				for (y = 0; y < lines; ++y, src += delta) {
					for (x = 0; x < in_dest->fWidth; ++x, ++dest, ++src) {
						alpha = SLIM_COLOR_PEEK_ALPHA(*src);
						if (in_alpha != SLIM_COLOR_ALPHA_OPAQUE) {
							opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(alpha) * opacity256) >> 8;
							alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
						}
						if (alpha == SLIM_COLOR_ALPHA_OPAQUE) {
							*dest = *src;
						} else if (alpha != SLIM_COLOR_ALPHA_TRANSPARENT) {
							fg = *src; bg = *dest;
#ifdef STB_PATCHES_176
						beta = SLIM_COLOR_PEEK_ALPHA(bg);
						/* Gamma might be wrong for TRANSPARENT mode. It was checked only on OPAQUE mode */
						/* gamma = beta + (1-alpha_ext) * (1 - beta) */
						gamma = SLIM_COLOR_ALPHA_TO_OPAQUE(beta) + 
							SLIM_COLOR_ALPHA_TO_TRANSPARENT(in_alpha) * SLIM_COLOR_ALPHA_TO_TRANSPARENT(beta);

						*dest = SLIM_COLOR_ARGB(gamma,
							composite_alpha(SLIM_COLOR_PEEK_RED(fg),SLIM_COLOR_PEEK_RED(bg),alpha),
							composite_alpha(SLIM_COLOR_PEEK_GREEN(fg),SLIM_COLOR_PEEK_GREEN(bg),alpha),
							composite_alpha(SLIM_COLOR_PEEK_BLUE(fg),SLIM_COLOR_PEEK_BLUE(bg),alpha));
#else
							*dest = SLIM_COLOR_RGB(
								composite_alpha(SLIM_COLOR_PEEK_RED(fg),SLIM_COLOR_PEEK_RED(bg),alpha),
								composite_alpha(SLIM_COLOR_PEEK_GREEN(fg),SLIM_COLOR_PEEK_GREEN(bg),alpha),
								composite_alpha(SLIM_COLOR_PEEK_BLUE(fg),SLIM_COLOR_PEEK_BLUE(bg),alpha));
#endif /* STB_PATCHES_176 */
						}
					}
				}
#ifdef STB_EXT_PWS_BLENDING
				}
#endif /* STB_EXT_PWS_BLENDING */
				src = (TColor *)TPWSOffScreenCookie_GetNextBlock(&cookie, &lines, &offset);
			}
			break;
		}
		case SLIM_WWWPIXMAP_SPECIAL32MASK:
			dest = (TColor *)TWWWPixelMap_LockPixel(&pixmap, slim_nil, slim_nil);
			src = (TColor *)TPWSOffScreenCookie_GetNextBlockAndMask(&cookie, &lines, &offset, (void**)&src_mask, &mask_offset);
			while (src != slim_nil) {
				delta = offset - in_dest->fWidth;
				mask_delta = mask_offset - in_dest->fWidth;
				for (y = 0; y < lines; ++y, src += delta, src_mask += mask_delta) {
					for (x = 0; x < in_dest->fWidth; ++x, ++dest, ++src, ++src_mask) {
						alpha = *src_mask;
						if (in_alpha != SLIM_COLOR_ALPHA_OPAQUE) {
							opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(alpha) * opacity256) >> 8;
							alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
						}
						if (alpha == SLIM_COLOR_ALPHA_OPAQUE) {
							*dest = *src;
						} else if (alpha != SLIM_COLOR_ALPHA_TRANSPARENT) {
							fg = *src; bg = *dest;
							*dest = SLIM_COLOR_RGB(
								composite_alpha(SLIM_COLOR_PEEK_RED(fg),SLIM_COLOR_PEEK_RED(bg),alpha),
								composite_alpha(SLIM_COLOR_PEEK_GREEN(fg),SLIM_COLOR_PEEK_GREEN(bg),alpha),
								composite_alpha(SLIM_COLOR_PEEK_BLUE(fg),SLIM_COLOR_PEEK_BLUE(bg),alpha));
						}
					}
				}
				src = (TColor *)TPWSOffScreenCookie_GetNextBlockAndMask(&cookie, &lines, &offset, (void**)&src_mask, &mask_offset);
			}
			break;
		case SLIM_WWWPIXMAP_RGB12:
		case SLIM_WWWPIXMAP_ARGB12:
			{
				dest16 = (slim_byte*)TWWWPixelMap_LockPixel(&pixmap, slim_nil, slim_nil);
				src16 = (slim_byte *)TPWSOffScreenCookie_GetNextBlock(&cookie, &lines, &offset);
				while (src16 != slim_nil) {
					delta = (offset - in_dest->fWidth) * cookie.fBytesPerPixel;
					for (y = 0; y < lines; ++y, src16 += delta, dest16 += delta){
						for (x = 0; x < in_dest->fWidth; ++x, src16 += 2, dest16 += 2){
							fg = SLIM_PEEK_16_NE_AL(src16);
							alpha = SLIM_COLOR_ARGB12_PEER_ALPHA(fg);
							if (in_alpha != SLIM_COLOR_ALPHA_OPAQUE) {
								opacity = (SLIM_COLOR_ALPHA_TO_OPAQUE(alpha) * opacity256) >> 8;
								alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(opacity);
							}
							if (alpha == SLIM_COLOR_ALPHA_OPAQUE) {
								*dest16 = *src16;
							} else if (alpha != SLIM_COLOR_ALPHA_TRANSPARENT) {
								bg = SLIM_PEEK_16_NE_AL(dest16);
								SLIM_POKE_16_NE_AL(dest16,composite_alpha_argb12(fg, bg, alpha));
							}
						}
					}
					src16 = (slim_byte *)TPWSOffScreenCookie_GetNextBlock(&cookie, &lines, &offset);
				}
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
		}

#ifdef STB_EXT_PWS_BLENDING
		/* if the blitting is done externally, it is performed in one step */
		if (!TGraphics_IsDirectScreen(g)) 
		{
		TGraphics_BitBlt(g, in_dest, &pixmap, &rect_dest);
		}
#else
		TGraphics_BitBlt(g, in_dest, &pixmap, &rect_dest);
#endif

		TPWSOffScreen_UnlockRect(in_offscreen, &cookie);
		TWWWPixelMap_UnlockPixel(&pixmap);
		TWWWPixelMap_FreePixels(&pixmap);
	}

	WWWPixelMap_Finalize(&(wave->fWWWPixelMapClassPool));
}
#endif /*STB_EXT_OFFSCREEN*/
#endif /*SLIM_CONFIG_USE_OFFSCREEN*/

void
WavePWS_TilePixelMap(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r,
	slim_int in_pos_x, slim_int in_pos_y,
	slim_bool in_repeat_x, slim_bool in_repeat_y)
{
#ifdef STB_EXT_TILE_BLIT
	waveTileBlit_StartPeer(in_pixmap);
#endif
	TRect r, rr;
	slim_int x_tail, y_tail;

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
			WavePWS_BitBlt(in_pane, in_dc, in_pixmap, &rr, rr.fX - r.fX, rr.fY - r.fY);
			if (!in_repeat_x)
				break;
		}
		if (!in_repeat_y)
			break;
	}
#ifdef STB_EXT_TILE_BLIT
	waveTileBlit_StopPeer();
#endif
}

void
WavePWS_InvalRect(TAWSPane in_pane, TRect *in_r)
{
#ifndef ENABLE_DISPLAY_DRAWING_RECT
	TWnd wnd = (TWnd)in_pane;
	TPaneCompo_PWSInvalRect(wnd, in_r);
#else
	TAWSDrawContext dc;
	int count = 10000000;
	TWnd wnd = (TWnd)in_pane;

	dc = WavePWS_GetDrawContext(in_pane, in_r);
	WavePWS_FillRect(in_pane, dc, in_r, SLIM_COLOR_RGB(0, 255, 0));
	while(count > 0)
		count--;
	WavePWS_ReleaseDrawContext(in_pane, dc);
	TPaneCompo_PWSInvalRect(wnd, in_r);
#endif
}

void
WavePWS_UpdatePane(TAWSPane in_aws_pane)
{
	TBrowserWindow *bw;
	TBrowserPane *focused;
	TWnd pane;
	TWnd window;
	TRect r;

	pane = (TWnd)in_aws_pane;
	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(TWnd_Wave(pane))));
	window = TPaneCompo_WindowCompo(pane);
	SLIM_ASSERT(TWnd_IsInstanceOf(window, TWave_WindowCompo_ClassHandle(TWnd_Wave(window))));
	wave_pws_update_polygonal_focus(pane);
	TWave_Event_FlushPaintEvent(TWnd_Wave(pane));

	bw = TWindowCompo_BrowserWindow(window);
	if (bw == slim_nil) {
		return;
	}
	focused = TBrowserWindow_FocusedPane(bw);
	if (focused) {
		if (TWindowCompo_RootPane(window) != TBrowserPane_AWSPane(focused)) {
			TBrowserPane_NonClientAreaRect(focused, &r);
			TWindowCompo_SetFocusedPaneRect(window, &r);
		}
	}
}

struct TWavePWSDotStyle_ {
	slim_int fLen1;
	slim_int fLen2;
	slim_int fBaseColor;
};
typedef struct TWavePWSDotStyle_ TWavePWSDotStyle;

static TColor
wave_pws_dotted_pen(slim_opaque in_context, slim_int in_cnt, slim_int in_x, slim_int in_y)
{
	TWavePWSDotStyle *style = (TWavePWSDotStyle *)in_context;
	TColor ret = style->fBaseColor;

	if (in_cnt % (style->fLen1 + style->fLen2) < style->fLen1)
		return ret;
	else
		return SLIM_COLOR_TRANSPARENT;
}

void
WavePWS_DrawFocusOutline(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_size)
{
	TWavePWSContext *pwsctx;
	TGraphics *g = (TGraphics *)in_dc;
	TRect r;
	TWavePWSDotStyle style;

	pwsctx = TPaneCompo_WavePWSContext(in_pane);
	TRect_SetRect(&r, in_r);
	TRect_Inset(&r, -in_size, -in_size);

	if (pwsctx && pwsctx->fDrawFocusOutlinePenProc){
		TGraphics_SetPenProc(g, pwsctx->fDrawFocusOutlinePenProc, pwsctx->fDrawFocusOutlinePenContext);
	} else {
		style.fLen1 = 5;
		style.fLen2 = 3;
		if (pwsctx) {
			style.fBaseColor = TWavePWSContext_DrawFocusOutlineColor(pwsctx);
		} else {
			style.fBaseColor = SLIM_COLOR_BLACK;
		}
		TGraphics_SetPenProc(g, wave_pws_dotted_pen, (slim_opaque)&style);
	}
	TGraphics_FrameRect(g, &r, in_size);
	TGraphics_SetPenProc(g, slim_nil, slim_nil);
}

TAWSWindow
WavePWS_NewWindow(slim_char *in_features, TBrowserWindow **inout_window)
{
	TBrowser *browser;
	TBrowserWindow *inherit;
	TBrowserWindow *bw;
	TWave *wave;
	TWnd wnd, parent;
	TWnd wc, inherit_wc;
	TWnd root_pane, pane;
	TRect r;

	wc = slim_nil;
	root_pane = slim_nil;
	bw = slim_nil;
	if (inout_window) {
		inherit = *inout_window;
		if (inherit) {
			wnd = (TWnd)inherit->fAWSWindow;
			wave = TWnd_Wave(wnd);
			SLIM_ASSERT(TWnd_IsInstanceOf(wnd, TWave_WindowCompo_ClassHandle(wave)));

			inherit_wc = (TWnd)inherit->fAWSWindow;
			parent = TWnd_Parent(wnd);
			if (TWnd_IsInstanceOf(parent, TWave_BrowserCompo_ClassHandle(wave))) {
				wc = TBrowserCompo_NewWindowNth(parent, -1, inherit_wc);
				if (wc) {
					bw = TWindowCompo_BrowserWindow(wc);
				}
			} else {
				/* If you don't use BrowserCompo, the parent of WindowCompo
				 * had better manage the chain of WindowCompo by using the following APIs.
				 *   - TWindowCompo_NextWindow()
				 *   - TWindowCompo_SetNextWindow()
				 *   - TWindowCompo_PrevWindow()
				 *   - TWindowCompo_SetPrevWindow()
				 * Maybe you will hook TPWSInterface::fNewWindowProc in application layer,
				 * and this WavePWS_NewWindow() will be called from the hooked function.
				 */
				TWnd_ContentRect(parent, &r);
				browser = TBrowserWindow_Browser(inherit);
				wc = TWave_WindowCompo_NewWithInherit(wave, parent, &r, browser, inherit_wc);
				if (wc) {
					TWindowCompo_SetBrowser(wc, browser);
					TRect_Offset0(&r);
					root_pane = TWave_PaneCompo_New(wave, wc, &r);
					if (root_pane) {
						TPaneCompo_SetWindowCompo(root_pane, wc);
						TWindowCompo_SetRootPane(wc, root_pane);
						TWindowCompo_SetFocusedPaneRect(wc, &r);
						TPaneCompo_SetVirtualGeometry(root_pane, r.fWidth, r.fHeight);
						bw = TBrowser_WindowNewWithInherit(browser, (TAWSWindow)wc, (TAWSSplitter)wc, (TAWSPane)root_pane, inherit);
						if (bw) {
							TWindowCompo_SetBrowserWindow(wc, bw);
							TBrowser_PaneResize(browser, TPaneCompo_BrowserPane(root_pane));

							TWnd_Show(root_pane);
							pane = TWindowCompo_RootPane(wc);
							if (TWnd_IsShowing(pane)) {
								TWnd_SetFocus(pane);
							}
						}
					}
				}
				if (wc == slim_nil || root_pane == slim_nil || bw == slim_nil) {
					SLIM_ASSERT(bw == slim_nil);
					if (root_pane) {
						TWnd_Delete(root_pane);
					}
					if (wc) {
						/* Because bw isn't set to wc, so you don't need to call TWindowCompo_Delete() */
						TWnd_Delete(wc);
						wc = slim_nil;
					}
				}
			}
		}
		*inout_window = bw;
	}
	return (TAWSWindow)wc;
}

void
WavePWS_DeleteWindow(TAWSWindow in_window)
{
	TWnd wnd = (TWnd)in_window;
	TWnd parent;

	SLIM_ASSERT(TWnd_IsInstanceOf(wnd, TWave_WindowCompo_ClassHandle(TWnd_Wave(wnd))));
	parent = TWnd_Parent(wnd);

	if (TWnd_IsInstanceOf(parent, TWave_BrowserCompo_ClassHandle(TWnd_Wave(parent)))) {
		TBrowserCompo_WindowDelete(parent, wnd);
	} else {
		/* If you don't use BrowserCompo, maybe the parent of WindowCompo
		 * had better manage the chain of WindowCompo by using the following APIs.
		 *   - TWindowCompo_NextWindow()
		 *   - TWindowCompo_SetNextWindow()
		 *   - TWindowCompo_PrevWindow()
		 *   - TWindowCompo_SetPrevWindow()
		 * Maybe you will hook TPWSInterface::fDeleteWindowProc in application layer.
		 * and this WavePWS_DeleteWindow() will be called from the hooked function.
		 */
		TWindowCompo_Delete(wnd);
	}
}

void
WavePWS_SetPaneTitle(TAWSPane in_pane, TString in_title, slim_int in_charset)
{
	TWnd wnd = (TWnd)in_pane;

	if (in_title)
		TPaneCompo_SetTitle(wnd, in_title, in_charset);
}

void
WavePWS_ShowPaneScroll(TAWSPane in_pane, slim_int in_which, slim_bool in_show)
{
	TAWSInterface *aws_if;
	TWnd wnd = (TWnd)in_pane;
	slim_int bar;
	slim_int vbar_width;
	slim_int hbar_height;
	TBrowserPane *pane;

	pane = TPaneCompo_BrowserPane(in_pane);

	aws_if = pane->fBrowserWindow->fAWSInterface;
	if (aws_if->fGetPaneScrollBarSizeProc) {
		(*aws_if->fGetPaneScrollBarSizeProc)(in_pane, &vbar_width, &hbar_height);
	} else {
		WavePWS_GetPaneScrollBarSize(in_pane, &vbar_width, &hbar_height);
	}
	bar = 0;
	if ((!in_show || hbar_height) && (in_which & SLIM_AWS_PANE_HSCROLL))
		bar |= WAVE_WNDFLAG_HSCROLL;
	if ((!in_show || vbar_width) && (in_which & SLIM_AWS_PANE_VSCROLL))
		bar |= WAVE_WNDFLAG_VSCROLL;
	if (bar == 0)
		return;

	if ((TWnd_Flag(wnd) & bar) && in_show){
		return;
	}
	if (!(TWnd_Flag(wnd) & bar) && !in_show){
		return;
	}
	TWnd_ScrollShow(wnd, bar, in_show);
	TWindowCompo_SetFocusFrameRect(TPaneCompo_WindowCompo(wnd));
}

static slim_bool
wave_pws_calc_border_coordinate(TRect *in_inner_r, TRect *in_outer_r, slim_int in_edge, slim_int *out_points)
{
	slim_bool ret = slim_true;

	/* calcurate coordinate of the border rect */
	if(in_edge == SLIM_STYLE_TOP){
		out_points[BORDER_RECT_TOP_LEFT_X] = in_outer_r->fX;						 out_points[BORDER_RECT_TOP_LEFT_Y] = in_outer_r->fY;
		out_points[BORDER_RECT_TOP_RIGHT_X] = in_outer_r->fX + in_outer_r->fWidth; out_points[BORDER_RECT_TOP_RIGHT_Y] = in_outer_r->fY;
		out_points[BORDER_RECT_BOTTOM_RIGHT_X] = in_inner_r->fX + in_inner_r->fWidth; out_points[BORDER_RECT_BOTTOM_RIGHT_Y] = in_inner_r->fY;
		out_points[BORDER_RECT_BOTTOM_LEFT_X] = in_inner_r->fX;						 out_points[BORDER_RECT_BOTTOM_LEFT_Y] = in_inner_r->fY;

		if (out_points[BORDER_RECT_TOP_LEFT_Y] == out_points[BORDER_RECT_BOTTOM_RIGHT_Y]){
			ret = slim_false;
		}
	}else if(in_edge == SLIM_STYLE_RIGHT){
		out_points[BORDER_RECT_TOP_LEFT_X] = in_inner_r->fX + in_inner_r->fWidth; out_points[BORDER_RECT_TOP_LEFT_Y] = in_inner_r->fY;
		out_points[BORDER_RECT_TOP_RIGHT_X] = in_outer_r->fX + in_outer_r->fWidth; out_points[BORDER_RECT_TOP_RIGHT_Y] = in_outer_r->fY;
		out_points[BORDER_RECT_BOTTOM_RIGHT_X] = in_outer_r->fX + in_outer_r->fWidth; out_points[BORDER_RECT_BOTTOM_RIGHT_Y] = in_outer_r->fY + in_outer_r->fHeight;
		out_points[BORDER_RECT_BOTTOM_LEFT_X] = in_inner_r->fX + in_inner_r->fWidth; out_points[BORDER_RECT_BOTTOM_LEFT_Y] = in_inner_r->fY + in_inner_r->fHeight;

		if (out_points[BORDER_RECT_TOP_LEFT_X] == out_points[BORDER_RECT_BOTTOM_RIGHT_X]){
			ret = slim_false;
		}
	}else if(in_edge == SLIM_STYLE_BOTTOM){
		out_points[BORDER_RECT_TOP_LEFT_X] = in_inner_r->fX;						 out_points[BORDER_RECT_TOP_LEFT_Y] = in_inner_r->fY + in_inner_r->fHeight;
		out_points[BORDER_RECT_TOP_RIGHT_X] = in_inner_r->fX + in_inner_r->fWidth; out_points[BORDER_RECT_TOP_RIGHT_Y] = in_inner_r->fY + in_inner_r->fHeight;
		out_points[BORDER_RECT_BOTTOM_RIGHT_X] = in_outer_r->fX + in_outer_r->fWidth; out_points[BORDER_RECT_BOTTOM_RIGHT_Y] = in_outer_r->fY + in_outer_r->fHeight;
		out_points[BORDER_RECT_BOTTOM_LEFT_X] = in_outer_r->fX;						 out_points[BORDER_RECT_BOTTOM_LEFT_Y] = in_outer_r->fY + in_outer_r->fHeight;

		if (out_points[BORDER_RECT_TOP_LEFT_Y] == out_points[BORDER_RECT_BOTTOM_RIGHT_Y]){
			ret = slim_false;
		}
	}else if(in_edge == SLIM_STYLE_LEFT){
		out_points[BORDER_RECT_TOP_LEFT_X] = in_outer_r->fX; out_points[BORDER_RECT_TOP_LEFT_Y] = in_outer_r->fY;
		out_points[BORDER_RECT_TOP_RIGHT_X] = in_inner_r->fX; out_points[BORDER_RECT_TOP_RIGHT_Y] = in_inner_r->fY;
		out_points[BORDER_RECT_BOTTOM_RIGHT_X] = in_inner_r->fX; out_points[BORDER_RECT_BOTTOM_RIGHT_Y] = in_inner_r->fY + in_inner_r->fHeight;
		out_points[BORDER_RECT_BOTTOM_LEFT_X] = in_outer_r->fX; out_points[BORDER_RECT_BOTTOM_LEFT_Y] = in_outer_r->fY + in_outer_r->fHeight;

		if (out_points[BORDER_RECT_TOP_LEFT_X] == out_points[BORDER_RECT_BOTTOM_RIGHT_X]){
			ret = slim_false;
		}
	}

	return ret;
}

static void
wave_pws_calc_border_color(slim_int in_edge, slim_int in_style, TColor in_color, TColor *out_lt,TColor *out_rb)
{
	slim_int h,s,v;
	slim_int lt_h,lt_s,lt_v;
	slim_int rb_h,rb_s,rb_v;

	TColor_ToHSV(in_color,&h,&s,&v);

	lt_h = rb_h = h;
	lt_s = rb_s = s;
	lt_v = rb_v = v;

	/* change value (brightness) of the color. (heuristic)*/
	switch(in_style){
		case SLIM_STYLE_ENUM_GROOVE:
			lt_v = (v + 0) / 2;
			rb_v = (v + 255) / 2;
			rb_s = (s + 0) / 4;
			break;
		case SLIM_STYLE_ENUM_RIDGE:
			lt_v = (v + 255) / 2;
			lt_s = (s + 0) / 4;
			rb_v = (v + 0) / 2;
			break;
		case SLIM_STYLE_ENUM_OUTSET:
			if(in_edge == SLIM_STYLE_TOP || in_edge == SLIM_STYLE_LEFT){
				lt_v = (v + 255) / 2;
				rb_v = (v + 255) / 2;
				lt_s = (s + 0) / 4;
				rb_s = (s + 0) / 4;
			}else {
				lt_v = (v + 0) / 2;
				rb_v = (v + 0) / 2;
			}
			break;
		case SLIM_STYLE_ENUM_INSET:
			if(in_edge == SLIM_STYLE_TOP || in_edge == SLIM_STYLE_LEFT){
				lt_v = (v + 0) / 2;
				rb_v = (v + 0) / 2;
			}else {
				lt_v = (v + 255) / 2;
				rb_v = (v + 255) / 2;
				lt_s = (s + 0) / 4;
				rb_s = (s + 0) / 4;
			}
			break;
		default:
			break;
	}

	*out_rb = Color_FromHSV(rb_h,rb_s,rb_v);
	*out_lt = Color_FromHSV(lt_h,lt_s,lt_v);
}

static slim_bool
wave_pws_calc_border_param(slim_int *in_points, slim_int in_edge, slim_int *out_width, slim_int *out_lt_mod,
				 slim_int *out_rb_mod, slim_int *out_lt_v, slim_int *out_rb_v, slim_int *out_lt_s, slim_int *out_rb_s)
{
	slim_int lt_dx, lt_dy, rb_dx, rb_dy, lt_v, rb_v, lt_s, rb_s;
	slim_int ret = slim_true;

	lt_dx = lt_dy = rb_dx = rb_dy = lt_v = rb_v = lt_s = rb_s = 0;

	/* determine length of line and change direction for left & right or top & bottom*/

	switch(in_edge){
	case SLIM_STYLE_TOP:
		lt_dx = in_points[BORDER_RECT_BOTTOM_LEFT_X] - in_points[BORDER_RECT_TOP_LEFT_X];
		lt_dy = in_points[BORDER_RECT_BOTTOM_LEFT_Y] - in_points[BORDER_RECT_TOP_LEFT_Y];
		rb_dx = in_points[BORDER_RECT_TOP_RIGHT_X] - in_points[BORDER_RECT_BOTTOM_RIGHT_X];
		rb_dy = in_points[BORDER_RECT_BOTTOM_RIGHT_Y] - in_points[BORDER_RECT_TOP_RIGHT_Y];
		lt_v = 1;
		rb_v = -1;
		break;
	case SLIM_STYLE_BOTTOM:
		lt_dx = in_points[BORDER_RECT_TOP_LEFT_X] - in_points[BORDER_RECT_BOTTOM_LEFT_X];
		lt_dy = in_points[BORDER_RECT_BOTTOM_LEFT_Y] - in_points[BORDER_RECT_TOP_LEFT_Y];
		rb_dx = in_points[BORDER_RECT_BOTTOM_RIGHT_X] - in_points[BORDER_RECT_TOP_RIGHT_X];
		rb_dy = in_points[BORDER_RECT_BOTTOM_RIGHT_Y] - in_points[BORDER_RECT_TOP_RIGHT_Y];
		lt_v = -1;
		rb_v = 1;
		break;
	case SLIM_STYLE_LEFT:
		lt_dx = in_points[BORDER_RECT_TOP_RIGHT_X] - in_points[BORDER_RECT_TOP_LEFT_X];
		lt_dy = in_points[BORDER_RECT_TOP_RIGHT_Y] - in_points[BORDER_RECT_TOP_LEFT_Y];
		rb_dx = in_points[BORDER_RECT_BOTTOM_RIGHT_X] - in_points[BORDER_RECT_BOTTOM_LEFT_X];
		rb_dy = in_points[BORDER_RECT_BOTTOM_LEFT_Y] - in_points[BORDER_RECT_BOTTOM_RIGHT_Y];
		lt_v = 1;
		rb_v = -1;
		break;
	case SLIM_STYLE_RIGHT:
		lt_dx = in_points[BORDER_RECT_TOP_RIGHT_X] - in_points[BORDER_RECT_TOP_LEFT_X];
		lt_dy = in_points[BORDER_RECT_TOP_LEFT_Y] - in_points[BORDER_RECT_TOP_RIGHT_Y];
		rb_dx = in_points[BORDER_RECT_BOTTOM_RIGHT_X] - in_points[BORDER_RECT_BOTTOM_LEFT_X];
		rb_dy = in_points[BORDER_RECT_BOTTOM_RIGHT_Y] - in_points[BORDER_RECT_BOTTOM_LEFT_Y];
		lt_v = -1;
		rb_v = 1;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	/* if border-width  <= 0 */
	if(in_edge == SLIM_STYLE_TOP || in_edge == SLIM_STYLE_BOTTOM){
		if(lt_dy <= 0 || rb_dy <= 0){
			ret = slim_false;
			return ret;
		}
	}else if(in_edge == SLIM_STYLE_LEFT || in_edge == SLIM_STYLE_RIGHT){
		if(lt_dx <= 0 || rb_dx <= 0){
			ret = slim_false;
			return ret;
		}
	}

	lt_s = 0;
	rb_s = 0;

	/* determine increasing or decreasing amount of X or Y*/
	if(in_edge == SLIM_STYLE_TOP || in_edge == SLIM_STYLE_BOTTOM){
		SLIM_ASSERT((lt_dy != 0 && rb_dy != 0));
		if( lt_dy != 0 && lt_dx > lt_dy){
			lt_s = lt_v * lt_dx / lt_dy;
			lt_dx = lt_dx % lt_dy;
		}
		if( rb_dy != 0 && rb_dx > rb_dy){
			rb_s = rb_v * rb_dx / rb_dy;
			rb_dx = rb_dx % rb_dy;
		}
	}else if(in_edge == SLIM_STYLE_LEFT || in_edge == SLIM_STYLE_RIGHT){
		SLIM_ASSERT((lt_dx != 0 && rb_dx != 0));
		if(lt_dx != 0 && lt_dy > lt_dx){
			lt_s = lt_v * lt_dy / lt_dx;
			lt_dy = lt_dy % lt_dx;
		}
		if(rb_dx != 0 && rb_dy > rb_dx){
			rb_s = rb_v * rb_dy / rb_dx;
			rb_dy = rb_dy % rb_dx;
		}
	}

	if(in_edge == SLIM_STYLE_TOP || in_edge == SLIM_STYLE_BOTTOM){
		*out_width = lt_dy;
		*out_lt_mod = lt_dx;
		*out_rb_mod = rb_dx;
	}else if(in_edge == SLIM_STYLE_LEFT|| in_edge == SLIM_STYLE_RIGHT){
		*out_width = lt_dx;
		*out_lt_mod = lt_dy;
		*out_rb_mod = rb_dy;
	}

	*out_lt_v = lt_v;
	*out_rb_v = rb_v;
	*out_lt_s = lt_s;
	*out_rb_s = rb_s;

	return ret;
}

static void
wave_pws_calc_ext_border_param(slim_int in_edge, slim_int* in_points, slim_int in_piece, slim_int *out_outer_lt,
				 slim_int *out_outer_rb, slim_int *out_inner_lt, slim_int *out_inner_rb, slim_int *out_draw_space)
{
	slim_int outer_lt, outer_rb, inner_lt, inner_rb, temp;
	slim_int draw_space;

	outer_lt = outer_rb = inner_lt = inner_rb = 0;

	/* determine inner_points and outer_points of trapezoid */
	switch(in_edge){
	case SLIM_STYLE_TOP:
		outer_lt = in_points[BORDER_RECT_TOP_LEFT_X];
		outer_rb = in_points[BORDER_RECT_TOP_RIGHT_X];
		inner_lt = in_points[BORDER_RECT_BOTTOM_LEFT_X];
		inner_rb = in_points[BORDER_RECT_BOTTOM_RIGHT_X];
		break;
	case SLIM_STYLE_BOTTOM:
		outer_lt = in_points[BORDER_RECT_BOTTOM_LEFT_X];
		outer_rb = in_points[BORDER_RECT_BOTTOM_RIGHT_X];
		inner_lt = in_points[BORDER_RECT_TOP_LEFT_X];
		inner_rb = in_points[BORDER_RECT_TOP_RIGHT_X];
		break;
	case SLIM_STYLE_LEFT:
		outer_lt = in_points[BORDER_RECT_TOP_LEFT_Y];
		outer_rb = in_points[BORDER_RECT_BOTTOM_LEFT_Y];
		inner_lt = in_points[BORDER_RECT_TOP_RIGHT_Y];
		inner_rb = in_points[BORDER_RECT_BOTTOM_RIGHT_Y];
		break;
	case SLIM_STYLE_RIGHT:
		outer_lt = in_points[BORDER_RECT_TOP_RIGHT_Y];
		outer_rb = in_points[BORDER_RECT_BOTTOM_RIGHT_Y];
		inner_lt = in_points[BORDER_RECT_TOP_LEFT_Y];
		inner_rb = in_points[BORDER_RECT_BOTTOM_LEFT_Y];
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	/*calcurate draw space*/
	draw_space = outer_rb - outer_lt;

	/*if piece is too big (border is too wide) */
	if(draw_space < (in_piece * 2)){
		temp = inner_rb;
		inner_rb = inner_lt;
		inner_lt = temp;
	}else{
		inner_lt = outer_lt + in_piece;
		inner_rb = outer_rb - in_piece;
	}

	*out_outer_lt = outer_lt;
	*out_outer_rb = outer_rb;
	*out_inner_lt = inner_lt;
	*out_inner_rb = inner_rb;
	*out_draw_space = draw_space;
}

static slim_bool
wave_pws_calc_border_space(slim_int in_draw_space, slim_int in_piece, slim_int *inout_space, slim_int *out_piece_num, slim_int *out_mod)
{
	slim_bool ret = slim_true;
	slim_int space = *inout_space;/* space size */
	slim_int piece_num = 0;/* the number of dott or dash */
	slim_int mod = 0;

	if(in_draw_space > space ){
		if(in_piece + space <= 0){
			ret = slim_false;
			return ret;
		}
		piece_num = (in_draw_space - space) / (in_piece + space);
		/* set piece_num 1 for better looking if it has space for one piece */
		if(piece_num == 0 ){
			if( in_draw_space > in_piece + space){
				piece_num = 1;
			}
		}
		/* calcurate space size */
		space = (in_draw_space - in_piece * piece_num ) / ( piece_num +1 );
		mod = (in_draw_space - in_piece * piece_num ) % ( piece_num +1 );
	}else{
		ret = slim_false;
	}

	*inout_space = space;
	*out_piece_num = piece_num;
	*out_mod = mod;

	return ret;
}

static void
wave_pws_calc_border_next_point(slim_int *inout_draw_point, slim_int *inout_cnt, slim_int in_s, slim_int in_mod,
							 slim_int in_v, slim_int in_d)
{
	slim_int draw_point = *inout_draw_point;
	slim_int cnt = *inout_cnt;

	/* move to next draw point for each inc/dec amount */
  	draw_point += in_s;
	cnt += in_mod;
	if (cnt >= in_d){
		draw_point += in_v;
		cnt -= in_d;
	}

	 *inout_draw_point = draw_point;
	 *inout_cnt = cnt;
}


static void
wave_pws_draw_ext_border(TAWSDrawContext in_dc, slim_int in_edge, slim_int *in_points, TColor in_color, slim_int in_style)
{
	TRect r;
	TGraphics *g = (TGraphics *)in_dc;
	slim_int point, lt_point, rb_point, lt_v, rb_v, lt_cnt, rb_cnt, lt_s, rb_s;
	slim_int piece, space, space_mod; /* piece is a size of dash or dott */
	slim_int outer_lt_point, outer_rb_point, inner_lt_point, inner_rb_point;
	slim_int draw_space, begin_point, end_point, width, lt_mod, rb_mod;
	slim_int piece_num;
	slim_int point_v;

	lt_point = rb_point = lt_v = rb_v = lt_cnt = rb_cnt = lt_s = rb_s = 0;
	begin_point = end_point = piece_num = 0;
	point_v = 1;

	TGraphics_SetColor(g,in_color);
	/* determine drawing parameter */
	if(in_edge == SLIM_STYLE_TOP || in_edge == SLIM_STYLE_BOTTOM){
		lt_point = in_points[BORDER_RECT_TOP_LEFT_X];
		rb_point = in_points[BORDER_RECT_TOP_RIGHT_X] + ((in_edge == SLIM_STYLE_BOTTOM) ? 1 : 0);
		begin_point = in_points[BORDER_RECT_TOP_LEFT_Y];
		end_point = in_points[BORDER_RECT_BOTTOM_RIGHT_Y];
	}else if(in_edge == SLIM_STYLE_RIGHT || in_edge == SLIM_STYLE_LEFT){
		lt_point = in_points[BORDER_RECT_TOP_LEFT_Y];
		rb_point = in_points[BORDER_RECT_BOTTOM_LEFT_Y] + ((in_edge == SLIM_STYLE_RIGHT) ? 1 : 0);
		begin_point = in_points[BORDER_RECT_TOP_LEFT_X];
		end_point = in_points[BORDER_RECT_TOP_RIGHT_X];
	}
	if(!wave_pws_calc_border_param(in_points, in_edge, &width, &lt_mod, &rb_mod, &lt_v, &rb_v, &lt_s, &rb_s))
		return;

	/* determine piece size*/
	piece = space = width;
	if(in_style == SLIM_STYLE_ENUM_DASHED){
		piece = width * 5 / 2;
	}

	/* determine drawing point */
	wave_pws_calc_ext_border_param(in_edge, in_points, piece, &outer_lt_point, &outer_rb_point, &inner_lt_point, &inner_rb_point, &draw_space);

	/* draw top and bottom corner */
	point = begin_point;
	while (point != end_point){
		if(in_edge == SLIM_STYLE_TOP || in_edge == SLIM_STYLE_BOTTOM){
			if(lt_point < (outer_lt_point + piece)){
				TRect_SetXYXY(&r, lt_point, point, inner_lt_point, point + 1);
				TGraphics_FillRect(g, &r);
			}
			if( rb_point > (outer_rb_point - piece)){
				TRect_SetXYXY(&r, inner_rb_point, point, rb_point, point + 1);
				TGraphics_FillRect(g,&r);
			}
		}else if(in_edge == SLIM_STYLE_RIGHT || in_edge == SLIM_STYLE_LEFT){
			if(lt_point < (outer_lt_point + piece)){
				TRect_SetXYXY(&r, point, lt_point, point + 1, inner_lt_point);
				TGraphics_FillRect(g, &r);
			}
			if( rb_point > (outer_rb_point - piece)){
				TRect_SetXYXY(&r, point, inner_rb_point, point + 1, rb_point);
				TGraphics_FillRect(g,&r);
			}
		}

		/* move to next draw point */
		point += point_v;
		wave_pws_calc_border_next_point(&lt_point, &lt_cnt, lt_s, lt_mod, lt_v, width);
		wave_pws_calc_border_next_point(&rb_point, &rb_cnt, rb_s, rb_mod, rb_v, width);
	}

	draw_space -= 2*piece;
	if(draw_space <= 0)
		return;

	/* determine space size and piece num*/
	if(!wave_pws_calc_border_space(draw_space, piece, &space, &piece_num, &space_mod))
		return;

	/* draw piece and spaces */
	lt_point = outer_lt_point + piece;
	point = begin_point;

	while(piece_num > 0 ){
		lt_point += space;
		if(space_mod > 0){
			lt_point +=1;
			space_mod--;
		}

		TGraphics_SetColor(g,in_color);
		if(in_edge == SLIM_STYLE_TOP || in_edge == SLIM_STYLE_BOTTOM){
			TRect_SetXYXY(&r, lt_point, point, lt_point + piece, point + width);
		}else if(in_edge == SLIM_STYLE_RIGHT || in_edge == SLIM_STYLE_LEFT){
			TRect_SetXYXY(&r, point, lt_point, point + width, lt_point + piece);
		}

		TGraphics_FillRect(g, &r);
		lt_point += piece;

		piece_num--;
	}
}

static void
wave_pws_draw_line_border(TAWSDrawContext in_dc, slim_int in_edge, slim_int *in_points, TColor in_color, slim_int in_style)
{
	TRect r;
	slim_int point, lt_point, rb_point, lt_v, rb_v, point_v, lt_cnt, rb_cnt, lt_s, rb_s;
	TColor lt_color,rb_color; /* lt_color is left & top color rb_color is right & bottom */
	TGraphics *g = (TGraphics *)in_dc;
	slim_int line_num;
	slim_int begin_point, end_point, width, lt_mod, rb_mod;

	line_num = 1;
	point_v = 1;
	lt_point = rb_point = lt_v = rb_v = lt_cnt = rb_cnt = lt_s = rb_s = 0;
	begin_point = end_point = 0;

	wave_pws_calc_border_color(in_edge,in_style,in_color,&lt_color,&rb_color);
	/* determine drawing parameter */
	if(in_edge == SLIM_STYLE_TOP || in_edge == SLIM_STYLE_BOTTOM){
		lt_point = in_points[BORDER_RECT_TOP_LEFT_X];
		rb_point = in_points[BORDER_RECT_TOP_RIGHT_X] + ((in_edge == SLIM_STYLE_BOTTOM) ? 1 : 0);
		begin_point = in_points[BORDER_RECT_TOP_LEFT_Y];
		end_point = in_points[BORDER_RECT_BOTTOM_RIGHT_Y];
	}else if(in_edge == SLIM_STYLE_RIGHT || in_edge == SLIM_STYLE_LEFT){
		lt_point = in_points[BORDER_RECT_TOP_LEFT_Y];
		rb_point = in_points[BORDER_RECT_BOTTOM_LEFT_Y] + ((in_edge == SLIM_STYLE_RIGHT) ? 1 : 0);
		begin_point = in_points[BORDER_RECT_TOP_LEFT_X];
		end_point = in_points[BORDER_RECT_TOP_RIGHT_X];
	}
	if(!wave_pws_calc_border_param(in_points, in_edge, &width, &lt_mod, &rb_mod, &lt_v, &rb_v, &lt_s, &rb_s))
		return;

	/* draw border */
	TGraphics_SetColor(g,lt_color);
	point = begin_point;
	while (point != end_point){
		if(in_edge == SLIM_STYLE_TOP || in_edge == SLIM_STYLE_BOTTOM){
			TRect_SetXYXY(&r, lt_point, point, rb_point, point + 1);
		}else if(in_edge == SLIM_STYLE_RIGHT || in_edge == SLIM_STYLE_LEFT){
			TRect_SetXYXY(&r, point, lt_point, point + 1, rb_point);
		}

		if(!(in_style == SLIM_STYLE_ENUM_DOUBLE && line_num == 2)){
			TGraphics_FillRect(g, &r);
		}

		/* move to next draw point */
		point += point_v;
		wave_pws_calc_border_next_point(&lt_point, &lt_cnt, lt_s, lt_mod, lt_v, width);
		wave_pws_calc_border_next_point(&rb_point, &rb_cnt, rb_s, rb_mod, rb_v, width);

		if( (in_style != SLIM_STYLE_ENUM_DOUBLE) && ( point > ( begin_point + (width / 2)) ) && line_num == 1){
			TGraphics_SetColor(g,rb_color);
			line_num++;
		}

		/* change color for border-slt_pointle-double */
		if( in_style == SLIM_STYLE_ENUM_DOUBLE){
			if( ( point > ( begin_point + (width / 3)) ) && line_num == 1) {
				line_num++;
			}else if( ( point > ( begin_point + (width * 2 / 3)) ) && line_num == 2) {
				line_num++;
			}
		}
	}
}

void
WavePWS_DrawBorder(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_style)
{
	slim_int points[BORDER_RECT_COORDINATES];	/* (0,1)=left-top (2,3)=right-top (4,5)=right-bottom (6,7)=left-bottom */
	slim_int i,j,tmp;
	slim_int width[4]; /* "4" includes top, bottom, right, left */
	slim_int edge[4];

	/* if inner_rect is bigger than  or equal outer_rect */
	if( TRect_IsEqual(in_outer_r, in_inner_r) ){
		return;
	}
	if (!TRect_IsRectIn(in_outer_r, in_inner_r) ){
		SLIM_ASSERT(slim_false);
		return;
	}

	width[0] = SLIM_ABS(in_inner_r->fY - in_outer_r->fY);
	edge[0] = SLIM_STYLE_TOP;
	width[1] = SLIM_ABS((in_outer_r->fX + in_outer_r->fWidth) - (in_inner_r->fX + in_inner_r->fWidth));
    edge[1] = SLIM_STYLE_RIGHT;
	width[2] = SLIM_ABS((in_outer_r->fY + in_outer_r->fHeight) - (in_inner_r->fY + in_inner_r->fHeight));
	edge[2] = SLIM_STYLE_BOTTOM;
	width[3] = SLIM_ABS(in_inner_r->fX - in_outer_r->fX);
	edge[3] = SLIM_STYLE_LEFT;

	/* It rearranges into small order. */
	for (i=0;i<4;i++){
		for(j=i+1;j<4;j++){
			if(width[i] < width[j]){
				tmp = width[j];
				width[j] = width[i];
				width[i] = tmp;

				tmp = edge[j];
				edge[j] = edge[i];
				edge[i] = tmp;
			}
		}
	}

	for(i = 0;i < 4;i++){
		if (in_color[edge[i]] != SLIM_COLOR_TRANSPARENT){
			if(wave_pws_calc_border_coordinate(in_inner_r,in_outer_r, edge[i], points)){
				if(in_style[edge[i]] == SLIM_STYLE_ENUM_DOTTED || in_style[edge[i]] == SLIM_STYLE_ENUM_DASHED){
					wave_pws_draw_ext_border(in_dc, edge[i], points, in_color[edge[i]], in_style[edge[i]]);
				}else{
					wave_pws_draw_line_border(in_dc, edge[i], points, in_color[edge[i]], in_style[edge[i]]);
				}
			}
		}
	}

}

void
WavePWS_GetSymbolMarkerMetrics(TAWSPane in_pane, TAWSFont in_font, slim_int in_symbol,
	slim_int *out_width, slim_int *out_ascent, slim_int *out_descent)
{
	TFontDatabaseFont *db_font;
	TAWSInterface *awsif;
	TBrowserPane *pane;
	TPageDepot *depot;
	TFontStyle font_style;
	TPageFont *page_font;
	slim_char *family;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	/*TBrowser *browser;*/
#else
	TBrowser *browser;
#endif
	slim_int width, sz, charset;
	slim_pix pix;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	TPaneCompo_Browser(in_pane);
#else
	browser = TPaneCompo_Browser(in_pane);
#endif
	pane = TPaneCompo_BrowserPane(in_pane);
	depot = TBrowserPane_PageDepot(pane);
	awsif = TPageDepot_AWSIF(depot);
	charset = TWnd_Charset(in_pane);
	font_style.fFontSize = SLIM_FONT_SIZE_MEDIUM;
	font_style.fFontSizeAdjust = 0;
	font_style.fFontStretch = SLIM_FONT_STRETCH_NORMAL;
	font_style.fFontStyle = SLIM_FONT_STYLE_NORMAL;
	font_style.fFontVariant = SLIM_FONT_VARIANT_NORMAL;
	font_style.fFontWeight = SLIM_FONT_WEIGHT_NORMAL;
	family = slim_nil;

	pix = TPageDepot_FindFont(depot, slim_nil, &font_style, 0, charset);	/* Ugh!: 0?? */
	if (pix == slim_pix_nil){
		sz = TFontDatabase_GetActualFontSize(awsif->fFontDatabase, pane, SLIM_FONT_SIZE_MEDIUM);
		db_font = TFontDatabase_FindFont(awsif->fFontDatabase, family, &font_style, sz, charset);
/*		width = db_font->fFontMetricsInfo->fHeight / 2; */
		width = (db_font->fFontMetricsInfo->fAscent + db_font->fFontMetricsInfo->fDescent) / 3;
	}else{
		page_font = TPageDepot_LockItem(depot, pix);
/*		width = page_font->fFontMetricsInfo.fHeight / 2;*/
		width = (page_font->fFontMetricsInfo.fAscent + page_font->fFontMetricsInfo.fDescent) / 3;
		TPageDepot_UnlockItem(depot, pix);
	}

	*out_width = width; *out_ascent = width; *out_descent = 0;
}

void
WavePWS_DrawSymbolMarker(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color)
{
	TGraphics_SetColor((TGraphics *)in_dc, in_color);
	switch (in_symbol) {
	case SLIM_STYLE_ENUM_DISC:
		TGraphics_FillArc((TGraphics *)in_dc, in_r, 0, 360);
		break;
	case SLIM_STYLE_ENUM_CIRCLE:
		TGraphics_FrameArc((TGraphics *)in_dc, in_r, 0, 360);
		break;
	case SLIM_STYLE_ENUM_SQUARE:
	default:
		TGraphics_FillRect((TGraphics *)in_dc, in_r);
		break;
	}
}

void
WavePWS_ScrollPane(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_rect, slim_int in_dx, slim_int in_dy)
{
	TWnd pane, window;
	TRect cr, fr, r[4];
	slim_int n;

	pane = (TWnd)in_pane;
	TPaneCompo_PWSScroll(pane, in_dx, in_dy, (TGraphics *)in_dc);
	window = TPaneCompo_WindowCompo(pane);
	if (TWindowCompo_RootPane(window) != pane) {
		TWindowCompo_SetFocusFrameRect(window);
	}

	/* inval scrollbar */
	TWnd_ContentRect(pane, &cr);
	TWnd_FrameRectX(pane, &fr, pane);
	n = TRect_SubRect(&fr, &cr, r);
	while (n > 0){
		n--;
		TWnd_InvalRect(pane, &r[n]);
	}
}

void
WavePWS_GetClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *out_r)
{
	TGraphics *g = (TGraphics *)in_dc;

	TGraphics_ClipRect(g, out_r);
}

void
WavePWS_SetClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r)
{
	TGraphics *g = (TGraphics *)in_dc;

	TGraphics_SetClipRect(g, in_r);
}

static void
WavePWS_SetCursor(TAWSWindow in_window, TAWSPane in_pane, TAWSCursorInfo *in_info)
{
	TWave *wave = TWnd_Wave((TWnd)in_pane);
	slim_int shape;

	shape = TAWSCursorInfo_StyleShape(in_info);
	if (shape == SLIM_CURSOR_SHAPE_AUTO) {
		shape = TAWSCursorInfo_ContextShape(in_info);
	}

	switch (shape){
	case SLIM_CURSOR_SHAPE_POINTER:
	case SLIM_CURSOR_SHAPE_HAND:
		TWave_Cursor_SetShape(wave, 1);
		break;
	default:
		TWave_Cursor_SetShape(wave, 0);
		break;
	}
}

static slim_bool
WavePWS_WMLDoButtonAdd(TAWSPane in_pane, slim_char *in_label, slim_int in_len, slim_int in_charset, slim_int in_type, slim_bool in_optional, slim_pix in_target)
{
#ifdef SLIM_CONFIG_USE_WML
	TWMLSupport support;

	if (in_optional){
		/*
		WAP-191-WML-20000219-a.pdf
		9.7 The Do Element
		optional=boolean
		If this attribute has a value of true, the user agent may ignore this element.
		*/
		return slim_true;
	}

	support = TPaneCompo_WMLSupport(in_pane);
	if(!support){
		support = WMLSupport_New(in_pane);
		if(!support)
			return slim_false;
		TPaneCompo_SetWMLSupport(in_pane, support);
	}
	return TWMLSupport_DoButtonAdd(support, in_pane, in_label, in_len, in_charset, in_type, in_optional, in_target);
#else
	return slim_false;
#endif
}

static void
WavePWS_WMLDoButtonRemoveAll(TAWSPane in_pane)
{
#ifdef SLIM_CONFIG_USE_WML
	TWMLSupport support;
	support = TPaneCompo_WMLSupport(in_pane);
	if(support){
		TWMLSupport_Delete(support);
		TPaneCompo_SetWMLSupport(in_pane, slim_nil);
	}
#endif
}

#ifdef SLIM_CONFIG_DEBUG
static void
WavePWS_FrameRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_thick, TColor in_color)
{
	TRect inner;
	TColor col[5];

	inner = *in_r;
	if (in_thick == 0)
		in_thick = 1;
	TRect_Inset(&inner, in_thick, in_thick);
	col[0] = col[1] = col[2] = col[3] = in_color;
	WavePWS_DrawBorder (in_pane, in_dc, in_r, &inner, col, slim_nil);
}

#ifdef SLIM_CONFIG_USE_HBBTV
void NotifyElement(TBrowserPane *in_pane, slim_pix in_pix);

#else /* SLIM_CONFIG_USE_HBBTV */

void NotifyElement(TBrowserPane *in_pane, slim_pix in_pix) 
{
	/* dummy function - no notification needed */
}
#endif /* SLIM_CONFIG_USE_HBBTV */

static void
WavePWS_NotifyElement(TAWSPane in_pane, slim_pix in_pix)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    /*Ugh: ugly cast*/
	NotifyElement( (TBrowserPane *)in_pane, in_pix);
#endif
}
#endif

void
WavePWS_NotifyFocus(TAWSWindow in_window, TAWSPane in_pane, TAWSControl in_control, TAWSWindow in_blur_window, TAWSPane in_blur_pane, TAWSControl in_bulr_control)
{
	/* ???? */
}

static void
WavePWS_CopyArea(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy)
{
	TRect original;
	TGraphics *g = (TGraphics *)in_dc;

	TGraphics_ClipRect(g, &original);
	TGraphics_SetClipRect(g, in_r);
	TGraphics_CopyArea(g, in_r, in_dx, in_dy);
	TGraphics_SetClipRect(g, &original);
}

/* PWSInterface Printer API */
void
WavePWS_PrinterSetPaneTitle(TAWSPane in_pane, TString in_title, slim_int in_charset)
{
}

void
WavePWS_PrinterNotifyFocus(TAWSWindow in_window, TAWSPane in_pane, TAWSControl in_control, TAWSWindow in_blur_window, TAWSPane in_blur_pane, TAWSControl in_bulr_control)
{
}

TAWSFont
WavePWS_EmbedFindFont(TAWSPane in_pane, TFontDatabaseFont *in_arg, slim_int in_actualsize,
	slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset)
{
	TGraphics dc;
	TWnd pane = (TWnd)in_pane;
	slim_int font_size;
	TFont font;

	font_size = in_font_style->fFontSize;
	in_font_style->fFontSize = in_actualsize;

	TWnd_CreateTemporaryGraphics(pane, &dc);
	font = TGraphics_FindFont(&dc, in_font_family, in_font_style, in_charset);
	in_font_style->fFontSize = font_size;
	return WAVE_PWS_WAVEFONT_TO_AWSFONT(font);
}

void
WavePWS_EmbedForgetFont(TAWSFont in_font)
{
}

void
WavePWS_EmbedBitBlt(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_dest, slim_int in_src_x, slim_int in_src_y)
{
	TGraphics *g = (TGraphics *)in_dc;
	TRect r;

	if (in_dest->fWidth <= 0 || in_dest->fHeight <= 0)
		return;

	TRect_SetXYWH(&r, in_src_x, in_src_y, in_dest->fWidth, in_dest->fHeight);
	TGraphics_BitBlt(g, in_dest, in_pixmap, &r);
}

slim_char *
WavePWS_EmbedAllocTmpFilename(void)
{
	SLIM_ASSERT(slim_false);
	return slim_nil;
}


void
WavePWS_EmbedFreeTmpFilename(slim_char *in_filename)
{
	SLIM_ASSERT(slim_false);
}

slim_bool
TWave_PWSInterface_callback(TPWSGlobalContext *in_global, slim_opaque in_arg)
{

#ifdef SLIM_CONFIG_USE_OFFSCREEN
	TPWSGlobalContext_SetDrawTextToOffScreenProc(in_global, WavePWS_DrawTextToOffScreen);
#endif

	return slim_true;
}

#ifdef STB_EXT_OFFSCREEN
extern void wave_AlphaBlend2Screen_OffScreen(TPWSOffScreen self, TRect *in_dest, slim_int in_src_x, slim_int in_src_y, slim_int in_alpha);

void
WavePWS_AlphaBlendOffScreen_Ext(TAWSPane in_pane, TAWSDrawContext in_dc, TPWSOffScreen in_offscreen, TRect *in_dest, slim_int in_src_x, slim_int in_src_y, slim_int in_alpha) 
{
	if (in_dest->fWidth <= 0 || in_dest->fHeight <= 0)
		return;

	if (in_alpha == SLIM_COLOR_ALPHA_TRANSPARENT) {
		return;
	}

	wave_AlphaBlend2Screen_OffScreen(in_offscreen, in_dest, in_src_x, in_src_y, in_alpha);
}

#endif /* STB_EXT_OFFSCREEN */

/*		*/
/*	API	*/
/*		*/
SLIM_API slim_bool
TWave_PWSInterface_Initialize(TWave *self, slim_int in_device_type,  TPWSInterface *out_pwsif, TPWSEmbedInterface *out_embedif)
{
	/* tidy pws interface */
	TPWSInterface_Init(out_pwsif);

	/* setup pws */
	out_pwsif->fFontDatabase				= (TFontDatabase *)&cSlim_WavePWSFontDB;
	out_pwsif->fFindFontProc				= WavePWS_FindFont;
	out_pwsif->fForgetFontProc				= WavePWS_ForgetFont;
	out_pwsif->fGetFontMetricsInfoProc		= WavePWS_GetFontMetricsInfo;
	out_pwsif->fGetCharsWidthProc			= WavePWS_GetCharsWidth;
	out_pwsif->fGetFontCharWidthInfoProc	= WavePWS_GetFontCharWidthInfo;
	out_pwsif->fGetDrawContextProc			= WavePWS_GetDrawContext;
	out_pwsif->fReleaseDrawContextProc		= WavePWS_ReleaseDrawContext;
	out_pwsif->fDrawTextProc				= WavePWS_DrawText;
	out_pwsif->fSetBrowserPaneProc			= WavePWS_SetBrowserPane;
	out_pwsif->fGetPaneGeometryProc			= WavePWS_GetPaneGeometry;
	out_pwsif->fGetPaneVirtualGeometryProc	= WavePWS_GetPaneVirtualGeometry;
	out_pwsif->fGetPaneScrollBarSizeProc	= WavePWS_GetPaneScrollBarSize;
	out_pwsif->fGetPanePositionProc			= WavePWS_GetPanePosition;
	out_pwsif->fFillRectProc				= WavePWS_FillRect;
	out_pwsif->fBitBltProc					= WavePWS_BitBlt;
#ifdef USE_EXT_RESIZE
    out_pwsif->fStretchBitBltProc           = WavePWS_StretchBitBlt;
#endif  /*USE_EXT_RESIZE*/
#ifdef SLIM_CONFIG_USE_OFFSCREEN
#ifdef STB_EXT_OFFSCREEN
	out_pwsif->fAlphaBlendOffScreenProc		 = WavePWS_AlphaBlendOffScreen_Ext;
#else
	out_pwsif->fAlphaBlendOffScreenProc		= WavePWS_AlphaBlendOffScreen;
#endif
#endif
	out_pwsif->fTilePixelMapProc			= WavePWS_TilePixelMap;
	out_pwsif->fInvalRectProc				= WavePWS_InvalRect;
	out_pwsif->fUpdatePaneProc				= WavePWS_UpdatePane;
	out_pwsif->fNewWindowProc				= WavePWS_NewWindow;
	out_pwsif->fDeleteWindowProc			= WavePWS_DeleteWindow;
	out_pwsif->fShowPaneScrollProc			= WavePWS_ShowPaneScroll;
	out_pwsif->fDrawBorderProc				= WavePWS_DrawBorder;
	out_pwsif->fGetClipRectProc				= WavePWS_GetClipRect;
	out_pwsif->fSetClipRectProc				= WavePWS_SetClipRect;
	out_pwsif->fSetCursorProc				= WavePWS_SetCursor;
	out_pwsif->fDrawFocusOutlineProc		= WavePWS_DrawFocusOutline;
	out_pwsif->fGetSymbolMarkerMetricsProc	= WavePWS_GetSymbolMarkerMetrics;
	out_pwsif->fDrawSymbolMarkerProc		= WavePWS_DrawSymbolMarker;
	out_pwsif->fScrollPaneProc				= WavePWS_ScrollPane;
	out_pwsif->fWMLDoButtonAddProc			= WavePWS_WMLDoButtonAdd;
	out_pwsif->fWMLDoButtonRemoveAllProc	= WavePWS_WMLDoButtonRemoveAll;
	out_pwsif->fCopyAreaProc				= WavePWS_CopyArea;
#ifdef SLIM_CONFIG_DEBUG
	out_pwsif->fFrameRectProc				= WavePWS_FrameRect;
	out_pwsif->fNotifyElementProc			= WavePWS_NotifyElement;
#endif

	switch (in_device_type) {
	case SLIM_AWS_DEVICE_DISPLAY:
		out_pwsif->fSetPaneTitleProc		= WavePWS_SetPaneTitle;
		out_pwsif->fNotifyFocusProc			= WavePWS_NotifyFocus;
		break;
	case SLIM_AWS_DEVICE_PRINTER:
		out_pwsif->fSetPaneTitleProc		= WavePWS_PrinterSetPaneTitle;
		out_pwsif->fNotifyFocusProc			= WavePWS_PrinterNotifyFocus;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	if (out_embedif) {
		TPWSEmbedInterface_Init(out_embedif);
		out_embedif->fAWSIF				= out_pwsif;
		out_embedif->fFontDatabase		= out_pwsif->fFontDatabase;
		out_embedif->fFindFontProc		= WavePWS_EmbedFindFont;
		out_embedif->fForgetFontProc	= WavePWS_EmbedForgetFont;
		out_embedif->fBitBltProc		= WavePWS_EmbedBitBlt;
		out_embedif->fAllocTmpFilename	= WavePWS_EmbedAllocTmpFilename;
		out_embedif->fFreeTmpFilename	= WavePWS_EmbedFreeTmpFilename;
	}
	return slim_true;
}

SLIM_API void
TWave_PWSInterface_Finalize(TWave *self, slim_int in_device_type, TPWSInterface *in_pwsif, TPWSEmbedInterface *in_embedif)
{
	slim_memset(in_pwsif, 0, sizeof(TPWSInterface));
	slim_memset(in_embedif, 0, sizeof(TPWSEmbedInterface));
}
/* missing newline added to satisfy ST20 compiler */

