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

#ifdef SLIM_CONFIG_USE_HBBTV

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"
#include <slim/hbbtv/oipfpeer.h>

#include <slim/libwww.h>
#include <slim/www/npglue.h>

/* DRM agent plugin */
#ifdef SLIM_CONFIG_USE_NSPLUGIN

static NPError
drmagentNPP_Initialize(void)
{
	return NPERR_NO_ERROR;
}

static void
drmagentNPP_Shutdown(void)
{
}

static NPError
drmagentNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TDRMAgentPData *pdata;
	TURLString url;
	slim_int charset;
	slim_int err;

	TDOMExt_RegisterInstance(instance, OipfInstanceDRMAgent);
	instance->pdata = NPN_MemAlloc(sizeof(TDRMAgentPData));
	if (!instance->pdata) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}

	pdata = (TDRMAgentPData*)instance->pdata;
	pdata->fMIMEType = pluginType;
	pdata->fMessage = SLIM_T("");
	pdata->fNPWindow = slim_nil;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pdata->fDRMMsgResultListener, argc, argn, argv, SLIM_T("onDRMMessageResult"), 18);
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
drmagentNPP_Destroy(NPP instance, NPSavedData** save)
{
	TDRMAgentPData *p;
	p = instance->pdata;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&p->fDRMMsgResultListener);
 #endif
	TDOMExt_UnregisterInstance(instance);
	NPN_MemFree(p);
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
	TDRMAgentPData *p;
	p = instance->pdata;
	p->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
drmagentNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TDRMAgentPData *p;
	p = instance->pdata;
	p->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

static int32
drmagentNPP_WriteReady(NPP instance, NPStream* stream)
{
	return 65536;
}

static int32
drmagentNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	return len;
}

static void
drmagentNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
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
drmagentNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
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
TNSPlugin_InitializeDRMAgentClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = drmagentNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeDRMAgentClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	drmagentNPP_Shutdown();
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
	plugin_class.fNPPFuncs.asfile = drmagentNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = drmagentNPP_WriteReady;
	plugin_class.fNPPFuncs.write = drmagentNPP_Write;
	plugin_class.fNPPFuncs.event = slim_nil;
	plugin_class.fNPPFuncs.getvalue = drmagentNPP_GetValue;

	plugin_class.fName = String_NewCS(SLIM_T("DRMAgent"));
	plugin_class.fDescription = String_NewCS(SLIM_T("DRMAgent for plugin for NF"));
	plugin_class.fMIMEType = String_NewCS(SLIM_T("application/oipfDrmAgent"));
	plugin_class.fSuffixes = String_NewCS(SLIM_T("dcf")); /* delimit by spaces or a comma. */
	plugin_class.fFileOpenName = String_NewCS(SLIM_T("DRMAgent plugin file (*.dcf)"));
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
OIPFDRMAgent_GetOIPFInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID* out_instanceID) {
	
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

static slim_bool
OIPFDRMAgent_ProcessDownloadParam(TScriptEngine in_engine, TDOMObj in_obj, TDOMArgs* in_argv, slim_int in_position, TString* out_sameinstance)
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

static slim_bool
OIPFDRMAgent_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMBindClass *bind_class;
	TScriptEngineClass *engine_class;
	TJSValue value;
	TDOMObj obj, prototype;
	TDOMBind *bind;
	TDOMObjClass *obj_class;
	
	obj = JSObject_New(in_engine, SLIM_JSGC_GEN_TEMPORARY);
	if(!obj)
		return slim_false;
	engine_class = TScriptEngine_Class(in_engine);
	obj_class = TDOMObj_Class(engine_class, in_obj);
	bind = TScriptEngine_GetBind(in_engine);
	bind_class = bind->fClass;
	TDOMObj_SetClass(engine_class, obj, &bind_class->fDOMExtClass[SLIM_DOM_EXT_DRMAGENT_SEQID]);
	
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
OIPFDRMAgentObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	SLIM_DP(("Creator: DRMAgent"));
}
	
static void
OIPFDRMAgentObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue value;
	TDRMAgentPData *pData = slim_nil;
	TDOMObj_DOMValue(in_engine_class, in_obj, &value);
	pData = (TDRMAgentPData*)TDOMValue_UserData(&value);
	if (pData)
	{
	}
	TDOMValue_SetUserData(&value, (slim_opaque)0);
	TDOMObj_SetDOMValue(in_engine_class, in_obj, &value);
}

enum {
	SLIM_OIPFDRMAGENT_DUMMYREADONLY,
	SLIM_OIPFDRMAGENT_DUMMYREADONLY2
};



/*ToDo*/
/*START ---move to event part*/
/*
onDRMMessageResult( String msgID, String resultMsg, slim_int resultCode )
{

}
*/


static void
OIPFDRMAgentPrototypePrototype_sendDRMMessage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMString msgTypeParam;
	TDOMString msgParam;
	TDOMString drmSystemIdParam;
	TDOMString result;
	slim_int err;
	slim_int errPeer;
	slim_char *msgType;
	slim_char *msg;
	slim_char *drmSystemId;
	TString msgId;
	TDRMAgentPData *pData = slim_nil;

	err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
	if (err == SLIM_E_WOULDBLOCK) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 3)) {
		return;
	}

	if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 0, &msgTypeParam)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 1, &msgParam)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 2, &drmSystemIdParam)) {
		return;
	}

	msgType = TDOMString_Lock(msgTypeParam);
	msg = TDOMString_Lock(msgParam);
	drmSystemId = TDOMString_Lock(drmSystemIdParam);

	errPeer = OIPFDRMAgent_SendDRMMessagePeer(slim_nil, &(pData->oipfInstanceID), msgType, msg, drmSystemId, (OIPFString*)&msgId);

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

static slim_bool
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


SLIM_ROM TDOMExtAttribute cDOMExtOIPFDRMAgentAttributes[] = {
	{ SLIM_OIPFDRMAGENT_DUMMYREADONLY, SLIM_T("onDRMMessageResult"), 18,
		SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_OBJECT, slim_nil
	}
};


SLIM_ROM TDOMExtMethod cDOMExtOIPFDRMAgentMethods[] = {
	{ SLIM_T("sendDRMMessage"),14,
		OIPFDRMAgentPrototypePrototype_sendDRMMessage, 3}
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDRMAgentClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_DRMAGENT, /*fClassID*/
	SLIM_T("drmagent"),	/*fClassName*/
	8, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME, /* fClassType */
	/*fMIMETypeList*/
	{
		{ SLIM_T("application/oipfDrmAgent") },
		{ SLIM_T("dcf") },
		{ SLIM_T("download manager file (*.dcf)") },
		1
	},
	TNSPlugin_RegisterDRMAgentClass, /* fPluginRegistrar */
	DOMBind_OIPFDRMAgentClass_Init, /*fInitializer*/
	cDOMExtOIPFDRMAgentMethods, /* fMethods */
	sizeof(cDOMExtOIPFDRMAgentMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFDRMAgentAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFDRMAgentAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFDRMAgentPrototype_Get, /* fAttributesGetter */
	OIPFDRMAgentPrototype_Set, /* fAttributesSetter */
	OIPFDRMAgent_New, /* fConstructor */
	OIPFDRMAgentObj_Finalize, /* fDestructor */
	OIPFDRMAgentObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};


#endif /* SLIM_CONFIG_USE_HBBTV */
