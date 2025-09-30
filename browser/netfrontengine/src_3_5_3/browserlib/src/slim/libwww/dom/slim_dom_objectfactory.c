/*
	slim_dom_objectfactory.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_USE_HBBTV

#include "slim_dom_ext_framework.h"

/*!
 The current supported embedded object.
 */
#define PLUGIN_COUNT 18
slim_char* cSlim_SUPPORTED_PLUGIN[PLUGIN_COUNT] = {
	SLIM_T("application/oipfApplicationManager"),
	SLIM_T("video/broadcast"),
	SLIM_T("video/mpeg"),
	SLIM_T("application/oipfConfiguration"),
	SLIM_T("application/oipfDownloadTrigger"),
	SLIM_T("application/oipfDownloadManager"),
	SLIM_T("application/oipfCodManager"),
	SLIM_T("application/oipfDrmAgent"),
	SLIM_T("application/oipfGatewayInfo"),
	SLIM_T("application/oipfIMS"),
	SLIM_T("application/oipfParentalControlManager"),
	SLIM_T("application/oipfRecordingScheduler"),
	SLIM_T("application/oipfScheduledRecording"),
	SLIM_T("application/oipfRemoteManagement"),
	SLIM_T("application/oipfSearchManager"),
	SLIM_T("application/oipfMDTF"),
	SLIM_T("application/oipfStatusView"),
	SLIM_T("application/oipfCapabilities"),
};


static void
OIPFObjectFactoryPrototype_isObjectSupported(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue v;
	TDOMString mimetype;
	slim_int paramcount = 0;
	slim_int i = 0;
	slim_char* type_str = slim_nil;
	
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 1)
	{
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	TDOMArgs_GetItem(in_argv,0,&v);
	if (!TDOMValue_IsDOMString(&v))
	{
		TScriptEngine_SetSyntaxError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	
	for (; i < PLUGIN_COUNT; i++)
	{
		mimetype = TDOMValue_GetDOMString(&v);
		type_str = TDOMString_Lock(mimetype);
		TDOMString_Unlock(mimetype);
		if (slim_strcmp(type_str, cSlim_SUPPORTED_PLUGIN[i]) == 0) 
		{
			TScriptEngine_SetReturn_boolean(in_engine, slim_true);
			return;
		}
	}
	TScriptEngine_SetReturn_boolean(in_engine, slim_false);
}

void DOMBind_Ext_AddAttributesToAppendedObject(TScriptEngine in_engine, TDOMObj in_obj);

static void
OIPFObjectFactory_createSomeObject(TScriptEngine in_engine, TDOMArgs* in_argv, slim_int objectClassSeqId)
{
	TDOMObj retobj = slim_nil;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}
	
	retobj = DOMExt_NewMIMEObj(in_engine, objectClassSeqId);
	
	if (!retobj) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, retobj);
}

static void
OIPFObjectFactoryPrototype_createApplicationManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM_EXT_APPLICATIONMANAGER_SEQID);
}

static void
OIPFObjectFactoryPrototype_createCapabilitiesObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM_EXT_CAPABILITIES_SEQID);
}

static void
OIPFObjectFactoryPrototype_createConfigurationObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM_EXT_CONFIGURATIONPLUGIN_SEQID);
}

static void
OIPFObjectFactoryPrototype_createDownloadManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM_EXT_DOWNLOADMANAGER_SEQID);
}

static void
OIPFObjectFactoryPrototype_createDownloadTriggerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM_EXT_DOWNLOADTRIGGER_SEQID);
}

static void
OIPFObjectFactoryPrototype_createParentalControlManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM_EXT_PARENTALCONTROLMANAGER_SEQID);
}

static void
OIPFObjectFactoryPrototype_createVideoBroadcastObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM_EXT_VIDEOBROADCAST_SEQID);
}

static void
OIPFObjectFactoryPrototype_createVideoMpegObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM_EXT_AV_STREAM_CONTROL_SEQID);
}


static void
OIPFObjectFactoryPrototype_createDRMAgentObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM_EXT_DRMAGENT_SEQID);
}

static slim_bool
OIPFObjectFactory_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj = slim_nil;
	obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM_EXT_OBJECTFACTORY_SEQID, in_argv,slim_nil,slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);
	if (!obj) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFObjectFactoryObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
}

static slim_bool
OIPFObjectFactoryPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	return slim_true;
}

static slim_bool
OIPFObjectFactoryPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	return slim_true;
}

static void
DOMBind_OIPFObjectFactoryClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtAttribute cDOMExtOIPFObjectFactoryAttributes[] = { 0 };

SLIM_ROM TDOMExtMethod cDOMExtOIPFObjectFactoryMethods[] = {
	{ SLIM_T("isObjectSupported"), 17, OIPFObjectFactoryPrototype_isObjectSupported, 1},
	{ SLIM_T("createApplicationManagerObject"), 30, OIPFObjectFactoryPrototype_createApplicationManagerObject, 0},
	{ SLIM_T("createCapabilitiesObject"), 24, OIPFObjectFactoryPrototype_createCapabilitiesObject, 0},
	{ SLIM_T("createConfigurationObject"), 25, OIPFObjectFactoryPrototype_createConfigurationObject, 0},
	{ SLIM_T("createDownloadManagerObject"), 27, OIPFObjectFactoryPrototype_createDownloadManagerObject, 0},
	{ SLIM_T("createDownloadTriggerObject"), 27, OIPFObjectFactoryPrototype_createDownloadTriggerObject, 0},
	{ SLIM_T("createParentalControlManagerObject"), 34, OIPFObjectFactoryPrototype_createParentalControlManagerObject, 0},
	{ SLIM_T("createVideoBroadcastObject"), 26, OIPFObjectFactoryPrototype_createVideoBroadcastObject, 0},
	{ SLIM_T("createVideoMpegObject"), 21, OIPFObjectFactoryPrototype_createVideoMpegObject, 0},
	{ SLIM_T("createDrmAgentObject"), 20, OIPFObjectFactoryPrototype_createDRMAgentObject, 0}
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFObjectFactoryClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_OBJECTFACTORY,
	SLIM_T("oipfObjectFactory"),	
	17,
	0,
	{0}, /* fMIMETypeList */
	slim_nil,
	DOMBind_OIPFObjectFactoryClass_Init,
	cDOMExtOIPFObjectFactoryMethods,
	sizeof(cDOMExtOIPFObjectFactoryMethods)/sizeof(TDOMExtMethod),
	cDOMExtOIPFObjectFactoryAttributes,
	sizeof(cDOMExtOIPFObjectFactoryAttributes)/sizeof(TDOMExtAttribute),
	OIPFObjectFactoryPrototype_Get,
	OIPFObjectFactoryPrototype_Set,
	OIPFObjectFactory_New,
	OIPFObjectFactoryObj_Finalize,
	slim_nil, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

TJSObject
JSFactory_New(TJSThread in_thread, TJSObject in_context_object, slim_int in_state)
{
	TDOMObj obj;
	obj = DOMExt_NewProtoInstance(in_thread, SLIM_DOM_EXT_OBJECTFACTORY_SEQID, slim_nil,slim_nil,slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);
	/*TScriptEngine_SetReturn_obj(in_thread, obj);*/
	return obj;

}

SLIM_ROM TJSDelayObject cSlim_JSDelayObject_Factory =
{
	JSDelayObject_New,	/* fDelayNewProc */
	JSFactory_New	/* fObjNew */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
