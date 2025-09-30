/*
	dom0bind.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_DOM0BIND_H_PRIVATE
#define SLIM_DOM0BIND_H_PRIVATE

#ifdef SLIM_CONFIG_LOOM	/* LOOM */
#include <slim/private/www/loom_dom0bind.h>
#else /* start !SLIM_CONFIG_LOOM */

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_DOM

#include <slim/private/www/dom0ifid.h>
#include <slim/private/token/dom0a.h>
#include <slim/private/token/dom0m.h>

void DOM0_MethodPreCheck(TScriptEngine self, TDOMObj in_obj, TDOMObj in_function, TDOMArgs *in_arg, slim_opaque in_opaque);
void TDOMModuleEntry_DOM0_Init(TDOMModuleEntry *self);

/*             */
/* DOM binding */
/*             */
slim_bool DOM0_MixAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_DOMString_cfg(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_DOMString_history(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_HTMLElement(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_Plugin(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_SimpleList(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_SimpleObj(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_boolean(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_boolean_cfg(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_long(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_long_cfg(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_unsignedlong(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_Crypto(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_DOMFunction_script(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_DOMString_url(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_External(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_SimpleList(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_SimpleObj(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_Window(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_Window(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_long(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
void DOM0_Method_setTimer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_captureEvents(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_setItem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_attachEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_clear(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_forward(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_javaEnabled(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_print(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_pushState(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_key(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_signText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_refresh(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_getItem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_setTimeout(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_prompt(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_taintEnabled(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_open(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_assign(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_getComputedStyle(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_openURL(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_scroll(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_AddFavorite(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_dispatchEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_find(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_preference(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_genEnrollReq(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_blur(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_moveBy(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_home(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_alert(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_resizeBy(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_version(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_requestFocus(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_keyGen(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_postMessage(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_clearTimer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_enableExternalCapture(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_addEventListener(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_debug(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_removeEventListener(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_handleEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_replace(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_savePreferences(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_clearTimeout(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_disableExternalCapture(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_focus(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_removeItem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_scrollTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_resizeTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_setInterval(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_toString(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_random(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_replaceState(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_reload(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_scrollBy(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_confirm(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_close(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_routeEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_moveTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_releaseEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_stop(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_back(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_detachEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_go(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_valueOf(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_clearInterval(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE
#endif /* !SLIM_CONFIG_LOOM */
#endif
