/*
	brwplvp.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/** 
 * @file  brwplvp.h
 */

#ifndef SLIM_NF_BROWSER_PLATE_VP_H
#define SLIM_NF_BROWSER_PLATE_VP_H

#include <slim/libwww.h>

SLIM_BEGIN_C_LINKAGE

typedef void (*TBrowserPlateVPNotifyPointerStatesProc)(TBrowser *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y, slim_int in_shape, slim_bool in_show);
typedef void (*TBrowserPlateVPNotifyTextSelectedProc)(TBrowser *self, TBrowserWindow *in_window);

enum {
	SLIM_BROWSER_PLATE_VP_APP_STATE_NONE = 0,
	SLIM_BROWSER_PLATE_VP_APP_STATE_LODING,
	SLIM_BROWSER_PLATE_VP_APP_STATES
};

SLIM_API slim_bool TBrowser_PlateVP_Initialize(TBrowser *self, TUIEventHandler *in_uievent_handler);
SLIM_API void TBrowser_PlateVP_Finalize(TBrowser *self);

SLIM_API TUIEventHandler * TBrowser_PlateVP_UIEventHandler(TBrowser *self);
SLIM_API TPointerHandler * TBrowser_PlateVP_PointerHandler(TBrowser *self);

SLIM_API slim_int TBrowser_PlateVP_WindowCursorShape(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_PlateVP_SetUseSoftCursor(TBrowser *self, slim_bool in_use);
SLIM_API void TBrowser_PlateVP_SetNotifyPointerStatesProc(TBrowser *self, TBrowserPlateVPNotifyPointerStatesProc in_proc);
SLIM_API void TBrowser_PlateVP_SetNotifyTextSelectedProc(TBrowser *self, TBrowserPlateVPNotifyTextSelectedProc in_proc);
SLIM_API void TBrowser_PlateVP_WindowSetEnable(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable);
SLIM_API slim_bool TBrowser_PlateVP_WindowIsEnable(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_PlateVP_WindowSetShow(TBrowser *self, TBrowserWindow *in_window, slim_bool in_show);
SLIM_API slim_bool TBrowser_PlateVP_WindowIsEnable(TBrowser *self, TBrowserWindow *in_window);
SLIM_API void TBrowser_PlateVP_WindowSetAppState(TBrowser *self, TBrowserWindow *in_window, slim_int in_state);
SLIM_API void TBrowser_PlateVP_UseFocusColor(TBrowser *self, slim_bool in_use);

SLIM_END_C_LINKAGE

#endif /* SLIM_NF_BROWSER_PLATE_VP_H */
