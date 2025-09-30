/*
	slim_dom_event.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/domevent.h>
#include <slim/private/www/domevent.h>
#include <slim/private/token/domev.h>
#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/private/token/dom822a.h>
#endif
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
		slim_ss_streq_ss(in_s, in_len, SLIM_T("KeyEvent"), 8)) {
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

#ifndef SLIM_CONFIG_LOOM /* [loom] be obsolete */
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
#endif /* end !SLIM_CONFIG_LOOM */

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
	TDOMString str;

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
		jsbFBindString *val_string;
		jsFValue dom_val;

		bind_context = sii_reint_cast(jsbFBindContext *, TJSThread_JSClass(self)->fBindContext);
		val_string = jsbFBindContext_NewBindStringSS(bind_context, event_type, len);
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

/* TDOMObj_DOMEventObj */

#define TDOMObj_DOMEventObj__ValueVTable JSObjectObject__ValueVTable

#define TDOMObj_DOMEventObj__Tidy JSObjectObject__Tidy

#define TDOMObj_DOMEventObj__Mark JSObjectObject__Mark

#define TDOMObj_DOMEventObj__GetOwnRef JSObjectObject__GetOwnRef

#define TDOMObj_DOMEventObj__GetOwnRefK JSObjectObject__GetOwnRefK

#define TDOMObj_DOMEventObj__DefaultValue JSObjectObject__DefaultValue

#define TDOMObj_DOMEventObj__Construct JSObjectObject__Construct

#define TDOMObj_DOMEventObj__Call JSObjectObject__Call

#define TDOMObj_DOMEventObj__ExecProgress JSObjectObject__ExecProgress

#define TDOMObj_DOMEventObj__InitialPrototype JSObjectObject__InitialPrototype

#define TDOMObj_DOMEventObj__EnumerateExtraPropertyName JSObjectObject__EnumerateExtraPropertyName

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
    { TDOMObj_DOMEventObj__ValueVTable, TDOMObj_DOMEventObj__Tidy, TDOMObj_DOMEventObj__Mark, TDOMObj_DOMEventObj__CountChildCells, TDOMObj_DOMEventObj__GetNthField, sii_nil, },
    TDOMObj_DOMEventObj__GetOwnRef,
    TDOMObj_DOMEventObj__GetOwnRefK,
    TDOMObj_DOMEventObj__DefaultValue,
    TDOMObj_DOMEventObj__Construct,
    TDOMObj_DOMEventObj__Call,
    TDOMObj_DOMEventObj__ExecProgress,
    TDOMObj_DOMEventObj__InitialPrototype,
    TDOMObj_DOMEventObj__EnumerateExtraPropertyName,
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
	if (in_module != SLIM_DOMEVENT_MODULE_MOUSEEVENTS) {
		method_list = in_bind->fClass->fDOMEventObj_MethodList;
	} else {
		method_list = in_bind->fClass->fDOMMouseEventObj_MethodList;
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

static sii_bool
jsbFBindObject_DOMEventObj_EventObjType_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TDOMEventObj this_obj;
	jsbFBindString *type;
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
	jsbFBindString *prop_string;
	jsFPropertyRef_EError referr;
	jsFPropertyRef propref;

	classe = TScriptEngine_Class(self);
	js_thrd = sii_reint_cast(jsbFThread *, self->fThread);
	bind_context = sii_reint_cast(jsbFBindContext *, classe->fBindContext);
	cell_object = iTDOMObj_CellObject(in_event_obj);
	prop_string = jsbFBindContext_NewBindStringSS(bind_context, in_attr->fName, in_attr->fNameLen);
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
		return (slim_bool) jsbFObject_AddNativeProgressiveProperty(cell_object, js_thrd, prop_string, in_attr->fProcArray, sii_nil, jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_READONLY);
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
	jsbFBindString *prop_string;
	jsFPropertyRef_EError referr;
	jsFPropertyRef propref;

	classe = TScriptEngine_Class(self);
	js_thrd = sii_reint_cast(jsbFThread *, self->fThread);
	bind_context = sii_reint_cast(jsbFBindContext *, classe->fBindContext);
	cell_object = iTDOMObj_CellObject(in_event_obj);
	prop_string = jsbFBindContext_NewBindStringSS(bind_context, in_attr->fName, in_attr->fNameLen);
	if (!prop_string)
		return slim_false;
	referr = jsFCellObject_GetRef(cell_object, js_thrd, jsFValue_ValueOfString(prop_string), &propref);
	switch (referr) {
		case jsFPropertyRef_E_FATAL:
			return slim_false;
		case jsFPropertyRef_E_FOUND:
			return slim_true;
		case jsFPropertyRef_E_NOTFOUND:
			return (slim_bool) jsbFObject_AddNativeProgressiveProperty(cell_object, js_thrd, prop_string, in_attr->fGetProcArray, in_attr->fSetProcArray, jsFProperty_FLAG_DONTDELETE);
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
           attribute boolean         returnValue;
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
	jsbFBindString *type_string;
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
	type_string = JSUtil_NewBindStringFromArchCharSetSS(self, event_type, len);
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
		slim_false;
	/* cancelBubble */
	TReadWritePropertyAttributes_Set(&prop_attr1, LOOM_VCNAM_DOMGLUEID_cancelBubble, LOOM_VCLEN_DOMGLUEID_cancelBubble, TDOMObj_DOMEventObj_cancelBubble_GetProc, TDOMObj_DOMEventObj_cancelBubble_SetProc);
	if (!TScriptEngine_DOMEventObjAddReadWriteProperty(self, in_event_obj, &prop_attr1))
		return slim_false;
	/* returnValue; initial value is undefined */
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
	jsbFBindString *eventphase_name;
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
		TScriptEngine_SetMemoryError(self);
		return;
	}
											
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

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */



