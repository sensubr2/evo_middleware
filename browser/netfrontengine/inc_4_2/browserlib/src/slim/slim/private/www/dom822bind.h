/*
	dom822bind.h
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_DOM822BIND_H_PRIVATE
#define SLIM_DOM822BIND_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#include <slim/private/www/dom822ifid.h>
#include <slim/private/token/dom822a.h>
#include <slim/private/token/dom822m.h>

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
void DOM822_Method_createDownloadTriggerObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createQuery(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_item(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createApplicationManagerObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getFreeMem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_not(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_activate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createDrmAgentObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_iconUri(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createSearch(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_or(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createApplication(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createConfigurationObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_show(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_addRatingConstraint(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_abort(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getResults(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getChannelByTriplet(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getChannelConfig(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_hide(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_and(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_isObjectSupported(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_findProgrammesFromStream(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createVideoBroadcastObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_setValue(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_deactivate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_toString(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_addChannelConstraint(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_setText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_addCurrentRatingConstraint(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_destroyApplication(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createDownloadManagerObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createVideoMpegObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createParentalControlManagerObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createCapabilitiesObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_valueOf(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getParentalRatingScheme(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_orderBy(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_createSearchManagerObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_getChannel(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_update(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM822_Method_indexOf(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);

SLIM_END_C_LINKAGE
#endif
