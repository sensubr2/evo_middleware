/*
	loom_dom_event.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/domevent.h>
#include <slim/private/www/domevent.h>
#include <slim/private/www/dombind.h>
#include <slim/private/token/domev.h>
#include <slim/private/www/dombind.h>
#include <slim/private/token/dom822a.h>
#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM
#include <slim/private/www/loom_vocab_domglueid.h>
/* page event typeid -> module */

static slim_bool
TScriptEngine_DOMEventObjInitEventX(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target, slim_bool in_copy_event);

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
	case SLIM_PAGEEVENT_TYPEID_SCROLL:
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
	case SLIM_PAGEEVENT_TYPEID_DOMCONTENTLOADED:
		return SLIM_DOMEVENT_MODULE_HTMLEVENTS;
	case SLIM_PAGEEVENT_TYPEID_USER:
	case SLIM_PAGEEVENT_TYPEID_CANPLAY:
	case SLIM_PAGEEVENT_TYPEID_CANPLAYTHROUGH:
	case SLIM_PAGEEVENT_TYPEID_DURATIONCHANGE:
	case SLIM_PAGEEVENT_TYPEID_EMPTIED:
	case SLIM_PAGEEVENT_TYPEID_ENDED:
	case SLIM_PAGEEVENT_TYPEID_LOADEDDATA:
	case SLIM_PAGEEVENT_TYPEID_LOADEDMETADATA:
	case SLIM_PAGEEVENT_TYPEID_LOADSTART:
	case SLIM_PAGEEVENT_TYPEID_PAUSE:
	case SLIM_PAGEEVENT_TYPEID_PLAY:
	case SLIM_PAGEEVENT_TYPEID_PLAYING:
	case SLIM_PAGEEVENT_TYPEID_PROGRESS:
	case SLIM_PAGEEVENT_TYPEID_RATECHANGE:
	case SLIM_PAGEEVENT_TYPEID_SEEKED:
	case SLIM_PAGEEVENT_TYPEID_SEEKING:
	case SLIM_PAGEEVENT_TYPEID_STALLED:
	case SLIM_PAGEEVENT_TYPEID_SUSPEND:
	case SLIM_PAGEEVENT_TYPEID_TIMEUPDATE:
	case SLIM_PAGEEVENT_TYPEID_VOLUMECHANGE:
	case SLIM_PAGEEVENT_TYPEID_WAITING:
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
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	case SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_LOAD_ERROR:
#endif
		return SLIM_DOMEVENT_MODULE_STREAMEVENTS;
#endif
	case SLIM_PAGEEVENT_TYPEID_STORAGE:
		return SLIM_DOMEVENT_MODULE_STORAGEEVENTS;
#ifdef SLIM_CONFIG_USE_XDM
	case SLIM_PAGEEVENT_TYPEID_MESSAGE:
		return SLIM_DOMEVENT_MODULE_MESSAGEEVENTS;
#endif /* SLIM_CONFIG_USE_XDM */
	case SLIM_PAGEEVENT_TYPEID_POPSTATE:
		return SLIM_DOMEVENT_MODULE_POPSTATEEVENTS;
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
	TBrowserPane *pane;

	ievent = TDOMBind_LockDOMEvent(self, in_event);
	if (ievent->fPageEvent.u.Object.fEventTypeName) {
		TFixedString_Delete(ievent->fPageEvent.u.Object.fEventTypeName);
	}
	pane = self->fSelfPane;
	if (pane == slim_nil) {
		pane = ievent->fPane;
	}
	SLIM_ASSERT(pane != slim_nil);
	TPageEvent_Tidy(pane, &ievent->fPageEvent);

	TDOMBind_UnlockDOMEvent(self, in_event);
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
		slim_ss_streq_ss(in_s, in_len, SLIM_T("KeyEvent"), 8) || 
		slim_ss_streq_ss(in_s, in_len, SLIM_T("KeyboardEvent"), 13)) {
		module = SLIM_DOMEVENT_MODULE_KEYEVENTS;
#ifdef SLIM_CONFIG_ACID3_TEST
	} else if (slim_ss_streq_ss(in_s, in_len, SLIM_T("HTMLEvents"), 10) ||
		slim_ss_streq_ss(in_s, in_len, SLIM_T("HTMLEvent"), 9)) {
		module = SLIM_DOMEVENT_MODULE_HTMLEVENTS;
#endif /* SLIM_CONFIG_ACID3_TEST */
	} else if (slim_ss_streq_ss(in_s, in_len, SLIM_T("StorageEvents"), 13) ||
		slim_ss_streq_ss(in_s, in_len, SLIM_T("StorageEvent"), 12)) {
		module = SLIM_DOMEVENT_MODULE_STORAGEEVENTS;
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
	
	TPageEvent_Tidy(self->fSelfPane, &idomevent->fPageEvent);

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
#ifndef SLIM_CONFIG_LOOM
static slim_bool TScriptEngine_DOMEventObjPut(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *in_v, slim_int in_attr);
#endif

void
DOMBind_EventObjClass_Init(TDOMObjClass *in_class, TScriptEngineClass *in_engine_class)
{
	slim_memset(in_class, 0, sizeof(TDOMObjClass));
	in_class->fID = SLIM_OBJCLASS_DOM_EVENT;
	in_class->fNameProc = TScriptEngine_DOMEventObjNameProc;
	in_class->fFinalize = TScriptEngine_DOMEventObjFinalize;
	in_class->fJSClass = in_engine_class;
#ifndef SLIM_CONFIG_LOOM /* [loom] be obsolete */
	in_class->fTypeofProc = TScriptEngine_DefaultTypeofProc;
	in_class->fGet = TScriptEngine_DefaultGet;
	in_class->fPut = TScriptEngine_DOMEventObjPut;
	in_class->fCanPut = TScriptEngine_DefaultCanPut;
	in_class->fHasProperty = TScriptEngine_DefaultHasProperty;
	in_class->fDelete = TScriptEngine_DefaultDelete;
	in_class->fDefaultValue = TScriptEngine_DefaultDefaultValue;

	in_class->fEnumerate = TScriptEngine_DefaultEnumerate;
	in_class->fDefineGetterSetter = TScriptEngine_DefaultDefineGetterSetter;
#endif /* end !SLIM_CONFIG_LOOM */
}

static void TScriptEngine_stopPropagation(TScriptEngine self, TDOMObj in_this, TDOMObj in_function, TDOMArgs *in_reg);
static void TScriptEngine_preventDefault(TScriptEngine self, TDOMObj in_this, TDOMObj in_function, TDOMArgs *in_reg);
static void TScriptEngine_initEvent(TScriptEngine self, TDOMObj in_this, TDOMObj in_function, TDOMArgs *in_reg);

SII_ROM jsbFNativeFunctionProc EventObj__method__stopPropagation__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_CCodeProcCommon_Call,
};

SII_ROM jsbFNativeFunctionProc EventObj__method__preventDefault__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_CCodeProcCommon_Call,
};

SII_ROM jsbFNativeFunctionProc EventObj__method__initEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToBooleanProgressive1,
	DOMUtil_ToBooleanProgressive2,
	jsbFBindObject_CCodeProcCommon_Call,
};

void
DOMBind_EventObjMethodList_Init(TJSDelayCCodeObject *in_list)
{
	slim_memset(in_list, 0, sizeof(TJSDelayCCodeObject) * (SLIM_DOMBIND_EVENTOBJ_METHODS + 1));

	in_list[0].fDelayNewProc = JSDelayCCodeObject_New;
	in_list[0].fAttr = JS_A_DONTENUM;
	in_list[0].fName = LOOM_DOMGLUE_ID_NAME(LOOM_VCID_DOMGLUEID_stopPropagation);
	in_list[0].fLen =  LOOM_DOMGLUE_ID_NAME_LEN(LOOM_VCID_DOMGLUEID_stopPropagation);
	in_list[0].fCCodeInfo.fArgc = 0;
	in_list[0].fCCodeInfo.fFuncName = in_list[0].fName;
	in_list[0].fCCodeInfo.fCCodeProc = TScriptEngine_stopPropagation;
	in_list[0].fCCodeInfo.fCallProcArray = EventObj__method__stopPropagation__ProcArray;

	in_list[1].fDelayNewProc = JSDelayCCodeObject_New;
	in_list[1].fAttr = JS_A_DONTENUM;
	in_list[1].fName = LOOM_DOMGLUE_ID_NAME(LOOM_VCID_DOMGLUEID_preventDefault);
	in_list[1].fLen = LOOM_DOMGLUE_ID_NAME_LEN(LOOM_VCID_DOMGLUEID_preventDefault);;
	in_list[1].fCCodeInfo.fArgc = 0;
	in_list[1].fCCodeInfo.fFuncName = in_list[1].fName;
	in_list[1].fCCodeInfo.fCCodeProc = TScriptEngine_preventDefault;
	in_list[1].fCCodeInfo.fCallProcArray = EventObj__method__preventDefault__ProcArray;

	in_list[2].fDelayNewProc = JSDelayCCodeObject_New;
	in_list[2].fAttr = JS_A_DONTENUM;
	in_list[2].fName = LOOM_DOMGLUE_ID_NAME(LOOM_VCID_DOMGLUEID_initEvent);
	in_list[2].fLen = LOOM_DOMGLUE_ID_NAME_LEN(LOOM_VCID_DOMGLUEID_initEvent);;
	in_list[2].fCCodeInfo.fArgc = 3;
	in_list[2].fCCodeInfo.fFuncName = in_list[2].fName;
	in_list[2].fCCodeInfo.fCCodeProc = TScriptEngine_initEvent;
	in_list[2].fCCodeInfo.fCallProcArray = EventObj__method__initEvent__ProcArray;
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
	TJSValue v;

	if (!ScriptEngine_IsDOMEventObj(self, in_obj))
		return slim_false;
	TDOMObj_JSValue(self, in_obj, &v);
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

#ifndef SLIM_CONFIG_LOOM /* [loom] be obsolete */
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
#endif /* end !SLIM_CONFIG_LOOM */

static void
TScriptEngine_DOMEventObjFinalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMBind *bind;
	TDOMEvent domevent;

	SLIM_VERIFY(ScriptEngine_DOMEventObjPeekValue(in_engine_class, in_obj, &bind, &domevent));
	TDOMBind_DeleteDOMEvent(bind, domevent);
#ifdef SLIM_CONFIG_LOOM
	TJSObjectObject_Finalize(in_engine_class, in_obj);
#endif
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
							  TDOMArgs *in_argv)
{
	TScriptEngineClass *classe;
	TDOMBind *bind;
	TDOMValue value;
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
	TDOMArgs_GetItem(in_argv, 0, &value);
	dom_str = TDOMValue_ToDOMString(self, &value);
	if (!dom_str)
		return;
	type_s = TDOMString_Lock(dom_str);
	type_len = TDOMString_Length(dom_str);
	type = DOMUtil_FindEventType(&type_s, &type_len, slim_false);
	SLIM_ASSERT(type != SLIM_PAGEEVENT_TYPEID_NONE);
	TDOMArgs_GetItem(in_argv, 1, &value);
	can_bubble = TDOMValue_ToBoolean(&value);
	TDOMArgs_GetItem(in_argv, 2, &value);
	cancelable = TDOMValue_ToBoolean(&value);
	err = TDOMBind_DOMEventInitEvent(bind, domevent, type, type_s, type_len, can_bubble, cancelable);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	idomevent = TDOMBind_LockDOMEvent(bind, domevent);
	if (!TScriptEngine_DOMEventObjInitEventX(self, in_this, &idomevent->fPageEvent, slim_nil, slim_false)) {
		TDOMBind_UnlockDOMEvent(bind, domevent);
		TScriptEngine_SetMemoryError(self);
		return;
	}
	TDOMBind_UnlockDOMEvent(bind, domevent);
	TScriptEngine_SetReturn_void(self);
}

#ifdef SLIM_CONFIG_USE_HBBTV

/* InitStreamEvent */

static SLIM_ROM struct {
	slim_int typeid;
	slim_int nparams;
	HBBTVParamsInfo params[HBBTV_MAX_PARAMS_NUMBER];
} sPageEventTypesIds[] = {
	SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT,             4, {
		{ HBBTV_EVENT_PARAM_STRING,SLIM_TKNAM_DOMEA_name,         SLIM_TKLEN_DOMEA_name           },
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
		/*{ HBBTV_EVENT_PARAM_OBJ,    SLIM_TKNAM_DOMEA_application,         SLIM_TKLEN_DOMEA_application    },*/
		{ 0 },
		},
	SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_UNLOADED,     1, {
		/*{ HBBTV_EVENT_PARAM_OBJ,    SLIM_TKNAM_DOMEA_application,         SLIM_TKLEN_DOMEA_application    },*/
		{ 0 },
		},
	SLIM_PAGEEVENT_TYPEID_ON_DOWNLOAD_STATE_CHANGE,    3, {
		{ HBBTV_EVENT_PARAM_OBJ,    SLIM_TKNAM_DOMEA_download,     SLIM_TKLEN_DOMEA_download       },
		{ HBBTV_EVENT_PARAM_INT,    SLIM_TKNAM_DOMEA_state,        SLIM_TKLEN_DOMEA_state          },
		{ HBBTV_EVENT_PARAM_INT,    SLIM_TKNAM_DOMEA_reason,       SLIM_TKLEN_DOMEA_reason         },
		},
	SLIM_PAGEEVENT_TYPEID_ON_PLAY_SPEED_CHANGED,       1, {
		{ HBBTV_EVENT_PARAM_DOUBLE,    SLIM_TKNAM_DOMEA_speed,      SLIM_TKLEN_DOMEA_speed          },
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
		},
	SLIM_PAGEEVENT_TYPEID_ON_DRM_RIGHTS_ERROR,    4, {
		{ HBBTV_EVENT_PARAM_INT,	SLIM_TKNAM_DOMEA_resultCode,	SLIM_TKLEN_DOMEA_resultCode	},
		{ HBBTV_EVENT_PARAM_STRING,	SLIM_TKNAM_DOMEA_resultMsg,		SLIM_TKLEN_DOMEA_resultMsg	},
		{ HBBTV_EVENT_PARAM_STRING,	SLIM_TKNAM_DOMEA_resultMsg,		SLIM_TKLEN_DOMEA_resultMsg	},
		{ HBBTV_EVENT_PARAM_STRING,	SLIM_TKNAM_DOMEA_resultMsg,		SLIM_TKLEN_DOMEA_resultMsg	},
		},
	SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE,    2, {
		{ HBBTV_EVENT_PARAM_INT,	SLIM_TKNAM_DOMEA_resultCode,	SLIM_TKLEN_DOMEA_resultCode	},
		{ HBBTV_EVENT_PARAM_STRING,	SLIM_TKNAM_DOMEA_resultMsg,		SLIM_TKLEN_DOMEA_resultMsg	},		
		},
	SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE_MESSAGE_RECEIVED,    3, {
		{ HBBTV_EVENT_PARAM_INT,	SLIM_TKNAM_DOMEA_resultCode,	SLIM_TKLEN_DOMEA_resultCode	},
		{ HBBTV_EVENT_PARAM_STRING,	SLIM_TKNAM_DOMEA_resultMsg,		SLIM_TKLEN_DOMEA_resultMsg	},
		{ HBBTV_EVENT_PARAM_STRING,	SLIM_TKNAM_DOMEA_resultMsg,		SLIM_TKLEN_DOMEA_resultMsg	},		
		},
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_LOAD_ERROR, 1, {
		{ HBBTV_EVENT_PARAM_OBJ, SLIM_TKNAM_DOMEA_application, SLIM_TKLEN_DOMEA_application},
			
		},
	SLIM_PAGEEVENT_TYPEID_ON_METADATA_SEARCH, 1, {
			{ HBBTV_EVENT_PARAM_OBJ, SLIM_TKNAM_DOMEA_application, SLIM_TKLEN_DOMEA_application},
				
		},
	SLIM_PAGEEVENT_TYPEID_ON_METADATA_UPDATE, 1, {
			{ HBBTV_EVENT_PARAM_OBJ, SLIM_TKNAM_DOMEA_application, SLIM_TKLEN_DOMEA_application},
				
		},
#endif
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
	sii_wchar *event_type;
	slim_bool can_bubble, cancelable;
	TScriptEngineClass *classe;
	slim_time current_time;
	slim_int len;
/*	slim_pix   pixval;*/
/*	slim_byte *val;*/
/*	slim_opaque valp;*/
	int i = 0;
	SLIM_ROM HBBTVParamsInfo *paramInfo;
/*	TJSObject obj;*/
/*	TJSClass* jsclass = slim_nil; */
	TDOMString str = slim_nil;

	SLIM_ASSERT(SLIM_PAGEEVENT_IS_HBBTV_EVENT(in_event->u.Stream.fEventType->fID));

	classe = TScriptEngine_Class(self);

	/* canBubble */
	can_bubble = in_event->u.Stream.fCurrentFlag & SLIM_PAGEEVENT_FLAG_BUBBLESUP;
	/* cancelable */
	cancelable = in_event->u.Stream.fCurrentFlag & SLIM_PAGEEVENT_FLAG_CANCELABLE;

	SLIM_ASSERT(!can_bubble);
	SLIM_ASSERT(!cancelable);

	TDOMValue_SetInt(self, &v, SLIM_PAGEEVENT_PHASE_CAPTURING_PHASE);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_CAPTURING_PHASE,
		SLIM_TKLEN_DOMEA_CAPTURING_PHASE, &v, JS_A_READONLY);
	TDOMValue_SetInt(self, &v, SLIM_PAGEEVENT_PHASE_AT_TARGET);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_AT_TARGET,
		SLIM_TKLEN_DOMEA_AT_TARGET, &v, JS_A_READONLY);
	TDOMValue_SetInt(self, &v, SLIM_PAGEEVENT_PHASE_BUBBLING_PHASE);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_BUBBLING_PHASE,
		SLIM_TKLEN_DOMEA_BUBBLING_PHASE, &v, JS_A_READONLY);

	/* type */
 
	event_type = DOM1EventInfo_GetEventName(in_event->u.Object.fEventType->fID);
	len = DOM1EventInfo_GetEventNameLen(in_event->u.Object.fEventType->fID);
	{
		jsbFBindContext *bind_context;
		//jsbFBindString *val_string;
		jsFCellString *val_string;
		jsFValue dom_val;

		bind_context = sii_reint_cast(jsbFBindContext *, TJSThread_JSClass(self)->fBindContext);
#ifndef STB_PATCHES_ST20
		val_string = jsbFBindContext_NewBindStringSS(bind_context, event_type, len);
#else
		val_string = (jsFCellString *) jsbFBindContext_NewBindStringSS(bind_context, event_type, len);
#endif
		if (val_string)
		{
			dom_val = jsFValue_ValueOfString(val_string);
			TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_type, SLIM_TKLEN_DOMEA_type, sii_reint_cast(jsFValue *, &dom_val), JS_A_READONLY);
		}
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

	/* HBBTV specific attributes */
	if ( in_event->u.Stream.eventData.nCount > 0 )
	{
		slim_int i = 0;
		slim_opaque value ;
		for(;i < in_event->u.Stream.eventData.nCount > 0  ; ++i)
		{
			value = in_event->u.Stream.eventData.data[i].pParam;
			paramInfo = HBBTVEvent_GetParametersInfo(in_event->u.Stream.fEventType->fID, i);
			SLIM_ASSERT(paramInfo->type != in_event->u.Stream.eventData.data[i].nType);
			switch(in_event->u.Stream.eventData.data[i].nType)
			{
				case HBBTV_EVENT_PARAM_INT:
					TDOMValue_SetInt(self, &v, (slim_int)value);
					break;
				case HBBTV_EVENT_PARAM_DOUBLE:
					{
						slim_double doubleParam = SLIM_DECIMAL_FIXED_POINT_INT((slim_int)value) + SLIM_DECIMAL_FIXED_POINT_FRAC((slim_int)value)/1000.0f;
						TDOMValue_SetDouble(self, &v, doubleParam);
					}
					break;
				case HBBTV_EVENT_PARAM_STRING:
				/* This parameter is not optional, this is a programming error */
					SLIM_ASSERT(value);
					/* fallthrough */
		    	case HBBTV_EVENT_PARAM_STRING_OPTIONAL:
					if(value)
					{
						str = DOMString_NewTS((TString)value);
						TDOMValue_SetDOMString(self, &v, str);
						if (str != slim_nil){
							TDOMString_Delete(str);
							str = slim_nil;
						}
					}
					else
						TDOMValue_SetUndefined(&v);
					break;
				case HBBTV_EVENT_PARAM_OBJ:
					if( slim_nil != value)
						TDOMValue_SetObj(&v, classe, (TJSObject)value);
					else
						TDOMValue_SetUndefined(&v);
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;

			}
			/* Assign value to event property */
			if(!TJSObject_PutSS(self, in_event_obj, paramInfo->attr, paramInfo->attrlen, &v, JS_A_READONLY)) {
				break;
			}
		}

	}
	/* returnValue; initial value is undefined */
	/* timeStamp */
	if (slim_time_currenttime(&current_time)) {
/*MARCIN		TJSValue_SetTime(&v, slim_true, &current_time, TJSThread_Context(self));*/
	} else {
		TDOMValue_SetInt(self, &v, 0);
	}
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_timeStamp,
		SLIM_TKLEN_DOMEA_timeStamp, &v, JS_A_READONLY);
}

#endif /* SLIM_CONFIG_USE_HBBTV */

static void TScriptEngine_InitMouseEvent(TScriptEngine self, TDOMObj in_event_obj, TDOMObj in_function, TDOMArgs *in_reg);

SII_ROM jsbFNativeFunctionProc EventObj__method__initMouseEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToBooleanProgressive1,
	DOMUtil_ToBooleanProgressive2,
	DOMUtil_JustPushProgressive3,
	DOMUtil_ToNumberProgressive4,
	DOMUtil_ToNumberProgressive5,
	DOMUtil_ToNumberProgressive6,
	DOMUtil_ToNumberProgressive7,
	DOMUtil_ToNumberProgressive8,
	DOMUtil_ToBooleanProgressive9,
	DOMUtil_ToBooleanProgressive10,
	DOMUtil_ToBooleanProgressive11,
	DOMUtil_ToBooleanProgressive12,
	DOMUtil_ToNumberProgressive13,
	DOMUtil_JustPushProgressive14,
	jsbFBindObject_CCodeProcCommon_Call,
};

void
DOMBind_MouseEventObjMethodList_Init(TJSDelayCCodeObject *in_list)
{
	DOMBind_EventObjMethodList_Init(in_list);

	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fDelayNewProc = JSDelayCCodeObject_New;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fAttr = JS_A_DONTENUM;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fName = LOOM_VCNAM_DOMGLUEID_initMouseEvent;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fLen = LOOM_VCLEN_DOMGLUEID_initMouseEvent;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fArgc = 15;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fFuncName = in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fName;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fCCodeProc = TScriptEngine_InitMouseEvent;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fCallProcArray = EventObj__method__initMouseEvent__ProcArray;
	
	slim_memset(in_list + (SLIM_DOMBIND_EVENTOBJ_METHODS + 1), 0, sizeof(TJSDelayCCodeObject));
}

static void TScriptEngine_InitKeyEvent(TScriptEngine self, TDOMObj in_event_obj, TDOMObj in_function, TDOMArgs *in_reg);

SII_ROM jsbFNativeFunctionProc EventObj__method__initKeyEvent__ProcArray[] = {
		jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		DOMUtil_ToBooleanProgressive1,
		DOMUtil_ToBooleanProgressive2,
		DOMUtil_JustPushProgressive3,
		DOMUtil_ToBooleanProgressive4,
		DOMUtil_ToBooleanProgressive5,
		DOMUtil_ToBooleanProgressive6,
		DOMUtil_JustPushProgressive7,
		DOMUtil_JustPushProgressive8,
		DOMUtil_JustPushProgressive9,
		jsbFBindObject_CCodeProcCommon_Call,
};

void
DOMBind_KeyEventObjMethodList_Init(TJSDelayCCodeObject *in_list)
{
	DOMBind_EventObjMethodList_Init(in_list);
	
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fDelayNewProc = JSDelayCCodeObject_New;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fAttr = JS_A_DONTENUM;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fName = LOOM_VCNAM_DOMGLUEID_initKeyEvent;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fLen = LOOM_VCLEN_DOMGLUEID_initKeyEvent;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fArgc = 10;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fFuncName = in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fName;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fCCodeProc = TScriptEngine_InitKeyEvent;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fCallProcArray = EventObj__method__initKeyEvent__ProcArray;
	
	slim_memset(in_list + (SLIM_DOMBIND_EVENTOBJ_METHODS + 1), 0, sizeof(TJSDelayCCodeObject));
}

#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
/* PopStateEvent */
static void TScriptEngine_InitPopStateEvent(TScriptEngine self, TDOMObj in_event_obj, TDOMObj in_function, TDOMArgs *in_reg);

SII_ROM jsbFNativeFunctionProc EventObj__method__InitPopStateEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToBooleanProgressive1,
	DOMUtil_ToBooleanProgressive2,
	DOMUtil_JustPushProgressive3,
	jsbFBindObject_CCodeProcCommon_Call,
};

void
DOMBind_PopStateEventObjMethodList_Init(TJSDelayCCodeObject *in_list)
{
	DOMBind_EventObjMethodList_Init(in_list);
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fDelayNewProc = JSDelayCCodeObject_New;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fAttr = JS_A_DONTENUM;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fName = LOOM_VCNAM_DOMGLUEID_initPopStateEvent;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fLen = LOOM_VCLEN_DOMGLUEID_initPopStateEvent;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fArgc = 4;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fFuncName = in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fName;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fCCodeProc = TScriptEngine_InitPopStateEvent;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fCallProcArray = EventObj__method__InitPopStateEvent__ProcArray;

	slim_memset(in_list + (SLIM_DOMBIND_EVENTOBJ_METHODS + 1), 0, sizeof(TJSDelayCCodeObject));
}
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
/* TDOMObj_DOMEventObj */

#define TDOMObj_DOMEventObj__ValueVTable JSObjectObject__ValueVTable

#define TDOMObj_DOMEventObj__Tidy JSObjectObject__Tidy

#define TDOMObj_DOMEventObj__GetOwnRef JSObjectObject__GetOwnRef

#define TDOMObj_DOMEventObj__GetOwnRefK JSObjectObject__GetOwnRefK

#define TDOMObj_DOMEventObj__DefaultValue JSObjectObject__DefaultValue

#define TDOMObj_DOMEventObj__Construct JSObjectObject__Construct

#define TDOMObj_DOMEventObj__Call JSObjectObject__Call

#define TDOMObj_DOMEventObj__ExecProgress JSObjectObject__ExecProgress

#define TDOMObj_DOMEventObj__InitialPrototype JSObjectObject__InitialPrototype

#define TDOMObj_DOMEventObj__EnumeratePropertyName JSObjectObject__EnumeratePropertyName

#define TDOMObj_DOMEventObj__HasInstance JSObjectObject__HasInstance

#define TDOMObj_DOMEventObj__GetEqValue JSObjectObject__GetEqValue

static sii_int
TDOMObj_DOMEventObj__CountChildCells(jsFCell *self)
{
	return JSObjectObject__CountChildCells(self) + 2;
}

static jsFCell **
TDOMObj_DOMEventObj__GetNthField(jsFCell *self, sii_int in_n)
{
    TDOMEventObj o;
    sii_int ncells;

    o = sii_down_cast(TDOMEventObj, self);

    if (in_n < (ncells = JSObjectObject__CountChildCells(self)))
        return JSObjectObject__GetNthField(self, in_n);
	if (in_n == ncells)
		return sii_reint_cast(jsFCell **, &o->fEventTarget);
	if (in_n == (ncells + 1))
		return sii_reint_cast(jsFCell **, &o->fType);
	return sii_nil;
}

SII_ROM jsFObjectClass TDOMObj_DOMEventObj_gClass = {
    &JSObjectObject_gClass,
    SII_VCNAM_JSID_Object,
};

SII_ROM jsFCellObject_vtbl TDOMObj_DOMEventObj_gVTable = {
    { TDOMObj_DOMEventObj__ValueVTable, TDOMObj_DOMEventObj__Tidy, TDOMObj_DOMEventObj__CountChildCells, TDOMObj_DOMEventObj__GetNthField, sii_nil, },
    TDOMObj_DOMEventObj__GetOwnRef,
    TDOMObj_DOMEventObj__GetOwnRefK,
    TDOMObj_DOMEventObj__DefaultValue,
    TDOMObj_DOMEventObj__Construct,
    TDOMObj_DOMEventObj__Call,
    TDOMObj_DOMEventObj__ExecProgress,
    TDOMObj_DOMEventObj__InitialPrototype,
    TDOMObj_DOMEventObj__EnumeratePropertyName,
    TDOMObj_DOMEventObj__HasInstance,
    TDOMObj_DOMEventObj__GetEqValue,
    &TDOMObj_DOMEventObj_gClass,
};

static slim_bool
TDOMObj_DOMEventObj_Initialize(TDOMEventObj self, jsFState *in_js, TJSClass *in_class, TJSObject in_context_object, TDOMBind *in_bind)
{
	slim_handle context_handle;
	TJSDelayCCodeObjectContext *context;
	TDOMObj dom_obj;
	dom_obj = &self->b;
    if (!jsFCellObject_Initialize(iTDOMObj_CellObject(dom_obj), in_js))
        return slim_false;
	dom_obj->fGCLockCount = 0; /* Ugh!: TDOMEventObj is not created by JSObject_New() and fGCLockCount is uninitialized */
	dom_obj->fPrev = dom_obj->fNext = slim_nil;
#ifdef SLIM_CONFIG_DEBUG
	dom_obj->fDebugObjectName = slim_nil;
#endif
	self->fEventTarget = sii_nil;
	self->fType = sii_nil;
	iTDOMObj_CellObject(dom_obj)->fPrototype = iTDOMObj_CellObject(TJSContextObject_ObjectPrototype(in_class, in_context_object));
	context_handle = slim_handle_alloc(sizeof(TJSDelayCCodeObjectContext));
	if (context_handle == slim_nil)
		return slim_false;
	TJSObject_SetClass(in_class, dom_obj, &in_bind->fClass->fDOMEventObjClass);
	context = (TJSDelayCCodeObjectContext *)slim_handle_locate(context_handle);
	context->fContextObject = in_context_object;
	context->fDelayedFuncItem = slim_nil;
	slim_handle_unlocate(context_handle);
	dom_obj->u.CellObjectObjectF.fDelayedFuncItemHandle = context_handle;
    return slim_true;
}

static TJSObject
TDOMObj_DOMEventObj_New(TJSThread in_thrd, TJSObject in_context_object, TDOMBind *in_bind, slim_int in_state)
{
    TDOMEventObj o;
	TJSClass *cls;

	/* TODO: in_state */

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_OBJOBJ);
	cls = TJSThread_JSClass(in_thrd);
	o = jsFState_NewCell(sii_reint_cast(jsbFThread *, in_thrd->fThread), sii_sizeof(*o));
    if (!o) {
		SLIM_FROM_POP();
        return slim_nil;
    }
    jsFCell_SetVTable(&o->b.u.CellObject.b, &TDOMObj_DOMEventObj_gVTable.b);
	if (!TDOMObj_DOMEventObj_Initialize(o, sii_reint_cast(jsbFThread *, in_thrd->fThread), cls, in_context_object, in_bind)) {
		SLIM_FROM_POP();
		return slim_nil;
	}
	if (!TJSObject_GCLock(cls, &o->b)) {
		SLIM_FROM_POP();
		return slim_nil;
	}
	SLIM_FROM_POP();
    return &o->b;
}

TDOMObj
TScriptEngine_NewDOMEventObj(TScriptEngine self, slim_int in_module, TDOMBind *in_bind)
{
	TDOMObj obj, context_object;
	TJSClass *classe;
	TJSValue v;
	TDOMEvent domevent;
	TJSDelayCCodeObject *method_list;
	classe = TJSThread_JSClass(self);

	domevent = TDOMBind_NewDOMEvent(in_bind, in_module);
	if (!domevent) {
		TScriptEngine_SetMemoryError(self);
		return TDOMObj_Nil;
	}

	context_object = TDOMBind_ContextObject(in_bind);
	obj = TDOMObj_DOMEventObj_New(self, context_object, in_bind, JS_OBJ_GCLOCK);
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

	switch (in_module) {
	case SLIM_DOMEVENT_MODULE_MOUSEEVENTS:
		method_list = in_bind->fClass->fDOMMouseEventObj_MethodList;
		break;
	case SLIM_DOMEVENT_MODULE_KEYEVENTS:
		method_list = in_bind->fClass->fDOMKeyEventObj_MethodList;
		break;
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
	case SLIM_DOMEVENT_MODULE_STORAGEEVENTS:
		method_list = in_bind->fClass->fDOMStorageEventObj_MethodList;
		break;
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
#ifdef SLIM_CONFIG_USE_XDM
	case SLIM_DOMEVENT_MODULE_MESSAGEEVENTS:
		method_list = in_bind->fClass->fDOMMessageEventObj_MethodList;
		break;
#endif /* SLIM_CONFIG_USE_XDM */
	default:
		method_list = in_bind->fClass->fDOMEventObj_MethodList;
		break;
	}
	TJSObject_PutDelayCCodeObj(self, obj, context_object, method_list, SLIM_DOMBIND_EVENTOBJ_METHODS);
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
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
static sii_bool
jsbFBindObject_DOMEventObj_EventObjState_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	THistoryEntry *current_entry;
	THistoryNodePane *pane_node;
	TScriptEngineClass *classe;
	TScriptEngine engine;
	TBrowserWindow *bw;
	TBrowserPane *pane;
	TDOMEvent domevent;
	slim_pix pane_pix;
	TDOMObj this_obj;
	TDOMBind *bind;
	jsFValue v;

	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	classe = TScriptEngine_Class(engine);
	this_obj = sii_down_cast(TDOMObj, jsFValue_GetObject(*in_this));
	SLIM_VERIFY(ScriptEngine_DOMEventObjPeekValue(classe, this_obj, &bind, &domevent));

	pane = TDOMBind_DOMEventPane(bind, domevent);
	bw = TBrowserPane_BrowserWindow(pane);
	v = jsFValue_ValueOfNull();
	if ((TContent_By(pane->fContent) & (SLIM_CONTENT_BY_RELOAD|SLIM_CONTENT_BY_REFRESH)) 
		|| (TContent_By(TBrowserWindow_RootPane(bw)->fContent) & (SLIM_CONTENT_BY_RELOAD|SLIM_CONTENT_BY_REFRESH))) {
		return jsFState_DoReturn(in_js, v);
	}

	current_entry = TBrowserHistory_LockItem(&bw->fHistory, bw->fHistory.fCurrentEntry);
	pane_pix = TBrowserHistory_FindByPane(&bw->fHistory, current_entry->fPaneNode, pane);
	if (pane_pix == slim_pix_nil) {
		TBrowserHistory_UnlockItem(&bw->fHistory, bw->fHistory.fCurrentEntry);
		return jsFState_DoReturn(in_js, v);
	}

	pane_node = TBrowserHistory_LockItem(&bw->fHistory, pane_pix);
	if (pane_node != slim_nil) {
		if (!pane_node->fSessionHistoryInfo) {
			TBrowserHistory_UnlockItem(&bw->fHistory, pane_pix);
			TBrowserHistory_UnlockItem(&bw->fHistory, bw->fHistory.fCurrentEntry);
			return jsFState_DoReturn(in_js, v);
		} else if (pane_node->fSessionHistoryInfo->fAnyData) {
			TBrowserHistory_UnlockItem(&bw->fHistory, pane_pix);
			TBrowserHistory_UnlockItem(&bw->fHistory, bw->fHistory.fCurrentEntry);
			return jsFState_DoReturn(in_js, *(jsFValue *)pane_node->fSessionHistoryInfo->fAnyData);
		} else if (pane_node->fSessionHistoryInfo->fAnyDataSS) {
			/* TODO: value of object type of any data */
			switch (pane_node->fSessionHistoryInfo->fAnyDataType) {
			case jsFValue_TYPE_VOID:
				v = jsFValue_ValueOfVoid();
				break;
			case jsFValue_TYPE_UNDEFINED:
				v = jsFValue_ValueOfUndefined();
				break;
			case jsFValue_TYPE_NULL:
				v = jsFValue_ValueOfBooleanTrue();
				break;
			case jsFValue_TYPE_ERROR:
				v = jsFValue_ValueOfError();
				break;
			case jsFValue_TYPE_BOOLEAN_FALSE:
				v = jsFValue_ValueOfBooleanFalse();
				break;
			case jsFValue_TYPE_BOOLEAN_TRUE:
				v = jsFValue_ValueOfBooleanTrue();
				break;
			case jsFValue_TYPE_NUMBER_NAN:
				v = jsFValue_ValueOfNumberNaN();
				break;
			case jsFValue_TYPE_NUMBER_NEGATIVE_ZERO:
				v = jsFValue_ValueOfNumberNegativeZero();
				break;
			case jsFValue_TYPE_NUMBER_POSITIVE_INFINITY:
				v = jsFValue_ValueOfNumberPositiveInfinity();
				break;
			case jsFValue_TYPE_NUMBER_NEGATIVE_INFINITY:
				v = jsFValue_ValueOfNumberNegativeInfinity();
				break;
			case jsFValue_TYPE_NUMBER_INTEGER:
			{
				sii_int n;

				n = slim_ss_strtoi(TString_Lock(pane_node->fSessionHistoryInfo->fAnyDataSS), TString_Length(pane_node->fSessionHistoryInfo->fAnyDataSS), slim_nil, slim_nil, 10);
				v = jsFValue_ValueOfNumberInteger(n);
				TString_Unlock(pane_node->fSessionHistoryInfo->fAnyDataSS);
				break;
			}
			case jsFValue_TYPE_NUMBER_DOUBLE:
			{
				jsFCellNumberDouble *value;
				sii_double n;

				n = slim_ss_strtoui32(TString_Lock(pane_node->fSessionHistoryInfo->fAnyDataSS), TString_Length(pane_node->fSessionHistoryInfo->fAnyDataSS), slim_nil, slim_nil, 10);
				value = jsFState_NewCellNumberDouble(in_js, n);
				v = jsFValue_ValueOfCellNumberDouble(value);
				TString_Unlock(pane_node->fSessionHistoryInfo->fAnyDataSS);
				break;
			}
			case jsFValue_TYPE_STRING:
			{
				jsFCellString *str;

				str = jsFState_NewCellStringSSA(in_js, TString_Lock(pane_node->fSessionHistoryInfo->fAnyDataSS), TString_Length(pane_node->fSessionHistoryInfo->fAnyDataSS));
				if (str) {
					v = jsFValue_ValueOfString(str);
					if (!jsFValue_IsString(v)) {
						v = jsFValue_PrimitiveToString(v, in_js);
					} else if (!jsFValue_IsNumber(v)) {
						v = jsFValue_PrimitiveToNumber(v, in_js);
					}
				}
				TString_Unlock(pane_node->fSessionHistoryInfo->fAnyDataSS);
			}
			break;
			case jsFValue_TYPE_OBJECT:
			case jsFValue_TYPE_OBJECTPROPENUM:
			case jsFValue_TYPE_LAMBDA:
			case jsFValue_TYPE_VARREF:
			case jsFValue_TYPE_SUBSTRINGARRAY:
			case jsFValue_TYPE_JSONPARSER:
			case jsFValue_TYPE_JSONSTRINGIFIER:
			case jsFValue_TYPE_GETTERSETTER:
				break;
			default:
				break;
			}
		}
	}
	TBrowserHistory_UnlockItem(&bw->fHistory, pane_pix);
	TBrowserHistory_UnlockItem(&bw->fHistory, bw->fHistory.fCurrentEntry);
	return jsFState_DoReturn(in_js, v);
}
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
static sii_bool
jsbFBindObject_DOMEventObj_EventObjType_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TDOMEventObj this_obj;
	jsbFString *type;
	jsFValue v;

	this_obj = sii_down_cast(TDOMEventObj, jsFValue_GetObject(*in_this));
	type = this_obj->fType;
	if (type) {
		v = jsFValue_ValueOfString(type);
	} else {
		v = jsFValue_ValueOfNull();
	}

	return jsFState_DoReturn(in_js, v);
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEventCurrentFlag_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, slim_int in_flag)
{
	TScriptEngine engine;
	TScriptEngineClass *classe;
	TDOMObj this_obj;
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;
	sii_bool can_bubbles;

    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	classe = TScriptEngine_Class(engine);
	this_obj = sii_down_cast(TDOMObj, jsFValue_GetObject(*in_this));
	if (!ScriptEngine_DOMEventObjPeekValue(classe, this_obj, &bind, &domevent)) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return sii_false;
	}

	idomevent = TDOMBind_LockDOMEvent(bind, domevent);
	can_bubbles = idomevent->fPageEvent.u.Object.fCurrentFlag & in_flag;
	TDOMBind_UnlockDOMEvent(bind, domevent);

	return jsFState_DoReturn(in_js, jsFValue_ValueOfBoolean(can_bubbles));
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEventCurrentFlag_Set(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, slim_int in_flag, slim_bool in_enable)
{
	TScriptEngine engine;
	TScriptEngineClass *classe;
	TDOMObj this_obj;
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;

	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	classe = TScriptEngine_Class(engine);
	this_obj = sii_down_cast(TDOMObj, jsFValue_GetObject(*in_this));
	if (!ScriptEngine_DOMEventObjPeekValue(classe, this_obj, &bind, &domevent)) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return sii_false;
	}

	idomevent = TDOMBind_LockDOMEvent(bind, domevent);
	if (in_enable) {
		idomevent->fPageEvent.u.Object.fCurrentFlag |= in_flag;
	} else {
		idomevent->fPageEvent.u.Object.fCurrentFlag &= ~in_flag;
	}
	TDOMBind_UnlockDOMEvent(bind, domevent);	

	return jsFState_DoReturn(in_js, jsFValue_ValueOfVoid());
}

static sii_bool
jsbFBindObject_DOMEventObj_Cancelable_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return jsbFBindObject_DOMEventObj_PageEventCurrentFlag_Get(in_js, in_this, in_nargs, SLIM_PAGEEVENT_FLAG_CANCELABLE);
}

static sii_bool
jsbFBindObject_DOMEventObj_Bubbles_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return jsbFBindObject_DOMEventObj_PageEventCurrentFlag_Get(in_js, in_this, in_nargs, SLIM_PAGEEVENT_FLAG_BUBBLESUP);
}

static sii_bool
jsbFBindObject_DOMEventObj_CancelBubble_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return jsbFBindObject_DOMEventObj_PageEventCurrentFlag_Get(in_js, in_this, in_nargs, SLIM_PAGEEVENT_FLAG_CANCELBUBBLE);
}

static sii_bool
jsbFBindObject_DOMEventObj_ReturnValue_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return jsbFBindObject_DOMEventObj_PageEventCurrentFlag_Get(in_js, in_this, in_nargs, SLIM_PAGEEVENT_FLAG_RETURNVALUE);
}

static sii_bool
jsbFBindObject_DOMEventObj_CancelBubble_Set(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TScriptEngineClass *classe;
	TBrowserPane *pane;
	TDOMBind *bind;
	TDOMEvent domevent;
	TDOMObj this_obj;
	sii_bool  cancelBubble = sii_false;
	jsFValue v;

	v = jsFState_GetArgument(in_js, 0);
	if (jsFValue_IsUndefined(v)) {
		cancelBubble = sii_false;
	} else {
		if (jsFValue_IsBoolean(v)) {
			cancelBubble = jsFValue_IsBooleanTrue(v);
		} else {
			cancelBubble = jsFValue_BooleanValueOf(v);
		}
	}

	if (jsbFBindObject_DOMEventObj_PageEventCurrentFlag_Set(in_js, in_this, in_nargs, SLIM_PAGEEVENT_FLAG_CANCELBUBBLE, cancelBubble)) {
		/* do cancleBubble */
		engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
		classe = TScriptEngine_Class(engine);
		this_obj = sii_down_cast(TDOMObj, jsFValue_GetObject(*in_this));
		if (!ScriptEngine_DOMEventObjPeekValue(classe, this_obj, &bind, &domevent)) {
			jsFState_SetLastError(in_js, jsFState_E_FATAL);
			return sii_false;
		}
		pane = TDOMBind_DOMEventPane(bind, domevent);
		TPageDepot_SetClearEventFlag(&pane->fPageDepot, (slim_opaque)engine, (slim_opaque)this_obj,
			(cancelBubble ? SLIM_PAGEEVENT_FLAG_STOPPED : SLIM_FLAG_NONE),
			(cancelBubble ? SLIM_FLAG_NONE : SLIM_PAGEEVENT_FLAG_STOPPED));
	}
	return sii_true;
}

static sii_bool
jsbFBindObject_DOMEventObj_ReturnValue_Set(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TScriptEngineClass *classe;
	TBrowserPane *pane;
	TDOMBind *bind;
	TDOMEvent domevent;
	TDOMObj this_obj;
	sii_bool  return_value = sii_false;
	jsFValue v;
	
	v = jsFState_GetArgument(in_js, 0);
	if (jsFValue_IsUndefined(v)) {
		return_value = sii_false;
	} else {
		if (jsFValue_IsBoolean(v)) {
			return_value = jsFValue_IsBooleanTrue(v);
		} else {
			return_value = jsFValue_BooleanValueOf(v);
		}
	}
	
	if (jsbFBindObject_DOMEventObj_PageEventCurrentFlag_Set(in_js, in_this, in_nargs, SLIM_PAGEEVENT_FLAG_RETURNVALUE, return_value)) {
		engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
		classe = TScriptEngine_Class(engine);
		this_obj = sii_down_cast(TDOMObj, jsFValue_GetObject(*in_this));
		if (!ScriptEngine_DOMEventObjPeekValue(classe, this_obj, &bind, &domevent)) {
			jsFState_SetLastError(in_js, jsFState_E_FATAL);
			return sii_false;
		}
		pane = TDOMBind_DOMEventPane(bind, domevent);
		TPageDepot_SetEventReturnValue(&pane->fPageDepot, (slim_opaque)engine, (slim_opaque)this_obj, &v);
	}
	return sii_true;
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEventMouseAttributes_Get(jsFState *in_js, jsFValue *in_this, TPageEvent_Mouse *out_event)
{
	TScriptEngine engine;
	TScriptEngineClass *classe;
	TDOMObj this_obj;
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;

    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	classe = TScriptEngine_Class(engine);
	this_obj = sii_down_cast(TDOMObj, jsFValue_GetObject(*in_this));
	if (!ScriptEngine_DOMEventObjPeekValue(classe, this_obj, &bind, &domevent)) {
		return sii_false;
	}

	idomevent = TDOMBind_LockDOMEvent(bind, domevent);
	slim_memcpy(out_event, &idomevent->fPageEvent.u.Mouse, sizeof(TPageEvent_Mouse));
	TDOMBind_UnlockDOMEvent(bind, domevent);

	return sii_true;
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEventMouseClientX_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TPageEvent_Mouse event;

	if (!jsbFBindObject_DOMEventObj_PageEventMouseAttributes_Get(in_js, in_this, &event)) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return sii_false;
	}

	return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(event.fX));
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEventMouseClientY_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TPageEvent_Mouse event;

	if (!jsbFBindObject_DOMEventObj_PageEventMouseAttributes_Get(in_js, in_this, &event)) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return sii_false;
	}

	return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(event.fY));
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEventMouseScreenX_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TPageEvent_Mouse event;

	if (!jsbFBindObject_DOMEventObj_PageEventMouseAttributes_Get(in_js, in_this, &event)) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return sii_false;
	}

	return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(event.fScreenX));
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEventMouseScreenY_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TPageEvent_Mouse event;

	if (!jsbFBindObject_DOMEventObj_PageEventMouseAttributes_Get(in_js, in_this, &event)) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return sii_false;
	}

	return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(event.fScreenY));
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEventMouseButton_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TPageEvent_Mouse event;
	sii_int button;

	if (!jsbFBindObject_DOMEventObj_PageEventMouseAttributes_Get(in_js, in_this, &event)) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return sii_false;
	}

	switch (event.fButton)
	{
	default:
		button = 0;
		break;
	case SLIM_MOUSEBUTTON_CENTER:
		button = 1;
		break;
	case SLIM_MOUSEBUTTON_RIGHT:
		button = 2;
		break;
	}

	return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(button));
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEventMouseWhich_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TPageEvent_Mouse event;
	sii_int which;

	if (!jsbFBindObject_DOMEventObj_PageEventMouseAttributes_Get(in_js, in_this, &event)) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return sii_false;
	}

	switch (event.fButton)
	{
	default:
		which = 1;
		break;
	case SLIM_MOUSEBUTTON_CENTER:
		which = 2;
		break;
	case SLIM_MOUSEBUTTON_RIGHT:
		which = 3;
		break;
	}

	return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(which));
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEventKeyModifiers_Get(jsFState *in_js, jsFValue *in_this, slim_int *out_modifiers)
{
	TScriptEngine engine;
	TScriptEngineClass *classe;
	TDOMObj this_obj;
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;

    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	classe = TScriptEngine_Class(engine);
	this_obj = sii_down_cast(TDOMObj, jsFValue_GetObject(*in_this));
	if (!ScriptEngine_DOMEventObjPeekValue(classe, this_obj, &bind, &domevent)) {
		return sii_false;
	}

	idomevent = TDOMBind_LockDOMEvent(bind, domevent);
	*out_modifiers = idomevent->fPageEvent.u.Mouse.fModifiers;
	TDOMBind_UnlockDOMEvent(bind, domevent);

	return sii_true;
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEventShiftKey_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	slim_int modifiers;
	jsFValue v;

	if (!jsbFBindObject_DOMEventObj_PageEventKeyModifiers_Get(in_js, in_this, &modifiers))
		return sii_false;

	v = jsFValue_ValueOfBoolean(modifiers & SLIM_SHIFT_MASK);

	return jsFState_DoReturn(in_js, v);
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEventCtrlKey_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	slim_int modifiers;
	jsFValue v;

	if (!jsbFBindObject_DOMEventObj_PageEventKeyModifiers_Get(in_js, in_this, &modifiers))
		return sii_false;

	v = jsFValue_ValueOfBoolean(modifiers & SLIM_CTRL_MASK);

	return jsFState_DoReturn(in_js, v);
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEventMetaKey_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	slim_int modifiers;
	jsFValue v;

	if (!jsbFBindObject_DOMEventObj_PageEventKeyModifiers_Get(in_js, in_this, &modifiers))
		return sii_false;

	v = jsFValue_ValueOfBoolean(modifiers & SLIM_META_MASK);

	return jsFState_DoReturn(in_js, v);
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEventAltKey_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	slim_int modifiers;
	jsFValue v;

	if (!jsbFBindObject_DOMEventObj_PageEventKeyModifiers_Get(in_js, in_this, &modifiers))
		return sii_false;

	v = jsFValue_ValueOfBoolean(modifiers & SLIM_ALT_MASK);

	return jsFState_DoReturn(in_js, v);
}
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_State_GetProc[] = {
	jsbFBindObject_DOMEventObj_EventObjState_Get
};
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_Type_GetProc[] = {
	jsbFBindObject_DOMEventObj_EventObjType_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_Cancelable_GetProc[] = {
	jsbFBindObject_DOMEventObj_Cancelable_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_Bubbles_GetProc[] = {
	jsbFBindObject_DOMEventObj_Bubbles_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_ClientX_GetProc[] = {
	jsbFBindObject_DOMEventObj_PageEventMouseClientX_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_ClientY_GetProc[] = {
	jsbFBindObject_DOMEventObj_PageEventMouseClientY_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_ScreenX_GetProc[] = {
	jsbFBindObject_DOMEventObj_PageEventMouseScreenX_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_ScreenY_GetProc[] = {
	jsbFBindObject_DOMEventObj_PageEventMouseScreenY_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_Button_GetProc[] = {
	jsbFBindObject_DOMEventObj_PageEventMouseButton_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_Which_GetProc[] = {
	jsbFBindObject_DOMEventObj_PageEventMouseWhich_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_ShiftKey_GetProc[] = {
	jsbFBindObject_DOMEventObj_PageEventShiftKey_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_CtrlKey_GetProc[] = {
	jsbFBindObject_DOMEventObj_PageEventCtrlKey_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_MetaKey_GetProc[] = {
	jsbFBindObject_DOMEventObj_PageEventMetaKey_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_AltKey_GetProc[] = {
	jsbFBindObject_DOMEventObj_PageEventAltKey_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_cancelBubble_GetProc[] = {
	jsbFBindObject_DOMEventObj_CancelBubble_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_cancelBubble_SetProc[] = {
	jsbFBindObject_DOMEventObj_CancelBubble_Set
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_returnValue_GetProc[] = {
	jsbFBindObject_DOMEventObj_ReturnValue_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_returnValue_SetProc[] = {
	jsbFBindObject_DOMEventObj_ReturnValue_Set
};

struct TReadonlyPropertyAttributes_ {
	sii_wchar *fName;
	sii_int fNameLen;
	SII_ROM jsFNativeFunctionProc *fProcArray;
};
typedef struct TReadonlyPropertyAttributes_ TReadonlyPropertyAttributes;

#define TReadonlyPropertyAttributes_Set(self, in_name, in_name_len, in_proc_array) {	\
	(self)->fName = (in_name);															\
	(self)->fNameLen = (in_name_len);													\
	(self)->fProcArray = (in_proc_array);												\
}

struct TReadWritePropertyAttributes_ {
	sii_wchar *fName;
	sii_int fNameLen;
	SII_ROM jsFNativeFunctionProc *fGetProcArray;
	SII_ROM jsFNativeFunctionProc *fSetProcArray;
};
typedef struct TReadWritePropertyAttributes_ TReadWritePropertyAttributes;

#define TReadWritePropertyAttributes_Set(self, in_name, in_name_len, in_get_proc_array, in_set_proc_array) {	\
	(self)->fName = (in_name);															\
	(self)->fNameLen = (in_name_len);													\
	(self)->fGetProcArray = (in_get_proc_array);												\
	(self)->fSetProcArray = (in_set_proc_array);												\
}

static slim_bool
TScriptEngine_DOMEventObjAddReadonlyProperty(TScriptEngine self, TDOMObj in_event_obj,
	TReadonlyPropertyAttributes *in_attr)
{
	TScriptEngineClass *classe;
	jsbFThread *js_thrd;
	jsbFBindContext *bind_context;
	jsbFObject *cell_object;
	jsbFString *prop_string;
	jsFPropertyRef_EError referr;
	jsFPropertyRef propref;

	classe = TScriptEngine_Class(self);
	js_thrd = sii_reint_cast(jsbFThread *, self->fThread);
	bind_context = sii_reint_cast(jsbFBindContext *, classe->fBindContext);
	cell_object = iTDOMObj_CellObject(in_event_obj);
	prop_string = jsbFBindContext_NewStringSS(bind_context, in_attr->fName, in_attr->fNameLen);
	if (!prop_string)
		return slim_false;
	referr = jsFCellObject_GetRef(cell_object, js_thrd, jsFValue_ValueOfString(prop_string), &propref);
	switch (referr)
	{
	case jsFPropertyRef_E_FATAL:
		return slim_false;
	case jsFPropertyRef_E_FOUND:
		return slim_true;
	case jsFPropertyRef_E_NOTFOUND:
		return (slim_bool) jsbFObject_AddNativeProgressiveProperty(cell_object, js_thrd, prop_string, in_attr->fProcArray, sii_nil, jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_READONLY, sii_false);
	default:
		SLIM_ASSERT(0);
	}
	return slim_false;
}

static slim_bool
TScriptEngine_DOMEventObjAddReadWriteProperty(TScriptEngine self, TDOMObj in_event_obj,
	TReadWritePropertyAttributes *in_attr)
{
	TScriptEngineClass *classe;
	jsbFThread *js_thrd;
	jsbFBindContext *bind_context;
	jsbFObject *cell_object;
	jsbFString *prop_string;
	jsFPropertyRef_EError referr;
	jsFPropertyRef propref;

	classe = TScriptEngine_Class(self);
	js_thrd = sii_reint_cast(jsbFThread *, self->fThread);
	bind_context = sii_reint_cast(jsbFBindContext *, classe->fBindContext);
	cell_object = iTDOMObj_CellObject(in_event_obj);
	prop_string = jsbFBindContext_NewStringSS(bind_context, in_attr->fName, in_attr->fNameLen);
	if (!prop_string)
		return slim_false;
	referr = jsFCellObject_GetRef(cell_object, js_thrd, jsFValue_ValueOfString(prop_string), &propref);
	switch (referr) {
		case jsFPropertyRef_E_FATAL:
			return slim_false;
		case jsFPropertyRef_E_FOUND:
			return slim_true;
		case jsFPropertyRef_E_NOTFOUND:
			return (slim_bool) jsbFObject_AddNativeProgressiveProperty(cell_object, js_thrd, prop_string, in_attr->fGetProcArray, in_attr->fSetProcArray, jsFProperty_FLAG_DONTDELETE, sii_false);
		default:
			SLIM_ASSERT(0);
	}
	return slim_false;
}

static slim_bool
TScriptEngine_DOMEventObjInitEventX(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target, slim_bool in_copy_event)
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
  void               initEvent(in DOMString eventTypeArg, 
                               in boolean canBubbleArg, 
                               in boolean cancelableArg);
};
 */
	TDOMValue v;
	slim_char *event_type;
	TScriptEngineClass *classe;
	slim_time current_time;
	slim_int len;
	TDOMEventObj extended_event_obj;
	jsbFString *type_string;
	TReadonlyPropertyAttributes prop_attr;
	TReadWritePropertyAttributes prop_attr1;
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;

	SLIM_ASSERT(jsFCellObject_MatchesDOMEventObjClass(iTDOMObj_CellObject(in_event_obj)));
	extended_event_obj = sii_down_cast(TDOMEventObj, in_event_obj);
	classe = TScriptEngine_Class(self);

	if (in_copy_event) {
		if (!ScriptEngine_DOMEventObjPeekValue(classe, in_event_obj, &bind, &domevent))
			return slim_false;
		idomevent = TDOMBind_LockDOMEvent(bind, domevent);
		idomevent->fPageEvent.u.Object.fCurrentFlag = in_event->u.Object.fCurrentFlag;
		TDOMBind_UnlockDOMEvent(bind, domevent);
	}

	TDOMValue_SetInt(self, &v, SLIM_PAGEEVENT_PHASE_CAPTURING_PHASE);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_CAPTURING_PHASE,
		SLIM_TKLEN_DOMEA_CAPTURING_PHASE, &v, JS_A_READONLY);
	TDOMValue_SetInt(self, &v, SLIM_PAGEEVENT_PHASE_AT_TARGET);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_AT_TARGET,
		SLIM_TKLEN_DOMEA_AT_TARGET, &v, JS_A_READONLY);
	TDOMValue_SetInt(self, &v, SLIM_PAGEEVENT_PHASE_BUBBLING_PHASE);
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
	type_string = JSUtil_NewStringFromArchCharSetSS(self, event_type, len);
	if (!type_string)
		return slim_false;
	extended_event_obj->fType = type_string;
	if (in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_USER) {
		TFixedString_Unlock(in_event->u.Object.fEventTypeName);
	}
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_type, LOOM_VCLEN_DOMGLUEID_type, TDOMObj_DOMEventObj_Type_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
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
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_bubbles, LOOM_VCLEN_DOMGLUEID_bubbles, TDOMObj_DOMEventObj_Bubbles_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
	/* cancelable */
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_cancelable, LOOM_VCLEN_DOMGLUEID_cancelable, TDOMObj_DOMEventObj_Cancelable_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
	/* cancelBubble */
	TReadWritePropertyAttributes_Set(&prop_attr1, LOOM_VCNAM_DOMGLUEID_cancelBubble, LOOM_VCLEN_DOMGLUEID_cancelBubble, TDOMObj_DOMEventObj_cancelBubble_GetProc, TDOMObj_DOMEventObj_cancelBubble_SetProc);
	if (!TScriptEngine_DOMEventObjAddReadWriteProperty(self, in_event_obj, &prop_attr1))
		return slim_false;
	/* returnValue */
	TReadWritePropertyAttributes_Set(&prop_attr1, LOOM_VCNAM_DOMGLUEID_returnValue, LOOM_VCLEN_DOMGLUEID_returnValue, TDOMObj_DOMEventObj_returnValue_GetProc, TDOMObj_DOMEventObj_returnValue_SetProc);
	if (!TScriptEngine_DOMEventObjAddReadWriteProperty(self, in_event_obj, &prop_attr1))
		return slim_false;
	/* timeStamp */
	if (slim_time_currenttime(&current_time)) {
		TDOMValue_SetTime(self, &v, slim_true, &current_time);
	} else {
		TDOMValue_SetInt(self, &v, 0);
	}
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_timeStamp,
		SLIM_TKLEN_DOMEA_timeStamp, &v, JS_A_READONLY);
	return slim_true;
}

slim_bool
TScriptEngine_DOMEventObjInitEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target)
{
	return TScriptEngine_DOMEventObjInitEventX(self, in_event_obj, in_event, in_target, slim_true);
}

/* initMouseEvent */

static slim_bool
TScriptEngine_DOMEventObjInitMouseEventX(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target, TDOMObj in_view,
	TDOMObj in_related_target, TDOMObj in_from_target, TDOMObj in_to_target, slim_bool in_copy_event);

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
	jsbFString *eventphase_name;
    jsFPropertyRef_EError ref_err;
    jsFPropertyRef propref;

	classe = TScriptEngine_Class(self);
	if (!ScriptEngine_DOMEventObjPeekValue(classe, in_event_obj, &bind, &domevent)) {
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetFatalError(self);
		return;
	}

	/* Search "eventPhase" property */
	if (!TScriptEngine_InvokeGetRefSS(self, in_event_obj, SLIM_TKNAM_DOMEA_eventPhase, SLIM_TKLEN_DOMEA_eventPhase, &eventphase_name, &ref_err, &propref)) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	if (ref_err == jsFPropertyRef_E_FOUND) {
		/* Get "eventPhase" property */
		/* CAUTION: [loom] "eventPhase" property of DOM event object isn't a Getter/Setter. So we can invoke Get directly. */
		SLIM_ASSERT(!jsFPropertyRef_IsGetterSetter(&propref));
		v = jsFCellObject_Get(iTDOMObj_CellObject(in_event_obj), sii_reint_cast(jsbFThread *, self->fThread), jsFValue_ValueOfString(eventphase_name));
		if (jsFValue_Failed(v)) {
			TScriptEngine_SetFatalError(self);
			return;
		}
		/* Check value of "eventPhase" property */
		if (TDOMValue_IsInt(&v)) {
			phase = TDOMValue_GetInt(&v);
			if (phase >= SLIM_PAGEEVENT_PHASE_CAPTURING_PHASE) {
				TScriptEngine_SetReturn_void(self);
				return;
			}
		}
	}

	type_arg = TDOMArgs_ToString(self, in_reg, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!type_arg) {
		return;
	}
	can_bubble_arg = TDOMArgs_ToBoolean(self, in_reg, 1);
	cancelable_arg = TDOMArgs_ToBoolean(self, in_reg, 2);
	err = TDOMArgs_GetDOMObj(in_reg, 3, &view_arg);
	if (err != SLIM_E_OK) {
		view_arg = slim_nil;
	}
	ok = TDOMArgs_ToNumber(self, in_reg, 4, &detail_arg); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!ok) {
		TDOMString_Delete(type_arg);
		return;
	}
	ok = TDOMArgs_ToNumber(self, in_reg, 5, &screen_x_arg); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!ok) {
		TDOMString_Delete(type_arg);
		return;
	}
	ok = TDOMArgs_ToNumber(self, in_reg, 6, &screen_y_arg); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!ok) {
		TDOMString_Delete(type_arg);
		return;
	}
	ok = TDOMArgs_ToNumber(self, in_reg, 7, &client_x_arg); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!ok) {
		TDOMString_Delete(type_arg);
		return;
	}
	ok = TDOMArgs_ToNumber(self, in_reg, 8, &client_y_arg); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!ok) {
		TDOMString_Delete(type_arg);
		return;
	}
	ctrl_key_arg = TDOMArgs_ToBoolean(self, in_reg, 9);
	alt_key_arg = TDOMArgs_ToBoolean(self, in_reg, 10);
	shift_key_arg = TDOMArgs_ToBoolean(self, in_reg, 11);
	meta_key_arg = TDOMArgs_ToBoolean(self, in_reg, 12);
	ok = TDOMArgs_ToNumber(self, in_reg, 13, &button_arg); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!ok) {
		TDOMString_Delete(type_arg);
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
			TDOMString_Delete(type_arg);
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
	TDOMString_Delete(type_arg);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	idomevent = TDOMBind_LockDOMEvent(bind, domevent);
	if (!TScriptEngine_DOMEventObjInitEventX(self, in_event_obj, &idomevent->fPageEvent, slim_nil, slim_false)) {
		TDOMBind_UnlockDOMEvent(bind, domevent);
		TScriptEngine_SetMemoryError(self);
		return;
	}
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
	if (!TScriptEngine_DOMEventObjInitMouseEventX(self, in_event_obj, &idomevent->fPageEvent, slim_nil, view_arg,
		related_target_arg, slim_nil, slim_nil, slim_false)) {
		TDOMBind_UnlockDOMEvent(bind, domevent);
		TScriptEngine_SetMemoryError(self);
		return;
	}
											
	TDOMBind_UnlockDOMEvent(bind, domevent);

	TScriptEngine_SetReturn_void(self);
}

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
/*----------------------------------------------------------------------------------------*/
	jsbFString *eventphase_name;
    jsFPropertyRef_EError ref_err;
    jsFPropertyRef propref;

	classe = TScriptEngine_Class(self);
	if (!ScriptEngine_DOMEventObjPeekValue(classe, in_event_obj, &bind, &domevent)) {
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetFatalError(self);
		return;
	}
	
	/* Search "eventPhase" property */
	if (!TScriptEngine_InvokeGetRefSS(self, in_event_obj, SLIM_TKNAM_DOMEA_eventPhase, SLIM_TKLEN_DOMEA_eventPhase, &eventphase_name, &ref_err, &propref)) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	if (ref_err == jsFPropertyRef_E_FOUND) {
		/* Get "eventPhase" property */
		/* CAUTION: [loom] "eventPhase" property of DOM event object isn't a Getter/Setter. So we can invoke Get directly. */
		SLIM_ASSERT(!jsFPropertyRef_IsGetterSetter(&propref));
		v = jsFCellObject_Get(iTDOMObj_CellObject(in_event_obj), sii_reint_cast(jsbFThread *, self->fThread), jsFValue_ValueOfString(eventphase_name));
		if (jsFValue_Failed(v)) {
			TScriptEngine_SetFatalError(self);
			return;
		}
		/* Check value of "eventPhase" property */
		if (TDOMValue_IsInt(&v)) {
			phase = TDOMValue_GetInt(&v);
			if (phase >= SLIM_PAGEEVENT_PHASE_CAPTURING_PHASE) {
				TScriptEngine_SetReturn_void(self);
				return;
			}
		}
	}
/*----------------------------------------------------------------------------------------*/
	/*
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
	*/
	argcount = TDOMArgs_Length(in_reg);
	if (8 > argcount || argcount > 10) {
		//TScriptEngine_SetSyntaxError(self);
		//TJSThread_SetSyntaxError(self);
		TScriptEngine_SetError(self);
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

static void
TScriptEngine_DOMEventObjInitUIEventX(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target, TDOMObj in_view, slim_bool in_copy_event)
{
	TDOMValue v;
	TScriptEngineClass *classe;
	classe = TScriptEngine_Class(self);

	if (!TScriptEngine_DOMEventObjInitEventX(self, in_event_obj, in_event, in_target, in_copy_event)) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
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

void
TScriptEngine_DOMEventObjInitUIEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target, TDOMObj in_view)
{
	TScriptEngine_DOMEventObjInitUIEventX(self, in_event_obj, in_event, in_target, in_view, slim_true);
}
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
/* PopStateEvent */
static void
TScriptEngine_InitPopStateEvent(TScriptEngine self, TDOMObj in_event_obj, TDOMObj in_function, TDOMArgs *in_argv)
{
	TDOMValue value;
	TScriptEngineClass *classe;
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;
	TDOMString type_arg;
	slim_int type, type_len, err;
	slim_bool can_bubble_arg, cancelable_arg;
	slim_char *type_s;

	classe = TScriptEngine_Class(self);
	if (!ScriptEngine_DOMEventObjPeekValue(classe, in_event_obj, &bind, &domevent)) {
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetFatalError(self);
		return;
	}

	type_arg = TDOMArgs_ToString(self, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!type_arg) {
		return;
	}

	type_s = TDOMString_Lock(type_arg);
	type_len = TDOMString_Length(type_arg);
	type = DOMUtil_FindEventType(&type_s, &type_len, slim_false);
	SLIM_ASSERT(type != SLIM_PAGEEVENT_TYPEID_NONE);

	can_bubble_arg = TDOMArgs_ToBoolean(self, in_argv, 1);
	cancelable_arg = TDOMArgs_ToBoolean(self, in_argv, 2);

	err = TDOMBind_DOMEventInitEvent(bind, domevent, type, type_s, type_len, can_bubble_arg, cancelable_arg);
	TDOMString_Unlock(type_arg);
	TDOMString_Delete(type_arg);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	idomevent = TDOMBind_LockDOMEvent(bind, domevent);
	if (!TScriptEngine_DOMEventObjInitEventX(self, in_event_obj, &idomevent->fPageEvent, slim_nil, slim_false)) {
		TScriptEngine_SetMemoryError(self);
		return;
	}

	TDOMArgs_GetItem(in_argv, 3, &value);
	TDOMValue_SetObj(&value, classe, in_event_obj);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_state, SLIM_TKLEN_DOMEA_state, &value, JS_A_READONLY);

	TDOMBind_UnlockDOMEvent(bind, domevent);

	TScriptEngine_SetReturn_void(self);
}

static void
TScriptEngine_DOMEventObjInitPopStateEventX(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target, TDOMObj in_view, slim_bool in_copy_event)
{
/*
introduced in http://www.w3.org/TR/html5/history.html#event-popstate

interface PopStateEvent : Event {
  readonly attribute any state;
  void initPopStateEvent(in DOMString typeArg,
              in boolean canBubbleArg,
              in boolean cancelableArg,
              in any stateArg);
};
*/
	TReadonlyPropertyAttributes prop_attr;

	if (!TScriptEngine_DOMEventObjInitEventX(self, in_event_obj, in_event, in_target, in_copy_event)) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	/* readonly attribute any state */
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_state, LOOM_VCLEN_DOMGLUEID_state, TDOMObj_DOMEventObj_State_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return;
	/* Ugh!: detail */
}

void
TScriptEngine_DOMEventObjInitPopStateEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target, TDOMObj in_view)
{
	TScriptEngine_DOMEventObjInitPopStateEventX(self, in_event_obj, in_event, in_target, in_view, slim_true);
}
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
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

static slim_bool
TScriptEngine_DOMEventObjInitMouseEventX(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target, TDOMObj in_view,
	TDOMObj in_related_target, TDOMObj in_from_target, TDOMObj in_to_target, slim_bool in_copy_event)
{
	TDOMValue v;
	TScriptEngineClass *classe;
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;
	TReadonlyPropertyAttributes prop_attr;
	slim_int layerX, layerY;
	classe = TScriptEngine_Class(self);
	SLIM_VERIFY(ScriptEngine_DOMEventObjPeekValue(classe, in_event_obj, &bind, &domevent));

	TScriptEngine_DOMEventObjInitUIEventX(self, in_event_obj, in_event, in_target, in_view, in_copy_event);

	/* Copy TPageEvent args to object's TPageEvent. */
	if (in_copy_event) {
		idomevent = TDOMBind_LockDOMEvent(bind, domevent);
		idomevent->fPageEvent.u.Mouse.fX = in_event->u.Mouse.fX;
		idomevent->fPageEvent.u.Mouse.fY = in_event->u.Mouse.fY;
		idomevent->fPageEvent.u.Mouse.fScreenX = in_event->u.Mouse.fScreenX;
		idomevent->fPageEvent.u.Mouse.fScreenY = in_event->u.Mouse.fScreenY;
		idomevent->fPageEvent.u.Mouse.fButton = in_event->u.Mouse.fButton;
		idomevent->fPageEvent.u.Mouse.fModifiers = in_event->u.Mouse.fModifiers;
		TDOMBind_UnlockDOMEvent(bind, domevent);
	}

	/* clientX, clientY(DOM) relative to the DOM implementation's client area */
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_clientX, LOOM_VCLEN_DOMGLUEID_clientX, TDOMObj_DOMEventObj_ClientX_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_clientY, LOOM_VCLEN_DOMGLUEID_clientY, TDOMObj_DOMEventObj_ClientY_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
	/* x, y */
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_x, LOOM_VCLEN_DOMGLUEID_x, TDOMObj_DOMEventObj_ClientX_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_x, LOOM_VCLEN_DOMGLUEID_x, TDOMObj_DOMEventObj_ClientY_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;

	/* x, y(IE) relative to a relatively positioned parent element. */
	/* offsetX, offsetY(IE) relative to the object firing the event. */ 
	TDOMValue_SetInt(self, &v, in_event->u.Mouse.fTargetX);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_offsetX, SLIM_TKLEN_DOMEA_offsetX, &v, JS_A_READONLY);
	TDOMValue_SetInt(self, &v, in_event->u.Mouse.fTargetY);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_offsetY, SLIM_TKLEN_DOMEA_offsetY, &v, JS_A_READONLY);

	/* pageX, pageY(N4) relative to a page */
	TDOMValue_SetInt(self, &v, in_event->u.Mouse.fDocumentX);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_pageX, SLIM_TKLEN_DOMEA_pageX, &v, JS_A_READONLY);
	TDOMValue_SetInt(self, &v, in_event->u.Mouse.fDocumentY);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_pageY, SLIM_TKLEN_DOMEA_pageY, &v, JS_A_READONLY);
	/* layerX, layerY(N4) relative to a layer */
	/* x, y(NS) synonym for layerX, layerY */
	TScriptEngine_GetLayerXY(self, in_event_obj, in_event, in_target, &layerX, &layerY);
	TDOMValue_SetInt(self, &v, layerX);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_layerX, SLIM_TKLEN_DOMEA_layerX, &v, JS_A_READONLY);
	TDOMValue_SetInt(self, &v, layerY);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_layerY, SLIM_TKLEN_DOMEA_layerY, &v, JS_A_READONLY);

	/* screenX, screenY(DOM) relative to a display */
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_screenX, LOOM_VCLEN_DOMGLUEID_screenX, TDOMObj_DOMEventObj_ScreenX_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_screenY, LOOM_VCLEN_DOMGLUEID_screenY, TDOMObj_DOMEventObj_ScreenY_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;

	/* width, height(N4) relative to a window(frame)??? */

	/* ctrlKey */
	/* altKey */
	/* shiftKey */
	/* metaKey */
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_ctrlKey, LOOM_VCLEN_DOMGLUEID_ctrlKey, TDOMObj_DOMEventObj_CtrlKey_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_altKey, LOOM_VCLEN_DOMGLUEID_altKey, TDOMObj_DOMEventObj_AltKey_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_shiftKey, LOOM_VCLEN_DOMGLUEID_shiftKey, TDOMObj_DOMEventObj_ShiftKey_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_metaKey, LOOM_VCLEN_DOMGLUEID_metaKey, TDOMObj_DOMEventObj_MetaKey_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;

	/* modifires(N4) */

	/* button(DOM). left = 0, middle = 1, right = 2 */
	/* button(IE). left = 1, middle = 4, right = 2 */
	/* which(N4). left = 1, middle = 2, right = 3 */
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_button, LOOM_VCLEN_DOMGLUEID_button, TDOMObj_DOMEventObj_Button_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_which, LOOM_VCLEN_DOMGLUEID_which, TDOMObj_DOMEventObj_Which_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;

	/* wheelDelta(IE) */
	TDOMValue_SetInt(self, &v, in_event->u.Mouse.fWheelDelta);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_wheelDelta, SLIM_TKLEN_DOMEA_wheelDelta, &v, JS_A_READONLY);

	/* detail(DOM) */
	TDOMValue_SetInt(self, &v, in_event->u.Mouse.fDetail);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_detail, SLIM_TKLEN_DOMEA_detail, &v, JS_A_READONLY);

	/* relatedTarget(DOM) */
	if (in_related_target) {
		TDOMValue_SetObj(&v, classe, in_related_target);
	} else {
		TDOMValue_SetNull(&v);
	}
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_relatedTarget,
		SLIM_TKLEN_DOMEA_relatedTarget, &v, JS_A_READONLY);

	/* fromElement, toElement(IE) */
	if (in_from_target) {
		TDOMValue_SetObj(&v, classe, in_from_target);
	} else {
		TDOMValue_SetNull(&v);
	}
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_fromElement,
		SLIM_TKLEN_DOMEA_fromElement, &v, JS_A_READONLY);
	if (in_to_target) {
		TDOMValue_SetObj(&v, classe, in_to_target);
	} else {
		TDOMValue_SetNull(&v);
	}
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_toElement,
		SLIM_TKLEN_DOMEA_toElement, &v, JS_A_READONLY);

	return slim_true;
}

slim_bool
TScriptEngine_DOMEventObjInitMouseEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target, TDOMObj in_view,
	TDOMObj in_related_target, TDOMObj in_from_target, TDOMObj in_to_target)
{
	return TScriptEngine_DOMEventObjInitMouseEventX(self, in_event_obj, in_event, in_target, in_view, in_related_target, in_from_target, in_to_target, slim_true);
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

	TScriptEngine_DOMEventObjInitUIEventX(self, in_event_obj, in_event, in_target, in_view, slim_true);

	/* keyCode, charCode, which */
	(*(TBrowserPane_PageDepot(pane))->fClass->fConvertToDOMKeyEventProc)(pane, in_event, &key_code, &char_code, &modifiers);
	TDOMValue_SetInt(self, &v, key_code);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_keyCode, SLIM_TKLEN_DOMEA_keyCode, &v, JS_A_READONLY);
	TDOMValue_SetInt(self, &v, char_code);
	TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_charCode, SLIM_TKLEN_DOMEA_charCode, &v, JS_A_READONLY);
	TDOMValue_SetInt(self, &v, key_code);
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

#ifdef SLIM_CONFIG_USE_WEBSTORAGE
void
TScriptEngine_DOMEventObjInitStorageEventX(TScriptEngine self, TDOMObj in_event_obj,
										  TPageEvent *in_event, TDOMObj in_target, TDOMValue *in_storage_area)
{
	TDOMValue v;
	TScriptEngineClass *classe;
	TDOMBind *bind;
	TDOMEvent domevent;
	slim_char *s;
	slim_int ret, bind_storage_type;
	TScriptEngineContext js_ctx;
	slim_bool ok;
	
	classe = TScriptEngine_Class(self);
	SLIM_VERIFY(ScriptEngine_DOMEventObjPeekValue(classe, in_event_obj, &bind, &domevent));
	
	if (!TScriptEngine_DOMEventObjInitEventX(self, in_event_obj, in_event, in_target, slim_true)) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	ok = TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_key, SLIM_TKLEN_DOMEA_key, &in_event->u.Storage.fKey, JS_A_READONLY);
	ok = ok && TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_oldValue, SLIM_TKLEN_DOMEA_oldValue, &in_event->u.Storage.fOldValue, JS_A_READONLY);
	ok = ok && TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_newValue, SLIM_TKLEN_DOMEA_newValue, &in_event->u.Storage.fNewValue, JS_A_READONLY);
	if (!ok) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	SLIM_ASSERT(in_event->u.Storage.fURL != slim_nil);
	s = TURLString_Lock(in_event->u.Storage.fURL);
	ok = TJSObject_PutSS_SS(self, in_event_obj, SLIM_TKNAM_DOMEA_url, SLIM_TKLEN_DOMEA_url,
					   s, TURLString_Length(in_event->u.Storage.fURL), JS_A_READONLY);
	TURLString_Unlock(in_event->u.Storage.fURL);
	if (!ok) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	/* Strings will free when finalize */
	if (in_storage_area != slim_nil) {
		ok = TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_storageArea, SLIM_TKLEN_DOMEA_storageArea, in_storage_area, JS_A_READONLY);
		if (!ok) {
			TScriptEngine_SetMemoryError(self);
			return;
		}
	} else {
		bind_storage_type = SLIM_DOM_BIND_TYPES;
		switch (in_event->u.Storage.fStorageType) {
		case SLIM_WEBSTORAGE_TYPE_LOCAL:
			bind_storage_type = SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT;
			break;
		case SLIM_WEBSTORAGE_TYPE_SESSION:
			bind_storage_type = SLIM_DOM_BIND_TYPE_SESSIONSTORAGE_OBJECT;
			break;
		case SLIM_WEBSTORAGE_TYPE_NONE:
			break;
		default:
			SLIM_ASSERT(slim_false);
			bind_storage_type = SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT;
		}
		if (in_event->u.Storage.fStorageType != SLIM_WEBSTORAGE_TYPE_NONE) {
			js_ctx = TScriptEngine_GetContext(self);
			SLIM_ASSERT(js_ctx != slim_nil);
			SLIM_ASSERT(TJSContext_GObj(js_ctx));
			ret = TDOMBind_CreateWebStorageObj(bind, self, TJSContext_GObj(js_ctx), (SLIM_TOKEN_DOM0A_Storage)->fAttrIFType, bind_storage_type, &v);
			if (ret != SLIM_E_OK) {
				TScriptEngine_SetMemoryError(self);
				return;
			}
		} else {
			v = in_event->u.Storage.fStorageObj;
		}
		ok = TJSObject_PutSS(self, in_event_obj, SLIM_TKNAM_DOMEA_storageArea, SLIM_TKLEN_DOMEA_storageArea, &v, JS_A_READONLY);
		if (!ok) {
			/* The object which created by CreateWebStorageObj does not have to free here.
			   Thus, it will be used at some future time */
			TScriptEngine_SetMemoryError(self);
			return;
		}
	}
}

void
TScriptEngine_DOMEventObjInitStorageEvent(TScriptEngine self, TDOMObj in_event_obj,
										  TPageEvent *in_event, TDOMObj in_target)
{
	TScriptEngine_DOMEventObjInitStorageEventX(self, in_event_obj, in_event, in_target, slim_nil);
}

static void
TScriptEngine_InitStorageEvent(TScriptEngine self, TDOMObj in_event_obj, TDOMObj in_function, TDOMArgs *in_reg)
{
	/*
   Introduced in DOM Level 2:
	interface StorageEvent : Event {
	  readonly attribute DOMString key;
	  readonly attribute any oldValue;
	  readonly attribute any newValue;
	  readonly attribute DOMString url;
	  readonly attribute Storage storageArea;
	  void initStorageEvent(in DOMString typeArg, in boolean canBubbleArg, in boolean cancelableArg, in DOMString keyArg, in any oldValueArg, in any newValueArg, in DOMString urlArg, in Storage storageAreaArg);
	};
	*/
	TScriptEngineClass *classe;
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;
	TDOMValue key_arg, old_value_arg, new_value_arg, storage_area_arg;
	TDOMString type_arg, url_arg;
	slim_bool can_bubble_arg, cancelable_arg;
	slim_char *type_s;
	slim_int type, type_len, err;
	TBrowserPane *pane;

	url_arg = slim_nil;
	idomevent = slim_nil;

	classe = TScriptEngine_Class(self);
	if (!ScriptEngine_DOMEventObjPeekValue(classe, in_event_obj, &bind, &domevent)) {
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetFatalError(self);
		return;
	}

	type_arg = TDOMArgs_ToString(self, in_reg, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!type_arg) {
		goto error_exit;
	}

	/* These arguments do not use */
	can_bubble_arg = TDOMArgs_ToBoolean(self, in_reg, 1);
	cancelable_arg = TDOMArgs_ToBoolean(self, in_reg, 2);
	TDOMArgs_GetItem(in_reg, 3, &key_arg);
	TDOMArgs_GetItem(in_reg, 4, &old_value_arg);
	TDOMArgs_GetItem(in_reg, 5, &new_value_arg);

	url_arg = TDOMArgs_ToString(self, in_reg, 6);
	if (!url_arg) {
		goto error_exit;
	}

	TDOMArgs_GetItem(in_reg, 7, &storage_area_arg);

	type_s = TDOMString_Lock(type_arg);
	type_len = TDOMString_Length(type_arg);
	type = DOMUtil_FindEventType(&type_s, &type_len, slim_false);
	err = TDOMBind_DOMEventInitEvent(bind, domevent, type, type_s, type_len, can_bubble_arg, cancelable_arg);
	TDOMString_Unlock(type_arg);
	TDOMString_Delete(type_arg);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	idomevent = TDOMBind_LockDOMEvent(bind, domevent);
	if (!TScriptEngine_DOMEventObjInitEventX(self, in_event_obj, &idomevent->fPageEvent, slim_nil, slim_false)) {
		TDOMBind_UnlockDOMEvent(bind, domevent);
		TScriptEngine_SetMemoryError(self);
		return;
	}

	pane = TDOMObj_GetBind(TScriptEngine_Class(self), in_event_obj)->fSelfPane;
	SLIM_ASSERT(pane != slim_nil);
	TPageEvent_Tidy(pane, &idomevent->fPageEvent);
 
	idomevent->fPageEvent.u.Object.fTarget = slim_pix_nil;
	idomevent->fPageEvent.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_STORAGE];
	idomevent->fPageEvent.u.Object.fCloneProc = TPageEvent_WebStorage_Clone;
	idomevent->fPageEvent.u.Object.fTidyProc = TPageEvent_WebStorage_Tidy;
	idomevent->fPageEvent.u.Storage.fCurrentFlag = idomevent->fPageEvent.u.Object.fEventType->fFlag;
	idomevent->fPageEvent.u.Storage.fURL = URLString_NewCS(TDOMString_Lock(url_arg));
	TDOMString_Unlock(url_arg);
	TDOMString_Delete(url_arg);

	if (idomevent->fPageEvent.u.Storage.fURL == slim_nil) {
		TDOMBind_UnlockDOMEvent(bind, domevent);
		TScriptEngine_SetMemoryError(self);
		goto error_exit;
	}

	idomevent->fPageEvent.u.Storage.fKey = key_arg;
	if(!TDOMValue_GCLock(TScriptEngine_Class(self), &idomevent->fPageEvent.u.Storage.fKey)) {
		TDOMValue_SetNull(&idomevent->fPageEvent.u.Storage.fKey);
		goto error_exit;
	}

	idomevent->fPageEvent.u.Storage.fOldValue = old_value_arg;
	if(!TDOMValue_GCLock(TScriptEngine_Class(self), &idomevent->fPageEvent.u.Storage.fOldValue)) {
		TDOMValue_SetNull(&idomevent->fPageEvent.u.Storage.fOldValue);
		goto error_exit;
	}
	idomevent->fPageEvent.u.Storage.fNewValue = new_value_arg;
	if(!TDOMValue_GCLock(TScriptEngine_Class(self), &idomevent->fPageEvent.u.Storage.fNewValue)) {
		TDOMValue_SetNull(&idomevent->fPageEvent.u.Storage.fNewValue);
		goto error_exit;
	}
	idomevent->fPageEvent.u.Storage.fStorageObj = storage_area_arg;
	idomevent->fPageEvent.u.Storage.fStorageType = SLIM_WEBSTORAGE_TYPE_NONE;

	TScriptEngine_DOMEventObjInitStorageEventX(self, in_event_obj, &idomevent->fPageEvent, slim_nil, &storage_area_arg);

	TDOMBind_UnlockDOMEvent(bind, domevent);

	TScriptEngine_SetReturn_void(self);
	return;

error_exit:
	/* TPageEvent_Tidy calls GCUnlock when GCLock failed */
	TPageEvent_Tidy(bind->fSelfPane, &idomevent->fPageEvent);
	TDOMBind_UnlockDOMEvent(bind, domevent);
	TScriptEngine_SetMemoryError(self);
	return;
}

SII_ROM jsbFNativeFunctionProc EventObj__method__initStorageEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToBooleanProgressive1,
	DOMUtil_ToBooleanProgressive2,
	DOMUtil_ToStringProgressive3,
	DOMUtil_ToStringProgressive4,
	DOMUtil_ToStringProgressive5,
	DOMUtil_ToStringProgressive6,
	DOMUtil_JustPushProgressive7,
	jsbFBindObject_CCodeProcCommon_Call,
};

void
DOMBind_StorageEventObjMethodList_Init(TJSDelayCCodeObject *in_list)
{
	DOMBind_EventObjMethodList_Init(in_list);

	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fDelayNewProc = JSDelayCCodeObject_New;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fAttr = JS_A_DONTENUM;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fName = LOOM_VCNAM_DOMGLUEID_initStorageEvent;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fLen = LOOM_VCLEN_DOMGLUEID_initStorageEvent;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fArgc = 8;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fFuncName = in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fName;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fCCodeProc = TScriptEngine_InitStorageEvent;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fCallProcArray = EventObj__method__initStorageEvent__ProcArray;

	slim_memset(in_list + (SLIM_DOMBIND_EVENTOBJ_METHODS + 1), 0, sizeof(TJSDelayCCodeObject));
}

#endif /* SLIM_CONFIG_USE_WEBSTORAGE */

static sii_bool
jsbFBindObject_DOMEventObj_EventPhase_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TScriptEngineClass *classe;
	TDOMObj this_obj;
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;
	sii_int event_phase;

    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	classe = TScriptEngine_Class(engine);
	this_obj = sii_down_cast(TDOMObj, jsFValue_GetObject(*in_this));
	if (!ScriptEngine_DOMEventObjPeekValue(classe, this_obj, &bind,	&domevent)) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return sii_false;
	}
	SLIM_ASSERT(bind);
	if (!bind)
		SLIM_ASSERT(bind);

	idomevent = TDOMBind_LockDOMEvent(bind, domevent);
	event_phase = idomevent->fEventPhase;
	TDOMBind_UnlockDOMEvent(bind, domevent);

	return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(event_phase));

}

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_EventPhase_GetProc[] = {
	jsbFBindObject_DOMEventObj_EventPhase_Get
};

static sii_bool
jsbFBindObject_DOMEventObj_CurrentTarget_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TDOMEventObj this_obj;
	TDOMObj target;
	jsFValue v;

	this_obj = sii_down_cast(TDOMEventObj, jsFValue_GetObject(*in_this));
	target = this_obj->fEventTarget;

	if (target != sii_nil) {
		v = jsFValue_ValueOfObject(iTJSObject_CellObject(target));
	} else {
		v = jsFValue_ValueOfNull();
	}

	return jsFState_DoReturn(in_js, v);

}

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_CurrentTarget_GetProc[] = {
	jsbFBindObject_DOMEventObj_CurrentTarget_Get
};

slim_bool
TScriptEngine_DOMEventObjPrepareDispatch(TScriptEngine self, TDOMObj in_event_obj,
										 TDOMObj in_current_target, slim_int in_event_phase)
{
	TScriptEngineClass *classe;
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;
	TDOMEventObj extended_event_obj;
	TReadonlyPropertyAttributes prop_attr;

	SLIM_ASSERT(jsFCellObject_MatchesDOMEventObjClass(iTDOMObj_CellObject(in_event_obj)));
	extended_event_obj = sii_down_cast(TDOMEventObj, in_event_obj);
	classe = TScriptEngine_Class(self);
	if (!ScriptEngine_DOMEventObjPeekValue(classe, in_event_obj, &bind, &domevent))
		return slim_false;

	/* Set currentTarget */
	extended_event_obj->fEventTarget = in_current_target;
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_currentTarget, LOOM_VCLEN_DOMGLUEID_currentTarget, TDOMObj_DOMEventObj_CurrentTarget_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;

	/* Set eventPhase */
	idomevent = TDOMBind_LockDOMEvent(bind, domevent);
	idomevent->fEventPhase = in_event_phase;
	TDOMBind_UnlockDOMEvent(bind, domevent);
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_eventPhase, LOOM_VCLEN_DOMGLUEID_eventPhase, TDOMObj_DOMEventObj_EventPhase_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
	return slim_true;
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
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix node_pix;
	TDOMBind *bind;
	jsbFThread *thread;
	jsbFScopeChain scope_chain;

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
	thread = sii_reint_cast(jsbFThread *, in_engine->fThread);
	SLIM_VERIFY(jsbFScopeChain_Initialize(&scope_chain, thread));
	if (!in_global_scope) {
		if (in_node_pix != TPageOutline_Root(outline)) {
			/* Element */
			obj = DOMBind_CreateNodeObj(self, in_engine, in_window_pix, in_node_pix,
					SLIM_DOM_READWRITE, -1, slim_nil);
			if (!obj) {
				jsbFScopeChain_Finalize(&scope_chain, thread);
				return slim_nil;
			}
			if (!jsbFScopeChain_PushObject(&scope_chain, thread, sii_reint_cast(jsbFObject *, obj))) {
				jsbFScopeChain_Finalize(&scope_chain, thread);
				return slim_nil;
			}
			/* Form related */
			node_pix = DOMBind_NextScopeNode(outline, in_node_pix);
			if (node_pix != slim_pix_nil) {
				obj = DOMBind_CreateNodeObj(self, in_engine, in_window_pix, node_pix,
						SLIM_DOM_READWRITE, -1, slim_nil);
				if (!obj) {
					jsbFScopeChain_Finalize(&scope_chain, thread);
					return slim_nil;
				}
				if (!jsbFScopeChain_PushObject(&scope_chain, thread, sii_reint_cast(jsbFObject *, obj))) {
					jsbFScopeChain_Finalize(&scope_chain, thread);
					return slim_nil;
				}
			}
		}
		/* Document */
		obj = DOMBind_CreateNodeObj(self, in_engine, in_window_pix, TPageOutline_Root(outline),
				SLIM_DOM_READONLY, -1, slim_nil);
		if (!obj) {
			jsbFScopeChain_Finalize(&scope_chain, thread);
			return slim_nil;
		}
		if (!jsbFScopeChain_PushObject(&scope_chain, thread, sii_reint_cast(jsbFObject *, obj))) {
			jsbFScopeChain_Finalize(&scope_chain, thread);
			return slim_nil;
		}
	}
	/* Window */
	if (!jsbFScopeChain_PushObject(&scope_chain, thread, sii_reint_cast(jsbFObject *, in_global_obj))) {
		jsbFScopeChain_Finalize(&scope_chain, thread);
		return slim_nil;
	}

	/* create function object */
	context_object = TDOMBind_ContextObject(bind);
	func_obj = JSFunctionObject_NewSS(in_engine, context_object, JS_OBJ_GCLOCK, sii_reint_cast(slim_opaque, &scope_chain), SLIM_T("event"), 5,
		in_str, in_len, in_line_number, JS_CODETYPE_FUNCTIONDECLARATION, SLIM_FLAG_NONE);
	jsbFScopeChain_Finalize(&scope_chain, thread);
	return func_obj;
}

/* init MessageEvent */
#ifdef SLIM_CONFIG_USE_XDM
static sii_bool
jsbFBindObject_DOMEventObj_PageEventMessageAttributes_Get(jsFState *in_js, jsFValue *in_this, TPageEvent_Message *out_event)
{
	TScriptEngine engine;
	TScriptEngineClass *classe;
	TDOMObj this_obj;
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;

    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	classe = TScriptEngine_Class(engine);
	this_obj = sii_down_cast(TDOMObj, jsFValue_GetObject(*in_this));
	if (!ScriptEngine_DOMEventObjPeekValue(classe, this_obj, &bind, &domevent)) {
		return sii_false;
	}

	idomevent = TDOMBind_LockDOMEvent(bind, domevent);
	slim_memcpy(out_event, &idomevent->fPageEvent.u.Message, sizeof(TPageEvent_Message));
	TDOMBind_UnlockDOMEvent(bind, domevent);

	return sii_true;
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEvent_Message_Data_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TPageEvent_Message event;

	if (!jsbFBindObject_DOMEventObj_PageEventMessageAttributes_Get(in_js, in_this, &event)) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return sii_false;
	}
	return jsFState_DoReturn(in_js, event.fMessageData);
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEvent_Message_Origin_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TPageEvent_Message event;

	if (!jsbFBindObject_DOMEventObj_PageEventMessageAttributes_Get(in_js, in_this, &event)) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return sii_false;
	}

	return jsFState_DoReturn(in_js, event.fOrigin);
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEvent_Message_LastEventId_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TPageEvent_Message event;

	if (!jsbFBindObject_DOMEventObj_PageEventMessageAttributes_Get(in_js, in_this, &event)) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return sii_false;
	}

	return jsFState_DoReturn(in_js, event.fLastEventId);
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEvent_Message_Source_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TPageEvent_Message event;

	if (!jsbFBindObject_DOMEventObj_PageEventMessageAttributes_Get(in_js, in_this, &event)) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return sii_false;
	}

	return jsFState_DoReturn(in_js, event.fSource);
}

static sii_bool
jsbFBindObject_DOMEventObj_PageEvent_Message_Ports_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TPageEvent_Message event;

	if (!jsbFBindObject_DOMEventObj_PageEventMessageAttributes_Get(in_js, in_this, &event)) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return sii_false;
	}

	return jsFState_DoReturn(in_js, event.fMessagePortArray);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_Message_Data_GetProc[] = {
	jsbFBindObject_DOMEventObj_PageEvent_Message_Data_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_Message_Origin_GetProc[] = {
	jsbFBindObject_DOMEventObj_PageEvent_Message_Origin_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_Message_LastIventId_GetProc[] = {
	jsbFBindObject_DOMEventObj_PageEvent_Message_LastEventId_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_Message_Source_GetProc[] = {
	jsbFBindObject_DOMEventObj_PageEvent_Message_Source_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_DOMEventObj_Message_Ports_GetProc[] = {
	jsbFBindObject_DOMEventObj_PageEvent_Message_Ports_Get
};

static void
TPageEvent_Message_Tidy(TBrowserPane *in_pane, TPageEvent *self)
{
	if (self->u.Object.fEventType == slim_nil ||
		self->u.Object.fEventType->fID != SLIM_PAGEEVENT_TYPEID_MESSAGE) {
		return;
	}
	TDOMValue_GCUnlock(&TBrowserPane_Browser(in_pane)->fJavaScriptCoreClass, &self->u.Message.fMessagePortArray);
	TDOMValue_SetNull(&self->u.Message.fMessagePortArray);

	TDOMValue_GCUnlock(&TBrowserPane_Browser(in_pane)->fJavaScriptCoreClass, &self->u.Message.fSource);
	TDOMValue_SetNull(&self->u.Message.fSource);

	TDOMValue_GCUnlock(&TBrowserPane_Browser(in_pane)->fJavaScriptCoreClass, &self->u.Message.fLastEventId);
	TDOMValue_SetNull(&self->u.Message.fLastEventId);

	TDOMValue_GCUnlock(&TBrowserPane_Browser(in_pane)->fJavaScriptCoreClass, &self->u.Message.fOrigin);
	TDOMValue_SetNull(&self->u.Message.fOrigin);

	TDOMValue_GCUnlock(&TBrowserPane_Browser(in_pane)->fJavaScriptCoreClass, &self->u.Message.fMessageData);
	TDOMValue_SetNull(&self->u.Message.fMessageData);

	self->u.Object.fTidyProc = slim_nil;
	return;
}

static slim_int
TPageEvent_Message_CloneX(TScriptEngineClass *in_class, TPageEvent *self)
{
	if (self->u.Object.fEventType == slim_nil ||
		self->u.Object.fEventType->fID != SLIM_PAGEEVENT_TYPEID_MESSAGE) {
		return SLIM_E_OK;
	}
	SLIM_ASSERT(self->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_MESSAGE);

	if (!TDOMValue_GCLock(in_class, &self->u.Message.fMessageData)) {
		goto err_gclock_data;
	}
	if (!TDOMValue_GCLock(in_class, &self->u.Message.fOrigin)) {
		goto err_gclock_origin;
	}
	if (!TDOMValue_GCLock(in_class, &self->u.Message.fLastEventId)) {
		goto err_gclock_id;
	}
	if (!TDOMValue_GCLock(in_class, &self->u.Message.fSource)) {
		goto err_gclock_source;
	}
	if (!TDOMValue_GCLock(in_class, &self->u.Message.fMessagePortArray)) {
		goto err_gclock_port;
	}
	return SLIM_E_OK;

err_gclock_port:
	TDOMValue_GCUnlock(in_class, &self->u.Message.fSource);
err_gclock_source:
	TDOMValue_GCUnlock(in_class, &self->u.Message.fLastEventId);
err_gclock_id:
	TDOMValue_GCUnlock(in_class, &self->u.Message.fOrigin);
err_gclock_origin:
	TDOMValue_GCUnlock(in_class, &self->u.Message.fMessageData);
err_gclock_data:
	TDOMValue_SetNull(&self->u.Message.fMessageData);
	TDOMValue_SetNull(&self->u.Message.fOrigin);
	TDOMValue_SetNull(&self->u.Message.fLastEventId);
	TDOMValue_SetNull(&self->u.Message.fSource);
	TDOMValue_SetNull(&self->u.Message.fMessagePortArray);

	return SLIM_E_NOMEM;
}

static slim_bool
TPageEvent_Message_Clone(TBrowserPane *in_pane, TPageEvent *self, TPageEvent *in_event)
{
	if (in_event->u.Object.fEventType == slim_nil ||
		in_event->u.Object.fEventType->fID != SLIM_PAGEEVENT_TYPEID_MESSAGE) {
		return slim_false;
	}
	SLIM_ASSERT(in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_MESSAGE);

	slim_memcpy(self, in_event, sizeof(TPageEvent));
	if (TPageEvent_Message_CloneX(&TBrowserPane_Browser(in_pane)->fJavaScriptCoreClass, self) != SLIM_E_OK)
		return slim_false;
	return slim_true;
}

static slim_bool
TScriptEngine_DOMEventObjInitMessageEventX(TScriptEngine self, TDOMObj in_event_obj, TPageEvent *in_event, TDOMObj in_target, slim_bool in_copy_event)
{
	TScriptEngineClass *classe;
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;
	TReadonlyPropertyAttributes prop_attr;
	TFixedString event_type_name;

	classe = TScriptEngine_Class(self);
	SLIM_VERIFY(ScriptEngine_DOMEventObjPeekValue(classe, in_event_obj, &bind, &domevent));

	if (!TScriptEngine_DOMEventObjInitEventX(self, in_event_obj, in_event, in_target, in_copy_event)) {
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}

	/* Copy TPageEvent args to object's TPageEvent. */
	if (in_copy_event) {
		if (in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_USER) {
			event_type_name = FixedString_NewFS(in_event->u.Object.fEventTypeName);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
			if (!event_type_name) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
#endif
		} else {
			event_type_name = slim_nil;
		}
		idomevent = TDOMBind_LockDOMEvent(bind, domevent);
		slim_memcpy(&idomevent->fPageEvent.u.Message, &in_event->u.Message, sizeof(TPageEvent_Message));
		TPageEvent_Message_CloneX(classe, &idomevent->fPageEvent);
		idomevent->fPageEvent.u.Object.fEventTypeName = event_type_name;
		TDOMBind_UnlockDOMEvent(bind, domevent);
	}

	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_data, LOOM_VCLEN_DOMGLUEID_data, TDOMObj_DOMEventObj_Message_Data_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_origin, LOOM_VCLEN_DOMGLUEID_origin, TDOMObj_DOMEventObj_Message_Origin_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_lastEventId, LOOM_VCLEN_DOMGLUEID_lastEventId, TDOMObj_DOMEventObj_Message_LastIventId_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_source, LOOM_VCLEN_DOMGLUEID_source, TDOMObj_DOMEventObj_Message_Source_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
	TReadonlyPropertyAttributes_Set(&prop_attr, LOOM_VCNAM_DOMGLUEID_ports, LOOM_VCLEN_DOMGLUEID_ports, TDOMObj_DOMEventObj_Message_Ports_GetProc);
	if (!TScriptEngine_DOMEventObjAddReadonlyProperty(self, in_event_obj, &prop_attr))
		return slim_false;
	
	return slim_true;
}

static void
TScriptEngine_InitMessageEvent(TScriptEngine self, TDOMObj in_event_obj, TDOMObj in_function, TDOMArgs *in_reg)
{
/*
 	Introcuded in WebMessaging:
	interface MessageEvent : Event {
	  readonly attribute any data;
	  readonly attribute DOMString origin;
	  readonly attribute DOMString lastEventId;
	  readonly attribute WindowProxy source;
	  readonly attribute MessagePortArray ports;
	  void initMessageEvent(
			in DOMString typeArg, 
			in boolean canBubbleArg, 
			in boolean cancelableArg, 
			in any dataArg, 
			in DOMString originArg, 
			in DOMString lastEventIdArg, 
			in WindowProxy sourceArg, 
			in MessagePortArray portsArg);
				};
*/
#if 0 /* thid method is not support by XDM */
	TScriptEngineClass *classe;
	TDOMBind *bind;
	TDOMEvent domevent;
	iTDOMEvent *idomevent;
	TDOMString type_arg;
	slim_bool can_bubble_arg, cancelable_arg;
	TDOMValue data_arg, origin_arg, id_arg, source_arg, ports_arg;
	slim_char *type_s;
	slim_int err, type_len, type;

	classe = TScriptEngine_Class(self);
	if (!ScriptEngine_DOMEventObjPeekValue(classe, in_event_obj, &bind, &domevent)) {
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetFatalError(self);
		return;
	}

	type_arg = TDOMArgs_ToString(self, in_reg, 0);
	if (!type_arg) {
		return;
	}
	can_bubble_arg = TDOMArgs_ToBoolean(self, in_reg, 1);
	cancelable_arg = TDOMArgs_ToBoolean(self, in_reg, 2);
	TDOMArgs_GetItem(in_reg, 3, &data_arg);
	TDOMArgs_GetItem(in_reg, 4, &origin_arg);
	TDOMArgs_GetItem(in_reg, 5, &id_arg);
	TDOMArgs_GetItem(in_reg, 6, &source_arg);
	TDOMArgs_GetItem(in_reg, 7, &ports_arg);

	type_s = TDOMString_Lock(type_arg);
	type_len = TDOMString_Length(type_arg);
	type = DOMUtil_FindEventType(&type_s, &type_len, slim_false);
	err = TDOMBind_DOMEventInitEvent(bind, domevent, type, type_s, type_len, can_bubble_arg, cancelable_arg);
	TDOMString_Unlock(type_arg);
	TDOMString_Delete(type_arg);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	idomevent = TDOMBind_LockDOMEvent(bind, domevent);
	if (!TScriptEngine_DOMEventObjInitEventX(self, in_event_obj, &idomevent->fPageEvent, slim_nil, slim_false)) {
		TDOMBind_UnlockDOMEvent(bind, domevent);
		TScriptEngine_SetMemoryError(self);
		return;
	}
	idomevent->fPageEvent.u.Object.fCloneProc = TPageEvent_Message_Clone;
	idomevent->fPageEvent.u.Object.fTidyProc = TPageEvent_Message_Tidy;
	idomevent->fPageEvent.u.Message.fMessageData = data_arg;

	idomevent->fPageEvent.u.Message.fOrigin = origin_arg;
	idomevent->fPageEvent.u.Message.fLastEventId = id_arg;
	idomevent->fPageEvent.u.Message.fSource = source_arg;
	idomevent->fPageEvent.u.Message.fMessagePortArray = ports_arg;
	TPageEvent_Message_CloneX(classe, &idomevent->fPageEvent);
	
	if (!TScriptEngine_DOMEventObjInitMessageEventX(self, in_event_obj, &idomevent->fPageEvent, slim_nil, slim_false)) {
		TPageEvent_Tidy(bind->fSelfPane, &idomevent->fPageEvent);
		TDOMBind_UnlockDOMEvent(bind, domevent);
		TScriptEngine_SetMemoryError(self);
		return;
	}
	TDOMBind_UnlockDOMEvent(bind, domevent);
#endif
	TScriptEngine_SetReturn_void(self);
}

SII_ROM jsbFNativeFunctionProc EventObj__method__initMessageEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToBooleanProgressive1,
	DOMUtil_ToBooleanProgressive2,
	DOMUtil_JustPushProgressive3,
	DOMUtil_ToStringProgressive4,
	DOMUtil_ToStringProgressive5,
	DOMUtil_JustPushProgressive6,
	DOMUtil_JustPushProgressive7,
	jsbFBindObject_CCodeProcCommon_Call,
};

void
DOMBind_MessageEventObjMethodList_Init(TJSDelayCCodeObject *in_list)
{
	DOMBind_EventObjMethodList_Init(in_list);

	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fDelayNewProc = JSDelayCCodeObject_New;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fAttr = JS_A_DONTENUM;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fName = LOOM_VCNAM_DOMGLUEID_initMessageEvent;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fLen = LOOM_VCLEN_DOMGLUEID_initMessageEvent;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fArgc = 8;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fFuncName = in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fName;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fCCodeProc = TScriptEngine_InitMessageEvent;
	in_list[SLIM_DOMBIND_EVENTOBJ_METHODS].fCCodeInfo.fCallProcArray = EventObj__method__initMessageEvent__ProcArray;
	
	slim_memset(in_list + (SLIM_DOMBIND_EVENTOBJ_METHODS + 1), 0, sizeof(TJSDelayCCodeObject));
}

slim_bool
TScriptEngine_DOMEventObjInitMessageEvent(TScriptEngine self, TDOMObj in_event_obj, TPageEvent *in_event, TDOMObj in_target)
{
	return TScriptEngine_DOMEventObjInitMessageEventX(self, in_event_obj, in_event, in_target, slim_true);
}

slim_bool
TScriptEngine_CreateMessageEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMArgs* in_argv, TPageEvent *out_event)
{
	TScriptEngineClass *engine_class;
	TDOMValue data, origin, id, source, ports;
	TDOMString target_origin, origin_str = slim_nil, id_str;
	TURLString target_url, target_origin_url, origin_url, resoluved_url;
	TBrowserPane *target_pane;
	TURLSchemeInfoClass *schemeinfo;
	slim_bool same = slim_false;
	slim_char *target_origin_s;
	slim_int len, scheme, err;
	TDOMBind *origin_bind;

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetPane(engine_class, in_obj, &target_pane)) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	target_url = TBrowserPane_URL(target_pane);
	if (target_url == slim_nil) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	if (TURLString_IsFILE(target_url)) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}

	TDOMArgs_GetItem(in_argv, 0, &data);
	target_origin = TDOMArgs_ToString(in_engine, in_argv, 1);
	if (!target_origin) {
		return slim_false;
	}

	target_origin_s = TDOMString_Lock(target_origin);
	len = TDOMString_Length(target_origin);
	if (len == 1 && *target_origin_s == SLIM_C('*')) {
		same = slim_true;
	} else if (len == 1 && *target_origin_s == SLIM_C('/')) {
		same = TScriptEngine_CheckSameOriginPolicyUS(in_engine, target_url, slim_false); /* don't allow mamual override */
		if (!same) {
			TScriptEngine_SetReturn_void(in_engine);
		}
	} else if (slim_url_is_absolute(target_origin_s, len)) {
		target_origin_url = URLString_NewSS(target_origin_s, len);
		if (target_origin_url != slim_nil) {
			schemeinfo = TBrowser_URLSchemeInfoClass(TBrowserPane_Browser(target_pane));
			err = URLString_MakeAbsoluteURL(target_origin_url, target_origin_s, len, schemeinfo, &resoluved_url, &scheme);
			if (err == SLIM_E_OK) {
				same = DOMUtil_CheckSameOriginPolicy(schemeinfo, resoluved_url, target_url, slim_false);
				TURLString_Delete(resoluved_url);
				if (!same) {
					TScriptEngine_SetReturn_void(in_engine);
				}
			} else if (err == SLIM_E_NOMEM) {
				TScriptEngine_SetMemoryError(in_engine);
			} else {
				TScriptEngine_SetSyntaxError(in_engine);
			}
			TURLString_Delete(target_origin_url);
		} else {
			TScriptEngine_SetMemoryError(in_engine);
		}
	} else {
		TScriptEngine_SetSyntaxError(in_engine);
	}
	TDOMString_Unlock(target_origin);
	TDOMString_Delete(target_origin);
	if (!same) {
		return slim_false;
	}

	/* event.data */
	if (!TDOMValue_GCLock(engine_class, &data)) {
		TScriptEngine_SetMemoryError(in_engine);
		goto err_data;
	}

	/* event.origin */
	origin_bind = TScriptEngine_GetBind(in_engine);
	origin_url = TBrowserPane_GetPaneDomainURL(origin_bind->fSelfPane);
	if (origin_url == slim_nil) {
		TScriptEngine_SetMemoryError(in_engine);
		goto err_origin;
	}
	if (TURLString_IsFILE(origin_url)) {
		TDOMValue_SetNull(&origin);
	} else {
		origin_str = DOMString_NewUS(origin_url);
		if (origin_str == slim_nil) {
			TURLString_Delete(origin_url);
			TScriptEngine_SetMemoryError(in_engine);
			goto err_origin;
		}
		TURLString_Delete(origin_url);
		if (!TDOMValue_SetDOMString(in_engine, &origin, origin_str)) {
			TDOMString_Delete(origin_str);
			goto err_origin;
		}
		TDOMString_Delete(origin_str);
	}
	if (!TDOMValue_GCLock(engine_class, &origin)) {
		TScriptEngine_SetMemoryError(in_engine);
		goto err_origin;
	}

	/* event.lastEventId */
	id_str = DOMString_NewCS(SLIM_T(""));
	if (id_str == slim_nil) {
		TScriptEngine_SetMemoryError(in_engine);
		goto err_id;
	}
	if (!TDOMValue_SetDOMString(in_engine, &id, id_str)) {
		TDOMString_Delete(id_str);
		goto err_id;
	}
	TDOMString_Delete(id_str);
	if (!TDOMValue_GCLock(engine_class, &id)) {
		TScriptEngine_SetMemoryError(in_engine);
		goto err_id;
	}

	/* event.source */
	if (!TDOMBind_CreateWindowObj(origin_bind, in_engine, TDOMObj_Nil, &source, origin_bind->fSelfPane, slim_false)) {
		goto err_source;
	}
	if (!TDOMValue_GCLock(engine_class, &source)) {
		TScriptEngine_SetMemoryError(in_engine);
		goto err_source;
	}

	/* event.ports */
	TDOMValue_SetUndefined(&ports);
	if (!TDOMValue_GCLock(engine_class, &ports)) {
		TScriptEngine_SetMemoryError(in_engine);
		goto err_port;
	}

	slim_memset(out_event, 0, sizeof(TPageEvent));
	out_event->u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_MESSAGE];
	out_event->u.Object.fCloneProc = TPageEvent_Message_Clone;
	out_event->u.Object.fTidyProc = TPageEvent_Message_Tidy;

	out_event->u.Message.fMessageData= data;
	out_event->u.Message.fOrigin = origin;
	out_event->u.Message.fLastEventId = id; 
	out_event->u.Message.fSource = source;
	out_event->u.Message.fMessagePortArray = ports;

	return slim_true;

err_port:
	TDOMValue_GCUnlock(engine_class, &source);
err_source:
	TDOMValue_GCUnlock(engine_class, &id);
err_id:
	TDOMValue_GCUnlock(engine_class, &origin);
err_origin:
	TDOMValue_GCUnlock(engine_class, &data);
err_data:
	return slim_false;
}
#endif /* SLIM_CONFIG_USE_XDM */

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */

