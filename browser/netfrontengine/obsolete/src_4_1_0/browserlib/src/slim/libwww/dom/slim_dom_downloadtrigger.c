/*
	slim_dom_DownloadTrigger.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#include "slim_dom_ext_framework.h"
#include <slim/hbbtv/oipfpeer.h>

#include <slim/libwww.h>
#include <slim/www/npglue.h>

#ifdef SLIM_CONFIG_USE_HBBTV


/* DownloadTrigger plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

static NPError
dtNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TDownloadTriggerPluginData *pluginData;
	TNSPlugin_Instance *plugin_instance;
	TPageDepot* depot;
	slim_pix outline_pix, outpix;
	TPageEmbed *page_embed;
	slim_handle regobj;
	TBrowserPane* pane;
	TPageOutline* outline;
	TDOMExt_ObjectHolder holder;
    TDownloadTriggerObjectValue* pluginJSData;

	pane = NPN_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	outline = TBrowserPane_PageOutline(pane);

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	page_embed = TPageDepot_LocateItem(depot, plugin_instance->fPageEmbedPix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, plugin_instance->fPageEmbedPix);

	instance->pdata = NPN_MemAlloc(sizeof(TDownloadTriggerPluginData));
	if (!instance->pdata) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}

	regobj = TDOMExtObjectHolder_FindObjectValue(holder, outline_pix, outline, &outpix);
	if (!regobj)
	{
		regobj = slim_handle_alloc(sizeof(TDownloadTriggerObjectValue));
		pluginJSData = slim_handle_lock(regobj);

        /* Handles needed by events */
		pluginJSData->fEditor = slim_nil;
		pluginJSData->fElementPix = slim_nil;

		TDOMExt_RegisterInstance(&pluginJSData->oipfInstanceID, (slim_opaque)regobj, OipfInstanceDownloadTrigger);
		slim_handle_unlock(regobj);
	}
    pluginJSData = slim_handle_lock(regobj);
    pluginJSData->fPageEmbedPix = plugin_instance->fPageEmbedPix;
    pluginJSData->fBrowserPane = pane;
    pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pane);
	slim_handle_unlock(regobj);
    TDOMExtObjectHolder_RegisterObjectValueByNPP(holder, outpix, outline_pix, outline, instance, regobj);

	pluginData = (TDownloadTriggerPluginData*)instance->pdata;
	pluginData->fPluginJSData = regobj;
	pluginData->fMIMEType = pluginType;
	pluginData->fMessage = SLIM_T("");
	pluginData->fNPWindow = slim_nil;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pluginData->fDownloadTriggerMouseDownEventListener, argc, argn, argv, SLIM_T("ondownloadtriggermousedown"), 25);
#endif

	/* nf3 compatible window. nf3 dll plugin must call it. */
	/* call it in NPP_New. */
	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);

	return NPERR_NO_ERROR;
}

static NPError
dtNPP_Destroy(NPP instance, NPSavedData** save)
{
	TDownloadTriggerPluginData *pluginData;
	TBrowserPane* pane;
	TDOMExt_ObjectHolder holder;
	slim_bool unregister;
	pane = NPN_BrowserPane(instance);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	pluginData = instance->pdata;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&pluginData->fDownloadTriggerMouseDownEventListener);
#endif
	unregister = TDOMExtObjectHolder_UnregisterObjectValueByNPP(holder, instance, pluginData->fPluginJSData);
	if (unregister)
	{
		TDownloadTriggerObjectValue* pluginjsdata;
		pluginjsdata = slim_handle_lock(pluginData->fPluginJSData);
		TDOMExt_UnregisterInstance(&pluginjsdata->oipfInstanceID);
		slim_handle_unlock(pluginData->fPluginJSData);
		slim_handle_free(pluginData->fPluginJSData);
	}

	NPN_MemFree(pluginData);
	return NPERR_NO_ERROR;
}

static NPError
dtNPP_SetWindow(NPP instance, NPWindow* window)
{
	/* non-visual plugins don't need a window */
	return NPERR_NO_ERROR;
}

static NPError
dtNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TDownloadTriggerPluginData *pluginData;
	pluginData = instance->pdata;
	pluginData->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
dtNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TDownloadTriggerPluginData *pluginData;
	pluginData = instance->pdata;
	pluginData->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

/* register class */

static slim_bool
TNSPlugin_InitializeDownloadTriggerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = hbbtvNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeDownloadTriggerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	hbbtvNPP_Shutdown();
}

slim_bool
TNSPlugin_RegisterDownloadTriggerClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeDownloadTriggerClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeDownloadTriggerClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = dtNPP_New;
	plugin_class.fNPPFuncs.destroy = dtNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = dtNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = dtNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = dtNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = hbbtvNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = hbbtvNPP_WriteReady;
	plugin_class.fNPPFuncs.write = hbbtvNPP_Write;
	plugin_class.fNPPFuncs.event = slim_nil;
	plugin_class.fNPPFuncs.getvalue = hbbtvNPP_GetValue;

	plugin_class.fName = String_NewCS(SLIM_T("DownloadTrigger plugin name"));
	plugin_class.fDescription = String_NewCS(SLIM_T("DownloadTrigger plugin description"));
	plugin_class.fMIMEType = String_NewCS(SLIM_T("application/oipfDownloadTrigger"));
	plugin_class.fSuffixes = String_NewCS(SLIM_T("dt")); /* delimit by spaces or a comma. */
	plugin_class.fFileOpenName = String_NewCS(SLIM_T("DownloadTrigger plugin file (*.dt)"));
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

void
OIPFDownloadTriggerPrototype_registerDownload(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount;
	TDOMString DScadd;
	TDOMString result;
	TString downloadId;
	slim_char *cadd;
	slim_time downloadStart;
	TDOMValue v;
	slim_int downloadRegistrationResult = SLIM_E_GENERIC;
	TDownloadTriggerObjectValue * pData;
	slim_handle hndl = slim_nil;
	TScriptEngineClass * engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMUtil_checkDOMArgCountRange(in_engine, in_argv, 1, 2, &paramcount)) {
		return;
	}

	if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 0, &DScadd)) {
		return;
	}

	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pData = (TDownloadTriggerObjectValue*)slim_handle_lock(hndl);

	cadd = TDOMString_Lock(DScadd);

	slim_time_currenttime(&downloadStart);
	if (2 == paramcount) {
		TDOMArgs_GetItem(in_argv, 1, &v);
		if (!TDOMValue_IsObj(&v) && !TDOMValue_IsNull(&v))
		{
			TScriptEngine_SetTypeError(in_engine);
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			slim_handle_unlock(hndl);
			return;
		}
		/* TODO: process parameter of type JS Date */
	}

	downloadRegistrationResult = OIPFDownloadTrigger_RegisterDownloadCADPeer(slim_nil, &pData->oipfInstanceID, cadd, downloadStart, (OIPFString*)&downloadId);
	TDOMString_Unlock(DScadd);

	if (downloadRegistrationResult != SLIM_E_OK || downloadId == slim_nil) {
		TScriptEngine_SetMemoryError(in_engine);
		slim_handle_unlock(hndl);
		return;
	}

	result = DOMString_NewTS(downloadId);
	TString_Delete(downloadId);
	downloadId = slim_nil;

	if (!result) {
		TScriptEngine_SetMemoryError(in_engine);
		slim_handle_unlock(hndl);
		return;
	}

	slim_handle_unlock(hndl);
	TScriptEngine_SetReturn_DOMString(in_engine, result);
}

void
OIPFDownloadTriggerPrototype_registerDownloadURL(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMString DSurl;
	TDOMString DScontentType;
	TDOMString result;
	TString downloadId;
	slim_char *url;
	slim_char *contentType;
	slim_int paramcount = 0;
	slim_time downloadStart;
	TDOMValue v;
	slim_int downloadRegistrationResult = SLIM_E_GENERIC;
	TDownloadTriggerObjectValue * pData;
	slim_handle hndl = slim_nil;
	TScriptEngineClass * engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMUtil_checkDOMArgCountRange(in_engine, in_argv, 2, 3, &paramcount)) {
		return;
	}

	if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 0, &DSurl)) {
		return;
	}
	url = TDOMString_Lock(DSurl);

	if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 1, &DScontentType)) {
		return;
	}
	contentType = TDOMString_Lock(DScontentType);

	slim_time_currenttime(&downloadStart);
	if (3 == paramcount) {
		TDOMArgs_GetItem(in_argv, 2, &v);
		if (!TDOMValue_IsObj(&v) && !TDOMValue_IsNull(&v))
		{
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			return;
		}
		/* TODO: process parameter of type JS Date */
	}

	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pData = (TDownloadTriggerObjectValue*)slim_handle_lock(hndl);
	downloadRegistrationResult = OIPFDownloadTrigger_RegisterDownloadURLPeer(slim_nil, &pData->oipfInstanceID, url, contentType, downloadStart, (OIPFString*)&downloadId);
	slim_handle_unlock(hndl);
	TDOMString_Unlock(DSurl);
	TDOMString_Unlock(DScontentType);

	if (downloadRegistrationResult != SLIM_E_OK || downloadId == slim_nil) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	result = DOMString_NewTS(downloadId);
	TString_Delete(downloadId);
	if (!result) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TScriptEngine_SetReturn_DOMString(in_engine, result);
}

static slim_bool
OIPFDownloadTrigger_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
/*	TDOMBindClass *bind_class;
	TScriptEngineClass *engine_class;
	TJSValue value;
	TDOMObj obj, prototype;
	TDOMBind *bind;
	TDOMObjClass *obj_class;

	obj = JSObject_New(in_engine, SLIM_JSGC_GEN_TEMPORARY);
	if(!obj){
		TScriptEngine_SetReturn_void(in_engine);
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
OIPFDownloadTriggerObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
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
			TDownloadTriggerObjectValue* pluginjsdata;
			pluginjsdata = slim_handle_lock(hndl);
			TDOMExt_UnregisterInstance(&pluginjsdata->oipfInstanceID);
			slim_handle_unlock(hndl);
			slim_handle_free(hndl);
		}
	}
	TDOMObj_SetObjectValue(in_engine_class, in_obj, slim_nil);
}

slim_bool
OIPFDownloadTriggerPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
/*	switch(in_tokenID)
	{
	case SLIM_OIPFVIDEOBROADCAST_PLAYSTATE:
		break;
	case SLIM_OIPFVIDEOBROADCAST_FULLSCREEN:
		break;
	}*/
	return slim_true;
}

static slim_bool
OIPFDownloadTriggerPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
/*	switch(in_tokenID)
	{
	case SLIM_OIPFVIDEOBROADCAST_PLAYSTATE:
		break;
	case SLIM_OIPFVIDEOBROADCAST_FULLSCREEN:
		break;
	}*/
	return slim_true;
}

static void
OIPFDownloadTriggerObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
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
		TDownloadTriggerObjectValue* pluginJSData;

		regobj = slim_handle_alloc(sizeof(TDownloadTriggerObjectValue));
		pluginJSData = slim_handle_lock(regobj);

        /* Handles needed by events */
        TDOMObj_GetPane(engine_class, in_obj, &pluginJSData->fBrowserPane);
		TDOMObj_GetElementPix2(self, in_obj, &pluginJSData->fEditor, &pluginJSData->fElementPix);
        pluginJSData->fPageEmbedPix = slim_nil;
        pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pluginJSData->fBrowserPane);

		TDOMExt_RegisterInstance(&pluginJSData->oipfInstanceID, (slim_opaque)regobj, OipfInstanceDownloadTrigger);

		slim_handle_unlock(regobj);
	}
	TDOMExtObjectHolder_RegisterObjectValueByDomObj(holder, outpix, outline_pix, outline, in_obj, regobj);
	TDOMObj_SetObjectValue(engine_class, in_obj, regobj);
}

static void
DOMBind_OIPFDownloadTriggerClass_Init(TDOMObjClass *in_class)
{
}


SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDownloadTriggerClass =
{
	SLIM_DOM1_IF_DownloadTrigger,
	SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOADTRIGGER,
	SLIM_T("application/oipfDownloadTrigger"),
	31,
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME,
	{
		{ SLIM_T("application/oipfDownloadTrigger") },
		{ SLIM_T("dt") },
		{ SLIM_T("download trigger file (*.dt)") },
		1
	},
	TNSPlugin_RegisterDownloadTriggerClass,
	DOMBind_OIPFDownloadTriggerClass_Init,
	slim_nil,
	0,
	slim_nil,
	0,
	OIPFDownloadTriggerPrototype_Get,
	OIPFDownloadTriggerPrototype_Set,
	OIPFDownloadTrigger_New,
	OIPFDownloadTriggerObj_Finalize,
	OIPFDownloadTriggerObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
