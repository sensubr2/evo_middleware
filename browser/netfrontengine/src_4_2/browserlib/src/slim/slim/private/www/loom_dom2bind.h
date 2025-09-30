/*
	loom_dom2bind.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LOOM_DOM2BIND_H_PRIVATE
#define SLIM_LOOM_DOM2BIND_H_PRIVATE

#ifdef SLIM_CONFIG_LOOM

SLIM_BEGIN_C_LINKAGE

#include <slim/private/www/dom2ifid.h>
#include <slim/private/token/dom2a.h>
#include <slim/private/token/dom2m.h>
#include <slim/private/token/loom_dom2c.h>
#include <slim/private/token/dom2i.h>
#include <jsb/jsbinding.h>

#ifdef SLIM_CONFIG_DOM

void DOM2_MethodPreCheck(TScriptEngine self, TDOMObj in_obj, TDOMObj in_function, TDOMArgs *in_arg, slim_opaque in_opaque);
void TDOMModuleEntry_DOM2_Init(TDOMModuleEntry *self);

/*             */
/* DOM binding */
/*             */
slim_bool DOM2_ROAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM2AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM2_ROAttr_Node(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM2AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM2_ROAttr_SimpleObj(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM2AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM2_ROAttr_unsignedlong(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM2AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM2_RWAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM2AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM2_RWAttr_DOMString_style(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM2AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM2_RWAttr_boolean(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM2AttrInfo*, TDOMValue*, slim_bool);
void DOM2_Method_append(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM2_Method_delete(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM2_Method_getPropertyValue(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM2_Method_item(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM2_Method_setProperty(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM2_Method_toString(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM2_Method_valueOf(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);

extern SII_ROM jsbFNativeFunctionProc DOM2__method__append__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM2__method__delete__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM2__method__getPropertyValue__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM2__method__item__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM2__method__setProperty__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM2__method__toString__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM2__method__valueOf__ProcArray[];

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_LOOM */
#endif /* SLIM_LOOM_DOM2BIND_H_PRIVATE */
