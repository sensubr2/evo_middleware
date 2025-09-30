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

#ifdef SLIM_CONFIG_USE_HBBTV

#include "slim_dom_ext_framework.h"
#include <slim/hbbtv/oipfpeer.h>

#include <slim/libwww.h>
#include <slim/www/npglue.h>




/* DownloadTrigger plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

struct TDownloadTriggerPData_ {
	NPWindow *fNPWindow;
	slim_int fX;
	slim_int fY;
	NPMIMEType fMIMEType;
	NPStream *fStream;
	slim_char *fMessage;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener fDownloadTriggerMouseDownEventListener;
#endif
};
typedef struct TDownloadTriggerPData_ TDownloadTriggerPData;

static NPError
dtNPP_Initialize(void)
{
	return NPERR_NO_ERROR;
}

static void
dtNPP_Shutdown(void)
{
}

static NPError
dtNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TDownloadTriggerPData *pdata;
	TURLString url;
	slim_int charset, err;

	TDOMExt_RegisterInstance(instance, OipfInstanceDownloadTrigger);
	instance->pdata = NPN_MemAlloc(sizeof(TDownloadTriggerPData));
	if (!instance->pdata)
		return NPERR_OUT_OF_MEMORY_ERROR;

	pdata = (TDownloadTriggerPData*)instance->pdata;
	pdata->fMIMEType = pluginType;
	pdata->fMessage = SLIM_T("");
	pdata->fNPWindow = slim_nil;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pdata->fDownloadTriggerMouseDownEventListener, argc, argn, argv, SLIM_T("ondownloadtriggermousedown"), 25);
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
dtNPP_Destroy(NPP instance, NPSavedData** save)
{
	TDownloadTriggerPData *p;
	p = instance->pdata;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&p->fDownloadTriggerMouseDownEventListener);
#endif
	TDOMExt_UnregisterInstance(instance);
	NPN_MemFree(p);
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
	TDownloadTriggerPData *p;
	p = instance->pdata;
	p->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
dtNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TDownloadTriggerPData *p;
	p = instance->pdata;
	p->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

static int32
dtNPP_WriteReady(NPP instance, NPStream* stream)
{
	return 65536;
}

static int32
dtNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	return len;
}

static void
dtNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
{
	void *buffer;
	int32 len;
	buffer = APA_LockStream(instance, stream, &len);
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	APA_UnlockStream(instance, stream);
}

static NPError
dtNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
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
TNSPlugin_InitializeDownloadTriggerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = dtNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeDownloadTriggerClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	dtNPP_Shutdown();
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
	plugin_class.fNPPFuncs.asfile = dtNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = dtNPP_WriteReady;
	plugin_class.fNPPFuncs.write = dtNPP_Write;
	plugin_class.fNPPFuncs.event = slim_nil;
	plugin_class.fNPPFuncs.getvalue = dtNPP_GetValue;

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

static slim_bool
OIPFDownloadTriggerPrototype_GetOIPFInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID* out_instanceID) {
	if (SLIM_E_OK != TDOMExt_GetOIPFInstanceID(in_engine, in_obj, out_instanceID)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_VALIDATION_ERR);
		return slim_false;
	}
	return slim_true;
}

static void
OIPFDownloadTriggerPrototype_registerDownload(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TOIPFInstanceID instanceId;
	slim_int paramcount;
	TDOMString DScadd;
	TDOMString result;
	TString downloadId;
	slim_char *cadd;
	slim_time downloadStart;
	TDOMValue v;
	slim_int downloadRegistrationResult = SLIM_E_GENERIC;
	

	/* maybe we need TDOMExt_GetPluginDataFromDomObj here? */
	if (!OIPFDownloadTriggerPrototype_GetOIPFInstanceID(in_engine, in_obj, &instanceId)) {
		return;
	}

	if (!TDOMUtil_checkDOMArgCountRange(in_engine, in_argv, 1, 2, &paramcount)) {
		return;
	}

	if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 0, &DScadd)) {
		return;
	}
	
	cadd = TDOMString_Lock(DScadd);

	slim_time_currenttime(&downloadStart);
	if (2 == paramcount) {
		TDOMArgs_GetItem(in_argv, 1, &v);
		if (!TDOMValue_IsObj(&v) && !TDOMValue_IsNull(&v))
		{
			TScriptEngine_SetTypeError(in_engine);
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			return;
		}
		/* TODO: process parameter of type JS Date */
	}

	downloadRegistrationResult = OIPFDownloadTrigger_RegisterDownloadCADPeer(slim_nil, &instanceId, cadd, downloadStart, (OIPFString*)&downloadId);
	TDOMString_Unlock(DScadd);

	if (downloadRegistrationResult != SLIM_E_OK || downloadId == slim_nil) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	result = DOMString_NewTS(downloadId);
	TString_Delete(downloadId);
	downloadId = slim_nil;

	if (!result) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	TScriptEngine_SetReturn_DOMString(in_engine, result);
}

static void
OIPFDownloadTriggerPrototype_registerDownloadURL(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TOIPFInstanceID instanceId;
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

	/* maybe we need TDOMExt_GetPluginDataFromDomObj here? */
	if (!OIPFDownloadTriggerPrototype_GetOIPFInstanceID(in_engine, in_obj, &instanceId)) {
		return;
	}
	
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
	
	downloadRegistrationResult = OIPFDownloadTrigger_RegisterDownloadURLPeer(slim_nil, &instanceId, url, contentType, downloadStart, (OIPFString*)&downloadId);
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
	TDOMObj_SetClass(engine_class, obj, &bind_class->fDOMExtClass[SLIM_DOM_EXT_VIDEOBROADCAST_SEQID]);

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
OIPFDownloadTriggerObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
}

static slim_bool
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
DOMBind_OIPFDownloadTriggerClass_Init(TDOMObjClass *in_class)
{
}

/*SLIM_ROM TDOMExtAttribute cDOMExtOIPFDownloadTriggerAttributes[] = {
	{ SLIM_OIPFVIDEOBROADCAST_CONST_COMPONENT_TYPE_VIDEO,
	SLIM_T("COMPONENT_TYPE_VIDEO"),	
	20,
	SLIM_DOMEXT_ATTR_FLAG_CONSTANT,
	JS_PRM_INT,
	0},
	{ SLIM_OIPFVIDEOBROADCAST_CONST_COMPONENT_TYPE_AUDIO,
	SLIM_T("COMPONENT_TYPE_AUDIO"),	
	20,
	SLIM_DOMEXT_ATTR_FLAG_CONSTANT,
	JS_PRM_INT,
	1},
	{ SLIM_OIPFVIDEOBROADCAST_CONST_COMPONENT_TYPE_SUBTITLES,
	SLIM_T("COMPONENT_TYPE_SUBTITLES"),	
	24,
	SLIM_DOMEXT_ATTR_FLAG_CONSTANT,
	JS_PRM_INT,
	2},
	{ SLIM_OIPFVIDEOBROADCAST_PLAYSTATE,
	SLIM_T("playState"),	
	9,
	0,
	JS_PRM_INT,
	1},
	{ SLIM_OIPFVIDEOBROADCAST_PLAYSTATE,
	SLIM_T("fullScreen"),	
	10,
	0,
	JS_PRM_BOOL,
	0}
};*/

SLIM_ROM TDOMExtMethod cDOMExtOIPFDownloadTriggerMethods[] = {
	{ SLIM_T("registerDownload"),
	16,
	OIPFDownloadTriggerPrototype_registerDownload,
	2},
	{ SLIM_T("registerDownloadURL"),
	19,
	OIPFDownloadTriggerPrototype_registerDownloadURL,
	3},

};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDownloadTriggerClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_VIDEOBROADCAST,
	SLIM_T("downloadtrigger"),	
	15,
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME,
	{
		{ SLIM_T("application/oipfDownloadTrigger") },
		{ SLIM_T("dt") },
		{ SLIM_T("download trigger file (*.dt)") },
		1
	},
	TNSPlugin_RegisterDownloadTriggerClass,
	DOMBind_OIPFDownloadTriggerClass_Init,
	cDOMExtOIPFDownloadTriggerMethods,
	sizeof(cDOMExtOIPFDownloadTriggerMethods)/sizeof(TDOMExtMethod),
	0/*cDOMExtOIPFDownloadTriggerAttributes*/,
	0/*sizeof(cDOMExtOIPFDownloadTriggerAttributes)/sizeof(TDOMExtAttribute)*/,
	OIPFDownloadTriggerPrototype_Get,
	OIPFDownloadTriggerPrototype_Set,
	OIPFDownloadTrigger_New,
	OIPFDownloadTriggerObj_Finalize,
	slim_nil, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
