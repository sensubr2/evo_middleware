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

#include <slim/hbbtv/oipfpeer.h>
#include "oipf_peerwrapper.h"

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"

#include <slim/www/npglue.h>

#ifdef SLIM_CONFIG_USE_HBBTV

/* Capabilities plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFCapabilitiesClass;

static NPError
capaNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TCapabilitiesPluginData *pluginData;
	TNSPlugin_Instance *plugin_instance;
	TPageDepot* depot;
	slim_pix outline_pix, outpix;
	TPageEmbed *page_embed;
	slim_handle regobj;
	TBrowserPane* pane;
	TPageOutline* outline;
	TDOMExt_ObjectHolder holder;
	TCapabilitiesObjectValue* pluginJSData;

	pane = NPN_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	outline = TBrowserPane_PageOutline(pane);

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	page_embed = TPageDepot_LocateItem(depot, plugin_instance->fPageEmbedPix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, plugin_instance->fPageEmbedPix);

	instance->pdata = NPN_MemAlloc(sizeof(TCapabilitiesPluginData));
	if (!instance->pdata) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}
	
	regobj = TDOMExtObjectHolder_FindObjectValue(holder, outline_pix, outline, &outpix);
	if (!regobj)
	{
		regobj = slim_handle_zeroalloc(sizeof(TCapabilitiesObjectValue));	
		pluginJSData = slim_handle_lock(regobj);

		pluginJSData->fEditor = slim_nil;
		pluginJSData->fElementPix = slim_nil;

		/* Fields needed by events */
		pluginJSData->fPageEmbedPix = plugin_instance->fPageEmbedPix;
		pluginJSData->fBrowserPane = pane;
		pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pane);
		/* Internal JS object variables */
		pluginJSData->fuserState = OIPF_CAPABILITIES_STATE_INIT;
		pluginJSData->fxmlHttpReqInfo = (slim_opaque)slim_nil;
		
		pluginJSData->fOipfInstanceID.fBrowserPane = pluginJSData->fBrowserPane;
		pluginJSData->fOipfInstanceID.fBrowserWindow = pluginJSData->fBrowserWindow;

		TDOMExt_RegisterInstance(&pluginJSData->fOipfInstanceID, (slim_opaque)plugin_instance, OipfInstanceCapabilities);

		slim_handle_unlock(regobj);
	}

	TDOMExtObjectHolder_RegisterObjectValueByNPP(holder, outpix, outline_pix, outline, instance, regobj);

	pluginData = (TCapabilitiesPluginData*)instance->pdata;
	pluginData->fPluginJSData = regobj;
	pluginData->fMIMEType = pluginType;
	pluginData->fMessage = SLIM_T("");
	pluginData->fNPWindow = slim_nil;
	pluginJSData = slim_handle_lock(regobj);
	pluginJSData->fIsAppendedToDOM = slim_true;
	slim_handle_unlock(regobj);

	#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pluginData->fCapabilitiesMouseDownEventListener, argc, argn, argv, SLIM_T("onvideobroadcastmousedown"), 25);
#endif

	/* nf3 compatible window. nf3 dll plugin must call it. */
	/* call it in NPP_New. */
	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);

	return NPERR_NO_ERROR;
}

static NPError
capaNPP_Destroy(NPP instance, NPSavedData** save)
{
	TCapabilitiesPluginData *pluginData;
	TBrowserPane* pane;
	TDOMExt_ObjectHolder holder;
	slim_bool unregister;
	pane = NPN_BrowserPane(instance);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	pluginData = instance->pdata;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&pluginData->fCapabilitiesMouseDownEventListener);
#endif
	unregister = TDOMExtObjectHolder_UnregisterObjectValueByNPP(holder, instance, pluginData->fPluginJSData);
	if (unregister)
	{
		TCapabilitiesObjectValue* pluginjsdata;
		pluginjsdata = slim_handle_lock(pluginData->fPluginJSData);
		TDOMExt_UnregisterInstance(&pluginjsdata->fOipfInstanceID);
		slim_handle_unlock(pluginData->fPluginJSData);
		slim_handle_free(pluginData->fPluginJSData);
	}

	NPN_MemFree(pluginData);
	return NPERR_NO_ERROR;
}

static NPError
capaNPP_SetWindow(NPP instance, NPWindow* window)
{
	/* non-visual plugins don't need a window */
	return NPERR_NO_ERROR;
}

static NPError
capaNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TCapabilitiesPluginData *pluginData;
	pluginData = instance->pdata;
	pluginData->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
capaNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TCapabilitiesPluginData *pluginData;
	pluginData = instance->pdata;
	pluginData->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

/* register class */

static slim_bool
TNSPlugin_InitializeCapabilitiesClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = hbbtvNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeCapabilitiesClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	hbbtvNPP_Shutdown();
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
	plugin_class.fNPPFuncs.newp = capaNPP_New;
	plugin_class.fNPPFuncs.destroy = capaNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = capaNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = capaNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = capaNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = hbbtvNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = hbbtvNPP_WriteReady;
	plugin_class.fNPPFuncs.write = hbbtvNPP_Write;
	plugin_class.fNPPFuncs.event = slim_nil;
	plugin_class.fNPPFuncs.getvalue = hbbtvNPP_GetValue;

	plugin_class.fName = String_NewCS( cDOMExtOIPFCapabilitiesClass.fMIMETypeList.fMIMEName[0]);
	plugin_class.fDescription = String_NewCS( cDOMExtOIPFCapabilitiesClass.fMIMETypeList.fMIMEDescription[0]);
	plugin_class.fMIMEType = String_NewCS( cDOMExtOIPFCapabilitiesClass.fMIMETypeList.fMIMETypes[0]);
	plugin_class.fSuffixes = String_NewCS( cDOMExtOIPFCapabilitiesClass.fMIMETypeList.fMIMEExtensions[0]);
	plugin_class.fFileOpenName = String_NewCS( cDOMExtOIPFCapabilitiesClass.fMIMETypeList.fMIMEFileOpen[0]);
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
	SLIM_OIPFCAPABILITIES_XMLCAPABILITIES,
	SLIM_OIPFCAPABILITIES_EXTRA_HD_VIDEO_DECODES,
	SLIM_OIPFCAPABILITIES_EXTRA_SD_VIDEO_DECODES
};

static slim_bool
OIPFCapabilities_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	return slim_true;
}

static void
OIPFCapabilitiesObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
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
			TCapabilitiesObjectValue* pluginjsdata;
			pluginjsdata = slim_handle_lock(hndl);
			TDOMExt_UnregisterInstance(&pluginjsdata->fOipfInstanceID);
			slim_handle_unlock(hndl);
			slim_handle_free(hndl);
		}
	}
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFCapabilitiesPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	slim_char *str = SLIM_T("");
	slim_handle hndl = slim_nil;
	TCapabilitiesObjectValue* pData;
	TOIPFInstanceID instanceId;

	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl) {
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}
	pData = (TCapabilitiesObjectValue*)slim_handle_lock(hndl);
	instanceId = pData->fOipfInstanceID;

	switch (in_tokenID)
	{
	case SLIM_TKID_DOM1A_xmlCapabilities:
		{
			OIPFString xmlString = slim_nil;
			slim_int xmlResult;

			if (SLIM_E_OK == OIPFCapabilities_GetXMLCapabibitiesPeerWrapper(slim_nil, &instanceId, &xmlString)) {
				str = TString_Lock(xmlString);
				if (str != slim_nil && 0 < slim_strlen(str)) {
					TCapabilitiesObjectValue *pdata;
					slim_handle hndl = slim_nil;

					hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
					pdata = (TCapabilitiesObjectValue*)slim_handle_lock(hndl);

					xmlResult = HbbTVCapabilities_createXMLDocument(self, str, pdata, out_v);
					TString_Unlock(xmlString);
					slim_handle_unlock(hndl);

					switch (xmlResult) {
					case OIPF_CAPABILITIES_CREATEXML_WOULDBLOCK:
						return slim_false;

					case OIPF_CAPABILITIES_CREATEXML_FALSE:
						return slim_false;

					case OIPF_CAPABILITIES_CREATEXML_TRUE:
						return slim_true;
						break;

					default:
						SLIM_ASSERT(slim_false);
						return slim_false;
					}
				} else {
					TDOMValue_SetNull(out_v);
				}
			}

			slim_handle_unlock(hndl);
		}
		break;
	case SLIM_TKID_DOM1A_extraHDVideoDecodes:
		{
			slim_int numVideoDecodes = 0;
			slim_bool result = slim_true;
			if (SLIM_E_OK != OIPFCapabilities_GetExtraHDVideoDecodesPeerWrapper(slim_nil, &instanceId, &numVideoDecodes))
			{
				TScriptEngine_SetMemoryError(self);
				result = slim_false;
			}
			slim_handle_unlock(hndl);
			TDOMValue_SetInt(self, out_v, numVideoDecodes);
			return result;
		}
		break;
	case SLIM_TKID_DOM1A_extraSDVideoDecodes:
		{
			slim_int numVideoDecodes = 0;
			slim_bool result = slim_true;
			if (SLIM_E_OK != OIPFCapabilities_GetExtraSDVideoDecodesPeerWrapper(slim_nil, &instanceId, &numVideoDecodes))
			{
				TScriptEngine_SetMemoryError(self);
				result = slim_false;
			}
			slim_handle_unlock(hndl);
			TDOMValue_SetInt(self, out_v, numVideoDecodes);
			return result;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return slim_true;
}

static slim_bool
OIPFCapabilitiesPrototype_Set(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* class doesn't have any mutable properties, hence nothing has to do here. */
	return slim_true;
}

static void
OIPFCapabilitiesObj_Creator(TScriptEngine in_engine, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TCapabilitiesObjectValue* pluginJSData;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);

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
		slim_int ret;
		TPageEditor* fEditor;
		slim_pix fElementPix;

		ret = TDOMObj_GetElementPix2(in_engine, in_obj, &fEditor, &fElementPix);
		if (ret != SLIM_E_OK) {
			return;
		}

		regobj = slim_handle_zeroalloc(sizeof(TCapabilitiesObjectValue));
		pluginJSData = slim_handle_lock(regobj);


		/* Handles needed by events */
		TDOMObj_GetPane(engine_class, in_obj, &pluginJSData->fBrowserPane);
		pluginJSData->fEditor = fEditor;
		pluginJSData->fElementPix = fElementPix;
		pluginJSData->fPageEmbedPix = slim_nil;
		pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pluginJSData->fBrowserPane);
		pluginJSData->fRefObject = in_obj;
		pluginJSData->fuserState = OIPF_CAPABILITIES_STATE_INIT;
		pluginJSData->fxmlHttpReqInfo = (slim_opaque)slim_nil;
		pluginJSData->fIsAppendedToDOM = slim_false;

		pluginJSData->fOipfInstanceID.fBrowserPane = pluginJSData->fBrowserPane;
		pluginJSData->fOipfInstanceID.fBrowserWindow = pluginJSData->fBrowserWindow;

		TDOMExt_RegisterInstance(&pluginJSData->fOipfInstanceID, (slim_opaque)regobj, OipfInstanceVideoBroadcast);
		slim_handle_unlock(regobj);
	}
	TDOMExtObjectHolder_RegisterObjectValueByDomObj(holder, outpix, outline_pix, outline, in_obj, regobj);
	TDOMObj_SetObjectValue(engine_class, in_obj, regobj);

}

static void
DOMBind_OIPFCapabilitiesClass_Init(TDOMObjClass *in_class)
{
}

void
OIPFCapabilitiesPrototype_hasCapability(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue v;
	slim_bool result;
	TJSString jsstringParam;
	slim_handle hndl = slim_nil;
	TCapabilitiesObjectValue* pData;
	TOIPFInstanceID instanceId;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);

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
	jsstringParam = TDOMValue_MakeDOMString(in_engine, &v);

	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	pData = (TCapabilitiesObjectValue*)slim_handle_lock(hndl);
	instanceId = pData->fOipfInstanceID;

	OIPFCapabilities_HasCapabilityPeer(slim_nil, &instanceId, TJSString_Lock(jsstringParam), &result);
	TScriptEngine_SetReturn_boolean(in_engine, result);
	TJSString_Unlock(jsstringParam);
	slim_handle_unlock(hndl);
}


SLIM_ROM TDOMExtClassEntry cDOMExtOIPFCapabilitiesClass =
{
	SLIM_DOM1_IF_Capabilities,
	SLIM_OBJCLASS_DOM_EXT_OIPF_CAPABILITIES, /* fClassID */
	SLIM_T("application/oipfCapabilities"), /* fClassName */
	28, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME, /* fClassType */
	{
		{ SLIM_T("Capabilities plugin name") },			/* fMIMEName */
		{ SLIM_T("Capabilities plugin description") },	/* fMIMEDescription */
		{ SLIM_T("application/oipfCapabilities") },		/* fMIMETypes */
		{ SLIM_T("capa") },								/* fMIMEExtensions */
		{ SLIM_T("Capabilities plugin file (*.conf)") },/* fMIMEFileOpen */
		1 /* fNumMimeTypes */
    } /* fMIMETypeList */,
	TNSPlugin_RegisterCapabilitiesClass, /* fPluginRegistrar */
	DOMBind_OIPFCapabilitiesClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFCapabilitiesPrototype_Get, /* fAttributesGetter */
	OIPFCapabilitiesPrototype_Set, /* fAttributesSetter */
	OIPFCapabilities_New, /* fConstructor */
	OIPFCapabilitiesObj_Finalize, /* fDestructor */
	OIPFCapabilitiesObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
