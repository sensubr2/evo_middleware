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

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"

#include <slim/www/npglue.h>

#ifdef SLIM_CONFIG_USE_HBBTV


/* Capabilities plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

static NPError
capaNpp_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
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
		regobj = slim_handle_alloc(sizeof(TCapabilitiesObjectValue));
		pluginJSData = slim_handle_lock(regobj);
		TDOMExt_RegisterInstance(&pluginJSData->oipfInstanceID, (slim_opaque)plugin_instance, OipfInstanceCapabilities);

		pluginJSData->fEditor = slim_nil;
		pluginJSData->fElementPix = slim_nil;

		/* Fields needed by events */
		pluginJSData->fPageEmbedPix = plugin_instance->fPageEmbedPix;
		pluginJSData->fBrowserPane = pane;
		pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pane);
		/* Internal JS object variables */
		pluginJSData->fuserState = OIPF_CAPABILITIES_STATE_INIT;
		pluginJSData->fxmlHttpReqInfo = (slim_opaque)slim_nil;
		slim_handle_unlock(regobj);
	}

	TDOMExtObjectHolder_RegisterObjectValueByNPP(holder, outpix, outline_pix, outline, instance, regobj);

	pluginData = (TCapabilitiesPluginData*)instance->pdata;
	pluginData->fPluginJSData = regobj;
	pluginData->fMIMEType = pluginType;
	pluginData->fMessage = SLIM_T("");

	pluginData->fNPWindow = slim_nil;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pluginData->fCapabilitiesMouseDownEventListener, argc, argn, argv, SLIM_T("onvideobroadcastmousedown"), 25);
#endif

	/* nf3 compatible window. nf3 dll plugin must call it. */
	/* call it in NPP_New. */
	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);

	return NPERR_NO_ERROR;
}

static NPError
capaNpp_Destroy(NPP instance, NPSavedData** save)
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
		TDOMExt_UnregisterInstance(&pluginjsdata->oipfInstanceID);
		slim_handle_unlock(pluginData->fPluginJSData);
		slim_handle_free(pluginData->fPluginJSData);
	}

	NPN_MemFree(pluginData);
	return NPERR_NO_ERROR;
}

static NPError
capaNpp_SetWindow(NPP instance, NPWindow* window)
{
	/* non-visual plugins don't need a window */
	return NPERR_NO_ERROR;
}

static NPError
capaNpp_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TCapabilitiesPluginData *pluginData;
	pluginData = instance->pdata;
	pluginData->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
capaNpp_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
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
	plugin_class.fNPPFuncs.newp = capaNpp_New;
	plugin_class.fNPPFuncs.destroy = capaNpp_Destroy;
	plugin_class.fNPPFuncs.setwindow = capaNpp_SetWindow;
	plugin_class.fNPPFuncs.newstream = capaNpp_NewStream;
	plugin_class.fNPPFuncs.destroystream = capaNpp_DestroyStream;
	plugin_class.fNPPFuncs.asfile = hbbtvNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = hbbtvNPP_WriteReady;
	plugin_class.fNPPFuncs.write = hbbtvNPP_Write;
	plugin_class.fNPPFuncs.event = slim_nil;
	plugin_class.fNPPFuncs.getvalue = hbbtvNPP_GetValue;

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
	SLIM_OIPFCAPABILITIES_XMLCAPABILITIES,
	SLIM_OIPFCAPABILITIES_EXTRA_HD_VIDEO_DECODES,
	SLIM_OIPFCAPABILITIES_EXTRA_SD_VIDEO_DECODES
};

static slim_bool
OIPFCapabilities_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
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
	TDOMObj_SetClass(engine_class, obj, &bind_class->fDOMExtClass[SLIM_DOM_EXT_CAPABILITIES_SEQID]);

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
			TDOMExt_UnregisterInstance(&pluginjsdata->oipfInstanceID);
			slim_handle_unlock(hndl);
			slim_handle_free(hndl);
		}
	}
	TDOMObj_SetObjectValue(in_engine_class, in_obj, slim_nil);
}

#ifdef STB_PATCHES_HBBTV_BOX_COMPAT
slim_int OIPFCapabilities_GetXMLCapabibitiesPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFString *out_xmlCapabilities)
{
	slim_char* funWithXML = SLIM_T("\
<profilelist>\
<parentalcontrol schemes=\"dvb-si urn:mpeg:mpeg7:cs:MPAAParentalRatingCS:2001\">\
true\
</parentalcontrol>\
\
<video_profile type=\"application/vnd.oipf.ContentAccessStreaming+xml\"/>\
<video_profile\
name=\"TS_MPEG2_SD_25_AC3 TS_AVC_HD_25_HEAAC\"\
type=\"video/mpeg\" DRMSystemID=\"urn:dvb:casystemid:19188\"\
transport=\"rtsp-rtp-udp\"\
/>\
<video_profile\
name=\"MP4_MPEG2_SD_25_AC3 MP4_AVC_HD_25_HEAAC\"\
type=\"video/mp4\"\
transport=\"http-get\"\
/>\
<video_profile\
name=\"TS_AVC_HD_25_HEAAC\"\
type=\"application/x-dtcp1\"\
DRMSystemID=\"urn:dvb:casystemid:12348\"\
transport=\"http-get\"\
/>\
<audio_profile name=\"MPEG1_L3\" type=\"audio/mpeg\" transport=\"http-get\"/>\
</profilelist>");
	SLIM_DP(("Peer API call: OIPFCapabilities_GetXMLCapabibitiesPeer"));

	*out_xmlCapabilities = OIPF_AllocateString(funWithXML, slim_strlen(funWithXML));
	if (slim_nil == *out_xmlCapabilities) {
		return SLIM_E_GENERIC;
	}
	return SLIM_E_OK;
}

slim_int OIPFCapabilities_GetExtraHDVideoDecodesPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int *out_amountOfDecodes)
{
	SLIM_DP(("Peer API call: OIPFCapabilities_GetExtraHDVideoDecodesPeer(TOIPFContext [0x%08x], TOIPFInstanceID [0x%08x], slim_int [0x%08x])", in_ctx, in_instance, out_amountOfDecodes));
	*out_amountOfDecodes = 5;
	return SLIM_E_OK;
}
slim_int OIPFCapabilities_GetExtraSDVideoDecodesPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int *out_amountOfDecodes)
{
	SLIM_DP(("Peer API call: OIPFCapabilities_GetExtraSDVideoDecodesPeer(TOIPFContext [0x%08x], TOIPFInstanceID [0x%08x], slim_int [0x%08x])", in_ctx, in_instance, out_amountOfDecodes));
	*out_amountOfDecodes = 5;
	return SLIM_E_OK;
}
#endif /* STB_PATCHES_HBBTV_BOX_COMPAT */




slim_bool
OIPFCapabilitiesPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	slim_char *str = SLIM_T("");
	TDOMObj *xmlDoc = slim_nil;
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
	instanceId = pData->oipfInstanceID;

	switch (in_tokenID)
	{
	case SLIM_TKID_DOM1A_xmlCapabilities:
		{
			OIPFString xmlString = slim_nil;
			slim_int xmlResult;

			if (SLIM_E_OK == OIPFCapabilities_GetXMLCapabibitiesPeer(slim_nil, &instanceId, &xmlString)) {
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
	case SLIM_OIPFCAPABILITIES_EXTRA_HD_VIDEO_DECODES:
		{
			slim_int numVideoDecodes = 0;
			slim_bool result = slim_true;
			if (SLIM_E_OK != OIPFCapabilities_GetExtraHDVideoDecodesPeer(slim_nil, &instanceId, &numVideoDecodes))
			{
				TScriptEngine_SetMemoryError(self);
				result = slim_false;
			}
			slim_handle_unlock(hndl);
			TDOMValue_SetInt(self, out_v, numVideoDecodes);
			return result;
		}
		break;
	case SLIM_OIPFCAPABILITIES_EXTRA_SD_VIDEO_DECODES:
		{
			slim_int numVideoDecodes = 0;
			slim_bool result = slim_true;
			if (SLIM_E_OK != OIPFCapabilities_GetExtraSDVideoDecodesPeer(slim_nil, &instanceId, &numVideoDecodes))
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
		slim_opaque pluginPData = slim_nil;


		regobj = slim_handle_alloc(sizeof(TCapabilitiesObjectValue));
        pluginJSData = slim_handle_lock(regobj);

		TDOMExt_RegisterInstance(&pluginJSData->oipfInstanceID, (slim_opaque)regobj, OipfInstanceVideoBroadcast);

        /* Handles needed by events */
        TDOMObj_GetPane(engine_class, in_obj, &pluginJSData->fBrowserPane);
		TDOMObj_GetElementPix2(in_engine, in_obj, &pluginJSData->fEditor, &pluginJSData->fElementPix);
        pluginJSData->fPageEmbedPix = slim_nil;
        pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pluginJSData->fBrowserPane);

		pluginJSData->fuserState = OIPF_CAPABILITIES_STATE_INIT;
		pluginJSData->fxmlHttpReqInfo = (slim_opaque)slim_nil;
        slim_handle_unlock(regobj);
	}
	TDOMExtObjectHolder_RegisterObjectValueByDomObj(holder, outpix, outline_pix, outline, in_obj, regobj);
	TDOMObj_SetObjectValue(engine_class, in_obj, regobj);

}

static void
DOMBind_OIPFCapabilitiesClass_Init(TDOMObjClass *in_class)
{
}

#ifdef STB_PATCHES_HBBTV_BOX_COMPAT
slim_int OIPFCapabilities_HasCapabilityPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_profileName, slim_bool *out_result)
{
	SLIM_DP(("Peer API call: OIPFCapabilities_HasCapabilityPeer"));
	if (slim_strcmp(in_profileName, SLIM_T(("OITF_SDEU_UIPROF"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
	if (slim_strcmp(in_profileName, SLIM_T(("OITF_SD60_UIPROF"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("OITF_SDUS_UIPROF"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("OITF_HD_UIPROF"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("OITF_FULL_HD_UIPROF"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+TRICKMODE"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+AVCAD"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}

	if (slim_strcmp(in_profileName, SLIM_T(("+DL"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
	
	if (slim_strcmp(in_profileName, SLIM_T(("+IPTV_SDS"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+IPTV_URI"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+ANA"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
	
	if (slim_strcmp(in_profileName, SLIM_T(("+DVB_C"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+DVB_T"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+DVB_S"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+DVB_C2"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+DVB_T2"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+DVB_S2"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+ISDB_C"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+ISDB_T"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+ISDB_S"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+META_BCG"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+META_EIT"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+META_SI"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+ITV_KEYS"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+CONTROLLED"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+PVR"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
	
	if (slim_strcmp(in_profileName, SLIM_T(("+DRM"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
	
	if (slim_strcmp(in_profileName, SLIM_T(("+IMS"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
	
	if (slim_strcmp(in_profileName, SLIM_T(("+SVG"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
	
	if (slim_strcmp(in_profileName, SLIM_T(("+POINTER"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
		
	if (slim_strcmp(in_profileName, SLIM_T(("+POLLNOTIF"))) == 0) {
		*out_result = slim_true;
		return SLIM_E_OK;
	}
	out_result = slim_false;
	return SLIM_E_OK;
}
#endif /* STB_PATCHES_HBBTV_BOX_COMPAT */


void
OIPFCapabilitiesPrototype_hasCapability(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int paramcount = 0;
	TDOMValue v;
	slim_bool result;
	TJSString jsstringParam;
	slim_bool capabilityFlag = slim_false;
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
	instanceId = pData->oipfInstanceID;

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
		{ SLIM_T("application/oipfCapabilities") },
		{ SLIM_T("ac") },
		{ SLIM_T("capabilities file (*.ac)") },
		1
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
