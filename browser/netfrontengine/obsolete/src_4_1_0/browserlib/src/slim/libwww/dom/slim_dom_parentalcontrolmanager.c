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

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"

#include <slim/libwww.h>
#include <slim/www/npglue.h>

#ifdef SLIM_CONFIG_USE_HBBTV

/* ParentalControlManager plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

static NPError
pcmNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TParentalControlManagerPluginData *pluginData;
	TNSPlugin_Instance *plugin_instance;
	TPageDepot* depot;
	slim_pix outline_pix, outpix;
	TPageEmbed *page_embed;
	slim_handle regobj;
	TBrowserPane* pane;
	TPageOutline* outline;
	TDOMExt_ObjectHolder holder;
	TParentalControlManagerObjectValue* pluginJSData;

	pane = NPN_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	outline = TBrowserPane_PageOutline(pane);

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	page_embed = TPageDepot_LocateItem(depot, plugin_instance->fPageEmbedPix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, plugin_instance->fPageEmbedPix);

	instance->pdata = NPN_MemAlloc(sizeof(TParentalControlManagerPluginData));
	if (!instance->pdata) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}

	regobj = TDOMExtObjectHolder_FindObjectValue(holder, outline_pix, outline, &outpix);
	if (!regobj)
	{
		regobj = slim_handle_alloc(sizeof(TParentalControlManagerObjectValue));
		pluginJSData = slim_handle_lock(regobj);

        /* Handles needed by events */
		pluginJSData->fEditor = slim_nil;
		pluginJSData->fElementPix = slim_nil;

		TDOMExt_RegisterInstance(&pluginJSData->oipfInstanceID, (slim_opaque)regobj, OipfInstanceParentalControlManager);
		slim_handle_unlock(regobj);
	}
    pluginJSData = slim_handle_lock(regobj);
    pluginJSData->fPageEmbedPix = plugin_instance->fPageEmbedPix;
    pluginJSData->fBrowserPane = pane;
    pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pane);
	slim_handle_unlock(regobj);
	TDOMExtObjectHolder_RegisterObjectValueByNPP(holder, outpix, outline_pix, outline, instance, regobj);

	pluginData = (TParentalControlManagerPluginData*)instance->pdata;
	pluginData->fPluginJSData = regobj;
	pluginData->fMIMEType = pluginType;
	pluginData->fMessage = SLIM_T("");
	pluginData->fNPWindow = slim_nil;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pluginData->fParentalControlManagerMouseDownEventListener, argc, argn, argv, SLIM_T("onvideobroadcastmousedown"), 25);
#endif

	/* nf3 compatible window. nf3 dll plugin must call it. */
	/* call it in NPP_New. */
	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);

	return NPERR_NO_ERROR;
}

static NPError
pcmNPP_Destroy(NPP instance, NPSavedData** save)
{
	TParentalControlManagerPluginData *pluginData;
	TBrowserPane* pane;
	TDOMExt_ObjectHolder holder;
	slim_bool unregister;
	pane = NPN_BrowserPane(instance);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	pluginData = instance->pdata;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&pluginData->fParentalControlManagerMouseDownEventListener);
#endif
	unregister = TDOMExtObjectHolder_UnregisterObjectValueByNPP(holder, instance, pluginData->fPluginJSData);
	if (unregister)
	{
		TParentalControlManagerObjectValue* pluginjsdata;
		pluginjsdata = slim_handle_lock(pluginData->fPluginJSData);
		TDOMExt_UnregisterInstance(&pluginjsdata->oipfInstanceID);
		slim_handle_unlock(pluginData->fPluginJSData);
		slim_handle_free(pluginData->fPluginJSData);
	}

	NPN_MemFree(pluginData);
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
	TParentalControlManagerPluginData *pluginData;
	pluginData = instance->pdata;
	pluginData->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
pcmNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TParentalControlManagerPluginData *pluginData;
	pluginData = instance->pdata;
	pluginData->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

/* register class */

static slim_bool
TNSPlugin_InitializeParentalControlManagerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = hbbtvNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeParentalControlManagerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	hbbtvNPP_Shutdown();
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
	plugin_class.fNPPFuncs.asfile = hbbtvNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = hbbtvNPP_WriteReady;
	plugin_class.fNPPFuncs.write = hbbtvNPP_Write;
	plugin_class.fNPPFuncs.event = slim_nil;
	plugin_class.fNPPFuncs.getvalue = hbbtvNPP_GetValue;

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

static void
OIPFParentalControlManagerPrototype_setParentalControlStatus(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
   /* No variable to assign nor action to perform. */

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

void
OIPFParentalControlManagerPrototype_getBlockUnrated(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_bool bBlock = slim_false;
    slim_handle handleJSData;
    TParentalControlManagerObjectValue* pluginJSData = slim_nil;
	TScriptEngineClass *engine_class = slim_nil;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}

    engine_class = TScriptEngine_Class(in_engine);
	handleJSData = TDOMObj_GetObjectValue(engine_class, in_obj);
	pluginJSData = (TParentalControlManagerObjectValue*)slim_handle_lock(handleJSData);

    if (pluginJSData == slim_nil) {
        slim_handle_unlock(handleJSData);
        TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_VALIDATION_ERR);
        return;
    }

	bBlock = OIPFConfiguration_GetBlockUnratedPeer(slim_nil, &pluginJSData->oipfInstanceID);
    slim_handle_unlock(handleJSData);
	TScriptEngine_SetReturn_boolean(in_engine, bBlock);
}

static slim_bool
OIPFParentalControlManager_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
/*	TDOMBindClass *bind_class;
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

static void
OIPFParentalControlManagerObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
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
			TParentalControlManagerObjectValue* pluginjsdata;
			pluginjsdata = slim_handle_lock(hndl);
			TDOMExt_UnregisterInstance(&pluginjsdata->oipfInstanceID);
			slim_handle_unlock(hndl);
			slim_handle_free(hndl);
		}
	}
	TDOMObj_SetObjectValue(in_engine_class, in_obj, slim_nil);
}

slim_bool
OIPFParentalControlManagerPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	switch(in_tokenID)
	{
	case SLIM_TKID_DOM1A_parentalRatingSchemes:
		{
			TDOMObj obj = slim_nil;
			obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_ParentalRatingSchemeCollection, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_NONE);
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
OIPFParentalControlManagerObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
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
		TParentalControlManagerObjectValue* pluginJSData;

		regobj = slim_handle_alloc(sizeof(TParentalControlManagerObjectValue));
		pluginJSData = slim_handle_lock(regobj);

        /* Handles needed by events */
        TDOMObj_GetPane(engine_class, in_obj, &pluginJSData->fBrowserPane);
		TDOMObj_GetElementPix2(self, in_obj, &pluginJSData->fEditor, &pluginJSData->fElementPix);
        pluginJSData->fPageEmbedPix = slim_nil;
        pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pluginJSData->fBrowserPane);

		TDOMExt_RegisterInstance(&pluginJSData->oipfInstanceID, (slim_opaque)regobj, OipfInstanceParentalControlManager);

		slim_handle_unlock(regobj);
	}
	TDOMExtObjectHolder_RegisterObjectValueByDomObj(holder, outpix, outline_pix, outline, in_obj, regobj);
	TDOMObj_SetObjectValue(engine_class, in_obj, regobj);
}

static void
DOMBind_OIPFParentalControlManagerClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFParentalControlManagerClass =
{
	SLIM_DOM1_IF_ParentalControlManager,
	SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALCONTROLMANAGER,
	SLIM_T("application/oipfParentalControlManager"),
	38,
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME,
	{
		{ SLIM_T("application/oipfParentalControlManager") },
		{ SLIM_T("pc") },
		{ SLIM_T("parental control manager file (*.pc*)") },
		1

	} /* fMIMETypeList */,
	TNSPlugin_RegisterParentalControlManagerClass,
	DOMBind_OIPFParentalControlManagerClass_Init,
	slim_nil,
	0,
	slim_nil,
	0,
	OIPFParentalControlManagerPrototype_Get,
	OIPFParentalControlManagerPrototype_Set,
	OIPFParentalControlManager_New,
	OIPFParentalControlManagerObj_Finalize,
	OIPFParentalControlManagerObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
