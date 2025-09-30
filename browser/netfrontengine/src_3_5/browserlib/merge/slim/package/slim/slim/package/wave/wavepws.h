/*
	wavepws.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef	WAVE_PWS_H
#define	WAVE_PWS_H

#include <slim/libcore.h>
#include <slim/libwave.h>
#include <slim/libnf.h>
#include <slim/wave/wvrsc.h>
#include <slim/wave/wvpeer.h>
#include <slim/wave/skin.h>
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
#include <slim/nf/browser/bruievnt.h>
#endif
#include <slim/package/wave/wmlspprt.h>

#ifndef SLIM_CONFIG_USE_PLATE
#error If you dont't use PLATE, you mustn't include this file.
#endif

SLIM_BEGIN_C_LINKAGE

#ifndef SLIM_CONFIG_WAVE_PWS_FONTDB_SIZE_NORMAL
#define SLIM_CONFIG_WAVE_PWS_FONTDB_SIZE_NORMAL 16
#endif

enum {
	WAVE_CLASSCONTEXT_ROOTPANE = WAVE_CLASSCONTEXTS_SKIN,
	WAVE_CLASSCONTEXT_WINDOW,
	WAVE_CLASSCONTEXT_TOOLTIP,
	WAVE_CLASSCONTEXT_BROWSER,
	WAVE_CLASSCONTEXT_FOCUSLAYER,
	WAVE_CLASSCONTEXTS_PWS
};

enum {
	WAVE_COMPO_TYPE_ROOTPANE = WAVE_COMPO_TYPES,
	WAVE_COMPO_TYPE_WINDOW,
	WAVE_COMPO_TYPE_TOOLTIP,
	WAVE_COMPO_TYPE_BROWSER,
	WAVE_COMPO_TYPE_FOCUSLAYER,
	WAVE_COMPO_TYPES_PWS
};

#define	WAVE_PWS_WAVEFONT_TO_AWSFONT(font)	((TAWSFont)((TFont)(font) + 1))
#define WAVE_PWS_AWSFONT_TO_WAVEFONT(font)	((font) ? ((TFont)(font) - 1) : 0)

/* pws api */
SLIM_API slim_bool TWave_PWSInterface_Initialize(TWave *self, slim_int in_device_type,  TPWSInterface *out_pwsif, TPWSEmbedInterface *out_embedif);
SLIM_API void TWave_PWSInterface_Finalize(TWave *self, slim_int in_device_type,  TPWSInterface *in_pwsif, TPWSEmbedInterface *in_embedif);

/* TWavePWSContext */
typedef struct TWavePWSContext_ TWavePWSContext;
struct TWavePWSContext_ {
	slim_int fTextBoxMaxLength;	/* <input type=text> or <textarea>'s max length. */
	slim_int fFlag;

	slim_char *fFileButtonLabel;
	slim_int fFileButtonCharset;

	slim_int fMaxControlsPerWindow;	/* -1: no limit / >= 0 max control */
	slim_int fButtonLabelMaxLength;	/* -1: no limit / >= 0 max length (byte) */

	TColor (*fDrawFocusOutlinePenProc)(slim_opaque, slim_int, slim_int, slim_int);
	slim_opaque fDrawFocusOutlinePenContext;
	TColor fFocusOutlineColor;

	/* for Polygonal focus */
	TColor fPolygonalFocusColor;
	slim_int fPolygonalFocusWidth;
	TColor *fPolygonalFocusColors;	/* if FocusLayerColors is slim_nil -> use fFocusLayerColor. */

	/* Framed Focus */
	TColor fFramedFocusColor;
	slim_int fFramedFocusWidth;

	slim_opaque fUserData;
};

/* TWavePWSContext->fFlag */
#define WAVE_PWS_CONTEXT_FLAG_FILECTRL_TEXTBOX_FOCUS	0x0001
#define WAVE_PWS_CONTEXT_FLAG_POLYGONAL_FOCUS			0x0002
#define WAVE_PWS_CONTEXT_FLAG_FRAMED_FOCUS				0x0004
#define WAVE_PWS_CONTEXT_FLAG_EMBED_FULLSCREEN_FOCUS	0x0008

#ifndef WAVE_PWSCONTEXT_POLYGONAL_FOCUS_COLOR
#define WAVE_PWSCONTEXT_POLYGONAL_FOCUS_COLOR	SLIM_COLOR_BLUE
#endif

#ifndef WAVE_PWSCONTEXT_FRAMED_FOCUS_COLOR
#define WAVE_PWSCONTEXT_FRAMED_FOCUS_COLOR	SLIM_COLOR_BLUE
#endif
#ifndef WAVE_PWSCONTEXT_FRAMED_FOCUS_WIDTH
#define	WAVE_PWSCONTEXT_FRAMED_FOCUS_WIDTH	2
#endif

slim_bool TWavePWSContext_Initialize(TWavePWSContext *self);
void TWavePWSContext_Finalize(TWavePWSContext *self);
#define TWavePWSContext_SetTextBoxMaxLength(self, in_max_length)	((self)->fTextBoxMaxLength = in_max_length)
#define TWavePWSContext_TextBoxMaxLength(self)	((self)->fTextBoxMaxLength)
void TWavePWSContext_EnableFileControlTextBoxFocus(TWavePWSContext *self, slim_bool in_enable);
#define TWavePWSContext_IsEnabledFileConttrolTextBoxFocus(self)	((self)->fFlag & WAVE_PWS_CONTEXT_FLAG_FILECTRL_TEXTBOX_FOCUS)
#define TWavePWSContext_SetFileControlButtonLabel(self, label, charset)	((self)->fFileButtonLabel = (label), (self)->fFileButtonCharset = (charset))
#define TWavePWSContext_SetMaxControlsPerWindow(self, n)	((self)->fMaxControlsPerWindow = (n))
#define TWavePWSContext_SetButtonLabelMaxLength(self, len)	((self)->fButtonLabelMaxLength = (len))
#define TWavePWSContext_SetDrawFocusOutlinePenProc(self, proc, context)	((self)->fDrawFocusOutlinePenProc = (proc), (self)->fDrawFocusOutlinePenContext = (context))
#define TWavePWSContext_SetDrawFocusOutlineColor(self, color)	((self)->fFocusOutlineColor = (color))
#define TWavePWSContext_DrawFocusOutlineColor(self)	((self)->fFocusOutlineColor)
void TWavePWSContext_EnablePolygonalFocus(TWavePWSContext *self, slim_bool in_enable);
#define TWavePWSContext_IsEnabledPolygonalFocus(self)	((self)->fFlag & WAVE_PWS_CONTEXT_FLAG_POLYGONAL_FOCUS)
void TWavePWSContext_SetPolygonalFocusColor(TWavePWSContext *self, slim_int in_width, TColor in_color);
#define TWavePWSContext_PolygonalFocusColor(self)	((self)->fPolygonalFocusColor)
void TWavePWSContext_SetPolygonalFocusColors(TWavePWSContext *self, slim_int in_width, TColor *in_colors);
void TWavePWSContext_EnableFramedFocus(TWavePWSContext *self, slim_bool in_enable);
#define TWavePWSContext_IsEnabledFramedFocus(self)	((self)->fFlag & WAVE_PWS_CONTEXT_FLAG_FRAMED_FOCUS)
void TWavePWSContext_SetFramedFocusColor(TWavePWSContext *self, slim_int in_width, TColor in_color);
void TWavePWSContext_EnableEmbedFullScreenFocus(TWavePWSContext *self, slim_bool in_enable);
#define TWavePWSContext_IsEnabledEmbedFullScreenFocus(self)	((self)->fFlag & WAVE_PWS_CONTEXT_FLAG_EMBED_FULLSCREEN_FOCUS)
#define TWavePWSContext_SetUserData(self, data)	((self)->fUserData = (data))
#define TWavePWSContext_UserData(self)	((self)->fUserData)

/* window compo */
struct TWMLButtonData_ {
	slim_char *fLabel;
	slim_int fCharset;
	slim_int fType;
	slim_bool fIsOption;
};
typedef struct TWMLButtonData_ TWMLButtonData;

typedef slim_bool (*WindowCompo_FileControlBrowseProc)(TWnd in_windowcompo, TAWSControl in_filectrl, slim_char *in_name, slim_int in_name_len, slim_char *in_file, slim_int in_file_len, slim_char *in_accept, slim_int in_accept_len, slim_opaque in_arg);
typedef void (*WindowCompo_FileControlAbortProc)(TWnd in_windowcompo, TAWSControl in_filectrl, slim_opaque in_arg);
typedef void (*WindowCompo_FileControlQueryDisplayNameProc)(TWnd in_windowcompo, TAWSControl in_filectrl, slim_char *in_fullpath, slim_int in_fullpath_len, slim_char **out_name, slim_int *out_name_len, slim_opaque in_arg);
typedef slim_bool (*WindowCompo_KeyProc)(TBrowser *in_browser, TBrowserWindow *in_window, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, slim_opaque in_arg);

TWndClass *TWave_WindowCompo_RegisterClassX(TWave *in_wave, slim_bool in_multi);
#define TWave_WindowCompo_RegisterClass(in_wave) TWave_WindowCompo_RegisterClassX(in_wave, slim_true);
void TWave_WindowCompo_UnregisterClass(TWave *in_wave);
TWndClassHandle TWave_WindowCompo_ClassHandle(TWave *in_wave);
TWnd TWave_WindowCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds);
TWnd TWave_WindowCompo_NewWithInherit(TWave *in_wave, TWnd in_parent, TRect *in_bounds, TBrowser *in_browser, TWnd in_inherit/* window compo */);
TBrowserWindow *TWindowCompo_BrowserWindow(TWnd self);
void TWindowCompo_SetBrowserWindow(TWnd self, TBrowserWindow *in_bw);
TBrowser * TWindowCompo_Browser(TWnd self);
void TWindowCompo_SetBrowser(TWnd self, TBrowser *in_browser);
void TWindowCompo_Mag(TWnd self, slim_int *out_numer, slim_int *out_denom);
void TWindowCompo_SetMag(TWnd self, slim_int in_numer, slim_int in_denom);
void TWindowCompo_FocusedPaneRect(TWnd self, TRect *out_rect);
void TWindowCompo_SetFocusedPaneRect(TWnd self, TRect *in_rect);
void TWindowCompo_SetDesktopViewMode(TWnd self, slim_bool in_desktop_mode, slim_int in_handler_type);
slim_bool TWindowCompo_IsDesktopViewMode(TWnd self);
void TWindowCompo_SetVirtualDesktopMode(TWnd self, slim_int in_width, slim_int in_height);
void TWindowCompo_VirtualDesktopMode(TWnd self, slim_int *out_width, slim_int *out_height);
void TWindowCompo_SetFileControlBrowseProc(TWnd self, WindowCompo_FileControlBrowseProc in_proc, slim_opaque in_arg);
void TWindowCompo_SetFileControlAbortProc(TWnd self, WindowCompo_FileControlAbortProc in_proc, slim_opaque in_arg);
void TWindowCompo_SetFileControlQueryDisplayNameProc(TWnd self, WindowCompo_FileControlQueryDisplayNameProc in_proc, slim_opaque in_arg);
slim_bool TWindowCompo_SetFileControlFileName(TWnd self, TAWSControl in_filectrl, slim_char *in_name, slim_int in_name_len, slim_char *in_file, slim_int in_len, slim_char *in_mimetype, slim_int in_mimetype_len);
slim_bool TWindowCompo_FileControlBrowse(TWnd self, slim_opaque in_filectrl);	/* for pws file ctrl */
void TWindowCompo_Delete(TWnd self);
void TWindowCompo_RefreshCountReset(TWnd self);
void TWindowCompo_RefreshCountInc(TWnd self);
slim_int TWindowCompo_RefreshCount(TWnd self);
void TWindowCompo_IncrDecrControlCount(TWnd self, slim_int in_n);
slim_int TWindowCompo_ControlCount(TWnd self);
TWnd TWindowCompo_RootPane(TWnd self);
void TWindowCompo_SetRootPane(TWnd self, TWnd in_rootpane);
slim_bool WindowCompo_FileSelectControl_EnterProc(TAWSControl in_filectrl, slim_opaque in_arg);
slim_bool WindowCompo_FileSelectControl_LeaveProc(TAWSControl in_filectrl, slim_opaque in_arg);
TString WindowCompo_FileSelectControl_QueryDisplayNameProc(TAWSControl in_filectrl, TString in_fullpath, slim_opaque in_arg);

#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
void TWindowCompo_SetUIEventHandler(TWnd self, TUIEventHandler *in_handler);
TUIEventHandler* TWindowCompo_UIEventHandler(TWnd self);
slim_bool WindowCompo_DefaultUIEventHandler(TUIEventHandler *in_handler, TUIEvent *in_event);
#endif

void TWindowCompo_SetFocusHandler(TWnd self, TFocusHandler *in_handler);
TFocusHandler *TWindowCompo_FocusHandler(TWnd self);
TFocusHandler *TWindowCompo_DefaultFocusHandler(TWnd self);

TWavePWSContext *TWindowCompo_WavePWSContext(TWnd self);
void TWindowCompo_SetWavePWSContext(TWnd self, TWavePWSContext *in_context);

#ifdef SLIM_CONFIG_USE_WML
slim_int TWindowCompo_WMLButtonData(TWnd self, slim_int in_nth, TWMLButtonData *out_data);
void TWindowCompo_TidyWMLButtonData(TWnd self, TWMLButtonData *in_data);
slim_int TWindowCompo_NotifyWMLButtonAction(TWnd self, slim_int in_nth);
#else
#define TWindowCompo_WMLButtonData(self, in_nth, out_data) (SLIM_E_GENERIC)
#define TWindowCompo_TidyWMLButtonData(self, in_data) ((void)0)
#define TWindowCompo_NotifyWMLButtonAction(self, in_nth) (SLIM_E_GENERIC)
#endif /* SLIM_CONFIG_USE_WML */
void TWindowCompo_SetKeyHandler(TWnd self, WindowCompo_KeyProc in_press_proc, WindowCompo_KeyProc in_release_proc, slim_opaque in_arg);
slim_opaque TWindowCompo_AppData(TWnd self);
void TWindowCompo_SetAppData(TWnd self, slim_opaque in_data, void (*in_delete_proc)(slim_opaque in_data));

/* VirtualDesktop Size ZERO */
#define WAVE_WINDOWCOMPO_VIRTUALDESKTOP_OFF 0

/* pane compo */
struct TPaneCompoStyle_ {
	slim_int	fBorder;
	TColor		fBorderColor;
	TColor		fFocusBorderColor;
	slim_int	fXMinFrameSize;
	slim_int	fYMinFrameSize;
};
typedef struct TPaneCompoStyle_	TPaneCompoStyle;

struct TPaneCompoMode_ {
	slim_bool fDisableScrollBar;
	slim_bool fNoHideHScrollBar;
	slim_bool fNoHideVScrollBar;
};
typedef struct TPaneCompoMode_ TPaneCompoMode;

TWndClass *TWave_PaneCompo_RegisterClass(TWave *in_wave);
void TWave_PaneCompo_UnregisterClass(TWave *in_wave);
TWndClassHandle TWave_PaneCompo_ClassHandle(TWave *in_wave);
TWnd TWave_PaneCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds);
void PaneCompo_SetEmergencyPaintHandler(TWave *in_wave, void(*in_proc)(TWnd self, TGraphics *in_g, slim_bool in_nocontent));
void PaneCompo_SetKeyHandler(TWave *in_wave, slim_bool(*in_keypress)(TBrowser *self, TBrowserPane *in_pane, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers),
							 slim_bool(*in_keyrelease)(TBrowser *self, TBrowserPane *in_pane, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers));
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
void PaneCompo_SetUpdateGuidanceProc(TWave *in_wave, slim_bool(*in_updateguidance)(TBrowser *self, TBrowserPane *in_pane, slim_int *inout_mask, slim_int *inout_flag));
#endif
void TWave_PaneCompo_SetNotifyGotFocusProc(TWave *in_wave, void (*in_proc)(TWnd self, slim_opaque in_arg), slim_opaque in_arg);
void TWave_PaneCompo_SetClassStyle(TWave *in_wave, TPaneCompoStyle *in_style);

TBrowserPane *TPaneCompo_BrowserPane(TWnd self);
void TPaneCompo_SetBrowserPane(TWnd self, TBrowserPane *in_pane);
TBrowser * TPaneCompo_Browser(TWnd self);
TWnd TPaneCompo_WindowCompo(TWnd self);
void TPaneCompo_SetWindowCompo(TWnd self, TWnd in_windowcompo);
void TPaneCompo_SetTitle(TWnd self, TString in_title, slim_int in_charset);
TString TPaneCompo_Title(TWnd self, slim_int *out_charset);
slim_bool TPaneCompo_ImageSelectMode(TWnd self);
slim_bool TPaneCompo_SetImageSelectMode(TWnd self, slim_bool in_image_select);
TPaneCompoStyle *TPaneCompo_Style(TWnd self);
TPaneCompoStyle *TPaneCompo_SetStyle(TWnd self, TPaneCompoStyle *in_style);
TPaneCompoStyle *TWave_PaneCompo_ClassStyle(TWave *in_wave);
TPaneCompoStyle *TWave_PaneCompo_ClassDefaultStyle(TWave *in_wave);
TPaneCompoMode *TWave_PaneCompo_ClassMode(TWave *in_wave);
TPaneCompoMode *TPaneCompo_Mode(TWnd self);
TPaneCompoMode *TPaneCompo_SetMode(TWnd self, TPaneCompoMode *in_mode);
slim_bool TPaneCompo_CancelToolTip(TWnd self);
void TPaneCompo_SetVirtualGeometry(TWnd self, slim_int in_width, slim_int in_height);
void TPaneCompo_VirtualGeometry(TWnd self, slim_int *out_width, slim_int *out_height);
#define TPaneCompo_WavePWSContext(self)	TWindowCompo_WavePWSContext(TPaneCompo_WindowCompo((self)))
void TPaneCompo_SetCustomBorderWithColor(TWnd self, slim_int in_width, TColor in_color);
void TPaneCompo_SetCustomBorderWithPenProc(TWnd self, slim_int in_width, TColor (*in_pen_proc)(slim_opaque, slim_int, slim_int, slim_int), slim_opaque in_ctx);

/* browser compo */
TWndClass* TWave_BrowserCompo_RegisterClass(TWave *in_wave);
void TWave_BrowserCompo_UnregisterClass(TWave *in_wave);
TWnd TWave_BrowserCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds, TBrowser *in_browser);
TWndClassHandle TWave_BrowserCompo_ClassHandle(TWave *in_wave);
void TBrowserCompo_Delete(TWnd self);
TBrowser* TBrowserCompo_Browser(TWnd self);
slim_int TBrowserCompo_Length(TWnd self);
TWnd TBrowserCompo_NewWindowNthX(TWnd self, slim_int in_nth, TWnd in_inherit, slim_bool in_is_viewer, slim_bool in_activate);
#define TBrowserCompo_NewWindowNth(self, in_nth, in_inherit) TBrowserCompo_NewWindowNthX((self), (in_nth), (in_inherit), slim_false, slim_true)
#define TBrowserCompo_NewWindowNthNoActivate(self, in_nth, in_inherit)	TBrowserCompo_NewWindowNthX((self), (in_nth), (in_inherit), slim_false, slim_false)
#define TBrowserCompo_NewViewerWindowNth(self, in_nth, in_inherit) TBrowserCompo_NewWindowNthX((self), (in_nth), (in_inherit), slim_true, slim_true)
#define TBrowserCompo_NewViewerWindowNthNoActivate(self, in_nth, in_inherit)	TBrowserCompo_NewWindowNthX((self), (in_nth), (in_inherit), slim_true, slim_false)
slim_bool TBrowserCompo_DeleteNth(TWnd self, slim_int in_nth);
slim_int TBrowserCompo_WindowPos(TWnd self, TWnd in_wnd);
slim_bool TBrowserCompo_WindowDelete(TWnd self, TWnd in_wnd);
TWnd  TBrowserCompo_Nth(TWnd self, slim_int in_n);
slim_bool TBrowserCompo_ActivateNth(TWnd self, slim_int in_nth);
slim_int TBrowserCompo_Active(TWnd self, TWnd *out_active);
slim_opaque TBrowserCompo_AppData(TWnd self);
void TBrowserCompo_SetAppData(TWnd self, slim_opaque in_data, void (*in_delete_proc)(slim_opaque in_data));


/* tooltip compo */

struct TToolTipCompoStyle_ {
	slim_int fBorder;
	slim_int fMargin[SLIM_EDGES];
	slim_int fSpacing;
	TColor	fBorderColor;
	TColor	fBGColor;
	TColor	fTextColor;
};
typedef struct TToolTipCompoStyle_ TToolTipCompoStyle;

struct TToolTipCompoMode_ {
	slim_int fTimeOut;
	slim_int fStartTime;
};
typedef struct TToolTipCompoMode_ TToolTipCompoMode;

TWndClass *TWave_ToolTipCompo_RegisterClass(TWave *in_wave);
void TWave_ToolTipCompo_UnregisterClass(TWave *in_wave);
TWnd TWave_ToolTipCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds);
TWnd TPaneCompo_ToolTip(TWnd self);
void TToolTipCompo_Delete(TWnd self);
void TToolTipCompo_SetLabel(TWnd self,  slim_char *in_text, slim_int in_len);
void TToolTipCompo_Cancel(TWnd self);
void TToolTipCompo_PopUp(TWnd self, TRect *in_r);
void TToolTipCompo_Show(TWnd self, TRect *in_target);
void TToolTipCompo_Hide(TWnd self);
void TToolTipCompo_CalcSize(TWnd self, slim_int *out_width, slim_int *out_height);
TToolTipCompoMode * TToolTipCompo_Mode(TWnd self);
TToolTipCompoStyle * TToolTipCompo_Style(TWnd self);
TWndClassHandle TWave_ToolTipCompo_ClassHandle(TWave *in_wave);

#ifdef SLIM_CONFIG_USE_WML
void TPaneCompo_SetWMLSupport(TWnd self, TWMLSupport in_support);
TWMLSupport TPaneCompo_WMLSupport(TWnd self);
#else
#define TPaneCompo_SetWMLSupport(self, in_support) ((void)0)
#define TPaneCompo_WMLSupport(self) (slim_nil)
#endif /* SLIM_CONFIG_USE_WML */

/* utility */
slim_bool wave_pws_make_char_width_info(TGraphics *in_g, TFont in_font, slim_int in_charset, TFontCharWidthInfo *out_info);

/* WAVE PWSInterface API */
TAWSFont WavePWS_FindFont(TAWSPane in_pane, TFontDatabaseFont *in_arg, slim_int in_actualsize, slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset);
void WavePWS_ForgetFont(TAWSFont in_font);
void WavePWS_GetFontMetricsInfo(TAWSPane in_pane, TAWSFont in_font, TFontMetricsInfo *out_aws_met);
slim_int WavePWS_GetCharsWidth(TAWSPane in_pane, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset);
slim_bool WavePWS_GetFontCharWidthInfo(TAWSPane in_pane, TAWSFont in_font, slim_int in_charset, TFontCharWidthInfo *out_info);
TAWSDrawContext WavePWS_GetDrawContext(TAWSPane in_pane, TRect *in_r);
void WavePWS_ReleaseDrawContext(TAWSPane in_pane, TAWSDrawContext in_dc);
void WavePWS_DrawText(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color, slim_int in_mode);
void WavePWS_SetBrowserPane(TAWSPane in_aws_pane, TBrowserPane *in_browser_pane);
void WavePWS_GetPaneGeometry(TAWSPane in_pane, slim_int *out_width, slim_int *out_height);
void WavePWS_GetPaneVirtualGeometry(TAWSPane in_pane, slim_int *out_width, slim_int *out_height);
void WavePWS_GetPaneScrollBarSize(TAWSPane in_pane, slim_int *out_vscrollbar_width, slim_int *out_hscrollbar_height);
slim_bool WavePWS_GetPanePosition(TAWSPane in_pane, TAWSPane in_base_pane, slim_int in_flag, slim_int *out_x, slim_int *out_y);
void WavePWS_FillRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, TColor in_color);
void WavePWS_BitBlt(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_dest, slim_int in_src_x, slim_int in_src_y);
#ifdef USE_EXT_RESIZE
void WavePWS_StretchBitBlt(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap,TRect *in_src, TRect *in_dest, slim_int in_src_x, slim_int in_src_y);
#endif  /*USE_EXT_RESIZE*/

void WavePWS_TilePixelMap(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y);
void WavePWS_InvalRect(TAWSPane in_pane, TRect *in_r);
void WavePWS_UpdatePane(TAWSPane in_aws_pane);
void WavePWS_DrawFocusOutline(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_size);
TAWSWindow WavePWS_NewWindow(slim_char *in_features, TBrowserWindow **inout_browser);
void WavePWS_DeleteWindow(TAWSWindow in_window);
void WavePWS_SetPaneTitle(TAWSPane in_pane, TString in_title, slim_int in_charset);
void WavePWS_ShowPaneScroll(TAWSPane in_pane, slim_int in_which, slim_bool in_show);
void WavePWS_DrawBorder(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_style);
void WavePWS_GetSymbolMarkerMetrics(TAWSPane in_pane, TAWSFont in_font, slim_int in_symbol, slim_int *out_width, slim_int *out_ascent, slim_int *out_descent);
void WavePWS_DrawSymbolMarker(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color);
void WavePWS_ScrollPane(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_rect, slim_int in_dx, slim_int in_dy);
void WavePWS_GetClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *out_r);
void WavePWS_SetClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r);
void WavePWS_NotifyFocus(TAWSWindow in_window, TAWSPane in_pane, TAWSControl in_control, TAWSWindow in_blur_window, TAWSPane in_blur_pane, TAWSControl in_bulr_control);

/* PWSInterface API for Printer */
void WavePWS_PrinterSetPaneTitle(TAWSPane in_pane, TString in_title, slim_int in_charset);
void WavePWS_PrinterNotifyFocus(TAWSWindow in_window, TAWSPane in_pane, TAWSControl in_control, TAWSWindow in_blur_window, TAWSPane in_blur_pane, TAWSControl in_bulr_control);

/* PWSEmbedInterface API */
TAWSFont WavePWS_EmbedFindFont(TAWSPane in_pane, TFontDatabaseFont *in_arg, slim_int in_actualsize, slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset);
void WavePWS_EmbedForgetFont(TAWSFont in_font);
void WavePWS_EmbedBitBlt(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_dest, slim_int in_src_x, slim_int in_src_y);
void WavePWS_EmbedFreeTmpFilename(slim_char *in_filename);
slim_bool TWave_PWSInterface_callback(TPWSGlobalContext *in_global, slim_opaque in_arg);


/* private API */
/* Ugh!: move to private header... */
#ifdef SLIM_BUILDING_LIBRARIES
/* window compo */
void TWindowCompo_SetNeedRenovate(TWnd self, slim_bool in_need);
slim_bool TWindowCompo_NeedRenovate(TWnd self);
TWnd TWindowCompo_NextWindow(TWnd self);
TWnd TWindowCompo_PrevWindow(TWnd self);
void TWindowCompo_SetNextWindow(TWnd self, TWnd in_wnd);
void TWindowCompo_SetPrevWindow(TWnd self, TWnd in_wnd);
TWnd TWave_WindowCompo_SubClass(TWave *in_wave, TWnd in_parent, TWnd self);
void TWindowCompo_SetFocusRegion(TWnd self, TRegion in_region);
void TWindowCompo_SetFocusFrameRect(TWnd self);

/* pane compo */
void TPaneCompo_PWSInvalRect(TWnd self, TRect *in_r);
slim_bool TPaneCompo_PWSScroll(TWnd self, slim_int in_dx, slim_int in_dy, TGraphics *in_g);

/* focuslayer compo */
TWndClass* TWave_FocusLayerCompo_RegisterClass(TWave *in_wave);
void TWave_FocusLayerCompo_UnregisterClass(TWave *in_wave);
TWndClassHandle TWave_FocusLayerCompo_ClassHandle(TWave *in_wave);
TWnd TWave_FocusLayerCompo_New(TWave *in_wave, TWnd in_pane, TRect *in_bounds);
void TFocusLayerCompo_SetFocusRegion(TWnd self, TRegion in_region);
void TFocusLayerCompo_SetClipRect(TWnd self, TRect *in_rect);
void TFocusLayerCompo_ChangeParent(TWnd self, TWnd in_pane);
void TFocusLayerCompo_SetColors(TWnd self, slim_int in_width, TColor *in_colors);
#define TFocusLayerCompo_ParentPane(focus_layer)	TWnd_Parent((focus_layer))
#endif	/*  SLIM_BUILDING_LIBRARIES */

SLIM_END_C_LINKAGE

#endif	/* WAVE_PWS_H */
