/*
	slim_dom_event.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/domevent.h>
#include <slim/private/www/domevent.h>
#include <slim/private/token/domev.h>

/* page event typeid -> module */

slim_int
PageEventTypeID_Module(slim_int in_typeid)
{
	switch(in_typeid) {
	case SLIM_PAGEEVENT_TYPEID_CLICK:
	case SLIM_PAGEEVENT_TYPEID_DBLCLICK:
	case SLIM_PAGEEVENT_TYPEID_MOUSEDOWN:
	case SLIM_PAGEEVENT_TYPEID_MOUSEUP:
	case SLIM_PAGEEVENT_TYPEID_MOUSEOVER:
	case SLIM_PAGEEVENT_TYPEID_MOUSEMOVE:
	case SLIM_PAGEEVENT_TYPEID_MOUSEOUT:
	case SLIM_PAGEEVENT_TYPEID_MOUSEWHEEL:
	case SLIM_PAGEEVENT_TYPEID_CONTEXTMENU:
	case SLIM_PAGEEVENT_TYPEID_XUL_MOUSESCROLL:
		return SLIM_DOMEVENT_MODULE_MOUSEEVENTS;
	case SLIM_PAGEEVENT_TYPEID_KEYPRESS:
	case SLIM_PAGEEVENT_TYPEID_KEYDOWN:
	case SLIM_PAGEEVENT_TYPEID_KEYUP:
		return SLIM_DOMEVENT_MODULE_KEYEVENTS;
	case SLIM_PAGEEVENT_TYPEID_FOCUSIN:
	case SLIM_PAGEEVENT_TYPEID_FOCUSOUT:
	case SLIM_PAGEEVENT_TYPEID_ACTIVATE:
		return SLIM_DOMEVENT_MODULE_UIEVENTS;
	case SLIM_PAGEEVENT_TYPEID_LOAD:
	case SLIM_PAGEEVENT_TYPEID_UNLOAD:
	case SLIM_PAGEEVENT_TYPEID_ABORT:
	case SLIM_PAGEEVENT_TYPEID_ERROR:
	case SLIM_PAGEEVENT_TYPEID_SELECT:
	case SLIM_PAGEEVENT_TYPEID_CHANGE:
	case SLIM_PAGEEVENT_TYPEID_SUBMIT:
	case SLIM_PAGEEVENT_TYPEID_RESET:
	case SLIM_PAGEEVENT_TYPEID_FOCUS:
	case SLIM_PAGEEVENT_TYPEID_BLUR:
	case SLIM_PAGEEVENT_TYPEID_RESIZE:
	case SLIM_PAGEEVENT_TYPEID_SCROLL:
		return SLIM_DOMEVENT_MODULE_HTMLEVENTS;
	case SLIM_PAGEEVENT_TYPEID_USER:
		return SLIM_DOMEVENT_MODULE_EVENTS;
#ifdef SLIM_CONFIG_USE_HBBTV
	case SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT:
	case SLIM_PAGEEVENT_TYPEID_ON_FULLSCREEN_CHANGE:
	case SLIM_PAGEEVENT_TYPEID_ON_CHANNEL_CHANGE_ERROR:
	case SLIM_PAGEEVENT_TYPEID_ON_PLAY_STATE_CHANGE:
	case SLIM_PAGEEVENT_TYPEID_ON_CHANNEL_CHANGE_SUCCEEDED:
	case SLIM_PAGEEVENT_TYPEID_ON_LOW_MEMORY:
	case SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_LOADED:
	case SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_UNLOADED:
	case SLIM_PAGEEVENT_TYPEID_ON_DOWNLOAD_STATE_CHANGE:
	case SLIM_PAGEEVENT_TYPEID_ON_PLAY_SPEED_CHANGED:
	case SLIM_PAGEEVENT_TYPEID_ON_PLAY_POSITION_CHANGED:
	case SLIM_PAGEEVENT_TYPEID_ON_RECORDING_EVENT:
	case SLIM_PAGEEVENT_TYPEID_ON_PROGRAMMES_CHANGED:
	case SLIM_PAGEEVENT_TYPEID_ON_PARENTAL_RATING_CHANGE:
	case SLIM_PAGEEVENT_TYPEID_ON_PARENTAL_RATING_ERROR:
	case SLIM_PAGEEVENT_TYPEID_ON_DRM_MESSAGE_RESULT:
	case SLIM_PAGEEVENT_TYPEID_ON_DRM_RIGHTS_ERROR:
	case SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE:
	case SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE_MESSAGE_RECEIVED:
		return SLIM_DOMEVENT_MODULE_STREAMEVENTS;
#endif
	default:
		return SLIM_DOMEVENT_MODULE_NONE;
	}
}

/* dom event */

static TDOMEvent
TDOMBind_NewDOMEvent(TDOMBind *self, slim_int in_module)
{
	TDOMEvent event;
	iTDOMEvent *ievent;
	event = (TDOMEvent)slim_handle_alloc(sizeof(iTDOMEvent));
	if (!event)
		return slim_nil;
	ievent = TDOMBind_LocateDOMEvent(self, event);
	ievent->fFlag = SLIM_FLAG_NONE;
	ievent->fModule = in_module;
	ievent->fPane = self->fSelfPane;
	slim_memset(&ievent->fPageEvent, 0, sizeof(TPageEvent));
	TDOMBind_UnlocateDOMEvent(self, event);
	return event;
}

static void
TDOMBind_DeleteDOMEvent(TDOMBind *self, TDOMEvent in_event)
{
	iTDOMEvent *ievent;

	ievent = TDOMBind_LocateDOMEvent(self, in_event);
	if (ievent->fPageEvent.u.Object.fEventTypeName) {
		TFixedString_Delete(ievent->fPageEvent.u.Object.fEventTypeName);
	}
	TDOMBind_UnlocateDOMEvent(self, in_event);
	slim_handle_free((slim_handle)in_event);
}

slim_int
DOMEvent_FindModule(slim_char *in_s, slim_int in_len)
{
	slim_int module;

	if (slim_ss_streq_ss(in_s, in_len, SLIM_T("UIEvents"), 8) ||
		slim_ss_streq_ss(in_s, in_len, SLIM_T("UIEvent"), 7)) {
		module = SLIM_DOMEVENT_MODULE_UIEVENTS;
	} else if (slim_ss_streq_ss(in_s, in_len, SLIM_T("MouseEvents"), 11) ||
		slim_ss_streq_ss(in_s, in_len, SLIM_T("MouseEvent"), 10)) {
		module = SLIM_DOMEVENT_MODULE_MOUSEEVENTS;
	} else if (slim_ss_streq_ss(in_s, in_len, SLIM_T("KeyEvents"), 9) ||
#ifdef SLIM_CONFIG_USE_HBBTV
		slim_ss_streq_ss(in_s, in_len, SLIM_T("KeyEvent"), 8) ||
		slim_ss_streq_ss(in_s, in_len, SLIM_T("KeyboardEvents"), 14) ||
		slim_ss_streq_ss(in_s, in_len, SLIM_T("KeyboardEvent"), 13)) {
#else
		slim_ss_streq_ss(in_s, in_len, SLIM_T("KeyEvent"), 8)) {
#endif
		module = SLIM_DOMEVENT_MODULE_KEYEVENTS;
#if 0 /* no support HTMLEvents */
	} else if (slim_ss_streq_ss(in_s, in_len, SLIM_T("HTMLEvents"), 10) ||
		slim_ss_streq_ss(in_s, in_len, SLIM_T("HTMLEvent"), 9)) {
		module = SLIM_DOMEVENT_MODULE_HTMLEVENTS;
#endif
	} else if (slim_ss_streq_ss(in_s, in_len, SLIM_T("Events"), 6) ||
		slim_ss_streq_ss(in_s, in_len, SLIM_T("Event"), 5)) {
		module = SLIM_DOMEVENT_MODULE_EVENTS;
#ifdef SLIM_CONFIG_USE_HBBTV
	} else if (slim_ss_streq_ss(in_s, in_len, SLIM_T("StreamEvents"), 12) ||
		slim_ss_streq_ss(in_s, in_len, SLIM_T("StreamEvent"), 11)) {
		module = SLIM_DOMEVENT_MODULE_STREAMEVENTS;
#endif
	} else {
		module = SLIM_DOMEVENT_MODULE_NONE;
	}
	return module;
}

static slim_int
TDOMBind_DOMEventInitEvent(TDOMBind *self, TDOMEvent in_domevent, slim_int in_type, slim_char *in_type_s, slim_int in_type_len,
	slim_bool in_can_bubble, slim_bool in_cancelable)
{
	iTDOMEvent *idomevent;
	TFixedString type_name;

	idomevent = TDOMBind_LockDOMEvent(self, in_domevent);
	if (PageEventTypeID_Module(in_type) != idomevent->fModule) {
		in_type = SLIM_PAGEEVENT_TYPEID_USER;
	}
	if (in_type == SLIM_PAGEEVENT_TYPEID_USER) {
		type_name = FixedString_NewSS(in_type_s, in_type_len);
		if (type_name == slim_nil) {
			TDOMBind_UnlockDOMEvent(self, in_domevent);
			return SLIM_E_NOMEM;
		}
	} else {
		type_name = slim_nil;
	}

	idomevent->fPageEvent.u.Object.fEventType = &cSlim_PageEventType[in_type];
	if (idomevent->fPageEvent.u.Object.fEventTypeName) {
		TFixedString_Delete(idomevent->fPageEvent.u.Object.fEventTypeName);
	}
	idomevent->fPageEvent.u.Object.fEventTypeName = type_name;
	idomevent->fPageEvent.u.Object.fCurrentFlag = SLIM_FLAG_NONE;
	if (in_can_bubble)
		idomevent->fPageEvent.u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_BUBBLESUP;
	if (in_cancelable)
		idomevent->fPageEvent.u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_CANCELABLE;
	TDOMBind_UnlockDOMEvent(self, in_domevent);
	return SLIM_E_OK;
}

/* dom event object */

static slim_char *TScriptEngine_DOMEventObjNameProc(TScriptEngineClass *in_engine_class, TDOMObj in_obj);
static void TScriptEngine_DOMEventObjFinalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj);
static slim_bool TScriptEngine_DOMEventObjPut(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *in_v, slim_int in_attr);

void
DOMBind_EventObjClass_Init(TDOMObjClass *in_class)
{
	slim_memset(in_class, 0, sizeof(TDOMObjClass));
	in_class->fID = SLIM_OBJCLASS_DOM_EVENT;
	in_class->fNameProc = TScriptEngine_DOMEventObjNameProc;
	in_class->fTypeofProc = TScriptEngine_DefaultTypeofProc;
	in_class->fGet = TScriptEngine_DefaultGet;
	in_class->fPut = TScriptEngine_DOMEventObjPut;
	in_class->fCanPut = TScriptEngine_DefaultCanPut;
	in_class->fHasProperty = TScriptEngine_DefaultHasProperty;
	in_class->fDelete = TScriptEngine_DefaultDelete;
	in_class->fDefaultValue = TScriptEngine_DefaultDefaultValue;

	in_class->fEnumerate = TScriptEngine_DefaultEnumerate;
	in_class->fFinalize = TScriptEngine_DOMEventObjFinalize;
	in_class->fDefineGetterSetter = TScriptEngine_DefaultDefineGetterSetter;
}

static void TScriptEngine_stopPropagation(TScriptEngine self, TDOMObj in_this, TDOMObj in_function, TDOMArgs *in_reg);
static void TScriptEngine_preventDefault(TScriptEngine self, TDOMObj in_this, TDOMObj in_function, TDOMArgs *in_reg);
static void TScriptEngine_initEvent(TScriptEngine self, TDOMObj in_this, TDOMObj in_function, TDOMArgs *in_reg);

void
DOMBind_EventObjMethodList_Init(TJSDelayCCodeObject *in_list)
{
	slim_memset(in_list, 0, sizeof(TJSDelayCCodeObject) * SLIM_DOMBIND_EVENTOBJ_METHODS);

	in_list[0].fDelayNewProc = in_list[1].fDelayNewProc = in_list[2].fDelayNewProc = JSDelayCCodeObject_New;
	in_list[0].fAttr = in_list[1].fAttr = in_list[2].fAttr = JS_A_DONTENUM;
	in_list[0].fCCodeInfo.fArgc = in_list[1].fCCodeInfo.fArgc = in_list[2].fCCodeInfo.fArgc = 0;

	in_list[0].fName = SLIM_TKNAM_DOMEA_stopPropagation;
	in_list[0].fLen = SLIM_TKLEN_DOMEA_stopPropagation;
	in_list[0].fCCodeInfo.fFuncName = in_list[0].fName;
	in_list[0].fCCodeInfo.fCCodeProc = TScriptEngine_stopPropagation;

	in_list[1].fName = SLIM_TKNAM_DOMEA_preventDefault;
	in_list[1].fLen = SLIM_TKLEN_DOMEA_preventDefault;
	in_list[1].fCCodeInfo.fFuncName = in_list[1].fName;
	in_list[1].fCCodeInfo.fCCodeProc = TScriptEngine_preventDefault;

	in_list[2].fName = SLIM_TKNAM_DOMEA_initEvent;
	in_list[2].fLen = SLIM_TKLEN_DOMEA_initEvent;
	in_list[2].fCCodeInfo.fFuncName = in_list[2].fName;
	in_list[2].fCCodeInfo.fCCodeProc = TScriptEngine_initEvent;
}

/* TDOMEventObj */

static slim_bool
ScriptEngine_IsDOMEventObj(TScriptEngineClass *self, TDOMObj in_obj)
{
	return (TDOMObj_Class(self, in_obj)->fNameProc == TScriptEngine_DOMEventObjNameProc);
}

slim_bool
ScriptEngine_DOMEventObjPeekValue(TScriptEngineClass *self, TDOMObj in_obj, TDOMBind **out_bind,
	TDOMEvent *out_event)
{
	TDOMValue v;

	if (!ScriptEngine_IsDOMEventObj(self, in_obj))
		return slim_false;
	TDOMObj_DOMValue(self, in_obj, &v);
	SLIM_ASSERT(v.uObject.fType == JS_PRM_USERDATA);
	*out_bind = (TDOMBind*)v.uUserData.fUserData2;
	*out_event = (TDOMEvent)v.uUserData.fUserData;
	return slim_true;
}

/* DOMEventObj Class */

static void
TPageDepot_SetClearEventFlag(TPageDepot *self, slim_opaque in_thrd, slim_opaque in_obj,
							 slim_int in_set_flag, slim_int in_clear_flag)
{
	slim_pix event_pix, page_thread_pix;
	TPageEvent *event;
	TPageThread_Event *page_thread;

	/* Ugh!: check first event pix and first script pix */
	event_pix = TPageDepot_FirstChild(self, self->fEventList);
	if (event_pix) {
		page_thread_pix = TPageDepot_FirstChild(self, event_pix);
		if (page_thread_pix) {
			page_thread = TPageDepot_LocateItem(self, page_thread_pix);
			if (page_thread->fThread == in_thrd && page_thread->fEventObject == in_obj) {
				event = TPageDepot_LocateItem(self, event_pix);
				event->u.Object.fCurrentFlag |= in_set_flag;
				event->u.Object.fCurrentFlag &= ~in_clear_flag;
				TPageDepot_UnlocateItem(self, event_pix);
			}
			TPageDepot_UnlocateItem(self, page_thread_pix);
		}
	}
}

static void
TPageDepot_SetEventReturnValue(TPageDepot *self, slim_opaque in_thrd, slim_opaque in_obj, TDOMValue *in_v)
{
	slim_pix event_pix, page_thread_pix;
	TPageEvent *event;
	TPageThread_Event *page_thread;
	slim_bool b;

	/* Ugh!: check first event pix and first script pix */
	event_pix = TPageDepot_FirstChild(self, self->fEventList);
	if (event_pix) {
		page_thread_pix = TPageDepot_FirstChild(self, event_pix);
		if (page_thread_pix) {
			page_thread = TPageDepot_LocateItem(self, page_thread_pix);
			if (page_thread->fThread == in_thrd && page_thread->fEventObject == in_obj) {
				event = TPageDepot_LocateItem(self, event_pix);
				if (event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_MOUSEOVER) {
					b = (TDOMValue_IsBool(in_v) && TDOMValue_IsTrue(in_v));
				} else {
					b = !TDOMValue_ToBoolean(in_v);
				}
				if (b)
					event->u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_CANCEL_BY_RETVAL;
				else
					event->u.Object.fCurrentFlag &= ~SLIM_PAGEEVENT_FLAG_CANCEL_BY_RETVAL;
				TPageDepot_UnlocateItem(self, event_pix);
			}
			TPageDepot_UnlocateItem(self, page_thread_pix);
		}
	}
}

static slim_char*
TScriptEngine_DOMEventObjNameProc(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	return SLIM_T("Event");
}

static slim_bool
TScriptEngine_DOMEventObjPut(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *in_v, slim_int in_attr)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TDOMBind *bind;
	TDOMEvent domevent;
	TBrowserPane *pane;
	slim_bool v;
	
	if (!ScriptEngine_DOMEventObjPeekValue(engine_class, in_obj, &bind, &domevent)) {
		TScriptEngine_SetTypeError(self);
		return slim_true;
	}
	if (TFixedString_EqualSS(in_prop, SLIM_TKNAM_DOMEA_cancelBubble, SLIM_TKLEN_DOMEA_cancelBubble)) {
		pane = TDOMBind_DOMEventPane(bind, domevent);
		v = TDOMValue_ToBoolean(in_v);
		TPageDepot_SetClearEventFlag(&pane->fPageDepot, (slim_opaque)self, (slim_opaque)in_obj,
			(v ? SLIM_PAGEEVENT_FLAG_STOPPED : SLIM_FLAG_NONE),
			(v ? SLIM_FLAG_NONE : SLIM_PAGEEVENT_FLAG_STOPPED));
	} else if (TFixedString_EqualSS(in_prop, SLIM_TKNAM_DOMEA_returnValue, SLIM_TKLEN_DOMEA_returnValue)) {
		pane = TDOMBind_DOMEventPane(bind, domevent);
		TPageDepot_SetEventReturnValue(&pane->fPageDepot, (slim_opaque)self, (slim_opaque)in_obj, in_v);
	}
	return TScriptEngine_DefaultPut(self, in_obj, in_prop, in_v, in_attr);
}

static void
TScriptEngine_DOMEventObjFinalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMBind *bind;
	TDOMEvent domevent;

	SLIM_VERIFY(ScriptEngine_DOMEventObjPeekValue(in_engine_class, in_obj, &bind, &domevent));
	TDOMBind_DeleteDOMEvent(bind, domevent);
}

/* DOMEventObj Method */
/*	in_this.stopPropagation(); */

static void
TScriptEngine_stopPropagation(TScriptEngine self, TDOMObj in_this, TDOMObj in_function,
							  TDOMArgs *in_reg)
{
	TScriptEngineClass *classe;
	TBrowserPane *pane;
	TDOMBind *bind;
	TDOMEvent domevent;

	classe = TScriptEngine_Class(self);
	if (ScriptEngine_DOMEventObjPeekValue(classe, in_this, &bind, &domevent)) {
		pane = TDOMBind_DOMEventPane(bind, domevent);
		TPageDepot_SetClearEventFlag(&pane->fPageDepot, (slim_opaque)self, (slim_opaque)in_this,
			SLIM_PAGEEVENT_FLAG_STOPPED, SLIM_FLAG_NONE);
	}
	TScriptEngine_SetReturn_void(self);
}

static void
TScriptEngine_preventDefault(TScriptEngine self, TDOMObj in_this, TDOMObj in_function,
							 TDOMArgs *in_reg)
{
	TScriptEngineClass *classe;
	TBrowserPane *pane;
	TDOMBind *bind;
	TDOMEvent domevent;

	classe = TScriptEngine_Class(self);
	if (ScriptEngine_DOMEventObjPeekValue(classe, in_this, &bind, &domevent)) {
		pane = TDOMBind_DOMEventPane(bind, domevent);
		TPageDepot_SetClearEventFlag(&pane->fPageDepot, (slim_opaque)self, (slim_opaque)in_this,
			SLIM_PAGEEVENT_FLAG_CANCELED, SLIM_FLAG_NONE);
	}
	TScriptEngine_SetReturn_void(self);
}

static void
TScriptEngine_initEvent(TScriptEngine self, TDOMObj in_this, TDOMObj in_function,
							  TDOMArgs *in_reg)
{
	TScriptEngineClass *classe;
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;
	TDOMString dom_str;
	slim_bool can_bubble, cancelable;
	slim_char *type_s;
	slim_int type, type_len, err;

	classe = TScriptEngine_Class(self);
	if (!ScriptEngine_DOMEventObjPeekValue(classe, in_this, &bind, &domevent)) {
		TScriptEngine_SetReturn_void(self);
		return;
	}
	dom_str = TDOMArgs_ToString(self, in_reg, 0);
	if (!dom_str)
		return;
	type_s = TDOMString_Lock(dom_str);
	type_len = TDOMString_Length(dom_str);
	type = DOMUtil_FindEventType(&type_s, &type_len, slim_false);
	SLIM_ASSERT(type != SLIM_PAGEEVENT_TYPEID_NONE);
	can_bubble = TDOMArgs_ToBoolean(self, in_reg, 1);
	cancelable = TDOMArgs_ToBoolean(self, in_reg, 2);
	err = TDOMBind_DOMEventInitEvent(bind, domevent, type, type_s, type_len, can_bubble, cancelable);
	TDOMString_Unlock(dom_str);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	SLIM_ASSERT(err == SLIM_E_OK);
	idomevent = TDOMBind_LockDOMEvent(bind, domevent);
	TScriptEngine_DOMEventObjInitEvent(self, in_this, &idomevent->fPageEvent, slim_nil);
	TDOMBind_UnlockDOMEvent(bind, domevent);
	TScriptEngine_SetReturn_void(self);
}


enum {
	SLIM_DOMBIND_MOUSEEVENT_METHODS = 1
};

static void TScriptEngine_InitMouseEvent(TScriptEngine self, TDOMObj in_event_obj, TDOMObj in_function, TDOMArgs *in_reg);
SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSLIM_DOM_MouseEvent_BindMethod[SLIM_DOMBIND_MOUSEEVENT_METHODS] =
{
	{JSDelayCCodeObject_New, SLIM_TKNAM_DOMEA_initMouseEvent, SLIM_TKLEN_DOMEA_initMouseEvent, JS_A_DONTENUM, {SLIM_TKNAM_DOMEA_initMouseEvent, TScriptEngine_InitMouseEvent, 15, slim_nil}}
};

#ifdef SLIM_CONFIG_USE_HBBTV
enum {
	SLIM_DOMBIND_KEYEVENT_METHODS = 1
};

static void TScriptEngine_InitKeyEvent(TScriptEngine self, TDOMObj in_event_obj, TDOMObj in_function, TDOMArgs *in_reg);
SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSLIM_DOM_KeyEvent_BindMethod[SLIM_DOMBIND_KEYEVENT_METHODS] =
{
	{JSDelayCCodeObject_New, SLIM_TKNAM_DOMEA_initKeyEvent, SLIM_TKLEN_DOMEA_initKeyEvent, JS_A_DONTENUM, {SLIM_TKNAM_DOMEA_initKeyEvent, TScriptEngine_InitKeyEvent, 10, slim_nil}}
};
#endif

TDOMObj
TScriptEngine_NewDOMEventObj(TScriptEngine self, slim_int in_module, TDOMBind *in_bind)
{
	TDOMObj obj, context_object;
	TJSClass *classe;
	TJSValue v;
	TDOMEvent domevent;
	classe = TJSThread_JSClass(self);

	domevent = TDOMBind_NewDOMEvent(in_bind, in_module);
	if (!domevent) {
		TScriptEngine_SetMemoryError(self);
		return TDOMObj_Nil;
	}

	context_object = TDOMBind_ContextObject(in_bind);
	obj = JSObjectObject_New(self, context_object, JS_OBJ_GCLOCK);
	if (!obj) {
		TDOMBind_DeleteDOMEvent(in_bind, domevent);
		return TDOMObj_Nil;
	}
	TJSObject_SetClass(classe, obj, &in_bind->fClass->fDOMEventObjClass);
	v.uBase.fType = JS_PRM_USERDATA;
	v.uUserData.fUserData = (slim_opaque)domevent;
	v.uUserData.fUserData2 = (slim_opaque)in_bind;
	TJSObject_SetValue(classe, obj, &v);
	/* methods */
	TJSObject_PutDelayCCodeObj(self, obj, context_object, in_bind->fClass->fDOMEventObj_MethodList, SLIM_DOMBIND_EVENTOBJ_METHODS);
	if (in_module == SLIM_DOMEVENT_MODULE_MOUSEEVENTS) {
		TJSObject_PutDelayCCodeObj(self, obj, context_object, (TJSDelayCCodeObject*)cSLIM_DOM_MouseEvent_BindMethod, SLIM_DOMBIND_MOUSEEVENT_METHODS);
	}
#ifdef SLIM_CONFIG_USE_HBBTV
	if (in_module == SLIM_DOMEVENT_MODULE_KEYEVENTS) {
		TJSObject_PutDelayCCodeObj(self, obj, context_object, (TJSDelayCCodeObject*)cSLIM_DOM_KeyEvent_BindMethod, SLIM_DOMBIND_KEYEVENT_METHODS);
	}
#endif
	return obj;
}

void
ScriptEngine_DOMEventObjSetFlag(TScriptEngineClass *classe, TDOMObj in_event_obj, slim_int in_flag)
{
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;

	SLIM_VERIFY(ScriptEngine_DOMEventObjPeekValue(classe, in_event_obj, &bind, &domevent));
	idomevent = TDOMBind_LocateDOMEvent(bind, domevent);
	idomevent->fFlag |= in_flag;
	TDOMBind_UnlocateDOMEvent(bind, domevent);
}

slim_int
ScriptEngine_DOMEventObjFlag(TScriptEngineClass *classe, TDOMObj in_event_obj)
{
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;
	slim_int flag;

	SLIM_VERIFY(ScriptEngine_DOMEventObjPeekValue(classe, in_event_obj, &bind, &domevent));
	idomevent = TDOMBind_LocateDOMEvent(bind, domevent);
	flag = idomevent->fFlag;
	TDOMBind_UnlocateDOMEvent(bind, domevent);
	return flag;
}

/* InitEvent */

void
TScriptEngine_DOMEventObjInitEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target)
{
/* currentTarget and eventPhase is set in TScriptEngine_DOMEventObjPrepareDispatch. */
/*
	Introduced in DOM Level 2:
interface Event {
	PhaseType
  const unsigned short      CAPTURING_PHASE                = 1;
  const unsigned short      AT_TARGET                      = 2;
  const unsigned short      BUBBLING_PHASE                 = 3;

  readonly attribute DOMString        type;
  readonly attribute EventTarget      target;
  readonly attribute EventTarget      currentTarget;
  readonly attribute unsigned short   eventPhase;
  readonly attribute boolean          bubbles;
  readonly attribute boolean          cancelable;
  readonly attribute DOMTimeStamp     timeStamp;
  void               stopPropagation();
  void               preventDefault();
           attribute boolean         cancelBubble;
           attribute boolean         returnValue;
  void               initEvent(in DOMString eventTypeArg, 
                               in boolean canBubbleArg, 
                               in boolean cancelableArg);
};
 */
	TDOMValue v;
	slim_char *event_type;
	slim_bool can_bubble, cancelable;
	TScriptEngineClass *classe;
	slim_time current_time;
	slim_int len;

	classe = TScriptEngine_Class(self);

	/* canBubble */
	can_bubble = in_event->u.Object.fCurrentFlag & SLIM_PAGEEVENT_FLAG_BUBBLESUP;
	/* cancelable */
	cancelable = in_event->u.Object.fCurrentFlag & SLIM_PAGEEVENT_FLAG_CANCELABLE;

	TDOMValue_SetInt(&v, SLIM_PAGEEVENT_PHASE_CAPTURING_PHASE);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_CAPTURING_PHASE,
		SLIM_TKLEN_DOMEA_CAPTURING_PHASE, &v, JS_A_READONLY);
	TDOMValue_SetInt(&v, SLIM_PAGEEVENT_PHASE_AT_TARGET);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_AT_TARGET,
		SLIM_TKLEN_DOMEA_AT_TARGET, &v, JS_A_READONLY);
	TDOMValue_SetInt(&v, SLIM_PAGEEVENT_PHASE_BUBBLING_PHASE);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_BUBBLING_PHASE,
		SLIM_TKLEN_DOMEA_BUBBLING_PHASE, &v, JS_A_READONLY);

	/* type */
	if (in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_USER) {
		event_type = TFixedString_Lock(in_event->u.Object.fEventTypeName);
		len = slim_strlen(event_type);
	} else {
		event_type = DOMEventInfo_GetItemName(in_event->u.Object.fEventType->fID);
		len = DOMEventInfo_GetItemNameLen(in_event->u.Object.fEventType->fID);
	}
	TJSObject_PutSS_SS(self, in_event_obj, SLIM_TKNAM_DOMEA_type,
		SLIM_TKLEN_DOMEA_type, event_type, len, JS_A_READONLY);
	if (in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_USER) {
		TFixedString_Unlock(in_event->u.Object.fEventTypeName);
	}
	/* target */
	if (in_target) {
		TDOMValue_SetObj(&v, classe, in_target);
	} else {
		TDOMValue_SetNull(&v);
	}
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_target,
		SLIM_TKLEN_DOMEA_target, &v, JS_A_READONLY);
	/* srcElement(IE) */
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_srcElement,
		SLIM_TKLEN_DOMEA_srcElement, &v, JS_A_READONLY);
	/* bubbles */
	TDOMValue_SetBool(&v, can_bubble);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_bubbles,
		SLIM_TKLEN_DOMEA_bubbles, &v, JS_A_READONLY);
	/* cancelable */
	TDOMValue_SetBool(&v, cancelable);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_cancelable,
		SLIM_TKLEN_DOMEA_cancelable, &v, JS_A_READONLY);
	/* cancelBubble */
	TDOMValue_SetBool(&v, slim_false);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_cancelBubble,
		SLIM_TKLEN_DOMEA_cancelBubble, &v, JS_A_NORMAL);

	/* returnValue; initial value is undefined */
	/* timeStamp */
	if (slim_time_currenttime(&current_time)) {
		TJSValue_SetTime(&v, slim_true, &current_time, TJSThread_Context(self));
	} else {
		TDOMValue_SetInt(&v, 0);
	}
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_timeStamp,
		SLIM_TKLEN_DOMEA_timeStamp, &v, JS_A_READONLY);
}


#ifdef SLIM_CONFIG_USE_HBBTV

/* InitStreamEvent */

static SLIM_ROM struct {
	slim_int typeid;
	slim_int nparams;
	HBBTVParamsInfo params[HBBTV_MAX_PARAMS_NUMBER];
} sPageEventTypesIds[] = {
	SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT,             4, {
		{ HBBTV_EVENT_PARAM_STRING, SLIM_TKNAM_DOMEA_name,         SLIM_TKLEN_DOMEA_name           },
		{ HBBTV_EVENT_PARAM_STRING, SLIM_TKNAM_DOMEA_data,         SLIM_TKLEN_DOMEA_data           },
		{ HBBTV_EVENT_PARAM_STRING, SLIM_TKNAM_DOMEA_text,         SLIM_TKLEN_DOMEA_text           },
		{ HBBTV_EVENT_PARAM_STRING, SLIM_TKNAM_DOMEA_status,       SLIM_TKLEN_DOMEA_status         },
		},
	SLIM_PAGEEVENT_TYPEID_ON_FULLSCREEN_CHANGE,        0, {
		{ 0 },
		},
	SLIM_PAGEEVENT_TYPEID_ON_CHANNEL_CHANGE_ERROR,     2, {
		{ HBBTV_EVENT_PARAM_OBJ,    SLIM_TKNAM_DOMEA_channel,      SLIM_TKLEN_DOMEA_channel        },
		{ HBBTV_EVENT_PARAM_INT,    SLIM_TKNAM_DOMEA_error,        SLIM_TKLEN_DOMEA_error          },
		},
	SLIM_PAGEEVENT_TYPEID_ON_PLAY_STATE_CHANGE,        2, {
		{ HBBTV_EVENT_PARAM_INT,    SLIM_TKNAM_DOMEA_state,        SLIM_TKLEN_DOMEA_state          },
		{ HBBTV_EVENT_PARAM_INT,    SLIM_TKNAM_DOMEA_error,        SLIM_TKLEN_DOMEA_error          },
		},
	SLIM_PAGEEVENT_TYPEID_ON_CHANNEL_CHANGE_SUCCEEDED, 1, {
		{ HBBTV_EVENT_PARAM_OBJ,    SLIM_TKNAM_DOMEA_channel,      SLIM_TKLEN_DOMEA_channel        },
		},
	SLIM_PAGEEVENT_TYPEID_ON_LOW_MEMORY,               0, {
		{ 0 },
		},
	SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_LOADED,       1, {
		{ HBBTV_EVENT_PARAM_OBJ,    SLIM_TKNAM_DOMEA_application,         SLIM_TKLEN_DOMEA_application    },
		},
	SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_UNLOADED,     1, {
		{ HBBTV_EVENT_PARAM_OBJ,    SLIM_TKNAM_DOMEA_application,         SLIM_TKLEN_DOMEA_application    },
		},
	SLIM_PAGEEVENT_TYPEID_ON_DOWNLOAD_STATE_CHANGE,    3, {
		{ HBBTV_EVENT_PARAM_OBJ,    SLIM_TKNAM_DOMEA_download,     SLIM_TKLEN_DOMEA_download       },
		{ HBBTV_EVENT_PARAM_INT,    SLIM_TKNAM_DOMEA_state,        SLIM_TKLEN_DOMEA_state          },
		{ HBBTV_EVENT_PARAM_INT,    SLIM_TKNAM_DOMEA_reason,       SLIM_TKLEN_DOMEA_reason         },
		},
	SLIM_PAGEEVENT_TYPEID_ON_PLAY_SPEED_CHANGED,       1, {
		{ HBBTV_EVENT_PARAM_DOUBLE,    SLIM_TKNAM_DOMEA_speed,        SLIM_TKLEN_DOMEA_speed          },
		},
	SLIM_PAGEEVENT_TYPEID_ON_PLAY_POSITION_CHANGED,    1, {
		{ HBBTV_EVENT_PARAM_INT,    SLIM_TKNAM_DOMEA_position,     SLIM_TKLEN_DOMEA_position       },
		},
	SLIM_PAGEEVENT_TYPEID_ON_RECORDING_EVENT,          3, {
		{ HBBTV_EVENT_PARAM_INT,    SLIM_TKNAM_DOMEA_state,        SLIM_TKLEN_DOMEA_state          },
		{ HBBTV_EVENT_PARAM_INT,    SLIM_TKNAM_DOMEA_error,        SLIM_TKLEN_DOMEA_error          },
		{ HBBTV_EVENT_PARAM_STRING, SLIM_TKNAM_DOMEA_recordingId,  SLIM_TKLEN_DOMEA_recordingId    },
		},
	SLIM_PAGEEVENT_TYPEID_ON_PROGRAMMES_CHANGED,       0, {
		{ 0 },
		},
	SLIM_PAGEEVENT_TYPEID_ON_PARENTAL_RATING_CHANGE,   3, {
		{ HBBTV_EVENT_PARAM_STRING_OPTIONAL,     SLIM_TKNAM_DOMEA_contentID,    SLIM_TKLEN_DOMEA_contentID      },
		{ HBBTV_EVENT_PARAM_OBJ,    SLIM_TKNAM_DOMEA_rating,       SLIM_TKLEN_DOMEA_rating         },
		{ HBBTV_EVENT_PARAM_STRING_OPTIONAL,     SLIM_TKNAM_DOMEA_DRMSystemID,  SLIM_TKLEN_DOMEA_DRMSystemID    },
		},
	SLIM_PAGEEVENT_TYPEID_ON_PARENTAL_RATING_ERROR,    3, {
		{ HBBTV_EVENT_PARAM_STRING_OPTIONAL,     SLIM_TKNAM_DOMEA_contentID,    SLIM_TKLEN_DOMEA_contentID      },
		{ HBBTV_EVENT_PARAM_OBJ,	SLIM_TKNAM_DOMEA_rating,	   SLIM_TKLEN_DOMEA_rating         },
		{ HBBTV_EVENT_PARAM_STRING_OPTIONAL,     SLIM_TKNAM_DOMEA_DRMSystemID,  SLIM_TKLEN_DOMEA_DRMSystemID    },
		},
	SLIM_PAGEEVENT_TYPEID_ON_DRM_MESSAGE_RESULT,    3, {
		{ HBBTV_EVENT_PARAM_STRING,	SLIM_TKNAM_DOMEA_resultMsg,		SLIM_TKLEN_DOMEA_resultMsg	},
		{ HBBTV_EVENT_PARAM_STRING,	SLIM_TKNAM_DOMEA_resultMsg,		SLIM_TKLEN_DOMEA_resultMsg	},
		{ HBBTV_EVENT_PARAM_INT,	SLIM_TKNAM_DOMEA_resultCode,	SLIM_TKLEN_DOMEA_resultCode	},
		}
/*,
	SLIM_PAGEEVENT_TYPEID_ON_DRM_RIGHTS_ERROR,    4, {
		{ HBBTV_EVENT_PARAM_STRING,	SLIM_TKNAM_DOMEA_resultMsg,		SLIM_TKLEN_DOMEA_resultMsg	},
		{ HBBTV_EVENT_PARAM_STRING,	SLIM_TKNAM_DOMEA_resultMsg,		SLIM_TKLEN_DOMEA_resultMsg	},
		{ HBBTV_EVENT_PARAM_INT,	SLIM_TKNAM_DOMEA_resultCode,	SLIM_TKLEN_DOMEA_resultCode	},
		},
	SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE,    2, {
		{ HBBTV_EVENT_PARAM_STRING,	SLIM_TKNAM_DOMEA_resultMsg,		SLIM_TKLEN_DOMEA_resultMsg	},
		{ HBBTV_EVENT_PARAM_STRING,	SLIM_TKNAM_DOMEA_resultMsg,		SLIM_TKLEN_DOMEA_resultMsg	},
		{ HBBTV_EVENT_PARAM_INT,	SLIM_TKNAM_DOMEA_resultCode,	SLIM_TKLEN_DOMEA_resultCode	},
		},
	SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE_MESSAGE_RECEIVED,    3, {
		{ HBBTV_EVENT_PARAM_STRING,	SLIM_TKNAM_DOMEA_resultMsg,		SLIM_TKLEN_DOMEA_resultMsg	},
		{ HBBTV_EVENT_PARAM_STRING,	SLIM_TKNAM_DOMEA_resultMsg,		SLIM_TKLEN_DOMEA_resultMsg	},
		{ HBBTV_EVENT_PARAM_INT,	SLIM_TKNAM_DOMEA_resultCode,	SLIM_TKLEN_DOMEA_resultCode	},
}*/
};

slim_int HBBTVEvent_GetNumberOfParameters(slim_int in_typeid)
{
	SLIM_ASSERT(SLIM_PAGEEVENT_IS_HBBTV_EVENT(in_typeid));
	return sPageEventTypesIds[in_typeid-SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT].nparams;
}

SLIM_ROM HBBTVParamsInfo* HBBTVEvent_GetParametersInfo(slim_int in_typeid, slim_int param)
{
	SLIM_ROM HBBTVParamsInfo* result;
	SLIM_ASSERT(SLIM_PAGEEVENT_IS_HBBTV_EVENT(in_typeid));
	SLIM_ASSERT(param < HBBTVEvent_GetNumberOfParameters(in_typeid));
	result = &sPageEventTypesIds[in_typeid-SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT].params[param];

	SLIM_ASSERT(result->attr != slim_nil);

	return result;
}


void
TScriptEngine_DOMEventObjInitStreamEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target)
{
/* currentTarget and eventPhase is set in TScriptEngine_DOMEventObjPrepareDispatch. */
/*
	Introduced in DOM Level 2:
interface Event {
	PhaseType
  const unsigned short      CAPTURING_PHASE                = 1;
  const unsigned short      AT_TARGET                      = 2;
  const unsigned short      BUBBLING_PHASE                 = 3;

  readonly attribute DOMString        type;
  readonly attribute EventTarget      target;
  readonly attribute EventTarget      currentTarget;
  readonly attribute unsigned short   eventPhase;
  readonly attribute boolean          bubbles;
  readonly attribute boolean          cancelable;
  readonly attribute DOMTimeStamp     timeStamp;
  void               stopPropagation();
  void               preventDefault();
           attribute boolean         cancelBubble;
           attribute boolean         returnValue;
  void               initEvent(in DOMString eventTypeArg, 
                               in boolean canBubbleArg, 
                               in boolean cancelableArg);
};
 */
	TDOMValue v;
	slim_char *event_type;
	slim_bool can_bubble, cancelable;
	TScriptEngineClass *classe;
	slim_time current_time;
	slim_int len;
	TTree     *fDataTree   = &in_event->u.Stream.fDataTree;
	slim_pix   pixval;
	slim_byte *val;
	slim_opaque valp;
	int i = 0;
	SLIM_ROM HBBTVParamsInfo *paramInfo;
	TJSObject obj;
	TJSClass* jsclass;
	TDOMString str;

	SLIM_ASSERT(SLIM_PAGEEVENT_IS_HBBTV_EVENT(in_event->u.Stream.fEventType->fID));

	classe = TScriptEngine_Class(self);

	/* canBubble */
	can_bubble = in_event->u.Stream.fCurrentFlag & SLIM_PAGEEVENT_FLAG_BUBBLESUP;
	/* cancelable */
	cancelable = in_event->u.Stream.fCurrentFlag & SLIM_PAGEEVENT_FLAG_CANCELABLE;

	SLIM_ASSERT(!can_bubble);
	SLIM_ASSERT(!cancelable);

	TDOMValue_SetInt(&v, SLIM_PAGEEVENT_PHASE_CAPTURING_PHASE);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_CAPTURING_PHASE,
		SLIM_TKLEN_DOMEA_CAPTURING_PHASE, &v, JS_A_READONLY);
	TDOMValue_SetInt(&v, SLIM_PAGEEVENT_PHASE_AT_TARGET);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_AT_TARGET,
		SLIM_TKLEN_DOMEA_AT_TARGET, &v, JS_A_READONLY);
	TDOMValue_SetInt(&v, SLIM_PAGEEVENT_PHASE_BUBBLING_PHASE);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_BUBBLING_PHASE,
		SLIM_TKLEN_DOMEA_BUBBLING_PHASE, &v, JS_A_READONLY);

	/* type */
	event_type = DOMEventInfo_GetItemName(in_event->u.Object.fEventType->fID);
	len = DOMEventInfo_GetItemNameLen(in_event->u.Object.fEventType->fID);

	TJSObject_PutSS_SS(self, in_event_obj, SLIM_TKNAM_DOMEA_type,
		SLIM_TKLEN_DOMEA_type, event_type, len, JS_A_READONLY);

	/* target */
	if (in_target) {
		TDOMValue_SetObj(&v, classe, in_target);
	} else {
		TDOMValue_SetNull(&v);
	}
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_target,
		SLIM_TKLEN_DOMEA_target, &v, JS_A_READONLY);
	/* srcElement(IE) */
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_srcElement,
		SLIM_TKLEN_DOMEA_srcElement, &v, JS_A_READONLY);
	/* bubbles */
	TDOMValue_SetBool(&v, can_bubble);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_bubbles,
		SLIM_TKLEN_DOMEA_bubbles, &v, JS_A_READONLY);
	/* cancelable */
	TDOMValue_SetBool(&v, cancelable);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_cancelable,
		SLIM_TKLEN_DOMEA_cancelable, &v, JS_A_READONLY);
	/* cancelBubble */
	TDOMValue_SetBool(&v, slim_false);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_cancelBubble,
		SLIM_TKLEN_DOMEA_cancelBubble, &v, JS_A_NORMAL);

	/* HBBTV specific attributes */
	if(TTree_Root(fDataTree)) {
		pixval = TTree_FirstChild(fDataTree, TTree_Root(fDataTree));
		while (pixval) {
			SLIM_ASSERT(i < HBBTVEvent_GetNumberOfParameters(in_event->u.Stream.fEventType->fID));
			paramInfo = HBBTVEvent_GetParametersInfo(in_event->u.Stream.fEventType->fID, i);

			/* Create value structure */
			val = TTree_LockItem(fDataTree, pixval);
			valp = *((slim_opaque*)val);
			switch(paramInfo->type)
			{
			case HBBTV_EVENT_PARAM_INT:
				TDOMValue_SetInt(&v, (slim_int)valp);
				break;
			case HBBTV_EVENT_PARAM_DOUBLE:
				{
				slim_double doubleParam = SLIM_DECIMAL_FIXED_POINT_INT((slim_int)valp) + SLIM_DECIMAL_FIXED_POINT_FRAC((slim_int)valp)/1000.0f;
				TDOMValue_SetDouble(&v, doubleParam);
				}
				break;
			case HBBTV_EVENT_PARAM_STRING:
				/* This parameter is not optional, this is a programming error */
				SLIM_ASSERT(valp);
				/* fallthrough */
			case HBBTV_EVENT_PARAM_STRING_OPTIONAL:
				if(valp) {
					str = DOMString_NewTS((TString)valp);
					TDOMValue_SetDOMString(&v, str);
				} else {
					TDOMValue_SetUndefined(&v);
				}
				break;
			case HBBTV_EVENT_PARAM_OBJ:
				jsclass = (TJSClass*)valp;
				TTree_UnlockItem(fDataTree, pixval);
				pixval = TTree_Next(fDataTree, pixval);
				SLIM_ASSERT(pixval);
				val = TTree_LockItem(fDataTree, pixval);
				valp = *((slim_opaque*)val);
				/* prevent crash if no event parameter is specified */
				if(valp) {
					obj = (TJSObject)valp;
					TDOMValue_SetObj(&v, jsclass, obj);
				} else {
					TDOMValue_SetUndefined(&v);
				}
				break;
			default:
				SLIM_ASSERT(slim_false);
				break;
			}

			TTree_UnlockItem(fDataTree, pixval);

			/* Assign value to event property */
			if(!TJSObject_PutSS(self, in_event_obj, paramInfo->attr, paramInfo->attrlen, &v, JS_A_READONLY)) {
				break;
			}

			/* Next item in list */
			pixval = TTree_Next(fDataTree, pixval);
			i++;
		}
	}

	/* returnValue; initial value is undefined */
	/* timeStamp */
	if (slim_time_currenttime(&current_time)) {
		TJSValue_SetTime(&v, slim_true, &current_time, TJSThread_Context(self));
	} else {
		TDOMValue_SetInt(&v, 0);
	}
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_timeStamp,
		SLIM_TKLEN_DOMEA_timeStamp, &v, JS_A_READONLY);
}

#endif /* SLIM_CONFIG_USE_HBBTV */

/* initMouseEvent */

static void
TScriptEngine_InitMouseEvent(TScriptEngine self, TDOMObj in_event_obj, TDOMObj in_function, TDOMArgs *in_reg)
{
/*
   Introduced in DOM Level 2:
  interface MouseEvent : UIEvent {
    readonly attribute long             screenX;
    readonly attribute long             screenY;
    readonly attribute long             clientX;
    readonly attribute long             clientY;
    readonly attribute boolean          ctrlKey;
    readonly attribute boolean          shiftKey;
    readonly attribute boolean          altKey;
    readonly attribute boolean          metaKey;
    readonly attribute unsigned short   button;
    readonly attribute EventTarget      relatedTarget;
    void               initMouseEvent(in DOMString typeArg, 
                                      in boolean canBubbleArg, 
                                      in boolean cancelableArg, 
                                      in views::AbstractView viewArg, 
                                      in long detailArg, 
                                      in long screenXArg, 
                                      in long screenYArg, 
                                      in long clientXArg, 
                                      in long clientYArg, 
                                      in boolean ctrlKeyArg, 
                                      in boolean altKeyArg, 
                                      in boolean shiftKeyArg, 
                                      in boolean metaKeyArg, 
                                      in unsigned short buttonArg, 
                                      in EventTarget relatedTargetArg);
  };
*/
	TDOMValue v;
	TScriptEngineClass *classe;
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;
	TDOMString type_arg;
	slim_int detail_arg, screen_x_arg, screen_y_arg, client_x_arg, client_y_arg, button_arg, type, type_len, err, phase, modifiers;
	slim_bool can_bubble_arg, cancelable_arg, ctrl_key_arg, alt_key_arg, shift_key_arg, meta_key_arg, ok;
	TDOMObj view_arg, related_target_arg;
	slim_char *type_s;
	slim_pix element_pix;
	TPageEditor *editor;

	classe = TScriptEngine_Class(self);
	if (!ScriptEngine_DOMEventObjPeekValue(classe, in_event_obj, &bind, &domevent)) {
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetFatalError(self);
		return;
	}

	TJSObject_InvokeGetSS(self, in_event_obj, SLIM_TKNAM_DOMEA_eventPhase, SLIM_TKLEN_DOMEA_eventPhase, &v);
	if (TJSValue_IsInt(&v)) {
		phase = TJSValue_Int(&v);
		if (phase >= SLIM_PAGEEVENT_PHASE_CAPTURING_PHASE) {
			TScriptEngine_SetReturn_void(self);
			return;
		}
	}

	type_arg = TDOMArgs_ToString(self, in_reg, 0);
	if (!type_arg) {
		return;
	}
	can_bubble_arg = TDOMArgs_ToBoolean(self, in_reg, 1);
	cancelable_arg = TDOMArgs_ToBoolean(self, in_reg, 2);
	err = TDOMArgs_GetDOMObj(in_reg, 3, &view_arg);
	if (err != SLIM_E_OK) {
		view_arg = slim_nil;
	}
	ok = TDOMArgs_ToNumber(self, in_reg, 4, &detail_arg);
	if (!ok) {
		return;
	}
	ok = TDOMArgs_ToNumber(self, in_reg, 5, &screen_x_arg);
	if (!ok) {
		return;
	}
	ok = TDOMArgs_ToNumber(self, in_reg, 6, &screen_y_arg);
	if (!ok) {
		return;
	}
	ok = TDOMArgs_ToNumber(self, in_reg, 7, &client_x_arg);
	if (!ok) {
		return;
	}
	ok = TDOMArgs_ToNumber(self, in_reg, 8, &client_y_arg);
	if (!ok) {
		return;
	}
	ctrl_key_arg = TDOMArgs_ToBoolean(self, in_reg, 9);
	alt_key_arg = TDOMArgs_ToBoolean(self, in_reg, 10);
	shift_key_arg = TDOMArgs_ToBoolean(self, in_reg, 11);
	meta_key_arg = TDOMArgs_ToBoolean(self, in_reg, 12);
	ok = TDOMArgs_ToNumber(self, in_reg, 13, &button_arg);
	if (!ok) {
		return;
	}
	err = TDOMArgs_GetDOMObj(in_reg, 14, &related_target_arg);
	if (err != SLIM_E_OK) {
		related_target_arg = slim_nil;
	}

	if (related_target_arg) {
		err = TDOMObj_GetElementPix2(self, related_target_arg, &editor, &element_pix);
		if (err != SLIM_E_OK) {
			TScriptEngine_SetReturn_void(self);
			return;
		}
	} else {
		element_pix = slim_pix_nil;
	}

	type_s = TDOMString_Lock(type_arg);
	type_len = TDOMString_Length(type_arg);
	type = DOMUtil_FindEventType(&type_s, &type_len, slim_false);
	err = TDOMBind_DOMEventInitEvent(bind, domevent, type, type_s, type_len, can_bubble_arg, cancelable_arg);
	TDOMString_Unlock(type_arg);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	idomevent = TDOMBind_LockDOMEvent(bind, domevent);
	TScriptEngine_DOMEventObjInitEvent(self, in_event_obj, &idomevent->fPageEvent, slim_nil);
	idomevent->fPageEvent.u.Mouse.fX = client_x_arg;
	idomevent->fPageEvent.u.Mouse.fY = client_y_arg;
	idomevent->fPageEvent.u.Mouse.fScreenX = screen_x_arg;
	idomevent->fPageEvent.u.Mouse.fScreenY = screen_y_arg;
	switch (button_arg) {
	case 0:
		idomevent->fPageEvent.u.Mouse.fButton = SLIM_MOUSEBUTTON_LEFT;
		break;
	case 1:
		idomevent->fPageEvent.u.Mouse.fButton = SLIM_MOUSEBUTTON_CENTER;
		break;
	case 2:
		idomevent->fPageEvent.u.Mouse.fButton = SLIM_MOUSEBUTTON_RIGHT;
		break;
	default:
		idomevent->fPageEvent.u.Mouse.fButton = SLIM_MOUSEBUTTON_LEFT;
		break;
	}
	modifiers = SLIM_FLAG_NONE;
	if (ctrl_key_arg) {
		modifiers |= SLIM_CTRL_MASK;
	}
	if (alt_key_arg) {
		modifiers |= SLIM_ALT_MASK;
	}
	if (shift_key_arg) {
		modifiers |= SLIM_SHIFT_MASK;
	}
	if (meta_key_arg) {
		modifiers |= SLIM_META_MASK;
	}
	idomevent->fPageEvent.u.Mouse.fModifiers = modifiers;
	idomevent->fPageEvent.u.Mouse.fRelatedTarget = element_pix;
	idomevent->fPageEvent.u.Mouse.fDetail = detail_arg;
	TScriptEngine_DOMEventObjInitMouseEvent(self, in_event_obj, &idomevent->fPageEvent, slim_nil, view_arg,
											related_target_arg, slim_nil, slim_nil);
	TDOMBind_UnlockDOMEvent(bind, domevent);

	TScriptEngine_SetReturn_void(self);
}

#ifdef SLIM_CONFIG_USE_HBBTV
static void
TScriptEngine_InitKeyEvent(TScriptEngine self, TDOMObj in_event_obj, TDOMObj in_function, TDOMArgs *in_reg)
{
	/*
		There are at least 3 different definitions of initKeyEvent. They are distinguished by the count of arguments

		8 parameters:
		CEA-2014-A, 5.4.1
		initKeyEvent(DOMString eventType, Boolean canBubble, Boolean cancelable,
					 Boolean ctrlKey, Boolean altKey, Boolean shiftKey, 
					 Boolean metaKey, Number keyCode)
		9 parameters:
		OPIF spec, Annex B:
		initKeyEvent(DOMString eventType, Boolean canBubble, Boolean cancelable,
					 Boolean ctrlKey, Boolean altKey, Boolean shiftKey,
					 Boolean metaKey, Number keyCode, Number charCode)
		10 parameters:
		MDC: https://developer.mozilla.org/en/DOM/event.initKeyEvent
		initKeyEvent(type, bubbles, cancelable, viewArg, ctrlKeyArg, altKeyArg, 
					 shiftKeyArg, metaKeyArg, keyCodeArg, charCodeArg) 
		
	 */
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;
	TDOMString type_arg;
	TDOMValue v;
	TDOMObj view_arg = TDOMObj_Nil;
	slim_int phase;
	slim_int argcount = 0;
	slim_int err;
	slim_int type;
	slim_int type_len;
	slim_int modifiers;
	slim_int keyCode_arg;
	slim_int charCode_arg;
	slim_bool can_bubble_arg;
	slim_bool cancelable_arg;
	slim_bool ctrl_key_arg;
	slim_bool alt_key_arg;
	slim_bool shift_key_arg;
	slim_bool meta_key_arg;
	slim_char *type_s;
	TScriptEngineClass *classe;
	classe = TScriptEngine_Class(self);

	if (!ScriptEngine_DOMEventObjPeekValue(classe, in_event_obj, &bind, &domevent)) {
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetFatalError(self);
		return;
	}

	TJSObject_InvokeGetSS(self, in_event_obj, SLIM_TKNAM_DOMEA_eventPhase, SLIM_TKLEN_DOMEA_eventPhase, &v);
	if (TJSValue_IsInt(&v)) {
		phase = TJSValue_Int(&v);
		if (phase >= SLIM_PAGEEVENT_PHASE_CAPTURING_PHASE) {
			TScriptEngine_SetReturn_void(self);
			return;
		}
	}
	
	argcount = TDOMArgs_Length(in_reg);
	if (8 < argcount && argcount < 10) {
		TScriptEngine_SetSyntaxError(self);
		return;
	}
	type_arg = TDOMArgs_ToString(self, in_reg, 0);
	if (!type_arg) {
		return;
	}
	can_bubble_arg = TDOMArgs_ToBoolean(self, in_reg, 1);
	cancelable_arg = TDOMArgs_ToBoolean(self, in_reg, 2);
	switch (argcount) {
	case 8:
		ctrl_key_arg = TDOMArgs_ToBoolean(self, in_reg, 3);
		alt_key_arg = TDOMArgs_ToBoolean(self, in_reg, 4);
		shift_key_arg = TDOMArgs_ToBoolean(self, in_reg, 5);
		meta_key_arg = TDOMArgs_ToBoolean(self, in_reg, 6);
		if (!TDOMArgs_ToNumber(self, in_reg, 7, &keyCode_arg)) {
			return;
		}
		break;
	case 9:
		ctrl_key_arg = TDOMArgs_ToBoolean(self, in_reg, 3);
		alt_key_arg = TDOMArgs_ToBoolean(self, in_reg, 4);
		shift_key_arg = TDOMArgs_ToBoolean(self, in_reg, 5);
		meta_key_arg = TDOMArgs_ToBoolean(self, in_reg, 6);
		if (!TDOMArgs_ToNumber(self, in_reg, 7, &keyCode_arg)) {
			return;
		}
		if (!TDOMArgs_ToNumber(self, in_reg, 8, &charCode_arg)) {
			return;
		}
		break;
	case 10:
		err = TDOMArgs_GetDOMObj(in_reg, 3, &view_arg);
		if (err != SLIM_E_OK) {
			view_arg = slim_nil;
		}
		ctrl_key_arg = TDOMArgs_ToBoolean(self, in_reg, 4);
		alt_key_arg = TDOMArgs_ToBoolean(self, in_reg, 5);
		shift_key_arg = TDOMArgs_ToBoolean(self, in_reg, 6);
		meta_key_arg = TDOMArgs_ToBoolean(self, in_reg, 7);
		if (!TDOMArgs_ToNumber(self, in_reg, 8, &keyCode_arg)) {
			return;
		}
		if (!TDOMArgs_ToNumber(self, in_reg, 9, &charCode_arg)) {
			return;
		}
		break;
	}


	type_s = TDOMString_Lock(type_arg);
	type_len = TDOMString_Length(type_arg);
	type = DOMUtil_FindEventType(&type_s, &type_len, slim_false);
	err = TDOMBind_DOMEventInitEvent(bind, domevent, type, type_s, type_len, can_bubble_arg, cancelable_arg);
	TDOMString_Unlock(type_arg);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	idomevent = TDOMBind_LockDOMEvent(bind, domevent);
	TScriptEngine_DOMEventObjInitEvent(self, in_event_obj, &idomevent->fPageEvent, slim_nil);
	idomevent->fPageEvent.u.Key.fKeyCode  = keyCode_arg;
	if (9 == argcount || 10 == argcount) {
		idomevent->fPageEvent.u.Key.fKeyChar = charCode_arg;
	}
	modifiers = SLIM_FLAG_NONE;
	if (ctrl_key_arg) {
		modifiers |= SLIM_CTRL_MASK;
	}
	if (alt_key_arg) {
		modifiers |= SLIM_ALT_MASK;
	}
	if (shift_key_arg) {
		modifiers |= SLIM_SHIFT_MASK;
	}
	if (meta_key_arg) {
		modifiers |= SLIM_META_MASK;
	}
	idomevent->fPageEvent.u.Key.fModifiers = modifiers;
	TScriptEngine_DOMEventObjInitKeyEvent(self, in_event_obj, &idomevent->fPageEvent, slim_nil, view_arg);
	TDOMBind_UnlockDOMEvent(bind, domevent);
	
	TScriptEngine_SetReturn_void(self);
}
#endif /* SLIM_CONFIG_USE_HBBTV */

void
TScriptEngine_DOMEventObjInitUIEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target, TDOMObj in_view)
{
	TDOMValue v;
	TScriptEngineClass *classe;
	classe = TScriptEngine_Class(self);

	TScriptEngine_DOMEventObjInitEvent(self, in_event_obj, in_event, in_target);
	/* view */
	if (in_view) {
		TDOMValue_SetObj(&v, classe, in_view);
	} else {
		TDOMValue_SetNull(&v);
	}
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_view,
		SLIM_TKLEN_DOMEA_view, &v, JS_A_READONLY);
	/* Ugh!: detail */
}

static void
TScriptEngine_GetLayerXY(TScriptEngine self, TDOMObj in_event_obj, TPageEvent *in_event, TDOMObj in_target, slim_int *out_layerX, slim_int *out_layerY)
{
	TPageEditor *editor;
	slim_pix element_pix, root_elem_pix, ctx_pix;
	slim_int err;
	TEditorItem_Element *element;
	TRect r;
	slim_bool dummy;

	*out_layerX = in_event->u.Mouse.fDocumentX;
	*out_layerY = in_event->u.Mouse.fDocumentY;

	if (in_target) {
		err = TDOMObj_GetElementPix2(self, in_target, &editor, &element_pix);
		if (err != SLIM_E_OK) {
			return;
		}
		if (element_pix == slim_pix_nil) {
			return;
		}
		root_elem_pix = TPageEditor_Root(editor);
		while (element_pix != slim_pix_nil && element_pix != root_elem_pix) {
			element = TPageEditor_LocateItem(editor, element_pix);
			ctx_pix = TPageEditor_ElementZOrderContextPix(editor, element_pix, element->fBindType, slim_false, &dummy);
			TPageEditor_UnlocateItem(editor, element_pix);
			if (ctx_pix != slim_pix_nil) {
				err = TPageEditor_ElementRect(editor, element_pix, SLIM_EDITOR_ELEMRECT_FLAG_DOCCOORD, &r);
				if (err == SLIM_E_OK) {
					*out_layerX -= r.fX;
					*out_layerY -= r.fY;
				}
				return;
			}
			element_pix = TPageEditor_ParentItem(editor, element_pix);
		}
	}
}

void
TScriptEngine_DOMEventObjInitMouseEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target, TDOMObj in_view,
	TDOMObj in_related_target, TDOMObj in_from_target, TDOMObj in_to_target)
{
	TDOMValue v;
	TScriptEngineClass *classe;
	TDOMBind *bind;
	TDOMEvent domevent;
	slim_int button, which, layerX, layerY, modifiers;
	slim_bool ctrl, alt, shift, meta;
	classe = TScriptEngine_Class(self);
	SLIM_VERIFY(ScriptEngine_DOMEventObjPeekValue(classe, in_event_obj, &bind, &domevent));

	TScriptEngine_DOMEventObjInitUIEvent(self, in_event_obj, in_event, in_target, in_view);

	/* clientX, clientY(DOM) relative to the DOM implementation's client area */
	TDOMValue_SetInt(&v, in_event->u.Mouse.fX);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_clientX, SLIM_TKLEN_DOMEA_clientX, &v, JS_A_READONLY);
	TDOMValue_SetInt(&v, in_event->u.Mouse.fY);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_clientY, SLIM_TKLEN_DOMEA_clientY, &v, JS_A_READONLY);
	/* x, y */
	TDOMValue_SetInt(&v, in_event->u.Mouse.fX);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_x, SLIM_TKLEN_DOMEA_x, &v, JS_A_READONLY);
	TDOMValue_SetInt(&v, in_event->u.Mouse.fY);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_y, SLIM_TKLEN_DOMEA_y, &v, JS_A_READONLY);

	/* x, y(IE) relative to a relatively positioned parent element. */
	/* offsetX, offsetY(IE) relative to the object firing the event. */ 
	TDOMValue_SetInt(&v, in_event->u.Mouse.fTargetX);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_offsetX, SLIM_TKLEN_DOMEA_offsetX, &v, JS_A_READONLY);
	TDOMValue_SetInt(&v, in_event->u.Mouse.fTargetY);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_offsetY, SLIM_TKLEN_DOMEA_offsetY, &v, JS_A_READONLY);

	/* pageX, pageY(N4) relative to a page */
	TDOMValue_SetInt(&v, in_event->u.Mouse.fDocumentX);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_pageX, SLIM_TKLEN_DOMEA_pageX, &v, JS_A_READONLY);
	TDOMValue_SetInt(&v, in_event->u.Mouse.fDocumentY);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_pageY, SLIM_TKLEN_DOMEA_pageY, &v, JS_A_READONLY);
	/* layerX, layerY(N4) relative to a layer */
	/* x, y(NS) synonym for layerX, layerY */
	TScriptEngine_GetLayerXY(self, in_event_obj, in_event, in_target, &layerX, &layerY);
	TDOMValue_SetInt(&v, layerX);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_layerX, SLIM_TKLEN_DOMEA_layerX, &v, JS_A_READONLY);
	TDOMValue_SetInt(&v, layerY);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_layerY, SLIM_TKLEN_DOMEA_layerY, &v, JS_A_READONLY);

	/* screenX, screenY(DOM) relative to a display */
	TDOMValue_SetInt(&v, in_event->u.Mouse.fScreenX);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_screenX, SLIM_TKLEN_DOMEA_screenX, &v, JS_A_READONLY);
	TDOMValue_SetInt(&v, in_event->u.Mouse.fScreenY);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_screenY, SLIM_TKLEN_DOMEA_screenY, &v, JS_A_READONLY);

	/* width, height(N4) relative to a window(frame)??? */

	/* ctrlKey */
	/* altKey */
	/* shiftKey */
	/* metaKey */
	modifiers = in_event->u.Mouse.fModifiers;
	ctrl = modifiers & SLIM_CTRL_MASK;
	alt = modifiers & SLIM_ALT_MASK;
	shift = modifiers & SLIM_SHIFT_MASK;
	meta = modifiers & SLIM_META_MASK;
	TDOMValue_SetBool(&v, ctrl);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_ctrlKey, SLIM_TKLEN_DOMEA_ctrlKey, &v, JS_A_READONLY);
	TDOMValue_SetBool(&v, alt);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_altKey, SLIM_TKLEN_DOMEA_altKey, &v, JS_A_READONLY);
	TDOMValue_SetBool(&v, shift);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_shiftKey, SLIM_TKLEN_DOMEA_shiftKey, &v, JS_A_READONLY);
	TDOMValue_SetBool(&v, meta);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_metaKey, SLIM_TKLEN_DOMEA_metaKey, &v, JS_A_READONLY);

	/* modifires(N4) */

	/* button(DOM). left = 0, middle = 1, right = 2 */
	/* button(IE). left = 1, middle = 4, right = 2 */
	/* which(N4). left = 1, middle = 2, right = 3 */
	switch(in_event->u.Mouse.fButton) {
	default:
		button = 0;
		which = 1;
		break;
	case SLIM_MOUSEBUTTON_CENTER:
		button = 1;
		which = 2;
		break;
	case SLIM_MOUSEBUTTON_RIGHT:
		button = 2;
		which = 3;
		break;
	}
	TJSValue_SetInt(&v, button);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_button, SLIM_TKLEN_DOMEA_button, &v, JS_A_READONLY);
	TJSValue_SetInt(&v, which);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_which, SLIM_TKLEN_DOMEA_which, &v, JS_A_READONLY);

	/* wheelDelta(IE) */
	TJSValue_SetInt(&v, in_event->u.Mouse.fWheelDelta);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_wheelDelta, SLIM_TKLEN_DOMEA_wheelDelta, &v, JS_A_READONLY);

	/* detail(DOM) */
	TJSValue_SetInt(&v, in_event->u.Mouse.fDetail);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_detail, SLIM_TKLEN_DOMEA_detail, &v, JS_A_READONLY);

	/* relatedTarget(DOM) */
	if (in_related_target) {
		TDOMValue_SetObj(&v, classe, in_related_target);
	} else {
		TDOMValue_SetNull(&v);
	}
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_relatedTarget, SLIM_TKLEN_DOMEA_relatedTarget, &v, JS_A_READONLY);

	/* fromElement, toElement(IE) */
	if (in_from_target) {
		TDOMValue_SetObj(&v, classe, in_from_target);
	} else {
		TDOMValue_SetNull(&v);
	}
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_fromElement, SLIM_TKLEN_DOMEA_fromElement, &v, JS_A_READONLY);
	if (in_to_target) {
		TDOMValue_SetObj(&v, classe, in_to_target);
	} else {
		TDOMValue_SetNull(&v);
	}
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_toElement, SLIM_TKLEN_DOMEA_toElement, &v, JS_A_READONLY);
}

void
TScriptEngine_DOMEventObjInitKeyEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target, TDOMObj in_view)
{
	TDOMValue v;
	TScriptEngineClass *classe;
	TBrowserPane *pane;
	TDOMBind *bind;
	TDOMEvent domevent;
	slim_int key_code, char_code, modifiers;
	classe = TScriptEngine_Class(self);
	SLIM_VERIFY(ScriptEngine_DOMEventObjPeekValue(classe, in_event_obj, &bind, &domevent));
	pane = TDOMBind_DOMEventPane(bind, domevent);

	TScriptEngine_DOMEventObjInitUIEvent(self, in_event_obj, in_event, in_target, in_view);

	/* keyCode, charCode, which */
	(*(TBrowserPane_PageDepot(pane))->fClass->fConvertToDOMKeyEventProc)(pane, in_event, &key_code, &char_code, &modifiers);
	TDOMValue_SetInt(&v, key_code);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_keyCode, SLIM_TKLEN_DOMEA_keyCode, &v, JS_A_READONLY);
	TDOMValue_SetInt(&v, char_code);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_charCode, SLIM_TKLEN_DOMEA_charCode, &v, JS_A_READONLY);
	TDOMValue_SetInt(&v, key_code);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_which, SLIM_TKLEN_DOMEA_which, &v, JS_A_READONLY);
	/* shiftKey, ctrlKey, metaKey, altKey */
	TDOMValue_SetBool(&v, modifiers & SLIM_SHIFT_MASK);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_shiftKey, SLIM_TKLEN_DOMEA_shiftKey, &v, JS_A_READONLY);
	TDOMValue_SetBool(&v, modifiers & SLIM_CTRL_MASK);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_ctrlKey, SLIM_TKLEN_DOMEA_ctrlKey, &v, JS_A_READONLY);
	TDOMValue_SetBool(&v, modifiers & SLIM_META_MASK);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_metaKey, SLIM_TKLEN_DOMEA_metaKey, &v, JS_A_READONLY);
	TDOMValue_SetBool(&v, modifiers & SLIM_ALT_MASK);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_altKey, SLIM_TKLEN_DOMEA_altKey, &v, JS_A_READONLY);
	/* repeat */
	TDOMValue_SetBool(&v, modifiers & SLIM_REPEAT_MASK);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_repeat, SLIM_TKLEN_DOMEA_repeat, &v, JS_A_READONLY);
}

void
TScriptEngine_DOMEventObjPrepareDispatch(TScriptEngine self, TDOMObj in_event_obj,
										 TDOMObj in_current_target, slim_int in_event_phase)
{
	TDOMValue v;
	TScriptEngineClass *classe;

	classe = TScriptEngine_Class(self);

	/* Set currentTarget and eventPhase */
	TDOMValue_SetObj(&v, classe, in_current_target);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_currentTarget,
		SLIM_TKLEN_DOMEA_currentTarget, &v, JS_A_READONLY);
	TDOMValue_SetInt(&v, in_event_phase);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_eventPhase,
		SLIM_TKLEN_DOMEA_eventPhase, &v, JS_A_READONLY);
}

static slim_pix
DOMBind_NextScopeNode(TPageOutline *self, slim_pix in_node_pix)
{
	TOutlineItem *item;
	slim_bool need_form;
	THTMLElementInfo *info;
	slim_pix node_pix;

	/* NN7 compatible, check if object is form component. */
	item = TPageOutline_LocateItem(self, in_node_pix);
	info = TOutlineItem_GetHTMLElementInfo(item);
	need_form = info->fBase.fID == SLIM_TKID_HTEL_input ||
		info->fBase.fID == SLIM_TKID_HTEL_button ||
		info->fBase.fID == SLIM_TKID_HTEL_textarea ||
		info->fBase.fID == SLIM_TKID_HTEL_select;
	TPageOutline_UnlocateItem(self, in_node_pix);
	node_pix = slim_pix_nil;
	if (need_form)
		node_pix = TPageOutline_FindHTMLForm(self, in_node_pix);

	return node_pix;
}

TDOMObj
DOMBind_CreateEventListenerObj(TDOMBindClass *self, TScriptEngine in_engine, slim_bool in_global_scope, TJSObject in_global_obj,
	slim_pix in_window_pix, slim_pix in_node_pix, slim_char *in_str, slim_int in_len, slim_int in_line_number)
{
	TJSObject func_obj, obj, context_object;
	TJSScopeList scope_list;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix node_pix;
	TDOMBind *bind;

	bind = DOMBind_WindowTargetBind(self, in_window_pix);
	if (!bind) {
		TScriptEngine_SetMemoryError(in_engine);
		return TDOMObj_Nil;
	}
	netdoc = DOMBind_WindowValidNetDoc(self, in_window_pix);
	if (!netdoc) {
		TScriptEngine_SetTypeError(in_engine);
		return TDOMObj_Nil;
	}
	outline = TNetDoc_PageOutline(netdoc);

	/* Create scope chain */
	TJSScopeList_Initialize(&scope_list);
	if (!in_global_scope) {
		if (in_node_pix != TPageOutline_Root(outline)) {
			/* Element */
			obj = DOMBind_CreateNodeObj(self, in_engine, in_window_pix, in_node_pix,
					SLIM_DOM_READWRITE, -1, slim_nil);
			if (!obj) {
				TJSScopeList_Finalize(&scope_list);
				return slim_nil;
			}
			if (!TJSScopeList_Append(&scope_list, obj)) {
				TJSScopeList_Finalize(&scope_list);
				return slim_nil;
			}
			/* Form related */
			node_pix = DOMBind_NextScopeNode(outline, in_node_pix);
			if (node_pix != slim_pix_nil) {
				obj = DOMBind_CreateNodeObj(self, in_engine, in_window_pix, node_pix,
						SLIM_DOM_READWRITE, -1, slim_nil);
				if (!obj) {
					TJSScopeList_Finalize(&scope_list);
					return slim_nil;
				}
				if (!TJSScopeList_Append(&scope_list, obj)) {
					TJSScopeList_Finalize(&scope_list);
					return slim_nil;
				}
			}
		}
		/* Document */
		obj = DOMBind_CreateNodeObj(self, in_engine, in_window_pix, TPageOutline_Root(outline),
				SLIM_DOM_READONLY, -1, slim_nil);
		if (!obj) {
			TJSScopeList_Finalize(&scope_list);
			return slim_nil;
		}
		if (!TJSScopeList_Append(&scope_list, obj)) {
			TJSScopeList_Finalize(&scope_list);
			return slim_nil;
		}
	}
	/* Window */
	if (!TJSScopeList_Append(&scope_list, in_global_obj)) {
		TJSScopeList_Finalize(&scope_list);
		return slim_nil;
	}

	/* create function object */
	context_object = TDOMBind_ContextObject(bind);
	func_obj = JSFunctionObject_NewSS(in_engine, context_object, JS_OBJ_GCLOCK, scope_list.fFirst, SLIM_T("event"), 5,
		in_str, in_len, in_line_number, JS_CODETYPE_FUNCTIONDECLARATION, SLIM_FLAG_NONE);
	TJSScopeList_Finalize(&scope_list);
	return func_obj;
}
