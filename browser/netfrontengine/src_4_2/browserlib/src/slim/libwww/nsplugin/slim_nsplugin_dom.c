/*
	slim_nsplugin_dom.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#include <slim/www/npglue.h>
#ifdef SLIM_CONFIG_LOOM
#include <slim/private/www/loom_vocab_domglueid.h>
#include <slim/private/www/dom1ifid.h>
#include <slim/www/loom_dom.h>
#else /* start !SLIM_CONFIG_LOOM */
#include <slim/www/dom.h>
#endif /* end !SLIM_CONFIG_LOOM */

/* */

#ifdef SLIM_CONFIG_DOM

static slim_bool
TJSNDCObject_UserData(TScriptEngineClass *in_class, TDOMObj in_obj, TNSPlugin **out_plugin,
						 slim_pix *out_object_pix);
#define TJSValue_NDCFlag(value) ((value)->uUserData.fType)
#define TJSValue_NDCNSPlugin(value) ((TNSPlugin*)((value)->uUserData.fUserData))
#define TJSValue_NDCObjectPix(value) ((slim_pix)((value)->uUserData.fUserData2))
#define SLIM_JSNDCOBJECT_DISABLE	0x00000001

#ifdef SLIM_CONFIG_LOOM
extern SII_ROM jsFObjectClass TDOMObj_ScriptObj_gClass;
#define jsFCellObject_MatchesScriptObjClass_(self) jsFCellObject_MatchesClass(self, &TDOMObj_ScriptObj_gClass)
#define jsFCellObject_MatchesScriptObjClass(self) jsFCellObject_MatchesScriptObjClass_(self)

static sii_bool jsbFBindObject_NDCMethod_EvalReturn(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);

SII_PRIVATE SII_ROM jsbFNativeFunctionProc NDCObject__method__generic__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressiveX,
	DOMUtil_Common_DOMMethodRetry,
	jsbFBindObject_DOMMethodCommon_Call,
	jsbFBindObject_NDCMethod_EvalReturn,
};

#endif

/* pseudo Live Connect (NF3 ext.) */

#define TNSPlugin_ScriptEngineClass(self) (&(self)->fBrowser->fJavaScriptCoreClass)

slim_pix
TNSPlugin_NewNDCMethod(TNSPlugin *self, TNDCMethodInfo *in_info)
{
	TNSPlugin_NDCMethod *item;
	TFixedString method_name;
	slim_pix pix;

	method_name = FixedString_NewCS(in_info->fMethodName);
	if (!method_name)
		return slim_pix_nil;
	pix = TNSPlugin_NewItem(self, sizeof(TNSPlugin_NDCMethod));
	if (!pix) {
		TFixedString_Delete(method_name);
		return slim_pix_nil;
	}
	item = TNSPlugin_LocateItem(self, pix);
	item->fMemberType = SLIM_NSPLUGIN_NDC_MEMBER_METHOD;
	item->fUserData = in_info->fUserData;
	item->fMethodName = method_name;
	item->fMethodProc = in_info->fMethodProc;
	TNSPlugin_UnlocateItem(self, pix);
	return pix;
}

slim_pix
TNSPlugin_NewNDCProp(TNSPlugin *self, TNDCPropInfo *in_info)
{
	TNSPlugin_NDCProp *item;
	TFixedString prop_name;
	slim_pix pix;

	prop_name = FixedString_NewCS(in_info->fPropName);
	if (!prop_name)
		return slim_pix_nil;
	pix = TNSPlugin_NewItem(self, sizeof(TNSPlugin_NDCProp));
	if (!pix) {
		TFixedString_Delete(prop_name);
		return slim_pix_nil;
	}
	item = TNSPlugin_LocateItem(self, pix);
	item->fMemberType = SLIM_NSPLUGIN_NDC_MEMBER_PROP;
	item->fPropName = prop_name;
	item->fUserData = in_info->fUserData;
	item->fGetterProc = in_info->fGetterProc;
	item->fSetterProc = in_info->fSetterProc;
	TNSPlugin_UnlocateItem(self, pix);
	return pix;
}

static void
TNSPlugin_DeleteNDCObjectX(TNSPlugin *self, slim_pix in_object_pix)
{
	slim_pix pix, next;
	TNSPlugin_NDCMember *item;
	TScriptEngineClass *engine_class;
	TNSPlugin_NDCObject *object;
	TJSValue value;

	engine_class = TNSPlugin_ScriptEngineClass(self);

	pix = TNSPlugin_FirstChild(self, in_object_pix);
	while(pix) {
		item = TNSPlugin_LocateItem(self, pix);
		switch(item->uCommon.fMemberType){
		case SLIM_NSPLUGIN_NDC_MEMBER_METHOD:
			TFixedString_Delete(item->uMethod.fMethodName);
			if (item->uMethod.fMethodObject) {
				TDOMObj_GCUnlock(engine_class, (TDOMObj)item->uMethod.fMethodObject);
				TJSCCodeObject_SetPreCheckData(engine_class, (TDOMObj)item->uMethod.fMethodObject, slim_nil);
			}
			break;
		case SLIM_NSPLUGIN_NDC_MEMBER_PROP:
			TFixedString_Delete(item->uProp.fPropName);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		TNSPlugin_UnlocateItem(self, pix);
		next = TNSPlugin_NextItem(self, pix);
		TNSPlugin_RemoveItem(self, pix);
		pix = next;
	}
	object = TNSPlugin_LocateItem(self, in_object_pix);
	if (object->fScriptObject && !(object->fFlag & SLIM_NSPLUGIN_NDCOBJ_DISABLE)) {
		TJSObject_Value(engine_class, (TJSObject)object->fScriptObject, &value);
		SLIM_ASSERT(!(TJSValue_NDCFlag(&value) & SLIM_JSNDCOBJECT_DISABLE));
		value.uUserData.fType |= SLIM_JSNDCOBJECT_DISABLE;
		TJSObject_SetValue(engine_class, (TJSObject)object->fScriptObject, &value);
	}
	TNSPlugin_UnlocateItem(self, in_object_pix);
	TNSPlugin_RemoveItem(self, in_object_pix);
}

static slim_pix
#ifdef STB_PATCHES_216a
TNSPlugin_NewNDCObject(TNSPlugin *self, TNDCObjectInfo *in_info, slim_pix in_instance_pix,slim_nsplugin_delete_ndc_object_notify_proc in_fun)
#else /* STB_PATCHES_216a */
TNSPlugin_NewNDCObject(TNSPlugin *self, TNDCObjectInfo *in_info, slim_pix in_instance_pix)
#endif /* STB_PATCHES_216a */
{
	slim_pix object_pix, pix;
	TNSPlugin_NDCObject *object;
	slim_int i;

	object_pix = TNSPlugin_NewItem(self, sizeof(TNSPlugin_NDCObject));
	if (!object_pix)
		return slim_pix_nil;
	object = TNSPlugin_LocateItem(self, object_pix);
	object->fFlag = SLIM_FLAG_NONE;
#ifdef STB_PATCHES_216a
	object->fNotifyDeleteProc= in_fun;
#endif /* STB_PATCHES_216a*/
	object->fDeleteObjectProc = TNSPlugin_DeleteNDCObjectX;
	object->fNPInstancePix = in_instance_pix;
	object->fUserData = in_info->fUserData;
	TNSPlugin_UnlocateItem(self, object_pix);
	for(i = 0; i < in_info->fMethods; i++) {
		pix = TNSPlugin_NewNDCMethod(self, &in_info->fMethodList[i]);
		if (!pix)
			goto memory_error;
		TNSPlugin_ChainChildLast(self, object_pix, pix);
	}
	for(i = 0; i < in_info->fProps; i++) {
		pix = TNSPlugin_NewNDCProp(self, &in_info->fPropList[i]);
		if (!pix)
			goto memory_error;
		TNSPlugin_ChainChildLast(self, object_pix, pix);
	}
	return object_pix;

memory_error:
	TNSPlugin_DeleteNDCObjectX(self, object_pix);
	return slim_pix_nil;
}

static slim_int
TNSPlugin_GetNDCObject(TNSPlugin *self, slim_pix in_pix, slim_pix *out_pix)
{
	TNSPluginInfo info;
	NPError nperr;
	TNSPlugin_Instance *plugin_instance;

	plugin_instance = TNSPlugin_LocateItem(self, in_pix);
	if ((plugin_instance->fFlag & (SLIM_NSPLUGIN_FLAG_POST_START|SLIM_NSPLUGIN_FLAG_PERMIT_START|SLIM_NSPLUGIN_FLAG_INHIBIT_START))
		== SLIM_NSPLUGIN_FLAG_POST_START) {
		TNSPlugin_UnlocateItem(self, in_pix);
		return SLIM_E_WOULDBLOCK;
	}
	TNSPlugin_UnlocateItem(self, in_pix);

	if (TNSPlugin_IsUncertainClass(self, in_pix))
		return SLIM_E_NOTFOUND;

	TNSPlugin_LockInfo(self, in_pix, slim_nil, &info);
	if (!info.fInstance->fNDCObject) {
		/* call getvalue to create interface */
		if (!info.fClass->fNPPFuncs.getvalue) {
			TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
			return SLIM_E_NOTFOUND;
		}
		nperr = (*info.fClass->fNPPFuncs.getvalue)(info.fNPP, NPPVpluginNF3DirectConnect, slim_nil);
		if (nperr != NPERR_NO_ERROR) {
			TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
			return SLIM_E_NOMEM;
		} else if (!info.fInstance->fNDCObject) {
			TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
			return SLIM_E_NOTFOUND;
		}
	}
	*out_pix = info.fInstance->fNDCObject;
	TNSPlugin_UnlockInfo(self, in_pix, slim_nil, &info);
	return SLIM_E_OK;
}

NPError
#ifdef STB_PATCHES_216a
NPN_RegisterNDCObject(NPP instance, TNDCObjectInfo *in_info,slim_pix *out_object_pix, slim_nsplugin_delete_ndc_object_notify_proc in_proc)
#else /* STB_PATCHES_216a */
NPN_RegisterNDCObject(NPP instance, TNDCObjectInfo *in_info)
#endif /* STB_PATCHES_216a */
{
	TNSPlugin_Instance *plugin_instance;
	TNSPlugin *plugin;
	slim_pix object_pix;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	plugin = plugin_instance->fNSPlugin;

#ifdef STB_PATCHES_216a
	object_pix = TNSPlugin_NewNDCObject(plugin, in_info, plugin_instance->fNPInstancePix,in_proc);
	if (out_object_pix)
		*out_object_pix = object_pix;
#else /* STB_PATCHES_216a */
	object_pix = TNSPlugin_NewNDCObject(plugin, in_info, plugin_instance->fNPInstancePix);
#endif /* STB_PATCHES_216a */
	if (!object_pix)
		return NPERR_OUT_OF_MEMORY_ERROR;
	SLIM_ASSERT(!plugin_instance->fNDCObject);
	plugin_instance->fNDCObject = object_pix;
	return NPERR_NO_ERROR;
}

slim_int
TDOMObj_GetPluginInstance(TScriptEngine in_engine, TDOMObj self, TNSPlugin **out_plugin, slim_pix *out_pix)
{
	TNetDoc *netdoc;
	TPageOutline *outline;
	TPageDepot *depot;
	THTMLBox *box;
	THTMLElementInfo *element_info;
	TPageEmbed *page_embed;
	slim_pix tree_pix, depot_pix, plugin_pix;
	slim_bool is_plugin;
	TScriptEngineClass *engine_class;

	*out_plugin = slim_nil;
	*out_pix = slim_pix_nil;

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNetDocPix(engine_class, self, &netdoc, &tree_pix)) {
		return SLIM_E_OK;
	}
	outline = TNetDoc_PageOutline(netdoc);
	box = TPageOutline_LocateItem(outline, tree_pix);
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
	TPageOutline_UnlocateItem(outline, tree_pix);
	is_plugin = (
			((void *)element_info == (void *)SLIM_TOKEN_HTEL_object)
			|| ((void *)element_info == (void *)SLIM_TOKEN_HTEL_embed)
#ifdef SLIM_CONFIG_USE_MEDIA
			|| ((void *)element_info == (void *)SLIM_TKOFF_HTEL_video)
			|| ((void *)element_info == (void *)SLIM_TKOFF_HTEL_audio)

#endif
			);
	if (0/*!is_plugin*/)
		return SLIM_E_OK;
	if (DOMUtil_IsWaitForEditor(netdoc, tree_pix)) {
		/* outline tree is ready, but editor tree is not ready yet */
		TScriptEngine_WouldBlock(in_engine);
		return SLIM_E_WOULDBLOCK;
	}
	box = TPageOutline_LocateItem(outline, tree_pix);
	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
	depot_pix = slim_pix_nil;
	switch (element_info->fBase.fID) {
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_TKID_HTEL_video:
	case SLIM_TKID_HTEL_audio:

#endif
	case SLIM_TKID_HTEL_embed:
		depot_pix = box->uEmbedElement.fPageEmbed;
		break;
	case SLIM_TKID_HTEL_object:
		switch (box->uObjectElement.fObjectType) {
		case SLIM_TKID_HTEL_embed:
			depot_pix = box->uObjectElement.u.fPageEmbed;
			break;
		}
		break;
	}
	TPageOutline_UnlocateItem(outline, tree_pix);
	if (depot_pix == slim_pix_nil)
		return SLIM_E_OK;
	depot = TNetDoc_PageDepot(netdoc);
	page_embed = TPageDepot_LocateItem(depot, depot_pix);
	plugin_pix = page_embed->fPluginPix;
	TPageDepot_UnlocateItem(depot, depot_pix);
	if (plugin_pix == slim_pix_nil)
		return SLIM_E_OK;
	*out_plugin = &netdoc->fClass->fBrowser->fNSPlugin;
	*out_pix = plugin_pix;
	return SLIM_E_OK;
}

/* call */

static void
NSPlugin_NDCObjectCall(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TNSPlugin *plugin;
	slim_pix ndc_method_pix, ndc_object_pix, plugin_instance_pix;
	TNSPluginInfo info;
	TNSPlugin_Instance *instance;
	TNSPlugin_NDCMethod *ndc_method;
	TNSPlugin_NDCObject *ndc_object;
	slim_int i, argc, err;
	slim_char **argv, *str;	
	
#ifdef CR_NDS_PLUGIN_VAR_INIT
	TNDCValue result={0};
#else
	TNDCValue result;
#endif /* CR_NDS_PLUGIN_VAR_INIT*/

	TDOMString dom_str;
	TNDCMethodInfo method_info;
	TNDCObjectInfo object_info;
#ifdef SLIM_CONFIG_LOOM
	jsFState *js_state;
	jsbFString *js_string;
	jsFValue js_val;
	TDOMString *loom_str;
#else
	slim_int index;
#endif

	SLIM_PIX_UNINITIALIZE(plugin_instance_pix);

#ifndef SLIM_CONFIG_LOOM
	for(i = 0; i < TDOMArgs_Length(in_argv); i++) {
		if (!TDOMArgs_ToString(in_engine, in_argv, i))
			return;
	}
#else
	for(i = 0; i < TDOMArgs_Length(in_argv); i++) {
		TDOMArgs_GetItem(in_argv, i, &js_val);
		/* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!jsFValue_IsString(js_val)) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
	}
#endif

	engine_class = TScriptEngine_Class(in_engine);
	if (TDOMObj_IsDOMObj(engine_class, in_obj)) {
		err = TDOMObj_GetPluginInstance(in_engine, in_obj, &plugin, &plugin_instance_pix);
		if (err != SLIM_E_OK) {
#ifdef SLIM_CONFIG_LOOM
			TScriptEngine_SetMemoryError(in_engine);
#endif
			return;
		}
		ndc_object_pix = slim_pix_nil;
		if (plugin_instance_pix) {
			instance = TNSPlugin_LocateItem(plugin, plugin_instance_pix);
			ndc_object_pix = instance->fNDCObject;
			TNSPlugin_UnlocateItem(plugin, plugin_instance_pix);
		}
	} else if (TJSNDCObject_UserData(engine_class, in_obj, &plugin, &ndc_object_pix)) {
		ndc_object = TNSPlugin_LocateItem(plugin, ndc_object_pix);
		plugin_instance_pix = ndc_object->fNPInstancePix;
		TNSPlugin_UnlocateItem(plugin, ndc_object_pix);
	} else {
		ndc_object_pix = slim_pix_nil;
	}
	ndc_method_pix = (slim_pix)TJSCCodeObject_PreCheckData(engine_class, in_function);
	if (!ndc_object_pix || !ndc_method_pix || TNSPlugin_ParentItem(plugin, ndc_method_pix) != ndc_object_pix) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	argc = TDOMArgs_Length(in_argv);
	argv = slim_memory_alloc(argc * sizeof(slim_char*));
	if (!argv) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
#ifndef SLIM_CONFIG_LOOM
	for(i = 0; i < argc; i++) {
		dom_str = TDOMArgs_ToString(in_engine, in_argv, i); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		SLIM_ASSERT(dom_str);
		argv[i] = TDOMString_Lock(dom_str);
	}
#else
	loom_str = slim_memory_alloc(argc * sizeof(TDOMString));
	if (!loom_str) {
		slim_memory_free(argv);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	for(i = 0; i < argc; i++) {
		loom_str[i] = TDOMArgs_ToString(in_engine, in_argv, i); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!loom_str[i]) {
			for (--i; i >= 0; i--) {
				TDOMString_Unlock(loom_str[i]);
				TDOMString_Delete(loom_str[i]);
			}
			slim_memory_free(loom_str);
			slim_memory_free(argv);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		argv[i] = TDOMString_Lock(loom_str[i]);
	}
#endif

	TNSPlugin_LockInfo(plugin, plugin_instance_pix, slim_nil, &info);
	ndc_method = TNSPlugin_LockItem(plugin, ndc_method_pix);
	ndc_object = TNSPlugin_LockItem(plugin, ndc_object_pix);
	/* call pseudo live connect method */
	method_info.fMethodName = TFixedString_Lock(ndc_method->fMethodName);
	method_info.fUserData = ndc_method->fUserData;
	method_info.fMethodProc = ndc_method->fMethodProc;
	slim_memset(&object_info, 0, sizeof(TNDCObjectInfo));
	object_info.fUserData = ndc_object->fUserData;
	err = (*ndc_method->fMethodProc)(info.fNPP, &object_info, &method_info, argc, argv, &result);
	TFixedString_Unlock(ndc_method->fMethodName);
	TNSPlugin_UnlockItem(plugin, ndc_object_pix);
	TNSPlugin_UnlockItem(plugin, ndc_method_pix);
	TNSPlugin_UnlockInfo(plugin, plugin_instance_pix, slim_nil, &info);

#ifndef SLIM_CONFIG_LOOM
		for(i = 0; i < argc; i++) {
	#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
			TDOMArgs_ToString(in_engine, in_argv, i);
	#else
			dom_str = TDOMArgs_ToString(in_engine, in_argv, i);
			SLIM_ASSERT(dom_str);
			TDOMString_Unlock(dom_str);
	#endif
		}
#else
	for(i = 0; i < argc; i++) {
		TDOMString_Unlock(loom_str[i]);
		TDOMString_Delete(loom_str[i]);
	}
	slim_memory_free(loom_str);
#endif
	slim_memory_free(argv);

	if (err == SLIM_E_OK) {
		switch(result.uCommon.fType) {
		case SLIM_NDC_VALUE_TYPE_NULL:
            TScriptEngine_SetReturn_null(in_engine);
			break;
		case SLIM_NDC_VALUE_TYPE_BOOL:
			TScriptEngine_SetReturn_boolean(in_engine, result.uBool.fBool);
			break;
		case SLIM_NDC_VALUE_TYPE_INT:
			TScriptEngine_SetReturn_long(in_engine, result.uInt.fInt);
			break;
		case SLIM_NDC_VALUE_TYPE_STRING:
			SLIM_FROM_PUSH(SLIM_NSPLUGIN_FROM_BROWSER);
			str = TString_Lock(result.uString.fString);
			dom_str = DOMString_NewSS(str, slim_strlen(str));
			SLIM_FROM_POP();
			TString_Unlock(result.uString.fString);
			TString_Delete(result.uString.fString);
			if (dom_str) {
#ifdef SLIM_CONFIG_LOOM
				if (!TScriptEngine_SetReturn_DOMString(in_engine, dom_str)) {
					SLIM_ASSERT(0);
				}
#else
				TScriptEngine_SetReturn_DOMString(in_engine, dom_str);
#endif
			} else {
				TScriptEngine_SetMemoryError(in_engine);
			}
			break;
		case SLIM_NDC_VALUE_TYPE_OBJECT:
			TScriptEngine_SetReturn_obj(in_engine, (TDOMObj)result.uObject.fObject);
			TDOMObj_GCUnlock(engine_class, (TDOMObj)result.uObject.fObject);
			break;
		case SLIM_NDC_VALUE_TYPE_EVAL:
#ifdef SLIM_CONFIG_LOOM
			str = TString_Lock(result.uEval.fEval);
			js_string = JSUtil_NewStringFromArchCharSetSS(in_engine, str, slim_strlen(str));
			TString_Unlock(result.uEval.fEval);
			TString_Delete(result.uEval.fEval);
			if (!js_string) {
				TScriptEngine_SetMemoryError(in_engine);
				break;
			}
			js_val = jsFValue_ValueOfString(js_string);
			js_state = sii_reint_cast(jsFState *, in_engine->fThread);
			jsFState_PushObject(js_state, jsFState_HostStock(js_state)->fEvalFunc);
			jsFState_PushNull(js_state); /* this */
			jsFState_PushValue(js_state, js_val);
			if (!jsFState_DoCall(js_state, 1)) {
				TScriptEngine_SetMemoryError(in_engine);
				break;
			}
#else
			TJSRegArray_MakeEmpty(in_argv);
			/* append the first argument for eval() */
			str = TString_Lock(result.uEval.fEval);
			index = TJSRegArray_PutSS(in_argv, str, slim_strlen(str));
			TString_Unlock(result.uEval.fEval);
			TString_Delete(result.uEval.fEval);
			if (index < 0) {
				TScriptEngine_SetMemoryError(in_engine);
				break;
			}
			TJSGlobalObject_eval(in_engine, in_obj, in_function, in_argv);
#endif
			break;
		default:
			TScriptEngine_SetReturn_void(in_engine);
			break;
		}
	} else if (err == SLIM_E_WOULDBLOCK) {
		TScriptEngine_WouldBlock(in_engine);
	} else if (err == SLIM_E_IOSLEEP) {
		TScriptEngine_IOSleep(in_engine);
	} else {
		TScriptEngine_SetMemoryError(in_engine);
	}
}

/* property get */

static slim_int
TNSPlugin_NDCObjectGetterX(TNSPlugin *self, slim_pix in_plugin_instance_pix, TScriptEngine in_engine, 
	TNSPlugin_NDCObject *in_object, TNSPlugin_NDCProp *in_prop, TDOMValue *out_value)
{
	TNSPluginInfo info;
	TNDCPropInfo prop_info;
	TNDCObjectInfo object_info;
	TNDCValue value;
	slim_int err;
	TDOMString dom_str;
	slim_char *str;

	prop_info.fPropName = TFixedString_Lock(in_prop->fPropName);
	prop_info.fUserData = in_prop->fUserData;
	prop_info.fGetterProc = in_prop->fGetterProc;
	prop_info.fSetterProc = in_prop->fSetterProc;
	slim_memset(&object_info, 0, sizeof(TNDCObjectInfo));
	object_info.fUserData = in_object->fUserData;
	TNSPlugin_LockInfo(self, in_plugin_instance_pix, slim_nil, &info);
	err = (*in_prop->fGetterProc)(info.fNPP, &object_info, &prop_info, &value);
	TNSPlugin_UnlockInfo(self, in_plugin_instance_pix, slim_nil, &info);
	TFixedString_Unlock(in_prop->fPropName);

	if (err != SLIM_E_OK)
		return err;
	switch(value.uCommon.fType) {
	case SLIM_NDC_VALUE_TYPE_NULL:
		TDOMValue_SetNull(out_value);
		break;
	case SLIM_NDC_VALUE_TYPE_BOOL:
		TDOMValue_SetBool(out_value, value.uBool.fBool);
		break;
	case SLIM_NDC_VALUE_TYPE_INT:
#ifdef SLIM_CONFIG_LOOM
		if (!TDOMValue_SetInt(in_engine, out_value, value.uInt.fInt)) {
			SLIM_ASSERT(0);
			err = SLIM_E_NOMEM;
		}
#else
		TDOMValue_SetInt(out_value, value.uInt.fInt);
#endif
		break;
	case SLIM_NDC_VALUE_TYPE_STRING:
		SLIM_FROM_PUSH(SLIM_NSPLUGIN_FROM_BROWSER);
		str = TString_Lock(value.uString.fString);
		dom_str = DOMString_NewSS(str, slim_strlen(str));
		SLIM_FROM_POP();
		TString_Unlock(value.uString.fString);
		TString_Delete(value.uString.fString);
		if (dom_str) {
#ifdef SLIM_CONFIG_LOOM
			if (!TDOMValue_SetNewDOMString(in_engine, out_value, dom_str)) {
				SLIM_ASSERT(0);
				err = SLIM_E_NOMEM;
			}
#else
			TDOMValue_SetNewDOMString(out_value, dom_str);
#endif
		} else {
			err = SLIM_E_NOMEM;
		}
		break;
	case SLIM_NDC_VALUE_TYPE_OBJECT:
	case SLIM_NDC_VALUE_TYPE_EVAL:
		SLIM_ASSERT(slim_false);
		TDOMValue_SetUndefined(out_value);
		break;
	default:
		TDOMValue_SetUndefined(out_value);
		break;
	}
	return err;
}

/* member get */

static slim_int
TNSPlugin_NDCObjectGetter(TNSPlugin *in_plugin, slim_pix in_plugin_instance_pix,
	slim_pix in_ndc_object_pix, TScriptEngine in_engine, TFixedString in_name, TDOMValue *out_value)
{
	slim_pix pix;
	TNSPlugin_NDCMember *item;
	TNSPlugin_NDCObject *ndc_object;
	TNSPlugin_Instance *instance;
	TDOMObj dom_obj;
	TScriptEngineClass *engine_class;
	TPageDepotScriptEngine *engine;
	slim_int err;

	engine_class = TScriptEngine_Class(in_engine);
	/* search interface */
	ndc_object = TNSPlugin_LockItem(in_plugin, in_ndc_object_pix);
	pix = TNSPlugin_FirstChild(in_plugin, in_ndc_object_pix);
	while(pix) {
		item = TNSPlugin_LockItem(in_plugin, pix);
		switch(item->uCommon.fMemberType) {
		case SLIM_NSPLUGIN_NDC_MEMBER_METHOD:
			if (!TFixedString_EqualFS(item->uMethod.fMethodName, in_name))
				break;
			if (!item->uMethod.fMethodObject) {
				instance = TNSPlugin_LockItem(in_plugin, in_plugin_instance_pix);
				engine = TPageDepot_FindScriptEngine(&instance->fBrowserPane->fPageDepot, SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
				TNSPlugin_UnlockItem(in_plugin, in_plugin_instance_pix);
				if (engine && engine->fContext) {
					TDOMBind *bind = &engine->fDOMBind;
					TDOMObj context_object = TDOMBind_ContextObject(bind);
					dom_obj = TScriptEngine_NewCCode(in_engine, context_object, slim_nil, &bind->fClass->fNDCMethodProcInfo, (slim_opaque)pix);
				} else {
					dom_obj = slim_nil;
				}
				if (!dom_obj) {
					TScriptEngine_SetMemoryError(in_engine);
					TNSPlugin_UnlockItem(in_plugin, pix);
					TNSPlugin_UnlockItem(in_plugin, in_ndc_object_pix);
					return SLIM_E_NOMEM;
				}
				item->uMethod.fMethodObject = (slim_opaque)dom_obj;
			} else {
				dom_obj = (TDOMObj)item->uMethod.fMethodObject;
			}
			if (out_value) {
				TDOMValue_SetObj(out_value, engine_class, dom_obj);
			}
			TNSPlugin_UnlockItem(in_plugin, pix);
			TNSPlugin_UnlockItem(in_plugin, in_ndc_object_pix);
			return SLIM_E_OK;
		case SLIM_NSPLUGIN_NDC_MEMBER_PROP:
			if (!TFixedString_EqualFS(item->uProp.fPropName, in_name))
				break;
			if (!out_value) {
				/* HasProperty() */
				TNSPlugin_UnlockItem(in_plugin, pix);
				TNSPlugin_UnlockItem(in_plugin, in_ndc_object_pix);
				return SLIM_E_OK;
			} else {
				/* Get() */
				err = TNSPlugin_NDCObjectGetterX(in_plugin, in_plugin_instance_pix, in_engine, ndc_object, &item->uProp, out_value);
				if (err == SLIM_E_NOMEM)
					TScriptEngine_SetMemoryError(in_engine);
				else if (err == SLIM_E_WOULDBLOCK)
					TScriptEngine_WouldBlock(in_engine);
				else if (err == SLIM_E_IOSLEEP)
					TScriptEngine_IOSleep(in_engine);
				TNSPlugin_UnlockItem(in_plugin, pix);
				TNSPlugin_UnlockItem(in_plugin, in_ndc_object_pix);
				return err;
			}
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		TNSPlugin_UnlockItem(in_plugin, pix);
		pix = TNSPlugin_NextItem(in_plugin, pix);
	}
	TNSPlugin_UnlockItem(in_plugin, in_ndc_object_pix);
	return SLIM_E_NOTFOUND;
}

slim_int
DOMBind_SearchNDCObject(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_obj, TFixedString in_name, TDOMValue *out_value)
{
	slim_pix ndc_object_pix, plugin_instance_pix;
	TNSPlugin *plugin;
	slim_int err;
#ifdef SLIM_CONFIG_LOOM
	TJSValue js_value;
	TNSPlugin_NDCObject *object;
	TJSClass *classe = TScriptEngine_Class(in_engine);
	TJSObjectClass* obj_classe;
#endif

	err = TDOMObj_GetPluginInstance(in_engine, in_obj, &plugin, &plugin_instance_pix);
	if (err != SLIM_E_OK)
		return err; /* wouldblock */
	if (plugin_instance_pix == slim_pix_nil) {
#ifdef SLIM_CONFIG_LOOM
		/* if in_obj == script object, we can not get plugin instance pix from above function */
		/* try to get it from script object */
		obj_classe = TJSObject_Class(classe, in_obj);
		if(obj_classe != slim_nil && obj_classe->fID == SLIM_OBJCLASS_DOM_NDCOBJECT) {
			TJSObject_Value(TScriptEngine_Class(in_engine), in_obj, &js_value);
			
			plugin = (TNSPlugin *)js_value.uUserData.fUserData;
			ndc_object_pix = (slim_pix)js_value.uUserData.fUserData2;
			if(ndc_object_pix == slim_pix_nil || !plugin) {
				return SLIM_E_NOTFOUND; /* no prop */
			}
			object = TNSPlugin_LocateItem(plugin, ndc_object_pix);
			plugin_instance_pix = object->fNPInstancePix;
			TNSPlugin_UnlocateItem(plugin, ndc_object_pix);
			if(plugin_instance_pix == slim_pix_nil) {
				return SLIM_E_NOTFOUND; /* no prop */
			}
			return TNSPlugin_NDCObjectGetter(plugin, plugin_instance_pix, ndc_object_pix, in_engine, in_name, out_value);
		} else {
			return  SLIM_E_NOTFOUND; /* no prop */
		}
#else 
		return SLIM_E_NOTFOUND; /* no prop */
#endif
	}
	err = TNSPlugin_GetNDCObject(plugin, plugin_instance_pix, &ndc_object_pix);
	if (err != SLIM_E_OK) {
		if (err == SLIM_E_NOMEM)
			TScriptEngine_SetMemoryError(in_engine);
		else if (err == SLIM_E_WOULDBLOCK)
			TScriptEngine_WouldBlock(in_engine);
		return err;
	}
	return TNSPlugin_NDCObjectGetter(plugin, plugin_instance_pix, ndc_object_pix, in_engine, in_name, out_value);
}

/* property put */

static slim_int
TNSPlugin_NDCObjectSetterX(TNSPlugin *self, slim_pix in_plugin_instance_pix, TScriptEngine in_engine,
	TNSPlugin_NDCObject *in_object, TNSPlugin_NDCProp *in_prop, TDOMValue *in_value)
{
	TNSPluginInfo info;
	TNDCPropInfo prop_info;
	TNDCObjectInfo object_info;
	slim_int err;
	TDOMString dom_str;

	SLIM_ASSERT(!TDOMValue_IsObj(in_value));

#ifdef SLIM_CONFIG_LOOM
	dom_str = TDOMValue_MakeDOMString(in_engine, in_value);
#else
	dom_str = TDOMValue_MakeDOMString(in_value);
#endif
	if (!dom_str)
		return SLIM_E_NOMEM;
	prop_info.fPropName = TFixedString_Lock(in_prop->fPropName);
	prop_info.fUserData = in_prop->fUserData;
	prop_info.fGetterProc = in_prop->fGetterProc;
	prop_info.fSetterProc = in_prop->fSetterProc;
	slim_memset(&object_info, 0, sizeof(TNDCObjectInfo));
	object_info.fUserData = in_object->fUserData;
	TNSPlugin_LockInfo(self, in_plugin_instance_pix, slim_nil, &info);
	err = (*in_prop->fSetterProc)(info.fNPP, &object_info, &prop_info, TDOMString_Lock(dom_str));
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	TNSPlugin_UnlockInfo(self, in_plugin_instance_pix, slim_nil, &info);
	TFixedString_Unlock(in_prop->fPropName);
	return err;
}

static slim_int
TNSPlugin_NDCObjectSetter(TNSPlugin *in_plugin, slim_pix in_plugin_instance_pix,
	slim_pix in_ndc_object_pix, TScriptEngine in_engine, TFixedString in_name, TDOMValue *in_value, slim_int *out_attrinfo)
{
	slim_pix pix;
	TNSPlugin_NDCMember *item;
	TNSPlugin_NDCObject *ndc_object;
	slim_int err;

	/* search interface */
	ndc_object = TNSPlugin_LockItem(in_plugin, in_ndc_object_pix);
	pix = TNSPlugin_FirstChild(in_plugin, in_ndc_object_pix);
	while(pix) {
		item = TNSPlugin_LockItem(in_plugin, pix);
		switch(item->uCommon.fMemberType) {
		case SLIM_NSPLUGIN_NDC_MEMBER_METHOD:
			if (!TFixedString_EqualFS(item->uMethod.fMethodName, in_name))
				break;
			if (out_attrinfo)
				*out_attrinfo = JS_A_READONLY;
			else {
				SLIM_ASSERT(slim_false);
			}
			TNSPlugin_UnlockItem(in_plugin, pix);
			TNSPlugin_UnlockItem(in_plugin, in_ndc_object_pix);
			return SLIM_E_OK;
		case SLIM_NSPLUGIN_NDC_MEMBER_PROP:
			if (!TFixedString_EqualFS(item->uProp.fPropName, in_name))
				break;
			if (out_attrinfo) {
				/* CanPut() */
				*out_attrinfo = JS_A_NORMAL | JS_A_TOSTRING;
				TNSPlugin_UnlockItem(in_plugin, pix);
				TNSPlugin_UnlockItem(in_plugin, in_ndc_object_pix);
				return SLIM_E_OK;
			} else {
				/* Put() */
				err = TNSPlugin_NDCObjectSetterX(in_plugin, in_plugin_instance_pix, in_engine, ndc_object, &item->uProp, in_value);
				if (err == SLIM_E_NOMEM)
					TScriptEngine_SetMemoryError(in_engine);
				else if (err == SLIM_E_WOULDBLOCK)
					TScriptEngine_WouldBlock(in_engine);
				else if (err == SLIM_E_IOSLEEP)
					TScriptEngine_IOSleep(in_engine);
				TNSPlugin_UnlockItem(in_plugin, pix);
				TNSPlugin_UnlockItem(in_plugin, in_ndc_object_pix);
				return err;
			}
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		TNSPlugin_UnlockItem(in_plugin, pix);
		pix = TNSPlugin_NextItem(in_plugin, pix);
	}
	TNSPlugin_UnlockItem(in_plugin, in_ndc_object_pix);
	return SLIM_E_NOTFOUND;
}

slim_int
DOMBind_SetNDCObject(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_obj,
	TFixedString in_name, TDOMValue *in_value, slim_int *out_attrinfo)
{
	slim_pix ndc_object_pix, plugin_instance_pix;
	TNSPlugin *plugin;
	slim_int err;
#ifdef SLIM_CONFIG_LOOM
	TJSValue js_value;
	TNSPlugin_NDCObject *object;
	TJSClass *classe = TScriptEngine_Class(in_engine);
	TJSObjectClass* obj_classe;
#endif

	err = TDOMObj_GetPluginInstance(in_engine, in_obj, &plugin, &plugin_instance_pix);
	if (err != SLIM_E_OK)
		return err; /* wouldblock */
	if (plugin_instance_pix == slim_pix_nil) {
#ifdef SLIM_CONFIG_LOOM
		/* if in_obj == script object, we can not get plugin instance pix from above function */
		/* try to get it from script object */
		obj_classe = TJSObject_Class(classe, in_obj);
		if(obj_classe != slim_nil && obj_classe->fID == SLIM_OBJCLASS_DOM_NDCOBJECT) {
			TJSObject_Value(TScriptEngine_Class(in_engine), in_obj, &js_value);
			
			plugin = (TNSPlugin *)js_value.uUserData.fUserData;
			ndc_object_pix = (slim_pix)js_value.uUserData.fUserData2;
			if(ndc_object_pix == slim_pix_nil || !plugin) {
				return SLIM_E_NOTFOUND; /* no prop */
			}
			object = TNSPlugin_LocateItem(plugin, ndc_object_pix);
			plugin_instance_pix = object->fNPInstancePix;
			TNSPlugin_UnlocateItem(plugin, ndc_object_pix);
			if(plugin_instance_pix == slim_pix_nil) {
				return SLIM_E_NOTFOUND; /* no prop */
			}
			return TNSPlugin_NDCObjectSetter(plugin, plugin_instance_pix, ndc_object_pix, in_engine, in_name, in_value, out_attrinfo);
		} else {
			return  SLIM_E_NOTFOUND; /* no prop */
		}
#else 
		return SLIM_E_NOTFOUND; /* no prop */
#endif
	}
	err = TNSPlugin_GetNDCObject(plugin, plugin_instance_pix, &ndc_object_pix);
	if (err != SLIM_E_OK) {
		if (err == SLIM_E_NOMEM)
			TScriptEngine_SetMemoryError(in_engine);
		else if (err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
		} else {
			SLIM_ASSERT(err == SLIM_E_NOTFOUND);
		}
		return err;
	}
	return TNSPlugin_NDCObjectSetter(plugin, plugin_instance_pix, ndc_object_pix, in_engine, in_name, in_value, out_attrinfo);
}

/* js dependant */

static slim_char *
TJSNDCObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_T("Object");
}

#ifndef SLIM_CONFIG_LOOM /* [loom] be obsolete */
static slim_bool
TJSNDCObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_name, slim_int in_flag, TDOMValue *out_value)
{
	TJSClass *classe;
	slim_int err;
	TNSPlugin *plugin;
	slim_pix object_pix, instance_pix;
	TNSPlugin_NDCObject *object;

	classe = TJSThread_JSClass(in_thrd);
	if (!TJSNDCObject_UserData(classe, in_obj, &plugin, &object_pix))
		return slim_false;
	object = TNSPlugin_LocateItem(plugin, object_pix);
	instance_pix = object->fNPInstancePix;
	TNSPlugin_UnlocateItem(plugin, object_pix);

	err = TNSPlugin_NDCObjectGetter(plugin, instance_pix, object_pix, in_thrd, in_name, out_value);
	return (err == SLIM_E_OK);
}

static slim_bool
TJSNDCObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_name, slim_int in_attr)
{
	return TJSNDCObject_Get(in_thrd, in_obj, in_name, JS_OBJECTGET_FLAG_NONE, slim_nil);
}

static slim_bool
TJSNDCObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_name, TDOMValue *in_value, slim_int in_attr)
{
	TJSClass *classe;
	slim_int err;
	TNSPlugin *plugin;
	slim_pix object_pix, instance_pix;
	TNSPlugin_NDCObject *object;

	classe = TJSThread_JSClass(in_thrd);
	if (!TJSNDCObject_UserData(classe, in_obj, &plugin, &object_pix))
		return slim_true;
	object = TNSPlugin_LocateItem(plugin, object_pix);
	instance_pix = object->fNPInstancePix;
	TNSPlugin_UnlocateItem(plugin, object_pix);
	err = TNSPlugin_NDCObjectSetter(plugin, instance_pix, object_pix, in_thrd, in_name, in_value, slim_nil);
	return (err == SLIM_E_OK || err == SLIM_E_NOTFOUND);
}

static slim_int
TJSNDCObject_CanPut(TJSThread in_thrd, TJSObject in_obj, TFixedString in_name, TJSCanPutInfo *out_canput)
{
	TJSClass *classe;
	slim_int err, canput;
	TNSPlugin *plugin;
	slim_pix object_pix, instance_pix;
	TNSPlugin_NDCObject *object;

	classe = TJSThread_JSClass(in_thrd);
	if (!TJSNDCObject_UserData(classe, in_obj, &plugin, &object_pix))
		return SLIM_E_NOTFOUND;
	object = TNSPlugin_LocateItem(plugin, object_pix);
	instance_pix = object->fNPInstancePix;
	TNSPlugin_UnlocateItem(plugin, object_pix);
	err = TNSPlugin_NDCObjectSetter(plugin, instance_pix, object_pix, in_thrd, in_name, slim_nil, &canput);
	if (err == SLIM_E_OK) {
		out_canput->fAttrFlag = canput;
		return SLIM_E_OK;
	} else {
		SLIM_ASSERT(err == SLIM_E_NOTFOUND);
		return SLIM_E_NOTFOUND;
	}
}

static void
TJSNDCObject_Finalize(TJSClass *in_class, TJSObject in_obj)
{
	TNSPlugin *plugin;
	slim_pix object_pix;
	TNSPlugin_NDCObject *object;
	TNSPlugin_Instance *instance;

	if (!TJSNDCObject_UserData(in_class, in_obj, &plugin, &object_pix))
		return;
	object = TNSPlugin_LocateItem(plugin, object_pix);
	SLIM_ASSERT(!(object->fFlag & SLIM_NSPLUGIN_NDCOBJ_DISABLE));
	object->fFlag |= SLIM_NSPLUGIN_NDCOBJ_DISABLE;
	instance = TNSPlugin_LocateItem(plugin, object->fNPInstancePix);
	instance->fFlag |= SLIM_NSPLUGIN_FLAG_NDCOBJECT_DELETED;
	TNSPlugin_UnlocateItem(plugin, object->fNPInstancePix);
	TNSPlugin_UnlocateItem(plugin, object_pix);
}
#endif /* end !SLIM_CONFIG_LOOM */

#ifdef SLIM_CONFIG_LOOM
static void
DOMBind_NDCObjClass_Init(TDOMObjClass *in_class, TScriptEngineClass *in_engine_class)
#else
static void
DOMBind_NDCObjClass_Init(TDOMObjClass *in_class)
#endif
{
	slim_memset(in_class, 0, sizeof(TDOMObjClass));
	in_class->fID = SLIM_OBJCLASS_DOM_NDCOBJECT;
	in_class->fNameProc = TJSNDCObject_NameProc;
#ifdef SLIM_CONFIG_LOOM
	in_class->fJSClass = in_engine_class;
#else /* [loom] be obsolete */
	in_class->fTypeofProc = TJSObject_TypeofProc;
	in_class->fGet = TJSNDCObject_Get;
	in_class->fPut = TJSNDCObject_Put;
	in_class->fCanPut = TJSNDCObject_CanPut;
	in_class->fHasProperty = TJSNDCObject_HasProperty;
	in_class->fDelete = TJSObject_Delete;
	in_class->fDefaultValue = TJSObject_DefaultValue;

	in_class->fEnumerate = TJSObject_Enumerate; /* Ugh!: */
	in_class->fFinalize = TJSNDCObject_Finalize;
#endif /* end !SLIM_CONFIG_LOOM */
}

#ifdef SLIM_CONFIG_LOOM
void
DOMBind_NDC_Initialize(TDOMBindClass *in_class, TScriptEngineClass *in_engine_class)
#else
void
DOMBind_NDC_Initialize(TDOMBindClass *in_class)
#endif
{
#ifdef SLIM_CONFIG_LOOM
	DOMBind_NDCObjClass_Init(&in_class->fNDCObjClass, in_engine_class);
	in_class->fNDCMethodProcInfo.fFuncName = LOOM_DOMGLUE_ID_NAME(LOOM_VCID_DOMGLUEID_empty_string);
#else
	DOMBind_NDCObjClass_Init(&in_class->fNDCObjClass);
	in_class->fNDCMethodProcInfo.fFuncName = SLIM_T("");
#endif
	in_class->fNDCMethodProcInfo.fCCodeProc = NSPlugin_NDCObjectCall;
	in_class->fNDCMethodProcInfo.fArgc = 0; /* Ugh!: length */
	in_class->fNDCMethodProcInfo.fPreCheckProc = slim_nil;
#ifdef SLIM_CONFIG_LOOM
	in_class->fNDCMethodProcInfo.fCallProcArray = NDCObject__method__generic__ProcArray;
	in_class->fNDCMethodProcInfo.fConstructProcArray = sii_nil;
#endif
}

static slim_bool
TJSNDCObject_UserData(TScriptEngineClass *in_class, TDOMObj in_obj, TNSPlugin **out_plugin,
						 slim_pix *out_object_pix)
{
	TJSValue value;

#ifdef SLIM_CONFIG_LOOM
	if (!jsFCellObject_MatchesScriptObjClass(iTDOMObj_CellObject(in_obj)))
		return slim_false;
#endif
	if (TJSObject_Class(in_class, in_obj)->fID != SLIM_OBJCLASS_DOM_NDCOBJECT)
		return slim_false;
	TJSObject_Value(in_class, in_obj, &value);
	if (TJSValue_NDCFlag(&value) & SLIM_JSNDCOBJECT_DISABLE)
		return slim_false;
	*out_plugin = TJSValue_NDCNSPlugin(&value);
	*out_object_pix = TJSValue_NDCObjectPix(&value);
	return slim_true;
}

#ifdef SLIM_CONFIG_LOOM
#ifdef STB_PATCHES_246 /* code moved from loom_dom_util.c to slim_nsplugin_dom.c */
#define TDOMObj_ScriptObj__ValueVTable JSObject__ValueVTable

#define TDOMObj_ScriptObj__Tidy JSObject__Tidy

#define TDOMObj_ScriptObj__CountChildCells JSObject__CountChildCells

#define TDOMObj_ScriptObj__GetNthField JSObject__GetNthField

#define TDOMObj_ScriptObj__DefaultValue JSObject__DefaultValue

#define TDOMObj_ScriptObj__Construct JSObject__Construct

#define TDOMObj_ScriptObj__Call JSObject__Call

#define TDOMObj_ScriptObj__ExecProgress JSObject__ExecProgress

#define TDOMObj_ScriptObj__EnumeratePropertyName JSObject__EnumeratePropertyName

#define TDOMObj_ScriptObj__HasInstance JSObject__HasInstance

#define TDOMObj_ScriptObj__GetEqValue JSObject__GetEqValue
static sii_bool
jsbFBindObject_DOMNDCAttr_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TScriptEngineClass *classe;
	TDOMObj this_obj, func_obj;
	slim_char *s;
	slim_int arch_charset, length, ret;
	TFixedString prop_arch;
	TNSPlugin *plugin;
	slim_pix object_pix;
	TNSPlugin_NDCObject *object;
	jsbFString *propname;
	jsFValue attr_value;

	DOMUtil_SilkwormToLoom(in_js, &engine, &this_obj, &func_obj);
	classe = TScriptEngine_Class(engine);
	if (!TJSNDCObject_UserData(classe, this_obj, &plugin, &object_pix)) {
		TScriptEngine_SetMemoryError(engine);
		return sii_false;
	}

	propname = jsFCellFunctionProgressiveFX_AttrName(iTJSObject_CellObject(func_obj));
	arch_charset = DOMUtil_GetArchCharSet(classe);
	s = DOMUtil_NewArchCharSetSSFromUTF16SS(jsbFString_GetBuffer(propname), jsbFString_Length(propname), DOMUtil_ConvertCharSetToSII(arch_charset), &length);
	if (!s) {
		TScriptEngine_SetMemoryError(engine);
		return sii_false;
	}
	prop_arch = FixedString_NewSS(s, length);
	DOMUtil_DeleteArchCharSetSS(s);
	if (!prop_arch) {
		TScriptEngine_SetMemoryError(engine);
		return sii_false;
	}
	
	object = TNSPlugin_LocateItem(plugin, object_pix);
	ret = TNSPlugin_NDCObjectGetter(plugin, object->fNPInstancePix, object_pix, engine, prop_arch, &attr_value);
	TNSPlugin_UnlocateItem(plugin, object_pix);

	TFixedString_Delete(prop_arch);

	if (ret != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(engine);
		return sii_false;
	}

	return jsFState_DoReturn(in_js, attr_value);
}

static sii_bool
jsbFBindObject_DOMNDCAttr_Put(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngineClass *engine_class;
	TScriptEngine engine;
	TDOMArgs *argv;
	TDOMBind *bind;
	TDOMObj this_obj, func_obj;
	jsbFString *key_string;
	slim_int err, length, charset, s_wchar_len;
	slim_char *s;
	sii_wchar *s_wchar;
	jsFValue v;
	TFixedString prop_arch;
#ifdef SLIM_CONFIG_DEBUG
	slim_int iftype;
#endif

	DOMUtil_SilkwormToLoom(in_js, &engine, &this_obj, &func_obj);
	engine_class = TScriptEngine_Class(engine);
	bind = TDOMObj_GetBind(engine_class, this_obj);
	argv = sii_reint_cast(TDOMArgs *, in_js);
#ifdef SLIM_CONFIG_DEBUG
	iftype = TDOMObj_GetInterface(engine_class, this_obj);
	SLIM_ASSERT(iftype == SLIM_DOM1_IF_HTMLObjectElement || iftype == SLIM_DOM1_IF_HTMLEmbedElement);
#endif

	key_string = jsFCellFunctionProgressiveFX_AttrName(iTJSObject_CellObject(func_obj));
	charset = TScriptEngine_SIICharSet(engine);
	s_wchar = jsbFString_GetBuffer(key_string);
	s_wchar_len = jsbFString_Length(key_string);
	s = DOMUtil_NewArchCharSetSSFromUTF16SS(s_wchar, s_wchar_len, charset, &length);
	if (!s) {
		TScriptEngine_SetMemoryError(engine);
		return sii_false;
	}
	prop_arch = FixedString_NewSS(s, length);
	DOMUtil_DeleteArchCharSetSS(s);
	if (!prop_arch) {
		TScriptEngine_SetMemoryError(engine);
		return slim_false;
	}

	SLIM_ASSERT(TDOMArgs_Length(argv) >= 1);
	TDOMArgs_GetItem(argv, 0, &v);
	SLIM_ASSERT(jsFValue_IsString(v));
	/* for safety */
	if (!jsFValue_IsString(v)) {
		TScriptEngine_SetMemoryError(engine);
		TFixedString_Delete(prop_arch);
		return sii_false;
	}

	err = DOMBind_SetNDCObject(bind, engine, this_obj, prop_arch, &v, slim_nil);

#ifdef SLIM_CONFIG_LOOM_DEBUG
	SLIM_DP(("Put attr: ret=%s", slimGetErrorName(err)));
#endif
	
	TFixedString_Delete(prop_arch);

	if (TScriptEngine_CheckBreakProgress(engine) || err == SLIM_E_WOULDBLOCK || err == SLIM_E_IOSLEEP) {
		jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return sii_true;
	}

	if (err == SLIM_E_OK)
		return jsFState_DoReturn(in_js, jsFValue_ValueOfVoid());

	TScriptEngine_SetMemoryError(engine);
	return slim_false;
}
#endif /* STB_PATCHES_246 */

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl TDOMObj_ScriptObj_gPropRefVTable_NotFound = {
	jsFOwnPropertyRef__GetUndefined,
	jsFOwnPropertyRef__VariableAdd,
	jsFOwnPropertyRef__DeleteNone,
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_ScriptObj_AttrGetProc[] = {
	jsbFBindObject_DOMNDCAttr_Get
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc TDOMObj_ScriptObj_AttrPutProc[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMNDCAttr_Put
};

static jsFPropertyRef_EError
TDOMObj_ScriptObj__GetOwnDomPropRefK2(jsFCellObject *self, jsFState *in_js, jsFValue in_prop, jsbFString *in_propname /* FixedString */, jsFOwnPropertyRef *out_ownpropref)
{
	TDOMObj o;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	slim_char *s;
	slim_int arch_charset, length, ret;
	TFixedString prop_arch;
#ifndef STB_PATCHES_246
	TJSValue js_value;
#endif
	TNSPlugin *plugin;
	slim_pix object_pix;
	TNSPlugin_NDCObject *object;
	
	o = (TDOMObj)self;
	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);
	
#ifdef STB_PATCHES_246
	if (!TJSNDCObject_UserData(engine_class, o, &plugin, &object_pix)) {
#else
	TJSObject_Value(engine_class, o, &js_value);
	plugin = (TNSPlugin *)js_value.uUserData.fUserData;
	object_pix = (slim_pix)js_value.uUserData.fUserData2;
	if(object_pix == slim_pix_nil || !plugin) {
#endif
		out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
		out_ownpropref->v = &TDOMObj_ScriptObj_gPropRefVTable_NotFound;
		return jsFPropertyRef_E_NOTFOUND;
	}
	
	arch_charset = DOMUtil_GetArchCharSet(engine_class);
	s = DOMUtil_NewArchCharSetSSFromUTF16SS(jsbFString_GetBuffer(in_propname), jsbFString_Length(in_propname), DOMUtil_ConvertCharSetToSII(arch_charset), &length);
	if (!s) {
		return jsFPropertyRef_E_FATAL;
	}
	prop_arch = FixedString_NewSS(s, length);
	DOMUtil_DeleteArchCharSetSS(s);
	if (!prop_arch) {
		return jsFPropertyRef_E_FATAL;
	}
	
	object = TNSPlugin_LocateItem(plugin, object_pix);
	ret = TNSPlugin_NDCObjectGetter(plugin, object->fNPInstancePix, object_pix, engine, prop_arch, slim_nil);
	TNSPlugin_UnlocateItem(plugin, object_pix);
	
	if(ret == SLIM_E_OK) {
		if (!jsbFObject_AddNativeProgressivePropertyFX(self, sii_reint_cast(jsbFThread *, in_js), in_propname, TDOMObj_ScriptObj_AttrGetProc, TDOMObj_ScriptObj_AttrPutProc, jsFProperty_FLAG_DONTDELETE, (sii_opaque)in_propname)) {
			ret = jsFPropertyRef_E_FATAL;
			goto get_result;
		}
		ret = jsFCellObject_GetOwnRefK(self, in_js, jsFValue_ValueOfString(in_propname), out_ownpropref);
		goto get_result;
	}
	
	out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
	out_ownpropref->v = &TDOMObj_ScriptObj_gPropRefVTable_NotFound;
	ret = jsFPropertyRef_E_NOTFOUND;
	
get_result:
	TFixedString_Delete(prop_arch);
	return ret;
}

static jsFPropertyRef_EError
TDOMObj_ScriptObj__GetOwnDomPropRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	return TDOMObj_ScriptObj__GetOwnDomPropRefK2(self, in_js, in_propname, jsFValue_GetString(in_propname), out_ownpropref);
}

static jsFPropertyRef_EError
TDOMObj_ScriptObj__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	jsFPropertyRef_EError error;
	
	error = jsFCellObject__GetOwnRefK(self, in_js, in_propname, out_ownpropref);
	if (error != jsFPropertyRef_E_NOTFOUND) {
		return error;
	}
	
	return TDOMObj_ScriptObj__GetOwnDomPropRefK(self, in_js, in_propname, out_ownpropref);
}

static jsFPropertyRef_EError
TDOMObj_ScriptObj__GetOwnDomPropRef2(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	jsbFString *propname;
	
	propname = jsFValue_GetString(in_propname);
	if (!jsFCellString_IsFixedString(propname)) {
		propname = jsFState_NewCellFixedStringFCS(in_js, propname);
		if (!propname) {
			return jsFPropertyRef_E_FATAL;
		}
	}
	return TDOMObj_ScriptObj__GetOwnDomPropRefK2(self, in_js, in_propname, propname, out_ownpropref);
}

static jsFPropertyRef_EError
TDOMObj_ScriptObj__GetOwnDomPropRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	if (!jsFValue_IsString(in_propname)) {
		in_propname = jsFValue_PrimitiveToString(in_propname, in_js);
		if (jsFValue_Failed(in_propname))
			return jsFPropertyRef_E_FATAL;
	}
	return TDOMObj_ScriptObj__GetOwnDomPropRef2(self, in_js, in_propname, out_ownpropref);
}

static jsFPropertyRef_EError
TDOMObj_ScriptObj__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	jsFPropertyRef_EError error;
	
	error = jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
	if (error != jsFPropertyRef_E_NOTFOUND) {
		return error;
	}
	
	return TDOMObj_ScriptObj__GetOwnDomPropRef(self, in_js, in_propname, out_ownpropref);
}
#ifdef STB_PATCHES_246
static jsFCellObject *
TDOMObj_ScriptObj__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

SII_ROM jsFObjectClass TDOMObj_ScriptObj_gClass = {
	&JSObject_gClass,
	SII_VCNAM_JSID_object,
};


SII_PRIVATE SII_ROM jsFCellObject_vtbl TDOMOBJ_ScriptObj_gVTable = {
	{ TDOMObj_ScriptObj__ValueVTable, TDOMObj_ScriptObj__Tidy, TDOMObj_ScriptObj__CountChildCells, TDOMObj_ScriptObj__GetNthField, sii_nil, },
		TDOMObj_ScriptObj__GetOwnRef,
		TDOMObj_ScriptObj__GetOwnRefK,
		TDOMObj_ScriptObj__DefaultValue,
		TDOMObj_ScriptObj__Construct,
		TDOMObj_ScriptObj__Call,
		TDOMObj_ScriptObj__ExecProgress,
		TDOMObj_ScriptObj__InitialPrototype,
		TDOMObj_ScriptObj__EnumeratePropertyName,
		TDOMObj_ScriptObj__HasInstance,
		TDOMObj_ScriptObj__GetEqValue,
		&TDOMObj_ScriptObj_gClass,
};

#else
SII_ROM jsFObjectClass TDOMObj_ScriptObj_gClass = {
	&TDOMObj_DOMObj_gClass,
		SII_VCNAM_JSID_object,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl TDOMOBJ_ScriptObj_gVTable = {
	{ TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
		TDOMObj_ScriptObj__GetOwnRef,
		TDOMObj_ScriptObj__GetOwnRefK,
		TDOMObj_DOMObj__DefaultValue,
		TDOMObj_DOMObj__Construct,
		TDOMObj_DOMObj__Call,
		TDOMObj_DOMObj__ExecProgress,
		TDOMObj_DOMObj__InitialPrototype,
		TDOMObj_DOMObj__EnumeratePropertyName,
		TDOMObj_DOMObj__HasInstance,
		TDOMObj_DOMObj__GetEqValue,
		&TDOMObj_ScriptObj_gClass,
};

#endif /*STB_PATCHES_246*/
#endif



static slim_opaque
JS_NewScriptObject(TNSPlugin *self, slim_pix in_object_pix, TBrowserPane *in_pane)
{
	TPageDepotScriptEngine *engine;
	TJSContext jscontext;
	TJSThread jsthread;
	TJSObject jsobject, internal_prototype;
	TJSValue value;
	TJSClass *classe;
#ifdef SLIM_CONFIG_LOOM
	iTDOMObj *iobj, *context_object;
#endif

	engine = TPageDepot_FindScriptEngine(&in_pane->fPageDepot, SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
	if (!engine || !engine->fContext)
		return slim_nil;
	jscontext = (TJSContext)engine->fContext;
	classe = TJSContext_JSClass(jscontext);
	jsthread = JSThread_New(jscontext);
	if (!jsthread)
		return slim_nil;
#ifdef SLIM_CONFIG_LOOM
	context_object = TDOMBind_ContextObject(&engine->fDOMBind);
	internal_prototype = TJSContextObject_ObjectPrototype(classe, context_object);
#else
	internal_prototype = TJSContext_Prototype(jscontext, JS_CONTEXT_OBJECT_PROTOTYPE);
#endif
	jsobject = JSObject_New(jsthread, SLIM_JSGC_GEN_TEMPORARY);
	if (!jsobject) {
		TJSThread_Delete(jsthread);
		return slim_nil;
	}
	TJSObject_SetClass(classe, jsobject, &engine->fClass->fDOMBindClass.fNDCObjClass);
	TJSObject_SetPrototype(classe, jsobject, internal_prototype);
	value.uUserData.fType = SLIM_FLAG_NONE;
	value.uUserData.fUserData = (slim_opaque)self;
	value.uUserData.fUserData2 = (slim_opaque)in_object_pix;
	TJSObject_SetValue(classe, jsobject, &value);
#ifdef SLIM_CONFIG_LOOM
	iobj = TDOMObj_Locate(classe, jsobject);
	iTDOMObj_SetInterface(iobj, SLIM_DOM1_IF_HTMLObjectElement);
	TDOMObj_Unlocate(classe, jsobject);
	jsFCell_SetVTable(&jsobject->u.CellObject.b, &TDOMOBJ_ScriptObj_gVTable.b);
#endif
	TJSThread_Delete(jsthread);
	return (slim_opaque)jsobject;
}

/* new ndc object */
/* API */

slim_int
#ifdef STB_PATCHES_216a
NPN_NewNDCObject(NPP instance, TNDCObjectInfo *in_info, TNDCValue *out_value, slim_pix *out_object_pix, slim_nsplugin_delete_ndc_object_notify_proc in_proc)
#else /* STB_PATCHES_216a */
NPN_NewNDCObject(NPP instance, TNDCObjectInfo *in_info, TNDCValue *out_value)
#endif /* STB_PATCHES_216a */
{
	TNSPlugin_Instance *plugin_instance;
	TNSPlugin *plugin;
	slim_pix object_pix;
	TNSPlugin_NDCObject *object;
	slim_opaque script_object;

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	plugin = plugin_instance->fNSPlugin;

#ifdef STB_PATCHES_216a
	object_pix = TNSPlugin_NewNDCObject(plugin, in_info, plugin_instance->fNPInstancePix,in_proc);
#else /* STB_PATCHES_216a */
	object_pix = TNSPlugin_NewNDCObject(plugin, in_info, plugin_instance->fNPInstancePix);
#endif /* STB_PATCHES_216a */
	if (!object_pix)
		return SLIM_E_NOMEM;
	TNSPlugin_ChainChildLast(plugin, plugin_instance->fNDCObjectList, object_pix);
#ifdef STB_PATCHES_216a
	if (out_object_pix)
		*out_object_pix = object_pix;
#endif /* STB_PATCHES_216a */


	script_object = JS_NewScriptObject(plugin, object_pix, plugin_instance->fBrowserPane);
	if (!script_object)
		goto memory_error;
	object = TNSPlugin_LocateItem(plugin, object_pix);
	object->fScriptObject = script_object;
	TNSPlugin_UnlocateItem(plugin, object_pix);
	out_value->uObject.fType = SLIM_NDC_VALUE_TYPE_OBJECT;
	out_value->uObject.fObject = script_object;
	return SLIM_E_OK;

memory_error:
	TNSPlugin_DeleteNDCObjectX(plugin, object_pix);
	return SLIM_E_NOMEM;
}

/* ndc event listener */

slim_int
TNDCEventListener_Initialize(TNDCEventListener *self, int16 argc, char* argn[], char* argv[],
	slim_char *in_eventname, slim_int in_eventname_len)
{
	slim_char *s;
	slim_int len;

	slim_memset(self, 0, sizeof(TNDCEventListener));

	for(; argc > 0; argn++, argv++, argc--) {
		if (!*argn || !*argv)
			continue;
		s = (slim_char*)*argn;
		len = slim_strlen((slim_char*)*argn);
		if (slim_ss_istreq_ss(s, len, in_eventname, in_eventname_len)) {
			if (!self->fListenerString) {
				self->fListenerString = String_NewCS((slim_char*)*argv);
				if (!self->fListenerString)
					goto exit;
			}
		} else if (slim_ss_istreq_ss(s, len, SLIM_T("id"), 2)) {
			if (!self->fTargetID) {
				self->fTargetID = String_NewCS((slim_char*)*argv);
				if (!self->fTargetID)
					goto exit;
			}
		}
	}
	if (!self->fListenerString)
		return SLIM_E_NOTFOUND;
	return SLIM_E_OK;
exit:
	TNDCEventListener_Finalize(self);
	return SLIM_E_NOMEM;
}

void
TNDCEventListener_Finalize(TNDCEventListener *self)
{
	if (self->fTargetID)
		TString_Delete(self->fTargetID);
	self->fTargetID = slim_nil;
	if (self->fListenerString)
		TString_Delete(self->fListenerString);
	self->fListenerString = slim_nil;
}

slim_int
APA_DispatchEvent(NPP instance, TNDCEventListener *in_listener, slim_char *in_event, slim_int in_len)
{
	TString str;
	TStringFormatCookie cookie;
	NPError nperr;
	slim_bool b;
#ifdef STB_PATCHES_APA_DISPATCH_FIX
	TPageDepot *depot;
	TNSPlugin_Instance *plugin_instance;
#endif /*STB_PATCHES_APA_DISPATCH_FIX*/
	if (!in_listener->fListenerString)
		return SLIM_E_GENERIC;

	/* javascript:(function(event){%s}).call(document.getElementById(%s), %s); */
	str = String_NewSS(slim_nil, 0);
	if (!str)
		return SLIM_E_NOMEM;
	TString_ContinueFormat(str, &cookie, 0);
	/* javascript:(function(event){%s}).call( */
	b = TString_FormatSS(str, &cookie, SLIM_T("javascript:(function(event){"), 28);
	b = b && TString_FormatTS(str, &cookie, in_listener->fListenerString);
	b = b && TString_FormatSS(str, &cookie, SLIM_T("}).call("), 8);
	if (in_listener->fTargetID) {
		/* document.getElementById('%s') */
		b = b && TString_FormatSS(str, &cookie, SLIM_T("document.getElementById('"), 25);
		b = b && TString_FormatTS(str, &cookie, in_listener->fTargetID);
		b = b && TString_FormatSS(str, &cookie, SLIM_T("')"), 2);
	} else {
		b = b && TString_FormatSS(str, &cookie, SLIM_T("null"), 4);
	}
	if (in_len > 0) {
		/* , %s */
		b = b && TString_FormatSS(str, &cookie, SLIM_T(", "), 2);
		b = b && TString_FormatSS(str, &cookie, in_event, in_len);
	}
	/* ); */
	b = b && TString_FormatSS(str, &cookie, SLIM_T(");"), 2);
	TString_EndFormat(str, &cookie);
	if (!b) {
		TString_Delete(str);
		return SLIM_E_NOMEM;
	}
#ifdef STB_PATCHES_APA_DISPATCH_FIX
	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	depot = TBrowserPane_PageDepot(plugin_instance->fBrowserPane);
	if(!plugin_instance->fBrowserPane->fBrowserWindow->fLoading)
		depot->fApaCalledSetLocation=slim_true;
#endif /*STB_PATCHES_APA_DISPATCH_FIX*/
	nperr = NPN_GetURL(instance, (const char*)TString_Lock(str), "_self");
	TString_Unlock(str);
	TString_Delete(str);
	if (nperr != NPERR_NO_ERROR)
		return SLIM_E_GENERIC;
	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_LOOM
static sii_bool
jsbFBindObject_NDCMethod_EvalReturn(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;

	v = jsFState_StackGetAt(in_js, -1);

	return jsFState_DoReturn(in_js, v);
}
#endif /* end SLIM_CONFIG_LOOM */

#endif /* SLIM_CONFIG_DOM */

