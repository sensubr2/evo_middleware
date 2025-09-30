/*
	nf_browser_uievent.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/libnf.h>
#ifdef SLIM_CONFIG_USE_PLATE
#include <slim/libplate.h>
#include <slim/plate/pwspatch.h>
#endif

static slim_bool
TUIEvent_ConvertFromPageEvent(TUIEvent *self, TPageEditor *in_editor, TPageEvent *in_page_event,
							  slim_pix in_input_pix, slim_pix in_plugin_pix)
{
	TEditorItem_Element *element;

	slim_memset(self, 0, sizeof(TUIEvent));
	switch (in_page_event->u.Object.fEventType->fID) {
	case SLIM_PAGEEVENT_TYPEID_KEYDOWN:
		self->fListenerType = SLIM_NF_BRUIEV_WINDOW;
		self->fEventType = SLIM_NF_BRUIEV_KEYDOWN;
		self->u.KeyEvent.fKeyCode = in_page_event->u.Key.fKeyCode;
		self->u.KeyEvent.fKeyChar = SLIM_CHAR_UNDEFINED;
		self->fModifier = in_page_event->u.Key.fModifiers;
		self->fDetail = 0;
		break;
	case SLIM_PAGEEVENT_TYPEID_KEYPRESS:
		self->fListenerType = SLIM_NF_BRUIEV_WINDOW;
		self->fEventType = SLIM_NF_BRUIEV_KEYCHAR;
		self->u.KeyEvent.fKeyCode = SLIM_VK_UNDEFINED;
		self->u.KeyEvent.fKeyChar = in_page_event->u.Key.fKeyChar;
		self->fModifier = in_page_event->u.Key.fModifiers;
		self->fDetail = 0;
		break;
	case SLIM_PAGEEVENT_TYPEID_KEYUP:
		self->fListenerType = SLIM_NF_BRUIEV_WINDOW;
		self->fEventType = SLIM_NF_BRUIEV_KEYUP;
		self->u.KeyEvent.fKeyCode = in_page_event->u.Key.fKeyCode;
		self->u.KeyEvent.fKeyChar = SLIM_CHAR_UNDEFINED;
		self->fModifier = in_page_event->u.Key.fModifiers;
		self->fDetail = 0;
		break;
	case SLIM_PAGEEVENT_TYPEID_MOUSEDOWN:
		self->fListenerType = SLIM_NF_BRUIEV_PANE;
		self->fEventType = SLIM_NF_BRUIEV_MOUSEDOWN;
		self->u.MouseEvent.fX = in_page_event->u.Mouse.fX;
		self->u.MouseEvent.fY = in_page_event->u.Mouse.fY;
		self->u.MouseEvent.fButton = in_page_event->u.Mouse.fButton;
		self->u.MouseEvent.fWheelDelta = in_page_event->u.Mouse.fWheelDelta;
		self->fModifier = in_page_event->u.Mouse.fModifiers;
		self->fDetail = in_page_event->u.Mouse.fDetail;
		break;
	case SLIM_PAGEEVENT_TYPEID_MOUSEUP:
		self->fListenerType = SLIM_NF_BRUIEV_PANE;
		self->fEventType = SLIM_NF_BRUIEV_MOUSEUP;
		self->u.MouseEvent.fX = in_page_event->u.Mouse.fX;
		self->u.MouseEvent.fY = in_page_event->u.Mouse.fY;
		self->u.MouseEvent.fButton = in_page_event->u.Mouse.fButton;
		self->u.MouseEvent.fWheelDelta = in_page_event->u.Mouse.fWheelDelta;
		self->fModifier = in_page_event->u.Mouse.fModifiers;
		self->fDetail = in_page_event->u.Mouse.fDetail;
		break;
	case SLIM_PAGEEVENT_TYPEID_MOUSEMOVE:
		self->fListenerType = SLIM_NF_BRUIEV_PANE;
		self->fEventType = SLIM_NF_BRUIEV_MOUSEMOVE;
		self->u.MouseEvent.fX = in_page_event->u.Mouse.fX;
		self->u.MouseEvent.fY = in_page_event->u.Mouse.fY;
		self->u.MouseEvent.fButton = in_page_event->u.Mouse.fButton;
		self->u.MouseEvent.fWheelDelta = in_page_event->u.Mouse.fWheelDelta;
		self->fModifier = in_page_event->u.Mouse.fModifiers;
		self->fDetail = in_page_event->u.Mouse.fDetail;
		break;
	case SLIM_PAGEEVENT_TYPEID_MOUSEWHEEL:
		self->fListenerType = SLIM_NF_BRUIEV_PANE;
		self->fEventType = SLIM_NF_BRUIEV_MOUSEWHEEL;
		self->u.MouseEvent.fX = in_page_event->u.Mouse.fX;
		self->u.MouseEvent.fY = in_page_event->u.Mouse.fY;
		self->u.MouseEvent.fButton = in_page_event->u.Mouse.fButton;
		self->u.MouseEvent.fWheelDelta = in_page_event->u.Mouse.fWheelDelta;
		self->fModifier = in_page_event->u.Mouse.fModifiers;
		self->fDetail = in_page_event->u.Mouse.fDetail;
		break;
	case SLIM_PAGEEVENT_TYPEID_CLICK:
		self->fListenerType = SLIM_NF_BRUIEV_PANE;
		self->fEventType = SLIM_NF_BRUIEV_CLICK;
		self->u.MouseEvent.fX = in_page_event->u.Mouse.fX;
		self->u.MouseEvent.fY = in_page_event->u.Mouse.fY;
		self->u.MouseEvent.fButton = in_page_event->u.Mouse.fButton;
		self->u.MouseEvent.fWheelDelta = in_page_event->u.Mouse.fWheelDelta;
		self->fModifier = in_page_event->u.Mouse.fModifiers;
		self->fDetail = in_page_event->u.Mouse.fDetail;
		break;
	case SLIM_PAGEEVENT_TYPEID_DBLCLICK:
		self->fListenerType = SLIM_NF_BRUIEV_PANE;
		self->fEventType = SLIM_NF_BRUIEV_DBLCLICK;
		self->u.MouseEvent.fX = in_page_event->u.Mouse.fX;
		self->u.MouseEvent.fY = in_page_event->u.Mouse.fY;
		self->u.MouseEvent.fButton = in_page_event->u.Mouse.fButton;
		self->u.MouseEvent.fWheelDelta = in_page_event->u.Mouse.fWheelDelta;
		self->fModifier = in_page_event->u.Mouse.fModifiers;
		self->fDetail = in_page_event->u.Mouse.fDetail;
		break;
	case SLIM_PAGEEVENT_TYPEID_CONTEXTMENU:
		self->fListenerType = SLIM_NF_BRUIEV_PANE;
		self->fEventType = SLIM_NF_BRUIEV_CONTEXTMENU;
		self->u.MouseEvent.fX = in_page_event->u.Mouse.fX;
		self->u.MouseEvent.fY = in_page_event->u.Mouse.fY;
		self->u.MouseEvent.fButton = in_page_event->u.Mouse.fButton;
		self->u.MouseEvent.fWheelDelta = in_page_event->u.Mouse.fWheelDelta;
		self->fModifier = in_page_event->u.Mouse.fModifiers;
		self->fDetail = in_page_event->u.Mouse.fDetail;
		break;
	default:
		return slim_false;
	}
#ifdef STB_PATCHES_CANCELED_EVENT_FIX
	if(in_editor->fCanceledEvent){

		TUIEvent_SetCanceledByDOM(self);
		in_editor->fCanceledEvent=slim_nil;
	}
#endif /* STB_PATCHES_CANCELED_EVENT_FIX */
	if ((in_page_event->u.Object.fCurrentFlag & (SLIM_PAGEEVENT_FLAG_CANCELABLE | SLIM_PAGEEVENT_FLAG_CANCELED))
			== (SLIM_PAGEEVENT_FLAG_CANCELABLE | SLIM_PAGEEVENT_FLAG_CANCELED))
#ifdef STB_PATCHES_CANCELED_EVENT_FIX
	{
		TUIEvent_SetCanceledByDOM(self);
		in_editor->fCanceledEvent=in_page_event;
	}
#else
		TUIEvent_SetCanceledByDOM(self);
#endif /* STB_PATCHES_CANCELED_EVENT_FIX */
	if (in_plugin_pix != slim_pix_nil) {
		self->fListenerType = SLIM_NF_BRUIEV_EMBEDWINDOW;
		self->fPix = in_plugin_pix;
	} else if (in_input_pix != slim_pix_nil &&
		(in_page_event->u.Object.fCurrentFlag & SLIM_PAGEEVENT_FLAG_INSIDE_CONTROL)) {
		self->fListenerType = SLIM_NF_BRUIEV_CONTROL;
		self->fPix = in_input_pix;
	} else {
		self->fPix = slim_pix_nil;
	}
	if (self->fPix == slim_pix_nil && in_page_event->u.Object.fTarget != slim_pix_nil) {
		element = TPageEditor_LocateItem(in_editor, in_page_event->u.Object.fTarget);
		self->fEventTargetPix = element->fEventTarget;
		TPageEditor_UnlocateItem(in_editor, in_page_event->u.Object.fTarget);
	} else {
		self->fEventTargetPix = slim_pix_nil;
	}
	self->fBrowserPane = in_editor->fPane;
	self->fBrowserWindow = self->fBrowserPane->fBrowserWindow;
	self->fBrowser = self->fBrowserWindow->fApp;
	self->fParamHolderPix = in_page_event->u.Object.fParamHolderPix;

	return slim_true;
}

static slim_bool
UIEventHandler_EventDefaultAction(TPageEditor *in_editor, TPageEvent *in_page_event, slim_pix in_input_pix, slim_pix in_plugin_pix)
{
	TUIEventHandler *self;
	TUIEvent event;
	slim_bool hook, canceled;

	self = (TUIEventHandler *)in_editor->fClass->fUIEventHandler;
	hook = TUIEvent_ConvertFromPageEvent(&event, in_editor, in_page_event, in_input_pix, in_plugin_pix);
	event.fEventFlag |= SLIM_NF_BRUIEV_FLAG_DOM_HANDLED;
	if (hook)
		canceled = TUIEventHandler_CallRegisteredAppHandler(self, &event);
	else
		canceled = (in_page_event->u.Object.fCurrentFlag & (SLIM_PAGEEVENT_FLAG_CANCELABLE | SLIM_PAGEEVENT_FLAG_CANCELED))
			== (SLIM_PAGEEVENT_FLAG_CANCELABLE | SLIM_PAGEEVENT_FLAG_CANCELED);

	return canceled;
}

static void
TUIEvent_InitCommonParam(TUIEvent *self, TUIEventHandler *in_handler, TAWSEventListener *in_listener)
{
	slim_memset(self, 0, sizeof(TUIEvent));
	self->fBrowser = in_handler->fBrowser;
	self->fParamHolderPix = in_handler->fNextEventParamHolderPix;
	if (in_listener) {
		switch (in_listener->uBase.fType) {
		case SLIM_AWSEVL_TYPE_WINDOW:
			self->fListenerType = SLIM_NF_BRUIEV_WINDOW;
			self->fBrowserWindow = in_listener->uWindow.fWindow;
			self->fBrowserPane = self->fBrowserWindow->fFocusedPane;
			break;
		case SLIM_AWSEVL_TYPE_PANE:
			self->fListenerType = SLIM_NF_BRUIEV_PANE;
			self->fBrowserWindow = in_listener->uPane.fPane->fBrowserWindow;
			self->fBrowserPane = in_listener->uPane.fPane;
			break;
		case SLIM_AWSEVL_TYPE_PAGEINPUT:
			self->fListenerType = SLIM_NF_BRUIEV_CONTROL;
			self->fBrowserWindow = in_listener->uPageInput.fPane->fBrowserWindow;
			self->fBrowserPane = in_listener->uPageInput.fPane;
			self->fPix = in_listener->uPageInput.fPix;
			break;
		case SLIM_AWSEVL_TYPE_EMBED:
			self->fListenerType = SLIM_NF_BRUIEV_EMBEDWINDOW;
			self->fBrowserWindow = in_listener->uEmbedWindow.fPane->fBrowserWindow;
			self->fBrowserPane = in_listener->uEmbedWindow.fPane;
			self->fPix = in_listener->uEmbedWindow.fPix;
			break;
		}
	} else {
		self->fListenerType = SLIM_NF_BRUIEV_BROWSER;
	}
}

static void
TUIEvent_InitKeyDownEvent(TUIEvent *self, TUIEventHandler *in_handler, TAWSEventListener *in_listener,
						  slim_int in_code, slim_int in_modifier)
{
	TUIEvent_InitCommonParam(self, in_handler, in_listener);
	self->fEventType = SLIM_NF_BRUIEV_KEYDOWN;
	self->u.KeyEvent.fKeyCode = in_code;
	self->u.KeyEvent.fKeyChar = SLIM_CHAR_UNDEFINED;
	self->fModifier = in_modifier;
}

static void
TUIEvent_InitKeyCharEvent(TUIEvent *self, TUIEventHandler *in_handler, TAWSEventListener *in_listener,
						  slim_int in_char, slim_int in_modifier)
{
	TUIEvent_InitCommonParam(self, in_handler, in_listener);
	self->fEventType = SLIM_NF_BRUIEV_KEYCHAR;
	self->u.KeyEvent.fKeyCode = SLIM_VK_UNDEFINED;
	self->u.KeyEvent.fKeyChar = in_char;
	self->fModifier = in_modifier;
}

static void
TUIEvent_InitKeyUpEvent(TUIEvent *self, TUIEventHandler *in_handler, TAWSEventListener *in_listener,
						slim_int in_code, slim_int in_modifier)
{
	TUIEvent_InitCommonParam(self, in_handler, in_listener);
	self->fEventType = SLIM_NF_BRUIEV_KEYUP;
	self->u.KeyEvent.fKeyCode = in_code;
	self->u.KeyEvent.fKeyChar = SLIM_CHAR_UNDEFINED;
	self->fModifier = in_modifier;
	self->fDetail = 0;
}

static void
TUIEvent_InitMouseEvent(TUIEvent *self, TUIEventHandler *in_handler, TAWSEventListener *in_listener,
						slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier,
						slim_int in_wheel_delta, slim_int in_detail, slim_int in_type)
{
	TUIEvent_InitCommonParam(self, in_handler, in_listener);
	self->fEventType = in_type;
	self->u.MouseEvent.fX = in_x;
	self->u.MouseEvent.fY = in_y;
	self->u.MouseEvent.fButton = in_button;
	self->u.MouseEvent.fWheelDelta = in_wheel_delta;
	self->fModifier = in_modifier;
	self->fDetail = in_detail;
}

#define TUIEvent_InitMouseDownEvent(self,hdlr,lsnr,x,y,btn,mod,det)			(TUIEvent_InitMouseEvent((self),(hdlr),(lsnr),(x),(y),(btn),(mod),0,(det),SLIM_NF_BRUIEV_MOUSEDOWN))
#define TUIEvent_InitMouseUpEvent(self,hdlr,lsnr,x,y,btn,mod,det)			(TUIEvent_InitMouseEvent((self),(hdlr),(lsnr),(x),(y),(btn),(mod),0,(det),SLIM_NF_BRUIEV_MOUSEUP))
#define TUIEvent_InitMouseMoveEvent(self,hdlr,lsnr,x,y,btn,mod)				(TUIEvent_InitMouseEvent((self),(hdlr),(lsnr),(x),(y),(btn),(mod),0,0,SLIM_NF_BRUIEV_MOUSEMOVE))
#define TUIEvent_InitMouseWheelEvent(self,hdlr,lsnr,x,y,btn,mod,whl,det)	(TUIEvent_InitMouseEvent((self),(hdlr),(lsnr),(x),(y),(btn),(mod),(whl),(det),SLIM_NF_BRUIEV_MOUSEWHEEL))
#define TUIEvent_InitClickEvent(self,hdlr,lsnr,x,y,btn,mod,det)				(TUIEvent_InitMouseEvent((self),(hdlr),(lsnr),(x),(y),(btn),(mod),0,(det),SLIM_NF_BRUIEV_CLICK))
#define TUIEvent_InitDblClickEvent(self,hdlr,lsnr,x,y,btn,mod)				(TUIEvent_InitMouseEvent((self),(hdlr),(lsnr),(x),(y),(btn),(mod),0,2,SLIM_NF_BRUIEV_DBLCLICK))
#define TUIEvent_InitContextMenuEvent(self,hdlr,lsnr,x,y,btn,mod,det)		(TUIEvent_InitMouseEvent((self),(hdlr),(lsnr),(x),(y),(btn),(mod),0,(det),SLIM_NF_BRUIEV_CONTEXTMENU))

/* API */

SLIM_API slim_bool
TUIEventHandler_Initialize(TUIEventHandler *self, TBrowser *in_browser)
{
	slim_int i;

	self->fFlag = SLIM_FLAG_NONE;
	self->fBrowser = in_browser;
	self->fNextEventParamHolderPix = slim_pix_nil;
	in_browser->fPageEditorClass.fEventDefaultActionProc = UIEventHandler_EventDefaultAction;
	in_browser->fPageEditorClass.fUIEventHandler = (slim_opaque)self;

	for (i = 0; i < SLIM_NF_BRUIEV_EVENTS; i++) {
		TUIEventHandler_RegisterDefaultDOMFilter(self, i, SLIM_NF_BRUIEV_FILTER_DOM_ACCEPT);
		TUIEventHandler_RegisterDefaultAppHandler(self, i, slim_nil, slim_nil);
	}
	return slim_true;
}

SLIM_API void
TUIEventHandler_Finalize(TUIEventHandler *self)
{
	self->fBrowser->fPageEditorClass.fEventDefaultActionProc = slim_nil;
	self->fBrowser->fPageEditorClass.fUIEventHandler = slim_nil;
}

SLIM_API slim_bool
TUIEventHandler_RegisterDefaultDOMFilter(TUIEventHandler *self, slim_int in_event_type,
		UIEventHandler_FilterProc in_filter_proc)
{
	if (in_event_type >= 0 && in_event_type < SLIM_NF_BRUIEV_EVENTS) {
		self->fDOMDefaultEventFilterProc[in_event_type] = in_filter_proc;
		return slim_true;
	} else {
		return slim_false;
	}
}

SLIM_API slim_bool
TUIEventHandler_RegisterDefaultAppHandler(TUIEventHandler *self, slim_int in_event_type,
		UIEventHandler_FilterProc in_filter_proc, UIEventHandler_HandleProc in_handle_proc)
{
	if (in_event_type >= 0 && in_event_type < SLIM_NF_BRUIEV_EVENTS) {
		self->fAppDefaultEventFilterProc[in_event_type] = in_filter_proc;
		self->fAppDefaultEventHandleProc[in_event_type] = in_handle_proc;
		return slim_true;
	} else {
		return slim_false;
	}
}

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool
TUIEvent_ShallBeConsumedByPWS(TUIEvent *self)
{
	TBrowserWindow *window;
	TPWSContext *ctx;
	TPWSUIGuidanceInfo info;

	window = TUIEvent_BrowserWindow(self);
	ctx = TBrowserWindow_GetPWSContext(window);
	TPWSContext_GetUIGuidanceInfo(ctx, &info);
	if (info.fFocusedControl) {
		if (TPWSControl_IsEditing(info.fFocusedControl)){
			return slim_true;
		}
	}
	return slim_false;
}
#else
#define TUIEvent_ShallBeConsumedByPWS(dummy) (slim_false)
#endif

SLIM_API void
TUIEventHandler_EmitKeyDownEvent(TUIEventHandler *self, TAWSEventListener *in_listener,
								 slim_int in_code, slim_int in_modifier)
{
	TUIEvent event;
	slim_bool notify_dom;
	slim_pix param_holder_pix = self->fNextEventParamHolderPix;

	TUIEvent_InitKeyDownEvent(&event, self, in_listener, in_code, in_modifier);
	if (TUIEvent_ShallBeConsumedByPWS(&event))
		notify_dom = slim_true;
	else if (TUIEventHandler_IsSafeMode(self))
		notify_dom = slim_false;
	else if (event.fBrowserPane && self->fDOMDefaultEventFilterProc[event.fEventType])
		notify_dom = (*self->fDOMDefaultEventFilterProc[event.fEventType])(self, &event);
	else
		notify_dom = slim_false;
	if (notify_dom)
		TAWSEventListener_OnKeyPressWithParam(in_listener, in_code, SLIM_CHAR_UNDEFINED, in_modifier, param_holder_pix);
	else
		TUIEventHandler_CallRegisteredAppHandler(self, &event);

	if(param_holder_pix != slim_pix_nil){
		TBrowser_EventParamHolder_DelRef(self->fBrowser, self->fNextEventParamHolderPix);
		self->fNextEventParamHolderPix = slim_pix_nil;
	}
}

SLIM_API void
TUIEventHandler_EmitKeyCharEvent(TUIEventHandler *self, TAWSEventListener *in_listener,
								 slim_int in_char, slim_int in_modifier)
{
	TUIEvent event;
	slim_bool notify_dom;
	slim_pix param_holder_pix = self->fNextEventParamHolderPix;

	TUIEvent_InitKeyCharEvent(&event, self, in_listener, in_char, in_modifier);
	if (TUIEvent_ShallBeConsumedByPWS(&event))
		notify_dom = slim_true;
	else if (TUIEventHandler_IsSafeMode(self))
		notify_dom = slim_false;
	else if (event.fBrowserPane && self->fDOMDefaultEventFilterProc[event.fEventType])
		notify_dom = (*self->fDOMDefaultEventFilterProc[event.fEventType])(self, &event);
	else
		notify_dom = slim_false;
	if (notify_dom)
		TAWSEventListener_OnKeyPressWithParam(in_listener, SLIM_VK_UNDEFINED, in_char, in_modifier, param_holder_pix);
	else
		TUIEventHandler_CallRegisteredAppHandler(self, &event);

	if(param_holder_pix != slim_pix_nil){
		TBrowser_EventParamHolder_DelRef(self->fBrowser, self->fNextEventParamHolderPix);
		self->fNextEventParamHolderPix = slim_pix_nil;
	}
}

SLIM_API void
TUIEventHandler_EmitKeyPressEvent(TUIEventHandler *self, TAWSEventListener *in_listener, slim_int in_code, slim_int in_char, slim_int in_modifier)
{
	TUIEvent event;
	slim_bool notify_dom;
	slim_pix param_holder_pix = self->fNextEventParamHolderPix;

	/* KeyCode */
	TUIEvent_InitKeyDownEvent(&event, self, in_listener, in_code, in_modifier);
	if (TUIEvent_ShallBeConsumedByPWS(&event))
		notify_dom = slim_true;
	else if (TUIEventHandler_IsSafeMode(self))
		notify_dom = slim_false;
	else if (event.fBrowserPane && self->fDOMDefaultEventFilterProc[event.fEventType])
		notify_dom = (*self->fDOMDefaultEventFilterProc[event.fEventType])(self, &event);
	else
		notify_dom = slim_false;
	if (notify_dom)
		TAWSEventListener_OnKeyPressWithParam(in_listener, in_code, SLIM_CHAR_UNDEFINED, in_modifier, param_holder_pix);
	else
		TUIEventHandler_CallRegisteredAppHandler(self, &event);

	/* KeyChar */
	TUIEvent_InitKeyCharEvent(&event, self, in_listener, in_char, in_modifier);
	if (TUIEvent_ShallBeConsumedByPWS(&event))
		notify_dom = slim_false; /* PWS always don't handle KeyChar evnet now */
	else if (TUIEventHandler_IsSafeMode(self))
		notify_dom = slim_false;
	else if (event.fBrowserPane && self->fDOMDefaultEventFilterProc[event.fEventType])
		notify_dom = (*self->fDOMDefaultEventFilterProc[event.fEventType])(self, &event);
	else
		notify_dom = slim_false;
	if (notify_dom)
		TAWSEventListener_OnKeyPressWithParam(in_listener, SLIM_VK_UNDEFINED, in_char, in_modifier, param_holder_pix);
	else
		TUIEventHandler_CallRegisteredAppHandler(self, &event);

	if(param_holder_pix != slim_pix_nil){
		TBrowser_EventParamHolder_DelRef(self->fBrowser, self->fNextEventParamHolderPix);
		self->fNextEventParamHolderPix = slim_pix_nil;
	}
}

SLIM_API void
TUIEventHandler_EmitKeyUpEvent(TUIEventHandler *self, TAWSEventListener *in_listener,
							   slim_int in_code, slim_int in_modifier)
{
	TUIEvent event;
	slim_bool notify_dom;
	slim_pix param_holder_pix = self->fNextEventParamHolderPix;

	TUIEvent_InitKeyUpEvent(&event, self, in_listener, in_code, in_modifier);
	if (TUIEvent_ShallBeConsumedByPWS(&event))
		notify_dom = slim_true;
	else if (TUIEventHandler_IsSafeMode(self))
		notify_dom = slim_false;
	else if (event.fBrowserPane && self->fDOMDefaultEventFilterProc[event.fEventType])
		notify_dom = (*self->fDOMDefaultEventFilterProc[event.fEventType])(self, &event);
	else
		notify_dom = slim_false;
	if (notify_dom)
		TAWSEventListener_OnKeyReleaseWithParam(in_listener, in_code, SLIM_CHAR_UNDEFINED, in_modifier, param_holder_pix);
	else
		TUIEventHandler_CallRegisteredAppHandler(self, &event);

	if(param_holder_pix != slim_pix_nil){
		TBrowser_EventParamHolder_DelRef(self->fBrowser, self->fNextEventParamHolderPix);
		self->fNextEventParamHolderPix = slim_pix_nil;
	}
}

SLIM_API void
TUIEventHandler_EmitKeyReleaseEvent(TUIEventHandler *self, TAWSEventListener *in_listener, slim_int in_code, slim_int in_char, slim_int in_modifier)
{
	TUIEvent event;
	slim_bool notify_dom;
	slim_pix param_holder_pix = self->fNextEventParamHolderPix;

	TUIEvent_InitKeyUpEvent(&event, self, in_listener, in_code, in_modifier);
	if (TUIEvent_ShallBeConsumedByPWS(&event))
		notify_dom = slim_true;
	else if (TUIEventHandler_IsSafeMode(self))
		notify_dom = slim_false;
	else if (event.fBrowserPane && self->fDOMDefaultEventFilterProc[event.fEventType])
		notify_dom = (*self->fDOMDefaultEventFilterProc[event.fEventType])(self, &event);
	else
		notify_dom = slim_false;
	if (notify_dom)
		TAWSEventListener_OnKeyReleaseWithParam(in_listener, in_code, in_char, in_modifier, param_holder_pix);
	else
		TUIEventHandler_CallRegisteredAppHandler(self, &event);

	if(param_holder_pix != slim_pix_nil){
		TBrowser_EventParamHolder_DelRef(self->fBrowser, self->fNextEventParamHolderPix);
		self->fNextEventParamHolderPix = slim_pix_nil;
	}
}

SLIM_API void
TUIEventHandler_EmitMouseDownEvent(TUIEventHandler *self, TAWSEventListener *in_listener,
								   slim_int in_x, slim_int in_y, slim_int in_button,
								   slim_int in_modifier, slim_int in_detail)
{
	TUIEvent event;
	slim_bool notify_dom;
	slim_pix param_holder_pix = self->fNextEventParamHolderPix;

	TUIEvent_InitMouseDownEvent(&event, self, in_listener, in_x, in_y, in_button, in_modifier, in_detail);
	if (TUIEventHandler_IsSafeMode(self))
		notify_dom = slim_false;
	else if (event.fBrowserPane && self->fDOMDefaultEventFilterProc[event.fEventType])
		notify_dom = (*self->fDOMDefaultEventFilterProc[event.fEventType])(self, &event);
	else
		notify_dom = slim_false;
	if (notify_dom)
		TAWSEventListener_OnMouseDownWithParam(in_listener, in_x, in_y, in_button, in_modifier, in_detail, param_holder_pix);
	else
		TUIEventHandler_CallRegisteredAppHandler(self, &event);

	if(param_holder_pix != slim_pix_nil){
		TBrowser_EventParamHolder_DelRef(self->fBrowser, self->fNextEventParamHolderPix);
		self->fNextEventParamHolderPix = slim_pix_nil;
	}
}

SLIM_API void
TUIEventHandler_EmitMouseUpEvent(TUIEventHandler *self, TAWSEventListener *in_listener,
								 slim_int in_x, slim_int in_y, slim_int in_button,
								 slim_int in_modifier, slim_int in_detail)
{
	TUIEvent event;
	slim_bool notify_dom;
	slim_pix param_holder_pix = self->fNextEventParamHolderPix;

	TUIEvent_InitMouseUpEvent(&event, self, in_listener, in_x, in_y, in_button, in_modifier, in_detail);
	if (TUIEventHandler_IsSafeMode(self))
		notify_dom = slim_false;
	else if (event.fBrowserPane && self->fDOMDefaultEventFilterProc[event.fEventType])
		notify_dom = (*self->fDOMDefaultEventFilterProc[event.fEventType])(self, &event);
	else
		notify_dom = slim_false;
	if (notify_dom)
		TAWSEventListener_OnMouseUpWithParam(in_listener, in_x, in_y, in_button, in_modifier, in_detail, param_holder_pix);
	else
		TUIEventHandler_CallRegisteredAppHandler(self, &event);

	if(param_holder_pix != slim_pix_nil){
		TBrowser_EventParamHolder_DelRef(self->fBrowser, self->fNextEventParamHolderPix);
		self->fNextEventParamHolderPix = slim_pix_nil;
	}
}

SLIM_API void
TUIEventHandler_EmitMouseMoveEvent(TUIEventHandler *self, TAWSEventListener *in_listener,
								 slim_int in_x, slim_int in_y, slim_int in_modifier)
{
	TUIEvent event;
	slim_bool notify_dom;
	slim_pix param_holder_pix = self->fNextEventParamHolderPix;

	TUIEvent_InitMouseMoveEvent(&event, self, in_listener, in_x, in_y, SLIM_MOUSEBUTTON_NONE, in_modifier);
	if (TUIEventHandler_IsSafeMode(self))
		notify_dom = slim_false;
	else if (event.fBrowserPane && self->fDOMDefaultEventFilterProc[event.fEventType])
		notify_dom = (*self->fDOMDefaultEventFilterProc[event.fEventType])(self, &event);
	else
		notify_dom = slim_false;
	if (notify_dom)
		TAWSEventListener_OnMouseMoveWithParam(in_listener, in_x, in_y, in_modifier, param_holder_pix);
	else
		TUIEventHandler_CallRegisteredAppHandler(self, &event);

	if(param_holder_pix != slim_pix_nil){
		TBrowser_EventParamHolder_DelRef(self->fBrowser, self->fNextEventParamHolderPix);
		self->fNextEventParamHolderPix = slim_pix_nil;
	}
}

SLIM_API void
TUIEventHandler_EmitMouseWheelEvent(TUIEventHandler *self, TAWSEventListener *in_listener,
									slim_int in_x, slim_int in_y, slim_int in_modifier,
									slim_int in_wheel_delta, slim_int in_detail)
{
	TUIEvent event;
	slim_bool notify_dom;
	slim_pix param_holder_pix = self->fNextEventParamHolderPix;

	TUIEvent_InitMouseWheelEvent(&event, self, in_listener, in_x, in_y, SLIM_MOUSEBUTTON_NONE, in_modifier, in_wheel_delta, in_detail);
	if (TUIEventHandler_IsSafeMode(self))
		notify_dom = slim_false;
	else if (event.fBrowserPane && self->fDOMDefaultEventFilterProc[event.fEventType])
		notify_dom = (*self->fDOMDefaultEventFilterProc[event.fEventType])(self, &event);
	else
		notify_dom = slim_false;
	if (notify_dom)
		TAWSEventListener_OnMouseWheelWithParam(in_listener, in_x, in_y, in_modifier, in_wheel_delta, in_detail, param_holder_pix);
	else
		TUIEventHandler_CallRegisteredAppHandler(self, &event);

	if(param_holder_pix != slim_pix_nil){
		TBrowser_EventParamHolder_DelRef(self->fBrowser, self->fNextEventParamHolderPix);
		self->fNextEventParamHolderPix = slim_pix_nil;
	}
}

SLIM_API void
TUIEventHandler_EmitClickEvent(TUIEventHandler *self, TAWSEventListener *in_listener,
							   slim_int in_x, slim_int in_y, slim_int in_button,
							   slim_int in_modifier, slim_int in_detail)
{
	TUIEvent event;
	slim_bool notify_dom;
	slim_pix param_holder_pix = self->fNextEventParamHolderPix;

	TUIEvent_InitClickEvent(&event, self, in_listener, in_x, in_y, in_button, in_modifier, in_detail);
	if (TUIEventHandler_IsSafeMode(self))
		notify_dom = slim_false;
	else if (event.fBrowserPane && self->fDOMDefaultEventFilterProc[event.fEventType])
		notify_dom = (*self->fDOMDefaultEventFilterProc[event.fEventType])(self, &event);
	else
		notify_dom = slim_false;
	if (notify_dom)
		TAWSEventListener_OnClickWithParam(in_listener, in_x, in_y, in_button, in_modifier, in_detail, param_holder_pix);
	else
		TUIEventHandler_CallRegisteredAppHandler(self, &event);

	if(param_holder_pix != slim_pix_nil){
		TBrowser_EventParamHolder_DelRef(self->fBrowser, self->fNextEventParamHolderPix);
		self->fNextEventParamHolderPix = slim_pix_nil;
	}
}

SLIM_API void
TUIEventHandler_EmitDblClickEvent(TUIEventHandler *self, TAWSEventListener *in_listener,
								  slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier)
{
	TUIEvent event;
	slim_bool notify_dom;
	slim_pix param_holder_pix = self->fNextEventParamHolderPix;

	TUIEvent_InitDblClickEvent(&event, self, in_listener, in_x, in_y, in_button, in_modifier);
	if (TUIEventHandler_IsSafeMode(self))
		notify_dom = slim_false;
	else if (event.fBrowserPane && self->fDOMDefaultEventFilterProc[event.fEventType])
		notify_dom = (*self->fDOMDefaultEventFilterProc[event.fEventType])(self, &event);
	else
		notify_dom = slim_false;
	if (notify_dom)
		TAWSEventListener_OnDblClickWithParam(in_listener, in_x, in_y, in_button, in_modifier, param_holder_pix);
	else
		TUIEventHandler_CallRegisteredAppHandler(self, &event);

	if(param_holder_pix != slim_pix_nil){
		TBrowser_EventParamHolder_DelRef(self->fBrowser, self->fNextEventParamHolderPix);
		self->fNextEventParamHolderPix = slim_pix_nil;
	}
}

SLIM_API void
TUIEventHandler_EmitContextMenuEvent(TUIEventHandler *self, TAWSEventListener *in_listener,
									 slim_int in_x, slim_int in_y, slim_int in_button,
									 slim_int in_modifier, slim_int in_detail)
{
	TUIEvent event;
	slim_bool notify_dom;
	slim_pix param_holder_pix = self->fNextEventParamHolderPix;

	TUIEvent_InitContextMenuEvent(&event, self, in_listener, in_x, in_y, in_button, in_modifier, in_detail);
	if (TUIEventHandler_IsSafeMode(self))
		notify_dom = slim_false;
	else if (event.fBrowserPane && self->fDOMDefaultEventFilterProc[event.fEventType])
		notify_dom = (*self->fDOMDefaultEventFilterProc[event.fEventType])(self, &event);
	else
		notify_dom = slim_false;
	if (notify_dom)
		TAWSEventListener_OnContextMenuWithParam(in_listener, in_x, in_y, in_button, in_modifier, in_detail, param_holder_pix);
	else
		TUIEventHandler_CallRegisteredAppHandler(self, &event);

	if(param_holder_pix != slim_pix_nil){
		TBrowser_EventParamHolder_DelRef(self->fBrowser, self->fNextEventParamHolderPix);
		self->fNextEventParamHolderPix = slim_pix_nil;
	}
}

slim_bool
TUIEventHandler_CallRegisteredAppHandler(TUIEventHandler *self, TUIEvent *in_event)
{
	slim_bool notify_app, consumed = slim_false;

	if (self->fAppDefaultEventFilterProc[in_event->fEventType] &&
		self->fAppDefaultEventHandleProc[in_event->fEventType])
		notify_app = (*self->fAppDefaultEventFilterProc[in_event->fEventType])(self, in_event);
	else
		notify_app = slim_false;
	if (notify_app)
		consumed = !((*self->fAppDefaultEventHandleProc[in_event->fEventType])(self, in_event));
	if (consumed)
		TUIEvent_SetConsumedByApp(in_event);
#ifdef STB_PATCHES_DISABLE_APP_CONSUMING_KEY
	if(!self->fBrowser->fDisableAppConsuming){
		if (TUIEvent_IsCanceledByDOM(in_event))
			consumed = slim_true;
	}
#else 
	if (TUIEvent_IsCanceledByDOM(in_event))
			consumed = slim_true;
#endif /* STB_PATCHES_DISABLE_APP_CONSUMING_KEY*/
	return consumed;
}

SLIM_API slim_bool
UIEventFilter_DOMAccept(TUIEventHandler *in_handler, TUIEvent *in_event)
{
	if (TUIEvent_IsHandledByDOM(in_event))
		return slim_false;	/* remand event; DOM event handler has been already called */
	else
		return slim_true;
}

SLIM_API slim_bool
UIEventFilter_AppAccept(TUIEventHandler *in_handler, TUIEvent *in_event)
{
	return slim_true;
}

SLIM_API slim_bool
UIEventFilter_AppDefault(TUIEventHandler *in_handler, TUIEvent *in_event)
{
	slim_int listener_type;

	if (TUIEvent_IsCanceledByDOM(in_event))
		return slim_false;

	listener_type = TUIEvent_ListenerType(in_event);
	switch (listener_type) {
	case SLIM_NF_BRUIEV_BROWSER:
	case SLIM_NF_BRUIEV_WINDOW:
	case SLIM_NF_BRUIEV_PANE:
		return slim_true;
	default:
		return slim_false;
	}
}

SLIM_API TAWSControl
TUIEvent_AWSControl(TUIEvent *self)
{
	TPageDepot *depot;
	TPageInput *input;
	TAWSControl control;

	if (!self->fBrowserPane ||
		self->fListenerType != SLIM_NF_BRUIEV_CONTROL ||
		self->fPix == slim_pix_nil)
		return slim_nil;
	depot = &self->fBrowserPane->fPageDepot;
	input = TPageDepot_LocateItem(depot, self->fPix);
	control = input->uInputCommon.fAWSControl;
	TPageDepot_UnlocateItem(depot, self->fPix);
	return control;
}

#ifdef SLIM_CONFIG_USE_NSPLUGIN
SLIM_API TAWSEmbedWindow
TUIEvent_AWSEmbedWindow(TUIEvent *self)
{
	TNSPlugin *plugin;
	
	if (!self->fBrowserPane ||
		self->fListenerType != SLIM_NF_BRUIEV_EMBEDWINDOW ||
		self->fPix == slim_pix_nil)
		return slim_nil;
	plugin = TPageEditor_NSPlugin(TBrowserPane_PageEditor(self->fBrowserPane));
	return TNSPlugin_Window(plugin, self->fPix);
}
#endif

#define UIEVENT_HANDLER_NAVIPARAM_NAME SLIM_T("_NAVI_PARAM")
#define UIEVENT_HANDLER_NAVIPARAM_NAME_LEN (11)

SLIM_API slim_bool
TUIEventHandler_SetNextEventNavParam(TUIEventHandler *self, slim_int in_nav)
{
	return TUIEventHandler_SetNextEventUserParam(self, UIEVENT_HANDLER_NAVIPARAM_NAME, UIEVENT_HANDLER_NAVIPARAM_NAME_LEN, (slim_opaque)in_nav, slim_nil);
}

static void
UIEventHandler_BrowserEventParam_TidyValueProc(TBrowser *self, slim_opaque in_value, slim_opaque in_aux)
{
	TUIEventHandler *ui_eventhandler;
	UIEvent_TidyParamProc tidy_proc;

	ui_eventhandler = (TUIEventHandler *)self->fPageEditorClass.fUIEventHandler;
	tidy_proc = (UIEvent_TidyParamProc)(slim_int)in_aux; /* avoid compiler warning. can't cast data pointer to function pointer directly. (VC++6 warning C4055) */
	if(tidy_proc != slim_nil)
		(*tidy_proc)(ui_eventhandler, in_value);	
}

SLIM_API slim_bool
TUIEventHandler_SetNextEventUserParam(TUIEventHandler *self, slim_char *in_name, slim_int in_name_len, slim_opaque in_value, UIEvent_TidyParamProc in_tidy_proc)
{
	slim_pix pix;

	if(self->fNextEventParamHolderPix == slim_pix_nil){
		self->fNextEventParamHolderPix = TBrowser_NewEventParamHolder(self->fBrowser);
		if(self->fNextEventParamHolderPix == slim_pix_nil)
			return slim_false;
		TBrowser_EventParamHolder_AddRef(self->fBrowser, self->fNextEventParamHolderPix);
	}
	SLIM_ASSERT(self->fNextEventParamHolderPix != slim_pix_nil);

	TBrowser_DeleteEventParam(self->fBrowser, self->fNextEventParamHolderPix, in_name, in_name_len);
	pix = TBrowser_AppendEventParam(self->fBrowser, self->fNextEventParamHolderPix, in_name, in_name_len, in_value, UIEventHandler_BrowserEventParam_TidyValueProc, (slim_opaque)(slim_int)in_tidy_proc); /* avoid compiler warning. can't cast function pointer to data pointer directly. (VC++6 warning C4054) */
	if(pix == slim_pix_nil){
		return slim_false;
	}

	return slim_true;
}

SLIM_API void
TUIEventHandler_ClearNextEventUserParam(TUIEventHandler *self, slim_char *in_name, slim_int in_name_len)
{
	TBrowser_DeleteEventParam(self->fBrowser, self->fNextEventParamHolderPix, in_name, in_name_len);
}

SLIM_API void
TUIEventHandler_ClearNextEventAllParams(TUIEventHandler *self)
{
	if(self->fNextEventParamHolderPix != slim_pix_nil){
		TBrowser_EventParamHolder_DelRef(self->fBrowser, self->fNextEventParamHolderPix);
	}
	self->fNextEventParamHolderPix = slim_pix_nil;
}

SLIM_API slim_int
TUIEvent_NavParam(TUIEvent *self)
{
	slim_pix pix;

	if(self->fParamHolderPix == slim_pix_nil)
		return SLIM_NF_BRUIEV_NAV_NONE;
	pix = TBrowser_FindEventParam(self->fBrowser, self->fParamHolderPix, UIEVENT_HANDLER_NAVIPARAM_NAME, UIEVENT_HANDLER_NAVIPARAM_NAME_LEN);
	if(pix == slim_pix_nil)
		return SLIM_NF_BRUIEV_NAV_NONE;
	return (slim_int)TBrowser_EventParamValue(self->fBrowser, pix);
}

SLIM_API slim_int
TUIEvent_UserParam(TUIEvent *self, slim_char *in_name, slim_int in_name_len, slim_opaque *out_value)
{
	slim_pix pix;
	slim_opaque value;

	if(self->fParamHolderPix == slim_pix_nil)
		return SLIM_E_NOTFOUND;
	pix = TBrowser_FindEventParam(self->fBrowser, self->fParamHolderPix,in_name, in_name_len);
	if(pix == slim_pix_nil)
		return SLIM_E_NOTFOUND;
	if(out_value != slim_nil){
		value = TBrowser_EventParamValue(self->fBrowser, pix);
		*out_value = value;
	}
	return SLIM_E_OK;
}

