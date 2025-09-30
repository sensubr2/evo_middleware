/*
	slim_dom_applicationManager.c
	Copyright(c) 2005-2010 ACCESS CO., LTD.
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
#include <slim/hbbtv/oipfpeer.h>
#include <slim/hbbtv/oipf_application_manager.h>
#include <libwww/dom/private/oipf_application_manager_private.h>

#include <slim/libwww.h>
#include <slim/www/npglue.h>


/* ApplicationManager plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

/*struct TApplicationManagerPData_ {
	NPWindow *fNPWindow;
	slim_int fX;
	slim_int fY;
	NPMIMEType fMIMEType;
	NPStream *fStream;
	slim_char *fMessage;
	TOIPFInstanceID oipfInstanceID;
};
typedef struct TApplicationManagerPData_ TApplicationManagerPData;*/

static NPError
amNPP_Initialize(void)
{
	return NPERR_NO_ERROR;
}

static void
amNPP_Shutdown(void)
{
}

static NPError
amNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TApplicationManagerPData *pdata;
	TURLString url;
	slim_int charset, err;

	instance->pdata = NPN_MemAlloc(sizeof(TApplicationManagerPData));
	if (!instance->pdata)
		return NPERR_OUT_OF_MEMORY_ERROR;

	pdata = (TApplicationManagerPData*)instance->pdata;
	pdata->fMIMEType = pluginType;
	pdata->fMessage = SLIM_T("");
	pdata->fNPWindow = slim_nil;

	TDOMExt_RegisterInstance(instance, OipfInstanceApplicationManager);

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
	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)FALSE);

	return NPERR_NO_ERROR;
}

static NPError
amNPP_Destroy(NPP instance, NPSavedData** save)
{
	TApplicationManagerPData *p;
	p = instance->pdata;
	
	TDOMExt_UnregisterInstance(instance);

	NPN_MemFree(p);
	return NPERR_NO_ERROR;
}

static NPError
amNPP_SetWindow(NPP instance, NPWindow* window)
{
	/* non-visual plugins don't need a window */
	return NPERR_NO_ERROR;
}

static NPError
amNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TApplicationManagerPData *p;
	p = instance->pdata;
	p->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
amNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TApplicationManagerPData *p;
	p = instance->pdata;
	p->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

static int32
amNPP_WriteReady(NPP instance, NPStream* stream)
{
	return 65536;
}

static int32
amNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	return len;
}

static void
amNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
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
amNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError err = NPERR_NO_ERROR;
#ifdef SLIM_CONFIG_DOM
	TNDCObjectInfo object;

    if (variable == NPPVpluginNF3DirectConnect) {
		slim_memset(&object, 0, sizeof(object));
		object.fMethods = 0;
		object.fMethodList = 0;
		object.fProps = 0;
		object.fPropList = 0;
		object.fUserData = (slim_opaque)SLIM_T("object userdata");
		err = APA_RegisterNDCObject(instance, &object);
    } else
#endif
		err = NPERR_GENERIC_ERROR;

    return err;
}

/* register class */

static slim_bool
TNSPlugin_InitializeApplicationManagerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = amNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeApplicationManagerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	amNPP_Shutdown();
}

slim_bool
TNSPlugin_RegisterApplicationManagerClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeApplicationManagerClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeApplicationManagerClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = amNPP_New;
	plugin_class.fNPPFuncs.destroy = amNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = amNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = amNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = amNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = amNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = amNPP_WriteReady;
	plugin_class.fNPPFuncs.write = amNPP_Write;
	plugin_class.fNPPFuncs.event = slim_nil;
	plugin_class.fNPPFuncs.getvalue = amNPP_GetValue;

	plugin_class.fName = String_NewCS(SLIM_T("ApplicationManager plugin name"));
	plugin_class.fDescription = String_NewCS(SLIM_T("ApplicationManager plugin description"));
	plugin_class.fMIMEType = String_NewCS(SLIM_T("application/oipfApplicationManager"));
	plugin_class.fSuffixes = String_NewCS(SLIM_T("amg")); /* delimit by spaces or a comma. */
	plugin_class.fFileOpenName = String_NewCS(SLIM_T("ApplicationManager plugin file (*.amg)"));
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
	SLIM_OIPFAPPLICATIONMANAGER_PROPERTY1 = 0,
	SLIM_OIPFAPPLICATIONMANAGER_CONSTANT1	
};

slim_int
TDOMObj_GetPluginInstance(TScriptEngine in_engine, TDOMObj self, TNSPlugin **out_plugin, slim_pix *out_pix);

static void
OIPFApplicationManagerPrototype_createApplicationManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}

slim_bool
OIPFApplication_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

static void
OIPFApplicationManagerPrototype_getOwnerApplication(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	slim_int iftype;
	TDOMValue v;
	slim_bool isdomobj;
	TDOMObj retObj = slim_nil;
	slim_int err;
	TApplicationManagerPData *pData = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	if (TDOMArgs_Length(in_argv) != 1)
	{
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	TDOMArgs_GetItem(in_argv, 0, &v);
	 if (!TDOMValue_IsObj(&v)) {
		 TScriptEngine_SetEvalError(in_engine);
		 TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	if (SLIM_E_OK != TDOMArgs_GetDOMObj(in_argv,0,&obj))
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_VALIDATION_ERR);
		return;
	}

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	isdomobj = TDOMObj_IsDOMObj(engine_class, obj);
	if (isdomobj)
		iftype = TDOMObj_GetInterface(engine_class,obj);
	if (isdomobj && (iftype == SLIM_DOM1_IF_HTMLDocument))
	{
		TBrowserPane *doc_pane;
		TNetDoc *netdoc;
		TOIPFAppMgr appmgr;
		TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc);
		SLIM_ASSERT(netdoc != slim_nil);
		doc_pane = TNetDoc_BrowserPane(netdoc);
		if (doc_pane != slim_nil) 
		{
			TString applicationid;
			slim_char* sappid;
			appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(in_obj, in_engine, engine_class, slim_nil);
			applicationid = TOIPFApplicationManager_GetOwnerApplicationID(appmgr,doc_pane);
			
			sappid = TString_Lock(applicationid);
			if (!(slim_strcmp(sappid,SLIM_T("apid: 0000"))))
			{
				TString_Unlock(applicationid);
				TScriptEngine_SetReturn_null(in_engine);
				return;
			}
			SLIM_DP(("OIPFApplicationManagerPrototype_getOwnerApplication: %s, BP: %x, BW: %x", sappid, doc_pane, doc_pane->fBrowserWindow));
			retObj = TOIPFApplicationManager_IsApplicationMapped(appmgr, engine_class, doc_pane,sappid);
			TString_Unlock(applicationid);

			if (retObj == slim_nil)
			{
				retObj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM_EXT_APPLICATION_SEQID, slim_nil,in_obj,(slim_opaque)doc_pane,SLIM_DOMEXT_CREATIONREASON_APPLICATIONMANAGER_GETOWNERAPPLICATION);
				if (!retObj)
				{
					TScriptEngine_SetMemoryError(in_engine);
	/*				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_ACCESS_ERR);*/
					return;
				}			
			}
		}
	}
	else
	{
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	if (retObj)
		TScriptEngine_SetReturn_obj(in_engine, retObj);
	else
		TScriptEngine_SetReturn_null(in_engine);
}

static void
OIPFApplicationManagerPrototype_getChildApplications(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	TDOMValue v;
	TDOMObj retObj = slim_nil;
	slim_int err;
	TApplicationManagerPData *pData = slim_nil;
	TJSObjectClass* objclass;
	engine_class = TScriptEngine_Class(in_engine);
	if (TDOMArgs_Length(in_argv) != 1)
	{
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	TDOMArgs_GetItem(in_argv, 0, &v);
	if (!TDOMValue_IsObj(&v)) {
		TScriptEngine_SetEvalError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	
/*	if (SLIM_E_OK != TDOMArgs_GetDOMObj(in_argv,0,&obj))
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_VALIDATION_ERR);
		return;
	}*/
	obj = TDOMValue_GetObj(&v);
	objclass = TDOMObj_Class(engine_class,obj);
	if (objclass->fID == SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION)
	{
		retObj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM_EXT_APPLICATIONCOLLECTION_SEQID, slim_nil,in_obj,(slim_opaque)obj,SLIM_DOMEXT_CREATIONREASON_APPLICATIONMANAGER_GETCHILDAPPLICATIONS);
		if (!retObj)
			return;
	}
	else
	{
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	if (retObj)
		TScriptEngine_SetReturn_obj(in_engine, retObj);
	else
		TScriptEngine_SetReturn_null(in_engine);
}

static slim_bool
OIPFApplicationManager_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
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
	TDOMObj_SetClass(engine_class, obj, &bind_class->fDOMExtClass[SLIM_DOM_EXT_APPLICATIONMANAGER_SEQID]);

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
OIPFApplicationManagerPrototype_gc(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	if (TDOMArgs_Length(in_argv) != 0)
	{
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	TScriptEngine_SetReturn_null(in_engine);
}

static void
OIPFApplicationManagerObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
}

static slim_bool
OIPFApplicationManagerPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	return slim_true;
}

static slim_bool
OIPFApplicationManagerPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	return slim_true;
}

static void
DOMBind_OIPFApplicationManagerClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtAttribute cDOMExtOIPFApplicationManagerAttributes[] = { 0 };

SLIM_ROM TDOMExtMethod cDOMExtOIPFApplicationManagerMethods[] = {
 	{ SLIM_T("getOwnerApplication"),
 	19,
 	OIPFApplicationManagerPrototype_getOwnerApplication,
 	1}/*,
	{ SLIM_T("getChildApplications"),
	20,
	OIPFApplicationManagerPrototype_getChildApplications,
 	1},
	{ SLIM_T("gc"),
	2,
	OIPFApplicationManagerPrototype_gc,
 	0},*/

};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationManagerClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATIONMANAGER, /* fClassID */
	SLIM_T("appmgr"), /* fClassName */
	6, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME, /* fClassType */
	{ { SLIM_T("application/oipfApplicationManager") }, 
	  { SLIM_T("am") },
	  { SLIM_T("App Mgr File (*.am)") },
	  1
	} /* fMIMETypeList */,
	TNSPlugin_RegisterApplicationManagerClass, /* fPluginRegistrar */
	DOMBind_OIPFApplicationManagerClass_Init, /* fInitializer */
	cDOMExtOIPFApplicationManagerMethods, /* fMethods */
	sizeof(cDOMExtOIPFApplicationManagerMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFApplicationManagerAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFApplicationManagerAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFApplicationManagerPrototype_Get, /* fAttributeGetter */
	OIPFApplicationManagerPrototype_Set, /* fAttributeSetter */
	OIPFApplicationManager_New, /* fConstructor */
	OIPFApplicationManagerObj_Finalize, /* fDestructor */
	slim_nil, /* fCreator */
	slim_nil,   /* fArrayNotion */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
