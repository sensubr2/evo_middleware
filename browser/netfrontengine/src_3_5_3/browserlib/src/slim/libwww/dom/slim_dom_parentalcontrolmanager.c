/*
	slim_dom_ParentalControlManager.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_USE_HBBTV

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"

#include <slim/libwww.h>
#include <slim/www/npglue.h>

/* ParentalControlManager plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

static NPError
pcmNPP_Initialize(void)
{
	return NPERR_NO_ERROR;
}

static void
pcmNPP_Shutdown(void)
{
}

static NPError
pcmNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TParentalControlManagerPData *pdata;
	TURLString url;
	slim_int charset, err;

	TDOMExt_RegisterInstance(instance, OipfInstanceParentalControlManager);
	instance->pdata = NPN_MemAlloc(sizeof(TParentalControlManagerPData));
	if (!instance->pdata)
		return NPERR_OUT_OF_MEMORY_ERROR;

	pdata = (TParentalControlManagerPData*)instance->pdata;
	pdata->fMIMEType = pluginType;
	pdata->fMessage = SLIM_T("");
	pdata->fNPWindow = slim_nil;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pdata->fParentalControlManagerMouseDownEventListener, argc, argn, argv, SLIM_T("onvideobroadcastmousedown"), 25);
#endif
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
pcmNPP_Destroy(NPP instance, NPSavedData** save)
{
	TParentalControlManagerPData *p;
	p = instance->pdata;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&p->fParentalControlManagerMouseDownEventListener);
#endif
	TDOMExt_UnregisterInstance(instance);
	NPN_MemFree(p);
	return NPERR_NO_ERROR;
}

static NPError
pcmNPP_SetWindow(NPP instance, NPWindow* window)
{
	/* non-visual plugins don't need a window */
	return NPERR_NO_ERROR;
}

static NPError
pcmNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TParentalControlManagerPData *p;
	p = instance->pdata;
	p->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
pcmNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TParentalControlManagerPData *p;
	p = instance->pdata;
	p->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

static int32
pcmNPP_WriteReady(NPP instance, NPStream* stream)
{
	return 65536;
}

static int32
pcmNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	return len;
}

static void
pcmNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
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
pcmNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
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
TNSPlugin_InitializeParentalControlManagerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = pcmNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeParentalControlManagerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	pcmNPP_Shutdown();
}

slim_bool
TNSPlugin_RegisterParentalControlManagerClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeParentalControlManagerClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeParentalControlManagerClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = pcmNPP_New;
	plugin_class.fNPPFuncs.destroy = pcmNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = pcmNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = pcmNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = pcmNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = pcmNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = pcmNPP_WriteReady;
	plugin_class.fNPPFuncs.write = pcmNPP_Write;
	plugin_class.fNPPFuncs.event = slim_nil;
	plugin_class.fNPPFuncs.getvalue = pcmNPP_GetValue;

	plugin_class.fName = String_NewCS(SLIM_T("ParentalControlManager plugin name"));
	plugin_class.fDescription = String_NewCS(SLIM_T("ParentalControlManager plugin description"));
	plugin_class.fMIMEType = String_NewCS(SLIM_T("application/oipfParentalControlManager"));
	plugin_class.fSuffixes = String_NewCS(SLIM_T("pcm")); /* delimit by spaces or a comma. */
	plugin_class.fFileOpenName = String_NewCS(SLIM_T("ParentalControlManager plugin file (*.pcm)"));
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
	SLIM_OIPFPARENTALCONTROLMANAGER_PARENTALRATINGSCHEMES = 0
};

slim_int
TDOMObj_GetPluginInstance(TScriptEngine in_engine, TDOMObj self, TNSPlugin **out_plugin, slim_pix *out_pix);

static void
OIPFParentalControlManagerPrototype_setParentalControlStatus(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TNSPluginInfo info;
	TNSPlugin *plugin;
	slim_int err;
	slim_pix plugin_instance_pix;
	
	err = TDOMObj_GetPluginInstance(in_engine, in_obj, &plugin, &plugin_instance_pix);
	TNSPlugin_LockInfo(plugin, plugin_instance_pix, slim_nil, &info);/*info->fNPP*/
	TNSPlugin_UnlockInfo(plugin, plugin_instance_pix, slim_nil, &info);
	
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFParentalControlManagerPrototype_getParentalControlStatus(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}

	TScriptEngine_SetReturn_boolean(in_engine, slim_false);
}

static void
OIPFParentalControlManagerPrototype_getBlockUnrated(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_bool               bBlock = slim_false;
	TOIPFInstanceID   instanceID;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}

	if (SLIM_E_OK == TDOMExt_GetOIPFInstanceID(in_engine,in_obj,&instanceID))
	{
		bBlock = OIPFConfiguration_GetBlockUnratedPeer(slim_nil,&instanceID);
		TScriptEngine_SetReturn_boolean(in_engine, bBlock);
	}
	else
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_VALIDATION_ERR);
	
}

static slim_bool
OIPFParentalControlManager_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMBindClass *bind_class;
	TScriptEngineClass *engine_class;
	TJSValue value;
	TDOMObj obj, prototype;
	TDOMBind *bind;
	TDOMObjClass *obj_class;

	obj = JSObject_New(in_engine, SLIM_JSGC_GEN_TEMPORARY);
	if(!obj) {
		return slim_false;
	}

	engine_class = TScriptEngine_Class(in_engine);
	obj_class = TDOMObj_Class(engine_class, in_obj);
	bind = TScriptEngine_GetBind(in_engine);
	bind_class = bind->fClass;
	TDOMObj_SetClass(engine_class, obj, &bind_class->fDOMExtClass[SLIM_DOM_EXT_VIDEOBROADCAST_SEQID]);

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
OIPFParentalControlManagerObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
}

static slim_bool
OIPFParentalControlManagerPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	switch(in_tokenID)
	{
	case SLIM_OIPFPARENTALCONTROLMANAGER_PARENTALRATINGSCHEMES:
		{
			TDOMObj obj = slim_nil;
			obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_PARENTALRATINGSCHEMECOLLECTION_SEQID, slim_nil,in_obj,slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);
			if (!obj) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			TDOMValue_SetObj(out_v, engine_class, obj);
		}	
		break;
	}
	return slim_true;
}

static slim_bool
OIPFParentalControlManagerPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* empty, because class has no mutable properties */
	return slim_true;
}

static void
DOMBind_OIPFParentalControlManagerClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtAttribute cDOMExtOIPFParentalControlManagerAttributes[] = {
	{ SLIM_OIPFPARENTALCONTROLMANAGER_PARENTALRATINGSCHEMES, SLIM_T("parentalRatingSchemes"), 21,
		SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_OBJECT, 0}
};

SLIM_ROM TDOMExtMethod cDOMExtOIPFParentalControlManagerMethods[] = {
	{ SLIM_T("setParentalControlStatus"), 24, 
		OIPFParentalControlManagerPrototype_setParentalControlStatus,2},
	{ SLIM_T("getParentalControlStatus"), 24,
		OIPFParentalControlManagerPrototype_getParentalControlStatus,0},

	{ SLIM_T("getBlockUnrated"),15,
	   OIPFParentalControlManagerPrototype_getBlockUnrated,0}
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFParentalControlManagerClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALCONTROLMANAGER,
	SLIM_T("parentalControlManager"),	
	22,
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME,
	{
		{ SLIM_T("application/oipfParentalControlManager") },
		{ SLIM_T("pc") },
		{ SLIM_T("parental control manager file (*.pc*)") },
		1

	} /* fMIMETypeList */,
	TNSPlugin_RegisterParentalControlManagerClass,
	DOMBind_OIPFParentalControlManagerClass_Init,
	cDOMExtOIPFParentalControlManagerMethods,
	sizeof(cDOMExtOIPFParentalControlManagerMethods)/sizeof(TDOMExtMethod),
	cDOMExtOIPFParentalControlManagerAttributes,
	sizeof(cDOMExtOIPFParentalControlManagerAttributes)/sizeof(TDOMExtAttribute),
	OIPFParentalControlManagerPrototype_Get,
	OIPFParentalControlManagerPrototype_Set,
	OIPFParentalControlManager_New,
	OIPFParentalControlManagerObj_Finalize,
	slim_nil, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
