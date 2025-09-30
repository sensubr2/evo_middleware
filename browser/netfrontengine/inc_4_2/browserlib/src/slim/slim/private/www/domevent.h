/*
	domevent.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_DOMEVENT_H_PRIVATE
#define SLIM_WWW_DOMEVENT_H_PRIVATE

#include <slim/private/token/domea.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_DOM

#define TDOMBind_LockDOMEvent(self, event) ((iTDOMEvent*)slim_handle_lock((slim_handle)(event)))
#define TDOMBind_UnlockDOMEvent(self, event) (slim_handle_unlock((slim_handle)(event)))
#define TDOMBind_LocateDOMEvent(self, event) ((iTDOMEvent*)slim_handle_locate((slim_handle)(event)))
#define TDOMBind_UnlocateDOMEvent(self, event) (slim_handle_unlocate((slim_handle)(event)))
#define TDOMBind_DOMEventPane(self, event) ((TBrowserPane*)slim_handle_peek_ptr((slim_handle)(event), SLIM_OFFSETOF(iTDOMEvent, fPane)))

enum {
	SLIM_DOMEVENT_MODULE_NONE,
	SLIM_DOMEVENT_MODULE_MOUSEEVENTS,
	SLIM_DOMEVENT_MODULE_KEYEVENTS,
	SLIM_DOMEVENT_MODULE_UIEVENTS,
	SLIM_DOMEVENT_MODULE_MESSAGEEVENTS,
	SLIM_DOMEVENT_MODULE_HTMLEVENTS,
	SLIM_DOMEVENT_MODULE_STORAGEEVENTS,
	SLIM_DOMEVENT_MODULE_EVENTS,
	SLIM_DOMEVENT_MODULE_POPSTATEEVENTS,
	SLIM_DOMEVENT_MODULE_STREAMEVENTS,
	SLIM_DOMEVENT_MODULES
};
slim_int PageEventTypeID_Module(slim_int in_typeid);

slim_int DOMEvent_FindModule(slim_char *in_s, slim_int in_len);
#ifdef SLIM_CONFIG_LOOM
void DOMBind_EventObjClass_Init(TDOMObjClass *in_class, TScriptEngineClass *in_engine_class);
#else /* ! SLIM_CONFIG_LOOM */
void DOMBind_EventObjClass_Init(TDOMObjClass *in_class);
#endif /* end !SLIM_CONFIG_LOOM */
void DOMBind_EventObjMethodList_Init(TJSDelayCCodeObject *in_list);
TDOMObj TScriptEngine_NewDOMEventObj(TScriptEngine self, slim_int in_module, TDOMBind *in_bind);
slim_bool ScriptEngine_DOMEventObjPeekValue(TScriptEngineClass *self, TDOMObj in_obj, TDOMBind **out_bind, TDOMEvent *out_event);
void DOMBind_MouseEventObjMethodList_Init(TJSDelayCCodeObject *in_list);
void DOMBind_KeyEventObjMethodList_Init(TJSDelayCCodeObject *in_list);
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
void DOMBind_PopStateEventObjMethodList_Init(TJSDelayCCodeObject *in_list);
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
void DOMBind_StorageEventObjMethodList_Init(TJSDelayCCodeObject *in_list);
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
#ifdef SLIM_CONFIG_USE_XDM
void DOMBind_MessageEventObjMethodList_Init(TJSDelayCCodeObject *in_list);
#endif /* SLIM_CONFIG_USE_XDM */

#define SLIM_DOMEVENT_FLAG_TARGET_WINDOW 0x00000001

void ScriptEngine_DOMEventObjSetFlag(TScriptEngineClass *classe, TDOMObj in_event_obj, slim_int in_flag);
slim_int ScriptEngine_DOMEventObjFlag(TScriptEngineClass *classe, TDOMObj in_event_obj);

slim_bool TScriptEngine_DOMEventObjInitEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target);
void TScriptEngine_DOMEventObjInitUIEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target, TDOMObj in_view);
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
void TScriptEngine_DOMEventObjInitPopStateEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target, TDOMObj in_view);
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
slim_bool TScriptEngine_DOMEventObjInitMouseEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target, TDOMObj in_view,
	TDOMObj in_related_target, TDOMObj in_from_target, TDOMObj in_to_target);
void TScriptEngine_DOMEventObjInitKeyEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target, TDOMObj in_view);
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
void TScriptEngine_DOMEventObjInitStorageEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target);
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
#ifdef SLIM_CONFIG_USE_XDM
slim_bool TScriptEngine_DOMEventObjInitMessageEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target);
slim_bool TScriptEngine_CreateMessageEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMArgs* in_argv, TPageEvent *out_event);
#endif /* SLIM_CONFIG_USE_XDM */
void TScriptEngine_DOMEventObjInitStreamEvent(TScriptEngine self, TDOMObj in_event_obj,
	TPageEvent *in_event, TDOMObj in_target);
#ifdef SLIM_CONFIG_LOOM
slim_bool TScriptEngine_DOMEventObjPrepareDispatch(TScriptEngine self, TDOMObj in_event_obj,
	TDOMObj in_current_target, slim_int in_event_phase);
#else /* ! SLIM_CONFIG_LOOM */
void TScriptEngine_DOMEventObjPrepareDispatch(TScriptEngine self, TDOMObj in_event_obj,
	TDOMObj in_current_target, slim_int in_event_phase);
#endif /* end !SLIM_CONFIG_LOOM */
TDOMObj DOMBind_CreateEventListenerObj(TDOMBindClass *self, TScriptEngine in_engine, slim_bool in_global_scope, TJSObject in_global_obj,
	slim_pix in_window_pix, slim_pix in_node_pix, slim_char *in_str, slim_int in_len, slim_int in_line_number);

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE

#endif
