/*
	eblglue.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file eblglue.h
*	\brief EBLGlue.h
*/

#ifndef EBL_GLUE_H
#define EBL_GLUE_H

/* Core related header files*/
#include <slim/slim.h>
#include <slim/libcore.h>
#include <slim/libwave.h>
#include <slim/libnf.h>
#include <slim/package/wave/wavepws.h>

#ifdef __cplusplus
extern "C" 
{
#endif

/**************
 * Defines
 **************/

#define EBL_E_TEXTBOX_FLAG_LIMIT_CHARS	0x0001	/* Limit length count by the number of characters. */
#define EBL_E_TEXTBOX_FLAG_DENY_EMPTY	0x0002

#ifdef SLIM_CONFIG_SSL_DEBUG
#define SLIM_CONFIG_USE_SSLROMCERTIMPORTINFOS
#endif

/* for TWindowCompo_HandleKeyProc */
enum
{
	EBL_E_KEYEVENT_PRESS = 0,
	EBL_E_KEYEVENT_RELEASE,
	EBL_E_KEYEVENT_REPEAT,
	EBL_E_KEYEVENTS
};

typedef struct TGlueApp_ TGlueApp;

struct TMouseCursor_ {
	TWWWPixelMap fPixelMap;
	slim_int fHotspotX;
	slim_int fHotspotY;
};
typedef struct TMouseCursor_ TMouseCursor;

struct TFormContent_ {
	slim_int fType;
	slim_char *fString;
	slim_int fCharset;
};
typedef struct TFormContent_ TFormContent;

struct TFormContentIterator_ {
	slim_pix fActiveFormPix;
	slim_pix fActiveInputPix;
	TAWSInterface *fAWSInterface;
	TPageInput *fCurrentPageInput;
	TDepotTree *fDepotTree;
	TDepotTreeVisit fDepotTreeVisit;
	TString fLockedString;
};
typedef struct TFormContentIterator_ TFormContentIterator;

typedef TWnd TBrowserCompo;
typedef TWnd TWindowCompo;

typedef slim_bool (*TWindowCompo_HandleKeyProc)(TWindowCompo self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, slim_int in_type);
typedef slim_bool (*TWindowCompo_FilterKeyProc)(TWindowCompo self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers);
typedef slim_bool (*TWindowCompo_HandleContextMenuProc)(TWindowCompo self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y);
typedef void (*TWindowCompo_NotifyUIGuidanceProc)(TWindowCompo self, slim_int in_value);

typedef struct TWindowCompoData_ TWindowCompoData;
struct TWindowCompoData_{
	TWindowCompo_HandleKeyProc fHandleKeyProc;
	TWindowCompo_FilterKeyProc fFilterKeyProc;
	TWindowCompo_HandleContextMenuProc fHandleContextMenuProc;
	TWindowCompo_NotifyUIGuidanceProc fNotifyUIGuidanceProc;
	TUIEventHandler *fUIEventHandler;
};

/* System font style */
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
#if 0
SLIM_PRIVATE SLIM_ROM	TFontStyle cSystemFontStyle = {
	WIRELESS_CONFIG_SYSTEM_FONT_SIZE,	/* font size*/
	0, /* FontSizeAdjust*/
	SLIM_FONT_STRETCH_NORMAL, /*FontStretch*/
	SLIM_FONT_STYLE_NORMAL, /*FontStyle */
	SLIM_FONT_VARIANT_NORMAL, /*FontVariant*/
	SLIM_FONT_WEIGHT_NORMAL /*FontWeight*/
};

static const TPaneCompoStyle cSlim_PaneCompoStyle =
{
	0,
	SLIM_COLOR_WHITE,
	SLIM_COLOR_WHITE
};
#endif
#else
SLIM_PRIVATE SLIM_ROM	TFontStyle cSystemFontStyle = {
	WIRELESS_CONFIG_SYSTEM_FONT_SIZE,	/* font size*/
    0, /* FontSizeAdjust*/
	SLIM_FONT_STRETCH_NORMAL, /*FontStretch*/
	SLIM_FONT_STYLE_NORMAL, /*FontStyle */
	SLIM_FONT_VARIANT_NORMAL, /*FontVariant*/
	SLIM_FONT_WEIGHT_NORMAL /*FontWeight*/
};

static const TPaneCompoStyle cSlim_PaneCompoStyle =
{
	0,
	SLIM_COLOR_WHITE,
	SLIM_COLOR_WHITE
#ifdef STB_PATCHES_164
        ,
	20, /*fXMinFrameSize*/
	20  /*fYMinFrameSize*/
#endif
};
#endif

slim_bool EBL_initSlimWave(void *in_heap, sEBLEnvironmentPrefs in_envPrefs);
slim_int EBL_initInstance(hEBL self, slim_int in_pixelmap_type, slim_int in_pixelmap_typeA);

TBrowserLib* EBL_createBrowserLib(hEBL self);
void EBL_deleteBrowserLib(hEBL self);
slim_bool EBL_PLTextResultProc(hEBL self, slim_int in_result, slim_char *in_s, slim_int in_len,
									slim_opaque in_arg);

TWindowCompo EBLPanel_NewWindowCompo(hEBLPanel self, slim_int *out_pos);
void EBL_finalizeInstance(hEBL self);

#define EBL_WINDOWCOMPO_VIRTUAL_CANVAS_OFF 0

void TWindowCompo_SetUserData(TWindowCompo self, slim_opaque in_data);
void TWindowCompo_SetHandleKeyProc(TWindowCompo self, TWindowCompo_HandleKeyProc in_proc);
void TWindowCompo_SetFilterKeyProc(TWindowCompo self, TWindowCompo_FilterKeyProc in_proc);
void TWindowCompo_SetHandleContextMenuProc(TWindowCompo self, TWindowCompo_HandleContextMenuProc in_proc);
void TWindowCompo_SetNotifyUIGuidanceProc(TWindowCompo self, TWindowCompo_NotifyUIGuidanceProc in_proc);
slim_int TWindowCompo_GetUIGuidance(TWindowCompo self);
slim_opaque TWindowCompo_UserData(TWindowCompo self);
void TWindowCompo_SetVirtualCanvasSize(TWindowCompo self, slim_int in_width, slim_int in_height);
void TWindowCompo_VirtualCanvasSize(TWindowCompo self, slim_int *out_width, slim_int *out_height);
TWindowCompo TAWSWindow_GetWindowCompo(TAWSWindow in_aws_window);

#define TBrowserCompo_Delete(self) TWnd_Delete(self)
slim_int TBrowserCompo_Activate (TBrowserCompo self);

TWindowCompo TBrowserCompo_NewWindowX(TBrowserCompo self, slim_int *out_pos, TWindowCompo in_inherit, slim_bool in_is_viewer);
#define TBrowserCompo_NewWindow(self, pos) TBrowserCompo_NewWindowX((self), (pos), slim_nil, slim_false)
#define TBrowserCompo_NewWindowWithInherit(self, pos, in_inherit) TBrowserCompo_NewWindowX((self), (pos), (in_inherit), slim_false)
#define TBrowserCompo_NewViewerWindow(self, pos) TBrowserCompo_NewWindowX((self), (pos), slim_nil, slim_true);
#define TBrowserCompo_NewViewerWindowWithInherit(self, pos, in_inherit) TBrowserCompo_NewWindowX((self), (pos), (in_inherit), slim_true)

#define TBrowserCompo_GlueApp(bc) ((TGlueApp *)TBrowserCompo_AppData(bc))
#define TBrowserCompo_SetGlueApp(bc, app) TBrowserCompo_SetAppData((bc), (slim_opaque)(app), slim_nil)

slim_int TBrowserCompo_DeleteWindow(TBrowserCompo self, TWindowCompo in_window);
#define TBrowserCompo_WindowNum(self) TBrowserCompo_Length((self))
TWindowCompo TBrowserCompo_NthWindow(TBrowserCompo self, slim_int in_nth);
TWindowCompo TBrowserCompo_ActiveWindow(TBrowserCompo self, slim_int *out_nth);
slim_int TBrowserCompo_Reshape(TBrowserCompo self, TRect *in_r);
slim_bool TBrowserCompo_DeleteNth(TWnd self, slim_int in_nth);
TBrowserCompo TWindowCompo_BrowserCompo(TWindowCompo self);

slim_bool wave_initialize(TWave *self, slim_opaque *in_classctx, slim_int in_sys_charset, slim_char *in_fontfamily, TFontStyle *in_fontstyle, slim_int in_pixelmap_type, slim_int in_pixelmap_type_a);
void wave_finalize(TWave *self);

/* for AWS */
TAWSWindow wvapp_browser_window_new(TBrowserWindow **inout_bw);
void wvapp_browser_window_delete(TAWSWindow self);
void WindowCompo_GetPaneRect(TAWSPane in_pane, TRect *out_r);

/* utility */
slim_bool wvapp_wraptext(TGraphics *in_g, TFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_max_width, slim_bool in_wordwrap, TString *out_wrapped_str, slim_int *out_width, slim_int *out_lines);
slim_bool wvapp_split_by_width(TGraphics *in_g, TFont in_font, slim_int in_charset, slim_split_ss *inout_ss, slim_int in_max_width, slim_bool in_wordwrap, slim_int *out_width);
slim_char *wvapp_getfilename_from_path(slim_char *in_path, slim_int in_len);


#ifdef __cplusplus
}
#endif
#endif
