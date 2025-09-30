/*
	pws.h
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_PLATE_PWS_H
#define SLIM_PLATE_PWS_H

#ifndef SLIM_WWW_AWS_H
#include <slim/www/aws.h>
#endif
#ifndef SLIM_LIBINET_H
#include <slim/libinet.h>
#endif
#ifndef SLIM_WWW_WWWBASE_H
#include <slim/www/wwwbase.h>
#endif
#ifndef SLIM_LIBCODEC_H
#include <slim/libcodec.h>
#endif


SLIM_BEGIN_C_LINKAGE

/* type */

struct TPWSContext_ {
	slim_opaque fImplementation;
};
typedef struct TPWSContext_ TPWSContext;

struct TPWSGlobalContext_ {
	slim_opaque fImplementation;
};
typedef struct TPWSGlobalContext_ TPWSGlobalContext;

/* -- preference */

enum {
	PWS_FRAMESELECTTYPE_OUTLINE = 0,
	PWS_FRAMESELECTTYPE_NONE,
	PWS_FRAMESELECTTYPES
};

/* Ugh!: obsoluted */
#define PLATE_FRAMESELECTTYPE_OUTLINE PWS_FRAMESELECTTYPE_OUTLINE
#define PLATE_FRAMESELECTTYPE_NONE PWS_FRAMESELECTTYPE_NONE
#define PLATE_FRAMESELECTTYPES PWS_FRAMESELECTTYPES

struct TPWSPrefFlag_ {
	slim_bool fFrameSelectType;
	slim_bool fFrameSelectBorderWidth;
	slim_bool fFrameSelectBorderStyle;
	slim_bool fFrameSelectNormalColor;
	slim_bool fFrameSelectFocusColor;
	slim_bool fTextControlBytesLimit;
	slim_bool fTextControlCharsLimit;
	slim_bool fListControlSkipOptGroupLabel;
	slim_bool fListControlSkipDisabled;
	slim_bool fListControlTextFoldingLimit;
	slim_bool fFileSelectControlButtonLabel;
	slim_bool fPaneScrollBarWidth;
	slim_bool fInsidePaneScrollBarWidth;
	slim_bool fOffScreenFontMinSizeThreshold;
};
typedef struct TPWSPrefFlag_ TPWSPrefFlag;

struct TPWSPref_ {
	slim_int fFrameSelectType;
	slim_int fFrameSelectBorderWidth;
	slim_int fFrameSelectBorderStyle;
	TColor fFrameSelectNormalColor;
	TColor fFrameSelectFocusColor;
	slim_int fTextControlBytesLimit;
	slim_int fTextControlCharsLimit;
	slim_bool fListControlSkipOptGroupLabel;
	slim_bool fListControlSkipDisabled;
	slim_int fListControlTextFoldingLimit;
	TString fFileSelectControlButtonLabel;
	slim_int fPaneScrollBarWidth;
	slim_int fInsidePaneScrollBarWidth;
	slim_int fOffScreenFontMinSizeThreshold;
};
typedef struct TPWSPref_ TPWSPref;

struct TPWSPrefSet_ {
	TPWSPref fPref;
	TPWSPrefFlag fFlag;
};
typedef struct TPWSPrefSet_ TPWSPrefSet;

struct TPWSContentColors_  {
	TColor fForeground;
	TColor fBackground;
	TColor fBorder[4];
};
typedef struct TPWSContentColors_ TPWSContentColors;

struct TPWSControlStatus_ {
	slim_int fControlType;
	slim_int fState;
	slim_int fDrawType;
	TPWSContentColors *fContentColors;
	TColor fSkinCenterColor;
};
typedef struct TPWSControlStatus_ TPWSControlStatus;

struct TPWSDrawColors_ {
	TColor fForeground;
	TColor fBackground;
	TColor fBorder[4];	
	union {
		struct {
			TColor fTextShadow;
		} Button;
		struct {
			/* normal item color is fForeground/fBackground */
			TColor fDisabledItemForeground;
			TColor fDisabledItemBackground;
			TColor fSelectedItemForeground;
			TColor fSelectedItemBackground;
			TColor fFocusedItemForeground;
			TColor fFocusedItemBackground;
			TColor fSelectedFocusedItemForeground;
			TColor fSelectedFocusedItemBackground;
			TColor fDisabledFocusedItemForeground;
			TColor fDisabledFocusedItemBackground;
			TColor fDisabledSelectedItemForeground;
			TColor fDisabledSelectedItemBackground;
			TColor fDisabledFocusedSelectedItemForeground;
			TColor fDisabledFocusedSelectedItemBackground;
		} List;
		struct {
			TColor fButtonBorder;
			TColor fButtonBackground;
			TColor fButtonArrow;
			TColor fButtonArrowShadow;
		} Choice;
	} u;
};
typedef struct TPWSDrawColors_ TPWSDrawColors;

typedef slim_opaque TPWSDrawContext;
typedef slim_object TPWSOffScreen;
typedef struct TOffScreenCookie_ TPWSOffScreenCookie;
typedef slim_opaque TPWSSkin;
typedef void (*TPLGlobalContext_NotifyEnterControlProc)(TAWSPane in_pane, TAWSControl in_control, slim_opaque in_arg);
typedef void (*TPLGlobalContext_NotifyControlUpdateFocusProc)(TAWSWindow in_window, TAWSPane in_pane, TAWSControl in_control, slim_opaque in_arg);
typedef void (*TPWSGlobalContext_DrawTextToOffScreenProc)(TAWSPane in_pane, TWWWPixelMap *out_pixmap, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color, slim_int in_mode, TRect *in_clip_r);
typedef void (*TPWSGlobalContext_CalcDrawColorsProc)(TAWSControl in_control, TPWSDrawColors *out_colors, TPWSControlStatus *in_status, slim_opaque in_arg);
typedef slim_opaque TPWSPeepHole;

#define PWS_UIGUIDANCE_FLAG_NONE	0x0000
#define PWS_UIGUIDANCE_FLAG_UP		0x0001
#define PWS_UIGUIDANCE_FLAG_DOWN	0x0002
#define PWS_UIGUIDANCE_FLAG_LEFT	0x0004
#define PWS_UIGUIDANCE_FLAG_RIGHT	0x0008
#define PWS_UIGUIDANCE_FLAG_ENTER	0x0010

/* obsolete */
#define PLATE_UIGUIDANCE_FLAG_NONE	PWS_UIGUIDANCE_FLAG_NONE
#define PLATE_UIGUIDANCE_FLAG_UP	PWS_UIGUIDANCE_FLAG_UP
#define PLATE_UIGUIDANCE_FLAG_DOWN	PWS_UIGUIDANCE_FLAG_DOWN
#define PLATE_UIGUIDANCE_FLAG_LEFT	PWS_UIGUIDANCE_FLAG_LEFT
#define PLATE_UIGUIDANCE_FLAG_RIGHT	PWS_UIGUIDANCE_FLAG_RIGHT
#define PLATE_UIGUIDANCE_FLAG_ENTER	PWS_UIGUIDANCE_FLAG_ENTER

struct TPWSUIGuidanceInfo_ {
	TAWSPane fFocusedPane;
	TAWSControl fFocusedControl;
	slim_int fOperable;
};
typedef struct TPWSUIGuidanceInfo_ TPWSUIGuidanceInfo;

#define PWS_STATEFLAG_NORMAL    (0)
#define PWS_STATEFLAG_DISABLED  (1 << 0)
#define PWS_STATEFLAG_FOCUSED   (1 << 1)
#define PWS_STATEFLAG_SELECTED  (1 << 2)
#define PWS_STATEFLAG_HIT       (1 << 3)
#define PWS_STATEFLAG_REVERSE   (1 << 4)
#define PWS_STATEFLAG_CARET     (1 << 5)
#define PWS_STATEFLAG_CHECKED   (1 << 6)

#define PWS_STATEFLAG_ALL (PWS_STATEFLAG_DISABLED|PWS_STATEFLAG_FOCUSED|PWS_STATEFLAG_SELECTED|PWS_STATEFLAG_REVERSE|PWS_STATEFLAG_CARET|PWS_STATEFLAG_CHECKED)


enum {
	PWS_CONTROL_DRAWTYPE_DEFAULT = 0,
	PWS_CONTROL_DRAWTYPE_BUILTIN,
	PWS_CONTROL_DRAWTYPE_SKIN,
	PWS_CONTROL_DRAWTYPE_CUSTOM,
	PWS_CONTROL_DRAWTYPES
};

enum {
	PWS_SKIN_CENTERTYPE_DRAWSKIN = 0,
	PWS_SKIN_CENTERTYPE_FILLRECT,
	PWS_SKIN_CENTERTYPE_NODRAW,
	PWS_SKIN_CENTERTYPES
};



/* skin */

enum {
	/* check and radio was same compotype  */
	PWS_CONTROLTYPE_CHECK = 0,
	PWS_CONTROLTYPE_RADIO = 0,
	PWS_CONTROLTYPE_TEXT,
	PWS_CONTROLTYPE_BUTTON,
	PWS_CONTROLTYPE_SCROLLBAR,
	PWS_CONTROLTYPE_LIST,
	PWS_CONTROLTYPE_CHOICE,
	PWS_CONTROLTYPE_CURSOR,
	PWS_CONTROLTYPE_NONE,
	PWS_CONTROLTYPES
};

enum {
	PWS_SKIN_BUTTON_ID_NORMAL = 0,
	PWS_SKIN_BUTTON_IDS
};
enum {
	PWS_SKIN_TEXT_ID_NORMAL = 0,
	PWS_SKIN_TEXT_IDS
};
enum {
	PWS_SKIN_CHECK_ID_NORMAL,
	PWS_SKIN_CHECK_ID_BACKGROUND,
	PWS_SKIN_RADIO_ID_NORMAL,
	PWS_SKIN_RADIO_ID_BACKGROUND,
	PWS_SKIN_CHECK_RADIO_IDS
};
enum {
	PWS_SKIN_SCROLLBAR_ID_V_BACK = 0,
	PWS_SKIN_SCROLLBAR_ID_V_BAR,
	PWS_SKIN_SCROLLBAR_ID_V_UP,
	PWS_SKIN_SCROLLBAR_ID_V_DOWN,
	PWS_SKIN_SCROLLBAR_ID_H_BACK,
	PWS_SKIN_SCROLLBAR_ID_H_BAR,
	PWS_SKIN_SCROLLBAR_ID_H_LEFT,
	PWS_SKIN_SCROLLBAR_ID_H_RIGHT,
	PWS_SKIN_SCROLLBAR_ID_CROSSAREA,
	PWS_SKIN_SCROLLBAR_IDS
};
enum {
	PWS_SKIN_CURSOR_ID_DEFAULT = 0,
	PWS_SKIN_CURSOR_ID_CROSSHAIR,
	PWS_SKIN_CURSOR_ID_POINTER,
	PWS_SKIN_CURSOR_ID_MOVE,
	PWS_SKIN_CURSOR_ID_E_RESIZE,
	PWS_SKIN_CURSOR_ID_NE_RESIZE,
	PWS_SKIN_CURSOR_ID_NW_RESIZE,
	PWS_SKIN_CURSOR_ID_N_RESIZE,
	PWS_SKIN_CURSOR_ID_SE_RESIZE,
	PWS_SKIN_CURSOR_ID_SW_RESIZE,
	PWS_SKIN_CURSOR_ID_S_RESIZE,
	PWS_SKIN_CURSOR_ID_W_RESIZE,
	PWS_SKIN_CURSOR_ID_TEXT,
	PWS_SKIN_CURSOR_ID_WAIT,
	PWS_SKIN_CURSOR_ID_PROGRESS,
	PWS_SKIN_CURSOR_ID_HELP,
	PWS_SKIN_CURSOR_ID_NONE,
	PWS_SKIN_CURSOR_ID_CONTEXT_MENU,
	PWS_SKIN_CURSOR_ID_CELL,
	PWS_SKIN_CURSOR_ID_VERTICAL_TEXT,
	PWS_SKIN_CURSOR_ID_ALIAS,
	PWS_SKIN_CURSOR_ID_COPY,
	PWS_SKIN_CURSOR_ID_NO_DROP,
	PWS_SKIN_CURSOR_ID_NOT_ALLOWED,
	PWS_SKIN_CURSOR_ID_EW_RESIZE,
	PWS_SKIN_CURSOR_ID_NS_RESIZE,
	PWS_SKIN_CURSOR_ID_NESW_RESIZE,
	PWS_SKIN_CURSOR_ID_NWSE_RESIZE,
	PWS_SKIN_CURSOR_ID_COL_RESIZE,
	PWS_SKIN_CURSOR_ID_ROW_RESIZE,
	PWS_SKIN_CURSOR_ID_ALL_SCROLL,
	PWS_SKIN_CURSOR_ID_HAND,
	PWS_SKIN_CURSOR_ID_GRAB,
	PWS_SKIN_CURSOR_ID_GRABBING,
	PWS_SKIN_CURSOR_ID_ZOOM_IN,
	PWS_SKIN_CURSOR_ID_ZOOM_OUT,
	PWS_SKIN_CURSOR_ID_EXTENSION1,
	PWS_SKIN_CURSOR_ID_EXTENSION2,
	PWS_SKIN_CURSOR_ID_EXTENSION3,
	PWS_SKIN_CURSOR_ID_EXTENSION4,
	PWS_SKIN_CURSOR_ID_EXTENSION5,
	PWS_SKIN_CURSOR_ID_EXTENSION6,
	PWS_SKIN_CURSOR_ID_EXTENSION7,
	PWS_SKIN_CURSOR_ID_EXTENSION8,
	PWS_SKIN_CURSOR_ID_EXTENSION9,
	PWS_SKIN_CURSOR_ID_EXTENSION10,
	PWS_SKIN_CURSOR_ID_EXTENSION11,
	PWS_SKIN_CURSOR_ID_EXTENSION12,
	PWS_SKIN_CURSOR_ID_EXTENSION13,
	PWS_SKIN_CURSOR_ID_EXTENSION14,
	PWS_SKIN_CURSOR_ID_EXTENSION15,
	PWS_SKIN_CURSOR_ID_EXTENSION16,
	PWS_SKIN_CURSOR_ID_EXTENSION17,
	PWS_SKIN_CURSOR_ID_EXTENSION18,
	PWS_SKIN_CURSOR_ID_EXTENSION19,
	PWS_SKIN_CURSOR_ID_EXTENSION20,
	PWS_SKIN_CURSOR_IDS
};

enum {
	PWS_SKIN_LIST_ID_NORMAL = 0,
	PWS_SKIN_LIST_ID_BACKGROUND,
	PWS_SKIN_LIST_IDS
};

enum {
	PWS_SKIN_CHOICE_ID_LIST_ITEM = 0,
	PWS_SKIN_CHOICE_ID_LIST_BACKGROUND,
	PWS_SKIN_CHOICE_ID_BOX_SURFACE,
	PWS_SKIN_CHOICE_ID_BOX_BACKGROUND,
	PWS_SKIN_CHOICE_ID_BUTTON,
	PWS_SKIN_CHOICE_IDS
};

/* interface */

struct TPWSInterface_ {
	TAWSDeviceCaps fDeviceCaps;
	TFontDatabase *fFontDatabase;
	slim_bool (*fGetButtonLabelProc)(slim_int in_type, slim_int in_charset, slim_char **out_s, slim_int *out_len);
	TAWSFont (*fFindFontProc)(TAWSPane in_pane, TFontDatabaseFont *in_db_font, slim_int in_actual_size, slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset);
	void (*fForgetFontProc)(TAWSFont in_font);
	void (*fGetFontMetricsInfoProc)(TAWSPane in_pane, TAWSFont in_font, TFontMetricsInfo *out_met);
	slim_bool (*fGetFontCharWidthInfoProc)(TAWSPane in_pane, TAWSFont in_font, slim_int in_charset, TFontCharWidthInfo *out_info);
	slim_int (*fGetCharsWidthProc)(TAWSPane in_pane, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset);
	TAWSDrawContext (*fGetDrawContextProc)(TAWSPane in_pane, TRect *in_r /* Ugh!: temp */);
	void (*fReleaseDrawContextProc)(TAWSPane in_pane, TAWSDrawContext in_dc);
	void (*fDrawTextProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSFont in_font,
		slim_char *in_s, slim_int in_len, slim_int in_charset,
		slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height,
		TColor in_color, slim_int in_mode);
	void (*fSetBrowserPaneProc)(TAWSPane in_pane, TBrowserPane *in_browser_pane);
	void (*fGetPaneGeometryProc)(TAWSPane in_pane, slim_int *out_width, slim_int *out_height);
	void (*fGetPaneVirtualGeometryProc)(TAWSPane in_pane, slim_int *out_width, slim_int *out_height);
	void (*fGetPaneScrollBarSizeProc)(TAWSPane in_pane, slim_int *out_vscrollbar_width, slim_int *out_hscrollbar_height);
	slim_bool (*fGetPanePositionProc)(TAWSPane in_pane, TAWSPane in_base_pane, slim_int in_flag, slim_int *out_x, slim_int *out_y);
	void (*fFillRectProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, TColor in_color);
	void (*fBitBltProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y);
#ifdef USE_EXT_RESIZE
	void (*fStretchBitBltProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap,TRect *in_src_rect, TRect *in_r, slim_int in_src_x, slim_int in_src_y);
#endif  /*USE_EXT_RESIZE*/
	void (*fAlphaBlendOffScreenProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TPWSOffScreen in_offscreen, TRect *in_r, slim_int in_src_x, slim_int in_src_y, slim_int in_alpha);
	void (*fTilePixelMapProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y);
	void (*fInvalRectProc)(TAWSPane in_pane, TRect *in_r);
	void (*fUpdatePaneProc)(TAWSPane in_pane);
	TAWSWindow (*fNewWindowProc)(slim_char *in_features, TBrowserWindow **out_window);
	void (*fDeleteWindowProc)(TAWSWindow in_window);
	void (*fSetPaneTitleProc)(TAWSPane in_pane, TString in_title, slim_int in_charset);
	void (*fShowPaneScrollProc)(TAWSPane in_pane, slim_int in_which, slim_bool in_show);
	void (*fSetPaneScrollPosProc)(TAWSPane in_pane, slim_int in_which, slim_int in_start, slim_int in_len, slim_int in_demon);
	slim_bool (*fNewSplitPaneProc)(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TAWSSplitter *out_splitter, TAWSPane *out_pane);
	slim_bool (*fApplyFrameSetSchemaProc)(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TFrameSetSchema *in_schema, TAWSSplitter *in_splitter, TAWSPane *in_pane);
	void (*fCancelFrameSetSchemaProc)(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane);
	void (*fDeleteSplitPaneProc)(TAWSSplitter in_splitter, TAWSPane in_pane);
	slim_bool (*fSelectPaneProc)(TAWSWindow in_window, TAWSSplitter in_root_splitter, TAWSPane in_root_pane, TAWSPane in_parent_pane, TAWSSplitter in_splitter, TAWSPane in_pane, slim_bool in_select);
	slim_bool (*fNewInsidePaneProc)(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TRect *in_r, TAWSSplitter *out_splitter, TAWSPane *out_pane);
	void (*fDeleteInsidePaneProc)(TAWSSplitter in_splitter, TAWSPane in_pane);
	void (*fShowInsidePaneProc)(TAWSSplitter in_splitter, TAWSPane in_pane, TAWSDrawContext in_dc, slim_bool in_show);
	void (*fMoveInsidePaneToProc)(TAWSSplitter in_splitter, TAWSPane in_pane, slim_int in_x, slim_int in_y);
	void (*fResizeInsidePaneProc)(TAWSSplitter in_splitter, TAWSPane in_pane, slim_int in_width, slim_int in_height);
	slim_bool (*fChangeChildPaneTypeProc)(TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TAWSSplitter in_splitter, TAWSPane in_pane, slim_bool in_inside_pane);
	TAWSControl (*fNewControlProc)(TAWSControlInfo *in_info);
	slim_bool (*fSetControlValueProc)(TAWSControl in_control, TPageInputValue *in_value);
	slim_bool (*fGetControlValueProc)(TAWSControl in_control, TPageInputValue *out_value);
	slim_bool (*fAddSelectItemProc)(TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info);
	slim_bool (*fRemoveSelectItemProc)(TAWSControl in_control, slim_pix in_option_pix, slim_int in_index);
	slim_bool (*fAddOptGroupProc)(TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_opaque *out_awsoptgroup);
	slim_bool (*fRemoveOptGroupProc)(TAWSControl in_control, slim_pix in_optgroup_pix, slim_opaque in_awsoptgroup);
	void (*fShowControlProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSControl in_control, slim_int in_type, slim_bool in_show);
	void (*fMoveControlToProc)(TAWSPane in_pane, TAWSControl in_control, slim_int in_type, slim_int in_x, slim_int in_y);
	void (*fDeleteControlProc)(TAWSPane in_pane, TAWSControl in_control, slim_int in_type);
	void (*fDrawBorderProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_style);
	void (*fGetClipRectProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *out_r);
	void (*fSetClipRectProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r);
	void (*fSetCursorProc)(TAWSWindow in_window, TAWSPane in_pane, TAWSCursorInfo *in_info);
	void (*fDrawFocusOutlineProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_size);
	void (*fEnterControlEditProc)(TAWSPane in_pane, TAWSControl in_control);
	void (*fNotifyFocusProc)(TAWSWindow in_focused_window, TAWSPane in_focused_pane, TAWSControl in_focused_control, TAWSWindow in_blur_window, TAWSPane in_blur_pane, TAWSControl in_blur_control);
	void (*fGetSymbolMarkerMetricsProc)(TAWSPane in_pane, TAWSFont in_font, slim_int in_symbol, slim_int *out_width, slim_int *out_ascent, slim_int *out_descent);
	void (*fDrawSymbolMarkerProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color);
	void (*fScrollPaneProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy);
	void (*fCopyAreaProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy);
	slim_bool (*fWMLDoButtonAddProc)(TAWSPane in_pane, slim_char *in_s, slim_int in_l, slim_int in_charset, slim_int in_type, slim_bool in_option, slim_pix in_pix);
	void (*fWMLDoButtonRemoveAllProc)(TAWSPane in_pane);
#ifdef SLIM_CONFIG_DEBUG
	void (*fFrameRectProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_thick, TColor in_color);
	void (*fNotifyElementProc)(TAWSPane in_pane, slim_pix in_pix);
#endif
};
typedef struct TPWSInterface_ TPWSInterface;

struct TPWSEmbedInterface_ {
	TPWSInterface *fAWSIF;
	TFontDatabase *fFontDatabase;
	TAWSEmbedWindow (*fNewWindowProc)(TAWSPane in_pane, slim_int in_width, slim_int in_height, TBrowserPane *in_browser_pane, slim_pix in_pix, TAWSEmbedInfo *inout_info);
	void (*fMoveWindowProc)(TAWSPane in_pane, TAWSEmbedWindow in_embed_window, slim_int in_x, slim_int in_y);
	void (*fShowWindowProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSEmbedWindow in_embed_window, slim_bool in_show);
	void (*fResizeWindowProc)(TAWSPane in_pane, TAWSEmbedWindow in_embed_window, slim_int in_width, slim_int in_height);
	void (*fDeleteWindowProc)(TAWSEmbedWindow in_embed_window);
	void (*fRequestNativeFocusProc)(TAWSPane in_pane, TAWSEmbedWindow in_embed_window);
	TAWSFont (*fFindFontProc)(TAWSEmbedWindow in_window, TFontDatabaseFont *in_db_font, slim_int in_actual_size, slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset);
	void (*fForgetFontProc)(TAWSFont in_font);
	void (*fDrawTextProc)(TAWSEmbedWindow in_embed_window, TAWSDrawContext in_dc, TAWSFont in_font,
		slim_char *in_s, slim_int in_len, slim_int in_charset,
		slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height,
		TColor in_color);
	void (*fFillRectProc)(TAWSEmbedWindow in_embed_window, TAWSDrawContext in_dc, TRect *in_r, TColor in_color);
	void (*fBitBltProc)(TAWSEmbedWindow in_embed_window, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y);
	void (*fInvalRectProc)(TAWSEmbedWindow in_embed_window, TRect *in_r);
	void (*fUpdateWindowProc)(TAWSEmbedWindow in_embed_window);
	slim_char *(*fAllocTmpFilename)(void);
	void (*fFreeTmpFilename)(slim_char *in_filename);
};
typedef struct TPWSEmbedInterface_ TPWSEmbedInterface;

struct TPWSOffScreenInterface_ {
	TPWSOffScreen (*fGetOffScreenProc)(TAWSPane in_pane, slim_int in_width, slim_int in_height);
	void (*fReleaseOffScreenProc)(TPWSOffScreen in_offscreen);
	void (*fDrawTextProc)(TPWSOffScreen in_offscreen, TAWSFont in_font,
		slim_char *in_s, slim_int in_len, slim_int in_charset,
		slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height,
		TColor in_color, slim_int in_mode);
	void (*fFillRectProc)(TPWSOffScreen in_offscreen, TRect *in_r, TColor in_color);
	void (*fBitBltProc)(TPWSOffScreen in_offscreen, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y);
	void (*fAlphaBlendOffScreenProc)(TPWSOffScreen in_dest_offscreen, TPWSOffScreen in_src_offscreen, TRect *in_r, slim_int in_src_x, slim_int in_src_y, slim_int in_alpha);
	void (*fTilePixelMapProc)(TPWSOffScreen in_offscreen, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y);
	void (*fDrawBorderProc)(TPWSOffScreen in_offscreen, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_style);
	void (*fGetClipRectProc)(TPWSOffScreen in_offscreen, TRect *out_r);
	void (*fSetClipRectProc)(TPWSOffScreen in_offscreen, TRect *in_r);
	void (*fDrawFocusOutlineProc)(TPWSOffScreen in_offscreen, TRect *in_r, slim_int in_size);
	void (*fDrawSymbolMarkerProc)(TPWSOffScreen in_offscreen, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color);
};
typedef struct TPWSOffScreenInterface_ TPWSOffScreenInterface;

#define TPWSEventListener_OnKeyPress(self, code, chara, modifier) TPWSEventListener_OnKeyPressWithParam(self, code, chara, modifier, slim_pix_nil)
#define TPWSEventListener_OnKeyRelease(self, code, chara, modifier) TPWSEventListener_OnKeyReleaseWithParam(self, code, chara, modifier, slim_pix_nil)
#define TPWSEventListener_OnMouseMove(self, x, y, modifier) TPWSEventListener_OnMouseMoveWithParam(self, x, y, modifier, slim_pix_nil)
#define TPWSEventListener_OnMouseDrag(self, x, y, modifier) TPWSEventListener_OnMouseDragWithParam(self, x, y, modifier, slim_pix_nil)
#define TPWSEventListener_OnMouseDown(self, x, y, button, modifier, detail) TPWSEventListener_OnMouseDownWithParam(self, x, y, button, modifier, detail, slim_pix_nil)
#define TPWSEventListener_OnMouseUp(self, x, y, button, modifier, detail) TPWSEventListener_OnMouseUpWithParam(self, x, y, button, modifier, detail, slim_pix_nil)
#define TPWSEventListener_OnMouseWheel(self, x, y, modifier, wheel_delta, detail) TPWSEventListener_OnMouseWheelWithParam(self, x, y, modifier, wheel_delta, detail, slim_pix_nil)
#define TPWSEventListener_OnClick(self, x, y, button, modifier, detail) TPWSEventListener_OnClickWithParam(self, x, y, button, modifier, detail, slim_pix_nil)
#define TPWSEventListener_OnDblClick(self, x, y, button, modifier) TPWSEventListener_OnDblClickWithParam(self, x, y, button, modifier, slim_pix_nil)
#define TPWSEventListener_OnContextMenu(self, x, y, button, modifier, detail) TPWSEventListener_OnContextMenuWithParam(self, x, y, button, modifier, detail, slim_pix_nil)


#ifdef SLIM_CONFIG_USE_OFFSCREEN

#define TPWSOffScreenCookie_GetPixel(self, in_x, in_y) TOffScreenCookie_GetPixel((self), (in_x), (in_y))
#define TPWSOffScreenCookie_GetNextLine(self) TOffScreenCookie_GetNextLine((self))
#define TPWSOffScreenCookie_GetNextBlock(self, out_lines, out_offset) TOffScreenCookie_GetNextBlock((self), (out_lines), (out_offset))
#define TPWSOffScreenCookie_GetPixelAndMask(self, in_x, in_y, out_mask) TOffScreenCookie_GetPixelAndMask((self), (in_x), (in_y), (out_mask))
#define TPWSOffScreenCookie_GetNextLineAndMask(self, out_mask) TOffScreenCookie_GetNextLineAndMask((self), (out_mask))
#define TPWSOffScreenCookie_GetNextBlockAndMask(self, out_lines, out_offset, out_mask, out_mask_offset) TOffScreenCookie_GetNextBlockAndMask((self), (out_lines), (out_offset), (out_mask), (out_mask_offset))
#define TPWSOffScreenCookie_ColorType(self) TOffScreenCookie_ColorType((self))

#endif

SLIM_END_C_LINKAGE

#endif
