/*
	loom_dom0bind.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LOOM_DOM0BIND_H_PRIVATE
#define SLIM_LOOM_DOM0BIND_H_PRIVATE

#ifdef SLIM_CONFIG_LOOM	/* LOOM */

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_DOM

#include <slim/private/www/dom0ifid.h>
#include <slim/private/token/dom0a.h>
#include <slim/private/token/dom0m.h>
#include <slim/private/token/loom_dom0c.h>
#include <jsb/jsbinding.h>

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
slim_bool DOM0_ROAttr_Window(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_boolean(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_boolean_cfg(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_long(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_long_cfg(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_ROAttr_unsignedlong(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_Crypto(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_DOMClass(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_DOMConstructor(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_DOMFunction_script(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_DOMString_url(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_External(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_SimpleObj(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_Window(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM0_RWAttr_long(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM0AttrInfo*, TDOMValue*, slim_bool);

void DOM0_Method_AddFavorite(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_addEventListener(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_alert(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_assign(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_attachEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_back(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_blur(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_captureEvents(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_clearInterval(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_clearTimeout(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_close(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_confirm(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_detachEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_disableExternalCapture(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_enableExternalCapture(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_find(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_focus(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_forward(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_genEnrollReq(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_go(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_handleEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_home(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_javaEnabled(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_keyGen(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_moveBy(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_moveTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_open(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_parseFromString(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_preference(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_print(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_prompt(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_random(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_refresh(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_releaseEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_reload(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_removeEventListener(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_replace(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_resizeBy(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_resizeTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_routeEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_savePreferences(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_scroll(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_scrollBy(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_scrollTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_serializeToString(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_setInterval(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_setTimeout(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_signText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_stop(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_taintEnabled(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_toString(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_valueOf(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM0_Method_version(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);

extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__AddFavorite__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__addEventListener__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__alert__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__assign__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__attachEvent__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__back__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__blur__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__captureEvents__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__clearInterval__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__clearTimeout__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__close__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__confirm__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__detachEvent__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__disableExternalCapture__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__enableExternalCapture__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__find__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__focus__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__forward__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__genEnrollReq__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__go__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__handleEvent__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__home__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__javaEnabled__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__keyGen__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__moveBy__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__moveTo__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__open__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__parseFromString__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__preference__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__print__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__prompt__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__random__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__refresh__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__releaseEvent__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__reload__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM0__method__removeEventListener__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__replace__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__resizeBy__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__resizeTo__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__routeEvent__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__savePreferences__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__scroll__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__scrollBy__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__scrollTo__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__serializeToString__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__setInterval__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__setTimeout__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__signText__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__stop__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__taintEnabled__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__toString__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__valueOf__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__version__ProcArray[];

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_LOOM */
#endif
