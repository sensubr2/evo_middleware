/*
	wave_aws.c
	Copyright(c) 1996-2004 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/package/wave/waveaws.h>
#include <slim/private/package/wave/focuspol.h>

#ifdef SLIM_CONFIG_USE_PLATE
#error If you use PLATE, you mustn't compile this file.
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

/* macro */
#define WV_AWS_FILECONTROL_BUTTON_LABEL	SLIM_T("Select")

/* ROM Value */
/*			*/
SLIM_PRIVATE SLIM_ROM TFontDatabaseFont cSlim_WaveAWSFontList[] = {
	{ 0, slim_nil, 0, 0, -1, 0, slim_nil, 0, slim_nil, 0, slim_nil, 0, 0, slim_nil, slim_nil, (slim_opaque)0 },
	{ 0, slim_nil, 0, 0, -1, 0, slim_nil, 0, slim_nil, 0, slim_nil, 0, 0, slim_nil, slim_nil, (slim_opaque)1 },
};

SLIM_PRIVATE SLIM_ROM TFontDatabase cSlim_WaveAWSFontDB = {
	0,
	{ 0,48, 32, 24, 18, 16, 13, 10, 8 },

	slim_nil, 0,
	(TFontDatabaseFont *)cSlim_WaveAWSFontList, SLIM_ARRAYSIZE(cSlim_WaveAWSFontList)
};

TAWSFont
WaveAWS_FindFont(TAWSPane in_pane, TFontDatabaseFont *in_arg, slim_int in_actualsize,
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
	return WAVE_AWS_WAVEFONT_TO_AWSFONT(font);
}

void
WaveAWS_ForgetFont(TAWSFont in_font)
{
}

void
WaveAWS_GetFontMetricsInfo(TAWSPane in_pane, TAWSFont in_font, TFontMetricsInfo *out_aws_met)
{
	TFontMetrics met;
	TGraphics dc;
	TFont font;

	font = WAVE_AWS_AWSFONT_TO_WAVEFONT(in_font);
	TWnd_CreateTemporaryGraphics((TWnd)in_pane, &dc);
	TGraphics_FontMetrics(&dc, font, &met);
	out_aws_met->fAscent = met.fAscent;
	out_aws_met->fDescent = met.fDescent;
	out_aws_met->fHeight = met.fHeight;
	out_aws_met->fXHeight = met.fAscent / 2;
	out_aws_met->fLineHeight = -1;
}

slim_int
WaveAWS_GetCharsWidth(TAWSPane in_pane, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	TGraphics dc;
	TFont font;

	TWnd_CreateTemporaryGraphics((TWnd)in_pane, &dc);
	TGraphics_SetCharset(&dc, in_charset);
	font = WAVE_AWS_AWSFONT_TO_WAVEFONT(in_font);
	return TGraphics_CharsWidth(&dc, font, in_s, 0, in_len);
}

slim_bool
WaveAWS_GetFontCharWidthInfo(TAWSPane in_pane, TAWSFont in_font, slim_int in_charset, TFontCharWidthInfo *out_info)
{
#ifdef SLIM_CONFIG_USE_WAVE_AWS_FIXED_CHARWIDTHINFO
	TGraphics g;
	TFont font;

	if (out_info == slim_nil)
		return slim_false;

	TWnd_CreateTemporaryGraphics((TWnd)in_pane, &g);
	font = WAVE_AWS_AWSFONT_TO_WAVEFONT(in_font);

	return wave_aws_make_char_width_info(&g, font, in_charset, out_info);
#else
	return slim_false;
#endif
}

static void
wave_aws_update_focus_polygon(TWnd in_pane)
{
	TWaveAWSContext *awsctx;
	awsctx = TPaneCompo_WaveAWSContext(in_pane);
	if (awsctx && TWaveAWSContext_IsEnabledPolygonalFocus(awsctx)){
		/* TODO: supress recalculation & redraw */
		TBrowser *browser;
		TBrowserPane *brpane;
		TRegion rgn;

		browser = TPaneCompo_Browser(in_pane);
		brpane = TPaneCompo_BrowserPane(in_pane);
		rgn = TBrowser_Sup_CalcPaneFocusRegion(browser, brpane, slim_pix_nil);
		TWindowCompo_SetFocusRegion(TPaneCompo_WindowCompo(in_pane), in_pane, rgn);
	}
}

TAWSDrawContext
WaveAWS_GetDrawContext(TAWSPane in_pane, TRect *in_r)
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
			if (g->fVisibleRegion) {
				TRegion_MakeEmpty(g->fVisibleRegion);
			}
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
WaveAWS_ReleaseDrawContext(TAWSPane in_pane, TAWSDrawContext in_dc)
{
	TWnd pane = (TWnd)in_pane;
	TGraphics *g = (TGraphics*)in_dc;
	if (g) {
		wave_aws_update_focus_polygon(pane);

		TWave_Event_FlushPaintEvent(TWnd_Wave((TWnd)in_pane));
		TGraphics_Unlock(g, WAVE_LOCK_SCREEN_PAINT);
		TWnd_DisposeGraphics(pane, g);
		slim_memory_free(g);
	}
}

void
WaveAWS_DrawText(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color, slim_int in_mode)
{
	TFont font;
	TGraphics *g = (TGraphics *)in_dc;

	font = WAVE_AWS_AWSFONT_TO_WAVEFONT(in_font);
	TGraphics_SetColor(g, in_color);
	TGraphics_SetCharset(g, in_charset);
	TGraphics_SetFont(g, font);
	TGraphics_DrawChars(g, in_s, 0, in_len, in_x, in_y);
}

void
WaveAWS_SetBrowserPane(TAWSPane in_aws_pane, TBrowserPane *in_browser_pane)
{
	TWnd pane = (TWnd)in_aws_pane;
	TPaneCompo_SetBrowserPane(pane, in_browser_pane);
}

void
WaveAWS_GetPaneGeometry(TAWSPane in_pane, slim_int *out_width, slim_int *out_height)
{
	TWnd wnd = (TWnd)in_pane;
	TRect r;

	TWnd_ContentRect(wnd, &r);
	*out_width = r.fWidth;
	*out_height = r.fHeight;
}

void
WaveAWS_GetPaneVirtualGeometry(TAWSPane in_pane, slim_int *out_width, slim_int *out_height)
{
	TWnd pane = (TWnd)in_pane;
	TWnd window;
	TBrowserPane *browser_pane;
	TBrowserWindow *bw;

	window = TPaneCompo_WindowCompo(pane);
	browser_pane = TPaneCompo_BrowserPane(in_pane);
	bw = TBrowserPane_BrowserWindow(browser_pane);

	TPaneCompo_VirtualGeometry(in_pane, out_width, out_height);
}

void
WaveAWS_GetPaneScrollBarSize(TAWSPane in_pane, slim_int *out_vscrollbar_width, slim_int *out_hscrollbar_height)
{
	TWnd pane = (TWnd)in_pane;
	TWave *wave;

	wave = TWnd_Wave(pane);
	*out_vscrollbar_width = TWave_GUIStyle_SystemStyle(wave)->fScroll.fScrollSize;
	*out_hscrollbar_height = TWave_GUIStyle_SystemStyle(wave)->fScroll.fScrollSize;
}

slim_bool
WaveAWS_GetPanePosition(TAWSPane in_pane, TAWSPane in_base_pane, slim_int in_flag, slim_int *out_x, slim_int *out_y)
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
WaveAWS_FillRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, TColor in_color)
{
	TGraphics *g = (TGraphics *)in_dc;

	TGraphics_SetColor(g, in_color);
	TGraphics_FillRect(g, in_r);
}

void
WaveAWS_BitBlt(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_dest, slim_int in_src_x, slim_int in_src_y)
{
	TGraphics *g = (TGraphics *)in_dc;
	TRect r;

	if (in_dest->fWidth <= 0 || in_dest->fHeight <= 0)
		return;

	TRect_SetXYWH(&r, in_src_x, in_src_y, in_dest->fWidth, in_dest->fHeight);
	TGraphics_BitBlt(g, in_dest, in_pixmap, &r);
}

void
WaveAWS_TilePixelMap(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r,
	slim_int in_pos_x, slim_int in_pos_y,
	slim_bool in_repeat_x, slim_bool in_repeat_y)
{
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
			WaveAWS_BitBlt(in_pane, in_dc, in_pixmap, &rr, rr.fX - r.fX, rr.fY - r.fY);
			if (!in_repeat_x)
				break;
		}
		if (!in_repeat_y)
			break;
	}
}

void
WaveAWS_InvalRect(TAWSPane in_pane, TRect *in_r)
{
	TWnd wnd = (TWnd)in_pane;
	TPaneCompo_AWSInvalRect(wnd, in_r);
}

void
WaveAWS_UpdatePane(TAWSPane in_aws_pane)
{
	TBrowserWindow *bw;
	TBrowserPane *bp;
	TWnd pane;
	TWnd window;
	TWnd focused;

	pane = (TWnd)in_aws_pane;
	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(TWnd_Wave(pane))));
	window = TPaneCompo_WindowCompo(pane);
	SLIM_ASSERT(TWnd_IsInstanceOf(window, TWave_WindowCompo_ClassHandle(TWnd_Wave(window))));
	wave_aws_update_focus_polygon(pane);
	TWave_Event_FlushPaintEvent(TWnd_Wave(pane));

	bw = TWindowCompo_BrowserWindow(window);
	bp = TBrowserWindow_FocusedPane(bw);
	focused = TBrowserPane_AWSPane(bp);
	if (TWindowCompo_FocusedPane(window) != focused) {
		TWindowCompo_SetPaneFocus(window, focused);
	}
}

struct TWaveAWSDotStyle_ {
	slim_int fLen1;
	slim_int fLen2;
	slim_int fBaseColor;
};
typedef struct TWaveAWSDotStyle_ TWaveAWSDotStyle;

static TColor
wave_aws_dotted_pen(slim_opaque in_context, slim_int in_cnt, slim_int in_x, slim_int in_y)
{
	TWaveAWSDotStyle *style = (TWaveAWSDotStyle *)in_context;
	TColor ret = style->fBaseColor;

	if (in_cnt % (style->fLen1 + style->fLen2) < style->fLen1)
		return ret;
	else
		return SLIM_COLOR_TRANSPARENT;
}

void
WaveAWS_DrawFocusOutline(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_size)
{
	TWaveAWSContext *awsctx;
	TGraphics *g = (TGraphics *)in_dc;
	TRect r;
	TWaveAWSDotStyle style;

	awsctx = TPaneCompo_WaveAWSContext(in_pane);
	TRect_SetRect(&r, in_r);
	TRect_Inset(&r, -in_size, -in_size);

	if (awsctx && awsctx->fDrawFocusOutlinePenProc){
		TGraphics_SetPenProc(g, awsctx->fDrawFocusOutlinePenProc, awsctx->fDrawFocusOutlinePenContext);
	} else {
		style.fLen1 = 5;
		style.fLen2 = 3;
		if (awsctx) {
			style.fBaseColor = TWaveAWSContext_DrawFocusOutlineColor(awsctx);
		} else {
			style.fBaseColor = SLIM_COLOR_BLACK;
		}
		TGraphics_SetPenProc(g, wave_aws_dotted_pen, (slim_opaque)&style);
	}
	TGraphics_FrameRect(g, &r, in_size);
	TGraphics_SetPenProc(g, slim_nil, slim_nil);
}

TAWSWindow
WaveAWS_NewWindow(slim_char *in_features, TBrowserWindow **inout_window)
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
				 * Maybe you will hook TAWSInterface::fNewWindowProc in application layer,
				 * and this WaveAWS_NewWindow() will be called from the hooked function.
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
						TWindowCompo_SetPaneFocus(wc, root_pane);
						TPaneCompo_SetVirtualGeometry(root_pane, r.fWidth, r.fHeight);
						bw = TBrowser_WindowNewWithInherit(browser, (TAWSWindow)wc, (TAWSSplitter)wc, (TAWSPane)root_pane, inherit);
						if (bw) {
							TWindowCompo_SetBrowserWindow(wc, bw);
							TBrowser_PaneResize(browser, TPaneCompo_BrowserPane(root_pane));

							TWnd_Show(root_pane);
							pane = TWindowCompo_FocusedPane(wc);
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
WaveAWS_DeleteWindow(TAWSWindow in_window)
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
		 * Maybe you will hook TAWSInterface::fDeleteWindowProc in application layer.
		 * and this WaveAWS_DeleteWindow() will be called from the hooked function.
		 */
		TWindowCompo_Delete(wnd);
	}
}

void
WaveAWS_SetPaneTitle(TAWSPane in_pane, TString in_title, slim_int in_charset)
{
	TWnd wnd = (TWnd)in_pane;

	if (in_title)
		TPaneCompo_SetTitle(wnd, in_title, in_charset);
}

void
WaveAWS_ShowPaneScroll(TAWSPane in_pane, slim_int in_which, slim_bool in_show)
{
	TAWSInterface *aws_if;
	TWnd wnd = (TWnd)in_pane;
	slim_int bar;
	slim_int vbar_width;
	slim_int hbar_height;

	aws_if = TPaneCompo_BrowserPane(in_pane)->fBrowserWindow->fAWSInterface;
	if (aws_if->fGetPaneScrollBarSizeProc) {
		(*aws_if->fGetPaneScrollBarSizeProc)(in_pane, &vbar_width, &hbar_height);
	} else {
		WaveAWS_GetPaneScrollBarSize(in_pane, &vbar_width, &hbar_height);
	}
	bar = 0;
	if ((!in_show || hbar_height) && (in_which & SLIM_AWS_PANE_HSCROLL))
		bar |= WAVE_WNDFLAG_HSCROLL;
	if ((!in_show || hbar_height) && (in_which & SLIM_AWS_PANE_VSCROLL))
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

void
WaveAWS_SetPaneScrollPos(TAWSPane in_pane, slim_int in_which, slim_int in_start, slim_int in_len, slim_int in_denom)
{
	TAWSInterface *aws_if;
	TWnd wnd = (TWnd)in_pane;
	slim_int bar;
	slim_int vbar_width;
	slim_int hbar_height;

	if (in_denom == 0)
		return;

	aws_if = TPaneCompo_BrowserPane(in_pane)->fBrowserWindow->fAWSInterface;
	if (aws_if->fGetPaneScrollBarSizeProc) {
		(*aws_if->fGetPaneScrollBarSizeProc)(in_pane, &vbar_width, &hbar_height);
	} else {
		WaveAWS_GetPaneScrollBarSize(in_pane, &vbar_width, &hbar_height);
	}
	bar = 0;
	if (hbar_height && (in_which & SLIM_AWS_PANE_HSCROLL))
		bar |= WAVE_WNDFLAG_HSCROLL;
	if (vbar_width &&(in_which & SLIM_AWS_PANE_VSCROLL))
		bar |= WAVE_WNDFLAG_VSCROLL;
	if (bar == 0)
		return;

	if (in_len + in_start > in_denom){
		SLIM_ASSERT((TWnd_Flag(in_pane) & bar) == bar);
		in_len = in_denom - in_start;	/* Ugh! overflow guard. */
	}

	if (bar & WAVE_WNDFLAG_HSCROLL) {
		TWnd_ScrollSetPosWithDenom(wnd, slim_true, in_start, (in_start + in_len), in_denom);
	}
	if (bar & WAVE_WNDFLAG_VSCROLL) {
		TWnd_ScrollSetPosWithDenom(wnd, slim_false, in_start, (in_start + in_len), in_denom);
	}
}

slim_bool
WaveAWS_NewSplitPane(TAWSWindow in_window, TAWSSplitter in_splitter, TAWSPane in_base_pane, TAWSSplitter *out_splitter, TAWSPane *out_pane)
{
	TWave *wave;
	TWnd window, base_pane, pane;
	TRect r;

	base_pane = (TWnd)in_base_pane;
	window = (TWnd)in_window;
	wave = TWnd_Wave(base_pane);
	TRect_SetXYWH(&r, 0, 0, 0, 0);

	pane = TWave_PaneCompo_New(wave, in_splitter, &r);
	if (pane == slim_nil)
		return slim_false;
	TWnd_Hide(pane);
	TPaneCompo_SetWindowCompo(pane, window);
	TPaneCompo_SetBrowserPane(pane, slim_nil);
	*out_pane = (TAWSPane)pane;
	return slim_true;
}

slim_bool
WaveAWS_ApplyFrameSetSchema(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane,
					TFrameSetSchema *in_schema, TAWSSplitter *in_splitter, TAWSPane *in_pane)
{
	TWnd window, base_pane;
	TRect r;
	slim_bool focused;

	base_pane = (TWnd)in_base_pane;
	window = (TWnd)in_window;
	focused = TPaneCompo_FrameFocus(base_pane);
	if (focused) {
		TWindowCompo_SetPaneFocus(window, slim_nil);
	}

	/* setup base pane frame schema */
	if (!TPaneCompo_SetFrameSetSchema(base_pane, in_schema, (TWnd*)in_pane))
		return slim_false;


	TWnd_FrameRectX(base_pane, &r, base_pane);
	TPaneCompo_Revalidate(base_pane, r.fWidth, r.fHeight);

	/* update focus */
	if (focused) {
		/* in_pane[0] must be the upper left pane. */
		TWindowCompo_SetPaneFocus(window, in_pane[0]);
	}
	TWnd_Hide(base_pane);
	return slim_true;
}

void
WaveAWS_CancelFrameSetSchema(TAWSWindow in_window, TAWSSplitter in_splitter, TAWSPane in_base_pane)
{
	TPaneCompo_CancelFrameSetSchema(in_base_pane);
}

slim_bool
WaveAWS_SelectPane(TAWSWindow in_window, TAWSSplitter in_root_splitter, TAWSPane in_root_pane,
		   TAWSPane in_parent_pane, TAWSSplitter in_splitter, TAWSPane in_pane, slim_bool in_select)
{
	if (in_select){
		TPaneCompo_AWSSelectPane(in_pane, in_root_splitter);
	}else{
		TPaneCompo_AWSDeselectPane(in_pane, in_root_splitter);
	}
	return slim_true;
}

void
WaveAWS_DeleteSplitPane(TAWSSplitter in_splitter, TAWSPane in_pane)
{
	TWnd pane = (TWnd)in_pane;

	TWindowCompo_NotifyDeletePane(TPaneCompo_WindowCompo(pane), pane);
	TWnd_Delete(pane);
}

slim_bool
WaveAWS_NewInsidePane(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TRect *in_r,
	TAWSSplitter *out_splitter, TAWSPane *out_pane)
{
	TWnd splitter = slim_nil, pane = slim_nil;
	TRect r;
	TWave *wave;

	wave = TWnd_Wave((TWnd)in_window);
	r = *in_r;
	splitter = TWave_SplitterCompo_New(wave, (TWnd)in_base_pane, &r);
	if (!splitter)
		goto mem_err;
	TRect_Offset0(&r);
	pane = TWave_PaneCompo_New(wave, splitter, &r);
	if (!pane)
		goto mem_err;
	TPaneCompo_SetVirtualGeometry(pane, r.fWidth, r.fHeight);
	TPaneCompo_SetWindowCompo(pane, (TWnd)in_window);
	TWindowCompo_RaizeFocusLayer(in_window, in_base_pane);
	*out_splitter = splitter;
	*out_pane = pane;
	return slim_true;

mem_err:
	if (splitter)
		TWnd_Delete(splitter);
	*out_splitter = slim_nil;
	*out_pane = slim_nil;
	return slim_false;
}

void
WaveAWS_DeleteInsidePane(TAWSSplitter in_splitter, TAWSPane in_pane)
{
	TWnd pane = (TWnd)in_pane;

	TWindowCompo_NotifyDeletePane(TPaneCompo_WindowCompo(pane), pane);
	TWnd_Delete((TWnd)in_splitter);
}

void
WaveAWS_ResizeInsidePane(TAWSSplitter in_splitter, TAWSPane in_pane, slim_int in_width, slim_int in_height)
{
	TWnd pane = (TWnd)in_pane;
	TPaneCompo_SetVirtualGeometry(pane, in_width, in_height);
	TWnd_Resize(in_splitter, in_width, in_height);
	TWnd_Resize(pane, in_width, in_height);
	TPaneCompo_Revalidate(pane, in_width, in_height);
}

void
WaveAWS_ShowInsidePane(TAWSSplitter in_splitter, TAWSPane in_pane, TAWSDrawContext in_dc, slim_bool in_show)
{
	TWnd wnd = (TWnd)in_splitter;

	if (in_show)
		TWnd_Show(wnd);
	else
		TWnd_Hide(wnd);
}

void
WaveAWS_MoveInsidePaneTo(TAWSSplitter in_splitter, TAWSPane in_pane, slim_int in_x, slim_int in_y)
{
	TWnd_Move((TWnd)in_splitter, in_x, in_y);
}

slim_bool
WaveAWS_ChangeChildPaneType(TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TAWSSplitter in_splitter, TAWSPane in_pane, slim_bool in_inside_pane)
{
	TWnd pane;
	TWnd parent_pane;

	pane = (TWnd)in_pane;
	parent_pane = (TWnd)in_base_pane;
	if (in_inside_pane) {
		/* change Frame to IFrame */
		TPaneCompo_SetIsFrameSet(pane, slim_false);
	} else {
		/* change IFrame to Frame */
		TPaneCompo_SetIsFrameSet(pane, slim_true);
	}
	return slim_true;
}

/*				*/
/*	AWS Control	*/
/*				*/
static slim_bool
TAWSXXXCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	slim_bool ret;
	slim_pix page_input;
	TWave *wave;
	TWnd pane;

	wave = TWnd_Wave(self);
	pane = TWnd_Parent(self);
	page_input = (slim_pix)TWnd_UserData(self);

	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(wave)));

	ret = WAVE_CLASS_WBP(self, in_event);
	TBrowser_PageInputNotifyKeyPress(TPaneCompo_Browser(pane), TPaneCompo_BrowserPane(pane), page_input, in_keycode, in_keychar, in_modifiers);
	return ret;
}

static slim_bool
TAWSXXXCompo_HandleKeyRelease(TWnd self, slim_int in_keycode , slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	slim_bool ret;
	slim_pix page_input;
	TWave *wave;
	TWnd pane;

	wave = TWnd_Wave(self);
	pane = TWnd_Parent(self);
	page_input = (slim_pix)TWnd_UserData(self);

	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(wave)));

	ret = WAVE_CLASS_WBP(self, in_event);
	TBrowser_PageInputNotifyKeyRelease(TPaneCompo_Browser(pane), TPaneCompo_BrowserPane(pane), page_input, in_keycode, in_keychar, in_modifiers);
	return ret;
}

static slim_bool
TAWSXXXCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	TAWSXXXCompo_RemoveCSSColor(self);
	return WAVE_CLASS_WBP(self, in_event);
}

#ifdef SLIM_CONFIG_USE_WAVE_AWS_MOUSE
static slim_bool
TAWSXXXCompo_HandleMouseMove(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_bool ret;
	slim_pix page_input;
	TWave *wave;
	TWnd pane;

	wave = TWnd_Wave(self);
	pane = TWnd_Parent(self);
	page_input = (slim_pix)TWnd_UserData(self);

	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(wave)));

	ret = WAVE_CLASS_WBP(self, in_event);
	TBrowser_PageInputNotifyMouseMove(TPaneCompo_Browser(pane), TPaneCompo_BrowserPane(pane), page_input, in_x, in_y, in_event->fModifiers);
	return ret;
}

static slim_bool
TAWSXXXCompo_HandleMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_bool ret;
	slim_pix page_input;
	TWave *wave;
	TWnd pane;

	wave = TWnd_Wave(self);
	pane = TWnd_Parent(self);
	page_input = (slim_pix)TWnd_UserData(self);

	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(wave)));

	ret = WAVE_CLASS_WBP(self, in_event);
	TBrowser_PageInputNotifyMouseUp(TPaneCompo_Browser(pane), TPaneCompo_BrowserPane(pane), page_input, in_x, in_y, SLIM_MOUSEBUTTON_LEFT, in_event->fModifiers, 1);
	TBrowser_PageInputNotifyClick(TPaneCompo_Browser(pane), TPaneCompo_BrowserPane(pane), page_input, in_x, in_y, SLIM_MOUSEBUTTON_LEFT, in_event->fModifiers, 1);
	return ret;
}

static slim_bool
TAWSXXXCompo_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_bool ret;
	slim_pix page_input;
	TWave *wave;
	TWnd pane;

	wave = TWnd_Wave(self);
	pane = TWnd_Parent(self);
	page_input = (slim_pix)TWnd_UserData(self);

	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(wave)));

	ret = WAVE_CLASS_WBP(self, in_event);
	TBrowser_PageInputNotifyMouseDown(TPaneCompo_Browser(pane), TPaneCompo_BrowserPane(pane), page_input, in_x, in_y, SLIM_MOUSEBUTTON_LEFT, in_event->fModifiers, 1);
	return ret;
}
#endif

/*			*/
/*	TextBox	*/
/*			*/

static slim_bool
TAWSTextBoxCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	if (TTextBoxCompo_IsEditing(self)){
		return TAWSXXXCompo_HandleKeyPress(self, in_keycode, in_keychar, in_modifiers, in_event);
	}
	if (TTextBoxCompo_Mode(self)->fKeyboardProc){
		/* Cann't jump to FEP from AWS->fEnterControlEditProc. */
		WAVE_CLASS_WBP(self, in_event);
	}
	return slim_false;
}

static slim_bool
TAWSTextBoxCompo_HandleKeyRelease(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	if (TTextBoxCompo_IsEditing(self)){
		return TAWSXXXCompo_HandleKeyRelease(self, in_keycode, in_keychar, in_modifiers, in_event);
	}
	return slim_false;
}

static slim_bool
TAWSTextBoxCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	slim_int type;
	slim_opaque arg;

	TTextBoxCompo_FormatRestriction(self, &type, &arg);
	switch (type){
	case WAVE_TEXTBOXCOMPO_FORMAT_INTEGER:
		break;
	case WAVE_TEXTBOXCOMPO_FORMAT_STRING:
		if (arg){
			TString_Delete((TString)arg);
		}
		break;
	case WAVE_TEXTBOXCOMPO_FORMAT_AWS:
		if (arg){
			TTextBoxAWSRestriction_Delete((TTextBoxAWSRestriction)arg);
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return TAWSXXXCompo_HandleFinalize(self, in_event);
}

static slim_bool
TAWSTextBoxCompo_WBP(TWnd self, TEvent *in_event)
{
	switch (in_event->fID){
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TAWSTextBoxCompo_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TAWSTextBoxCompo_HandleKeyRelease);
#ifdef SLIM_CONFIG_USE_WAVE_AWS_MOUSE
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEMOVE, in_event, TAWSXXXCompo_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TAWSXXXCompo_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TAWSXXXCompo_HandleMouseDown);
#endif
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TAWSTextBoxCompo_HandleFinalize);
	default:
		break;
	}

	return WAVE_CLASS_WBP(self, in_event);
}

static void
TAWSTextCompo_SetSS(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	slim_opaque rest;
	slim_int len, type, max_len;
	TFont font;

	TTextBoxCompo_FormatRestriction(self, &type, &rest);
	SLIM_ASSERT(type == WAVE_TEXTBOXCOMPO_FORMAT_AWS);

	max_len = TTextBoxAWSRestriction_MaxLength((TTextBoxAWSRestriction)rest);
	len = wave_aws_chop_string_by_character_length(in_s, in_len, in_charset, max_len);

	font = TWnd_Font(self);
	TWnd_SetCharset(self, in_charset);
	TTextBoxCompo_SetSS(self, in_s, len);	/* TTextBoxCompo_SetSS() must be called after the TWnd_SetCharset() */
	TWnd_SetFont(self, font);
}

static void
TAWSTextCompo_SetTS(TWnd self, TString in_text, slim_int in_charset)
{
	TAWSTextCompo_SetSS(self, TString_Lock(in_text), TString_Length(in_text), in_charset);
	TString_Unlock(in_text);
}

static TAWSControl
AWSTextBoxCompo_New(TAWSControlInfo *in_info, slim_int *out_width, slim_int *out_height)
{
	TTextBoxCompoStyle *style;
	TFontMetrics met;
	TGUIStyle *guistyle;
	TGraphics dc;
	slim_int minwidth, minheight, lineheight, lineskip, vscrollwidth, font_width;
	slim_int id = -1;
	slim_int flag;
	TWave *wave;
	TRect r;
	TFont font;
	TWnd text = slim_nil;
	TWnd pane = (TWnd)in_info->fAWSPane;
	TTextBoxAWSRestriction restriction;
	TTextBoxCompoMode*	textmode;

	font = WAVE_AWS_AWSFONT_TO_WAVEFONT(in_info->fAWSFont);
	wave = TWnd_Wave(pane);
	TWnd_CreateTemporaryGraphics(pane, &dc);
	TGraphics_FontMetrics(&dc, font, &met);
	font_width = TGraphics_CharsWidth(&dc, font, SLIM_T("W"), 0, 1);	/* Ugh!: met.fMaxWidth? */
	TRect_SetXYWH(&r, -1000, -1000, met.fHeight, met.fHeight);
	switch (in_info->fInputType){
	case SLIM_PAGEINPUT_TEXTAREA:
		flag = (SLIM_AWS_TEXT_DIRECTION(in_info->fMode) == SLIM_AWS_TEXT_DIRECTION_RTL) ? (WAVE_WNDFLAG_RTL | WAVE_WNDFLAG_SCROLL_LEFTALIGN) : 0;
		text = TWave_TextBoxCompo_NewAreaWithFlag(wave, pane, &r, flag, flag);
		id = WAVE_AWS_PAGEINPUT_TEXTAREA;
		break;
	case SLIM_PAGEINPUT_PASSWORD:
		flag = (SLIM_AWS_TEXT_DIRECTION(in_info->fMode) == SLIM_AWS_TEXT_DIRECTION_RTL) ? WAVE_WNDFLAG_RTL : 0;
		text = TWave_TextBoxCompo_NewFieldWithFlag(wave, pane, &r, flag, flag);
		if (text){
			TTextBoxCompo_PasswordStyle(text, slim_true);
		}
		id = WAVE_AWS_PAGEINPUT_PASSWORD;
		break;
	case SLIM_PAGEINPUT_TEXT:
		flag = (SLIM_AWS_TEXT_DIRECTION(in_info->fMode) == SLIM_AWS_TEXT_DIRECTION_RTL) ? WAVE_WNDFLAG_RTL : 0;
		text = TWave_TextBoxCompo_NewFieldWithFlag(wave, pane, &r, flag, flag);
		id = WAVE_AWS_PAGEINPUT_TEXT;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	if (!text){
		goto error_exit_new;
	}

	restriction = TextBoxAWSRestriction_New(text, in_info->fInputRestrictionArgs, in_info->fInputRestriction, in_info->fInputRequired, in_info->fMaxLength);
	if (!restriction){
		goto error_exit_rest;
	}
	TTextBoxAWSRestriction_SetFormPix(restriction, in_info->fFormPix);

	TWnd_SetID(text, id);
	if (!TAWSXXXCompo_ApplyCSSColor(text, in_info->fColor, in_info->fBackgroundColor)){
		goto error_exit_apply;
	}

	guistyle = TWnd_Style(text);
	style = TTextBoxCompo_Style(text);
	TWave_TextBoxCompo_MinSize(wave, guistyle, style, &minwidth, &minheight, &lineheight, &lineskip);
	if (in_info->fInputType == SLIM_PAGEINPUT_TEXTAREA) {
		textmode = TTextBoxCompo_Mode(text);
		vscrollwidth = 0;
		if (textmode && textmode->fNoHideVScrollBar) {
			vscrollwidth = TWave_GUIStyle_SystemStyle(wave)->fScroll.fScrollSize;
			if (vscrollwidth < 0) {
				vscrollwidth = 0;
			}
		}
		TRect_SetXYWH(&r, 0, 0, vscrollwidth + minwidth + font_width * in_info->fCols, minheight + lineheight + (lineskip + met.fHeight) * in_info->fRows - lineskip);
	} else {
		SLIM_ASSERT(in_info->fInputType == SLIM_PAGEINPUT_PASSWORD || in_info->fInputType == SLIM_PAGEINPUT_TEXT);
		TRect_SetXYWH(&r, 0, 0, minwidth + font_width * in_info->fSize, minheight + lineheight + met.fHeight);
	}

	TWnd_Hide(text);
	TWnd_SetCharset(text, in_info->fCharset);
	TWnd_SetFont(text, font);	/* TWnd_SetFont() must be called after the TWnd_SetCharset() */
	TTextBoxCompo_SetStyle(text, style);	/* apply font metrics by TWnd_SetFont(). */
	TWnd_Reshape(text, &r);

	TTextBoxCompo_SetFormatRestriction(text, WAVE_TEXTBOXCOMPO_FORMAT_AWS, (slim_opaque)restriction);

	TWnd_SetUserData(text, (slim_opaque)in_info->fPageInputPix);
	TWnd_SetUserBehaviorProc(text, TAWSTextBoxCompo_WBP);
	TTextBoxCompo_SetReadOnly(text, in_info->fReadonly);
	if (in_info->fDisabled)
		TWnd_Disable(text);
	else
		TWnd_Enable(text);

	if (in_info->fText){
		TAWSTextCompo_SetTS(text, in_info->fText, in_info->fCharset);
	}
	TWnd_BoundRect(text, &r);
	*out_width = r.fWidth;
	*out_height = r.fHeight;
	return text;

error_exit_apply:
	TTextBoxAWSRestriction_Delete(restriction);
error_exit_rest:
	TWnd_Delete(text);
error_exit_new:
	*out_width = 0;
	*out_height = 0;
	return slim_nil;
}

/*			*/
/*	Button	*/
/*			*/
static slim_bool
TAWSButtonCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	WAVE_CLASS_WBP(self, in_event);
	return slim_false;
}

static slim_bool
TAWSButtonCompo_HandleKeyRelease(TWnd self, slim_int in_keycode , slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	WAVE_CLASS_WBP(self, in_event);
	return slim_false;
}

static slim_bool
TAWSButtonCompo_WBP(TWnd self, TEvent *in_event)
{
	switch(in_event->fID){
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TAWSButtonCompo_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TAWSButtonCompo_HandleKeyRelease);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TAWSXXXCompo_HandleFinalize);
#ifdef SLIM_CONFIG_USE_WAVE_AWS_MOUSE
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEMOVE, in_event, TAWSXXXCompo_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TAWSXXXCompo_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TAWSXXXCompo_HandleMouseDown);
#endif
	default:
		break;
	}
	return WAVE_CLASS_WBP(self, in_event);
}

static TAWSControl
AWSCheckCompo_New(TAWSControlInfo *in_info, slim_int *out_width, slim_int *out_height)
{
	TGUIStyle *guistyle;
	TWnd button = slim_nil;
	TWnd pane = (TWnd)in_info->fAWSPane;
	TRect r, tr;
	TFontMetrics met;
	TGraphics dc;
	TButtonCompoStyle *style;
	TWave *wave;
	TFont font;
	slim_int flag;

	flag = (SLIM_AWS_TEXT_DIRECTION(in_info->fMode) == SLIM_AWS_TEXT_DIRECTION_RTL) ? WAVE_WNDFLAG_RTL : 0;
	font = WAVE_AWS_AWSFONT_TO_WAVEFONT(in_info->fAWSFont);
	wave = TWnd_Wave(pane);
	TWnd_CreateTemporaryGraphics(pane, &dc);
	TGraphics_FontMetrics(&dc, font, &met);
	TRect_SetXYWH(&r, -1000, -1000, met.fHeight, met.fHeight);
	switch(in_info->fInputType) {
	case SLIM_PAGEINPUT_CHECKBOX:
		button = TWave_ButtonCompo_NewCheckboxWithFlag(wave, pane, &r, slim_nil, 0, flag, flag);
		break;
	case SLIM_PAGEINPUT_RADIO:
		button = TWave_ButtonCompo_NewRadioWithFlag(wave, pane, &r, slim_nil, 0, flag, flag);
		if (button)
			TWnd_OrFlag(button, WAVE_WNDFLAG_GROUP);
		break;
	default:
		SLIM_ASSERT(slim_false);
		*out_width = 0;
		*out_height = 0;
		return slim_nil;
	}
	if (!button){
		*out_width = 0;
		*out_height = 0;
		return slim_nil;
	}

	TWnd_Hide(button);
	TWnd_SetCharset(button, in_info->fCharset);
	TWnd_SetFont(button, font);	/* TWnd_SetFont() must be called after the TWnd_SetCharset() */

	switch(in_info->fInputType) {
	case SLIM_PAGEINPUT_CHECKBOX:
		TWnd_SetID(button, WAVE_AWS_PAGEINPUT_CHECKBOX);
		break;
	case SLIM_PAGEINPUT_RADIO:
		TWnd_SetID(button, WAVE_AWS_PAGEINPUT_RADIO);
		break;
	default:
		SLIM_ASSERT(slim_false);
		TWnd_SetID(button, WAVE_AWS_PAGEINPUT_CHECKBOX);
		break;
	}
	if (!TAWSXXXCompo_ApplyCSSColor(button, in_info->fColor, in_info->fBackgroundColor)){
		goto error_exit_apply;
	}

	guistyle = TWnd_Style(button);
	style = TButtonCompo_Style(button);
	switch(in_info->fInputType) {
	case SLIM_PAGEINPUT_CHECKBOX:
		TWave_ButtonCompo_MinSize(wave, guistyle, style, WAVE_BUTTONCOMPO_TYPE_CHECKBOX, &r, &tr);
		/* prevent first update. */
		r.fX = -1000;
		r.fY = -1000;
		r.fWidth += met.fHeight;
		r.fHeight += met.fHeight;
		break;
	case SLIM_PAGEINPUT_RADIO:
		TWave_ButtonCompo_MinSize(wave, guistyle, style, WAVE_BUTTONCOMPO_TYPE_RADIO, &r, &tr);
		/* prevent first update. */
		r.fX = -1000;
		r.fY = -1000;
		r.fWidth += met.fHeight;
		r.fHeight += met.fHeight;
		break;
	}

	TWnd_Reshape(button, &r);
	if (in_info->fDisabled)
		TWnd_Disable(button);
	else
		TWnd_Enable(button);
	if (in_info->fChecked)
		TButtonCompo_SetChecked(button, slim_true);
	TWnd_BoundRect(button, &r);
	TWnd_SetUserData(button, (slim_opaque)in_info->fPageInputPix);
	TWnd_SetUserBehaviorProc(button, TAWSButtonCompo_WBP);
	*out_width = r.fWidth;
	*out_height = r.fHeight;

	return (TAWSControl)button;

error_exit_apply:
	TWnd_Delete(button);
	*out_width = 0;
	*out_height = 0;
	return slim_nil;
}

static TAWSControl
AWSButtonCompo_New(TAWSControlInfo *in_info, slim_int *out_width, slim_int *out_height)
{
	TWaveAWSContext *awsctx;
	TButtonCompoStyle *style;
	TFontMetricsInfo met;
	TGUIStyle *guistyle;
	TGraphics g;
	slim_char *s;
	slim_int l;
	slim_int flag;
	TRect r, tr;
	TWave *wave;
	TWnd pane = (TWnd)in_info->fAWSPane;
	TWnd button = slim_nil;
	TFont font;

	flag = (SLIM_AWS_TEXT_DIRECTION(in_info->fMode) == SLIM_AWS_TEXT_DIRECTION_RTL) ? WAVE_WNDFLAG_RTL : 0;
	font = WAVE_AWS_AWSFONT_TO_WAVEFONT(in_info->fAWSFont);
	wave = TWnd_Wave(pane);
	awsctx = TPaneCompo_WaveAWSContext(pane);
	WaveAWS_GetFontMetricsInfo(pane, in_info->fAWSFont, &met);
	if (in_info->fText) {
		s = TString_Lock(in_info->fText);
		l = TString_Length(in_info->fText);
		if (awsctx && awsctx->fButtonLabelMaxLength >= 0 && l > awsctx->fButtonLabelMaxLength){
			l = CharSet_ChopString(s, awsctx->fButtonLabelMaxLength, in_info->fCharset);
		}
	} else {
		s = SLIM_T("");
		l = 0;
	}
	TRect_SetXYWH(&r, -1000, -1000, met.fHeight, met.fHeight);
	button = TWave_ButtonCompo_NewPushWithFlag(wave, pane, &r, s, l, flag, flag);
	if (!button){
		if (in_info->fText){
			TString_Unlock(in_info->fText);
		}
		*out_width = 0;
		*out_height = 0;
		return slim_nil;
	}

	TWnd_Hide(button);

	switch (in_info->fInputType){
	case SLIM_PAGEINPUT_SUBMIT:
		TWnd_SetID(button, WAVE_AWS_PAGEINPUT_SUBMIT);
		break;
	case SLIM_PAGEINPUT_RESET:
		TWnd_SetID(button, WAVE_AWS_PAGEINPUT_RESET);
		break;
	case SLIM_PAGEINPUT_BUTTON:
		TWnd_SetID(button, WAVE_AWS_PAGEINPUT_BUTTON);
		break;
	default:
		SLIM_ASSERT(slim_false);
		TWnd_SetID(button, WAVE_AWS_PAGEINPUT_BUTTON);
		break;
	}

	if (!TAWSXXXCompo_ApplyCSSColor(button, in_info->fColor, in_info->fBackgroundColor)){
		goto error_exit_apply;
	}

	guistyle = TWnd_Style(button);
	style = TButtonCompo_Style(button);
	TWave_ButtonCompo_MinSize(wave, guistyle, style, WAVE_BUTTONCOMPO_TYPE_PUSH, &r, &tr);
	tr.fX = -1000;
	tr.fY = -1000;

	TWnd_CreateTemporaryGraphics(pane, &g);
	if (l == 0) {
		tr.fWidth += met.fHeight * 4 / 2;
	} else {
		TGraphics_SetCharset(&g, in_info->fCharset);
		tr.fWidth += TGraphics_CharsWidth(&g, font, s, 0, l);
	}
	tr.fHeight += met.fHeight;

	TWnd_Reshape(button, &tr);
	TWnd_SetCharset(button, in_info->fCharset);
	if (in_info->fDisabled)
		TWnd_Disable(button);
	else
		TWnd_Enable(button);

	TWnd_SetFont(button, font);
	TWnd_BoundRect(button, &tr);
	TWnd_SetUserData(button, (slim_opaque)in_info->fPageInputPix);
	TWnd_SetUserBehaviorProc(button, TAWSButtonCompo_WBP);
	*out_width = tr.fWidth;
	*out_height = tr.fHeight;
	if (in_info->fText)
		TString_Unlock(in_info->fText);
	return (TAWSControl)button;

error_exit_apply:
	TWnd_Delete(button);
	*out_width = 0;
	*out_height = 0;
	return slim_nil;
}

/*			*/
/*	Select	*/
/*			*/
#ifdef SLIM_CONFIG_USE_WAVE_AWS_MOUSE
static void
TAWSSelectCompo_HandleMouseEvent(TWnd self, slim_int in_x, slim_int in_y, slim_int in_index, TEvent *in_event)
{
	TBrowser *browser;
	TBrowserPane *bp;
	TWnd pane;
	slim_pix page_input;

	SLIM_ASSERT(TWnd_IsInstanceOf(self, TWave_ListCompo_ClassHandle(TWnd_Wave(self)))
				|| TWnd_IsInstanceOf(self, TWave_ChoiceCompo_ClassHandle(TWnd_Wave(self))));

	pane = TWnd_Parent(self);
	page_input = (slim_pix)TWnd_UserData(self);

	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(TWnd_Wave(self))));
	browser = TPaneCompo_Browser(pane);
	bp = TPaneCompo_BrowserPane(pane);

	switch (in_event->fID) {
	case SLIM_EVENT_MOUSEMOVE:
		TBrowser_OptionNotifyMouseMove(browser, bp, page_input, in_index, in_x, in_y, in_event->fModifiers);
		break;
	case SLIM_EVENT_MOUSEUP:
		TBrowser_OptionNotifyMouseUp(browser, bp, page_input, in_index, in_x, in_y, SLIM_MOUSEBUTTON_LEFT, in_event->fModifiers, 1);
		TBrowser_OptionNotifyClick(browser, bp, page_input, in_index, in_x, in_y, SLIM_MOUSEBUTTON_LEFT, in_event->fModifiers, 1);
		break;
	case SLIM_EVENT_MOUSEDOWN:
		TBrowser_OptionNotifyMouseDown(browser, bp, page_input, in_index, in_x, in_y, SLIM_MOUSEBUTTON_LEFT, in_event->fModifiers, 1);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}
#endif

static void
TAWSSelectCompo_HandleKeyEvent(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, slim_int in_index, slim_bool in_press, TEvent *in_event)
{
	slim_pix page_input;
	TWnd pane;

	pane = TWnd_Parent(self);
	page_input = (slim_pix)TWnd_UserData(self);

	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(TWnd_Wave(self))));
#ifndef SLIM_CONFIG_USE_UIEVENTHANDLER	/* Ugh! for nmcs33-std3317 */
	if (in_press){
		TBrowser_OptionNotifyKeyPress(TPaneCompo_Browser(pane), TPaneCompo_BrowserPane(pane), page_input, in_index, in_keycode, in_keychar, in_modifiers);
	}else{
		TBrowser_OptionNotifyKeyRelease(TPaneCompo_Browser(pane), TPaneCompo_BrowserPane(pane), page_input, in_index, in_keycode, in_keychar, in_modifiers);
	}
#endif
}

static slim_bool
TAWSSelectCompo_Choice_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	if (TChoiceCompo_IsEnterDropDown(self)){
		if (TChoiceCompo_IsMultiple(self)){
			TAWSSelectCompo_HandleKeyEvent(self, in_keycode, in_keychar, in_modifiers, TListCompo_CaretIndex(TChoiceCompo_DropDownList(self)), slim_true, in_event);
		}else{
			TAWSSelectCompo_HandleKeyEvent(self, in_keycode, in_keychar, in_modifiers, TChoiceCompo_CurrentSelectedItemIndex(self), slim_true, in_event);
		}
		return WAVE_CLASS_WBP(self, in_event);
	}
	return slim_false;
}

static slim_bool
TAWSSelectCompo_Choice_HandleKeyRelease(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	if (TChoiceCompo_IsEnterDropDown(self)){
		if (TChoiceCompo_IsMultiple(self)){
			TAWSSelectCompo_HandleKeyEvent(self, in_keycode, in_keychar, in_modifiers, TListCompo_CaretIndex(TChoiceCompo_DropDownList(self)), slim_false, in_event);
		}else{
			TAWSSelectCompo_HandleKeyEvent(self, in_keycode, in_keychar, in_modifiers, TChoiceCompo_CurrentSelectedItemIndex(self), slim_false, in_event);
		}
		return WAVE_CLASS_WBP(self, in_event);
	}
	return slim_false;
}


#ifdef SLIM_CONFIG_USE_WAVE_AWS_MOUSE
static slim_bool
TAWSSelectCompo_Choice_HandleMouseMove(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_int index;
	slim_bool ret;

	ret = WAVE_CLASS_WBP(self, in_event);
	if (TChoiceCompo_IsMultiple(self)) {
		index = TListCompo_CaretIndex(TChoiceCompo_DropDownList(self));
	} else {
		index = TChoiceCompo_CurrentSelectedItemIndex(self);
	}
	TAWSSelectCompo_HandleMouseEvent(self, in_x, in_y, index, in_event);
	return ret;
}

static slim_bool
TAWSSelectCompo_Choice_HandleMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_int index;
	slim_bool ret;

	ret = WAVE_CLASS_WBP(self, in_event);
	if (TChoiceCompo_IsMultiple(self)) {
		index = TListCompo_CaretIndex(TChoiceCompo_DropDownList(self));
	} else {
		index = TChoiceCompo_CurrentSelectedItemIndex(self);
	}
	TAWSSelectCompo_HandleMouseEvent(self, in_x, in_y, index, in_event);
	return ret;
}

static slim_bool
TAWSSelectCompo_Choice_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_int index;
	slim_bool ret;

	ret = WAVE_CLASS_WBP(self, in_event);
	if (TChoiceCompo_IsMultiple(self)) {
		index = TListCompo_CaretIndex(TChoiceCompo_DropDownList(self));
	} else {
		index = TChoiceCompo_CurrentSelectedItemIndex(self);
	}
	TAWSSelectCompo_HandleMouseEvent(self, in_x, in_y, index, in_event);
	return ret;
}
#endif

#ifdef SLIM_CONFIG_WAVE_AWS_SUPPORT_ONPICK
static slim_bool
TAWSSelectCompo_Choice_HandleAction(TWnd self, slim_int in_action, slim_int in_type, slim_opaque in_arg, TEvent *in_event)
{
	slim_pix page_input;
	TWnd pane;

	if (TChoiceCompo_IsMultiple(self)){
		if (in_action == WAVE_CHOICECOMPO_ACTION_EXIT_CANCEL){
			slim_int items,index,flag, first_item_idx;
			TWnd list;
			SLIM_ASSERT(TWnd_IsInstanceOf(self, TWave_ChoiceCompo_ClassHandle(TWnd_Wave(self))));
			list = TChoiceCompo_DropDownList(self);
			items = TListCompo_Items(list);
			first_item_idx = -1;
			for (index = 0; index < items; index++){
				flag = TListCompo_ItemFlag(list, index);
				if ((first_item_idx < 0) && !(flag & WAVE_LISTCOMPO_ITEM_SEPARATOR)){
					first_item_idx = index;
				}
				if (flag & WAVE_LISTCOMPO_ITEM_SELECTED){
					break;
				}
			}
			if (index == items){	/* no item is selected */
				if (first_item_idx >= 0) {
					TChoiceCompo_SetCurrentSelectedItem(self, first_item_idx);
				}
			}
		}
		if (in_action != WAVE_CHOICECOMPO_ACTION_SELCHANGED){
			return slim_false;
		}
	}else{
		if (in_action != WAVE_CHOICECOMPO_ACTION_EXIT_OK){
			return slim_false;
		}
	}

	pane = TWnd_Parent(self);
	page_input = (slim_pix)TWnd_UserData(self);

	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(TWnd_Wave(self))));

	TBrowser_PageInputNotifyPick(TPaneCompo_Browser(pane), TPaneCompo_BrowserPane(pane), page_input);
	return slim_true;
}
#endif

static slim_bool
TAWSSelectCompo_ChoiceWBP(TWnd self, TEvent *in_event)
{
	switch (in_event->fID){
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TAWSSelectCompo_Choice_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TAWSSelectCompo_Choice_HandleKeyRelease);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TAWSXXXCompo_HandleFinalize);

#ifdef SLIM_CONFIG_USE_WAVE_AWS_MOUSE
    WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEMOVE, in_event, TAWSSelectCompo_Choice_HandleMouseMove);
    WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TAWSSelectCompo_Choice_HandleMouseUp);
    WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TAWSSelectCompo_Choice_HandleMouseDown);
#endif
#ifdef SLIM_CONFIG_WAVE_AWS_SUPPORT_ONPICK
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ACTION, in_event, TAWSSelectCompo_Choice_HandleAction);
#endif

	default:
		break;
	}
	return WAVE_CLASS_WBP(self, in_event);
}

static slim_bool
TAWSSelectCompo_DropDownList_OriginalWBP(TWnd self, TEvent *in_event)
{
	TWnd choice;
	TWnd pane;
	TWaveAWSContext *awsctx;

	choice = (TWnd)TWnd_UserData(self);
	SLIM_ASSERT(TWnd_IsInstanceOf(choice, TWave_ChoiceCompo_ClassHandle(TWnd_Wave(choice))));
	pane = TWnd_Parent(choice);
	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(TWnd_Wave(pane))));
	awsctx = TPaneCompo_WaveAWSContext(pane);

	/* Only when TWaveAWSContext is set, DropDownList's UserWBP is set. */
	SLIM_ASSERT(awsctx != slim_nil);
	SLIM_ASSERT(awsctx->fDropDownListWBP != slim_nil);

	return (*awsctx->fDropDownListWBP)(self, in_event);
}

static slim_bool
TAWSSelectCompo_DropDownList_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	TWnd choice;

	choice = (TWnd)TWnd_UserData(self);
	SLIM_ASSERT(TWnd_IsInstanceOf(choice, TWave_ChoiceCompo_ClassHandle(TWnd_Wave(choice))));
	if (TListCompo_IsSelecting(self)){
		if (TListCompo_IsMultiple(self)){
			TAWSSelectCompo_HandleKeyEvent(choice, in_keycode, in_keychar, in_modifiers, TListCompo_CaretIndex(self), slim_true, in_event);
		}else{
			TAWSSelectCompo_HandleKeyEvent(choice, in_keycode, in_keychar, in_modifiers, TListCompo_CurrentSelectedItemIndex(self), slim_true, in_event);
		}
		return TAWSSelectCompo_DropDownList_OriginalWBP(self, in_event);
	}
	return slim_false;
}

static slim_bool
TAWSSelectCompo_DropDownList_HandleKeyRelease(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	TWnd choice;

	choice = (TWnd)TWnd_UserData(self);
	SLIM_ASSERT(TWnd_IsInstanceOf(choice, TWave_ChoiceCompo_ClassHandle(TWnd_Wave(choice))));
	if (TListCompo_IsSelecting(self)){
		if (TListCompo_IsMultiple(self)){
			TAWSSelectCompo_HandleKeyEvent(choice, in_keycode, in_keychar, in_modifiers, TListCompo_CaretIndex(self), slim_false, in_event);
		}else{
			TAWSSelectCompo_HandleKeyEvent(choice, in_keycode, in_keychar, in_modifiers, TListCompo_CurrentSelectedItemIndex(self), slim_false, in_event);
		}
		return TAWSSelectCompo_DropDownList_OriginalWBP(self, in_event);
	}
	return slim_false;
}

#ifdef SLIM_CONFIG_USE_WAVE_AWS_MOUSE
static slim_bool
TAWSSelectCompo_DropDownList_HandleMouseMove(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_int index;
	slim_bool ret;
	TWnd choice;

	choice = (TWnd)TWnd_UserData(self);
	SLIM_ASSERT(TWnd_IsInstanceOf(choice, TWave_ChoiceCompo_ClassHandle(TWnd_Wave(choice))));

	ret = TAWSSelectCompo_DropDownList_OriginalWBP(self, in_event);
	if (TListCompo_IsMultiple(self)) {
		index = TListCompo_CaretIndex(self);
	} else {
		index = TListCompo_CurrentSelectedItemIndex(self);
	}
	TAWSSelectCompo_HandleMouseEvent(choice, in_x, in_y, index, in_event);
	return ret;
}

static slim_bool
TAWSSelectCompo_DropDownList_HandleMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_int index;
	slim_bool ret;
	TWnd choice;

	choice = (TWnd)TWnd_UserData(self);
	SLIM_ASSERT(TWnd_IsInstanceOf(choice, TWave_ChoiceCompo_ClassHandle(TWnd_Wave(choice))));

	ret = TAWSSelectCompo_DropDownList_OriginalWBP(self, in_event);
	if (TListCompo_IsMultiple(self)) {
		index = TListCompo_CaretIndex(self);
	} else {
		index = TListCompo_CurrentSelectedItemIndex(self);
	}
	TAWSSelectCompo_HandleMouseEvent(choice, in_x, in_y, index, in_event);
	return ret;
}

static slim_bool
TAWSSelectCompo_DropDownList_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_int index;
	slim_bool ret;
	TWnd choice;

	choice = (TWnd)TWnd_UserData(self);
	SLIM_ASSERT(TWnd_IsInstanceOf(choice, TWave_ChoiceCompo_ClassHandle(TWnd_Wave(choice))));

	ret = TAWSSelectCompo_DropDownList_OriginalWBP(self, in_event);
	if (TListCompo_IsMultiple(self)) {
		index = TListCompo_CaretIndex(self);
	} else {
		index = TListCompo_CurrentSelectedItemIndex(self);
	}
	TAWSSelectCompo_HandleMouseEvent(choice, in_x, in_y, index, in_event);
	return ret;
}
#endif

static slim_bool
TAWSSelectCompo_DropDownListWBP(TWnd self, TEvent *in_event)
{
	switch (in_event->fID){
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TAWSSelectCompo_DropDownList_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TAWSSelectCompo_DropDownList_HandleKeyRelease);
#ifdef SLIM_CONFIG_USE_WAVE_AWS_MOUSE
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEMOVE, in_event, TAWSSelectCompo_DropDownList_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TAWSSelectCompo_DropDownList_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TAWSSelectCompo_DropDownList_HandleMouseDown);
#endif
	default:
		break;
	}
	return TAWSSelectCompo_DropDownList_OriginalWBP(self, in_event);
}

static slim_bool
TAWSSelectCompo_List_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	if (TListCompo_IsSelecting(self)){
		if (TListCompo_IsMultiple(self)){
			TAWSSelectCompo_HandleKeyEvent(self, in_keycode, in_keychar, in_modifiers, TListCompo_CaretIndex(self), slim_true, in_event);
		}else{
			TAWSSelectCompo_HandleKeyEvent(self, in_keycode, in_keychar, in_modifiers, TListCompo_CurrentSelectedItemIndex(self), slim_true, in_event);
		}
		return WAVE_CLASS_WBP(self, in_event);
	}
	return slim_false;
}

static slim_bool
TAWSSelectCompo_List_HandleKeyRelease(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	if (TListCompo_IsSelecting(self)){
		if (TListCompo_IsMultiple(self)){
			TAWSSelectCompo_HandleKeyEvent(self, in_keycode, in_keychar, in_modifiers, TListCompo_CaretIndex(self), slim_false, in_event);
		}else{
			TAWSSelectCompo_HandleKeyEvent(self, in_keycode, in_keychar, in_modifiers, TListCompo_CurrentSelectedItemIndex(self), slim_false, in_event);
		}
		return WAVE_CLASS_WBP(self, in_event);
	}
	return slim_false;
}

#ifdef SLIM_CONFIG_USE_WAVE_AWS_MOUSE
static slim_bool
TAWSSelectCompo_List_HandleMouseMove(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_int index;
	slim_bool ret;

	ret = WAVE_CLASS_WBP(self, in_event);
	if (TListCompo_IsMultiple(self)) {
		index = TListCompo_CaretIndex(self);
	} else {
		index = TListCompo_CurrentSelectedItemIndex(self);
	}
	TAWSSelectCompo_HandleMouseEvent(self, in_x, in_y, index, in_event);
	return ret;
}

static slim_bool
TAWSSelectCompo_List_HandleMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_int index;
	slim_bool ret;

	ret = WAVE_CLASS_WBP(self, in_event);
	if (TListCompo_IsMultiple(self)) {
		index = TListCompo_CaretIndex(self);
	} else {
		index = TListCompo_CurrentSelectedItemIndex(self);
	}
	TAWSSelectCompo_HandleMouseEvent(self, in_x, in_y, index, in_event);
	return ret;
}

static slim_bool
TAWSSelectCompo_List_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_int index;
	slim_bool ret;

	ret = WAVE_CLASS_WBP(self, in_event);
	if (TListCompo_IsMultiple(self)) {
		index = TListCompo_CaretIndex(self);
	} else {
		index = TListCompo_CurrentSelectedItemIndex(self);
	}
	TAWSSelectCompo_HandleMouseEvent(self, in_x, in_y, index, in_event);
	return ret;
}
#endif

#ifdef SLIM_CONFIG_WAVE_AWS_SUPPORT_ONPICK
static slim_bool
TAWSSelectCompo_List_HandleAction(TWnd self, slim_int in_action, slim_int in_type, slim_opaque in_arg, TEvent *in_event)
{
	slim_pix page_input;
	TWnd pane;

	if (TListCompo_IsMultiple(self)){
		if (in_action != WAVE_LISTCOMPO_ACTION_SELCHANGED){
			return slim_false;
		}
	}else{
		if (in_action != WAVE_CHOICECOMPO_ACTION_EXIT_OK){
			return slim_false;
		}
	}

	pane = TWnd_Parent(self);
	page_input = (slim_pix)TWnd_UserData(self);

	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(TWnd_Wave(self))));

	TBrowser_PageInputNotifyPick(TPaneCompo_Browser(pane), TPaneCompo_BrowserPane(pane), page_input);
	return slim_true;
}
#endif

static slim_bool
TAWSSelectCompo_ListWBP(TWnd self, TEvent *in_event)
{
	switch (in_event->fID){
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TAWSSelectCompo_List_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TAWSSelectCompo_List_HandleKeyRelease);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TAWSXXXCompo_HandleFinalize);

#ifdef SLIM_CONFIG_USE_WAVE_AWS_MOUSE
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEMOVE, in_event, TAWSSelectCompo_List_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TAWSSelectCompo_List_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TAWSSelectCompo_List_HandleMouseDown);
#endif
#ifdef SLIM_CONFIG_WAVE_AWS_SUPPORT_ONPICK
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ACTION, in_event, TAWSSelectCompo_List_HandleAction);
#endif
	default:
		break;
	}
	return WAVE_CLASS_WBP(self, in_event);
}

#ifdef SLIM_CONFIG_WAVE_AWS_SUPPORT_OPTGROUP /* support optgroup */
static slim_int
TAWSSelectCompo_FindInsertPos(TWnd in_list, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_bool in_optgroup, slim_int *out_indent, slim_int *out_flag)
{
	TFontMetrics met;
	TGraphics g;
	slim_int index, indent, length, flag, opt;

	TWnd_CreateTemporaryGraphics(in_list, &g);
	TGraphics_FontMetrics(&g, TWnd_Font(in_list), &met);
	length = TListCompo_Items(in_list);
	flag = 0;
	indent = 0;
	if (!in_optgroup && in_info->fAWSOptGroup) {
		for (index = 0; index < length; index++) {
			if (TListCompo_ItemData(in_list, index) == in_info->fAWSOptGroup) {
				flag = TListCompo_ItemFlag(in_list, index);
				indent = WAVE_LISTCOMPO_ITEM_INDENT(flag) + met.fHeight;
			}
		}
	}

	if (in_next_info->fAWSOptGroup) {
		/* Insert Just Before OptGroup */
		for (index = 0; index < length; index++) {
			if (TListCompo_ItemData(in_list, index) == in_next_info->fAWSOptGroup) {
				break;
			}
		}
	} else if (in_next_info->fOptionIsDescendantOfParent) {
		/* Insert Just Before Option */
		for (opt = 0, index = 0; index < length; index++) {
			if (!(TListCompo_ItemFlag(in_list, index) & WAVE_LISTCOMPO_ITEM_SEPARATOR)) {
				if (opt == in_next_info->fOptionIndex) {
					break;
				}
				opt++;
			}
		}
	} else {
		/* Insert Tail of Parent */
		if (!in_optgroup && in_info->fAWSOptGroup) {
			for (index = 0; index < length; index++) {
				if (TListCompo_ItemData(in_list, index) == in_info->fAWSOptGroup) {
					for (index += 1; index < length; index++) {
						if (TListCompo_ItemIndent(in_list, index) < indent) {
							break;
						}
					}
					break;
				}
			}
		} else {
			index = -1;
		}
	}
	if (index >= length) {
		index = -1;
	}

	if (out_indent)
		*out_indent = indent;
	if (out_flag)
		*out_flag = flag;
	return index;
}

static slim_bool
TAWSSelectCompo_AddOptGroup(TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_opaque *out_awsoptgroup)
{
	slim_char *item;
	slim_bool ret;
	slim_int len, index, indent, flag;
	slim_int rtl_flag;
	TWave *wave;
	TWnd control;

	rtl_flag = (SLIM_AWS_TEXT_DIRECTION(in_info->fMode) == SLIM_AWS_TEXT_DIRECTION_RTL) ? WAVE_LISTCOMPO_ITEM_RTL : 0;
	control = (TWnd)in_control;
	wave = TWnd_Wave(control);
	switch(in_info->fInputType){
	case SLIM_PAGEINPUT_OPTGROUP:
		if (TWnd_IsInstanceOf(control, TWave_ChoiceCompo_ClassHandle(wave))){
			/* choice */
			control = TChoiceCompo_DropDownList(control);
		}

		index = TAWSSelectCompo_FindInsertPos(control, in_info, in_next_info, slim_true, &indent, &flag);
		if (in_info->fLabel){
			item = TString_Lock(in_info->fLabel);
			len = TString_Length(in_info->fLabel);
		}else{
			item = SLIM_T("");
			len = 0;
		}
		ret = TListCompo_AddItem(control, item, len, index);
		if (in_info->fLabel){
			TString_Unlock(in_info->fLabel);
		}
		if (ret){
			if (index == -1)
				index = TListCompo_Items(control) - 1;
			flag &= WAVE_LISTCOMPO_ITEM_DISABLED;	/* Inherit parent flag. (disable only) */
			flag |= in_info->fDisabled ? WAVE_LISTCOMPO_ITEM_DISABLED : 0;
			flag |= (TListCompo_ItemFlag(control, index) & ~WAVE_LISTCOMPO_ITEM_DISABLED) | WAVE_LISTCOMPO_ITEM_SEPARATOR;
			flag |= rtl_flag;
			TListCompo_SetItemFlag(control, index, WAVE_LISTCOMPO_ITEM_SETINDENT(flag, indent));
			TListCompo_SetItemData(control, index, (slim_opaque)in_info->fPageInputPix);
			if (out_awsoptgroup)
				*out_awsoptgroup = (slim_opaque)in_info->fPageInputPix;
		}
		return ret;

	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
}

static slim_bool
TAWSSelectCompo_RemoveOptGroup(TAWSControl in_select, slim_pix in_optgroup_pix, slim_opaque in_awsoptgroup)
{
	return slim_true;
}

static slim_bool
TAWSSelectCompo_AddItem(TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info)
{
	TWnd control;
	TWave *wave;
	slim_int rtl_flag;

	rtl_flag = (SLIM_AWS_TEXT_DIRECTION(in_info->fMode) == SLIM_AWS_TEXT_DIRECTION_RTL) ? WAVE_LISTCOMPO_ITEM_RTL : 0;
	control = (TWnd)in_control;
	wave = TWnd_Wave(control);
	switch(in_info->fInputType){
	case SLIM_PAGEINPUT_SELECT:
	case SLIM_PAGEINPUT_OPTION:
		{
			slim_char *item;
			slim_int len, index, indent, idx, flag;
			slim_bool disabled = slim_true;
			TWnd list;

			item = TString_Lock(in_info->fCDATA);
			len = TString_Length(in_info->fCDATA);
			if (TWnd_IsInstanceOf(control, TWave_ChoiceCompo_ClassHandle(wave))) {
				list = TChoiceCompo_DropDownList(control);
				index = TAWSSelectCompo_FindInsertPos(list, in_info, in_next_info, slim_false, &indent, &flag);
				if (TChoiceCompo_AddItem(control, item, len, index)){
					if (index == -1)
						index = TChoiceCompo_Items(control) - 1;

					flag &= WAVE_LISTCOMPO_ITEM_DISABLED;	/* Inherit parent flag. (disable only) */
					flag |= in_info->fDisabled ? WAVE_LISTCOMPO_ITEM_DISABLED : 0;
					flag |= (TListCompo_ItemFlag(list, index) & ~WAVE_LISTCOMPO_ITEM_DISABLED);
					flag |= rtl_flag;
					flag = WAVE_LISTCOMPO_ITEM_SETINDENT(flag, indent);
					TListCompo_SetItemFlag(list, index, flag);

					idx = TChoiceCompo_CurrentSelectedItemIndex(control);
					if (idx != -1){
						disabled = (TListCompo_ItemFlag(list, idx) & (WAVE_LISTCOMPO_ITEM_DISABLED | WAVE_LISTCOMPO_ITEM_SEPARATOR));
					}
					if (in_info->fSelected || index == 0 || disabled) {
						if (TChoiceCompo_IsMultiple(control)) {
							if (index == 0){
								TListCompo_SetCaretIndex(list, index);
							}
							if (in_info->fSelected){
								slim_int n = 0;
								TChoiceCompo_SetItemSelected(control, slim_true, index);
								for (n = 0; n <= index; n++){
									flag = TListCompo_ItemFlag(list, n);
									if (flag & WAVE_LISTCOMPO_ITEM_SELECTED){
										TChoiceCompo_SetCurrentSelectedItem(control, n);
										break;
									}
								}
							} else {
								TChoiceCompo_SetCurrentSelectedItem(control, index);
							}
						} else {
							TChoiceCompo_SetCurrentSelectedItem(control, index);
							TListCompo_SetCurrentSelectedItem(list, index);
						}
					}
				}
			} else {
				index = TAWSSelectCompo_FindInsertPos(control, in_info, in_next_info, slim_false, &indent, &flag);
				if (TListCompo_AddItem(control, item, len, index)){
					if (index == -1)
						index = TListCompo_Items(control) - 1;

					flag &= WAVE_LISTCOMPO_ITEM_DISABLED;	/* Inherit parent flag. (disable only) */
					flag |= in_info->fDisabled ? WAVE_LISTCOMPO_ITEM_DISABLED : 0;
					flag |= (TListCompo_ItemFlag(control, index) & ~WAVE_LISTCOMPO_ITEM_DISABLED);
					flag |= rtl_flag;
					flag = WAVE_LISTCOMPO_ITEM_SETINDENT(flag, indent);

					TListCompo_SetItemFlag(control, index, flag);
					idx = TListCompo_CaretIndex(control);
					if (idx != -1){
						disabled = (TListCompo_ItemFlag(control, idx) & (WAVE_LISTCOMPO_ITEM_DISABLED | WAVE_LISTCOMPO_ITEM_SEPARATOR));
					}
					if (in_info->fSelected || index == 0 || disabled) {
						if (TListCompo_IsMultiple(control)) {
							if (index == 0)
								TListCompo_SetCaretIndex(control, index);
							if (in_info->fSelected)
								TListCompo_SetItemSelected(control, slim_true, index);
						} else {
							TListCompo_SetCurrentSelectedItem(control, index);
						}
					}
				}
			}
			TString_Unlock(in_info->fCDATA);
		}
		return slim_true;

	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
}

static slim_bool
TAWSSelectCompo_RemoveItem(TAWSControl in_control, slim_pix in_option_pix, slim_int in_index)
{
	TWnd control = (TWnd)in_control;
	TWave *wave;
	slim_int index, length;
	slim_bool choice;
	TWnd list;

	wave = TWnd_Wave(control);
	choice = TWnd_IsInstanceOf(control, TWave_ChoiceCompo_ClassHandle(wave));
	list = (choice) ? TChoiceCompo_DropDownList(control) : control;

	length = TListCompo_Items(list);
	for (index = 0; index < length; index++){
		if (!(TListCompo_ItemFlag(list, index) & WAVE_LISTCOMPO_ITEM_SEPARATOR)){
			if (in_index == 0)
				break;
			in_index--;
		}
	}
	SLIM_ASSERT(index < length);

	if (index < length){
		if (choice){
			TChoiceCompo_DeleteItem(control, index);
		} else {
			TListCompo_DeleteItem(control, index);
		}
		return slim_true;
	}
	return slim_false;
}

#else
static slim_bool
TAWSSelectCompo_AddItem(TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info)
{
	TWnd control;
	TWave *wave;
	slim_int flag;

	flag = (SLIM_AWS_TEXT_DIRECTION(in_info->fMode) == SLIM_AWS_TEXT_DIRECTION_RTL) ? WAVE_LISTCOMPO_ITEM_RTL : 0;
	control = (TWnd)in_control;
	wave = TWnd_Wave(control);
	switch(in_info->fInputType){
	case SLIM_PAGEINPUT_SELECT:
	case SLIM_PAGEINPUT_OPTION:
		{
			slim_char *item;
			slim_int len, index, items;

			item = TString_Lock(in_info->fCDATA);
			len = TString_Length(in_info->fCDATA);
			if (TWnd_IsInstanceOf(control, TWave_ChoiceCompo_ClassHandle(wave))) {
				index = in_next_info->fOptionIndex;
				SLIM_ASSERT(index >= -1);
				if (TChoiceCompo_AddItemWithFlag(control, item, len, index, flag)){
					items = TChoiceCompo_Items(control);
					if (index < 0)
						index = items - 1;
					TChoiceCompo_EnableItem(control, index, !in_info->fDisabled);
					if (in_info->fSelected || items == 1) {
						if (TChoiceCompo_IsMultiple(control)) {
							if (items == 1) {
								TChoiceCompo_SetCurrentSelectedItem(control, index);
								TListCompo_SetCurrentSelectedItem(TChoiceCompo_DropDownList(control), index);
							}
							if (in_info->fSelected){
								TChoiceCompo_SetItemSelected(control, slim_true, index);
							}
						} else {
							TChoiceCompo_SetCurrentSelectedItem(control, index);
							TListCompo_SetCurrentSelectedItem(TChoiceCompo_DropDownList(control), index);
						}
					}
				}
			} else {
				index = in_next_info->fOptionIndex;
				if (TListCompo_AddItemWithFlag(control, item, len, -1, flag)){
					items = TListCompo_Items(control);
					if (index < 0)
						index = items - 1;
					TListCompo_EnableItem(control, index, !in_info->fDisabled);
					if (in_info->fSelected || items == 1) {
						if (TListCompo_IsMultiple(control)) {
							if (items == 1)
								TListCompo_SetCaretIndex(control, index);
							if (in_info->fSelected)
								TListCompo_SetItemSelected(control, slim_true, index);
						} else {
							TListCompo_SetCurrentSelectedItem(control, index);
						}
					}
				}
			}
			TString_Unlock(in_info->fCDATA);
		}
		return slim_true;

	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
}

static slim_bool
TAWSSelectCompo_RemoveItem(TAWSControl in_control, slim_pix in_option_pix, slim_int in_index)
{
	TWnd control = (TWnd)in_control;
	TWave *wave;

	wave = TWnd_Wave(control);
	if (TWnd_IsInstanceOf(control, TWave_ChoiceCompo_ClassHandle(wave))) {
		TChoiceCompo_DeleteItem(control, in_index);
		return slim_true;
	} else {
		TListCompo_DeleteItem(control, in_index);
		return slim_true;
	}
}

static slim_bool
TAWSSelectCompo_AddOptGroup(TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info,
			slim_opaque *out_awsoptgroup)
{
	*out_awsoptgroup = slim_nil;
	return slim_true;
}

static slim_bool
TAWSSelectCompo_RemoveOptGroup(TAWSControl in_control, slim_pix in_optgroup_pix, slim_opaque in_awsoptgroup)
{
	return slim_true;
}
#endif

static slim_int
AWSSelectCompo_CalcOptionIndex(TWnd in_list, slim_int in_index)
{
	slim_int index, n, len;

	n = 0;
	len = TListCompo_Items(in_list);
	for (index = 0; index < len; index++){
		if ((slim_pix)TListCompo_ItemData(in_list, index) == slim_pix_nil){
			if (n == in_index){
				return index;
			}
			n++;
		}
	}
	return -1;
}

static slim_bool
TAWSSelectCompo_SetOptionText(TAWSControl in_control, TPageInputValue *in_value)
{
	slim_bool ret;
	slim_int index;
	TWave *wave;
	TWnd control;

	control = (TWnd)in_control;
	wave = TWnd_Wave(control);

	if (TWnd_IsInstanceOf(control, TWave_ChoiceCompo_ClassHandle(wave))) {
		index = AWSSelectCompo_CalcOptionIndex(TChoiceCompo_DropDownList(control), in_value->u.fOptionText.fIndex);
		ret = TChoiceCompo_ReplaceItemText(control, TString_Lock(in_value->u.fOptionText.fText), TString_Length(in_value->u.fOptionText.fText), index);
		TString_Unlock(in_value->u.fOptionText.fText);
	} else if (TWnd_IsInstanceOf(control, TWave_ListCompo_ClassHandle(wave))) {
		index = AWSSelectCompo_CalcOptionIndex(control, in_value->u.fOptionText.fIndex);
		ret = TListCompo_ReplaceItemText(control, TString_Lock(in_value->u.fOptionText.fText), TString_Length(in_value->u.fOptionText.fText), index);
		TString_Unlock(in_value->u.fOptionText.fText);
	}else{
		SLIM_ASSERT(slim_false);
		ret = slim_false;
	}
	return ret;
}

static slim_bool
TAWSSelectCompo_IsSelected(TAWSControl in_control, slim_int in_index)
{
	TWnd control;
	slim_int index, n, flag, items;

	control = (TWnd)in_control;

	if (TWnd_IsInstanceOf(control, TWave_ChoiceCompo_ClassHandle(TWnd_Wave(control)))) {
		control = TChoiceCompo_DropDownList(control);
	}

	items = TListCompo_Items(control);
	n = 0;
	/* Ugh! heavy. (items ^ 2) */
	for (index = 0; index < items; index++){
		flag = TListCompo_ItemFlag(control, index);
		if (!(flag & WAVE_LISTCOMPO_ITEM_SEPARATOR)){
			if (n == in_index){
				if (flag & WAVE_LISTCOMPO_ITEM_SELECTED){
					return slim_true;
				}
				return slim_false;
			}
			n++;
		}
	}

	return slim_false;
}

static TAWSControl
AWSSelectCompo_New(TAWSControlInfo *in_info, slim_int *out_width, slim_int *out_height)
{
	TGUIStyle *guistyle;
	TRect r, cr;
	TGraphics dc;
	TWnd control, pane;
	TFontMetrics met;
	slim_int width, height, itemheight;
	slim_int flag;
	TWave *wave;
	TFont font;

	flag = (SLIM_AWS_TEXT_DIRECTION(in_info->fMode) == SLIM_AWS_TEXT_DIRECTION_RTL) ? (WAVE_WNDFLAG_RTL | WAVE_WNDFLAG_SCROLL_LEFTALIGN) : 0;
	font = WAVE_AWS_AWSFONT_TO_WAVEFONT(in_info->fAWSFont);
	control = slim_nil;
	pane = (TWnd)in_info->fAWSPane;
	wave = TWnd_Wave(pane);
	TWnd_ContentRect(pane, &cr);
	TWnd_CreateTemporaryGraphics(pane, &dc);
	TGraphics_FontMetrics(&dc, font, &met);
	TRect_SetXYWH(&r, -1000, -1000, met.fHeight, met.fHeight);

	if (in_info->fSize == 1) {
		control = TWave_ChoiceCompo_NewWithFlag(wave, pane, &r, flag, flag);
		if (control){
			TRect bound;
			TChoiceCompoStyle *style;

			if (in_info->fMultiple){
				TWnd_SetID(control, WAVE_AWS_PAGEINPUT_SELECT_CHOICE_MULTIPLE);
			}else{
				TWnd_SetID(control, WAVE_AWS_PAGEINPUT_SELECT_CHOICE);
			}
			if (!TAWSXXXCompo_ApplyCSSColor(control, in_info->fColor, in_info->fBackgroundColor)){
				goto error_exit_apply;
			}

			guistyle = TWnd_Style(control);
			style = TChoiceCompo_Style(control);
			TWave_ChoiceCompo_MinSize(wave, guistyle, style, TChoiceCompo_Mode(control), &width, &height);
			TRect_SetXYWH(&r, -1000, -1000, met.fHeight * in_info->fCols / 2 + width + style->fButtonWidth, met.fHeight + height);
			if (r.fWidth > cr.fWidth)
				r.fWidth = cr.fWidth;
			TWnd_FrameRectX(pane, &bound, TWnd_DesktopWnd(pane));
			TChoiceCompo_SetDropDownBoundRect(control, &bound);
			if (in_info->fMultiple)
				TChoiceCompo_SetMultiple(control, slim_true);
			TWnd_SetUserBehaviorProc(control, TAWSSelectCompo_ChoiceWBP);
		}
	}else{
		control = TWave_ListCompo_NewWithFlag(wave, pane, &r, flag, flag);
		if (control){
			if (in_info->fMultiple){
				TWnd_SetID(control, WAVE_AWS_PAGEINPUT_SELECT_LIST_MULTIPLE);
			}else{
				TWnd_SetID(control, WAVE_AWS_PAGEINPUT_SELECT_LIST);
			}

			if (!TAWSXXXCompo_ApplyCSSColor(control, in_info->fColor, in_info->fBackgroundColor)){
				goto error_exit_apply;
			}

			guistyle = TWnd_Style(control);
			TWave_ListCompo_MinSize(wave, guistyle, TListCompo_Style(control), TListCompo_Mode(control), &width, &height, &itemheight); /* use skin style */
			itemheight += met.fHeight;
			TRect_SetXYWH(&r, -1000, -1000, met.fHeight * (in_info->fCols + 1) / 2 + width, itemheight * in_info->fSize + height);
			if (r.fWidth > cr.fWidth)
				r.fWidth = cr.fWidth;
			if (in_info->fMultiple)
				TListCompo_SetMultiple(control, slim_true);
			TWnd_SetUserBehaviorProc(control, TAWSSelectCompo_ListWBP);
		}
	}
	if (!control){
		*out_width = 0;
		*out_height = 0;
		return slim_nil;
	}

	TWnd_SetUserData(control, (slim_opaque)in_info->fPageInputPix);
	TWnd_Hide(control);
	TWnd_Reshape(control, &r);
	TWnd_SetCharset(control, in_info->fCharset);
	if (in_info->fDisabled)
		TWnd_Disable(control);
	else
		TWnd_Enable(control);
	TWnd_SetFont(control, font);	/* TWnd_SetFont() must be called after the TWnd_SetCharset() */
	if (in_info->fSize == 1) {
		TWnd list = TChoiceCompo_DropDownList(control);
		if (list) {
			TWaveAWSContext *awsctx;
			WndBehaviorProc default_proc;

			TWnd_SetCharset(list, in_info->fCharset);
			TWnd_SetFont(list, font);
			awsctx = TWindowCompo_WaveAWSContext((TWnd)in_info->fAWSWindow);
			if (awsctx) {
				/* Only when TWaveAWSContext is set to WAVE AWS layer from application,
				 * you can set TAWSSelectCompo_DropDownListWBP.
				 */
				default_proc = TWnd_SetUserBehaviorProc(list, TAWSSelectCompo_DropDownListWBP);
				if (awsctx->fDropDownListWBP == slim_nil) {
					awsctx->fDropDownListWBP = default_proc;
				} else {
					/* Already wbp is set */
					SLIM_ASSERT(awsctx->fDropDownListWBP == default_proc);
				}
			}
		}
	}
	*out_width = r.fWidth;
	*out_height = r.fHeight;

	return control;
error_exit_apply:
	TWnd_Delete(control);
	*out_width = 0;
	*out_height = 0;
	return slim_nil;
}

/*				*/
/*	FileControl	*/
/*				*/
static slim_bool
TAWSFileCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	slim_pix page_input;
	TWave *wave;
	TWnd pane, window, button;

	wave = TWnd_Wave(self);
	pane = TWnd_Parent(self);
	button = (TWnd)TWnd_UserData(self);
	page_input = TAWSXXXCompo_PageInputPix(self);

	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(wave)));

	if (TTextBoxCompo_IsEditing(self)){
		TBrowser_PageInputNotifyKeyPress(TPaneCompo_Browser(pane), TPaneCompo_BrowserPane(pane), page_input, in_keycode, in_keychar, in_modifiers);
		return WAVE_CLASS_WBP(self, in_event);
	}

	if ((in_modifiers & SLIM_MODIFIER_MASK) == 0 && TWnd_IsEnabled(button)){
		/* focus move for file control's button */
		window = TPaneCompo_WindowCompo(pane);
		if (TFocusHandler_HandlerType(TWindowCompo_FocusHandler(window)) != SLIM_NF_BRFOCUS_TYPE_SEARCH_2WAY){
			if (in_keycode == SLIM_VK_RIGHT){
				TWnd_SetFocus(button);
				return slim_true;
			}
		}else{
			if (in_keycode == SLIM_VK_DOWN){
				TWnd_SetFocus(button);
				return slim_true;
			}
		}
	}
	if (TTextBoxCompo_Mode(self)->fKeyboardProc){
		/* Cann't jump to FEP from AWS->fEnterControlEditProc. */
		WAVE_CLASS_WBP(self, in_event);
	}
	return slim_false;
}

static slim_bool
TAWSFileCompo_HandleKeyRelease(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	slim_pix page_input;
	TWave *wave;
	TWnd pane;

	wave = TWnd_Wave(self);
	pane = TWnd_Parent(self);
	page_input = TAWSXXXCompo_PageInputPix(self);

	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(wave)));

	if (TTextBoxCompo_IsEditing(self)){
		TBrowser_PageInputNotifyKeyRelease(TPaneCompo_Browser(pane), TPaneCompo_BrowserPane(pane), page_input, in_keycode, in_keychar, in_modifiers);
		return WAVE_CLASS_WBP(self, in_event);
	}
	return slim_false;
}

static slim_bool
TAWSFileCompo_HandleAction(TWnd self, slim_int in_action, slim_int in_type, slim_opaque in_arg, TEvent *in_event)
{
	TWnd pane, button;
	TBrowser *browser;
	TBrowserPane *bp;
	slim_pix pix;

	pane = TWnd_Parent(self);
	button = (TWnd)TWnd_UserData(self);

	if (pane == slim_nil || button == slim_nil)
		return slim_true;	/* error exit */

	browser = TPaneCompo_Browser(pane);
	bp = TPaneCompo_BrowserPane(pane);
	switch (in_type){
	case WAVE_COMPO_TYPE_TEXTFIELD:
		if (in_action != WAVE_TEXTBOXCOMPO_ACTION_ENTER){
			break;
		}
		/* through */
	case WAVE_COMPO_TYPE_BUTTON:
		pix = (slim_pix)TWnd_UserData(button);
		TBrowser_PageInputNotifyKeyPress(browser, bp, pix, SLIM_VK_ENTER, SLIM_INTERNAL_NEWLINE, 0);
		TBrowser_PageInputNotifyKeyRelease(browser, bp, pix, SLIM_VK_ENTER, SLIM_INTERNAL_NEWLINE, 0);
		break;
	default:
		break;
	}
	return slim_true;
}

static void
TAWSFileCompo_Show(TWnd self)
{
	TWnd_Show(self);
	TWnd_Show((TWnd)TWnd_UserData(self));
}

static void
TAWSFileCompo_Hide(TWnd self)
{
	TWnd_Hide(self);
	TWnd_Hide((TWnd)TWnd_UserData(self));
}

static slim_bool
TAWSFileCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	TAWSXXXCompo_RemoveCSSColor(self);
	TWnd_Delete((TWnd)TWnd_UserData(self));
	return WAVE_CLASS_WBP(self, in_event);
}

static slim_bool
TAWSFileCompo_TextBoxWBP(TWnd self, TEvent *in_event)
{
	switch(in_event->fID){
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ACTION, in_event, TAWSFileCompo_HandleAction);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TAWSFileCompo_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TAWSFileCompo_HandleKeyRelease);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TAWSFileCompo_HandleFinalize);
	default:
		break;
	}
	return WAVE_CLASS_WBP(self, in_event);
}

static slim_bool
TAWSFileCompo_Button_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	TWaveAWSContext *awsctx;
	slim_pix page_input;
	TWave *wave;
	TWnd pane, window, file;

	wave = TWnd_Wave(self);
	pane = TWnd_Parent(self);
	file = TWnd_PrevSibling(self);
	page_input = (slim_pix)TWnd_UserData(self);

	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(wave)));
	SLIM_ASSERT(file && (TAWSXXXCompo_WaveInputType(file) == WAVE_AWS_PAGEINPUT_FILE));

	awsctx = TPaneCompo_WaveAWSContext(pane);
	if (awsctx && TWaveAWSContext_IsEnabledFileConttrolTextBoxFocus(awsctx)){
		if ((in_modifiers & SLIM_MODIFIER_MASK) == 0){
			/* focus move for file control's button */
			window = TPaneCompo_WindowCompo(pane);
			if (TFocusHandler_HandlerType(TWindowCompo_FocusHandler(window)) != SLIM_NF_BRFOCUS_TYPE_SEARCH_2WAY){
				if (in_keycode == SLIM_VK_LEFT){
					TWnd_SetFocus(file);
					return slim_true;
				}
			}else{
				if (in_keycode == SLIM_VK_UP){
					TWnd_SetFocus(file);
					return slim_true;
				}
			}
		}
	}
	
	if (in_keycode != SLIM_VK_ENTER) {
		return slim_false;
	}

	TBrowser_PageInputNotifyKeyPress(TPaneCompo_Browser(pane), TPaneCompo_BrowserPane(pane), page_input, in_keycode, in_keychar, in_modifiers);

	WAVE_CLASS_WBP(self, in_event);
	return slim_true;
}

static slim_bool
TAWSFileCompo_Button_HandleKeyRelease(TWnd self, slim_int in_keycode , slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	slim_pix page_input;
	TWave *wave;
	TWnd pane;
	
	if (in_keycode != SLIM_VK_ENTER) {
		return slim_false;
	}

	wave = TWnd_Wave(self);
	pane = TWnd_Parent(self);
	page_input = (slim_pix)TWnd_UserData(self);

	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(wave)));

	TBrowser_PageInputNotifyKeyRelease(TPaneCompo_Browser(pane), TPaneCompo_BrowserPane(pane), page_input, in_keycode, in_keychar, in_modifiers);
	WAVE_CLASS_WBP(self, in_event);

	return slim_true;
}

static slim_bool
TAWSFileCompo_Button_HandleAction(TWnd self, slim_int in_action, slim_int in_type, slim_opaque in_arg, TEvent *in_event)
{
	TEvent e;
	TWnd file;

	file = TWnd_PrevSibling(self);

	SLIM_ASSERT(file && (TAWSXXXCompo_WaveInputType(file) == WAVE_AWS_PAGEINPUT_FILE));

	TTextBoxCompo_EnterEdit(file, slim_true, 0);

	e.fTarget = self;
	e.fID = SLIM_EVENT_KEYRELEASE;
	e.fKeyCode = SLIM_VK_ENTER;
	WAVE_CLASS_WBP(self, &e);	/* setHilight(slim_false); */
	return slim_true;
}

static slim_bool
TAWSFileCompo_ButtonWBP(TWnd self, TEvent *in_event)
{
	switch (in_event->fID){
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TAWSFileCompo_Button_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TAWSFileCompo_Button_HandleKeyRelease);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ACTION, in_event, TAWSFileCompo_Button_HandleAction);
	default:
		break;
	}
	return WAVE_CLASS_WBP(self, in_event);
}

static slim_bool
TAWSFileCompo_KeyboardProc(TWnd self)
{
	TWnd pane, window;

	pane = TWnd_Parent(self);

	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(TWnd_Wave(self))));
	SLIM_ASSERT(TAWSXXXCompo_WaveInputType(self) == WAVE_AWS_PAGEINPUT_FILE);

	window = TPaneCompo_WindowCompo(pane);
	return TWindowCompo_FileControlBrowse(window, (slim_opaque)self);
}

SLIM_PRIVATE SLIM_ROM TTextBoxCompoMode cSlim_AWSFileControlMode = {
	0,	/* EchoChar */
	TAWSFileCompo_KeyboardProc,
	slim_false
};


static TString
AWSFileCompo_MakeInfoString(slim_char *in_accept, slim_int in_accept_len,
							slim_char *in_fullpath, slim_int in_fullpath_len,
							slim_char *in_mimetype, slim_int in_mimetype_len)
{
	TStringFormatCookie cookie;
	slim_bool ret = slim_true;
	TString work;

	work = String_NewSS(slim_nil, in_accept_len + in_fullpath_len + in_mimetype_len + 4);
	if (!work){
		return slim_nil;
	}
	TString_StartFormat(work, &cookie);
	ret = ret && TString_FormatSS(work, &cookie, in_accept, in_accept_len);
	ret = ret && TString_FormatChar(work, &cookie, SLIM_C('\x0d'));
	ret = ret && TString_FormatSS(work, &cookie, in_fullpath, in_fullpath_len);
	ret = ret && TString_FormatChar(work, &cookie, SLIM_C('\x0d'));
	ret = ret && TString_FormatSS(work, &cookie, in_mimetype, in_mimetype_len);
	ret = ret && TString_FormatChar(work, &cookie, SLIM_C('\x0d'));
	TString_EndFormat(work, &cookie);
	if (ret){
		return work;
	}
	TString_Delete(work);
	return slim_nil;
}

static slim_bool
TAWSFileCompo_SetInfoString(TWnd in_control, TString in_info_string)
{
	TString title;

	TWnd_ReplaceTitle(in_control, TString_Lock(in_info_string), TString_Length(in_info_string));
	TString_Unlock(in_info_string);
	title = TWnd_Title(in_control);
	if (title){
		return TString_EqualTS(title, in_info_string);
	}
	return slim_false;
}

void
TAWSFileCompo_LockInfo(TAWSControl in_control, slim_char **out_accept, slim_int *out_accept_len,
					   slim_char **out_fullpath, slim_int *out_fullpath_len,
					   slim_char **out_mimetype, slim_int *out_mimetype_len)
{
	slim_split_ss ss[3];
	TString info;

	info = TWnd_Title(in_control);
	SLIM_ASSERT(info);

	SLIM_SPLIT_SS_SET(ss[0], TString_Lock(info), TString_Length(info));

	slim_splboth_char(ss, SLIM_C('\x0d'));
	SLIM_SPLIT_SS_SET(ss[2], ss[1].s, ss[1].len);
	slim_splboth_char(ss, SLIM_C('\x0d'));

	if (out_accept)
		*out_accept = ss[2].s;
	if (out_accept_len)
		*out_accept_len = ss[2].len;
	if (out_fullpath)
		*out_fullpath = ss[1].s;
	if (out_fullpath_len)
		*out_fullpath_len = ss[1].len;
	if (out_mimetype)
		*out_mimetype = ss[0].s;
	if (out_mimetype_len)
		*out_mimetype_len = ss[0].len;
}

void
TAWSFileCompo_UnlockInfo(TAWSControl in_control)
{
	TString_Unlock(TWnd_Title(in_control));
}

slim_bool
TAWSFileCompo_SetFileInfo(TAWSControl in_control, slim_char *in_fullpath, slim_int in_fullpath_len,
							slim_char *in_mimetype, slim_int in_mimetype_len)
{
	slim_char *accept, *fullpath, *mime;
	slim_int accept_len, fullpath_len, mime_len;
	slim_bool ret;
	TString info;

	TAWSFileCompo_LockInfo(in_control, &accept, &accept_len, &fullpath, &fullpath_len, &mime, &mime_len);
	info = AWSFileCompo_MakeInfoString(accept, accept_len, in_fullpath, in_fullpath_len, in_mimetype, in_mimetype_len);
	TAWSFileCompo_UnlockInfo(in_control);
	if (info){
		ret = TAWSFileCompo_SetInfoString(in_control, info);
		TString_Delete(info);
		return ret;
	}
	return slim_false;
}

static slim_bool
TAWSFileCompo_SetFileSplitedName(TAWSControl in_control, slim_char *in_name, slim_int in_len)
{
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], in_name, in_len);
	slim_rsplboth_char(ss, SLIM_C('/'));
	if (ss[1].len == in_len) {
		SLIM_SPLIT_SS_SET(ss[0], in_name, in_len);
		slim_rsplboth_char(ss, SLIM_C('\\'));
	}
	TTextBoxCompo_SetSS(in_control, ss[1].s, ss[1].len);
	return slim_true;
}

static TAWSControl
AWSFileCompo_New(TAWSControlInfo *in_info, slim_int *out_width, slim_int *out_height)
{
	TWaveAWSContext *awsctx;
	TWnd pane = (TWnd)in_info->fAWSPane;
	TFontMetrics met;
	TRect r, tr, br;
	TWnd  text, button;
	TGraphics g;
	TFont font, btn_font;
	slim_char *s, *accept, *label;
	slim_int len, width, height, line, skip, accept_len, label_len, btn_charset;
	slim_int flag;
	TWave *wave;
	TString info;
	slim_bool ret;

	flag = (SLIM_AWS_TEXT_DIRECTION(in_info->fMode) == SLIM_AWS_TEXT_DIRECTION_RTL) ? WAVE_WNDFLAG_RTL : 0;
	font = WAVE_AWS_AWSFONT_TO_WAVEFONT(in_info->fAWSFont);
	wave = TWnd_Wave(pane);
	TWnd_CreateTemporaryGraphics(pane, &g);
	TGraphics_SetCharset(&g, in_info->fCharset);
	TGraphics_FontMetrics(&g, font, &met);

	TRect_SetXYWH(&tr, -1000, -1000, met.fHeight, met.fHeight);
	TRect_SetXYWH(&br, -1000, -1000, met.fHeight, met.fHeight);

	awsctx = TPaneCompo_WaveAWSContext(pane);
	if (awsctx && awsctx->fFileButtonLabel != slim_nil){
		TFontStyle style;

		label = awsctx->fFileButtonLabel;
		btn_charset = awsctx->fFileButtonCharset;
		style.fFontSize = met.fHeight;
		style.fFontSizeAdjust = 0; /* CSS2 */
		style.fFontStretch = 0;	/*	CSS2 */
		style.fFontStyle = SLIM_FONT_STYLE_NORMAL;
		style.fFontVariant = 0;/*not use*/
		style.fFontWeight = 0;/*not use*/
		btn_font = TGraphics_FindFont(&g, slim_nil, &style, btn_charset);
	}else{
		label = WV_AWS_FILECONTROL_BUTTON_LABEL;
		btn_charset = in_info->fCharset;
		btn_font = font;
	}
	label_len = slim_strlen(label);

	text = TWave_TextBoxCompo_NewFieldWithFlag(wave, pane, &tr, flag, flag);
	if (!text){
		goto error_exit_text;
	}
	button = TWave_ButtonCompo_NewPushWithFlag(wave, pane, &br, label, label_len, flag, flag);
	if (!button){
		goto error_exit_button;
	}

	TWnd_Hide(text);
	TWnd_Hide(button);
	TWnd_SetCharset(text, in_info->fCharset);
	TWnd_SetCharset(button, btn_charset);
	TWnd_SetFont(text, font);	/* TWnd_SetFont() must be called after the TWnd_SetCharset() */
	TWnd_SetFont(button, btn_font);	/* TWnd_SetFont() must be called after the TWnd_SetCharset() */

	if (in_info->fText){
		s = TString_Lock(in_info->fText);
		len = TString_Length(in_info->fText);
	}else{
		s = SLIM_T("");
		len = 0;
	}
	if (in_info->fAccept){
		accept = TString_Lock(in_info->fAccept);
		accept_len = TString_Length(in_info->fAccept);
	}else{
		accept = SLIM_T("");
		accept_len = 0;
	}
	info = AWSFileCompo_MakeInfoString(accept, accept_len, s, len, SLIM_T(""), 0);
	/* set diplay name */
	ret = TAWSFileCompo_SetFileSplitedName((TAWSControl)text, s, len);	/* TTextBoxCompo_SetTS() must be called after the TWnd_SetCharset() */
	if (in_info->fAccept){
		TString_Unlock(in_info->fAccept);
	}
	if (in_info->fText){
		TString_Unlock(in_info->fText);
	}
	if (!info){
		goto error_exit_path;
	}
	if (!ret){
		TString_Delete(info);
		goto error_exit_path;
	}
	/* set file path */
	ret = TAWSFileCompo_SetInfoString((TAWSControl)text, info);
	TString_Delete(info);
	if (!ret){
		goto error_exit_path;
	}

	TWnd_SetUserData(text, (slim_opaque)button);
	TWnd_SetUserData(button, (slim_opaque)in_info->fPageInputPix);

	/* calc size  */
	/* textbox size */
	TWnd_SetID(text, WAVE_AWS_PAGEINPUT_FILE);
	TWnd_SetID(button, WAVE_AWS_PAGEINPUT_FILE_BUTTON);

	if (!TAWSXXXCompo_ApplyCSSColor(text, in_info->fColor, in_info->fBackgroundColor)){
		goto error_exit_apply;
	}

	TWave_TextBoxCompo_MinSize(wave, TWnd_Style(text), TTextBoxCompo_Style(text), &width, &height, &line, &skip);
	TRect_SetXYWH(&tr, 0, 0, met.fHeight * (in_info->fSize + 1) / 2 + width, met.fHeight + height);
	TTextBoxCompo_SetStyle(text, TTextBoxCompo_Style(text));	/* apply font metrics by TWnd_SetFont() */
	TWnd_Reshape(text, &tr);
	TTextBoxCompo_SetMode(text, (TTextBoxCompoMode*)&cSlim_AWSFileControlMode);

	/* button size */
	TWave_ButtonCompo_MinSize(wave, TWnd_Style(button), TButtonCompo_Style(button), WAVE_BUTTONCOMPO_TYPE_PUSH, &r, &br);
	br.fX = tr.fX + tr.fWidth;
	br.fY = 0;
	br.fWidth += TGraphics_CharsWidth(&g, TWnd_Font(button), label, 0, label_len);
	br.fHeight += met.fHeight;
	TWnd_Reshape(button, &br);

	/* base wnd size */
	TRect_SetXYWH(&r, tr.fX, tr.fY, tr.fWidth + br.fWidth, SLIM_MAX(tr.fHeight, br.fHeight));
	tr.fHeight = r.fHeight;
	br.fHeight = r.fHeight;

	if (in_info->fReadonly){
		TTextBoxCompo_SetReadOnly(text, slim_true);
		TWnd_Disable(button);
	}
	if (in_info->fDisabled){
		TWnd_Disable(text);
		TWnd_Disable(button);
	}
	TWnd_SetUserBehaviorProc(text, TAWSFileCompo_TextBoxWBP);
	TWnd_SetUserBehaviorProc(button, TAWSFileCompo_ButtonWBP);
	*out_width = r.fWidth;
	*out_height = r.fHeight;
	return text;

error_exit_apply:
error_exit_path:
	TWnd_Delete(button);
error_exit_button:
	TWnd_Delete(text);
error_exit_text:
	*out_width = 0;
	*out_height = 0;
	return slim_nil;
}

TAWSControl
WaveAWS_NewControl(TAWSControlInfo *in_info)
{
	TWaveAWSContext *awsctx;
	TAWSControl control;
	TAWSControlInfo info;
	slim_int width, height;

	info = *in_info;
	awsctx = TWindowCompo_WaveAWSContext(in_info->fAWSWindow);

	if (awsctx && awsctx->fMaxControlsPerWindow >= 0){
		if (TWindowCompo_ControlCount(in_info->fAWSWindow) >= awsctx->fMaxControlsPerWindow){
			/* too many controls. */
			return slim_nil;
		}
	}

	if (awsctx && awsctx->fPrepareNewControlProc){
		if (!(awsctx->fPrepareNewControlProc)(awsctx, &info)){
			return slim_nil;
		}
	}

	switch(in_info->fInputType){
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_TEXTAREA:
		control = AWSTextBoxCompo_New(&info, &width, &height);
		break;
	case SLIM_PAGEINPUT_CHECKBOX:
	case SLIM_PAGEINPUT_RADIO:
		control = AWSCheckCompo_New(&info, &width, &height);
		break;
	case SLIM_PAGEINPUT_SUBMIT:
	case SLIM_PAGEINPUT_RESET:
	case SLIM_PAGEINPUT_BUTTON:
		control = AWSButtonCompo_New(&info, &width, &height);
		break;
	case SLIM_PAGEINPUT_SELECT:
		control = AWSSelectCompo_New(&info, &width, &height);
		break;
	case SLIM_PAGEINPUT_FILE:
		control = AWSFileCompo_New(&info, &width, &height);
		break;
	case SLIM_PAGEINPUT_HIDDEN:
		return slim_nil;
	case SLIM_PAGEINPUT_OPTION:
	case SLIM_PAGEINPUT_IMAGE:
		control = slim_nil;
		break;
	default:
		SLIM_ASSERT(slim_false);
		control = slim_nil;
		break;
	}

	SLIM_ASSERT(control == slim_nil || (control && !TWnd_IsShowing(control)));

	if (awsctx && awsctx->fCleanupNewControlProc){
		(awsctx->fCleanupNewControlProc)(awsctx, &info, &control, &width, &height);
	}

	if (control) {
		TWindowCompo_RaizeFocusLayer(in_info->fAWSWindow, in_info->fAWSPane);
		TWindowCompo_IncrDecrControlCount(in_info->fAWSWindow, 1);
	}

	return control;
}

slim_bool
WaveAWS_AddSelectItem(TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info)
{
	return TAWSSelectCompo_AddItem(in_control, in_info, in_next_info);
}

slim_bool
WaveAWS_RemoveSelectItem(TAWSControl in_control, slim_pix in_option_pix, slim_int in_index)
{
	return TAWSSelectCompo_RemoveItem(in_control, in_option_pix, in_index);
}

slim_bool
WaveAWS_AddOptGroup(TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info,
			slim_opaque *out_awsoptgroup)
{
	return TAWSSelectCompo_AddOptGroup(in_control, in_info, in_next_info, out_awsoptgroup);
}

slim_bool
WaveAWS_RemoveOptGroup(TAWSControl in_control, slim_pix in_optgroup_pix, slim_opaque in_awsoptgroup)
{
	return TAWSSelectCompo_RemoveOptGroup(in_control, in_optgroup_pix, in_awsoptgroup);
}


static void
TAWSXXXCompo_Resize(TWnd in_control, slim_int in_width, slim_int in_height)
{
	/* Ugh!: fBorderWidth[4], fPadding[4]?? */
	TFontMetrics met;
	TGraphics g;
	slim_int width, height, item_height;
	TRect r, tr;
	TWave *wave;
	TFont font;
	TWnd button;

	width = height = -1;
	wave = TWnd_Wave(in_control);
	font = TWnd_Font(in_control);
	TWnd_CreateTemporaryGraphics(in_control, &g);
	TGraphics_FontMetrics(&g, font, &met);
	if (TWnd_UserBehaviorProc(in_control) == TAWSFileCompo_TextBoxWBP){
		/* file control */
		button = (TWnd)TWnd_UserData(in_control);

		TWnd_FrameRectX(button, &tr, button);
		width = tr.fWidth + wave->fFontStyle.fFontSize / 2;
		TWnd_Resize(in_control, in_width - width, in_height);
		return;
	}else if (TWnd_IsInstanceOf(in_control, TWave_ButtonCompo_ClassHandle(wave, WAVE_BUTTONCOMPO_TYPE_RADIO))){
		TWave_ButtonCompo_MinSize(wave, slim_nil, TButtonCompo_Style(in_control), WAVE_BUTTONCOMPO_TYPE_RADIO, &r, &tr);
		width = tr.fWidth + met.fHeight;
		height = tr.fHeight + met.fHeight;
	}else if (TWnd_IsInstanceOf(in_control, TWave_ButtonCompo_ClassHandle(wave, WAVE_BUTTONCOMPO_TYPE_CHECKBOX))){
		TWave_ButtonCompo_MinSize(wave, slim_nil, TButtonCompo_Style(in_control), WAVE_BUTTONCOMPO_TYPE_CHECKBOX, &r, &tr);
		width = tr.fWidth + met.fHeight;
		height = tr.fHeight + met.fHeight;
	}else if (TWnd_IsInstanceOf(in_control, TWave_ButtonCompo_ClassHandle(wave, WAVE_BUTTONCOMPO_TYPE_PUSH))){
		TWave_ButtonCompo_MinSize(wave, slim_nil, TButtonCompo_Style(in_control), WAVE_BUTTONCOMPO_TYPE_PUSH, &r, &tr);
		width = tr.fWidth + met.fHeight * 4 / 2;
		height = tr.fHeight + met.fHeight;
	}else if (TWnd_IsInstanceOf(in_control, TWave_TextBoxCompo_ClassHandle(wave))){
		TWave_TextBoxCompo_MinSize(wave, slim_nil, TTextBoxCompo_Style(in_control), &width, &height, slim_nil, slim_nil);
		width += met.fHeight * 4 / 2;
		height += met.fHeight;
	}else if (TWnd_IsInstanceOf(in_control, TWave_ChoiceCompo_ClassHandle(wave))){
		TWave_ChoiceCompo_MinSize(wave, slim_nil, TChoiceCompo_Style(in_control), TChoiceCompo_Mode(in_control), &width, &height);
		width += met.fHeight * 4 / 2;
		height += met.fHeight;
	}else if (TWnd_IsInstanceOf(in_control, TWave_ListCompo_ClassHandle(wave))){
		TWave_ListCompo_MinSize(wave, slim_nil, TListCompo_Style(in_control), TListCompo_Mode(in_control), &width, &height, &item_height);
		width += met.fHeight * 4 / 2;
		height += met.fHeight + item_height;
	}else{
		TRect_SetXYWH(&tr, 0, 0, 0, 0);
	}

	if (in_width < width){
		in_width = width;
	}
	if (in_height < height){
		in_height = height;
	}
	TWnd_Resize(in_control, in_width, in_height);
}

slim_bool
WaveAWS_SetControlValue(TAWSControl in_control, TPageInputValue *in_value)
{
	slim_bool ok;
	slim_int type;
	slim_opaque arg;
	TWnd control = (TWnd)in_control;
	TWave *wave;

	if (control == slim_nil)
		return slim_false;
	wave = TWnd_Wave(control);
	ok = slim_false;

	switch(in_value->fValueType){
	case SLIM_PAGEINPUT_VALUE_FILE_FULLPATH:
	case SLIM_PAGEINPUT_VALUE_FILE_MIMETYPE:
	/* case SLIM_PAGEINPUT_VALUE_FILE: */
	/* Ugh!: */
		{
			TString file, mime;
			slim_char *fullpath, *mimetype;
			slim_int fullpath_len, mimetype_len;

			file = in_value->u.fFullPath;
			mime = in_value->u.fMIMEType;
			if (file){
				fullpath = TString_Lock(file);
				fullpath_len = TString_Length(file);
			}else{
				fullpath = SLIM_T("");
				fullpath_len = 0;
			}
			if (mime){
				mimetype = TString_Lock(mime);
				mimetype_len = TString_Length(mime);
			}else{
				mimetype = SLIM_T("");
				mimetype_len = 0;
			}
			ok = TAWSFileCompo_SetFileInfo(in_control, fullpath, fullpath_len, mimetype, mimetype_len);
			if (ok){
				ok = TAWSFileCompo_SetFileSplitedName(in_control, fullpath, fullpath_len);
			}
			if (mime){
				TString_Unlock(mime);
			}
			if (file){
				TString_Unlock(file);
			}
		}
		break;
	case SLIM_PAGEINPUT_VALUE_TEXT:
		if (TWnd_UserBehaviorProc(control) == TAWSFileCompo_TextBoxWBP) {
			slim_bool is_reset;

			if (in_value->u.fText.fText) {
				TWnd_SetCharset(control, in_value->u.fText.fCharset);
				TTextBoxCompo_SetTS(control, in_value->u.fText.fText);
				is_reset = (TString_Length(in_value->u.fText.fText) == 0);
			} else {
				TWnd_SetCharset(control, in_value->u.fText.fCharset);
				TTextBoxCompo_SetCS(control, SLIM_T(""));
				is_reset = slim_true;
			}
			if (is_reset) {
				TAWSFileCompo_SetFileInfo(in_control, SLIM_T(""), 0, SLIM_T(""), 0);
			}
		}else{
			if (in_value->u.fText.fText) {
				TAWSTextCompo_SetTS(control, in_value->u.fText.fText, in_value->u.fText.fCharset);
			} else {
				TAWSTextCompo_SetSS(control, SLIM_T(""), 0, in_value->u.fText.fCharset);
			}
		}
		ok = slim_true;
		break;
	case SLIM_PAGEINPUT_VALUE_CHECKED:
		TButtonCompo_SetChecked(control, in_value->u.fChecked);
		ok = slim_true;
		break;

	case SLIM_PAGEINPUT_STYLE_SIZE:
		TAWSXXXCompo_Resize(control, in_value->u.fSize.fWidth, in_value->u.fSize.fHeight);
		ok = slim_true;
		break;

	case SLIM_PAGEINPUT_VALUE_SELECTED:
		if (TWnd_IsInstanceOf(control, TWave_ChoiceCompo_ClassHandle(wave))) {
			if (TChoiceCompo_IsMultiple(control)) {
				TChoiceCompo_SetItemSelected(control, in_value->u.fOption.fSelected, in_value->u.fOption.fIndex);
			} else if (in_value->u.fOption.fSelected){
				TChoiceCompo_SetCurrentSelectedItem(control, in_value->u.fOption.fIndex);
				TListCompo_SetCurrentSelectedItem(TChoiceCompo_DropDownList(control), in_value->u.fOption.fIndex);
			} else if (TChoiceCompo_CurrentSelectedItemIndex(control) == in_value->u.fOption.fIndex) {
				TChoiceCompo_SetCurrentSelectedItem(control, -1);
				TListCompo_SetCurrentSelectedItem(TChoiceCompo_DropDownList(control), -1);
			}
		} else {
			if (TListCompo_IsMultiple(control)){
				TListCompo_SetItemSelected(control, in_value->u.fOption.fSelected, in_value->u.fOption.fIndex);
			} else if (in_value->u.fOption.fSelected){
				TListCompo_SetCurrentSelectedItem(control, in_value->u.fOption.fIndex);
			} else if (TListCompo_CurrentSelectedItemIndex(control) == in_value->u.fOption.fIndex) {
				TListCompo_SetCurrentSelectedItem(control, -1);
			}
		}
		ok = slim_true;
		break;

	case SLIM_PAGEINPUT_VALUE_OPTION_TEXT:
		ok = TAWSSelectCompo_SetOptionText(in_control, in_value);
		break;

	case SLIM_PAGEINPUT_STYLE_DISABLED:
		if (TWnd_UserBehaviorProc(control) == TAWSFileCompo_TextBoxWBP) {
			if (!in_value->u.fDisabled) {
				TWnd_Enable(control);
				TWnd_Enable((TWnd)TWnd_UserData(control));
			} else {
				TWnd_Disable(control);
				TWnd_Disable((TWnd)TWnd_UserData(control));
			}
		} else {
			if (!in_value->u.fDisabled)
				TWnd_Enable(control);
			else
				TWnd_Disable(control);
		}
		ok = slim_true;
		break;

	case SLIM_PAGEINPUT_STYLE_OPTION_DISABLED:
		/* u.fOptionDisabled.fDisabled, u.fOptioinDisabled.fIndex */
		ok = slim_true;
		break;

	case SLIM_PAGEINPUT_STYLE_READONLY:
		/* FILE TEXT PASSWORD TEXTAREA */
		TTextBoxCompo_SetReadOnly(control, in_value->u.fReadonly);
		if (TWnd_UserBehaviorProc(control) == TAWSFileCompo_TextBoxWBP) {
			/* FILE */
			TWnd wnd;
			wnd = (TWnd)TWnd_UserData(control);

			SLIM_ASSERT(wnd != slim_nil);

			if (in_value->u.fReadonly){
				TWnd_Disable(wnd);
			}else{
				TWnd_Enable(wnd);
			}
			ok = slim_true;
		} else {
			ok = slim_true;
		}
		break;

	case SLIM_PAGEINPUT_STYLE_MAXLENGTH:
		TTextBoxCompo_FormatRestriction(control, &type, &arg);
		if (type == WAVE_TEXTBOXCOMPO_FORMAT_AWS && arg){
			/* TEXT PASSWORD */
			ok = TTextBoxAWSRestriction_SetMaxLength((TTextBoxAWSRestriction)arg, in_value->u.fMaxLength);
		}else{
			/* FILE */
			TTextBoxCompo_SetLimitLength(control, in_value->u.fMaxLength);
			ok = slim_true;
		}
		break;

	case SLIM_PAGEINPUT_STYLE_SELECT:
		/* FILE TEXT PASSWORD */
		ok = TTextBoxCompo_SetSelectableRange(control, 0, TTextBoxCompo_Length(control));
		break;

	case SLIM_PAGEINPUT_STYLE_COLOR:
		if (control){
			ok = TAWSXXXCompo_ApplyCSSColor(control, in_value->u.fColor.fColor, in_value->u.fColor.fBackgroundColor);
		}
		break;
	case SLIM_PAGEINPUT_STYLE_AWSFONT:
		TWnd_SetFont(control, WAVE_AWS_AWSFONT_TO_WAVEFONT(in_value->u.fAWSFont));
		TWnd_InvalContentRect(control);
		if (TWnd_UserBehaviorProc(control) == TAWSFileCompo_TextBoxWBP) {
			/* FILE */
			TWnd wnd;

			wnd = (TWnd)TWnd_UserData(control);
			TWnd_SetFont(wnd, WAVE_AWS_AWSFONT_TO_WAVEFONT(in_value->u.fAWSFont));
			TWnd_InvalContentRect(wnd);
		}
		ok = slim_true;
		break;
	default:
		ok = slim_false;
		break;
	}

	return ok;
}

static slim_int
wave_aws_select_calc_max_width(TWnd in_list)
{
	TGraphics g;
	slim_int items, index, w, width, len;
	TString text;
	TFont font;

	slim_int flag;

	font = TWnd_Font(in_list);
	width = 0;
	items = TListCompo_Items(in_list);
	TWnd_CreateTemporaryGraphics(in_list, &g);

	for (index = 0; index < items; index++){
		text = TListCompo_ItemText(in_list, index);
		len = TString_Length(text);
		w = TGraphics_CharsWidth(&g, font, TString_Lock(text), 0, len);

		flag = TListCompo_ItemFlag(in_list, index);
		w += WAVE_LISTCOMPO_ITEM_INDENT(flag);

		TString_Unlock(text);
		if (w > width){
			width = w;
		}
	}
	return width;
}

static slim_bool
ControlNaturalSize(TAWSControl in_control, TAWSControlInfo *in_info, slim_int *out_width, slim_int *out_height)
{
	TWnd wnd = (TWnd)in_control, pane = (TWnd)in_info->fAWSPane;
	TGraphics graphics;
	TFontMetrics font_metrics;
	TWave *wave;
	slim_int width = 0, height = 0;
	slim_bool ret = slim_false;
	TRect pane_content_rect;
	TFont font;

	wave = TWnd_Wave(wnd);
	font = WAVE_AWS_AWSFONT_TO_WAVEFONT(in_info->fAWSFont);
	TWnd_CreateTemporaryGraphics(wnd, &graphics);
	TGraphics_FontMetrics(&graphics, font, &font_metrics);

	switch (in_info->fInputType) {
	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_TEXTAREA:
		{
			TTextBoxCompoStyle *style;
			slim_int minwidth, minheight, lineheight, lineskip, vscrollwidth, font_width;
			TTextBoxCompoMode *textmode;

			font_width = TGraphics_CharsWidth(&graphics, font, SLIM_T("W"), 0, 1);	/* Ugh!: met.fMaxWidth? */
			style = TTextBoxCompo_Style(wnd);
			TWave_TextBoxCompo_MinSize(wave, slim_nil, style, &minwidth, &minheight, &lineheight, &lineskip);
			if (in_info->fInputType == SLIM_PAGEINPUT_TEXTAREA) {
				textmode = TTextBoxCompo_Mode(wnd);
				vscrollwidth = 0;
				if (textmode && textmode->fNoHideVScrollBar) {
					vscrollwidth = TWave_GUIStyle_SystemStyle(wave)->fScroll.fScrollSize;
					if (vscrollwidth < 0) {
						vscrollwidth = 0;
					}
				}
				width = vscrollwidth + minwidth + font_width * in_info->fCols;
				height = minheight + lineheight + (lineskip + font_metrics.fHeight) * in_info->fRows - lineskip;
			} else {
				width = minwidth + font_width * in_info->fSize;
				height = minheight + lineheight + font_metrics.fHeight;
			}
		}
		ret = slim_true;
		break;
	case SLIM_PAGEINPUT_CHECKBOX:
	case SLIM_PAGEINPUT_RADIO:
		break;
	case SLIM_PAGEINPUT_SUBMIT:
	case SLIM_PAGEINPUT_RESET:
	case SLIM_PAGEINPUT_BUTTON:
		break;
	case SLIM_PAGEINPUT_SELECT:
		if (TWnd_IsInstanceOf(wnd, TWave_ChoiceCompo_ClassHandle(wave))) {
			TWave_ChoiceCompo_MinSize(wave, slim_nil, TChoiceCompo_Style(wnd), TChoiceCompo_Mode(wnd), &width, &height);
			width += TChoiceCompo_Style(wnd)->fButtonWidth;
			height += font_metrics.fHeight;
			ret = slim_true;
			wnd = TChoiceCompo_DropDownList(wnd);
		} else if (TWnd_IsInstanceOf(wnd, TWave_ListCompo_ClassHandle(wave))) {
			slim_int itemheight;

			TWave_ListCompo_MinSize(wave, slim_nil, TListCompo_Style(wnd), TListCompo_Mode(wnd), &width, &height, &itemheight);
			itemheight += font_metrics.fHeight;
			height += itemheight * in_info->fSize;
			ret = slim_true;
		} else {
			SLIM_ASSERT(slim_false);
		}
		width += wave_aws_select_calc_max_width(wnd);
		break;
	case SLIM_PAGEINPUT_FILE:
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	if (ret) {
		TWnd_ContentRect(pane, &pane_content_rect);
		if (width > pane_content_rect.fWidth) {
			width = pane_content_rect.fWidth;
		}
	}
	*out_width = width;
	*out_height = height;

	return ret;
}

slim_bool
WaveAWS_GetControlValue(TAWSControl in_control, TPageInputValue *out_value)
{
	slim_bool ok;
	TWnd control = (TWnd)in_control;
	TWave *wave;

	if (in_control == slim_nil)
		return slim_false;

	wave = TWnd_Wave(control);
	switch(out_value->fValueType){
	case SLIM_PAGEINPUT_VALUE_FILE_FULLPATH:
	case SLIM_PAGEINPUT_VALUE_FILE_MIMETYPE:
		{
			slim_char *accept, *fullpath, *mimetype;
			slim_int accept_len, fullpath_len, mimetype_len;
			TString file, mime;

			TAWSFileCompo_LockInfo(control, &accept, &accept_len, &fullpath, &fullpath_len, &mimetype, &mimetype_len);
			if (out_value->fValueType == SLIM_PAGEINPUT_VALUE_FILE_FULLPATH) {
				file = String_NewSS(fullpath, fullpath_len);
				if (file) {
					out_value->u.fFullPath = file;
					ok = slim_true;
				} else {
					ok = slim_false;
				}
			} else {
				SLIM_ASSERT(out_value->fValueType == SLIM_PAGEINPUT_VALUE_FILE_MIMETYPE);
				mime = String_NewSS(mimetype, mimetype_len);
				if (mime) {
					out_value->u.fMIMEType = mime;
					ok = slim_true;
				} else {
					ok = slim_false;
				}
			}
			TAWSFileCompo_UnlockInfo(control);
		}
		break;
	case SLIM_PAGEINPUT_VALUE_TEXT:
		if (TWnd_UserBehaviorProc(control) == TAWSFileCompo_TextBoxWBP){
			/* file control */
			slim_char *accept, *fullpath, *mimetype;
			slim_int accept_len, fullpath_len, mimetype_len;
			TString file;

			TAWSFileCompo_LockInfo(control, &accept, &accept_len, &fullpath, &fullpath_len,
					&mimetype, &mimetype_len);
			file = String_NewSS(fullpath, fullpath_len);
			TAWSFileCompo_UnlockInfo(control);
			out_value->u.fText.fText = file;
		}else{
			out_value->u.fText.fText = TTextBoxCompo_TString(control);
		}
		out_value->u.fText.fCharset = TWnd_Charset(control);
		ok = (out_value->u.fText.fText != slim_nil);
		break;

	case SLIM_PAGEINPUT_VALUE_CHECKED:
		out_value->u.fChecked = TButtonCompo_IsChecked(control);
		ok = slim_true;
		break;

	case SLIM_PAGEINPUT_STYLE_SIZE:
		{
			TRect rect;

			TWnd_FrameRectX(control, &rect, TWnd_Parent(control));
			if (TWnd_UserBehaviorProc(control) == TAWSFileCompo_TextBoxWBP){
				/* file control */
				TRect r;
				TWnd button = (TWnd)TWnd_UserData(control);

				TWnd_FrameRectX(button, &r, button);
				rect.fWidth += r.fWidth + wave->fFontStyle.fFontSize / 2;
			}
			out_value->u.fSize.fWidth = rect.fWidth;
			out_value->u.fSize.fHeight = rect.fHeight;
			/* Ugh!: fBorderWidth[4], fPadding[4]?? */
			ok = slim_true;
		}
		break;

	case SLIM_PAGEINPUT_VALUE_SELECTED:
		out_value->u.fOption.fSelected = TAWSSelectCompo_IsSelected(control, out_value->u.fOption.fIndex);
		ok = slim_true;
		break;

	case SLIM_PAGEINPUT_VALUE_OPTION_TEXT:
		{
			TString str = slim_nil;

			if (TWnd_IsInstanceOf(control, TWave_ChoiceCompo_ClassHandle(wave)))
				str = TChoiceCompo_ItemText(control, out_value->u.fOptionText.fIndex);
			else if (TWnd_IsInstanceOf(control, TWave_ListCompo_ClassHandle(wave)))
				str = TListCompo_ItemText(control, out_value->u.fOptionText.fIndex);

			out_value->u.fOptionText.fText = (str != slim_nil) ? String_NewTS(str) : slim_nil;
			out_value->u.fOptionText.fCharset = TWnd_Charset((TWnd)control);
			ok = (out_value->u.fOptionText.fText != slim_nil);
		}
		break;

	case SLIM_PAGEINPUT_STYLE_DISABLED:
		out_value->u.fDisabled = !TWnd_IsEnabled(control);
		ok = slim_true;
		break;

	case SLIM_PAGEINPUT_STYLE_OPTION_DISABLED:
		ok = slim_false;
		/* never called */
		break;
	case SLIM_PAGEINPUT_STYLE_NATURALSIZE:
		ok = ControlNaturalSize(in_control, out_value->u.fNaturalSize.fAWSControlInfo, &out_value->u.fNaturalSize.fWidth, &out_value->u.fNaturalSize.fHeight);
		break;
	default:
		ok = slim_false;
		break;
	}

	return ok;
}

void
WaveAWS_ShowControl(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSControl in_control, slim_int in_type, slim_bool in_show)
{
	TWnd control;

	control = (TWnd)in_control;

	if (in_show) {
		if (TAWSXXXCompo_WaveInputType(control) == WAVE_AWS_PAGEINPUT_FILE){
			TAWSFileCompo_Show(control);
		}else{
			TWnd_Show(control);
		}
	}else{
		if (TAWSXXXCompo_WaveInputType(control) == WAVE_AWS_PAGEINPUT_FILE){
			TAWSFileCompo_Hide(control);
		}else{
			TWnd_Hide(control);
		}
	}
}

void
WaveAWS_MoveControlTo(TAWSPane in_pane, TAWSControl in_control, slim_int in_type, slim_int in_x, slim_int in_y)
{
	TWnd control = (TWnd)in_control;

	if (TWnd_UserBehaviorProc(control) == TAWSFileCompo_TextBoxWBP) {
		TWnd button;
		TRect frame_rect;

		button = (TWnd)TWnd_UserData(control);
		TWnd_FrameRectX(control, &frame_rect, control);
		TWnd_Move(button, in_x + frame_rect.fWidth + TWnd_Wave(button)->fFontStyle.fFontSize / 2, in_y);
	}
	TWnd_Move(control, in_x, in_y);
}

void
WaveAWS_DeleteControl(TAWSPane in_pane, TAWSControl in_control, slim_int in_type)
{
	TWnd pane = (TWnd)in_pane;
	TWnd control = (TWnd)in_control;

	if (TWnd_UserBehaviorProc(control) != TAWSFileCompo_TextBoxWBP) {
		TWnd_SetUserData((TWnd)control, (slim_opaque)slim_pix_nil);
	}else{
		TWnd_SetUserData((TWnd)TWnd_UserData(control), (slim_opaque)slim_pix_nil);
	}
	TPaneCompo_AWSDeleteControl(pane, in_control, in_type);
	TWindowCompo_IncrDecrControlCount(TPaneCompo_WindowCompo(pane), -1);
}

void
WaveAWS_EnterControlEdit(TAWSPane in_pane, TAWSControl in_control)
{
	TWnd focus;
	TWave *wave;

	wave = TWnd_Wave((TWnd)in_pane);
	TWindowCompo_SetPaneFocus(TPaneCompo_WindowCompo(in_pane), in_pane);
	if (in_control){
		focus = (TWnd)in_control;
		TPaneCompo_SetFocusedControl(in_pane, in_control);
	}else{
		focus = (TWnd)in_pane;
		TPaneCompo_SetFocusedControl(in_pane, slim_nil);
	}

	if (TWnd_IsShowing(in_pane)){
		if (TWnd_IsEnabled(focus) && TWnd_IsShowing(focus)) {
			if (TWnd_IsInstanceOf(focus, TWave_TextBoxCompo_ClassHandle(wave))
				&& !TTextBoxCompo_IsEditing(focus)){
				TTextBoxCompo_EnterEdit(focus, slim_true, 0);
			}else if (TWnd_IsInstanceOf(focus, TWave_ListCompo_ClassHandle(wave))
				&& !TListCompo_IsSelecting(focus)) {
				TListCompo_SetSelecting(focus, slim_true);
			}else if (TWnd_IsInstanceOf(focus, TWave_ChoiceCompo_ClassHandle(wave))
				&& !TChoiceCompo_IsEnterDropDown(focus)){
				TChoiceCompo_EnterDropDown(focus);
			}
		}
	}
}

static slim_bool
wave_aws_calc_border_coordinate(TRect *in_inner_r, TRect *in_outer_r, slim_int in_edge, slim_int *out_points)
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
wave_aws_calc_border_color(slim_int in_edge, slim_int in_style, TColor in_color, TColor *out_lt,TColor *out_rb)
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
wave_aws_calc_border_param(slim_int *in_points, slim_int in_edge, slim_int *out_width, slim_int *out_lt_mod,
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
wave_aws_calc_ext_border_param(slim_int in_edge, slim_int* in_points, slim_int in_piece, slim_int *out_outer_lt,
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
wave_aws_calc_border_space(slim_int in_draw_space, slim_int in_piece, slim_int *inout_space, slim_int *out_piece_num, slim_int *out_mod)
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
wave_aws_calc_border_next_point(slim_int *inout_draw_point, slim_int *inout_cnt, slim_int in_s, slim_int in_mod,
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
wave_aws_draw_ext_border(TAWSDrawContext in_dc, slim_int in_edge, slim_int *in_points, TColor in_color, slim_int in_style)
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
	if(!wave_aws_calc_border_param(in_points, in_edge, &width, &lt_mod, &rb_mod, &lt_v, &rb_v, &lt_s, &rb_s))
		return;

	/* determine piece size*/
	piece = space = width;
	if(in_style == SLIM_STYLE_ENUM_DASHED){
		piece = width * 5 / 2;
	}

	/* determine drawing point */
	wave_aws_calc_ext_border_param(in_edge, in_points, piece, &outer_lt_point, &outer_rb_point, &inner_lt_point, &inner_rb_point, &draw_space);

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
		wave_aws_calc_border_next_point(&lt_point, &lt_cnt, lt_s, lt_mod, lt_v, width);
		wave_aws_calc_border_next_point(&rb_point, &rb_cnt, rb_s, rb_mod, rb_v, width);
	}

	draw_space -= 2*piece;
	if(draw_space <= 0)
		return;

	/* determine space size and piece num*/
	if(!wave_aws_calc_border_space(draw_space, piece, &space, &piece_num, &space_mod))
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
wave_aws_draw_line_border(TAWSDrawContext in_dc, slim_int in_edge, slim_int *in_points, TColor in_color, slim_int in_style)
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

	wave_aws_calc_border_color(in_edge,in_style,in_color,&lt_color,&rb_color);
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
	if(!wave_aws_calc_border_param(in_points, in_edge, &width, &lt_mod, &rb_mod, &lt_v, &rb_v, &lt_s, &rb_s))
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
		wave_aws_calc_border_next_point(&lt_point, &lt_cnt, lt_s, lt_mod, lt_v, width);
		wave_aws_calc_border_next_point(&rb_point, &rb_cnt, rb_s, rb_mod, rb_v, width);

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
WaveAWS_DrawBorder(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_style)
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
			if(wave_aws_calc_border_coordinate(in_inner_r,in_outer_r, edge[i], points)){
				if(in_style[edge[i]] == SLIM_STYLE_ENUM_DOTTED || in_style[edge[i]] == SLIM_STYLE_ENUM_DASHED){
					wave_aws_draw_ext_border(in_dc, edge[i], points, in_color[edge[i]], in_style[edge[i]]);
				}else{
					wave_aws_draw_line_border(in_dc, edge[i], points, in_color[edge[i]], in_style[edge[i]]);
				}
			}
		}
	}

}

void
WaveAWS_GetSymbolMarkerMetrics(TAWSPane in_pane, TAWSFont in_font, slim_int in_symbol,
	slim_int *out_width, slim_int *out_ascent, slim_int *out_descent)
{
	TFontDatabaseFont *db_font;
	TAWSInterface *awsif;
	TBrowserPane *pane;
	TPageDepot *depot;
	TFontStyle font_style;
	TPageFont *page_font;
	slim_char *family;
	TBrowser *browser;
	slim_int width, sz, charset;
	slim_pix pix;

	browser = TPaneCompo_Browser(in_pane);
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
		width = db_font->fFontMetricsInfo->fHeight / 2;
	}else{
		page_font = TPageDepot_LockItem(depot, pix);
		width = page_font->fFontMetricsInfo.fHeight / 2;
		TPageDepot_UnlockItem(depot, pix);
	}

	*out_width = width; *out_ascent = width; *out_descent = 0;
}

void
WaveAWS_DrawSymbolMarker(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color)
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
WaveAWS_ScrollPane(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_rect, slim_int in_dx, slim_int in_dy)
{
	TWnd pane, window;
	TRect cr, fr, r[4];
	slim_int n;

	pane = (TWnd)in_pane;
	TPaneCompo_AWSScroll(pane, in_dx, in_dy, (TGraphics *)in_dc);
	window = TPaneCompo_WindowCompo(pane);
	if (TWindowCompo_FocusedPane(window) != pane) {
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
WaveAWS_GetClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *out_r)
{
	TGraphics *g = (TGraphics *)in_dc;

	TGraphics_ClipRect(g, out_r);
}

void
WaveAWS_SetClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r)
{
	TGraphics *g = (TGraphics *)in_dc;

	TGraphics_SetClipRect(g, in_r);
}

static void
WaveAWS_SetCursor(TAWSWindow in_window, TAWSPane in_pane, TAWSCursorInfo *in_info)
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
WaveAWS_WMLDoButtonAdd(TAWSPane in_pane, slim_char *in_label, slim_int in_len, slim_int in_charset, slim_int in_type, slim_bool in_optional, slim_pix in_target)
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
WaveAWS_WMLDoButtonRemoveAll(TAWSPane in_pane)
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
WaveAWS_FrameRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_thick, TColor in_color)
{
	TRect inner;
	TColor col[5];

	inner = *in_r;
	if (in_thick == 0)
		in_thick = 1;
	TRect_Inset(&inner, in_thick, in_thick);
	col[0] = col[1] = col[2] = col[3] = in_color;
	WaveAWS_DrawBorder (in_pane, in_dc, in_r, &inner, col, slim_nil);
}

static void
WaveAWS_NotifyElement(TAWSPane in_pane, slim_pix in_pix)
{
}
#endif

void
WaveAWS_NotifyFocus(TAWSWindow in_window, TAWSPane in_pane, TAWSControl in_control, TAWSWindow in_blur_window, TAWSPane in_blur_pane, TAWSControl in_bulr_control)
{
	TWave *wave;
	TWnd control, pane, focus, window, current_focus;

	if (TWindowCompo_FocusedPane(in_window) == slim_nil)
		return;

	control = (TWnd)in_control;
	pane = (TWnd)in_pane;
	wave = TWnd_Wave(pane);
	window = TPaneCompo_WindowCompo(pane);
	TPaneCompo_SetFocusedControl(pane, control);
	if (control) {
		if (TWnd_IsEnabled(control)) {
			focus = TWave_FocusWnd(wave);
			if (TAWSXXXCompo_WaveInputType(control) != WAVE_AWS_PAGEINPUT_FILE){
				focus = control;
			}else{
				if (focus != control){
					focus = (TWnd)TWnd_UserData(control);
					if (!TWnd_IsEnabled(focus)){
						focus = control;
					}
				}
			}
		} else {
			focus = pane;
		}
	} else {
		focus = pane;
	}

	if (TWnd_IsShowing(focus)){
		current_focus = TWave_FocusWnd(TWnd_Wave(pane));
		if (focus == pane && current_focus && pane == TWnd_Parent(current_focus) && TWnd_IsInstanceOf(current_focus, TWave_EmbedCompo_ClassHandle(wave))) {
			/* Do nothing. Inhibit moving focus from EmbedCompo to the parent PaneCompo. */
		} else {
			TWnd_SetFocus(focus);
		}
		TWindowCompo_SetPaneFocus(window, pane);
		wave_aws_update_focus_polygon(pane);
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
		TWave_Wnd_UpdateGuidance(TWnd_Wave(in_window));
#endif
	}else{
		/*
		NotifyFocus is called, before AWSControl is displayed.
		you must not call TWnd_Show()!
		*/
	}
}

/* AWSInterface Printer API */
void
WaveAWS_PrinterSetPaneTitle(TAWSPane in_pane, TString in_title, slim_int in_charset)
{
}

void
WaveAWS_PrinterEnterControlEdit(TAWSPane in_pane, TAWSControl in_control)
{
}

void
WaveAWS_PrinterNotifyFocus(TAWSWindow in_window, TAWSPane in_pane, TAWSControl in_control, TAWSWindow in_blur_window, TAWSPane in_blur_pane, TAWSControl in_bulr_control)
{
}

/* AWS EmbedInterface API */
TAWSEmbedWindow
WaveAWS_EmbedNewWindow(TAWSPane in_pane, slim_int in_width, slim_int in_height, TBrowserPane *in_bpane, slim_pix in_embed_pix, TAWSEmbedInfo *inout_info)
{
	TRect r;
	TWnd ret;
	TWave *wave = TWnd_Wave((TWnd)in_pane);

	if (!inout_info->fNetscapeCompat) {
		TRect_SetXYWH(&r, 0, 0, in_width, in_height);
		ret = TWave_EmbedCompo_New(wave, (TWnd)in_pane, &r);
		if (ret != slim_nil) {
			TEmbedCompo_BindData(ret, in_embed_pix);
			TEmbedCompo_SetFullScreen(ret, inout_info->fFullScreen);
		}
		inout_info->fCompatWindow = (slim_opaque)ret;
		return ret;
	} else {
		/* if you don't implement compat(DLL) mode, return slim_nil */
		return slim_nil;
	}

}

void
WaveAWS_EmbedResizeWindow(TAWSPane in_pane, TAWSEmbedWindow in_embed, slim_int in_width, slim_int in_height)
{
	TWaveAWSContext *awsctx;
	TWnd embed;
	TWnd pane, root_pane;
	TBrowserWindow *bw;
	TBrowserPane *bp;
	TRect root_r;
	slim_int embed_w;
	slim_int embed_h;

	pane = (TWnd)in_pane;
	embed = (TWnd)in_embed;
	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(TWnd_Wave(pane))));
	SLIM_ASSERT(TWnd_IsInstanceOf(embed, TWave_EmbedCompo_ClassHandle(TWnd_Wave(embed))));

	bw = TWindowCompo_BrowserWindow(TPaneCompo_WindowCompo(pane));
	bp = TBrowserWindow_RootPane(bw);
	root_pane = TBrowserPane_AWSPane(bp);
	TWnd_ContentRect(root_pane, &root_r);

	/* Adjust size in case that in_width and in_height are VirtualCanvas based size. */
	embed_w = SLIM_MIN(in_width, root_r.fWidth);
	embed_h = SLIM_MIN(in_height, root_r.fHeight);
	TWnd_Resize(embed, embed_w, embed_h);

	awsctx = TPaneCompo_WaveAWSContext(pane);
	if (awsctx && TWaveAWSContext_IsEnabledEmbedFullScreenFocus(awsctx)) {
		if (TEmbedCompo_IsFullScreen(embed) && TWnd_IsShowing(embed)){
			if (root_r.fWidth == embed_w && root_r.fHeight == embed_h) {
				/* Set focus to embed because embed is full screen. */
				TWnd_SetFocus(embed);
			} else if (TWave_FocusWnd(TWnd_Wave(embed)) == embed) {
				TWnd_SetFocus(pane);
			}
		}
	}
}

void
WaveAWS_EmbedShowWindow(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSEmbedWindow in_embed, slim_bool in_show)
{
	TWaveAWSContext *awsctx;
	TWnd embed;
	TWnd pane;
	TWnd root_pane;
	TBrowserPane *bp;
	TBrowserPane *rp;
	TBrowserWindow *bw;
	TRect embed_r;
	TRect root_r;

	pane = (TWnd)in_pane;
	embed = (TWnd)in_embed;
	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(TWnd_Wave(pane))));
	SLIM_ASSERT(TWnd_IsInstanceOf(embed, TWave_EmbedCompo_ClassHandle(TWnd_Wave(embed))));

	if (in_show) {
		TWnd_Show(embed);
		awsctx = TPaneCompo_WaveAWSContext(pane);
		if (awsctx && TWaveAWSContext_IsEnabledEmbedFullScreenFocus(awsctx)){
			if (TEmbedCompo_IsFullScreen(embed) && TWnd_IsShowing(embed)){
				bp = TPaneCompo_BrowserPane(pane);
				bw = TBrowserPane_BrowserWindow(bp);
				rp = TBrowserWindow_RootPane(bw);
				if (rp == bp) {
					/* embed is on root pane. */
					TWnd_SetFocus(embed);
				} else {
					/* embed isn't on root pane, but on child pane of frameset. */
					root_pane = TBrowserPane_AWSPane(rp);
					TWnd_ContentRect(root_pane, &root_r);
					TWnd_ContentRect(embed, &embed_r);
					if (root_r.fWidth == embed_r.fWidth && root_r.fHeight == embed_r.fHeight) {
						/* Set focus to embed because embed is full screen. */
						TWnd_SetFocus(embed);
					}
				}
			}
		}
	} else {
		TWnd_Hide(embed);
	}
}

void
WaveAWS_EmbedMoveWindow(TAWSPane in_pane, TAWSEmbedWindow in_embed, slim_int in_x, slim_int in_y)
{
	TWnd_Move((TWnd)in_embed, in_x, in_y);
}

void
WaveAWS_EmbedDeleteWindow(TAWSEmbedWindow in_embed)
{
	TWnd_Delete((TWnd)in_embed);
}

TAWSFont
WaveAWS_EmbedFindFont(TAWSPane in_pane, TFontDatabaseFont *in_arg, slim_int in_actualsize,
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
	return WAVE_AWS_WAVEFONT_TO_AWSFONT(font);
}

void
WaveAWS_EmbedForgetFont(TAWSFont in_font)
{
}

void
WaveAWS_EmbedDrawText(TAWSEmbedWindow in_embed, TAWSDrawContext in_dc, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color)
{
	TFont font;
	TGraphics *g = (TGraphics *)in_dc;

	font = WAVE_AWS_AWSFONT_TO_WAVEFONT(in_font);
	TGraphics_SetColor(g, in_color);
	TGraphics_SetCharset(g, in_charset);
	TGraphics_SetFont(g, font);
	TGraphics_DrawChars(g, in_s, 0, in_len, in_x, in_y);
}

void
WaveAWS_EmbedFillRect(TAWSEmbedWindow in_window, TAWSDrawContext in_dc, TRect *in_r, TColor in_color)
{
	TGraphics *g = (TGraphics *)in_dc;

	TGraphics_SetColor(g, in_color);
	TGraphics_FillRect(g, in_r);
}

void
WaveAWS_EmbedBitBlt(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_dest, slim_int in_src_x, slim_int in_src_y)
{
	TGraphics *g = (TGraphics *)in_dc;
	TRect r;

	if (in_dest->fWidth <= 0 || in_dest->fHeight <= 0)
		return;

	TRect_SetXYWH(&r, in_src_x, in_src_y, in_dest->fWidth, in_dest->fHeight);
	TGraphics_BitBlt(g, in_dest, in_pixmap, &r);
}

void
WaveAWS_EmbedInvalRect(TAWSEmbedWindow in_embed, TRect *in_r)
{
	TWnd wnd = (TWnd)in_embed;
	TWnd_InvalRect(wnd, in_r);
}

void
WaveAWS_EmbedUpdateWindow(TAWSEmbedWindow in_window)
{
	TWave *wave;

	wave = TWnd_Wave(in_window);
	wave_aws_update_focus_polygon(TWnd_Parent((TWnd)in_window));
	TWave_Event_FlushPaintEvent(wave);
}

slim_char *
WaveAWS_EmbedAllocTmpFilename(void)
{
	SLIM_ASSERT(slim_false);
	return slim_nil;
}


void
WaveAWS_EmbedFreeTmpFilename(slim_char *in_filename)
{
	SLIM_ASSERT(slim_false);
}

void
WaveAWS_EmbedRequestNativeFocus(TAWSPane in_pane, TAWSEmbedWindow in_embed)
{
	if (in_embed){
		TWnd_SetFocus(in_embed);
	}else{
		TWnd_SetFocus(in_pane);
	}
}

/*		*/
/*	API	*/
/*		*/
SLIM_API slim_bool
TWave_AWSInterface_Initialize(TWave *self, slim_int in_device_type,  TAWSInterface *out_awsif, TAWSEmbedInterface *out_embedif)
{
	/* tidy aws interface */
	TAWSInterface_Init(out_awsif);

	/* setup aws */
	out_awsif->fFontDatabase				= (TFontDatabase *)&cSlim_WaveAWSFontDB;
	out_awsif->fFindFontProc				= WaveAWS_FindFont;
	out_awsif->fForgetFontProc				= WaveAWS_ForgetFont;
	out_awsif->fGetFontMetricsInfoProc		= WaveAWS_GetFontMetricsInfo;
	out_awsif->fGetCharsWidthProc			= WaveAWS_GetCharsWidth;
	out_awsif->fGetFontCharWidthInfoProc	= WaveAWS_GetFontCharWidthInfo;
	out_awsif->fGetDrawContextProc			= WaveAWS_GetDrawContext;
	out_awsif->fReleaseDrawContextProc		= WaveAWS_ReleaseDrawContext;
	out_awsif->fDrawTextProc				= WaveAWS_DrawText;
	out_awsif->fSetBrowserPaneProc			= WaveAWS_SetBrowserPane;
	out_awsif->fGetPaneGeometryProc			= WaveAWS_GetPaneGeometry;
	out_awsif->fGetPaneVirtualGeometryProc	= WaveAWS_GetPaneVirtualGeometry;
	out_awsif->fGetPaneScrollBarSizeProc	= WaveAWS_GetPaneScrollBarSize;
	out_awsif->fGetPanePositionProc			= WaveAWS_GetPanePosition;
	out_awsif->fFillRectProc				= WaveAWS_FillRect;
	out_awsif->fBitBltProc					= WaveAWS_BitBlt;
	out_awsif->fTilePixelMapProc			= WaveAWS_TilePixelMap;
	out_awsif->fInvalRectProc				= WaveAWS_InvalRect;
	out_awsif->fUpdatePaneProc				= WaveAWS_UpdatePane;
	out_awsif->fNewWindowProc				= WaveAWS_NewWindow;
	out_awsif->fDeleteWindowProc			= WaveAWS_DeleteWindow;
	out_awsif->fShowPaneScrollProc			= WaveAWS_ShowPaneScroll;
	out_awsif->fSetPaneScrollPosProc		= WaveAWS_SetPaneScrollPos;
	out_awsif->fNewSplitPaneProc			= WaveAWS_NewSplitPane;
	out_awsif->fApplyFrameSetSchemaProc		= WaveAWS_ApplyFrameSetSchema;
	out_awsif->fCancelFrameSetSchemaProc	= WaveAWS_CancelFrameSetSchema;
	out_awsif->fDeleteSplitPaneProc			= WaveAWS_DeleteSplitPane;
	out_awsif->fSelectPaneProc				= WaveAWS_SelectPane;
	out_awsif->fNewInsidePaneProc			= WaveAWS_NewInsidePane;
	out_awsif->fShowInsidePaneProc			= WaveAWS_ShowInsidePane;
	out_awsif->fDeleteInsidePaneProc		= WaveAWS_DeleteInsidePane;
	out_awsif->fResizeInsidePaneProc		= WaveAWS_ResizeInsidePane;
	out_awsif->fMoveInsidePaneToProc		= WaveAWS_MoveInsidePaneTo;
	out_awsif->fNewControlProc				= WaveAWS_NewControl;
	out_awsif->fSetControlValueProc			= WaveAWS_SetControlValue;
	out_awsif->fGetControlValueProc			= WaveAWS_GetControlValue;
	out_awsif->fRemoveSelectItemProc		= WaveAWS_RemoveSelectItem;
	out_awsif->fAddSelectItemProc			= WaveAWS_AddSelectItem;
	out_awsif->fAddOptGroupProc				= WaveAWS_AddOptGroup;
	out_awsif->fRemoveOptGroupProc			= WaveAWS_RemoveOptGroup;
	out_awsif->fShowControlProc				= WaveAWS_ShowControl;
	out_awsif->fMoveControlToProc			= WaveAWS_MoveControlTo;
	out_awsif->fChangeChildPaneTypeProc		= WaveAWS_ChangeChildPaneType;
	out_awsif->fDeleteControlProc			= WaveAWS_DeleteControl;
	out_awsif->fDrawBorderProc				= WaveAWS_DrawBorder;
	out_awsif->fGetClipRectProc				= WaveAWS_GetClipRect;
	out_awsif->fSetClipRectProc				= WaveAWS_SetClipRect;
	out_awsif->fSetCursorProc				= WaveAWS_SetCursor;
	out_awsif->fDrawFocusOutlineProc		= WaveAWS_DrawFocusOutline;
	out_awsif->fGetSymbolMarkerMetricsProc	= WaveAWS_GetSymbolMarkerMetrics;
	out_awsif->fDrawSymbolMarkerProc		= WaveAWS_DrawSymbolMarker;
	out_awsif->fScrollPaneProc				= WaveAWS_ScrollPane;
	out_awsif->fWMLDoButtonAddProc			= WaveAWS_WMLDoButtonAdd;
	out_awsif->fWMLDoButtonRemoveAllProc	= WaveAWS_WMLDoButtonRemoveAll;

#ifdef SLIM_CONFIG_DEBUG
	out_awsif->fFrameRectProc				= WaveAWS_FrameRect;
	out_awsif->fNotifyElementProc			= WaveAWS_NotifyElement;
#endif

	switch (in_device_type) {
	case SLIM_AWS_DEVICE_DISPLAY:
		out_awsif->fSetPaneTitleProc		= WaveAWS_SetPaneTitle;
		out_awsif->fEnterControlEditProc	= WaveAWS_EnterControlEdit;
		out_awsif->fNotifyFocusProc			= WaveAWS_NotifyFocus;
		break;
	case SLIM_AWS_DEVICE_PRINTER:
		out_awsif->fSetPaneTitleProc		= WaveAWS_PrinterSetPaneTitle;
		out_awsif->fEnterControlEditProc	= WaveAWS_PrinterEnterControlEdit;
		out_awsif->fNotifyFocusProc			= WaveAWS_PrinterNotifyFocus;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	if (out_embedif) {
		TAWSEmbedInterface_Init(out_embedif);
		out_embedif->fAWSIF				= out_awsif;
		out_embedif->fFontDatabase		= out_awsif->fFontDatabase;
		out_embedif->fNewWindowProc		= WaveAWS_EmbedNewWindow;
		out_embedif->fMoveWindowProc	= WaveAWS_EmbedMoveWindow;
		out_embedif->fShowWindowProc	= WaveAWS_EmbedShowWindow;
		out_embedif->fResizeWindowProc	= WaveAWS_EmbedResizeWindow;
		out_embedif->fDeleteWindowProc	= WaveAWS_EmbedDeleteWindow;
		out_embedif->fFindFontProc		= WaveAWS_EmbedFindFont;
		out_embedif->fForgetFontProc	= WaveAWS_EmbedForgetFont;
		out_embedif->fDrawTextProc		= WaveAWS_EmbedDrawText;
		out_embedif->fFillRectProc		= WaveAWS_EmbedFillRect;
		out_embedif->fBitBltProc		= WaveAWS_EmbedBitBlt;
		out_embedif->fInvalRectProc		= WaveAWS_EmbedInvalRect;
		out_embedif->fUpdateWindowProc	= WaveAWS_EmbedUpdateWindow;
		out_embedif->fAllocTmpFilename	= WaveAWS_EmbedAllocTmpFilename;
		out_embedif->fFreeTmpFilename	= WaveAWS_EmbedFreeTmpFilename;
		out_embedif->fRequestNativeFocusProc = WaveAWS_EmbedRequestNativeFocus;
	}
	return slim_true;
}

SLIM_API void
TWave_AWSInterface_Finalize(TWave *self, slim_int in_device_type,  TAWSInterface *in_awsif, TAWSEmbedInterface *in_embedif)
{
	slim_memset(in_awsif, 0, sizeof(TAWSInterface));
	slim_memset(in_embedif, 0, sizeof(TAWSEmbedInterface));
}
