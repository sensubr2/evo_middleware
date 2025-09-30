/*
	waveaws.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef	WAVE_AWS_H
#define	WAVE_AWS_H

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

#ifdef SLIM_CONFIG_USE_PLATE
#error If you use PLATE, you mustn't include this file.
#endif

SLIM_BEGIN_C_LINKAGE

/* Ugh!: for backward compatibility... */
#ifndef SLIM_CONFIG_USE_WAVE_AWS_FIXED_CHARWIDTHINFO
#ifdef APP_CONFIG_USE_FIXED_CHARWIDTHINFO
#pragma message("WAVE AWS Warning: 'APP_CONFIG_USE_FIXED_CHARWIDTHINFO' is obsolete. Use 'SLIM_CONFIG_USE_WAVE_AWS_FIXED_CHARWIDTHINFO' alternatively.")
#define SLIM_CONFIG_USE_WAVE_AWS_FIXED_CHARWIDTHINFO
#endif /* APP_CONFIG_USE_FIXED_CHARWIDTHINFO */
#endif /* !SLIM_CONFIG_USE_WAVE_AWS_FIXED_CHARWIDTHINFO */

#ifndef SLIM_CONFIG_WAVE_AWS_SUPPORT_ONPICK
#ifdef APP_CONFIG_AWS_SUPPORT_ONPICK
#pragma message("WAVE AWS Warning: 'APP_CONFIG_AWS_SUPPORT_ONPICK' is obsolete. Use 'SLIM_CONFIG_WAVE_AWS_SUPPORT_ONPICK' alternatively.")
#define SLIM_CONFIG_WAVE_AWS_SUPPORT_ONPICK
#endif /* APP_CONFIG_AWS_SUPPORT_ONPICK */
#endif /* !SLIM_CONFIG_WAVE_AWS_SUPPORT_ONPICK */

#ifndef SLIM_CONFIG_WAVE_AWS_SUPPORT_OPTGROUP
#ifdef APP_CONFIG_SUPPORT_AWS_OPTGROUP
#pragma message("WAVE AWS Warning: 'APP_CONFIG_SUPPORT_AWS_OPTGROUP' is obsolete. Use 'SLIM_CONFIG_WAVE_AWS_SUPPORT_OPTGROUP' alternatively.")
#define SLIM_CONFIG_WAVE_AWS_SUPPORT_OPTGROUP
#endif /* APP_CONFIG_SUPPORT_AWS_OPTGROUP */
#endif /* !SLIM_CONFIG_WAVE_AWS_SUPPORT_OPTGROUP */

#ifndef SLIM_CONFIG_WAVE_AWS_FONTDB_SIZE_NORMAL
#ifdef WIRELESS_CONFIG_FONTDB_SIZE_NORMAL
#pragma message( "WAVE AWS Warning: 'WIRELESS_CONFIG_FONTDB_SIZE_NORMAL' is obsolete. Use 'SLIM_CONFIG_WAVE_AWS_FONTDB_SIZE_NORMAL' alternatively.")
#define SLIM_CONFIG_WAVE_AWS_FONTDB_SIZE_NORMAL WIRELESS_CONFIG_FONTDB_SIZE_NORMAL
#else
#define SLIM_CONFIG_WAVE_AWS_FONTDB_SIZE_NORMAL 16
#endif /* WIRELESS_CONFIG_FONTDB_SIZE_NORMAL */
#endif /* !SLIM_CONFIG_WAVE_AWS_FONTDB_SIZE_NORMAL */

#ifndef SLIM_CONFIG_USE_WAVE_AWS_CSS_COLOR
#ifdef WAVE_CONFIG_AWS_USE_CSS_COLOR
#pragma message( "WAVE AWS Warning: 'WAVE_CONFIG_AWS_USE_CSS_COLOR' is obsolete. Use 'SLIM_CONFIG_USE_WAVE_AWS_CSS_COLOR' alternatively.")
#define SLIM_CONFIG_USE_WAVE_AWS_CSS_COLOR
#endif /* WAVE_CONFIG_AWS_USE_CSS_COLOR */
#endif /* !SLIM_CONFIG_USE_WAVE_AWS_CSS_COLOR */

enum{
	WAVE_CLASSCONTEXT_PANE = WAVE_CLASSCONTEXTS_SKIN,
	WAVE_CLASSCONTEXT_PANEBORDER,
	WAVE_CLASSCONTEXT_SPLITTER,
	WAVE_CLASSCONTEXT_WINDOW,
	WAVE_CLASSCONTEXT_EMBED,
	WAVE_CLASSCONTEXT_TOOLTIP,
	WAVE_CLASSCONTEXT_BROWSER,
	WAVE_CLASSCONTEXT_FOCUSLAYER,
	WAVE_CLASSCONTEXTS_AWS
};

enum {
	WAVE_COMPO_TYPE_PANE = WAVE_COMPO_TYPES,
	WAVE_COMPO_TYPE_PANEBORDER,
	WAVE_COMPO_TYPE_SPLITTER,
	WAVE_COMPO_TYPE_WINDOW,
	WAVE_COMPO_TYPE_EMBED,
	WAVE_COMPO_TYPE_TOOLTIP,
	WAVE_COMPO_TYPE_BROWSER,
	WAVE_COMPO_TYPE_FOCUSLAYER,
	WAVE_COMPO_TYPES_AWS
};

#define	WAVE_AWS_WAVEFONT_TO_AWSFONT(font)	((TAWSFont)((TFont)(font) + 1))
#define WAVE_AWS_AWSFONT_TO_WAVEFONT(font)	((font) ? ((TFont)(font) - 1) : 0)

/* for TAWSXXXCompo_IDFlag()  */
#define	WAVE_AWS_CONTROL_IDFLAG_APPLY_CSS		0x000100
#define WAVE_AWS_CONTROL_IDFLAG_PAGEINPUT_MASK	0x0000FF

enum{
	WAVE_AWS_PAGEINPUT_TEXT = 0,
	WAVE_AWS_PAGEINPUT_PASSWORD,
	WAVE_AWS_PAGEINPUT_CHECKBOX,
	WAVE_AWS_PAGEINPUT_RADIO,
	WAVE_AWS_PAGEINPUT_SUBMIT,
	WAVE_AWS_PAGEINPUT_RESET,
	WAVE_AWS_PAGEINPUT_FILE,
	WAVE_AWS_PAGEINPUT_FILE_BUTTON,
	WAVE_AWS_PAGEINPUT_BUTTON,
	WAVE_AWS_PAGEINPUT_TEXTAREA,
	WAVE_AWS_PAGEINPUT_SELECT_CHOICE,
	WAVE_AWS_PAGEINPUT_SELECT_CHOICE_MULTIPLE,
	WAVE_AWS_PAGEINPUT_SELECT_LIST,
	WAVE_AWS_PAGEINPUT_SELECT_LIST_MULTIPLE,
	WAVE_AWS_PAGEINPUT_TYPES
};

struct TWaveAWSCSSStyle_ {
	TGUIStyle fBase;		/* must be first field. */
	union {
		TButtonCompoStyle fButtonStyle;
		TTextBoxCompoStyle fTextBoxStyle;
		TListCompoStyle fListStyle;
		TChoiceCompoStyle fChoiceStyle;
	}u;
};

typedef struct TWaveAWSCSSStyle_ TWaveAWSCSSStyle;

#ifdef SLIM_BUILDING_LIBRARIES
slim_bool TAWSXXXCompo_ApplyCSSColor(TWnd self, TColor in_color, TColor in_backgroundcolor);
void TAWSXXXCompo_RemoveCSSColor(TWnd self);
#define TAWSXXXCompo_WaveInputType(self)	(TWnd_ID((self)) & WAVE_AWS_CONTROL_IDFLAG_PAGEINPUT_MASK)
#define TAWSXXXCompo_IDFlag(self)	(TWnd_ID((self)) & ~WAVE_AWS_CONTROL_IDFLAG_PAGEINPUT_MASK)
#define TAWSXXXCompo_OrIDFlag(self, flag)	TWnd_SetID((self), TWnd_ID((self)) | (flag))
#define TAWSXXXCompo_AndIDFlag(self, flag)	TWnd_SetID((self), TWnd_ID((self)) & (flag))
TWaveAWSCSSStyle *TAWSXXXCompo_WaveAWSCSSStyle(TWnd self);
slim_pix TAWSXXXCompo_PageInputPix(TWnd self);

slim_bool TAWSFileCompo_SetFileInfo(TAWSControl in_control, slim_char *in_fullpath, slim_int in_fullpath_len,
							slim_char *in_mimetype, slim_int in_mimetype_len);
void TAWSFileCompo_LockInfo(TAWSControl in_control, slim_char **out_accept, slim_int *out_accept_len,
					   slim_char **out_fullpath, slim_int *out_fullpath_len,
					   slim_char **out_mimetype, slim_int *out_mimetype_len);
void TAWSFileCompo_UnlockInfo(TAWSControl in_control);
#endif

/* aws api */
SLIM_API slim_bool TWave_AWSInterface_Initialize(TWave *self, slim_int in_device_type,  TAWSInterface *out_awsif, TAWSEmbedInterface *out_embedif);
SLIM_API void TWave_AWSInterface_Finalize(TWave *self, slim_int in_device_type,  TAWSInterface *in_awsif, TAWSEmbedInterface *in_embedif);


/* FormatRestriction for AWS TextBoxCompo */
struct iTTextBoxAWSRestriction_ {
	TWnd fTextBox;
	TString fInputRestrictionArgs;	/* TAWSControlInfo->fInputRestrictionArgs's value */
	slim_int fInputRestriction;		/* TAWSControlInfo->fInputRestriction's value */
	slim_int fMaxLength;
	slim_int fFlag;
	slim_pix fFormPix;
};
typedef struct iTTextBoxAWSRestriction_ iTTextBoxAWSRestriction;
typedef iTTextBoxAWSRestriction **TTextBoxAWSRestriction;

/* TTextBoxAWSRestriction->fFlag */
#define WAVE_TEXTBOXAWSRESTRICTION_FLAG_DENY_EMPTY	0x0001

/* for TTextBoxCompo_SetFormatRestriction()'s in_restriction_type */
#define WAVE_TEXTBOXCOMPO_FORMAT_AWS WAVE_TEXTBOXCOMPO_FORMAT_EXTENDED + 0x1000

TTextBoxAWSRestriction TextBoxAWSRestriction_New(TWnd in_textbox, TString in_input_format, slim_int in_input_restriction, slim_bool in_empty_ok, slim_int in_max_length);
void TTextBoxAWSRestriction_Delete(TTextBoxAWSRestriction self);
TString	TTextBoxAWSRestriction_InputRestrictionArgsX(TTextBoxAWSRestriction self);
slim_int TTextBoxAWSRestriction_InputRestrictionX(TTextBoxAWSRestriction self);
slim_int TTextBoxAWSRestriction_FlagX(TTextBoxAWSRestriction self);
slim_int TTextBoxAWSRestriction_MaxLengthX(TTextBoxAWSRestriction self);
slim_bool TTextBoxAWSRestriction_SetMaxLength(TTextBoxAWSRestriction self, slim_int in_max_length);
slim_pix TTextBoxAWSRestriction_FormPixX(TTextBoxAWSRestriction self);
void TTextBoxAWSRestriction_SetFormPix(TTextBoxAWSRestriction self, slim_pix in_form_pix);

#ifdef SLIM_BUILDING_LIBRARIES
#define TTextBoxAWSRestriction_InputRestrictionArgs(self)	((TString)slim_handle_peek_ptr((self), SLIM_OFFSETOF(iTTextBoxAWSRestriction, fInputRestrictionArgs)))
#define TTextBoxAWSRestriction_InputRestriction(self)	(slim_handle_peek_int((self), SLIM_OFFSETOF(iTTextBoxAWSRestriction, fInputRestriction)))
#define TTextBoxAWSRestriction_Flag(self)	(slim_handle_peek_int((self), SLIM_OFFSETOF(iTTextBoxAWSRestriction, fFlag)))
#define TTextBoxAWSRestriction_MaxLength(self)	(slim_handle_peek_int((self), SLIM_OFFSETOF(iTTextBoxAWSRestriction, fMaxLength)))
#define TTextBoxAWSRestriction_FormPix(self)	((slim_pix)slim_handle_peek_ptr((self), SLIM_OFFSETOF(iTTextBoxAWSRestriction, fFormpix)))
#else
#define TTextBoxAWSRestriction_InputRestrictionArgs(self)	TTextBoxAWSRestriction_InputRestrictionArgsX((self))
#define TTextBoxAWSRestriction_InputRestriction(self)	TTextBoxAWSRestriction_InputRestrictionX((self))
#define TTextBoxAWSRestriction_Flag(self)	TTextBoxAWSRestriction_FlagX((self))
#define TTextBoxAWSRestriction_MaxLength(self)	TTextBoxAWSRestriction_MaxLengthX((self))
#define TTextBoxAWSRestriction_FormPix(self)	TTextBoxAWSRestriction_FormPixX(self)
#endif

#define TTextBoxAWSRestriction_IsDenyEmpty(self)	(TTextBoxAWSRestriction_Flag((self)) & WAVE_TEXTBOXAWSRESTRICTION_FLAG_DENY_EMPTY)
#define TTextBoxAWSRestriction_Lock(self)	slim_handle_lock((slim_handle)(self))
#define TTextBoxAWSRestriction_Unlock(self)	slim_handle_unlock((slim_handle)(self))

/* TWaveAWSContext */
typedef struct TWaveAWSContext_ TWaveAWSContext;

typedef slim_bool (*WaveAWSContext_PrepareNewControlProc)(TWaveAWSContext *self, TAWSControlInfo *inout_info);
typedef void (*WaveAWSContext_CleanupNewControlProc)(TWaveAWSContext *self, TAWSControlInfo *in_info, TAWSControl *inout_control, slim_int *inout_width, slim_int *inout_height);

typedef slim_bool (*WaveAWSContext_EmbedKeyFilterProc)(TWaveAWSContext *self, TWnd in_embed, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers);

struct TWaveAWSContext_ {
	slim_int fTextBoxMaxLength;	/* <input type=text> or <textarea>'s max length. */
	slim_int fFlag;

	slim_char *fFileButtonLabel;
	slim_int fFileButtonCharset;
	
	WaveAWSContext_PrepareNewControlProc fPrepareNewControlProc;
	WaveAWSContext_CleanupNewControlProc fCleanupNewControlProc;

	slim_int fMaxControlsPerWindow;	/* -1: no limit / >= 0 max control */
	slim_int fButtonLabelMaxLength;	/* -1: no limit / >= 0 max length (byte) */

	WaveAWSContext_EmbedKeyFilterProc fEmbedKeyFilterProc;

	TColor (*fDrawFocusOutlinePenProc)(slim_opaque, slim_int, slim_int, slim_int);
	slim_opaque fDrawFocusOutlinePenContext;
	TColor fFocusOutlineColor;

	slim_int fSkinID[WAVE_AWS_PAGEINPUT_TYPES];
	slim_int fCSSBaseID[WAVE_AWS_PAGEINPUT_TYPES];
	WndBehaviorProc fDropDownListWBP;	/* Default WBP of drop down list of ChoiceCompo */

	/* for Polygonal focus */
	TColor fPolygonalFocusColor;
	slim_int fPolygonalFocusWidth;
	TColor *fPolygonalFocusColors;	/* if FocusLayerColors is slim_nil -> use fFocusLayerColor. */

	/* Framed Focus */
	TColor fFramedFocusColor;
	slim_int fFramedFocusWidth;

	slim_opaque fUserData;
};

/* TWaveAWSContext->fFlag */
#define WAVE_AWS_CONTEXT_FLAG_FILECTRL_TEXTBOX_FOCUS	0x0001
#define WAVE_AWS_CONTEXT_FLAG_POLYGONAL_FOCUS			0x0002
#define WAVE_AWS_CONTEXT_FLAG_FRAMED_FOCUS				0x0004
#define WAVE_AWS_CONTEXT_FLAG_EMBED_FULLSCREEN_FOCUS	0x0008

#ifndef WAVE_AWSCONTEXT_POLYGONAL_FOCUS_COLOR
#define WAVE_AWSCONTEXT_POLYGONAL_FOCUS_COLOR	SLIM_COLOR_BLUE
#endif

#ifndef WAVE_AWSCONTEXT_FRAMED_FOCUS_COLOR
#define WAVE_AWSCONTEXT_FRAMED_FOCUS_COLOR	SLIM_COLOR_BLUE
#endif
#ifndef WAVE_AWSCONTEXT_FRAMED_FOCUS_WIDTH
#define	WAVE_AWSCONTEXT_FRAMED_FOCUS_WIDTH	2
#endif

slim_bool TWaveAWSContext_Initialize(TWaveAWSContext *self);
void TWaveAWSContext_Finalize(TWaveAWSContext *self);
#define TWaveAWSContext_SetTextBoxMaxLength(self, in_max_length)	((self)->fTextBoxMaxLength = in_max_length)
#define TWaveAWSContext_TextBoxMaxLength(self)	((self)->fTextBoxMaxLength)
void TWaveAWSContext_EnableFileControlTextBoxFocus(TWaveAWSContext *self, slim_bool in_enable);
#define TWaveAWSContext_IsEnabledFileConttrolTextBoxFocus(self)	((self)->fFlag & WAVE_AWS_CONTEXT_FLAG_FILECTRL_TEXTBOX_FOCUS)
#define TWaveAWSContext_SetFileControlButtonLabel(self, label, charset)	((self)->fFileButtonLabel = (label), (self)->fFileButtonCharset = (charset))
#define TWaveAWSContext_SetPrepareNewControlProc(self, proc)	((self)->fPrepareNewControlProc = (proc))
#define TWaveAWSContext_SetCleanupNewControlProc(self, proc)	((self)->fCleanupNewControlProc = (proc))
#define TWaveAWSContext_SetMaxControlsPerWindow(self, n)	((self)->fMaxControlsPerWindow = (n))
#define TWaveAWSContext_SetButtonLabelMaxLength(self, len)	((self)->fButtonLabelMaxLength = (len))
#define TWaveAWSContext_SetEmbedKeyFilterProc(self, proc)	((self)->fEmbedKeyFilterProc = (proc))
#define TWaveAWSContext_SetDrawFocusOutlinePenProc(self, proc, context)	((self)->fDrawFocusOutlinePenProc = (proc), (self)->fDrawFocusOutlinePenContext = (context))
#define TWaveAWSContext_SetDrawFocusOutlineColor(self, color)	((self)->fFocusOutlineColor = (color))
#define TWaveAWSContext_DrawFocusOutlineColor(self)	((self)->fFocusOutlineColor)
#define TWaveAWSContext_SetAWSSkinID(self, wave_input_type, id)	((self)->fSkinID[(wave_input_type)] = (id))
#define TWaveAWSContext_SetAWSCSSBaseID(self, wave_input_type, id)	((self)->fCSSBaseID[(wave_input_type)] = (id))
#define TWaveAWSContext_AWSSkinID(self, wave_input_type)	((self)->fSkinID[(wave_input_type)])
#define TWaveAWSContext_AWSCSSBaseID(self, wave_input_type)	((self)->fCSSBaseID[(wave_input_type)])
void TWaveAWSContext_EnablePolygonalFocus(TWaveAWSContext *self, slim_bool in_enable);
#define TWaveAWSContext_IsEnabledPolygonalFocus(self)	((self)->fFlag & WAVE_AWS_CONTEXT_FLAG_POLYGONAL_FOCUS)
void TWaveAWSContext_SetPolygonalFocusColor(TWaveAWSContext *self, slim_int in_width, TColor in_color);
#define TWaveAWSContext_PolygonalFocusColor(self)	((self)->fPolygonalFocusColor)
void TWaveAWSContext_SetPolygonalFocusColors(TWaveAWSContext *self, slim_int in_width, TColor *in_colors);
void TWaveAWSContext_EnableFramedFocus(TWaveAWSContext *self, slim_bool in_enable);
#define TWaveAWSContext_IsEnabledFramedFocus(self)	((self)->fFlag & WAVE_AWS_CONTEXT_FLAG_FRAMED_FOCUS)
void TWaveAWSContext_SetFramedFocusColor(TWaveAWSContext *self, slim_int in_width, TColor in_color);
void TWaveAWSContext_EnableEmbedFullScreenFocus(TWaveAWSContext *self, slim_bool in_enable);
#define TWaveAWSContext_IsEnabledEmbedFullScreenFocus(self)	((self)->fFlag & WAVE_AWS_CONTEXT_FLAG_EMBED_FULLSCREEN_FOCUS)
#define TWaveAWSContext_SetUserData(self, data)	((self)->fUserData = (data))
#define TWaveAWSContext_UserData(self)	((self)->fUserData)

/* window compo */
struct TWMLButtonData_ {
	slim_char *fLabel;
	slim_int fCharset;
	slim_int fType;
	slim_bool fIsOption;
};
typedef struct TWMLButtonData_ TWMLButtonData;

typedef slim_bool (*WindowCompo_FileControlBrowseProc)(TWnd in_windowcompo, TAWSControl in_filectrl, slim_char *in_name, slim_int in_name_len, slim_char *in_file, slim_int in_file_len, slim_char *in_accept, slim_int in_accept_len, slim_opaque in_arg);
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
TWnd TWindowCompo_FocusedPane(TWnd self);
void TWindowCompo_SetPaneFocus(TWnd self, TWnd in_pane);
void TWindowCompo_SetDesktopViewMode(TWnd self, slim_bool in_desktop_mode, slim_int in_handler_type);
slim_bool TWindowCompo_IsDesktopViewMode(TWnd self);
void TWindowCompo_SetVirtualDesktopMode(TWnd self, slim_int in_width, slim_int in_height);
void TWindowCompo_VirtualDesktopMode(TWnd self, slim_int *out_width, slim_int *out_height);

void TWindowCompo_SetFileControlBrowseProc(TWnd self, WindowCompo_FileControlBrowseProc in_proc, slim_opaque in_arg);
slim_bool TWindowCompo_SetFileControlFileName(TWnd self, TAWSControl in_filectrl, slim_char *in_name, slim_int in_name_len, slim_char *in_file, slim_int in_len, slim_char *in_mimetype, slim_int in_mimetype_len);
slim_bool TWindowCompo_FileControlBrowse(TWnd self, slim_opaque in_filectrl);	/* for aws file ctrl */

void TWindowCompo_Delete(TWnd self);

void TWindowCompo_RefreshCountReset(TWnd self);
void TWindowCompo_RefreshCountInc(TWnd self);
slim_int TWindowCompo_RefreshCount(TWnd self);

slim_bool TWindowCompo_IsFrameSet(TWnd self);
void TWindowCompo_IncrDecrControlCount(TWnd self, slim_int in_n);
slim_int TWindowCompo_ControlCount(TWnd self);


#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
void TWindowCompo_SetUIEventHandler(TWnd self, TUIEventHandler *in_handler);
TUIEventHandler* TWindowCompo_UIEventHandler(TWnd self);
slim_bool WindowCompo_DefaultUIEventHandler(TUIEventHandler *in_handler, TUIEvent *in_event);
#endif

void TWindowCompo_SetFocusHandler(TWnd self, TFocusHandler *in_handler);
TFocusHandler *TWindowCompo_FocusHandler(TWnd self);
TFocusHandler *TWindowCompo_DefaultFocusHandler(TWnd self);

TWaveAWSContext *TWindowCompo_WaveAWSContext(TWnd self);
void TWindowCompo_SetWaveAWSContext(TWnd self, TWaveAWSContext *in_context);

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


/* private */
#ifdef SLIM_BUILDING_LIBRARIES
void TWindowCompo_NotifyDeletePane(TWnd self, TWnd in_pane);
void TWindowCompo_SetNeedRenovate(TWnd self, slim_bool in_need);
slim_bool TWindowCompo_NeedRenovate(TWnd self);

TWnd TWindowCompo_NextWindow(TWnd self);
TWnd TWindowCompo_PrevWindow(TWnd self);
void TWindowCompo_SetNextWindow(TWnd self, TWnd in_wnd);
void TWindowCompo_SetPrevWindow(TWnd self, TWnd in_wnd);

TWnd TWave_WindowCompo_SubClass(TWave *in_wave, TWnd in_parent, TWnd self);

void TWindowCompo_SetFocusRegion(TWnd self, TWnd in_pane, TRegion in_region);
void TWindowCompo_RaizeFocusLayer(TWnd self, TWnd in_pane);
void TWindowCompo_SetFocusFrameRect(TWnd self);
#endif

/* VirtualDesktop Size ZERO */
#define WAVE_WINDOWCOMPO_VIRTUALDESKTOP_OFF 0

/* splitter compo */
TWndClass *TWave_SplitterCompo_RegisterClass(TWave *in_wave);
void TWave_SplitterCompo_UnregisterClass(TWave *in_wave);
TWnd TWave_SplitterCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds);
TWndClassHandle TWave_SplitterCompo_ClassHandle(TWave *in_wave);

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
TPaneCompoStyle *TWave_PaneCompo_ClassStyle(TWave *in_wave);
void TWave_PaneCompo_SetClassStyle(TWave *in_wave, TPaneCompoStyle *in_style);

TBrowserPane *TPaneCompo_BrowserPane(TWnd self);
void TPaneCompo_SetBrowserPane(TWnd self, TBrowserPane *in_pane);
TBrowser * TPaneCompo_Browser(TWnd self);
TWnd TPaneCompo_WindowCompo(TWnd self);
void TPaneCompo_SetWindowCompo(TWnd self, TWnd in_windowcompo);
void TPaneCompo_SetTitle(TWnd self, TString in_title, slim_int in_charset);
TString TPaneCompo_Title(TWnd self, slim_int *out_charset);
void TPaneCompo_SetFocusedControl(TWnd self, TWnd in_control);
TWnd TPaneCompo_FocusedControl(TWnd self);
slim_bool TPaneCompo_FrameFocus(TWnd self);
void TPaneCompo_SetFrameFocus(TWnd self, slim_bool in_focus);
slim_bool TPaneCompo_ImageSelectMode(TWnd self);
slim_bool TPaneCompo_SetImageSelectMode(TWnd self, slim_bool in_image_select);
slim_bool TPaneCompo_SetFrameSetSchema(TWnd self, TFrameSetSchema *in_schema, TWnd *in_pane);
void TPaneCompo_CancelFrameSetSchema(TWnd self);
void TPaneCompo_Revalidate(TWnd self, slim_int in_w, slim_int in_h);
void TPaneCompo_SchemaSetUsePixelSize(TWnd self, slim_bool in_use_pixel);
void TPaneCompo_SchemaToAbstractSize(TWnd self, slim_bool in_vertical);
void TPaneCompo_FrameResize(TWnd self, slim_bool in_vertical, slim_int in_idx, slim_int in_dx, slim_int in_dy);
slim_bool TPaneCompo_SetBorder(TWnd self, TWnd in_parent, slim_bool in_vertical, slim_int in_index, TFrameSchema *in_frame, TRect *in_r);
TPaneCompoStyle *TPaneCompo_Style(TWnd self);
TPaneCompoStyle *TPaneCompo_SetStyle(TWnd self, TPaneCompoStyle *in_style);
TPaneCompoStyle *TWave_PaneCompo_ClassStyle(TWave *in_wave);
TPaneCompoStyle *TWave_PaneCompo_ClassDefaultStyle(TWave *in_wave);
TPaneCompoMode *TWave_PaneCompo_ClassMode(TWave *in_wave);
TPaneCompoMode *TPaneCompo_Mode(TWnd self);
TPaneCompoMode *TPaneCompo_SetMode(TWnd self, TPaneCompoMode *in_mode);
void TPaneCompo_SetIsFrameSet(TWnd self, slim_bool in_is_frameset);
slim_bool TPaneCompo_IsFrameSet(TWnd self);
slim_bool TPaneCompo_IsSelectedPane(TWnd self);
slim_bool TPaneCompo_CancelToolTip(TWnd self);
void TPaneCompo_SetVirtualGeometry(TWnd self, slim_int in_width, slim_int in_height);
void TPaneCompo_VirtualGeometry(TWnd self, slim_int *out_width, slim_int *out_height);
TWnd TPaneCompo_Parent(TWnd self);
#define TPaneCompo_WaveAWSContext(self)	TWindowCompo_WaveAWSContext(TPaneCompo_WindowCompo((self)))
void TPaneCompo_SetCustomBorderWithColor(TWnd self, slim_int in_width, TColor in_color);
void TPaneCompo_SetCustomBorderWithPenProc(TWnd self, slim_int in_width, TColor (*in_pen_proc)(slim_opaque, slim_int, slim_int, slim_int), slim_opaque in_ctx);

#ifdef SLIM_BUILDING_LIBRARIES
void TPaneCompo_SetInDeleting(TWnd self, slim_bool in_deleting);
slim_bool TPaneCompo_IsInDeleting(TWnd self);
void TPaneCompo_AWSInvalRect(TWnd self, TRect *in_r);
slim_bool TPaneCompo_AWSScroll(TWnd self, slim_int in_dx, slim_int in_dy, TGraphics *in_g);
void TPaneCompo_AWSSelectPane(TWnd self, TWnd in_root_splitter);
void TPaneCompo_AWSDeselectPane(TWnd self, TWnd in_root_splitter);
void TPaneCompo_AWSDeleteControl(TWnd self, TAWSControl in_control, slim_int in_type);
slim_int TFrameSetSchema_FindMaxWidthSchema(TFrameSetSchema *in_schema);
void TPaneCompo_AdjustXYPixelSize(TPaneCompoStyle *in_style, TFrameSetSchema *in_schema);
void TPaneCompo_UpdateFrameFocus(TWnd self, TGraphics *in_g);
#endif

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

/* Embed compo */
TWndClass *TWave_EmbedCompo_RegisterClass(TWave *in_wave);
void TWave_EmbedCompo_UnregisterClass(TWave *in_wave);
TWnd TWave_EmbedCompo_New(TWave *in_wave, TWnd in_pane, TRect *in_bounds);
TWndClassHandle TWave_EmbedCompo_ClassHandle(TWave *in_wave);
void TEmbedCompo_BindData(TWnd self, slim_pix in_embed_pix);
void TEmbedCompo_BoundData(TWnd self, slim_pix *out_pix);
void TEmbedCompo_SetFullScreen(TWnd self, slim_bool in_full_screen);
slim_bool TEmbedCompo_IsFullScreen(TWnd self);
TWnd TEmbedCompo_PaneCompo(TWnd self);

/* pane border */
TWndClass *TWave_PaneBorderCompo_RegisterClass(TWave *in_wave);
void TWave_PaneBorderCompo_UnregisterClass(TWave *in_wave);
TWnd TWave_PaneBorderCompo_New(TWave *in_wave, TWnd in_parent, TWnd in_owner_pane, TRect *in_bounds, slim_int in_index, slim_bool in_vertical, TColor in_color, slim_bool in_frameborder, slim_bool in_noresize);
TWndClassHandle TWave_PaneBorderCompo_ClassHandle(TWave *in_wave);

#ifdef	SLIM_BUILDING_LIBRARIES
/* focuslayer */
TWndClass* TWave_FocusLayerCompo_RegisterClass(TWave *in_wave);
void TWave_FocusLayerCompo_UnregisterClass(TWave *in_wave);
TWndClassHandle TWave_FocusLayerCompo_ClassHandle(TWave *in_wave);
TWnd TWave_FocusLayerCompo_New(TWave *in_wave, TWnd in_pane, TRect *in_bounds);
void TFocusLayerCompo_SetFocusRegion(TWnd self, TRegion in_region);
void TFocusLayerCompo_SetClipRect(TWnd self, TRect *in_rect);
void TFocusLayerCompo_ChangeParent(TWnd self, TWnd in_pane);
void TFocusLayerCompo_SetColors(TWnd self, slim_int in_width, TColor *in_colors);
#define TFocusLayerCompo_ParentPane(focus_layer)	TWnd_Parent((focus_layer))

/* utility */
slim_bool wave_aws_make_char_width_info(TGraphics *in_g, TFont in_font, slim_int in_charset, TFontCharWidthInfo *out_info);
slim_int wave_aws_chop_string_by_character_length(slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_chars_length);

/* WAVE AWSInterface API */
TAWSFont WaveAWS_FindFont(TAWSPane in_pane, TFontDatabaseFont *in_arg, slim_int in_actualsize,
	slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset);
void WaveAWS_ForgetFont(TAWSFont in_font);
void WaveAWS_GetFontMetricsInfo(TAWSPane in_pane, TAWSFont in_font, TFontMetricsInfo *out_aws_met);
slim_int WaveAWS_GetCharsWidth(TAWSPane in_pane, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset);
slim_bool WaveAWS_GetFontCharWidthInfo(TAWSPane in_pane, TAWSFont in_font, slim_int in_charset, TFontCharWidthInfo *out_info);
TAWSDrawContext WaveAWS_GetDrawContext(TAWSPane in_pane, TRect *in_r);
void WaveAWS_ReleaseDrawContext(TAWSPane in_pane, TAWSDrawContext in_dc);
void WaveAWS_DrawText(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color, slim_int in_mode);
void WaveAWS_SetBrowserPane(TAWSPane in_aws_pane, TBrowserPane *in_browser_pane);
void WaveAWS_GetPaneGeometry(TAWSPane in_pane, slim_int *out_width, slim_int *out_height);
void WaveAWS_GetPaneVirtualGeometry(TAWSPane in_pane, slim_int *out_width, slim_int *out_height);
void WaveAWS_GetPaneScrollBarSize(TAWSPane in_pane, slim_int *out_vscrollbar_width, slim_int *out_hscrollbar_height);
slim_bool WaveAWS_GetPanePosition(TAWSPane in_pane, TAWSPane in_base_pane, slim_int in_flag, slim_int *out_x, slim_int *out_y);
void WaveAWS_FillRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, TColor in_color);
void WaveAWS_BitBlt(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_dest, slim_int in_src_x, slim_int in_src_y);
void WaveAWS_TilePixelMap(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r,
	slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y);
void WaveAWS_InvalRect(TAWSPane in_pane, TRect *in_r);
void WaveAWS_UpdatePane(TAWSPane in_aws_pane);
void WaveAWS_DrawFocusOutline(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_size);
TAWSWindow WaveAWS_NewWindow(slim_char *in_features, TBrowserWindow **inout_browser);
void WaveAWS_DeleteWindow(TAWSWindow in_window);
void WaveAWS_SetPaneTitle(TAWSPane in_pane, TString in_title, slim_int in_charset);
void WaveAWS_ShowPaneScroll(TAWSPane in_pane, slim_int in_which, slim_bool in_show);
void WaveAWS_SetPaneScrollPos(TAWSPane in_pane, slim_int in_which, slim_int in_start, slim_int in_len, slim_int in_denom);
slim_bool WaveAWS_NewSplitPane(TAWSWindow in_window, TAWSSplitter in_splitter, TAWSPane in_base_pane, TAWSSplitter *out_splitter, TAWSPane *out_pane);
slim_bool WaveAWS_ApplyFrameSetSchema(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane,
					TFrameSetSchema *in_schema, TAWSSplitter *in_splitter, TAWSPane *in_pane);
void WaveAWS_CancelFrameSetSchema(TAWSWindow in_window, TAWSSplitter in_splitter, TAWSPane in_base_pane);
slim_bool WaveAWS_SelectPane(TAWSWindow in_window, TAWSSplitter in_root_splitter, TAWSPane in_root_pane,
		   TAWSPane in_parent_pane, TAWSSplitter in_splitter, TAWSPane in_pane, slim_bool in_select);
void WaveAWS_DeleteSplitPane(TAWSSplitter in_splitter, TAWSPane in_pane);
slim_bool WaveAWS_NewInsidePane(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TRect *in_r,
	TAWSSplitter *out_splitter, TAWSPane *out_pane);
void WaveAWS_DeleteInsidePane(TAWSSplitter in_splitter, TAWSPane in_pane);
void WaveAWS_ResizeInsidePane(TAWSSplitter in_splitter, TAWSPane in_pane, slim_int in_width, slim_int in_height);
void WaveAWS_ShowInsidePane(TAWSSplitter in_splitter, TAWSPane in_pane, TAWSDrawContext in_dc, slim_bool in_show);
void WaveAWS_MoveInsidePaneTo(TAWSSplitter in_splitter, TAWSPane in_pane, slim_int in_x, slim_int in_y);
slim_bool WaveAWS_ChangeChildPaneType(TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TAWSSplitter in_splitter, TAWSPane in_pane, slim_bool in_inside_pane);
TAWSControl WaveAWS_NewControl(TAWSControlInfo *in_info);
slim_bool WaveAWS_AddSelectItem(TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info);
slim_bool WaveAWS_RemoveSelectItem(TAWSControl in_control, slim_pix in_option_pix, slim_int in_index);
slim_bool WaveAWS_AddOptGroup(TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info,
			slim_opaque *out_awsoptgroup);
slim_bool WaveAWS_RemoveOptGroup(TAWSControl in_control, slim_pix in_optgroup_pix, slim_opaque in_awsoptgroup);
slim_bool WaveAWS_SetControlValue(TAWSControl in_control, TPageInputValue *in_value);
slim_bool WaveAWS_GetControlValue(TAWSControl in_control, TPageInputValue *out_value);
void WaveAWS_ShowControl(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSControl in_control, slim_int in_type, slim_bool in_show);
void WaveAWS_MoveControlTo(TAWSPane in_pane, TAWSControl in_control, slim_int in_type, slim_int in_x, slim_int in_y);
void WaveAWS_DeleteControl(TAWSPane in_pane, TAWSControl in_control, slim_int in_type);
void WaveAWS_EnterControlEdit(TAWSPane in_pane, TAWSControl in_control);
void WaveAWS_DrawBorder(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_outer_r, TRect *in_inner_r,
				   TColor *in_color, slim_int *in_style);
void WaveAWS_GetSymbolMarkerMetrics(TAWSPane in_pane, TAWSFont in_font, slim_int in_symbol,
	slim_int *out_width, slim_int *out_ascent, slim_int *out_descent);
void WaveAWS_DrawSymbolMarker(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color);
void WaveAWS_ScrollPane(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_rect, slim_int in_dx, slim_int in_dy);
void WaveAWS_GetClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *out_r);
void WaveAWS_SetClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r);
void WaveAWS_NotifyFocus(TAWSWindow in_window, TAWSPane in_pane, TAWSControl in_control, TAWSWindow in_blur_window, TAWSPane in_blur_pane, TAWSControl in_bulr_control);

/* AWSInterface API for Printer */
void WaveAWS_PrinterSetPaneTitle(TAWSPane in_pane, TString in_title, slim_int in_charset);
void WaveAWS_PrinterEnterControlEdit(TAWSPane in_pane, TAWSControl in_control);
void WaveAWS_PrinterNotifyFocus(TAWSWindow in_window, TAWSPane in_pane, TAWSControl in_control, TAWSWindow in_blur_window, TAWSPane in_blur_pane, TAWSControl in_bulr_control);


/* AWSEmbedInterface API */
TAWSEmbedWindow WaveAWS_EmbedNewWindow(TAWSPane in_pane, slim_int in_width, slim_int in_height, TBrowserPane *in_bpane, slim_pix in_embed_pix, TAWSEmbedInfo *inout_info);
void WaveAWS_EmbedResizeWindow(TAWSPane in_pane, TAWSEmbedWindow in_embed, slim_int in_width, slim_int in_height);
void WaveAWS_EmbedShowWindow(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSEmbedWindow in_embed, slim_bool in_show);
void WaveAWS_EmbedMoveWindow(TAWSPane in_pane, TAWSEmbedWindow in_embed, slim_int in_x, slim_int in_y);
void WaveAWS_EmbedDeleteWindow(TAWSEmbedWindow in_embed);
TAWSFont WaveAWS_EmbedFindFont(TAWSPane in_pane, TFontDatabaseFont *in_arg, slim_int in_actualsize,
					  slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset);
void WaveAWS_EmbedForgetFont(TAWSFont in_font);
void WaveAWS_EmbedDrawText(TAWSEmbedWindow in_embed, TAWSDrawContext in_dc, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color);
void WaveAWS_EmbedFillRect(TAWSEmbedWindow in_window, TAWSDrawContext in_dc, TRect *in_r, TColor in_color);
void WaveAWS_EmbedBitBlt(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_dest, slim_int in_src_x, slim_int in_src_y);
void WaveAWS_EmbedInvalRect(TAWSEmbedWindow in_embed, TRect *in_r);
void WaveAWS_EmbedUpdateWindow(TAWSEmbedWindow in_window);
slim_char* WaveAWS_EmbedAllocTmpFilename(void);
void WaveAWS_EmbedFreeTmpFilename(slim_char *in_filename);
void WaveAWS_EmbedRequestNativeFocus(TAWSPane in_pane, TAWSEmbedWindow in_embed);
#endif	/*  SLIM_BUILDING_LIBRARIES */

SLIM_END_C_LINKAGE

#endif	/* WAVE_AWS_H */

