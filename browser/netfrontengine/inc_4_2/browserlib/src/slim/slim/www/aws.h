/*
	aws.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_AWS_H
#define SLIM_WWW_AWS_H

#include <slim/libinet.h>
#include <slim/libcodec.h>
#include <slim/www/wwwbase.h>

SLIM_BEGIN_C_LINKAGE

typedef slim_opaque TAWSWindow;
typedef slim_opaque TAWSSplitter;
typedef slim_opaque TAWSPane;
typedef slim_opaque TAWSDrawContext;
typedef slim_opaque TAWSFont;
typedef slim_opaque TAWSControl;
typedef slim_opaque TAWSEmbedWindow;

enum {
	SLIM_AWS_DEVICE_DISPLAY,
	SLIM_AWS_DEVICE_PRINTER,
	SLIM_AWS_DEVICE_NULL,
	SLIM_AWS_DEVICE_TYPES
};

struct TAWSDeviceCaps_ {
	slim_int fScreenWidth;
	slim_int fScreenHeight;
	TRect fScreenAvailRect;
	slim_byte fColorDepth;
	slim_byte fPixelDepth;
};
typedef struct TAWSDeviceCaps_ TAWSDeviceCaps;

struct TDrawTextInfo_ {
	slim_int fCharSet;
	slim_int fX;
	slim_int fY;
	slim_int fWidth;
	slim_int fHeight;
	slim_int fMode;
	slim_int fLetterSpacing;
	slim_int fWordSpacing;
	TAWSFont fFont;
	TColor fColor;
};
typedef struct TDrawTextInfo_ TDrawTextInfo;

struct TFontMetricsInfo_ {
	slim_int fAscent;
	slim_int fDescent;
	slim_int fHeight;
	slim_int fXHeight;
	slim_int fLineHeight;
};
typedef struct TFontMetricsInfo_ TFontMetricsInfo;

#define SLIM_WWWFONT_CHARWIDTH_USEPROC		(-30000)

struct TFontCharWidthInfo_ {
	slim_short fCharWidth[256];
};
typedef struct TFontCharWidthInfo_ TFontCharWidthInfo;

struct TFontDatabaseFont_ {
	/* key */
	slim_int fCharSet;
	slim_char *fFontFamily;
	slim_int fFontSizeMin, fFontSizeMax;
	slim_int fFontWeightMin, fFontWeightMax;
	slim_byte *fFontStretch;	slim_int fFontStretchLen;
	slim_byte *fFontStyle;		slim_int fFontStyleLen;
	slim_byte *fFontVariant;	slim_int fFontVariantLen;
	/* value */
	TAWSFont fAWSFont;
	TFontMetricsInfo *fFontMetricsInfo;
	TFontCharWidthInfo *fFontCharWidthInfo;
	slim_opaque fFindFontArg;
};
typedef struct TFontDatabaseFont_ TFontDatabaseFont;

struct TFontDatabase_ {
	slim_int fFontDBFlag;
	slim_int fFontSizeNameToValue[SLIM_FONT_SIZE_enums];
	TFontDatabaseFont *fI18NFontList;
	slim_int fI18NFontListLen;
	TFontDatabaseFont *fFontList;
	slim_int fFontListLen;
};
typedef struct TFontDatabase_ TFontDatabase;

struct TAWSEvent_ {
	slim_int fType;
	TBrowserPane *fTargetPane;
	slim_int fX, fY;
	slim_int fModifiers;
	slim_int fKeyCode; /* SLIM_VK_* */
	slim_int fKeyChar;
	TRect fRect;
	TAWSDrawContext fAWSDC;
	slim_pix fPageInputPix;
	slim_int fOptionIndex;
	slim_opaque fAWSOptGroup;
	slim_int fButton; /* SLIM_MOUSEBUTTON_* */
	slim_int fWheelDelta;
	slim_int fDetail;
	slim_pix fParamHolderPix;
	/* Ugh!: union is prefered... */
};
typedef struct TAWSEvent_ TAWSEvent;
	/* event types and modifiers are available in guibase.h */

struct TAWSControlInfo_ {
  	slim_int fInputType;
	TString fText;
  	slim_int fCharset;
	TAWSPane fAWSPane;
	TAWSWindow fAWSWindow;
	TAWSFont fAWSFont;
  	slim_int fSize;
	slim_int fMaxLength;
	TString fMax;	/* for HTML5 new attribute */
	TString fMin;	/* for HTML5 new attribute */
	TString fPlaceholder;
    slim_bool fChecked;
  	slim_int fCols;
	slim_int fRows;
	slim_bool fMultiple;
	slim_bool fSelected;
	slim_bool fDisabled;
	slim_bool fReadonly;
	slim_pix fPageInputPix;	/* of TPageInput in TPageDepot tree */
	slim_pix fFormPix;
	slim_pix fOptGroupPix;	/* a parent of OPTION or OPTGROUP if exist */
	slim_opaque fAWSOptGroup; /* a parent of OPTION or OPTGROUP if exist */
	TString fName;		/* just reference, so no need to free it */
	TString fLabel;		/* just reference, so no need to free it */
	TString fCDATA;		/* just reference, so no need to free it */
	TString fAccept;		/* just reference, so no need to free it */
	slim_int fInputRestriction;
	TString fInputRestrictionArgs;
	slim_bool fInputRequired;
	TColor fColor;
	TColor fBackgroundColor;
	slim_bool fVertical;
	slim_int fMode;		/* SLIM_AWS_TEXT_DIRECTION_XXX | SLIM_AWS_TEXT_BIDI_XXX */
	TString fInputModeValue;		/* just reference, so no need to free it */
};
typedef struct TAWSControlInfo_ TAWSControlInfo;

struct TAWSNextSelectItemInfo_ {
	slim_pix fOptGroupPix;
	slim_opaque fAWSOptGroup;
	slim_pix fOptionPix;
	slim_int fOptionIndex;
	slim_bool fOptionIsDescendantOfParent;
};
typedef struct TAWSNextSelectItemInfo_ TAWSNextSelectItemInfo;

enum {
	SLIM_AWS_INPUT_REST_NONE = 0,
	SLIM_AWS_INPUT_REST_ZEN_KANA,
	SLIM_AWS_INPUT_REST_HAN_KANA,
	SLIM_AWS_INPUT_REST_ALPHA,
	SLIM_AWS_INPUT_REST_NUM,
	SLIM_AWS_INPUT_RESTS
};

struct TAWSEmbedInfo_ {
	slim_bool fFullScreen;
	slim_bool fNetscapeCompat;
	slim_opaque fCompatWindow;
	void *fWSInfo;	/* only for unix */
};
typedef struct TAWSEmbedInfo_ TAWSEmbedInfo;

#define SLIM_AWS_PANE_HSCROLL	0x00000080	/* this happens to be the same with libwave */
#define SLIM_AWS_PANE_VSCROLL	0x00000100	/* ditto */

#define SLIM_AWS_TEXT_DIRECTION_LTR		0x00000000
#define SLIM_AWS_TEXT_DIRECTION_RTL		0x00000001
#define SLIM_AWS_TEXT_BIDI_NORMAL		0x00000000
#define SLIM_AWS_TEXT_BIDI_EMBED		0x00000002
#define SLIM_AWS_TEXT_BIDI_OVERRIDE		0x00000004

#define SLIM_AWS_TEXT_DIRECTION_MASK	(0x00000001)
#define SLIM_AWS_TEXT_BIDI_MASK			(0x00000006)

#define SLIM_AWS_TEXT_DIRECTION(mode)	((mode) & SLIM_AWS_TEXT_DIRECTION_MASK)
#define SLIM_AWS_TEXT_BIDI(mode)		((mode) & SLIM_AWS_TEXT_BIDI_MASK)

#define SLIM_AWS_PANEPOS_TARGET_RIGHT		0x00000001
#define SLIM_AWS_PANEPOS_TARGET_BOTTOM		0x00000002
#define SLIM_AWS_PANEPOS_TARGET_FRAMERECT	0x00000004
#define SLIM_AWS_PANEPOS_BASE_RIGHT			0x00000010
#define SLIM_AWS_PANEPOS_BASE_BOTTOM		0x00000020
#define SLIM_AWS_PANEPOS_BASE_FRAMERECT		0x00000040

struct TAWSCursorInfo_ {
	/* shape */
	slim_int fStyleShape;
	slim_int fContextShape;

	/* external cursor */
	/* Ugh!: URL and specified hotspot coordinates */

	/* window system info */
	TAWSControl fAWSControl;
	slim_int fOptionIndex;
	slim_opaque fAWSOptGroup;
	TAWSEmbedWindow fAWSEmbedWindow;
	slim_opaque fUserData;
};
typedef struct TAWSCursorInfo_ TAWSCursorInfo;

#define TAWSCursorInfo_StyleShape(self)		((self)->fStyleShape)
#define TAWSCursorInfo_ContextShape(self)	((self)->fContextShape)
#define TAWSCursorInfo_AWSControl(self)		((self)->fAWSControl)
#define TAWSCursorInfo_OptionIndex(self)	((self)->fOptionIndex)
#define TAWSCursorInfo_AWSOptGroup(self)	((self)->fAWSOptGroup)
#define TAWSCursorInfo_AWSEmbedWindow(self)	((self)->fAWSEmbedWindow)
#define TAWSCursorInfo_UserData(self)		((self)->fUserData)

enum {
	/* window system dependent (ex. inside controls) */
	SLIM_CURSOR_SHAPE_UNCERTAIN = -2,
	/* CSS2.1 */
	SLIM_CURSOR_SHAPE_AUTO = -1,	/* only for TAWSCursorInfo::fStyleShape */		
	SLIM_CURSOR_SHAPE_DEFAULT = 0,
	SLIM_CURSOR_SHAPE_CROSSHAIR,
	SLIM_CURSOR_SHAPE_POINTER,
	SLIM_CURSOR_SHAPE_MOVE,
	SLIM_CURSOR_SHAPE_E_RESIZE,
	SLIM_CURSOR_SHAPE_NE_RESIZE,
	SLIM_CURSOR_SHAPE_NW_RESIZE,
	SLIM_CURSOR_SHAPE_N_RESIZE,
	SLIM_CURSOR_SHAPE_SE_RESIZE,
	SLIM_CURSOR_SHAPE_SW_RESIZE,
	SLIM_CURSOR_SHAPE_S_RESIZE,
	SLIM_CURSOR_SHAPE_W_RESIZE,
	SLIM_CURSOR_SHAPE_TEXT,
	SLIM_CURSOR_SHAPE_WAIT,
	SLIM_CURSOR_SHAPE_PROGRESS,
	SLIM_CURSOR_SHAPE_HELP,
	/* CSS3 */
	SLIM_CURSOR_SHAPE_NONE,
	SLIM_CURSOR_SHAPE_CONTEXT_MENU,
	SLIM_CURSOR_SHAPE_CELL,
	SLIM_CURSOR_SHAPE_VERTICAL_TEXT,
	SLIM_CURSOR_SHAPE_ALIAS,
	SLIM_CURSOR_SHAPE_COPY,
	SLIM_CURSOR_SHAPE_NO_DROP,
	SLIM_CURSOR_SHAPE_NOT_ALLOWED,
	SLIM_CURSOR_SHAPE_EW_RESIZE,
	SLIM_CURSOR_SHAPE_NS_RESIZE,
	SLIM_CURSOR_SHAPE_NESW_RESIZE,
	SLIM_CURSOR_SHAPE_NWSE_RESIZE,
	SLIM_CURSOR_SHAPE_COL_RESIZE,
	SLIM_CURSOR_SHAPE_ROW_RESIZE,
	SLIM_CURSOR_SHAPE_ALL_SCROLL,
	/* Vendor Specific */
	SLIM_CURSOR_SHAPE_HAND,
	SLIM_CURSOR_SHAPE_GRAB,
	SLIM_CURSOR_SHAPE_GRABBING,
	SLIM_CURSOR_SHAPE_ZOOM_IN,
	SLIM_CURSOR_SHAPE_ZOOM_OUT,

	SLIM_CURSOR_SHAPE_enums,
	/* User Defined */
	SLIM_CURSOR_SHAPE_USER_START = SLIM_CURSOR_SHAPE_enums
};

struct TAWSInterface_ {
	TAWSDeviceCaps fDeviceCaps;
	TFontDatabase *fFontDatabase;
	slim_bool (*fGetButtonLabelProc)(slim_int in_type, slim_int in_charset, slim_char **out_s, slim_int *out_len);
	TAWSFont (*fFindFontProc)(TAWSPane in_pane, TFontDatabaseFont *in_db_font, slim_int in_actual_size,slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset);
	void (*fForgetFontProc)(TAWSFont in_font);
	void (*fGetFontMetricsInfoProc)(TAWSPane in_pane, TAWSFont in_font, TFontMetricsInfo *out_met);
	slim_bool (*fGetFontCharWidthInfoProc)(TAWSPane in_pane, TAWSFont in_font, slim_int in_charset, TFontCharWidthInfo *out_info);
	slim_int (*fGetCharsWidthProc)(TAWSPane in_pane, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset);
	TAWSDrawContext (*fGetDrawContextProc)(TAWSPane in_pane, TRect *in_r /* Ugh!: temp */);
	void (*fReleaseDrawContextProc)(TAWSPane in_pane, TAWSDrawContext in_dc);
	void (*fDrawTextProc)(TAWSPane in_pane, TAWSDrawContext in_dc, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info);
	void (*fSetBrowserPaneProc)(TAWSPane in_aws_pane, TBrowserPane *in_browser_pane);
	void (*fGetPaneGeometryProc)(TAWSPane in_pane, slim_int *out_width, slim_int *out_height);
	void (*fGetPaneVirtualGeometryProc)(TAWSPane in_pane, slim_int *out_width, slim_int *out_height);
	void (*fGetPaneScrollBarSizeProc)(TAWSPane in_pane, slim_int *out_vscrollbar_width, slim_int *out_hscrollbar_height);
	slim_bool (*fGetPanePositionProc)(TAWSPane in_pane, TAWSPane in_base_pane, slim_int in_flag, slim_int *out_x, slim_int *out_y);
	void (*fFillRectProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, TColor in_color);
	void (*fBitBltProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y);
#ifdef USE_EXT_RESIZE
    void (*fStretchBitBltProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap,TRect *in_src_rect, TRect *in_r, slim_int in_src_x, slim_int in_src_y);
#endif  /*USE_EXT_RESIZE*/
	void (*fTilePixelMapProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y);
	void (*fInvalRectProc)(TAWSPane in_pane, TRect *in_r);
	void (*fUpdatePaneProc)(TAWSPane in_pane);
	TAWSWindow (*fNewWindowProc)(slim_char *in_features, TBrowserWindow **inout_window);
	void (*fDeleteWindowProc)(TAWSWindow in_window);
	void (*fSetPaneTitleProc)(TAWSPane in_pane, TString in_title, slim_int in_charset);
	void (*fShowPaneScrollProc)(TAWSPane in_pane, slim_int in_which, slim_bool in_show);
	void (*fSetPaneScrollPosProc)(TAWSPane in_pane, slim_int in_which, slim_int in_start, slim_int in_len, slim_int in_denom);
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
typedef struct TAWSInterface_ TAWSInterface;

struct TAWSEmbedInterface_ {
	TAWSInterface *fAWSIF;
	TFontDatabase *fFontDatabase;
	TAWSEmbedWindow (*fNewWindowProc)(TAWSPane in_pane, slim_int in_width, slim_int in_height, TBrowserPane *in_browser_pane, slim_pix in_pix, TAWSEmbedInfo *inout_info);
	void (*fMoveWindowProc)(TAWSPane in_pane, TAWSEmbedWindow in_embed_window, slim_int in_x, slim_int in_y);
	void (*fShowWindowProc)(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSEmbedWindow in_embed_window, slim_bool in_show);
	void (*fResizeWindowProc)(TAWSPane in_pane, TAWSEmbedWindow in_embed_window, slim_int in_width, slim_int in_height);
	void (*fDeleteWindowProc)(TAWSEmbedWindow in_embed_window);
	void (*fRequestNativeFocusProc)(TAWSPane in_pane, TAWSEmbedWindow in_window);
	TAWSFont (*fFindFontProc)(TAWSEmbedWindow in_window, TFontDatabaseFont *in_db_font, slim_int in_actual_size, slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset);
	void (*fForgetFontProc)(TAWSFont in_font);
	void (*fDrawTextProc)(TAWSEmbedWindow in_pane, TAWSDrawContext in_dc, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info);
	void (*fFillRectProc)(TAWSEmbedWindow in_pane, TAWSDrawContext in_dc, TRect *in_r, TColor in_color);
	void (*fBitBltProc)(TAWSEmbedWindow in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y);
	void (*fInvalRectProc)(TAWSEmbedWindow in_pane, TRect *in_r);
	void (*fUpdateWindowProc)(TAWSEmbedWindow in_pane);
	slim_char *(*fAllocTmpFilename)(void);
	void (*fFreeTmpFilename)(slim_char *in_filename);
};
typedef struct TAWSEmbedInterface_ TAWSEmbedInterface;

/* for null window */
struct TDummyAWSInstance_ {
	slim_int fRefCount;
	TFontMetricsInfo fFontMetrics;
	TFontCharWidthInfo fFontCharWidthInfo;
	TFontDatabaseFont fFontDatabaseFont;
	TFontDatabase fFontDatabase;
	TAWSInterface fAWSIF;
	TAWSEmbedInterface fAWSEmbedInterface;
#ifdef SLIM_CONFIG_USE_PLATE
	slim_opaque fPWSInterface;
	slim_opaque fPWSEmbedInterface;
#endif
};
typedef struct TDummyAWSInstance_ TDummyAWSInstance;

/*
 * AWSEventListener
 */

#ifndef SLIM_AWS_VK_UNDEFINED
#define SLIM_AWS_VK_UNDEFINED	SLIM_VK_UNDEFINED
#endif

enum {
	SLIM_AWSEVL_TYPE_WINDOW,
	SLIM_AWSEVL_TYPE_PANE,
	SLIM_AWSEVL_TYPE_PAGEINPUT,
	SLIM_AWSEVL_TYPE_EMBED,
	SLIM_AWSEVL_TYPEs
};

enum {
	SLIM_AWSEVL_EV_SRC_TYPE_CONTROL,
	SLIM_AWSEVL_EV_SRC_TYPE_OPTION,
	SLIM_AWSEVL_EV_SRC_TYPE_OPTGROUP,
	SLIM_AWSEVL_EV_SRC_TYPEs
};

typedef struct TAWSEventListenerBase_ TAWSEventListenerBase;
struct TAWSEventListenerBase_ {
	slim_int fType;
	TBrowser *fBrowser;
};

typedef struct TAWSWindowEventListener_ TAWSWindowEventListener;
struct TAWSWindowEventListener_ {
	TAWSEventListenerBase fBase;
	TBrowserWindow *fWindow;
};

typedef struct TAWSPaneEventListener_ TAWSPaneEventListener;
struct TAWSPaneEventListener_ {
	TAWSEventListenerBase fBase;
	TBrowserPane *fPane;
};

typedef struct TAWSPageInputEventListener_ TAWSPageInputEventListener;
struct TAWSPageInputEventListener_ {
	TAWSEventListenerBase fBase;
	TBrowserPane *fPane;
	slim_pix fPix;
	slim_int fEventSrcType;
	union {
		slim_int fOptionIndex;
		slim_opaque fAWSOptGroup;
	} u;
};

typedef struct TAWSEmbedWindowEventListener_ TAWSEmbedWindowEventListener;
struct TAWSEmbedWindowEventListener_ {
	TAWSEventListenerBase fBase;
	TBrowserPane *fPane;
	slim_pix fPix;
};

typedef union TAWSEventListener_ TAWSEventListener;
union TAWSEventListener_ {
	TAWSEventListenerBase uBase;
	TAWSWindowEventListener uWindow;
	TAWSPaneEventListener uPane;
	TAWSPageInputEventListener uPageInput;
	TAWSEmbedWindowEventListener uEmbedWindow;
};

/* AWSEvent initialize */
#define TAWSEvent_SetTargetPane(self,pane) ((self)->fTargetPane = (pane))
#define TAWSEvent_SetOptionIndex(self, index) ((self)->fOptionIndex = (index), (self)->fAWSOptGroup = slim_nil)
#define TAWSEvent_SetOptGroup(self, opt_gr) ((self)->fOptionIndex = -1, (self)->fAWSOptGroup = (opt_gr))


#define TAWSEventListener_OnKeyPress(self, code, chara, modifier) TAWSEventListener_OnKeyPressWithParam(self, code, chara, modifier, slim_pix_nil)
#define TAWSEventListener_OnKeyRelease(self, code, chara, modifier) TAWSEventListener_OnKeyReleaseWithParam(self, code, chara, modifier, slim_pix_nil)
#define TAWSEventListener_OnMouseMove(self, x, y, modifier) TAWSEventListener_OnMouseMoveWithParam(self, x, y, modifier, slim_pix_nil)
#define TAWSEventListener_OnMouseDrag(self, x, y, modifier) TAWSEventListener_OnMouseDragWithParam(self, x, y, modifier, slim_pix_nil)
#define TAWSEventListener_OnMouseDown(self, x, y, button, modifier, detail) TAWSEventListener_OnMouseDownWithParam(self, x, y, button, modifier, detail, slim_pix_nil)
#define TAWSEventListener_OnMouseUp(self, x, y, button, modifier, detail) TAWSEventListener_OnMouseUpWithParam(self, x, y, button, modifier, detail, slim_pix_nil)
#define TAWSEventListener_OnMouseWheel(self, x, y, modifier, wheel_delta, detail) TAWSEventListener_OnMouseWheelWithParam(self, x, y, modifier, wheel_delta, detail, slim_pix_nil)
#define TAWSEventListener_OnClick(self, x, y, button, modifier, detail) TAWSEventListener_OnClickWithParam(self, x, y, button, modifier, detail, slim_pix_nil)
#define TAWSEventListener_OnDblClick(self, x, y, button, modifier) TAWSEventListener_OnDblClickWithParam(self, x, y, button, modifier, slim_pix_nil)
#define TAWSEventListener_OnContextMenu(self, x, y, button, modifier, detail) TAWSEventListener_OnContextMenuWithParam(self, x, y, button, modifier, detail, slim_pix_nil)

#define TAWSEvent_InitKeyEvent(self, in_type, in_key_code, in_key_char, in_modifiers) TAWSEvent_InitKeyEventWithParam(self, in_type, in_key_code, in_key_char, in_modifiers, slim_pix_nil)
#define TAWSEvent_InitMouseEvent(self, in_type, in_x, in_y, in_modifiers, in_button) TAWSEvent_InitMouseEventWithParam(self, in_type, in_x, in_y, in_modifiers, in_button, slim_pix_nil)
#define TAWSEvent_InitMouseEvent2(self, in_type, in_x, in_y, in_modifires, in_button, in_wheel_delta, in_detail) TAWSEvent_InitMouseEventWithParam2(self, in_type, in_x, in_y, in_modifires, in_button, in_wheel_delta, in_detail, slim_pix_nil)

SLIM_END_C_LINKAGE

#endif
