/*
	slim_dom_ext_downloadmanager.c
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
#include <slim/hbbtv/oipfpeer.h>
#include "oipf_peerwrapper.h"

#include <slim/libwww.h>
#include <slim/www/npglue.h>

#ifdef SLIM_CONFIG_USE_HBBTV


/* DownloadManager plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDownloadManagerClass;

static NPError
dmNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TDownloadManagerPluginData *pluginData;
	TNSPlugin_Instance *plugin_instance;
	TPageDepot* depot;
	slim_pix outline_pix, outpix;
	TPageEmbed *page_embed;
	slim_handle regobj;
	TBrowserPane* pane;
	TPageOutline* outline;
	TDOMExt_ObjectHolder holder;
    TDownloadManagerObjectValue* pluginJSData;

	pane = NPN_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	outline = TBrowserPane_PageOutline(pane);

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	page_embed = TPageDepot_LocateItem(depot, plugin_instance->fPageEmbedPix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, plugin_instance->fPageEmbedPix);

	instance->pdata = NPN_MemAlloc(sizeof(TDownloadManagerPluginData));
	if (!instance->pdata) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}

	regobj = TDOMExtObjectHolder_FindObjectValue(holder, outline_pix, outline, &outpix);
	if (!regobj)
	{
		regobj = slim_handle_zeroalloc(sizeof(TDownloadManagerObjectValue));
		pluginJSData = slim_handle_lock(regobj);

        /* Handles needed by events */
		pluginJSData->fEditor = slim_nil;
		pluginJSData->fElementPix = slim_nil;

		TDOMExt_RegisterInstance(&pluginJSData->fOipfInstanceID, (slim_opaque)regobj, OipfInstanceDownloadManager);
		slim_handle_unlock(regobj);
	}
    pluginJSData = slim_handle_lock(regobj);
    pluginJSData->fPageEmbedPix = plugin_instance->fPageEmbedPix;
    pluginJSData->fBrowserPane = pane;
    pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pane);
	pluginJSData->fIsAppendedToDOM = slim_true;
	slim_handle_unlock(regobj);
    TDOMExtObjectHolder_RegisterObjectValueByNPP(holder, outpix, outline_pix, outline, instance, regobj);

	pluginData = (TDownloadManagerPluginData*)instance->pdata;
	pluginData->fPluginJSData = regobj;
	pluginData->fMIMEType = pluginType;
	pluginData->fMessage = SLIM_T("");
	pluginData->fNPWindow = slim_nil;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pluginData->fDownloadManagerMouseDownEventListener, argc, argn, argv, SLIM_T("ondownloadmanagermousedown"), 25);
#endif

	/* nf3 compatible window. nf3 dll plugin must call it. */
	/* call it in NPP_New. */
	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);

	return NPERR_NO_ERROR;
}

static NPError
dmNPP_Destroy(NPP instance, NPSavedData** save)
{
	TDownloadManagerPluginData *pluginData;
	TBrowserPane* pane;
	TDOMExt_ObjectHolder holder;
	slim_bool unregister;
	pane = NPN_BrowserPane(instance);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	pluginData = instance->pdata;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&pluginData->fDownloadManagerMouseDownEventListener);
#endif
	unregister = TDOMExtObjectHolder_UnregisterObjectValueByNPP(holder, instance, pluginData->fPluginJSData);
	if (unregister)
	{
		TDownloadManagerObjectValue* pluginjsdata;
		pluginjsdata = slim_handle_lock(pluginData->fPluginJSData);
		TDOMExt_UnregisterInstance(&pluginjsdata->fOipfInstanceID);
		slim_handle_unlock(pluginData->fPluginJSData);
		slim_handle_free(pluginData->fPluginJSData);
	}

	NPN_MemFree(pluginData);
	return NPERR_NO_ERROR;
}

static NPError
dmNPP_SetWindow(NPP instance, NPWindow* window)
{
	/* non-visual plugins don't need a window */
	return NPERR_NO_ERROR;
}

static NPError
dmNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TDownloadManagerPluginData *pluginData;
	pluginData = instance->pdata;
	pluginData->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
dmNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TDownloadManagerPluginData *pluginData;
	pluginData = instance->pdata;
	pluginData->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

/* register class */

static slim_bool
TNSPlugin_InitializeDownloadManagerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = hbbtvNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeDownloadManagerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	hbbtvNPP_Shutdown();
}

slim_bool
TNSPlugin_RegisterDownloadManagerClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeDownloadManagerClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeDownloadManagerClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = dmNPP_New;
	plugin_class.fNPPFuncs.destroy = dmNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = dmNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = dmNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = dmNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = hbbtvNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = hbbtvNPP_WriteReady;
	plugin_class.fNPPFuncs.write = hbbtvNPP_Write;
	plugin_class.fNPPFuncs.event = slim_nil;
	plugin_class.fNPPFuncs.getvalue = hbbtvNPP_GetValue;

	plugin_class.fName = String_NewCS( cDOMExtOIPFDownloadManagerClass.fMIMETypeList.fMIMEName[0]);
	plugin_class.fDescription = String_NewCS( cDOMExtOIPFDownloadManagerClass.fMIMETypeList.fMIMEDescription[0]);
	plugin_class.fMIMEType = String_NewCS( cDOMExtOIPFDownloadManagerClass.fMIMETypeList.fMIMETypes[0]);
	plugin_class.fSuffixes = String_NewCS( cDOMExtOIPFDownloadManagerClass.fMIMETypeList.fMIMEExtensions[0]);
	plugin_class.fFileOpenName = String_NewCS( cDOMExtOIPFDownloadManagerClass.fMIMETypeList.fMIMEFileOpen[0]);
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
OIPFDownloadManagerPrototype_createFilteredList(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	TDOMExtValuePassFilteredList fValuePass;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 2)) {
		return;
	}

	if (!TDOMUtil_processDOMArg_Undefined(in_engine, in_argv,0) &&
		!TDOMUtil_processDOMArg_Bool(in_engine, in_argv, slim_true, 0, (slim_bool *) &fValuePass.fCurrentDomain))
		return;

	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 1, &fValuePass.fStates)) {
		return;
	}
	/* for 1,2,4,8,16,32*/
	if (fValuePass.fStates != 1 &&
		fValuePass.fStates != 2 &&
		fValuePass.fStates != 4 &&
		fValuePass.fStates != 8 &&
		fValuePass.fStates != 16 &&
		fValuePass.fStates != 32)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_DownloadCollection, slim_nil, in_obj, (TString)&fValuePass, SLIM_DOMEXT_CREATIONREASON_METHOD_DOWNLOADMANAGER_CREATEFILTEREDLIST);
	if (!obj) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
		return;
	}

	TScriptEngine_SetReturn_obj(in_engine, obj);
	return;
}

void
OIPFDownloadManagerPrototype_getDownloads(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	slim_int paramcount = 0;
	slim_char *idParam = slim_nil;

	if (!TDOMUtil_checkDOMArgCountRange(in_engine, in_argv, 0, 1, &paramcount)) {
		return;
	}

	if (paramcount == 0) {
		idParam = SLIM_T((""));
	} else {
	    if (TDOMUtil_processDOMArg_Null(in_engine, in_argv, 0)){
            idParam = slim_nil;
	    } else {
            TDOMValue v;
            TDOMArgs_GetItem(in_argv, 0, &v);
            if (!TDOMValue_IsNull(&v)) {
                if (!TDOMUtil_processDOMArg_String(in_engine, in_argv, slim_true, 0, &idParam)) {
                    return;
                }
            } else {
                idParam = SLIM_T((""));
            }
        }
	}

	obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_DownloadCollection, slim_nil, in_obj, (TString)idParam, SLIM_DOMEXT_CREATIONREASON_METHOD_DOWNLOADMANAGER_GETDOWNLOADS);
	if (!obj) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	TScriptEngine_SetReturn_obj(in_engine, obj);
	return;
}

static slim_bool
OIPFDownloadManager_ProcessDownloadParam(TScriptEngine in_engine, TDOMObj in_obj, TDOMArgs* in_argv, slim_int in_position, TString* out_sameinstance)
{
	TDOMValue v;
	TScriptEngineClass *engine_class;
	TDOMObjClass *obj_class;
	TDOMObj param;
	slim_handle hndl;
	TDownloadObjectValue* pData;
	engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return slim_false;
	}

	TDOMArgs_GetItem(in_argv, in_position, &v);
	if (!TDOMValue_IsObj(&v)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return slim_false;
	}
	param = TDOMValue_GetObj(&v);
	engine_class = TScriptEngine_Class(in_engine);
	obj_class = TDOMObj_Class(engine_class, param);
	if (TDOMObj_GetInterface(engine_class, param) != SLIM_DOM822_IF_Download) {
		/* parameter is not of type Download */
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return slim_false;
	}
	hndl = TDOMObj_GetObjectValue(engine_class, param);
	if (!hndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	}

	pData = slim_handle_lock(hndl);
	*out_sameinstance = (TString)pData->fDownload.fId;
	slim_handle_unlock(hndl);

	return slim_true;
}

void
OIPFDownloadManagerPrototype_pause(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_bool result;
	slim_char *downloadid;
	TString id;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}

	if (!OIPFDownloadManager_ProcessDownloadParam(in_engine, in_obj, in_argv, 0, &id)) {
		return;
	}

	downloadid = TString_Lock(id);
	result = OIPFDownloadManager_PausePeerWrapper(slim_nil, slim_nil, downloadid);
	TString_Unlock(id);

	TScriptEngine_SetReturn_boolean(in_engine, result);
}

void
OIPFDownloadManagerPrototype_remove(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_bool result;
	slim_char *downloadid;
	TString id;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}

	if (!OIPFDownloadManager_ProcessDownloadParam(in_engine, in_obj, in_argv, 0, &id)) {
		return;
	}

	downloadid = TString_Lock(id);
	result = OIPFDownloadManager_RemovePeerWrapper(slim_nil, slim_nil, downloadid);
	TString_Unlock(id);

	TScriptEngine_SetReturn_boolean(in_engine, result);
}

void
OIPFDownloadManagerPrototype_resume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_bool result;
	slim_char *downloadid;
	TString id;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}

	if (!OIPFDownloadManager_ProcessDownloadParam(in_engine, in_obj, in_argv, 0, &id)) {
		return;
	}

	downloadid = TString_Lock(id);
	result = OIPFDownloadManager_ResumePeerWrapper(slim_nil, slim_nil, downloadid);
	TString_Unlock(id);

	TScriptEngine_SetReturn_boolean(in_engine, result);
}

static slim_bool
OIPFDownloadManager_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	return slim_true;
}

static void
OIPFDownloadManagerObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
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
		TDownloadManagerObjectValue* pluginJSData;
		slim_int ret;
		TPageEditor* fEditor;
		slim_pix fElementPix;

		ret = TDOMObj_GetElementPix2(self, in_obj, &fEditor, &fElementPix);
		if (ret != SLIM_E_OK) {
			return;
		}

		regobj = slim_handle_zeroalloc(sizeof(TDownloadManagerObjectValue));
		pluginJSData = slim_handle_lock(regobj);

		/* Handles needed by events */
		TDOMObj_GetPane(engine_class, in_obj, &pluginJSData->fBrowserPane);
		pluginJSData->fEditor = fEditor;
		pluginJSData->fElementPix = fElementPix;
		pluginJSData->fPageEmbedPix = slim_nil;
		pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pluginJSData->fBrowserPane);
		pluginJSData->fRefObject = in_obj;

		pluginJSData->fIsAppendedToDOM = slim_false;
		TDOMExt_RegisterInstance(&pluginJSData->fOipfInstanceID, (slim_opaque)regobj, OipfInstanceDownloadManager);
        slim_handle_unlock(regobj);
	}
	TDOMExtObjectHolder_RegisterObjectValueByDomObj(holder, outpix, outline_pix, outline, in_obj, regobj);
	TDOMObj_SetObjectValue(engine_class, in_obj, regobj);
}

static void
OIPFDownloadManagerObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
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
			TDownloadManagerObjectValue* pluginjsdata;
			pluginjsdata = slim_handle_lock(hndl);
			TDOMExt_UnregisterInstance(&pluginjsdata->fOipfInstanceID);
			slim_handle_unlock(hndl);
			slim_handle_free(hndl);
		}
	}
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFDownloadManagerPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	switch(in_tokenID)
	{
	case SLIM_TKID_DOM1A_discInfo:
		{
			TDOMObj obj;
			obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_DiscInfo, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_ATTR_DOWNLOADMANAGER_DISCINFO);
			if (!obj) {
				TScriptEngine_ThrowException(self, SLIM_DOM_EXCEPTION_VALIDATION_ERR);
			}
			TDOMValue_SetObj(out_v, engine_class, obj);
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	return slim_true;
}

static slim_bool
OIPFDownloadManagerPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* nothing to do here, because class has no mutable properties */
	return slim_true;
}

static void
DOMBind_OIPFDownloadManagerClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDownloadManagerClass =
{
	SLIM_DOM1_IF_DownloadManager,
	SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOADMANAGER,
	SLIM_T("application/oipfDownloadManager"),
	31,
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME,
	{
		{ SLIM_T("DownloadManager plugin name") },			/* fMIMEName */
		{ SLIM_T("DownloadManager plugin description") },	/* fMIMEDescription */
		{ SLIM_T("application/oipfDownloadManager") },		/* fMIMETypes */
		{ SLIM_T("dm") },									/* fMIMEExtensions */
		{ SLIM_T("DownloadManager plugin file (*.dm)") },	/* fMIMEFileOpen */
		1 /* fNumMimeTypes */
	}, /* fMIMETypeList */
	TNSPlugin_RegisterDownloadManagerClass,
	DOMBind_OIPFDownloadManagerClass_Init,
	slim_nil,
	0,
	slim_nil,
	0,
	OIPFDownloadManagerPrototype_Get,
	OIPFDownloadManagerPrototype_Set,
	OIPFDownloadManager_New,
	OIPFDownloadManagerObj_Finalize,
	OIPFDownloadManagerObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
