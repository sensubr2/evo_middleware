/*
	loom_dom0bind.h
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LOOM_DOM0BIND_H_PRIVATE
#define SLIM_LOOM_DOM0BIND_H_PRIVATE

#ifdef SLIM_CONFIG_LOOM

SLIM_BEGIN_C_LINKAGE

#include <slim/private/www/dom0ifid.h>
#include <slim/private/token/dom0a.h>
#include <slim/private/token/dom0m.h>
#include <slim/private/token/loom_dom0c.h>
#include <slim/private/token/dom0i.h>
#include <jsb/jsbinding.h>

#ifdef SLIM_CONFIG_DOM

void DOM0_MethodPreCheck(TScriptEngine self, TDOMObj in_obj, TDOMObj in_function, TDOMArgs *in_arg, slim_opaque in_opaque);
void TDOMModuleEntry_DOM0_Init(TDOMModuleEntry *self);

/*             */
/* DOM binding */
/*             */
slim_bool DOM0_MixAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_MixAttr_unsignedlong(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_DOMString_cfg(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_DOMString_history(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_HTMLElement(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_Plugin(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_SimpleList(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_SimpleObj(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_Window(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_boolean(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_boolean_cfg(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_long(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_long_cfg(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_Crypto(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_DOMClass(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_DOMConstructor(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_DOMFunction_script(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_DOMString_url(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_External(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_SimpleList(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_SimpleObj(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_Window(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_long(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
void DOM0_Method_AddFavorite(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_addEventListener(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_alert(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_assert(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_assign(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_attachEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_back(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_blur(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_captureEvents(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_clear(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_clearInterval(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_clearTimeout(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_clearTimer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_clearWatch(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_close(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_confirm(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_count(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_debug(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_detachEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_dir(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_dirxml(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_disableExternalCapture(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_dispatchEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_enableExternalCapture(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_error(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_exception(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_find(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_focus(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_forward(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_genEnrollReq(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_getComputedStyle(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_getCurrentPosition(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_getItem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_go(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_group(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_groupCollapsed(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_groupEnd(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_handleEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_home(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_info(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_javaEnabled(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_key(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_keyGen(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_log(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_moveBy(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_moveTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_open(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_openURL(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_parseFromString(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_postMessage(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_preference(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_print(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_profile(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_profileEnd(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_prompt(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_pushState(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_random(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_refresh(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_releaseEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_reload(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_removeEventListener(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_removeItem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_replace(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_replaceState(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_requestFocus(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_resizeBy(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_resizeTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_routeEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_savePreferences(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_scroll(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_scrollBy(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_scrollTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_serializeToString(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_setInterval(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_setItem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_setTimeout(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_setTimer(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_signText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_stop(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_table(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_taintEnabled(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_time(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_timeEnd(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_toString(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_trace(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_valueOf(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_version(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_warn(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_watchPosition(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);

extern SII_ROM jsbFNativeFunctionProc DOM0__method__AddFavorite__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__addEventListener__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__alert__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__assert__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__assign__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__attachEvent__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__back__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__blur__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__captureEvents__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__clear__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__clearInterval__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__clearTimeout__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__clearTimer__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__clearWatch__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__close__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__confirm__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__count__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__debug__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__detachEvent__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__dir__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__dirxml__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__disableExternalCapture__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__dispatchEvent__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__enableExternalCapture__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__error__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__exception__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__find__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__focus__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__forward__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__genEnrollReq__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__getComputedStyle__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__getCurrentPosition__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__getItem__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__go__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__group__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__groupCollapsed__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__groupEnd__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__handleEvent__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__home__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__info__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__javaEnabled__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__key__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__keyGen__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__log__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__moveBy__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__moveTo__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__open__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__openURL__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__parseFromString__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__postMessage__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__preference__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__print__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__profile__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__profileEnd__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__prompt__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__pushState__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__random__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__refresh__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__releaseEvent__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__reload__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__removeEventListener__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__removeItem__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__replace__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__replaceState__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__requestFocus__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__resizeBy__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__resizeTo__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__routeEvent__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__savePreferences__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__scroll__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__scrollBy__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__scrollTo__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__serializeToString__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__setInterval__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__setItem__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__setTimeout__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__setTimer__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__signText__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__stop__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__table__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__taintEnabled__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__time__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__timeEnd__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__toString__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__trace__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__valueOf__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__version__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__warn__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__watchPosition__ProcArray[];

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_LOOM */
#endif /* SLIM_LOOM_DOM0BIND_H_PRIVATE */
