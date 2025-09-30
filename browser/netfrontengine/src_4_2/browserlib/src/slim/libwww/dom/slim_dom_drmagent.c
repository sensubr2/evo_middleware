/*
	slim_dom_ext_drmagent.c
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


/* DRM agent plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDRMAgentClass;

static NPError
drmagentNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TDRMAgentPluginData *pluginData;
	TNSPlugin_Instance *plugin_instance;
	TPageDepot* depot;
	slim_pix outline_pix, outpix;
	TPageEmbed *page_embed;
	slim_handle regobj;
	TBrowserPane* pane;
	TPageOutline* outline;
	TDOMExt_ObjectHolder holder;
	TDRMAgentObjectValue* pluginJSData;

	pane = NPN_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	outline = TBrowserPane_PageOutline(pane);

	plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	page_embed = TPageDepot_LocateItem(depot, plugin_instance->fPageEmbedPix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, plugin_instance->fPageEmbedPix);

	instance->pdata = NPN_MemAlloc(sizeof(TDRMAgentPluginData));
	if (!instance->pdata) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}

	regobj = TDOMExtObjectHolder_FindObjectValue(holder, outline_pix, outline, &outpix);
	if (!regobj)
	{
		regobj = slim_handle_zeroalloc(sizeof(TDRMAgentObjectValue));
		pluginJSData = slim_handle_lock(regobj);

		/* Handles needed by events */
		pluginJSData->fEditor = slim_nil;
		pluginJSData->fElementPix = slim_nil;

		TDOMExt_RegisterInstance(&pluginJSData->fOipfInstanceID, (slim_opaque)regobj, OipfInstanceDRMAgent);
		slim_handle_unlock(regobj);
	}
    pluginJSData = slim_handle_lock(regobj);
    pluginJSData->fPageEmbedPix = plugin_instance->fPageEmbedPix;
    pluginJSData->fBrowserPane = pane;
    pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pane);
	pluginJSData->fIsAppendedToDOM = slim_true;
    slim_handle_unlock(regobj);
	TDOMExtObjectHolder_RegisterObjectValueByNPP(holder, outpix, outline_pix, outline, instance, regobj);

	pluginData = (TDRMAgentPluginData*)instance->pdata;
	pluginData->fPluginJSData = regobj;
	pluginData->fMIMEType = pluginType;
	pluginData->fMessage = SLIM_T("");
	pluginData->fNPWindow = slim_nil;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pluginData->fDRMMsgResultListener, argc, argn, argv, SLIM_T("onDRMMessageResult"), 18);
#endif

	/* nf3 compatible window. nf3 dll plugin must call it. */
	/* call it in NPP_New. */
	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);

	return NPERR_NO_ERROR;
}

static NPError
drmagentNPP_Destroy(NPP instance, NPSavedData** save)
{
	TDRMAgentPluginData *pluginData;
	TBrowserPane* pane;
	TDOMExt_ObjectHolder holder;
	slim_bool unregister;
	pane = NPN_BrowserPane(instance);
	holder = TDOMExt_GetObjectHolderByPane(pane);
	pluginData = instance->pdata;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&pluginData->fDRMMsgResultListener);
 #endif
	unregister = TDOMExtObjectHolder_UnregisterObjectValueByNPP(holder, instance, pluginData->fPluginJSData);
	if (unregister)
	{
		TDRMAgentObjectValue* pluginjsdata;
		pluginjsdata = slim_handle_lock(pluginData->fPluginJSData);
		TDOMExt_UnregisterInstance(&pluginjsdata->fOipfInstanceID);
		slim_handle_unlock(pluginData->fPluginJSData);
		slim_handle_free(pluginData->fPluginJSData);
	}

	NPN_MemFree(pluginData);
	return NPERR_NO_ERROR;
}

static NPError
drmagentNPP_SetWindow(NPP instance, NPWindow* window)
{
	/* non-visual plugins don't need a window */
	return NPERR_NO_ERROR;
}

static NPError
drmagentNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TDRMAgentPluginData *pluginData;
	pluginData = instance->pdata;
	pluginData->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
drmagentNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TDRMAgentPluginData *pluginData;
	pluginData = instance->pdata;
	pluginData->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

/* register class */

static slim_bool
TNSPlugin_InitializeDRMAgentClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = hbbtvNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeDRMAgentClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	hbbtvNPP_Shutdown();
}

slim_bool
TNSPlugin_RegisterDRMAgentClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeDRMAgentClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeDRMAgentClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = drmagentNPP_New;
	plugin_class.fNPPFuncs.destroy = drmagentNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = drmagentNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = drmagentNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = drmagentNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = hbbtvNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = hbbtvNPP_WriteReady;
	plugin_class.fNPPFuncs.write = hbbtvNPP_Write;
	plugin_class.fNPPFuncs.event = slim_nil;
	plugin_class.fNPPFuncs.getvalue = hbbtvNPP_GetValue;

	plugin_class.fName = String_NewCS( cDOMExtOIPFDRMAgentClass.fMIMETypeList.fMIMEName[0]);
	plugin_class.fDescription = String_NewCS( cDOMExtOIPFDRMAgentClass.fMIMETypeList.fMIMEDescription[0]);
	plugin_class.fMIMEType = String_NewCS( cDOMExtOIPFDRMAgentClass.fMIMETypeList.fMIMETypes[0]);
	plugin_class.fSuffixes = String_NewCS( cDOMExtOIPFDRMAgentClass.fMIMETypeList.fMIMEExtensions[0]);
	plugin_class.fFileOpenName = String_NewCS( cDOMExtOIPFDRMAgentClass.fMIMETypeList.fMIMEFileOpen[0]);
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
OIPFDRMAgent_ProcessDownloadParam(TScriptEngine in_engine, TDOMObj in_obj, TDOMArgs* in_argv, slim_int in_position, TString* out_sameinstance)
{
	TDOMValue v;
	TScriptEngineClass *engine_class;
	TDOMObjClass *obj_class;
	TDOMObj param;
	slim_handle hndl;
	TDownloadObjectValue* pData;
	slim_char* strProperty = slim_nil;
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
	if (obj_class->fID != SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOAD) {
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

static slim_bool
OIPFDRMAgent_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	return slim_true;
}

static void
OIPFDRMAgentObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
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
		TDRMAgentObjectValue* pluginJSData;
		slim_int ret;
		TPageEditor* fEditor;
		slim_pix fElementPix;

		ret = TDOMObj_GetElementPix2(self, in_obj, &fEditor, &fElementPix);
		if (ret != SLIM_E_OK) {
			return;
		}

		regobj = slim_handle_zeroalloc(sizeof(TDRMAgentObjectValue));
		pluginJSData = slim_handle_lock(regobj);

		/* Handles needed by events */
		TDOMObj_GetPane(engine_class, in_obj, &pluginJSData->fBrowserPane);
		pluginJSData->fEditor = fEditor;
		pluginJSData->fElementPix = fElementPix;
		pluginJSData->fPageEmbedPix = slim_nil;
		pluginJSData->fBrowserWindow = TBrowserPane_BrowserWindow(pluginJSData->fBrowserPane);
		pluginJSData->fRefObject = in_obj;

		pluginJSData->fIsAppendedToDOM = slim_false;
		TDOMExt_RegisterInstance(&pluginJSData->fOipfInstanceID, (slim_opaque)regobj, OipfInstanceDRMAgent);

		slim_handle_unlock(regobj);
	}
	TDOMExtObjectHolder_RegisterObjectValueByDomObj(holder, outpix, outline_pix, outline, in_obj, regobj);
	TDOMObj_SetObjectValue(engine_class, in_obj, regobj);
}

static void
OIPFDRMAgentObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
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
			TDRMAgentObjectValue* pluginjsdata;
			pluginjsdata = slim_handle_lock(hndl);
			TDOMExt_UnregisterInstance(&pluginjsdata->fOipfInstanceID);
			slim_handle_unlock(hndl);
			slim_handle_free(hndl);
		}
	}
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}


/*ToDo*/
/*START ---move to event part*/
/*
onDRMMessageResult( String msgID, String resultMsg, slim_int resultCode )
{

}
*/


void
OIPFDrmAgentPrototype_sendDRMMessage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMString msgTypeParam;
	TDOMString msgParam;
	TDOMString drmSystemIdParam;
	TDOMString result;
	slim_int errPeer;
	slim_char *msgType;
	slim_char *msg;
	slim_char *drmSystemId;
	TString msgId;
	TDRMAgentObjectValue *pData = slim_nil;
	slim_handle hndl = slim_nil;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	
    /* Check number of arguments */
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 3)) {
		return;
	}
    /* Check types of arguments */
	if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 0, &msgTypeParam)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 1, &msgParam)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 2, &drmSystemIdParam)) {
		return;
	}
	
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pData = (TDRMAgentObjectValue*)slim_handle_lock(hndl);
	
	msgType = TDOMString_Lock(msgTypeParam);
	msg = TDOMString_Lock(msgParam);
	drmSystemId = TDOMString_Lock(drmSystemIdParam);
	
	errPeer = OIPFDRMAgent_SendDRMMessagePeerWrapper(slim_nil, &(pData->fOipfInstanceID), msgType, msg, drmSystemId, (OIPFString*)&msgId);
	
	slim_handle_unlock(hndl);
	
	if (errPeer != SLIM_E_OK || msgId == slim_nil) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	TDOMString_Unlock(msgTypeParam);
	TDOMString_Unlock(msgParam);
	TDOMString_Unlock(drmSystemIdParam);
	
	result = DOMString_NewTS(msgId);
	TString_Delete(msgId);
	
	if (!result) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TScriptEngine_SetReturn_DOMString(in_engine, result);
}

/*ToDo:*/ 
/*  implement properties / events
onContentPurchase (Integer cpEventID, String DRMSystemID)
onContentPurchaseMessageReceived( Integer messageNb, String messageBytes, String DRMSystemID )
*/

/* calls OIPFDRMAgent_SendContentPurchaseMessagePeer(...) and passes the result to the script engine*/
void OIPFDrmAgentPrototype_sendContentPurchaseMessage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int messageNbParam;
	TDOMString messageBytesParam;
	TDOMString drmSystemIdParam;
	
	slim_int messageNb;
	slim_char *messageBytes;
	slim_char *drmSystemId;
	
	slim_int result;
	
	TDRMAgentObjectValue *pData = slim_nil;
	slim_handle hndl = slim_nil;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	
	/* Check number of arguments */
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 3)) {
		return;
	}
	/* Check types of arguments */
	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 0, &messageNbParam)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 1, &messageBytesParam)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 2, &drmSystemIdParam)) {
		return;
	}
	
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pData = (TDRMAgentObjectValue*)slim_handle_lock(hndl);
	
	messageNb = messageNbParam;
	messageBytes = TDOMString_Lock(messageBytesParam);
	drmSystemId = TDOMString_Lock(drmSystemIdParam);
	result = OIPFDRMAgent_SendContentPurchaseMessagePeerWrapper(slim_nil, &(pData->fOipfInstanceID), messageNb, messageBytes, drmSystemId);
	/* result should be a state of 0,1,2,3 */
	slim_handle_unlock(hndl);
	
	TDOMString_Unlock(messageBytesParam);
	TDOMString_Unlock(drmSystemIdParam);
	
	TScriptEngine_SetReturn_long(in_engine, result);
}

slim_bool
OIPFDRMAgentPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	/*class has no properties to get*/
	return slim_true;
}

static slim_bool
OIPFDRMAgentPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* nothing to do here, because class has no mutable properties */
	return slim_true;
}

static void
DOMBind_OIPFDRMAgentClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDRMAgentClass =
{
	SLIM_DOM1_IF_DrmAgent,
	SLIM_OBJCLASS_DOM_EXT_OIPF_DRMAGENT, /*fClassID*/
	SLIM_OBJCLASS_DOM_EXT_OIPF_DRMAGENT_NAME,	/*fClassName*/
	24, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME, /* fClassType */
	/*fMIMETypeList*/
	{
		{ SLIM_T("DRMAgent") },						/* fMIMEName */
		{ SLIM_T("DRMAgent for plugin for NF") },	/* fMIMEDescription */
		{ SLIM_OBJCLASS_DOM_EXT_OIPF_DRMAGENT_NAME },		/* fMIMETypes */
		{ SLIM_T("dcf") },							/* fMIMETypes */
		{ SLIM_T("DRMAgent plugin file (*.dcf)") },	/* fMIMEExtensions */
		1 /* fNumMimeTypes */
	}, /* fMIMETypeList */
	TNSPlugin_RegisterDRMAgentClass, /* fPluginRegistrar */
	DOMBind_OIPFDRMAgentClass_Init, /*fInitializer*/
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFDRMAgentPrototype_Get, /* fAttributesGetter */
	OIPFDRMAgentPrototype_Set, /* fAttributesSetter */
	OIPFDRMAgent_New, /* fConstructor */
	OIPFDRMAgentObj_Finalize, /* fDestructor */
	OIPFDRMAgentObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};


#endif /* SLIM_CONFIG_USE_HBBTV */
