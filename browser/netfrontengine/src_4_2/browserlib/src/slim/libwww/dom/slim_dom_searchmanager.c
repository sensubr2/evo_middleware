/*
	slim_dom_SearchManager.c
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
#include "oipf_peerwrapper.h"

#include <slim/libwww.h>
#include <slim/www/npglue.h>

#ifdef SLIM_CONFIG_USE_HBBTV
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
/* SearchManager plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFSearchManagerClass;

static NPError
smNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TSearchManagerPluginData *pluginData;
	TNSPlugin_Instance *plugin_instance;
	TPageDepot* depot;
	slim_pix outline_pix, outpix;
	TPageEmbed *page_embed;
	slim_handle regobj;
	TBrowserPane* pane;
	TPageOutline* outline;
	TDOMExt_ObjectHolder holder;
	TSearchManagerObjectValue* pluginJSData;

	pane = NPN_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	outline = TBrowserPane_PageOutline(pane);

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	page_embed = TPageDepot_LocateItem(depot, plugin_instance->fPageEmbedPix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, plugin_instance->fPageEmbedPix);

	instance->pdata = NPN_MemAlloc(sizeof(TSearchManagerPluginData));
	if (!instance->pdata) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}

	regobj = TDOMExtObjectHolder_FindObjectValue(holder, outline_pix, outline, &outpix);
	if (!regobj)
	{
		regobj = slim_handle_zeroalloc(sizeof(TSearchManagerObjectValue));
		pluginJSData = slim_handle_lock(regobj);

        /* Handles needed by events */
		pluginJSData->fEditor = slim_nil;
		pluginJSData->fElementPix = slim_nil;

		TDOMExt_RegisterInstance(&pluginJSData->fOipfInstanceID, (slim_opaque)regobj, OipfInstanceSearchManager);
		slim_handle_unlock(regobj);
	}
    pluginJSData = slim_handle_lock(regobj);
    pluginJSData->fPageEmbedPix = plugin_instance->fPageEmbedPix;
    pluginJSData->fBrowserPane = pane;
    pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pane);
	pluginJSData->fIsAppendedToDOM = slim_true;
    slim_handle_unlock(regobj);
	TDOMExtObjectHolder_RegisterObjectValueByNPP(holder, outpix, outline_pix, outline, instance, regobj);

	pluginData = (TSearchManagerPluginData*)instance->pdata;
	pluginData->fPluginJSData = regobj;
	pluginData->fMIMEType = pluginType;
	pluginData->fMessage = SLIM_T("");
	pluginData->fNPWindow = slim_nil;

	/* nf3 compatible window. nf3 dll plugin must call it. */
	/* call it in NPP_New. */
	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);

	return NPERR_NO_ERROR;
}

static NPError
smNPP_Destroy(NPP instance, NPSavedData** save)
{
	TSearchManagerPluginData *pluginData;
	TBrowserPane* pane;
	TDOMExt_ObjectHolder holder;
	slim_bool unregister;
	pane = NPN_BrowserPane(instance);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	pluginData = instance->pdata;

	unregister = TDOMExtObjectHolder_UnregisterObjectValueByNPP(holder, instance, pluginData->fPluginJSData);
	if (unregister)
	{
		TSearchManagerObjectValue* pluginjsdata;
		pluginjsdata = slim_handle_lock(pluginData->fPluginJSData);
		TDOMExt_UnregisterInstance(&pluginjsdata->fOipfInstanceID);
		slim_handle_unlock(pluginData->fPluginJSData);
		slim_handle_free(pluginData->fPluginJSData);
	}

	NPN_MemFree(pluginData);
	return NPERR_NO_ERROR;
}

static NPError
smNPP_SetWindow(NPP instance, NPWindow* window)
{
	/* non-visual plugins don't need a window */
	return NPERR_NO_ERROR;
}

static NPError
smNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TSearchManagerPluginData *pluginData;
	pluginData = instance->pdata;
	pluginData->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
smNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TSearchManagerPluginData *pluginData;
	pluginData = instance->pdata;
	pluginData->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

/* register class */

static slim_bool
TNSPlugin_InitializeSearchManagerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = hbbtvNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeSearchManagerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	hbbtvNPP_Shutdown();
}

slim_bool
TNSPlugin_RegisterSearchManagerClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeSearchManagerClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeSearchManagerClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = smNPP_New;
	plugin_class.fNPPFuncs.destroy = smNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = smNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = smNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = smNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = hbbtvNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = hbbtvNPP_WriteReady;
	plugin_class.fNPPFuncs.write = hbbtvNPP_Write;
	plugin_class.fNPPFuncs.event = slim_nil;
	plugin_class.fNPPFuncs.getvalue = hbbtvNPP_GetValue;

	plugin_class.fName = String_NewCS( cDOMExtOIPFSearchManagerClass.fMIMETypeList.fMIMEName[0]);
	plugin_class.fDescription = String_NewCS( cDOMExtOIPFSearchManagerClass.fMIMETypeList.fMIMEDescription[0]);
	plugin_class.fMIMEType = String_NewCS( cDOMExtOIPFSearchManagerClass.fMIMETypeList.fMIMETypes[0]);
	plugin_class.fSuffixes = String_NewCS( cDOMExtOIPFSearchManagerClass.fMIMETypeList.fMIMEExtensions[0]);
	plugin_class.fFileOpenName = String_NewCS( cDOMExtOIPFSearchManagerClass.fMIMETypeList.fMIMEFileOpen[0]);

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


static slim_bool
OIPFSearchManager_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
	return slim_true;
}

static void
OIPFSearchManagerObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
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
			TSearchManagerObjectValue* pluginjsdata;
			pluginjsdata = slim_handle_lock(hndl);
			TDOMExt_UnregisterInstance(&pluginjsdata->fOipfInstanceID);
			slim_handle_unlock(hndl);
			slim_handle_free(hndl);
		}
	}
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFSearchManagerPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TSearchManagerObjectValue* pData;
	slim_int propertygetstatus=SLIM_E_GENERIC;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	slim_handle hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl) {
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}
	
	pData = slim_handle_lock(hndl);
	switch(in_tokenID)
	{
	case SLIM_TKID_DOM822A_guideDaysAvailable:
		{
			slim_int gda=-1;
			propertygetstatus=OIPFSearchManager_getGuideDaysAvailablePeer(slim_nil, pData->fOipfInstanceID,&gda);

			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(self, out_v,gda);
		}
		break;
	}
	slim_handle_unlock(hndl);
	return slim_true;
}

static slim_bool
OIPFSearchManagerPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* empty, because class has no mutable properties */
	return slim_true;
}

static void
OIPFSearchManagerObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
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
		TSearchManagerObjectValue* pluginJSData;
		slim_int ret;
		TPageEditor* fEditor;
		slim_pix fElementPix;

		ret = TDOMObj_GetElementPix2(self, in_obj, &fEditor, &fElementPix);
		if (ret != SLIM_E_OK) {
			return;
		}

		regobj = slim_handle_zeroalloc(sizeof(TSearchManagerObjectValue));
		pluginJSData = slim_handle_lock(regobj);

		/* Handles needed by events */
		TDOMObj_GetPane(engine_class, in_obj, &pluginJSData->fBrowserPane);
		pluginJSData->fEditor = fEditor;
		pluginJSData->fElementPix = fElementPix;
		pluginJSData->fPageEmbedPix = slim_nil;
		pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pluginJSData->fBrowserPane);
		pluginJSData->fRefObject = in_obj;
		
		pluginJSData->fIsAppendedToDOM = slim_false;
		TDOMExt_RegisterInstance(&pluginJSData->fOipfInstanceID, (slim_opaque)regobj, OipfInstanceSearchManager);

		slim_handle_unlock(regobj);
	}
	TDOMExtObjectHolder_RegisterObjectValueByDomObj(holder, outpix, outline_pix, outline, in_obj, regobj);
	TDOMObj_SetObjectValue(engine_class, in_obj, regobj);
}

static void
DOMBind_OIPFSearchManagerClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFSearchManagerClass =
{
	SLIM_DOM822_IF_SearchManager,
	SLIM_OBJCLASS_DOM_EXT_OIPF_SEARCHMANAGER,
	SLIM_T("application/oipfSearchManager"),
	29,
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME,
	{
		{ SLIM_T("SearchManager plugin name") },			/* fMIMEName */
		{ SLIM_T("SearchManager plugin description") },		/* fMIMEDescription */
		{ SLIM_T("application/oipfSearchManager") },		/* fMIMETypes */
		{ SLIM_T("sm") },									/* fMIMEExtensions */
		{ SLIM_T("SearchManager plugin file (*.sm)") },		/* fMIMEFileOpen */
		1 /* fNumMimeTypes */
	} /* fMIMETypeList */,
	TNSPlugin_RegisterSearchManagerClass,
	DOMBind_OIPFSearchManagerClass_Init,
	slim_nil,
	0,
	slim_nil,
	0,
	OIPFSearchManagerPrototype_Get,
	OIPFSearchManagerPrototype_Set,
	OIPFSearchManager_New,
	OIPFSearchManagerObj_Finalize,
	OIPFSearchManagerObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

void OIPFSearchManagerPrototype_createSearch(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int searchTarget;
	
	if (TDOMArgs_Length(in_argv)!=1)
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &searchTarget)) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	if(searchTarget==1 || searchTarget==2)
	{
		slim_handle hndl;
		slim_int err;
		hndl=TDOMObj_GetObjectValue(TScriptEngine_Class(in_engine),in_obj);
		if(hndl)
		{
			slim_int SearchMetadataId;
			TSearchManagerObjectValue * smov=(TSearchManagerObjectValue*)slim_handle_lock(hndl);
			err=OIPFSearchManager_createSearchPeer(slim_nil, smov->fOipfInstanceID,&SearchMetadataId,searchTarget);
			if(err==SLIM_E_OK)
			{
				DOMExt_NewProtoInstance(in_engine,SLIM_DOM822_IF_MetadataSearch,in_argv,in_obj,SearchMetadataId,SLIM_DOMEXT_CREATIONREASON_METHOD_SEARCHMANAGER_CREATESEARCH);
			}
		}
	}
	else
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
}
void OIPFSearchManagerPrototype_getChannelConfig(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_handle shndl;
	if (TDOMArgs_Length(in_argv))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	
	shndl = TDOMObj_GetObjectValue(TScriptEngine_Class(in_engine), in_obj);
	if (!shndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	else
	{
		TSearchManagerObjectValue * srov;
		TDOMObj obj;
		srov=(TSearchManagerObjectValue*)slim_handle_lock(shndl);

		obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_ChannelConfig, slim_nil,in_obj,slim_nil,SLIM_DOMEXT_CREATIONREASON_METHOD_SEARCHMANAGER_GETCHANNELCONFIG);
		if (!obj) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
			return;
		}
		
		TScriptEngine_SetReturn_obj(in_engine, obj);
		slim_handle_unlock(shndl);
	}
	
}
#endif
#endif
