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

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"
#include <slim/hbbtv/oipfpeer.h>
#include <slim/hbbtv/oipf_application_manager.h>
#include <libwww/dom/private/oipf_application_manager_private.h>

#include <slim/libwww.h>
#include <slim/www/npglue.h>

#ifdef SLIM_CONFIG_USE_HBBTV

/* ApplicationManager plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

static NPError
amNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TApplicationManagerPluginData *pluginData;
	TNSPlugin_Instance *plugin_instance;
	TPageDepot* depot;
	slim_pix outline_pix, outpix;
	TPageEmbed *page_embed;
	slim_handle regobj;
	TBrowserPane* pane;
	TPageOutline* outline;
	TDOMExt_ObjectHolder holder;
    TApplicationManagerObjectValue* pluginJSData;

	pane = NPN_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	outline = TBrowserPane_PageOutline(pane);

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	page_embed = TPageDepot_LocateItem(depot, plugin_instance->fPageEmbedPix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, plugin_instance->fPageEmbedPix);

	instance->pdata = NPN_MemAlloc(sizeof(TApplicationManagerPluginData));
	if (!instance->pdata)
		return NPERR_OUT_OF_MEMORY_ERROR;

	regobj = TDOMExtObjectHolder_FindObjectValue(holder, outline_pix, outline, &outpix);
	if (!regobj)
	{
		regobj = slim_handle_alloc(sizeof(TApplicationManagerObjectValue));
        pluginJSData = slim_handle_lock(regobj);

		TDOMExt_RegisterInstance(&pluginJSData->oipfInstanceID, (slim_opaque)regobj, OipfInstanceApplicationManager);

        /* Handles needed by events */
		pluginJSData->fEditor = slim_nil;
		pluginJSData->fElementPix = slim_nil;

        slim_handle_unlock(regobj);
	}
    pluginJSData = slim_handle_lock(regobj);
    pluginJSData->fPageEmbedPix = plugin_instance->fPageEmbedPix;
    pluginJSData->fBrowserPane = pane;
    pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pane);
    slim_handle_unlock(regobj);
	TDOMExtObjectHolder_RegisterObjectValueByNPP(holder, outpix, outline_pix, outline, instance, regobj);

	pluginData = (TApplicationManagerPluginData*)instance->pdata;
	pluginData->fPluginJSData = regobj;
	pluginData->fMIMEType = pluginType;
	pluginData->fMessage = SLIM_T("");
	pluginData->fNPWindow = slim_nil;

	/* nf3 compatible window. nf3 dll plugin must call it. */
	/* call it in NPP_New. */
	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)FALSE);

	SLIM_DP(("[WOJTEK] amNPP_New(): New Application Manager plugin"));
	return NPERR_NO_ERROR;
}

static NPError
amNPP_Destroy(NPP instance, NPSavedData** save)
{
	TApplicationManagerPluginData *p;
	TBrowserPane* pane;
	TDOMExt_ObjectHolder holder;
	slim_bool unregister;
	pane = NPN_BrowserPane(instance);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	p = instance->pdata;

	unregister = TDOMExtObjectHolder_UnregisterObjectValueByNPP(holder, instance, p->fPluginJSData);
	if (unregister)
	{
		TApplicationManagerObjectValue* pluginjsdata;
		pluginjsdata = slim_handle_lock(p->fPluginJSData);
		TDOMExt_UnregisterInstance(&pluginjsdata->oipfInstanceID);
		slim_handle_unlock(p->fPluginJSData);
		slim_handle_free(p->fPluginJSData);
	}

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
	TApplicationManagerPluginData *p;
	p = instance->pdata;
	p->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
amNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TApplicationManagerPluginData *p;
	p = instance->pdata;
	p->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

/* register class */

static slim_bool
TNSPlugin_InitializeApplicationManagerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = hbbtvNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeApplicationManagerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	hbbtvNPP_Shutdown();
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
	plugin_class.fNPPFuncs.asfile = hbbtvNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = hbbtvNPP_WriteReady;
	plugin_class.fNPPFuncs.write = hbbtvNPP_Write;
	plugin_class.fNPPFuncs.event = slim_nil;
	plugin_class.fNPPFuncs.getvalue = hbbtvNPP_GetValue;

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

static void
OIPFApplicationManagerPrototype_createApplicationManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}

slim_bool
OIPFApplication_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void
OIPFApplicationManagerPrototype_getOwnerApplication(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	slim_int iftype;
	TDOMValue v;
	slim_bool isdomobj;
	TDOMObj retObj = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	if (TDOMArgs_Length(in_argv) != 1)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	TDOMArgs_GetItem(in_argv, 0, &v);
	 if (!TDOMValue_IsObj(&v)) {
/*MARCIN		 TScriptEngine_SetEvalError(in_engine);*/
		 TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	if (SLIM_E_OK != TDOMArgs_GetDOMObj(in_argv,0,&obj))
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_VALIDATION_ERR);
		return;
	}

	isdomobj = TDOMObj_IsDOMObj(engine_class, obj);
	if (isdomobj)
		iftype = TDOMObj_GetInterface(engine_class,obj);
	if (isdomobj && (iftype == SLIM_DOM1_IF_HTMLDocument))
	{
		TBrowserPane *doc_pane;
		TOIPFAppMgr appmgr;
		TDOMBind* bind;
		bind = TScriptEngine_GetBind(in_engine);
		doc_pane = bind->fSelfPane;
		if (doc_pane)
		{
			TString applicationid;
			slim_char* sappid;
			appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(in_obj, in_engine, engine_class, slim_nil);
			applicationid = TOIPFApplicationManager_GetOwnerApplicationID(appmgr,doc_pane);

			sappid = TString_Lock(applicationid);
			SLIM_DP(("OIPFApplicationManagerPrototype_getOwnerApplication: %s, BP: %x, BW: %x", sappid, doc_pane, doc_pane->fBrowserWindow));
			retObj = TOIPFApplicationManager_IsApplicationMapped(appmgr, engine_class, doc_pane,sappid);
			TString_Unlock(applicationid);

			if (retObj == slim_nil)
			{
				retObj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_Application, slim_nil,in_obj,(slim_opaque)doc_pane,SLIM_DOMEXT_CREATIONREASON_APPLICATIONMANAGER_GETOWNERAPPLICATION);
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
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	if (retObj)
		TScriptEngine_SetReturn_obj(in_engine, retObj);
	else
		TScriptEngine_SetReturn_null(in_engine);
}

void
OIPFApplicationManagerPrototype_getChildApplications(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
#if 0 /* getChildApplication is not supported at the moment, must be implemented when needed */
	TDOMObj obj;
	TScriptEngineClass *engine_class;
	TDOMValue v;
	TDOMObj retObj = slim_nil;
	TJSObjectClass* objclass;
	engine_class = TScriptEngine_Class(in_engine);
	if (TDOMArgs_Length(in_argv) != 1)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	TDOMArgs_GetItem(in_argv, 0, &v);
	if (!TDOMValue_IsObj(&v)) {
/*MARCIN		TScriptEngine_SetEvalError(in_engine);*/
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}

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
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	if (retObj)
		TScriptEngine_SetReturn_obj(in_engine, retObj);
	else
		TScriptEngine_SetReturn_null(in_engine);
#endif
}

static slim_bool
OIPFApplicationManager_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
/*	TDOMBindClass *bind_class;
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

	TJSObject_InvokeGet(in_engine, in_func, engine_class->fFS_prototype, JS_OBJECTGET_FLAG_NONE, &value);
	if (TDOMValue_IsObj(&value)) {
		prototype = TJSValue_Obj(&value);
		TDOMObj_SetPrototype(engine_class, obj, prototype);
	}
	TJSValue_DeleteNTS(&value);
	TScriptEngine_SetReturn_obj(in_engine, obj);
	TDOMObj_GCUnlock(engine_class, obj);
*/	return slim_true;
}

void
OIPFApplicationManagerPrototype_gc(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	if (TDOMArgs_Length(in_argv) != 0)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	TScriptEngine_SetReturn_null(in_engine);
}

static void
OIPFApplicationManagerObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	slim_handle hndl;

	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	if (hndl)
	{
		slim_bool unregister;
		TDOMExt_ObjectHolder holder;
		holder = TDOMExt_GetObjectHolderByScriptEngineClass(in_engine_class);
		unregister = TDOMExtObjectHolder_UnregisterObjectValueByDomObj(holder, in_obj, hndl);
		if (unregister)
		{
			TApplicationManagerObjectValue* pluginjsdata;
			pluginjsdata = slim_handle_lock(hndl);
			TDOMExt_UnregisterInstance(&pluginjsdata->oipfInstanceID);
			slim_handle_unlock(hndl);
			slim_handle_free(hndl);
		}
	}
	TDOMObj_SetObjectValue(in_engine_class, in_obj, slim_nil);

}

slim_bool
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
OIPFApplicationManagerObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	TDOMExt_ObjectHolder holder;
	slim_pix outline_pix, outpix;
	slim_handle regobj;
	TPageOutline* outline;

	outline_pix = (slim_pix)in_ctor_ctx;
	outline = (TPageOutline*)in_ctor_param;
	holder = TDOMExt_GetObjectHolderByScriptEngineClass(engine_class);
	regobj = TDOMExtObjectHolder_FindObjectValue(holder, outline_pix, outline, &outpix);
	if (!regobj)
	{
		TApplicationManagerObjectValue* pluginJSData;
		slim_opaque pluginPData = slim_nil;

		regobj = slim_handle_alloc(sizeof(TApplicationManagerObjectValue));
        pluginJSData = slim_handle_lock(regobj);

		TDOMExt_RegisterInstance(&pluginJSData->oipfInstanceID, (slim_opaque)regobj, OipfInstanceApplicationManager);

        /* Handles needed by events */
        TDOMObj_GetPane(engine_class, in_obj, &pluginJSData->fBrowserPane);
		TDOMObj_GetElementPix2(self, in_obj, &pluginJSData->fEditor, &pluginJSData->fElementPix);
        pluginJSData->fPageEmbedPix = slim_nil;
        pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pluginJSData->fBrowserPane);

        slim_handle_unlock(regobj);
	}
	TDOMExtObjectHolder_RegisterObjectValueByDomObj(holder, outpix, outline_pix, outline, in_obj, regobj);
	TDOMObj_SetObjectValue(engine_class, in_obj, regobj);

	SLIM_DP(("[WOJTEK] OIPFApplicationManagerObj_Creator(): New Application Manager JS Object"));
}

static void
DOMBind_OIPFApplicationManagerClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationManagerClass =
{
	SLIM_DOM1_IF_ApplicationManager,
	SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATIONMANAGER, /* fClassID */
	SLIM_T("application/oipfApplicationManager"), /* fClassName */
	34, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME, /* fClassType */
	{ { SLIM_T("application/oipfApplicationManager") },
	  { SLIM_T("am") },
	  { SLIM_T("App Mgr File (*.am)") },
	  1
	} /* fMIMETypeList */,
	TNSPlugin_RegisterApplicationManagerClass, /* fPluginRegistrar */
	DOMBind_OIPFApplicationManagerClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFApplicationManagerPrototype_Get, /* fAttributeGetter */
	OIPFApplicationManagerPrototype_Set, /* fAttributeSetter */
	OIPFApplicationManager_New, /* fConstructor */
	OIPFApplicationManagerObj_Finalize, /* fDestructor */
	OIPFApplicationManagerObj_Creator, /* fCreator */
	slim_nil,   /* fArrayNotion */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
