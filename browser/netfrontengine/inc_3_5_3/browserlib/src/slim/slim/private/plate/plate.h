/*
	plate.h
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_PLATE_PLATE_H_PRIVATE
#define SLIM_PLATE_PLATE_H_PRIVATE

#ifndef SLIM_PLATE_PWS_H
#include <slim/plate/pws.h>
#endif

#ifndef SLIM_WWW_STYLE_H
#include <slim/www/style.h>
#endif

#ifndef SLIM_PLATE_PLSTYLE_H
#include <slim/private/plate/plstyle.h>
#endif

#ifdef SLIM_CONFIG_USE_OFFSCREEN
#include <slim/liboffsc.h>
#include <slim/offsc/pmoffsc.h>
#endif

SLIM_BEGIN_C_LINKAGE

/*#define PLATE_CONFIG_TEST_CURSOR_FOLLOWONMOUSEMOVE*/
/*#define PLATE_CONFIG_USE_TEXTALIGN*/
/*#define PLATE_CONFIG_USE_LINEHEIGHT*/

/*
 * This definition influences the performance of the IFRAME's scroll speed.
 * However, there is a side effect of the display.
 */
/*#define PLATE_CONFIG_SPEEDUP_IFRAMESCROLL*/

#define PLATE_CONFIG_USE_SCROLLBAR_SKINCACHE

#define PLATE_CONFIG_PANE_INVALRECT_NUM	5
#define PLATE_CONFIG_WINDOW_INVALRECT_NUM 32

typedef slim_object TPLPlate;
typedef slim_object TPLSkin;
typedef slim_object TPLSkinManager;
typedef slim_object TPLStyleManager;

/* graphics */

typedef slim_opaque TPLDrawContext;

/* -- event */

enum {
	PLATE_EVENT_KeyPress = 0,
	PLATE_EVENT_KeyRelease,
	PLATE_EVENT_MouseMove,
	PLATE_EVENT_MouseDrag,
	PLATE_EVENT_MouseDown,
	PLATE_EVENT_MouseUp,
	PLATE_EVENT_MouseWheel,
	PLATE_EVENT_MouseIn,
	PLATE_EVENT_MouseOut,
	PLATE_EVENT_DblClick,
	PLATE_EVENT_ContextMenu,
	PLATE_EVENT_Click,
	PLATE_EVENT_Pick,
	PLATE_EVENT_Paint,
	PLATE_EVENTS
};

struct TPLEvent_ {
	slim_int fType;
	TPLPlate fTarget;
	union {
		struct {
			slim_int fCode;
			slim_int fChar;
			slim_int fModifier;
			slim_pix fParamHolderPix;
		} Key;
		struct {
			slim_int fX;
			slim_int fY;
			slim_int fButton;
			slim_int fModifier;
			slim_int fDetail;
			slim_pix fParamHolderPix;
		} Mouse;
		struct {
			slim_int fX;
			slim_int fY;
			slim_int fModifier;
			slim_int fDelta;
			slim_int fDetail;
			slim_pix fParamHolderPix;
		} Wheel;
		struct {
			TRect fRect;
		} Paint;
	} u;
};
typedef struct TPLEvent_ TPLEvent;


/* -- class */

#define PLATE_CLASS_NUM_MAX		16

enum {
	PLATE_CLASSID_PLATE = 0,
	PLATE_CLASSID_NATIVE,
	PLATE_CLASSID_PANE,
	PLATE_CLASSID_SPLITTER,
	PLATE_CLASSID_BORDER,
	PLATE_CLASSID_SCROLLBAR,
	PLATE_CLASSID_CURSOR,
	PLATE_CLASSID_BUTTON,
	PLATE_CLASSID_CHECK,
	PLATE_CLASSID_TEXT,
	PLATE_CLASSID_LIST,
	PLATE_CLASSID_CHOICE,
	PLATE_CLASSID_FILESELECT,
	PLATE_CLASSIDS
};

enum {
	PLATE_CLASSTYPE_UNKNOWN = 0,
	PLATE_CLASSTYPE_PANE,
	PLATE_CLASSTYPE_COMPO,
	PLATE_CLASSTYPES
};

#define TPLGlobal_Class_GetById(global, id) ((global)->fClass[(id)])
#define TPL_Class_GetById(ctx, id) (((TPLGlobal *)(ctx)->fGlobal->fImplementation)->fClass[(id)])

typedef slim_int TPLClassId;
typedef struct TPLStyle_ TPLStyle;

struct TPLClassInterface_ {
	slim_bool (*fInitializeProc)(TPLPlate self);
	void (*fFinalizeProc)(TPLPlate self);
	void (*fDrawProc)(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane);
	void (*fShowProc)(TPLPlate self, slim_bool in_show);
	slim_bool (*fFocusProc)(TPLPlate self);
	slim_bool (*fBlurProc)(TPLPlate self);
	void (*fEnterControlProc)(TPLPlate self);
	void (*fLeaveControlProc)(TPLPlate self);
	void (*fMoveToProc)(TPLPlate self, slim_int in_x, slim_int in_y);
	void (*fResizeProc)(TPLPlate self, slim_int in_width, slim_int in_height);
	void (*fSetDisabledProc)(TPLPlate self, slim_bool in_disabled);
	slim_int (*fQueryUIGuidanceProc)(TPLPlate self);
	slim_int (*fQueryCursorProc)(TPLPlate self, slim_int in_x, slim_int in_y);
	slim_bool (*fSetControlInfoProc)(TPLPlate self, TAWSControlInfo *in_info);
	void (*fGetControlInfoProc)(TPLPlate self, TAWSControlInfo *out_info);
	slim_bool (*fSetControlValueProc)(TPLPlate self, TPageInputValue *in_value);
	slim_bool (*fGetControlValueProc)(TPLPlate self, TPageInputValue *out_value);
	slim_bool (*fHandleEventProc[PLATE_EVENTS])(TPLPlate self, TPLEvent *in_event);
};
typedef struct TPLClassInterface_ TPLClassInterface;

struct TPLClass_ {
	TPLClassId fSelf;
	TPLClassId fSuper;
	slim_int fContextSize;
	slim_int fType;
	slim_int fControlType;
	slim_int fDrawType;
	TPLStyle *fDefaultStyle;
	TPLClassInterface fInterface;
};
typedef struct TPLClass_ TPLClass;

/* -- pref */

typedef TPWSPrefSet TPLPrefSet;
typedef TPWSPref TPLPref;
typedef TPWSPrefFlag TPLPrefFlag;


/* -- context */

struct TPLGlobal_ {
	TBrowser *fBrowser;
	TAWSInterface fAWSInterface[SLIM_AWS_DEVICE_TYPES];
	TAWSEmbedInterface fAWSEmbedInterface[SLIM_AWS_DEVICE_TYPES];
	TPWSInterface *fPWSInterface[SLIM_AWS_DEVICE_TYPES];
	TPWSEmbedInterface *fPWSEmbedInterface[SLIM_AWS_DEVICE_TYPES];
	TPWSOffScreenInterface *fPWSOffScreenInterface[SLIM_AWS_DEVICE_TYPES];
	slim_int fClassNum;
	TPLClass *fClass[PLATE_CLASS_NUM_MAX];
	TPWSPref fPref;
	slim_bool (*fTextControlEnterProc)(TAWSControl in_control, slim_opaque in_arg);
	slim_bool (*fTextControlLeaveProc)(TAWSControl in_control, slim_opaque in_arg);
	slim_bool (*fFileSelectControlEnterProc)(TAWSControl in_control, slim_opaque in_arg);
	slim_bool (*fFileSelectControlLeaveProc)(TAWSControl in_control, slim_opaque in_arg);
	TString (*fFileSelectControlQueryNameProc)(TAWSControl in_control, TString in_fullpath, slim_opaque in_arg);
	void (*fNotifyEnterControlProc)(TAWSPane in_pane, TAWSControl in_control, slim_opaque in_arg);
	void (*fNotifyControlUpdateFocusProc)(TAWSWindow in_window, TAWSPane in_pane, TAWSControl in_control, slim_opaque in_arg);
	void (*fDrawTextToOffScreenProc)(TAWSPane in_pane, TWWWPixelMap *out_pixmap, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color, slim_int in_mode, TRect *in_clip_r);
	void (*fCalcDrawColorsProc)(TAWSControl in_control, TPWSDrawColors *out_colors, TPWSControlStatus *in_status, slim_opaque in_arg);
	slim_opaque fTextControlEnterArg;
	slim_opaque fTextControlLeaveArg;
	slim_opaque fFileSelectControlEnterArg;
	slim_opaque fFileSelectControlLeaveArg;
	slim_opaque fFileSelectControlQueryNameArg;
	slim_opaque fNotifyEnterControlArg;
	slim_opaque fNotifyControlUpdateFocusArg;
	slim_opaque fCalcDrawColorsArg;
	TPLSkinManager fSkinManager;
	TPLStyleManager fStyleManager;
	slim_bool fIsDefaultStyleApplied;
	slim_opaque fUserData;
	TPWSDrawColors fDrawColorsCookie;
};
typedef struct TPLGlobal_ TPLGlobal;

#define PLATE_CURSOR_HOTSPOT_ILLEGAL_POSITION (-1)

struct TPL_ {
	TPWSGlobalContext *fGlobal;
	TBrowserWindow *fBrowserWindow;
	TAWSDrawContext fDrawContext;
	slim_int fDrawContextLockCount;
	TPLPlate fRootPane;
	TPLPlate fFocusedTarget;				/* control and embedwindow */
	TPLPlate fFocusedPane;
	TPLPlate fSelectedPane;
	TPLPlate fCapturing;
	TPLPlate fPreCapturing;
	TPLPlate fCursor;
	TPLPlate fDropDownList;
	TPLPlate fMouseTargettingCompo;
	slim_bool fExclusiveMode;
	slim_int fCursorHotSpotX;
	slim_int fCursorHotSpotY;
	slim_bool fUseVirtualVisibleRect;
	TRect fVirtualVisibleRect;
	slim_bool fFollowOnMouseMove;
	slim_decimal_fixed_point fDrawMag;
	slim_int fMinScrollAmount;
	TRect fRootPaneClipRect;
	slim_bool fIgnoreDrawMag;
	TSpecList fDrawMagFontList;
	slim_opaque fUserData;
	TOpaqueList fScrollPane;
	TRect fInvalRects[PLATE_CONFIG_WINDOW_INVALRECT_NUM];
	slim_int fInvalRectsCount;
	TRect fTempInvalRects[PLATE_CONFIG_WINDOW_INVALRECT_NUM];
	slim_int fTempInvalRectsCount;
	slim_bool fOffScreenMode;
#ifdef SLIM_CONFIG_USE_OFFSCREEN
	TOpaqueList fOffScreens;
	TPixelMapOffScreenClass fOffScreenClass;
#endif
};
typedef struct TPL_ TPL;

#define PLATE_FLAG_NONE				0x0000
#define PLATE_FLAG_SHOW				0x0001
#define PLATE_FLAG_VISIBLE			0x0002
#define PLATE_FLAG_DISABLED			0x0004
#define PLATE_FLAG_DIRTY			0x0008

struct iTPLPlate_ {
	slim_int fType;
	TPLClass *fClass;
	struct TPL_	*fPL;
	/* flags */
	slim_int fFlag;
	/* hierarchy */
	slim_object fParent;
	/* position */
	slim_int fHoverLevel;
	/* box */
	TRect fBoundRect;
	TRect fContentRect;
	slim_int fInternalMargin[SLIM_STYLE_EDGES];
	slim_int fBorder[SLIM_STYLE_EDGES];
	slim_int fPadding[SLIM_STYLE_EDGES];
	slim_int fBorderStyle[SLIM_STYLE_EDGES];
	TRect fDirtyRect;
	/* color */
	TPWSContentColors fContentColors;
	/* appearance */
	slim_int fMode;
	/* event listener */
	TAWSEventListener fEventListener;
	/* aux data */
	slim_pix fPix;
	slim_object fNative;
	slim_object fUserData;
	slim_opaque fContext[1];			/* actually variable length */
};
typedef struct iTPLPlate_ iTPLPlate;

enum {
	PLATE_HOVERLEVEL_NONE = 0,
	PLATE_HOVERLEVEL_FRAMESELECTBORDER = 1,
	PLATE_HOVERLEVEL_DROPDOWN = 2,
	PLATE_HOVERLEVEL_DIALOG = 2,
	PLATE_HOVERLEVEL_CURSOR = 3,
	PLATE_HOVERLEVELS
};

/* -- frameset */

typedef slim_handle TFrameSetSchemaHandle;

#define	TFrameSetSchemaHandle_Locate(self)	((TFrameSetSchema*)slim_handle_locate(self))
#define	TFrameSetSchemaHandle_Unlocate(self)	slim_handle_unlocate(self)
#define	TFrameSetSchemaHandle_Lock(self)	((TFrameSetSchema*)slim_handle_lock(self))
#define	TFrameSetSchemaHandle_Unlock(self)	slim_handle_unlock(self)

#define	TFrameSetSchemaHandle_Delete(self)	slim_handle_free(self)

/* -- pane */

enum {
	PLATE_PANETYPE_NONE = 0,
	PLATE_PANETYPE_ROOT,
	PLATE_PANETYPE_FRAMESET,
	PLATE_PANETYPE_FRAME,
	PLATE_PANETYPE_IFRAME,
	PLATE_PANETYPE_EMBEDWIN,
	PLATE_PANETYPES
};


/* -- scrollbar */

typedef slim_bool (*PLScrollProc)(TPLPlate in_scrollbar, slim_opaque in_aux_data, slim_int in_position);

/* -- offscreen */

#ifdef SLIM_CONFIG_USE_OFFSCREEN

typedef slim_object TPLOffScreen;

struct iTPLOffScreen_ {
	TPL *fPL;
	slim_bool fEnabled;
	TOffScreen fData;
	TOpaqueList fFontCacheList;
};
typedef struct iTPLOffScreen_ iTPLOffScreen;

#define TPLOffScreen_Lock(self) ((iTPLOffScreen *)slim_handle_lock(self))
#define TPLOffScreen_Unlock(self) (slim_handle_unlock(self))
#define TPLOffScreen_Locate(self) ((iTPLOffScreen *)slim_handle_locate(self))
#define TPLOffScreen_Unlocate(self) (slim_handle_unlocate(self))

#endif


/* -- default colors */
#define PLATE_COMPO_COLOR_DEFAULT_BASE			SLIM_COLOR_RGB(198, 195, 198)
#define PLATE_COMPO_COLOR_DEFAULT_SHADOW		SLIM_COLOR_RGB(96, 96, 96)
#define PLATE_COMPO_COLOR_DEFAULT_HIGHLIGHT		SLIM_COLOR_RGB(223, 223, 223)
#define PLATE_COMPO_COLOR_DEFAULT_BORDER		SLIM_COLOR_RGB(170, 170, 170)
#define PLATE_COMPO_COLOR_DEFAULT_NORMAL_TEXT	SLIM_COLOR_RGB(0, 0, 0)
#define PLATE_COMPO_COLOR_DEFAULT_DISABLED_TEXT	SLIM_COLOR_RGB(160, 160, 160)
#define PLATE_COMPO_COLOR_DEFAULT_FOCUSED_TEXT	SLIM_COLOR_RGB(255, 255, 255)
#define PLATE_COMPO_COLOR_DEFAULT_SELECTED_TEXT	SLIM_COLOR_RGB(255, 255, 255)
#define PLATE_COMPO_COLOR_DEFAULT_NORMAL_TEXT_SHADOW	PLATE_COMPO_COLOR_DEFAULT_BASE
#define PLATE_COMPO_COLOR_DEFAULT_DISABLED_TEXT_SHADOW	PLATE_COMPO_COLOR_DEFAULT_BASE


/* -- skin manager */

enum {
	PLATE_SKIN_POSITION_NORTH_WEST = 0,
	PLATE_SKIN_POSITION_NORTH,
	PLATE_SKIN_POSITION_NORTH_EAST,
	PLATE_SKIN_POSITION_WEST,
	PLATE_SKIN_POSITION_EAST,
	PLATE_SKIN_POSITION_SOUTH_WEST,
	PLATE_SKIN_POSITION_SOUTH,
	PLATE_SKIN_POSITION_SOUTH_EAST,
	PLATE_SKIN_POSITION_CENTER,
	PLATE_SKIN_POSITION_WHOLE,
	PLATE_SKIN_POSITION_SKINWHOLE,
	PLATE_SKIN_POSITIONS 
};


/* -- skin */

enum {
	PLATE_SKIN_TYPE_NORMAL = 0,
	PLATE_SKIN_TYPE_SEPARATE,
	PLATE_SKIN_TYPE_TILE,
	PLATE_SKIN_TYPE_STRETCH,
	PLATE_SKIN_TYPE_CENTER,
	PLATE_SKIN_TYPES
};

/* -- cursor hotspot */

struct iTPLCursor_HotSpotInfo_ {
	slim_int fX;
	slim_int fY;
};
typedef struct iTPLCursor_HotSpotInfo_ iTPLCursor_HotSpotInfo;
typedef slim_handle TPLCursor_HotSpotInfo;

#define TPLCursor_HotSpotInfo_New() ((TPLCursor_HotSpotInfo)slim_handle_alloc(sizeof(iTPLCursor_HotSpotInfo)))
#define TPLCursor_HotSpotInfo_Delete(self) ((void)(slim_handle_free((TPLCursor_HotSpotInfo)(self))))
#define TPLCursor_HotSpotInfo_Locate(self) ((iTPLCursor_HotSpotInfo *)slim_handle_locate((TPLCursor_HotSpotInfo)(self)))
#define TPLCursor_HotSpotInfo_Unlocate(self) ((void)slim_handle_unlocate((TPLCursor_HotSpotInfo)(self)))

/* plate */
#define TPLPlate_Lock(self) ((iTPLPlate *)slim_handle_lock(self))
#define TPLPlate_Unlock(self) (slim_handle_unlock(self))
#define TPLPlate_Locate(self) ((iTPLPlate *)slim_handle_locate(self))
#define TPLPlate_Unlocate(self) (slim_handle_unlocate(self))

/* -- private macro for speedup */

/* from plcontext.c */
#define TPL_GetSelectedPane(self) ((TPLPlate)((self)->fSelectedPane))
/* from plgraph.c */
#define TPLPlate_DrawPixelMap(self, in_dc, in_pixmap, in_r) ((void)TPLPlate_BitBlt((self), (in_dc), (in_pixmap), (in_r), 0, 0, -1))
#define TPLPlate_DrawPixelMapXY(self, in_dc, in_pixmap, in_r, in_x, in_y, in_skin_type) ((void)TPLPlate_BitBlt((self), (in_dc), (in_pixmap), (in_r), (in_x), (in_y), (in_skin_type)))
/* from plplate.c */
#define TPLPlate_GetClassId(self) ((TPLClassId)(((TPLClass*)slim_handle_peek_ptr(((TPLPlate)(self)), SLIM_OFFSETOF(iTPLPlate, fClass)))->fSelf))
#define TPLPlate_IsClassId(self, in_id) ((slim_bool)(TPLPlate_GetClassId((self)) == (in_id)))
#define TPLPlate_IsNative(self) ((slim_bool)(((slim_object)slim_handle_peek_opaque(((TPLPlate)(self)), SLIM_OFFSETOF(iTPLPlate, fNative))) != slim_nil))
#define TPLPlate_GetNative(self) ((slim_opaque)((slim_object)slim_handle_peek_opaque(((TPLPlate)(self)), SLIM_OFFSETOF(iTPLPlate, fNative))))
#define TPLPlate_IsPane(self) ((slim_bool)(TPLPlate_FastGetClassType(self) == PLATE_CLASSTYPE_PANE))
#define TPLPlate_IsCompo(self) ((slim_bool)(TPLPlate_FastGetClassType(self) == PLATE_CLASSTYPE_COMPO))

#define TPL_IsEnableDrawMag(self) ((self)->fDrawMag != SLIM_DECIMAL_FIXED_POINT_DENOM(1))
#define TPL_IgnoreDrawMag(self) ((self)->fIgnoreDrawMag)

/* inline for performance */
#ifdef SLIM_CONFIG_INLINE_TPLPlate_GetPL
#define TPLPlate_GetPL(p) ((TPL*)(slim_handle_peek_ptr(((TPLPlate)(p)), SLIM_OFFSETOF(iTPLPlate, fPL))))
#endif


SLIM_END_C_LINKAGE

#endif
