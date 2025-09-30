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

#ifdef SLIM_CONFIG_USE_HBBTV

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"
#include <slim/hbbtv/oipfpeer.h>

#include <slim/libwww.h>
#include <slim/www/npglue.h>




/* DownloadManager plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

static NPError
dmNPP_Initialize(void)
{
	return NPERR_NO_ERROR;
}

static void
dmNPP_Shutdown(void)
{
}

static NPError
dmNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TDownloadManagerPData *pdata;
	TURLString url;
	slim_int charset;
	slim_int err;

	TDOMExt_RegisterInstance(instance, OipfInstanceDownloadManager);
	instance->pdata = NPN_MemAlloc(sizeof(TDownloadManagerPData));
	if (!instance->pdata) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}

	pdata = (TDownloadManagerPData*)instance->pdata;
	pdata->fMIMEType = pluginType;
	pdata->fMessage = SLIM_T("");
	pdata->fNPWindow = slim_nil;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pdata->fDownloadManagerMouseDownEventListener, argc, argn, argv, SLIM_T("ondownloadmanagermousedown"), 25);
#endif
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
	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);
	
	return NPERR_NO_ERROR;
}

static NPError
dmNPP_Destroy(NPP instance, NPSavedData** save)
{
	TDownloadManagerPData *p;
	p = instance->pdata;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&p->fDownloadManagerMouseDownEventListener);
#endif
	TDOMExt_UnregisterInstance(instance);
	NPN_MemFree(p);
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
	TDownloadManagerPData *p;
	p = instance->pdata;
	p->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
dmNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TDownloadManagerPData *p;
	p = instance->pdata;
	p->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

static int32
dmNPP_WriteReady(NPP instance, NPStream* stream)
{
	return 65536;
}

static int32
dmNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	return len;
}

static void
dmNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
{
	void *buffer;
	int32 len;
	buffer = APA_LockStream(instance, stream, &len);
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", (slim_int)len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + (slim_int)len - 20));
	}
	APA_UnlockStream(instance, stream);
}

static NPError
dmNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError err = NPERR_NO_ERROR;
#ifdef SLIM_CONFIG_DOM
	TNDCObjectInfo object;

    if (variable == NPPVpluginNF3DirectConnect) {
		slim_memset(&object, 0, sizeof(object));
		object.fMethods = 0;
		object.fMethodList = slim_nil;
		object.fProps = 0;
		object.fPropList = slim_nil;
		object.fUserData = (slim_opaque)SLIM_T("object userdata");
		err = APA_RegisterNDCObject(instance, &object);
    } else
#endif
		err = NPERR_GENERIC_ERROR;

    return err;
}

/* register class */

static slim_bool
TNSPlugin_InitializeDownloadManagerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = dmNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeDownloadManagerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	dmNPP_Shutdown();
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
	plugin_class.fNPPFuncs.asfile = dmNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = dmNPP_WriteReady;
	plugin_class.fNPPFuncs.write = dmNPP_Write;
	plugin_class.fNPPFuncs.event = slim_nil;
	plugin_class.fNPPFuncs.getvalue = dmNPP_GetValue;

	plugin_class.fName = String_NewCS(SLIM_T("DownloadManager plugin name"));
	plugin_class.fDescription = String_NewCS(SLIM_T("DownloadManager plugin description"));
	plugin_class.fMIMEType = String_NewCS(SLIM_T("application/oipfDownloadManager"));
	plugin_class.fSuffixes = String_NewCS(SLIM_T("dm")); /* delimit by spaces or a comma. */
	plugin_class.fFileOpenName = String_NewCS(SLIM_T("DownloadManager plugin file (*.dm)"));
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
 	SLIM_OIPFDOWNLOADMANAGER_ONDOWNLOADSTATECHANGE,
 	SLIM_OIPFDOWNLOADMANAGER_DISCINFO
};

static slim_bool
OIPFDownloadManager_GetOIPFInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID* out_instanceID) {
	
	if (SLIM_E_OK != TDOMExt_GetOIPFInstanceID(in_engine, in_obj, out_instanceID)) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	}
	
	return slim_true;
	
}

static slim_bool
TDOMUtil_processDOMArg_Undefined(TScriptEngine in_engine, TDOMArgs *in_argv, slim_int in_position)
{
	TDOMValue v;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);
	
	if (!TDOMValue_IsUndefined(&v)) {
		return slim_false;
	}
	return slim_true;
}

static void
OIPFDownloadManagerPrototype_createFilteredList(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TOIPFInstanceID instanceId;
	TDOMObj obj;
	TDOMValue value;
	TDownloadManagerPData *pData = slim_nil;
	slim_int peerDownloadCount = 0;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMExtValuePassFilteredList fValuePass;
	slim_int err;

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	
	if (err == SLIM_E_WOULDBLOCK)
		return;
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!OIPFDownloadManager_GetOIPFInstanceID(in_engine, in_obj, &instanceId)) {
		return;
	}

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

	TDOMObj_DOMValue(engine_class, in_obj, &value);
	pData = (TDownloadManagerPData*)TDOMValue_UserData(&value);

	if (!pData) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
		return;
	}

	obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM_EXT_DOWNLOADCOLLECTION_SEQID, slim_nil, in_obj, (slim_opaque)&fValuePass, SLIM_DOMEXT_CREATIONREASON_DOWNLOADMANAGER_CREATEFILTEREDLIST);
	if (!obj) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
		return;
	}
	
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return;
}

static void
OIPFDownloadManagerPrototype_getDownloads(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TOIPFInstanceID instanceId;
	TDOMObj obj;
	TDownloadManagerPData *pData = slim_nil;
	slim_int peerDownloadCount = 0;
	slim_int err;
	slim_int paramcount = 0;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_char *idParam = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	
	if (!pData) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	if (!TDOMUtil_checkDOMArgCountRange(in_engine, in_argv, 0, 1, &paramcount)) {
		return;
	}
	
	if (paramcount == 0) {
		idParam = SLIM_T((""));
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

	if (!OIPFDownloadManager_GetOIPFInstanceID(in_engine, in_obj, &instanceId)) {
		return;
	}
	
	obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM_EXT_DOWNLOADCOLLECTION_SEQID, slim_nil, in_obj, (slim_opaque)idParam, SLIM_DOMEXT_CREATIONREASON_DOWNLOADMANAGER_GETDOWNLOADS);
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
	TDOMValue value;
	slim_handle hndl;
	TDownloadPData* pData;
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
	TDOMObj_DOMValue(engine_class, param, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);
	if (!hndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	}
	
	pData = slim_handle_lock(hndl);
	*out_sameinstance = (TString)pData->fDownload.fId;
	slim_handle_unlock(hndl);
	
	return slim_true;
}

static void
OIPFDownloadManagerPrototype_pause(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_bool result;
	slim_char *downloadid;
	TString id;
	slim_int err;
	TDownloadManagerPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	
	if (!OIPFDownloadManager_ProcessDownloadParam(in_engine, in_obj, in_argv, 0, &id)) {
		return;
	}
	
	downloadid = TString_Lock(id);
	result = OIPFDownloadManager_PausePeer(slim_nil, slim_nil, downloadid);
	TString_Unlock(id);

	TScriptEngine_SetReturn_boolean(in_engine, result);
}

static void
OIPFDownloadManagerPrototype_remove(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_bool result;
	slim_char *downloadid;
	TString id;
	slim_int err;
	TDownloadManagerPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	
	if (!OIPFDownloadManager_ProcessDownloadParam(in_engine, in_obj, in_argv, 0, &id)) {
		return;
	}
	
	downloadid = TString_Lock(id);
	result = OIPFDownloadManager_RemovePeer(slim_nil, slim_nil, downloadid);
	TString_Unlock(id);
	
	TScriptEngine_SetReturn_boolean(in_engine, result);
}

static void
OIPFDownloadManagerPrototype_resume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_bool result;
	slim_char *downloadid;
	TString id;
	slim_int err;
	TDownloadManagerPData *pData = slim_nil;
	
	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	
	if (!OIPFDownloadManager_ProcessDownloadParam(in_engine, in_obj, in_argv, 0, &id)) {
		return;
	}
	
	downloadid = TString_Lock(id);
	result = OIPFDownloadManager_ResumePeer(slim_nil, slim_nil, downloadid);
	TString_Unlock(id);
	
	TScriptEngine_SetReturn_boolean(in_engine, result);
}

static slim_bool
OIPFDownloadManager_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMBindClass *bind_class;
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
	TDOMObj_SetClass(engine_class, obj, &bind_class->fDOMExtClass[SLIM_DOM_EXT_DOWNLOADMANAGER_SEQID]);
	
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
OIPFDownloadManagerObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	SLIM_DP(("Creator: DownloadManager"));
}
	
static void
OIPFDownloadManagerObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue value;
	TDownloadManagerPData *pData = slim_nil;
	TDOMObj_DOMValue(in_engine_class, in_obj, &value);
	pData = (TDownloadManagerPData*)TDOMValue_UserData(&value);
	if (pData)
	{
	}
	TDOMValue_SetUserData(&value, (slim_opaque)0);
	TDOMObj_SetDOMValue(in_engine_class, in_obj, &value);
}

static slim_bool
OIPFDownloadManagerPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	switch(in_tokenID)
	{
	case SLIM_OIPFDOWNLOADMANAGER_ONDOWNLOADSTATECHANGE:
		break;
	case SLIM_OIPFDOWNLOADMANAGER_DISCINFO:
		{
			TDOMObj obj;
			obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_DISCINFO_SEQID, slim_nil,slim_nil,slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);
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

SLIM_ROM TDOMExtAttribute cDOMExtOIPFDownloadManagerAttributes[] = {
	{ SLIM_OIPFDOWNLOADMANAGER_ONDOWNLOADSTATECHANGE, SLIM_T("onDownloadStateChange"), 21,
		SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_INT, slim_nil
	},
	/* readonly DiscInfo discInfo */
	{ SLIM_OIPFDOWNLOADMANAGER_DISCINFO, SLIM_T("discInfo"), 8,
	SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_OBJECT, slim_nil
	}
};

SLIM_ROM TDOMExtMethod cDOMExtOIPFDownloadManagerMethods[] = {
	{ SLIM_T("createFilteredList"),18,
	OIPFDownloadManagerPrototype_createFilteredList,2},
	{ SLIM_T("getDownloads"),12,
	OIPFDownloadManagerPrototype_getDownloads,1},
	/* Boolean pause( Download download ) */
	{ SLIM_T("pause"),5,
	OIPFDownloadManagerPrototype_pause,1},
	/* Boolean remove( Download download ) */
	{ SLIM_T("remove"),6,
	OIPFDownloadManagerPrototype_remove,1},
	/* Boolean resume( Download download ) */
	{ SLIM_T("resume"),6,
	OIPFDownloadManagerPrototype_resume,1}
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDownloadManagerClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOADMANAGER,
	SLIM_T("downloadmanager"),	
	15,
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME,
	{
		{ SLIM_T("application/oipfDownloadManager") },
		{ SLIM_T("dm") },
		{ SLIM_T("download manager file (*.dm)") },
		1
	},
	TNSPlugin_RegisterDownloadManagerClass,
	DOMBind_OIPFDownloadManagerClass_Init,
	cDOMExtOIPFDownloadManagerMethods,
	sizeof(cDOMExtOIPFDownloadManagerMethods)/sizeof(TDOMExtMethod),
	cDOMExtOIPFDownloadManagerAttributes,
	sizeof(cDOMExtOIPFDownloadManagerAttributes)/sizeof(TDOMExtAttribute),
	OIPFDownloadManagerPrototype_Get,
	OIPFDownloadManagerPrototype_Set,
	OIPFDownloadManager_New,
	OIPFDownloadManagerObj_Finalize,
	OIPFDownloadManagerObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
