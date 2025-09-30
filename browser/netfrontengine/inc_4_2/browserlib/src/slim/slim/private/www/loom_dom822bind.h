/*
	loom_dom822bind.h
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LOOM_DOM822BIND_H_PRIVATE
#define SLIM_LOOM_DOM822BIND_H_PRIVATE

#ifdef SLIM_CONFIG_LOOM

SLIM_BEGIN_C_LINKAGE

#include <slim/private/www/dom822ifid.h>
#include <slim/private/token/dom822a.h>
#include <slim/private/token/dom822m.h>
#include <slim/private/token/loom_dom822c.h>
#include <slim/private/token/dom822i.h>
#include <jsb/jsbinding.h>

#ifdef SLIM_CONFIG_DOM

void DOM822_MethodPreCheck(TScriptEngine self, TDOMObj in_obj, TDOMObj in_function, TDOMArgs *in_arg, slim_opaque in_opaque);
void TDOMModuleEntry_DOM822_Init(TDOMModuleEntry *self);

/*             */
/* DOM binding */
/*             */
slim_bool DOM822_ROAttr_DOMObject(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_DOMString_long(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_Date_long(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_SimpleObj(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_boolean(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_float(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_long(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_long_unsignedlong(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_unsignedlong(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_ROAttr_unsignedshort(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_RWAttr_DOMFunction_script(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_RWAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM822_RWAttr_SimpleObj(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM822AttrInfo*, TDOMValue*, slim_bool);
void DOM822_Method_abort(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_activate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_addChannelConstraint(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_addCurrentRatingConstraint(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_addRatingConstraint(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_and(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createApplication(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createApplicationManagerObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createCapabilitiesObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createConfigurationObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createDownloadManagerObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createDownloadTriggerObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createDrmAgentObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createParentalControlManagerObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createQuery(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createSearch(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createSearchManagerObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createVideoBroadcastObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createVideoMpegObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_deactivate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_destroyApplication(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_findProgrammesFromStream(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getChannel(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getChannelByTriplet(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getChannelConfig(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getFreeMem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getParentalRatingScheme(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getResults(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_hide(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_iconUri(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_indexOf(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_isObjectSupported(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_item(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_not(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_or(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_orderBy(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_setText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_setValue(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_show(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_toString(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_update(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_valueOf(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);

extern SII_ROM jsbFNativeFunctionProc DOM822__method__abort__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__activate__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__addChannelConstraint__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__addCurrentRatingConstraint__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__addRatingConstraint__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__and__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createApplication__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createApplicationManagerObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createCapabilitiesObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createConfigurationObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createDownloadManagerObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createDownloadTriggerObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createDrmAgentObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createParentalControlManagerObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createQuery__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createSearch__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createSearchManagerObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createVideoBroadcastObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__createVideoMpegObject__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__deactivate__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__destroyApplication__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__findProgrammesFromStream__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__getChannel__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__getChannelByTriplet__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__getChannelConfig__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__getFreeMem__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__getParentalRatingScheme__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__getResults__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__getText__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__hide__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__iconUri__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__indexOf__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__isObjectSupported__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__item__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__not__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__or__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__orderBy__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__setText__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__setValue__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__show__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__toString__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__update__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM822__method__valueOf__ProcArray[];

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_LOOM */
#endif /* SLIM_LOOM_DOM822BIND_H_PRIVATE */
