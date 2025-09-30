/*
	slim_dom_capabilities.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_USE_HBBTV

#include <slim/hbbtv/oipfpeer.h>

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"

#include <slim/www/npglue.h>




/* Capabilities plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

struct TCapabilitiesPData_ {
	NPWindow *fNPWindow;
	slim_int fX;
	slim_int fY;
	NPMIMEType fMIMEType;
	NPStream *fStream;
	slim_char *fMessage;
	TOIPFCapabilities *fCapabilities;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener fCapabilitiesMouseDownEventListener;
#endif
};
typedef struct TCapabilitiesPData_ TCapabilitiesPData;

static NPError
confNPP_Initialize(void)
{
	return NPERR_NO_ERROR;
}

static void
confNPP_Shutdown(void)
{
}

static NPError
confNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TCapabilitiesPData *pdata;
	TURLString url;
	slim_int charset, err;

	TDOMExt_RegisterInstance(instance, OipfInstanceCapabilities);
	instance->pdata = NPN_MemAlloc(sizeof(TCapabilitiesPData));
	if (!instance->pdata)
		return NPERR_OUT_OF_MEMORY_ERROR;

	pdata = (TCapabilitiesPData*)instance->pdata;
	pdata->fMIMEType = pluginType;
	pdata->fMessage = SLIM_T("");
	pdata->fNPWindow = slim_nil;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pdata->fCapabilitiesMouseDownEventListener, argc, argn, argv, SLIM_T("onvideobroadcastmousedown"), 25);
#endif
	pdata->fCapabilities = NPN_MemAlloc(sizeof(TOIPFCapabilities));
	if (pdata->fCapabilities == slim_nil) {
		NPN_MemFree(pdata);
		return NPERR_OUT_OF_MEMORY_ERROR;
	}
	pdata->fCapabilities->fuserState = OIPF_CAPABILITIES_STATE_INIT;
	pdata->fCapabilities->fxmlHttpReqInfo = (slim_opaque)slim_nil;

	for(; argc > 0; argc--, argn++, argv++) {
		SLIM_NSP_DP(("[%s,%s]", *argn, *argv));
	}

	err = APA_MakePluginURL(instance, &url, &charset);
	if (err == SLIM_E_OK) {
		SLIM_DP(("NPP_New: url = %s", TURLString_Lock(url)));
		SLIM_D(TURLString_Unlock(url));
		TURLString_Delete(url);
	} else if (err == SLIM_E_NOTFOUND) {
		SLIM_DP(("NPP_New: no url"));
	}
	{
		slim_int wtype, width, worigin, htype, height, horigin;
		APA_GetStyleSize(instance, &wtype, &width, &worigin, &htype, &height, &horigin);
		SLIM_DPW(("width = "));
		switch(wtype) {
		case APA_STYLE_AUTO:	SLIM_DPW(("auto")); break;
		case APA_STYLE_PX:	SLIM_DPW(("%dpx", width)); break;
		case APA_STYLE_PERCENT:	SLIM_DPW(("%d%%", width)); break;
		}
		switch(worigin) {
		case APA_STYLE_ORIGIN_AUTHOR: SLIM_DPW((" author")); break;
		case APA_STYLE_ORIGIN_USER: SLIM_DPW((" user")); break;
		case APA_STYLE_ORIGIN_USERAGENT: SLIM_DPW((" useragent")); break;
		default: SLIM_DPW((" anon")); break;
		}
		SLIM_DPW((", height = "));
		switch(htype) {
		case APA_STYLE_AUTO:	SLIM_DPW(("auto")); break;
		case APA_STYLE_PX:	SLIM_DPW(("%dpx", height)); break;
		case APA_STYLE_PERCENT:	SLIM_DPW(("%d%%", height)); break;
		}
		switch(horigin) {
		case APA_STYLE_ORIGIN_AUTHOR: SLIM_DPW((" author")); break;
		case APA_STYLE_ORIGIN_USER: SLIM_DPW((" user")); break;
		case APA_STYLE_ORIGIN_USERAGENT: SLIM_DPW((" useragent")); break;
		default: SLIM_DPW((" anon")); break;
		}
		SLIM_DP((""));
	}

	/* nf3 compatible window. nf3 dll plugin must call it. */
	/* call it in NPP_New. */
	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);

	return NPERR_NO_ERROR;
}

static NPError
confNPP_Destroy(NPP instance, NPSavedData** save)
{
	TCapabilitiesPData *p;
	p = instance->pdata;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&p->fCapabilitiesMouseDownEventListener);
#endif
	TDOMExt_UnregisterInstance(instance);
	NPN_MemFree(p->fCapabilities);
	NPN_MemFree(p);
	return NPERR_NO_ERROR;
}

static NPError
confNPP_SetWindow(NPP instance, NPWindow* window)
{
	/* non-visual plugins don't need a window */
	return NPERR_NO_ERROR;
}

static NPError
confNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TCapabilitiesPData *p;
	p = instance->pdata;
	p->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
confNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TCapabilitiesPData *p;
	p = instance->pdata;
	p->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

static int32
confNPP_WriteReady(NPP instance, NPStream* stream)
{
	return 65536;
}

static int32
confNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	return len;
}

static void
confNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
{
	void *buffer;
	int32 len;
	buffer = APA_LockStream(instance, stream, &len);
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	APA_UnlockStream(instance, stream);
}

static NPError
confNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError err = NPERR_NO_ERROR;
#ifdef SLIM_CONFIG_DOM
	TNDCObjectInfo object;

    if (variable == NPPVpluginNF3DirectConnect) {
		slim_memset(&object, 0, sizeof(object));
		object.fMethods = 0;
		object.fMethodList = slim_nil;
		object.fProps = 0;
		object.fPropList = slim_nil;
		object.fUserData = (slim_opaque)SLIM_T("object userdata");
		err = APA_RegisterNDCObject(instance, &object);
    } else
#endif
		err = NPERR_GENERIC_ERROR;

    return err;
}

/* register class */

static slim_bool
TNSPlugin_InitializeCapabilitiesClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = confNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeCapabilitiesClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	confNPP_Shutdown();
}

slim_bool
TNSPlugin_RegisterCapabilitiesClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeCapabilitiesClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeCapabilitiesClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = confNPP_New;
	plugin_class.fNPPFuncs.destroy = confNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = confNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = confNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = confNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = confNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = confNPP_WriteReady;
	plugin_class.fNPPFuncs.write = confNPP_Write;
	plugin_class.fNPPFuncs.event = slim_nil;
	plugin_class.fNPPFuncs.getvalue = confNPP_GetValue;

	plugin_class.fName = String_NewCS(SLIM_T("Capabilities plugin name"));
	plugin_class.fDescription = String_NewCS(SLIM_T("Capabilities plugin description"));
	plugin_class.fMIMEType = String_NewCS(SLIM_T("application/oipfCapabilities"));
	plugin_class.fSuffixes = String_NewCS(SLIM_T("capa")); /* delimit by spaces or a comma. */
	plugin_class.fFileOpenName = String_NewCS(SLIM_T("Capabilities plugin file (*.conf)"));
	if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
		&& plugin_class.fSuffixes && plugin_class.fFileOpenName) {
		if (TNSPlugin_RegisterClass(self, &plugin_class))
			return slim_true;
	}
	if (plugin_class.fName)
		TString_Delete(plugin_class.fName);
	if (plugin_class.fDescription)
		TString_Delete(plugin_class.fDescription);
	if (plugin_class.fMIMEType)
		TString_Delete(plugin_class.fMIMEType);
	if (plugin_class.fSuffixes)
		TString_Delete(plugin_class.fSuffixes);
	if (plugin_class.fFileOpenName)
		TString_Delete(plugin_class.fFileOpenName);
	return slim_false;
}
#endif

enum {
	SLIM_OIPFCAPABILITIES_XMLCAPABILITIES
};

static slim_bool
OIPFCapabilities_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMBindClass *bind_class;
	TScriptEngineClass *engine_class;
	TJSValue value;
	TDOMObj obj, prototype;
	TDOMBind *bind;
	TDOMObjClass *obj_class;

	obj = JSObject_New(in_engine, SLIM_JSGC_GEN_TEMPORARY);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	} 
	engine_class = TScriptEngine_Class(in_engine);
	obj_class = TDOMObj_Class(engine_class, in_obj);
	bind = TScriptEngine_GetBind(in_engine);
	bind_class = bind->fClass;
	TDOMObj_SetClass(engine_class, obj, &bind_class->fDOMExtClass[SLIM_DOM_EXT_CAPABILITIES_SEQID]);

	/*
	Usually only the below 2 lines must be changed for any new class
	TDOMValue_SetUserData(&value, (slim_opaque)http_req);
	TDOMObj_SetDOMValue(engine_class, obj, &value)
	
	*/

	/* obj.[[prototype]] = Class.prototype; */
	TJSObject_InvokeGet(in_engine, in_func, engine_class->fFS_prototype, JS_OBJECTGET_FLAG_NONE, &value);
	if (TDOMValue_IsObj(&value)) {
		prototype = TJSValue_Obj(&value);
		TDOMObj_SetPrototype(engine_class, obj, prototype);
	}
	TJSValue_DeleteNTS(&value);
	TScriptEngine_SetReturn_obj(in_engine, obj);
	TDOMObj_GCUnlock(engine_class, obj);
	return slim_true;
}

static void
OIPFCapabilitiesObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
  /* delete internal structure*/
}

static slim_bool
OIPFCapabilitiesPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TCapabilitiesPData *pdata;
	TOIPFCapabilities* owndatastructure;
	slim_char *str = SLIM_T("");
	TDOMObj *xmlDoc = slim_nil;
	slim_int result;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	result = TDOMExt_GetPluginDataFromDomObj(self, in_obj, (slim_opaque *)&pdata);
	if (result == SLIM_E_WOULDBLOCK) {
		return slim_true;;
	}
	owndatastructure = pdata->fCapabilities;

	switch (in_tokenID)
	{
	case SLIM_OIPFCAPABILITIES_XMLCAPABILITIES:		
		HbbTVCapabilities_getCapabilitiesXMLStringPeer(&str);
		if (str != slim_nil && 0 < slim_strlen(str)) {
			result = HbbTVCapabilities_createXMLDocument(self, str, owndatastructure, out_v);
			HbbTVCapabilities_freeXMLStringPeer(str);
			switch (result) {
			case OIPF_CAPABILITIES_CREATEXML_WOULDBLOCK:
				return slim_true;

			case OIPF_CAPABILITIES_CREATEXML_FALSE:
				return slim_false;

			case OIPF_CAPABILITIES_CREATEXML_TRUE:
				break;

			default:
				SLIM_ASSERT(slim_false);
				return slim_false;
			}
		} else {
			TDOMValue_SetNull(out_v);
		}
		break;
	default: 
		SLIM_ASSERT(slim_false);
		break;
	}

	return slim_true;
}

static slim_bool
OIPFCapabilitiesPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	switch (in_tokenID) {
	case SLIM_OIPFCAPABILITIES_XMLCAPABILITIES:
		break;
	default: 
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}

static void
DOMBind_OIPFCapabilitiesClass_Init(TDOMObjClass *in_class)
{
}

static void
OIPFCapabilitiesPrototype_hasCapability(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount = 0;
	TJSValue v;
	slim_bool result;
	TJSString jsstringParam;
	slim_bool capabilityFlag = slim_false;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}	
	
	/*String capability*/
	TDOMArgs_GetItem(in_argv, 0, &v);
	if (!TDOMValue_IsDOMString(&v)) {
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	jsstringParam = TDOMValue_GetDOMString(&v);
	
	result = HbbTVCapabilities_HasCapabilityCheckPeer(TJSString_Lock(jsstringParam));
	TScriptEngine_SetReturn_boolean(in_engine, result);
	TJSString_Unlock(jsstringParam);
}

SLIM_ROM TDOMExtAttribute cDOMExtOIPFCapabilitiesAttributes[] = {
	/* readonly Document xmlCapabilities */
	{ SLIM_OIPFCAPABILITIES_XMLCAPABILITIES, SLIM_T("xmlCapabilities"),	15,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_OBJECT, 0}
};

SLIM_ROM TDOMExtMethod cDOMExtOIPFCapabilitiesMethods[] = {
	/* Boolean hasCapability( String profileName ) */
	{ SLIM_T("hasCapability"), 13, OIPFCapabilitiesPrototype_hasCapability, 1}
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFCapabilitiesClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_CAPABILITIES, /* fClassID */
	SLIM_T("Capabilities"), /* fClassName */
	12, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME, /* fClassType */
	{
		{ SLIM_T("application/oipfCapabilities") },
		{ SLIM_T("ac") },
		{ SLIM_T("capabilities file (*.ac)") },
		1
    } /* fMIMETypeList */, 
	TNSPlugin_RegisterCapabilitiesClass, /* fPluginRegistrar */
	DOMBind_OIPFCapabilitiesClass_Init, /* fInitializer */
	cDOMExtOIPFCapabilitiesMethods, /* fMethods */
	sizeof(cDOMExtOIPFCapabilitiesMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFCapabilitiesAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFCapabilitiesAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFCapabilitiesPrototype_Get, /* fAttributesGetter */
	OIPFCapabilitiesPrototype_Set, /* fAttributesSetter */
	OIPFCapabilities_New, /* fConstructor */
	OIPFCapabilitiesObj_Finalize, /* fDestructor */
	slim_nil, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
