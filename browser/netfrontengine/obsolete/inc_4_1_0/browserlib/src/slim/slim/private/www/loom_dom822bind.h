/*
	loom_dom822bind.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LOOM_DOM822BIND_H_PRIVATE
#define SLIM_LOOM_DOM822BIND_H_PRIVATE

#ifdef SLIM_CONFIG_LOOM	/* LOOM */

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_DOM

#include <slim/private/www/dom822ifid.h>
#include <slim/private/token/dom822a.h>
#include <slim/private/token/dom822m.h>
#include <slim/private/token/loom_dom822c.h>
#include <jsb/jsbinding.h>

void DOM822_MethodPreCheck(TScriptEngine self, TDOMObj in_obj, TDOMObj in_function, TDOMArgs *in_arg, slim_opaque in_opaque);
void TDOMModuleEntry_DOM822_Init(TDOMModuleEntry *self);

/*             */
/* DOM binding */
/*             */
slim_bool DOM822_ROAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_Date_long(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_SimpleObj(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_boolean(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_float(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_long(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_unsignedlong(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_unsignedshort(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_RWAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);

void DOM822_Method_createApplication(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createApplicationManagerObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createCapabilitiesObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createConfigurationObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createDownloadManagerObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createDownloadTriggerObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createDrmAgentObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createParentalControlManagerObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createVideoBroadcastObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createVideoMpegObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_destroyApplication(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getChannel(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getChannelByTriplet(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getFreeMem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getParentalRatingScheme(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_hide(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_iconUri(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_indexOf(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_isObjectSupported(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_item(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_setText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_setValue(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_show(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_toString(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_valueOf(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);

extern SII_ROM jsbFNativeFunctionProc DOM822__method__createApplication__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createApplicationManagerObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createCapabilitiesObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createConfigurationObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createDownloadManagerObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createDownloadTriggerObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createDrmAgentObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createParentalControlManagerObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createVideoBroadcastObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createVideoMpegObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__destroyApplication__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__getChannel__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__getChannelByTriplet__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__getFreeMem__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__getParentalRatingScheme__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__getText__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__hide__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__iconUri__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__indexOf__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__isObjectSupported__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__item__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__setText__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__setValue__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__show__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__toString__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__valueOf__ProcArray[];

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_LOOM */
#endif
