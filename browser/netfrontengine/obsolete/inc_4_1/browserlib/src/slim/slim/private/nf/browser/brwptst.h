
/*
	brwptst.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/** 
 * @file  brwptst.h
 */

#ifndef SLIM_NF_BROWSER_POINTER_BRWPTST_H
#define SLIM_NF_BROWSER_POINTER_BRWPTST_H

SLIM_BEGIN_C_LINKAGE


struct TVPState_ {
	slim_int fNextState;
	void (*fDoProc)(TPointerHandler *in_handler, TBrowserWindow *in_window);
};
typedef struct TVPState_ TVPState;

extern SLIM_ROM TVPState cSlim_PointerHandler_StateTable_ver_1_0[][19];
extern SLIM_ROM TVPState cSlim_PointerHandler_StateTable_ver_1_1[][19];
enum {
	VP_EVENT_ENTER_DOWN = 0,
	VP_EVENT_ENTER_UP_DBLCLICKTIME_IN_DIST_IN,
	VP_EVENT_ENTER_UP_DBLCLICKTIME_IN_DIST_OUT,
	VP_EVENT_ENTER_UP_DBLCLICKTIME_OUT_DIST_IN,
	VP_EVENT_ENTER_UP_DBLCLICKTIME_OUT_DIST_OUT,
	VP_EVENT_ENTER_UP_DBLCLICKTIME_IN_DIST_IN_TEXT_SELECTED,
	VP_EVENT_ENTER_UP_DBLCLICKTIME_IN_DIST_OUT_TEXT_SELECTED,
	VP_EVENT_ENTER_UP_DBLCLICKTIME_OUT_DIST_IN_TEXT_SELECTED,
	VP_EVENT_ENTER_UP_DBLCLICKTIME_OUT_DIST_OUT_TEXT_SELECTED,
	VP_EVENT_SETTIMER,
	VP_EVENT_4WAY_PRESS_UP,
	VP_EVENT_4WAY_PRESS_DOWN,
	VP_EVENT_4WAY_PRESS_RIGHT,
	VP_EVENT_4WAY_PRESS_LEFT,
	VP_EVENT_4WAY_RELEASE_UP,
	VP_EVENT_4WAY_RELEASE_DOWN,
	VP_EVENT_4WAY_RELEASE_RIGHT,
	VP_EVENT_4WAY_RELEASE_LEFT,
	VP_EVENT_NONE,
	VP_EVENTS
};

enum {
	VP_STATE_STOP = 0,
	VP_STATE_MOVE_UP_COUNT1,
	VP_STATE_MOVE_UP_COUNT2,
	VP_STATE_MOVE_UP_COUNT3,
	VP_STATE_MOVE_DOWN_COUNT1,
	VP_STATE_MOVE_DOWN_COUNT2,
	VP_STATE_MOVE_DOWN_COUNT3,
	VP_STATE_MOVE_RIGHT_COUNT1,
	VP_STATE_MOVE_RIGHT_COUNT2,
	VP_STATE_MOVE_RIGHT_COUNT3,
	VP_STATE_MOVE_LEFT_COUNT1,
	VP_STATE_MOVE_LEFT_COUNT2,
	VP_STATE_MOVE_LEFT_COUNT3,
	VP_STATE_MOVE_UPPERRIGHT_COUNT1,
	VP_STATE_MOVE_UPPERRIGHT_COUNT2,
	VP_STATE_MOVE_UPPERRIGHT_COUNT3,
	VP_STATE_MOVE_UPPERLEFT_COUNT1,
	VP_STATE_MOVE_UPPERLEFT_COUNT2,
	VP_STATE_MOVE_UPPERLEFT_COUNT3,
	VP_STATE_MOVE_LOWERRIGHT_COUNT1,
	VP_STATE_MOVE_LOWERRIGHT_COUNT2,
	VP_STATE_MOVE_LOWERRIGHT_COUNT3,
	VP_STATE_MOVE_LOWERLEFT_COUNT1,
	VP_STATE_MOVE_LOWERLEFT_COUNT2,
	VP_STATE_MOVE_LOWERLEFT_COUNT3,
	VP_STATE_NORMAL_KEYDOWN_COUNT1,
	VP_STATE_NORMAL_KEYDOWN_COUNT2,
	VP_STATE_NORMAL_KEYDOWN_COUNT3,
	VP_STATE_NORMAL_KEYUP_COUNT1,
	VP_STATE_NORMAL_KEYUP_COUNT2,
	VP_STATE_NORMAL_KEYUP_COUNT3,
	VP_STATE_CONTEXT_KEYDOWN_COUNT1,
	VP_STATE_CONTEXT_KEYDOWN_COUNT2,
	VP_STATE_CONTEXT_KEYDOWN_COUNT3,
	VP_STATE_CONTEXT_KEYUP_COUNT1,
	VP_STATE_CONTEXT_KEYUP_COUNT2,
	VP_STATE_CONTEXT_KEYUP_COUNT3,
	VP_STATE_CONTEXT_WAITTING,
	VP_STATE_CONTEXT_OPNE_MENU,
	VP_STATE_DRAG_KEYDOWN_DRAG,
	VP_STATE_DRAG_KD_DRAG_UP,
	VP_STATE_DRAG_KD_DRAG_DOWN,
	VP_STATE_DRAG_KD_DRAG_RIGHT,
	VP_STATE_DRAG_KD_DRAG_LEFT,
	VP_STATE_DRAG_KD_DRAG_UPR,
	VP_STATE_DRAG_KD_DRAG_UPL,
	VP_STATE_DRAG_KD_DRAG_LOWR,
	VP_STATE_DRAG_KD_DRAG_LOWL,
	VP_STATE_DRAG_KEYDOWN_DRAGGING,
	VP_STATE_DRAG_KD_DRAGGING_UP,
	VP_STATE_DRAG_KD_DRAGGING_DOWN,
	VP_STATE_DRAG_KD_DRAGGING_RIGHT,
	VP_STATE_DRAG_KD_DRAGGING_LEFT,
	VP_STATE_DRAG_KD_DRAGGING_UPR,
	VP_STATE_DRAG_KD_DRAGGING_UPL,
	VP_STATE_DRAG_KD_DRAGGING_LOWR,
	VP_STATE_DRAG_KD_DRAGGING_LOWL,
	VP_STATE_DRAG_KEYDOWN_DRAGEND,
	VP_STATE_DRAG_KD_DRAGEND_UP,
	VP_STATE_DRAG_KD_DRAGEND_DOWN,
	VP_STATE_DRAG_KD_DRAGEND_RIGHT,
	VP_STATE_DRAG_KD_DRAGEND_LEFT,
	VP_STATE_DRAG_KD_DRAGEND_UPR,
	VP_STATE_DRAG_KD_DRAGEND_UPL,
	VP_STATE_DRAG_KD_DRAGEND_LOWR,
	VP_STATE_DRAG_KD_DRAGEND_LOWL,
	VP_STATE_DRAG_KEYUP_DRAG,
	VP_STATE_DRAG_KU_DRAG_UP,
	VP_STATE_DRAG_KU_DRAG_DOWN,
	VP_STATE_DRAG_KU_DRAG_RIGHT,
	VP_STATE_DRAG_KU_DRAG_LEFT,
	VP_STATE_DRAG_KU_DRAG_UPR,
	VP_STATE_DRAG_KU_DRAG_UPL,
	VP_STATE_DRAG_KU_DRAG_LOWR,
	VP_STATE_DRAG_KU_DRAG_LOWL,
	VP_STATE_DRAG_KEYUP_DRAGGING,
	VP_STATE_DRAG_KU_DRAGGING_UP,
	VP_STATE_DRAG_KU_DRAGGING_DOWN,
	VP_STATE_DRAG_KU_DRAGGING_RIGHT,
	VP_STATE_DRAG_KU_DRAGGING_LEFT,
	VP_STATE_DRAG_KU_DRAGGING_UPR,
	VP_STATE_DRAG_KU_DRAGGING_UPL,
	VP_STATE_DRAG_KU_DRAGGING_LOWR,
	VP_STATE_DRAG_KU_DRAGGING_LOWL,
	VP_STATE_DRAG_KEYUP_DRAGEND,
	VP_STATE_DRAG_KU_DRAGEND_UP,
	VP_STATE_DRAG_KU_DRAGEND_DOWN,
	VP_STATE_DRAG_KU_DRAGEND_RIGHT,
	VP_STATE_DRAG_KU_DRAGEND_LEFT,
	VP_STATE_DRAG_KU_DRAGEND_UPR,
	VP_STATE_DRAG_KU_DRAGEND_UPL,
	VP_STATE_DRAG_KU_DRAGEND_LOWR,
	VP_STATE_DRAG_KU_DRAGEND_LOWL,
	VP_STATE_CONTINUING,
	VP_STATES/*,*/
#ifdef STB_PATCHES_131
	/* Illegal comma above commented because some compiler treat it as an error */
#endif
};

/* local parameter */
slim_bool TBrowser_VPState_Initialize(TBrowser *self);
void TBrowser_VPState_Finalize(TBrowser *self);
/* state table */
void TPointerHandler_GetPointerActionProcAtKeyEvent(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_keyevent, TPointerHandlerWindowDoActionProc *out_proc);
/* state clear */
void TPointerHandler_WindowClearVPState(TPointerHandler *self, TBrowserWindow *in_window);
/* state check */
void TPointerHandler_GetStatePointerMode(TPointerHandler *self, TBrowserWindow *in_window, slim_int *out_state);
void TPointerHandler_WindowSetStateDragMode(TPointerHandler *self, TBrowserWindow *in_window);
void TPointerHandler_WindowSetStateNormalMode(TPointerHandler *self, TBrowserWindow *in_window);
/* comon */
void TPointerHandler_WindowPointerMoveProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
void TPointerHandler_WindowMouseMoveTimerProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
void TPointerHandler_WindowSetTimerPressAndHoldProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
/* normal mode */
void TPointerHandler_WindowPointerStopProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
void TPointerHandler_WindowMouseDownAndUpProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
void TPointerHandler_WindowMouseClickProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
void TPointerHandler_WindowMouseDblClickProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
void TPointerHandler_WindowMouseTriClickProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
/* contextmenu mode */
void TPointerHandler_WindowContextModeFirstDblClickProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
void TPointerHandler_WindowContextModeSecndDblClickProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
void TPointerHandler_WindowContextModeTriClickProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
void TPointerHandler_SetContextmenuModeProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
void TPointerHandler_WindowOpenContextmenuTimerProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
void TPointerHandler_WindowOpenContextmenuProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
/* drag mode */
void TPointerHandler_WindowMouseDownProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
void TPointerHandler_WindowMouseUpForInheriteModeProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
void TPointerHandler_WindowMouseUpToNormalModeProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
void TPointerHandler_SetModeNormalToDragProc(TPointerHandler *in_handler, TBrowserWindow *in_window);
void TPointerHandler_SetModeDragToNormalProc(TPointerHandler *in_handler, TBrowserWindow *in_window);

SLIM_END_C_LINKAGE
#endif /* SLIM_NF_BROWSER_POINTER_BRWPTST_H */
