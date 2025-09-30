/*
	bruievnt.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_NF_BROWSER_UIEVENT_H
#define SLIM_NF_BROWSER_UIEVENT_H

#include <slim/libwww.h>

SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_NF_BRUIEV_BROWSER = 0,
	SLIM_NF_BRUIEV_WINDOW,
	SLIM_NF_BRUIEV_PANE,
	SLIM_NF_BRUIEV_CONTROL,
	SLIM_NF_BRUIEV_EMBEDWINDOW,

	SLIM_NF_BRUIEV_LISTENERS
};

enum {
	SLIM_NF_BRUIEV_KEYDOWN = 0,
	SLIM_NF_BRUIEV_KEYCHAR,
	SLIM_NF_BRUIEV_KEYUP,
	SLIM_NF_BRUIEV_MOUSEDOWN,
	SLIM_NF_BRUIEV_MOUSEUP,
	SLIM_NF_BRUIEV_MOUSEMOVE,
	SLIM_NF_BRUIEV_MOUSEWHEEL,
	SLIM_NF_BRUIEV_CLICK,
	SLIM_NF_BRUIEV_DBLCLICK,
	SLIM_NF_BRUIEV_CONTEXTMENU,

	SLIM_NF_BRUIEV_EVENTS
};

enum {
	SLIM_NF_BRUIEV_NAV_NONE	= 0,

	SLIM_NF_BRUIEV_NAV_NEXT,
	SLIM_NF_BRUIEV_NAV_PREV,

	SLIM_NF_BRUIEV_NAV_UP,
	SLIM_NF_BRUIEV_NAV_RIGHT,
	SLIM_NF_BRUIEV_NAV_DOWN,
	SLIM_NF_BRUIEV_NAV_LEFT,
	SLIM_NF_BRUIEV_NAV_UP_RIGHT,
	SLIM_NF_BRUIEV_NAV_DOWN_RIGHT,
	SLIM_NF_BRUIEV_NAV_DOWN_LEFT,
	SLIM_NF_BRUIEV_NAV_UP_LEFT,
	
	SLIM_NF_BRUIEV_NAVS
};

#define SLIM_NF_BRUIEV_FLAG_DOM_HANDLED		0x00000001	/* DOM event handler is called */
#define SLIM_NF_BRUIEV_FLAG_DOM_CANCELED	0x00000002	/* canceled by DOM event handler */
#define SLIM_NF_BRUIEV_FLAG_APP_CONSUMED	0x00000004	/* consumed by app event handler */

struct TUIEventHandler_;
struct TUIEvent_;

typedef slim_bool (*UIEventHandler_FilterProc)(struct TUIEventHandler_ *self, struct TUIEvent_ *in_event);
typedef slim_bool (*UIEventHandler_HandleProc)(struct TUIEventHandler_ *self, struct TUIEvent_ *in_event);
typedef void (*UIEvent_TidyParamProc)(struct TUIEventHandler_ *self, slim_opaque in_value);

#define SLIM_NF_BRUIEVHDLR_FLAG_SAFEMODE	0x00000001

struct TUIEventHandler_ {
	TBrowser *fBrowser;
	slim_int fFlag;
	UIEventHandler_FilterProc fDOMDefaultEventFilterProc[SLIM_NF_BRUIEV_EVENTS];
	UIEventHandler_FilterProc fAppDefaultEventFilterProc[SLIM_NF_BRUIEV_EVENTS];
	UIEventHandler_HandleProc fAppDefaultEventHandleProc[SLIM_NF_BRUIEV_EVENTS];
	slim_pix fNextEventParamHolderPix;
};
typedef struct TUIEventHandler_ TUIEventHandler;

struct TUIEvent_ {
	/* listener info */
	slim_int fListenerType;
	TBrowser *fBrowser;
	TBrowserWindow *fBrowserWindow;
	TBrowserPane *fBrowserPane;
	slim_pix fPix;	/* PageInput or plugin instance */
	slim_pix fEventTargetPix;
	slim_pix fParamHolderPix;

	/* event info */
	slim_int fEventType;
	slim_int fEventFlag;
	slim_int fModifier;
	slim_int fDetail;
	union {
		struct {
			slim_int fKeyCode; /* SLIM_VK_* */
			slim_int fKeyChar;
		} KeyEvent;
		struct {
			slim_int fButton; /* SLIM_MOUSEBUTTON_* */
			slim_int fX;
			slim_int fY;
			slim_int fWheelDelta;
		} MouseEvent;
	}u;
};
typedef struct TUIEvent_ TUIEvent;

/* embedded filters */
#define SLIM_NF_BRUIEV_FILTER_DOM_ACCEPT	(UIEventFilter_DOMAccept)
#define SLIM_NF_BRUIEV_FILTER_DOM_IGNORE	(slim_nil)
#define SLIM_NF_BRUIEV_FILTER_APP_ACCEPT	(UIEventFilter_AppAccept)
#define SLIM_NF_BRUIEV_FILTER_APP_IGNORE	(slim_nil)
#define SLIM_NF_BRUIEV_FILTER_APP_DEFAULT	(UIEventFilter_AppDefault)

/* API */
#define TUIEventHandler_SetSafeMode(self)	((self)->fFlag |= SLIM_NF_BRUIEVHDLR_FLAG_SAFEMODE)
#define TUIEventHandler_ClearSafeMode(self)	((self)->fFlag &= ~SLIM_NF_BRUIEVHDLR_FLAG_SAFEMODE)
#define TUIEventHandler_IsSafeMode(self)	(((self)->fFlag & SLIM_NF_BRUIEVHDLR_FLAG_SAFEMODE) ? slim_true : slim_false)

#define TUIEvent_SetCanceledByDOM(event)	((event)->fEventFlag |= SLIM_NF_BRUIEV_FLAG_DOM_CANCELED)
#define TUIEvent_SetConsumedByApp(event)	((event)->fEventFlag |= SLIM_NF_BRUIEV_FLAG_APP_CONSUMED)
#define TUIEvent_ClearCanceledByDOM(event)	((event)->fEventFlag &= ~SLIM_NF_BRUIEV_FLAG_DOM_CANCELED)
#define TUIEvent_ClearConsumedByApp(event)	((event)->fEventFlag &= ~SLIM_NF_BRUIEV_FLAG_APP_CONSUMED)
#define TUIEvent_IsCanceledByDOM(event)		(((event)->fEventFlag & SLIM_NF_BRUIEV_FLAG_DOM_CANCELED) ? slim_true : slim_false)
#define TUIEvent_IsConsumedByApp(event)		(((event)->fEventFlag & SLIM_NF_BRUIEV_FLAG_APP_CONSUMED) ? slim_true : slim_false)
#define TUIEvent_IsHandledByDOM(event)		(((event)->fEventFlag & SLIM_NF_BRUIEV_FLAG_DOM_HANDLED) ? slim_true : slim_false)
#define TUIEvent_ListenerType(event)		((event)->fListenerType)
#define TUIEvent_Browser(event)				((event)->fBrowser)
#define TUIEvent_BrowserWindow(event)		((event)->fBrowserWindow)
#define TUIEvent_BrowserPane(event)			((event)->fBrowserPane)
#define TUIEvent_AWSWindow(event)			((event)->fBrowserWindow ? (event)->fBrowserWindow->fAWSWindow : (TAWSWindow)slim_nil)
#define TUIEvent_AWSPane(event)				((event)->fBrowserPane ? (event)->fBrowserPane->fAWSPane : (TAWSPane)slim_nil)
#ifndef SLIM_CONFIG_USE_NSPLUGIN
#define TUIEvent_AWSEmbedWindow(event)		(slim_nil)
#endif
#define TUIEvent_EventTargetPix(event)		((event)->fEventTargetPix)
#define TUIEvent_EventType(event)			((event)->fEventType)
#define TUIEvent_Modifier(event)			((event)->fModifier)
#define TUIEvent_Detail(event)				((event)->fDetail)
#define TUIEvent_KeyCode(event)				((event)->u.KeyEvent.fKeyCode)
#define TUIEvent_KeyChar(event)				((event)->u.KeyEvent.fKeyChar)
#define TUIEvent_MouseButton(event)			((event)->u.MouseEvent.fButton)
#define TUIEvent_MouseX(event)				((event)->u.MouseEvent.fX)
#define TUIEvent_MouseY(event)				((event)->u.MouseEvent.fY)
#define TUIEvent_MouseWheelDelta(event)		((event)->u.MouseEvent.fWheelDelta)

SLIM_END_C_LINKAGE

#endif
