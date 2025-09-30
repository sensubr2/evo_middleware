/*
	slim_dom_oipfconfiguration.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#include <slim/hbbtv/oipfpeer.h>

#include "slim_dom_ext_framework.h"

#include <slim/www/npglue.h>

#ifdef SLIM_CONFIG_USE_HBBTV


/* ConfigurationPlugin plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFConfigurationPluginClass;

struct TConfigurationPluginPData_ {
	NPWindow *fNPWindow;
	slim_int fX;
	slim_int fY;
	NPMIMEType fMIMEType;
	NPStream *fStream;
	slim_char *fMessage;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener fConfigurationPluginMouseDownEventListener;
#endif
	slim_handle fPluginJSData;
};
typedef struct TConfigurationPluginPData_ TConfigurationPluginPData;

static NPError
confNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TConfigurationPluginPData *pdata;
	TNSPlugin_Instance *plugin_instance;
	TPageDepot* depot;
	slim_pix outline_pix, outpix;
	TPageEmbed *page_embed;
	slim_handle regobj;
	TBrowserPane* pane;
	TPageOutline* outline;
	TDOMExt_ObjectHolder holder;
	TOipfConfigurationObjectValue* pluginJSData;

	pane = NPN_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	outline = TBrowserPane_PageOutline(pane);

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	page_embed = TPageDepot_LocateItem(depot, plugin_instance->fPageEmbedPix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, plugin_instance->fPageEmbedPix);

	instance->pdata = NPN_MemAlloc(sizeof(TConfigurationPluginPData));
	if (!instance->pdata) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}

	regobj = TDOMExtObjectHolder_FindObjectValue(holder, outline_pix, outline, &outpix);
	if (!regobj)
	{
		regobj = slim_handle_zeroalloc(sizeof(TOipfConfigurationObjectValue));
        pluginJSData = slim_handle_lock(regobj);

		TDOMExt_RegisterInstance(&pluginJSData->fOipfInstanceID, (slim_opaque)regobj, OipfInstanceConfiguration);

        /* Handles needed by events */
		pluginJSData->fEditor = slim_nil;
		pluginJSData->fElementPix = slim_nil;
		slim_handle_unlock(regobj);
	}
    pluginJSData = slim_handle_lock(regobj);
    pluginJSData->fPageEmbedPix = plugin_instance->fPageEmbedPix;
    pluginJSData->fBrowserPane = pane;
    pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pane);
	pluginJSData->fIsAppendedToDOM = slim_true;
	slim_handle_unlock(regobj);
	TDOMExtObjectHolder_RegisterObjectValueByNPP(holder, outpix, outline_pix, outline, instance, regobj);

	pdata = (TConfigurationPluginPData*)instance->pdata;
	pdata->fPluginJSData = regobj;
	pdata->fMIMEType = pluginType;
	pdata->fMessage = SLIM_T("");
	pdata->fNPWindow = slim_nil;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pdata->fConfigurationPluginMouseDownEventListener, argc, argn, argv, SLIM_T("onvideobroadcastmousedown"), 25);
#endif

	/* nf3 compatible window. nf3 dll plugin must call it. */
	/* call it in NPP_New. */
	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);

	return NPERR_NO_ERROR;
}

static NPError
confNPP_Destroy(NPP instance, NPSavedData** save)
{
	TConfigurationPluginPData *p;
	TBrowserPane* pane;
	TDOMExt_ObjectHolder holder;
	slim_bool unregister;
	pane = NPN_BrowserPane(instance);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	p = instance->pdata;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&p->fConfigurationPluginMouseDownEventListener);
#endif
	unregister = TDOMExtObjectHolder_UnregisterObjectValueByNPP(holder, instance, p->fPluginJSData);
	if (unregister)
	{
		TOipfConfigurationObjectValue* pluginjsdata;
		pluginjsdata = slim_handle_lock(p->fPluginJSData);
		TDOMExt_UnregisterInstance(&pluginjsdata->fOipfInstanceID);
		slim_handle_unlock(p->fPluginJSData);
		slim_handle_free(p->fPluginJSData);
	}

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
	TConfigurationPluginPData *p;
	p = instance->pdata;
	p->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
confNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TConfigurationPluginPData *p;
	p = instance->pdata;
	p->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

/* register class */

static slim_bool
TNSPlugin_InitializeConfigurationPluginClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = hbbtvNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeConfigurationPluginClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	hbbtvNPP_Shutdown();
}

slim_bool
TNSPlugin_RegisterConfigurationPluginClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeConfigurationPluginClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeConfigurationPluginClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = confNPP_New;
	plugin_class.fNPPFuncs.destroy = confNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = confNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = confNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = confNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = hbbtvNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = hbbtvNPP_WriteReady;
	plugin_class.fNPPFuncs.write = hbbtvNPP_Write;
	plugin_class.fNPPFuncs.event = slim_nil;
	plugin_class.fNPPFuncs.getvalue = hbbtvNPP_GetValue;

	plugin_class.fName = String_NewCS( cDOMExtOIPFConfigurationPluginClass.fMIMETypeList.fMIMEName[0]);
	plugin_class.fDescription = String_NewCS( cDOMExtOIPFConfigurationPluginClass.fMIMETypeList.fMIMEDescription[0]);
	plugin_class.fMIMEType = String_NewCS( cDOMExtOIPFConfigurationPluginClass.fMIMETypeList.fMIMETypes[0]);
	plugin_class.fSuffixes = String_NewCS( cDOMExtOIPFConfigurationPluginClass.fMIMETypeList.fMIMEExtensions[0]);
	plugin_class.fFileOpenName = String_NewCS( cDOMExtOIPFConfigurationPluginClass.fMIMETypeList.fMIMEFileOpen[0]);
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

slim_bool
OIPFConfigurationPlugin_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_Configuration, in_func, in_argv, slim_nil,slim_nil,SLIM_DOMEXT_CREATIONREASON_NEW_OIPFCONFIGURATION);
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFConfigurationObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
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
			TOipfConfigurationObjectValue* pluginjsdata;
			pluginjsdata = slim_handle_lock(hndl);
			TDOMExt_UnregisterInstance(&pluginjsdata->fOipfInstanceID);
			slim_handle_unlock(hndl);
			slim_handle_free(hndl);
		}
	}
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFConfigurationPluginPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	switch (in_tokenID)
	{
	case SLIM_TKID_DOM1A_configuration:
		{
			TDOMObj obj;
			obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_Configuration, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_ATTR_OIPFCONFIGURATION_CONFIGURATION);
			TDOMValue_SetObj(out_v, engine_class, obj);
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}

static slim_bool
OIPFConfigurationPluginPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* nothing to do here, because class has no mutable properties */
	return slim_true;
}

static void
OIPFConfigurationObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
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
		TOipfConfigurationObjectValue* pluginJSData;
		slim_int ret;
		TPageEditor* fEditor;
		slim_pix fElementPix;

		ret = TDOMObj_GetElementPix2(self, in_obj, &fEditor, &fElementPix);
		if (ret != SLIM_E_OK) {
			return;
		}

		regobj = slim_handle_zeroalloc(sizeof(TOipfConfigurationObjectValue));
		pluginJSData = slim_handle_lock(regobj);
		/* Handles needed by events */
		TDOMObj_GetPane(engine_class, in_obj, &pluginJSData->fBrowserPane);
		pluginJSData->fEditor = fEditor;
		pluginJSData->fElementPix = fElementPix;
		pluginJSData->fPageEmbedPix = slim_nil;
		pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pluginJSData->fBrowserPane);
		pluginJSData->fRefObject = in_obj;

		pluginJSData->fIsAppendedToDOM = slim_false;

		TDOMExt_RegisterInstance(&pluginJSData->fOipfInstanceID, (slim_opaque)regobj, OipfInstanceConfiguration);

		slim_handle_unlock(regobj);
	}
	TDOMExtObjectHolder_RegisterObjectValueByDomObj(holder, outpix, outline_pix, outline, in_obj, regobj);
	TDOMObj_SetObjectValue(engine_class, in_obj, regobj);
}

static void
DOMBind_OIPFConfigurationPluginClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFConfigurationPluginClass =
{
	SLIM_DOM1_IF_ConfigurationPlugin,
	SLIM_OBJCLASS_DOM_EXT_OIPF_CONFIGURATIONPLUGIN, /* fClassID */
	SLIM_T("application/oipfConfiguration"), /* fClassName */
	29, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME, /* fClassType */
	{
		{ SLIM_T("ConfigurationPlugin plugin name") },			/* fMIMEName */
		{ SLIM_T("ConfigurationPlugin plugin description") },	/* fMIMEDescription */
		{ SLIM_T("application/oipfConfiguration") },			/* fMIMETypes */
		{ SLIM_T("conf") },										/* fMIMEExtensions */
		{ SLIM_T("ConfigurationPlugin plugin file (*.conf)") },	/* fMIMEFileOpen */
		1 /* fNumMimeTypes */
	} /* fMIMETypeList */,
	TNSPlugin_RegisterConfigurationPluginClass, /* fPluginRegistrar */
	DOMBind_OIPFConfigurationPluginClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFConfigurationPluginPrototype_Get, /* fAttributesGetter */
	OIPFConfigurationPluginPrototype_Set, /* fAttributesSetter */
	OIPFConfigurationPlugin_New, /* fConstructor */
	OIPFConfigurationObj_Finalize, /* fDestructor */
	OIPFConfigurationObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
