/*
	brwfocus.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_NF_BROWSER_FOCUS_H
#define SLIM_NF_BROWSER_FOCUS_H

#include <slim/libwww.h>

SLIM_BEGIN_C_LINKAGE


enum {
	SLIM_NF_BRFOCUS_TYPE_SEARCH_2WAY,
	SLIM_NF_BRFOCUS_TYPE_SEARCH_4WAY,
	SLIM_NF_BRFOCUS_TYPE_SEARCH_DESKTOP,
	SLIM_NF_BRFOCUS_TYPE_JUMP,
	SLIM_NF_BRFOCUS_TYPE_SCROLL,
	SLIM_NF_BRFOCUS_TYPE_SCROLL_DESKTOP,
	SLIM_NF_BRFOCUS_TYPES,

	SLIM_NF_BRFOCUS_TYPE_CUSTOM = 100
};

enum {
	SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL,
	SLIM_NF_BRFOCUS_SCROLL_UNIT_PERCENT,
	SLIM_NF_BRFOCUS_SCROLL_UNITS
};

enum {
	SLIM_NF_BRFOCUS_COORDINATE_X = 0,
	SLIM_NF_BRFOCUS_COORDINATE_Y,
	SLIM_NF_BRFOCUS_COORDINATES
};

#define SLIM_NF_BRFOCUS_FLAG_ALT_LIST		0x00000001
#define SLIM_NF_BRFOCUS_FLAG_CYCLIC			0x00000002
#define SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR		0x00000004
#define SLIM_NF_BRFOCUS_FLAG_ENTER_CONTROL	0x00000008
#define SLIM_NF_BRFOCUS_FLAG_WINDOW_VIEW	0x00000010
#define SLIM_NF_BRFOCUS_FLAG_NO_HSCROLL		0x00000020
#define SLIM_NF_BRFOCUS_FLAG_DRAW_COLUMN_RECT 0x00000040

#define SLIM_NF_BRFOCUS_STATEFLAG_UP_NOSCROLL		0x00000001
#define SLIM_NF_BRFOCUS_STATEFLAG_RIGHT_NOSCROLL	0x00000002
#define SLIM_NF_BRFOCUS_STATEFLAG_DOWN_NOSCROLL		0x00000004
#define SLIM_NF_BRFOCUS_STATEFLAG_LEFT_NOSCROLL		0x00000008
#define SLIM_NF_BRFOCUS_STATEFLAG_FORWARD_NOSCROLL	0x00000010
#define SLIM_NF_BRFOCUS_STATEFLAG_BACKWARD_NOSCROLL	0x00000020
#define SLIM_NF_BRFOCUS_STATEFLAG_JUMP				0x00000040

struct TFocusHandler_;
struct TFocusHandler_ {
	TBrowser *fBrowser;
	slim_pix (*fCustomFocusHandlerProc)(struct TFocusHandler_ *in_handler, TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane);
	slim_int fType;
	slim_int fFlag;
	slim_int fStateFlag;
	slim_int fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATES];
	slim_int fBasicScrollUnit[SLIM_NF_BRFOCUS_COORDINATES];
	slim_int fAdjustScrollAmount[SLIM_NF_BRFOCUS_COORDINATES];
	slim_int fAdjustScrollUnit[SLIM_NF_BRFOCUS_COORDINATES];
};
typedef struct TFocusHandler_ TFocusHandler;


/* API */
#define TFocusHandler_SetHandlerType(self,in_type)		((self)->fType = (in_type))
#define TFocusHandler_HandlerType(self)					((self)->fType)
#define TFocusHandler_SetHandlerFlag(self,in_flag)		((self)->fFlag = (in_flag))
#define TFocusHandler_HandlerFlag(self)					((self)->fFlag)
#define TFocusHandler_SetUseAltList(self,in_alt)		((self)->fFlag = (in_alt) ? ((self)->fFlag | SLIM_NF_BRFOCUS_FLAG_ALT_LIST) : ((self)->fFlag & ~SLIM_NF_BRFOCUS_FLAG_ALT_LIST))
#define TFocusHandler_UseAltList(self)					(((self)->fFlag & SLIM_NF_BRFOCUS_FLAG_ALT_LIST) ? slim_true : slim_false)
#define TFocusHandler_SetCyclic(self,in_cyclic)			((self)->fFlag = (in_cyclic) ? ((self)->fFlag | SLIM_NF_BRFOCUS_FLAG_CYCLIC) : ((self)->fFlag & ~SLIM_NF_BRFOCUS_FLAG_CYCLIC))
#define TFocusHandler_Cyclic(self)						(((self)->fFlag & SLIM_NF_BRFOCUS_FLAG_CYCLIC) ? slim_true : slim_false)
#define TFocusHandler_SetAutoClear(self,in_clear)		((self)->fFlag = (in_clear) ? ((self)->fFlag | SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR) : ((self)->fFlag & ~SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR))
#define TFocusHandler_AutoClear(self)					(((self)->fFlag & SLIM_NF_BRFOCUS_FLAG_AUTO_CLEAR) ? slim_true : slim_false)
#define TFocusHandler_SetEnterControl(self,in_enter)	((self)->fFlag = (in_enter) ? ((self)->fFlag | SLIM_NF_BRFOCUS_FLAG_ENTER_CONTROL) : ((self)->fFlag & ~SLIM_NF_BRFOCUS_FLAG_ENTER_CONTROL))
#define TFocusHandler_EnterControl(self)				(((self)->fFlag & SLIM_NF_BRFOCUS_FLAG_ENTER_CONTROL) ? slim_true : slim_false)
#define TFocusHandler_SetWindowView(self,in_keep)		((self)->fFlag = (in_keep) ? ((self)->fFlag | SLIM_NF_BRFOCUS_FLAG_WINDOW_VIEW) : ((self)->fFlag & ~SLIM_NF_BRFOCUS_FLAG_WINDOW_VIEW))
#define TFocusHandler_WindowView(self)					(((self)->fFlag & SLIM_NF_BRFOCUS_FLAG_WINDOW_VIEW) ? slim_true : slim_false)
#define TFocusHandler_SetNoHScroll(self,in_noh)			((self)->fFlag = (in_noh) ? ((self)->fFlag | SLIM_NF_BRFOCUS_FLAG_NO_HSCROLL) : ((self)->fFlag & ~SLIM_NF_BRFOCUS_FLAG_NO_HSCROLL))
#define TFocusHandler_NoHScroll(self)					(((self)->fFlag & SLIM_NF_BRFOCUS_FLAG_NO_HSCROLL) ? slim_true : slim_false)

#define TFocusHandler_SetXBasicScrollAmount(self, in_value, in_unit)	(TFocusHandler_SetBasicScrollAmount((self), SLIM_NF_BRFOCUS_COORDINATE_X, (in_value), (in_unit)))
#define TFocusHandler_SetYBasicScrollAmount(self, in_value, in_unit)	(TFocusHandler_SetBasicScrollAmount((self), SLIM_NF_BRFOCUS_COORDINATE_Y, (in_value), (in_unit)))
#define TFocusHandler_XBasicScrollAmount(self, out_unit)				(TFocusHandler_BasicScrollAmount((self), SLIM_NF_BRFOCUS_COORDINATE_X, (out_unit)))
#define TFocusHandler_YBasicScrollAmount(self, out_unit)				(TFocusHandler_BasicScrollAmount((self), SLIM_NF_BRFOCUS_COORDINATE_Y, (out_unit)))
#define TFocusHandler_SetXAdjustScrollAmount(self, in_value, in_unit)	(TFocusHandler_SetAdjustScrollAmount((self), SLIM_NF_BRFOCUS_COORDINATE_X, (in_value), (in_unit)))
#define TFocusHandler_SetYAdjustScrollAmount(self, in_value, in_unit)	(TFocusHandler_SetAdjustScrollAmount((self), SLIM_NF_BRFOCUS_COORDINATE_Y, (in_value), (in_unit)))
#define TFocusHandler_XAdjustScrollAmount(self, out_unit)				(TFocusHandler_AdjustScrollAmount((self), SLIM_NF_BRFOCUS_COORDINATE_X, (out_unit)))
#define TFocusHandler_YAdjustScrollAmount(self, out_unit)				(TFocusHandler_AdjustScrollAmount((self), SLIM_NF_BRFOCUS_COORDINATE_Y, (out_unit)))

SLIM_END_C_LINKAGE
#endif
