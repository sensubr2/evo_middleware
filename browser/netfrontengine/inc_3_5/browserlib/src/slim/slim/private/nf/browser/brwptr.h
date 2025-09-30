/*
	brwptr.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/** 
 * @file  brwptr.h
 */

#ifndef SLIM_NF_BROWSER_POINTER_BRWPTR_H_PRIVATE
#define SLIM_NF_BROWSER_POINTER_BRWPTR_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#define SLIM_VP_DISTANCE (5)
#define SLIM_VP_BASE_LENGTH_FOR_MAX_SPEED (240)
#define SLIM_VP_MAX_SPEED_RATIO (100)
#define SLIM_VP_OPEN_CONTEXTMENU_TIME (1000) 

enum {
	SLIM_VP_MODE_NORMAL = 0,
	SLIM_VP_MODE_CONTEXTMENU,
	SLIM_VP_MODE_DRAG,
	SLIM_VP_MODE_DRAGGING,
	SLIM_VP_MODE_DRAGEND,
	SLIM_VP_MODES
};

enum {
	SLIM_VP_VK_FLAG_UP = 0x01,
	SLIM_VP_VK_FLAG_DOWN = 0x02,
	SLIM_VP_VK_FLAG_LEFT = 0x04,
	SLIM_VP_VK_FLAG_RIGHT = 0x08,
	SLIM_VP_VK_FLAGS
};

#define TPointerHandler_Browser(self) ((self)->fBrowser)
#define TPointerHandler_Pref(self) (&(self)->fPref)
#define TPointerHandlerPref_Set(self,name,val) ((self).name = (val))

#define TPointerHandler_GetFrameSetOperationMode(self) (TPointerHandler_Pref((self))->fFrameSetMode)

slim_bool TPointerHandler_IsEnableContextMenu(TPointerHandler *self);
void TPointerHandler_GetPref(TPointerHandler *self, TPointerHandlerPref *out_pref);
void TPointerHandler_SetPref(TPointerHandler *self, TPointerHandlerPref *in_pref);

/*
 * Debug API (SLIM_CONFIG_USE_VP_DEBUG_LOG_FILE)
 */
slim_bool TPointerHandler_DebugLogStart(TPointerHandler *self, slim_char *in_filename, slim_int in_flag);
void TPointerHandler_DebugLogStop(TPointerHandler *self);

/* 
 * local func for statetable
 * */
slim_int TPointerHandler_Get4WayKeyflag(TPointerHandler *self, TBrowserWindow *in_window);
void TPointerHandler_Set4WayKeyflag(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_flag);
slim_bool TPointerHandler_WindowSetTimer(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_timeout);
void TPointerHandler_PointerMoveEvent(TPointerHandler *self,TBrowserWindow *in_window);
void TPointerhandler_WindowPresentXY(TPointerHandler *self, TBrowserWindow *in_window, slim_int *out_x, slim_int *out_y);
void TPointerHandler_KeyReleaseEvent(TPointerHandler *self, TBrowserWindow *in_window);
void TPointerHandler_WindowMouseDown(TPointerHandler *self, TBrowserWindow *in_window);
void TPointerHandler_WindowMouseUp(TPointerHandler *self, TBrowserWindow *in_window);
void TPointerHandler_WindowMouseClick(TPointerHandler *self, TBrowserWindow *in_window);
void TPointerHandler_WindowMouseDblClick(TPointerHandler *self, TBrowserWindow *in_window);
void TPointerHandler_WindowMouseTriClick(TPointerHandler *self, TBrowserWindow *in_window);
void TPointerHandler_WindowNotifyPointerStates(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y, slim_int in_modifire, slim_int in_shape, slim_int in_state);
void TPointerHandler_WindowOpenContextmenu(TPointerHandler *self, TBrowserWindow *in_window);
void TPointerHandler_GetFirstKeyDownTime(TPointerHandler *self, TBrowserWindow *in_window, slim_int *out_time);
void TPointerHandler_SetFirstKeyDownTime(TPointerHandler *self, TBrowserWindow *in_window);
void TPointerHandler_UpdateElapsedTime(TPointerHandler *self, TBrowserWindow *in_window);
void TPointerHandler_GetPointerDragType(TPointerHandler *self, TBrowserWindow *in_window, slim_int *out_type);
void TPointerHandler_SetPointerDragType(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_type);
void TPointerHandler_GetPointerPressAndHoldType(TPointerHandler *self, TBrowserWindow *in_window, slim_int *out_type);
slim_int TPointerHandler_WindowQueryPointerShape(TPointerHandler *self, TBrowserWindow *in_window);
slim_bool TPointerHandler_GetLongPressFlag(TPointerHandler *self, TBrowserWindow *in_window);
void TPointerHandler_SetLongPressFlag(TPointerHandler *self, TBrowserWindow *in_window, slim_bool in_set);
void TPointerHandlerPref_SetCursorAcceleration(TPointerHandlerPref *self, slim_int in_dist, slim_int in_length, slim_int in_ratio);
void TPointerHandler_WindowStartTextSelection(TPointerHandler *self, TBrowserWindow *in_window);
void TPointerHandler_WindowFinishTextSelection(TPointerHandler *self, TBrowserWindow *in_window);
void TPointerHandler_BackUpWindowDefaultAction(TPointerHandler *self, TBrowserWindow *in_window);
void TPointerHandler_SetWindowDefaultAction(TPointerHandler *self, TBrowserWindow *in_window);
void TPointerHandler_SetIsPaneViewableProc(TPointerHandler *self, TPointerHandlerIsPaneViewableProc in_proc);
slim_bool TPointerHandler_IsPaneViewable(TPointerHandler *self, TBrowserPane *in_pane);
slim_bool TPointerHandler_SetPointerXY(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y);

SLIM_END_C_LINKAGE

#endif /* SLIM_NF_BROWSER_POINTER_BRWPTR_H_PRIVATE */
