/*
	brwptr.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/** 
 * @file  brwptr.h
 */

#include <slim/libwww.h>

#ifndef SLIM_NF_BROWSER_POINTER_BRWPTR_H
#define SLIM_NF_BROWSER_POINTER_BRWPTR_H

SLIM_BEGIN_C_LINKAGE

extern SLIM_ROM slim_byte cSlim_PointerHandler_LCPRM_BROWSER;
extern SLIM_ROM slim_byte cSlim_PointerHandler_LCPRM_WINDOW;

#define SLIM_VP_CURSOR_SPEED_CHANGE_STEP (10)

typedef struct TPointerHandler_ TPointerHandler;

typedef void (*TPointerHandlerWindowNotifyPointerStatesProc)(TPointerHandler *self, TBrowserWindow *in_pane, slim_int in_x, slim_int in_y, slim_int in_modifire, slim_int in_shape, slim_int in_state);
typedef void (*TPointerHandlerGetPaneGeometoryProc)(TPointerHandler *self, TBrowserPane *in_pane, TRect *out_rect);
typedef slim_bool (*TPointerHandlerIsPaneViewableProc)(TPointerHandler *self, TBrowserPane *in_pane);
typedef slim_bool (*TPointerHandlerWindowSetTimerProc)(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_timeout, slim_opaque in_arg);
typedef void (*TPointerHandlerWindowDoActionProc)(TPointerHandler *self, TBrowserWindow *in_window);

enum {
	SLIM_CURSOR_SHAPE_VP_CONTEXT_MENU = SLIM_CURSOR_SHAPE_USER_START,
	SLIM_CURSOR_SHAPE_VP_DRAG,
	SLIM_CURSOR_SHAPE_VP_DRAGGING_DEFAULT,
	SLIM_CURSOR_SHAPE_VP_DRAG_TEXT,
	SLIM_CURSOR_SHAPE_VP_DRAGGING_TEXT,
	SLIM_CURSOR_SHAPE_VP_DRAG_VERTICAL_TEXT,
	SLIM_CURSOR_SHAPE_VP_DRAGGING_VERTICAL_TEXT,
	SLIM_CURSOR_SHAPE_VP_LOADING,
	SLIM_CURSOR_SHAPE_VP_TEXTBOX,
	SLIM_CUROSR_SHAPE_VP_END
};

enum {
	SLIM_POINTER_HANDLER_FOCUSASSIST_RANGE_UPDOWNMOVE = 0,
	SLIM_POINTER_HANDLER_FOCUSASSIST_RANGE_SIDEMOVE,
	SLIM_POINTER_HANDLER_FOCUSASSIST_RANGE_SKEWMOVE,
	SLIM_POINTER_HANDLER_FOCUSASSIST_LARGE_RANGE_UPDOWNMOVE,
	SLIM_POINTER_HANDLER_FOCUSASSIST_LARGE_RANGE_SIDEMOVE,
	SLIM_POINTER_HANDLER_FOCUSASSIST_LARGE_RANGE_SKEWMOVE,
	SLIM_POINTER_HANDLER_FOCUSASSISTS
};

enum {
	SLIM_POINTER_HANDLER_STATE_NORMAL = 0,
	SLIM_POINTER_HANDLER_STATE_CONTEXT_MENU,
	SLIM_POINTER_HANDLER_STATE_DRAG_WAIT,
	SLIM_POINTER_HANDLER_STATE_DRAGGING,
	SLIM_POINTER_HANDLER_STATES
};

enum {
	SLIM_POINTER_HANDLER_DRAGTYPE_NONE = -1,
	SLIM_POINTER_HANDLER_DRAGTYPE_DEFAULT = 0,
	SLIM_POINTER_HANDLER_DRAGTYPE_DRAG,
	SLIM_POINTER_HANDLER_DRAGTYPE_TEXTSELECT,
	SLIM_POINTER_HANDLER_DRAGTYPES
};

enum {
	SLIM_POINTER_HANDLER_FRAMESET_MODE_SFO = 0,
	SLIM_POINTER_HANDLER_FRAMESET_MODE_SELECT_FOCUS,
	SLIM_POINTER_HANDLER_FRAMESET_MODE_AUTO_FOCUS,
	SLIM_POINTER_HANDLER_FRAMESET_MODES
};

enum {
	SLIM_POINTER_HANDLER_BEHAVIOR_VER_1_0 = 0,
	SLIM_POINTER_HANDLER_BEHAVIOR_VER_1_1,
	SLIM_POINTER_HANDLER_BEHAVIORS
};

struct TPointerHandlerPref_ {
	slim_int fBehaviorVersion;

	slim_int fDblClickTimeout;
	slim_int fOpenContextmenuTime;
	slim_int fPressAndHoldTime;
	slim_int fClickThreshold;
	slim_int fDenominatorPageScroll;
	slim_int fDistance;
	slim_int fCursorSpeed[SLIM_VP_CURSOR_SPEED_CHANGE_STEP];
	slim_int fSpeedUpTime[SLIM_VP_CURSOR_SPEED_CHANGE_STEP];
	slim_int fMaxDisp;
	slim_int fOneClickTimer;
	slim_int fFirstSetTimer;
	slim_int fSecondSetTimer;
	slim_int fMouseSize;
	slim_int fMagneticAreaHeight;
	slim_int fMagneticAreaWidth;
	slim_int fMagneticAreaSideMoveHeight;
	slim_int fMagneticAreaSideMoveWidth;
	slim_int fMagneticAreaSkewMoveHeight;
	slim_int fMagneticAreaSkewMoveWidth;
	slim_int fMagneticAreaOnAnchorHeight;
	slim_int fMagneticAreaOnAnchorWidth;
	slim_int fMagneticAreaOnAnchorSideMoveHeight;
	slim_int fMagneticAreaOnAnchorSideMoveWidth;
	slim_int fMagneticAreaOnAnchorSkewMoveHeight;
	slim_int fMagneticAreaOnAnchorSkewMoveWidth;
	slim_int fMagneticLongTarget;
	slim_int fMagneticLongTargetMove;
	slim_int fFocusedAreaLength;

	slim_int fFrameSetMode;
};
typedef struct TPointerHandlerPref_ TPointerHandlerPref;

struct TPointerHandlerPrefSet_ {
	TPointerHandlerPref fPref;
};
typedef struct TPointerHandlerPrefSet_ TPointerHandlerPrefSet;

#define TPointerHandlerSetPref_Set(self, name, val) ((self)->fPref.name = (val))

struct TPointerHandler_ {
	TBrowser *fBrowser;
	TPointerHandlerPref fPref;
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	TUIEventHandler *fUIEventHandler;
#endif
	TPointerHandlerWindowNotifyPointerStatesProc fWindowNotifyPointerStatesProc;
	TPointerHandlerWindowSetTimerProc fWindowSetTimerProc;
	slim_opaque fSetTimerArg;
	TPointerHandlerGetPaneGeometoryProc	fGetPaneGeometoryProc;
	TPointerHandlerIsPaneViewableProc fIsPaneViewableProc;
	BrowserWindow_InitProc fBackUpWindowInitProc;
	BrowserWindow_TidyProc fBackUpWindowTidyProc;
	BrowserWindow_InitProc fBackUpViewerWindowInitProc;
	BrowserWindow_TidyProc fBackUpViewerWindowTidyProc;
	void (*fBackUpSetCursorProc)(TAWSWindow in_window, TAWSPane in_pane, TAWSCursorInfo *in_info);
	slim_int (*fBackUpGetCursorContextShapeProc)(TPageEditor *self, slim_pix in_element_pix, slim_pix in_box_pix, TAWSEvent *in_aws_event, TPageEvent *in_page_event);
};

SLIM_API slim_bool TPointerHandler_Initialize(TPointerHandler *self, TBrowser *in_browser);
SLIM_API void TPointerHandler_Finalize(TPointerHandler *self);

#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
SLIM_API void TPointerHandler_SetUIEventHandler(TPointerHandler *self, TUIEventHandler *in_uievent_handler);
#endif
SLIM_API void TPointerHandler_SetWindowNotifyPointerStatesProc(TPointerHandler *self, TPointerHandlerWindowNotifyPointerStatesProc in_proc);
SLIM_API void TPointerHandler_SetGetPaneGeometoryProc(TPointerHandler *self, TPointerHandlerGetPaneGeometoryProc in_proc);
SLIM_API void TPointerHandler_WindowMoveCursorTo(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y);
SLIM_API void TPointerHandler_WindowOnTimer(TPointerHandler *self, TBrowserWindow *in_window);
SLIM_API void TPointerHandler_SetWindowSetTimerProc(TPointerHandler *self, TPointerHandlerWindowSetTimerProc in_proc, slim_opaque in_timer_arg);
SLIM_API slim_bool TPointerHandler_GetPointerStates(TPointerHandler *self, TBrowserWindow *in_window, slim_int *out_x, slim_int *out_y, slim_int *out_mod, slim_int *out_state);
SLIM_API void TPointerHandler_SetPointerMode(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_mode);
SLIM_API void TPointerHandler_SetMouseDragMode(TPointerHandler *self, TBrowserWindow *in_window, slim_bool in_enter);
SLIM_API void TPointerHandler_SetVPDragMode(TPointerHandler *self, TBrowserWindow *in_window, slim_bool in_enter);
SLIM_API void TPointerHandler_SetVPTextSelectMode(TPointerHandler *self, TBrowserWindow *in_window, slim_bool in_enter);
SLIM_API void TPointerHandler_SetPointerPressAndHoldType(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_type);
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
SLIM_API slim_bool TPointerHandler_HandleUIEvent(TPointerHandler *self, TUIEvent *in_event);
#endif
SLIM_API slim_bool TPointerHandler_WindowHandleKeyEvent(TPointerHandler *self, TBrowserWindow *brwin, TBrowserPane *pane, slim_int keyevent, slim_int keycode);
SLIM_API void TPointerHandler_WindowGetUIGuidanceInfo(TPointerHandler *self, TBrowserWindow *in_window, slim_int *out_guidance);
SLIM_API void TPointerHandler_WindowClearState(TPointerHandler *self, TBrowserWindow *in_window);

SLIM_API slim_bool TPointerHandler_WindowFindNearlyTarget(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane **out_pane, slim_pix *out_pix);
SLIM_API slim_bool TPointerHandler_WindowSetFocusToNearlyTarget(TPointerHandler *self, TBrowserWindow *in_window);
SLIM_API slim_bool TPointerHandler_WindowMoveCursorToNearlyFocusedTarget(TPointerHandler *self, TBrowserWindow *in_window);
SLIM_API slim_bool TPointerHandler_CanSetContextmenuMode(TPointerHandler *self, TBrowserWindow *in_window);
SLIM_API void TPointerHandler_SetContextmenuTimer(TPointerHandler *self, TBrowserWindow *in_window);
SLIM_API void TPointerHandler_SetCursorAcceleration(TPointerHandler *self, slim_int in_dist, slim_int in_ratio);
SLIM_API void TPointerHandler_SetEnableContextMenuTimer(TPointerHandler *self, slim_int in_time);
SLIM_API void TPointerHandler_SetFramesetOperationMode(TPointerHandler *self, slim_int in_set);
SLIM_API void TPointerHandler_SetFocusAssistRange(TPointerHandler *self, slim_int in_type, slim_int in_w, slim_int in_h);
SLIM_API void TPointerHandler_SetFindTargetRange(TPointerHandler *self, slim_int in_range);

/*
 * TBrowser_VirtualPointer API
 */

SLIM_API slim_bool TBrowser_VirtualPointer_Initialize(TBrowser *self);
SLIM_API void TBrowser_VirtualPointer_Finalize(TBrowser *self);

SLIM_API TPointerHandler * TBrowser_VirtualPointer_PointerHandler(TBrowser *self);

SLIM_END_C_LINKAGE

#endif /* SLIM_NF_BROWSER_POINTER_BRWPTR_H */
