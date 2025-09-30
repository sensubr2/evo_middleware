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

#include "slim_dom_ext_framework.h"

#ifdef SLIM_CONFIG_USE_HBBTV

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
	SLIM_OBJCLASS_DOM_EXT_OIPF_DRMAGENT_NAME,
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


void
OIPFOipfObjectFactoryPrototype_isObjectSupported(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue v;
	TDOMString mimetype;
	slim_int paramcount = 0;
	slim_int i = 0;
	slim_char* type_str = slim_nil;
	
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 1)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	TDOMArgs_GetItem(in_argv,0,&v);
	if (!TDOMValue_IsDOMString(&v))
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	
	for (; i < PLUGIN_COUNT; i++)
	{
		mimetype = TDOMValue_MakeDOMString(in_engine, &v);
		type_str = TDOMString_Lock(mimetype);
		TDOMString_Unlock(mimetype);
		if (slim_strcmp(type_str, cSlim_SUPPORTED_PLUGIN[i]) == 0) 
		{
			TScriptEngine_SetReturn_boolean(in_engine, slim_true);
			TDOMString_Delete(mimetype);
			return;
		}
	}
	TDOMString_Delete(mimetype);
	TScriptEngine_SetReturn_boolean(in_engine, slim_false);
}

static void
OIPFObjectFactory_createSomeObject(TScriptEngine in_engine, TDOMArgs* in_argv, slim_int objectClassSeqId, TDOMObj in_parent)
{
	TDOMObj retobj = slim_nil;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}
	
	retobj = DOMExt_NewMIMEObj(in_engine, objectClassSeqId, in_parent);
	
	if (!retobj) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, retobj);
}

void
OIPFOipfObjectFactoryPrototype_createApplicationManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM1_IF_ApplicationManager, in_obj);
}

void
OIPFOipfObjectFactoryPrototype_createCapabilitiesObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM1_IF_Capabilities, in_obj);
}

void
OIPFOipfObjectFactoryPrototype_createConfigurationObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM1_IF_ConfigurationPlugin, in_obj);
}

void
OIPFOipfObjectFactoryPrototype_createDownloadManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM1_IF_DownloadManager, in_obj);
}

void
OIPFOipfObjectFactoryPrototype_createDownloadTriggerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM1_IF_DownloadTrigger, in_obj);
}

void
OIPFOipfObjectFactoryPrototype_createParentalControlManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM1_IF_ParentalControlManager, in_obj);
}

void
OIPFOipfObjectFactoryPrototype_createVideoBroadcastObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM1_IF_VideoBroadcast, in_obj);
}

void
OIPFOipfObjectFactoryPrototype_createVideoMpegObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM1_IF_AVControl, in_obj);
}

void
OIPFOipfObjectFactoryPrototype_createDrmAgentObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM1_IF_DrmAgent, in_obj);
}
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
void
OIPFOipfObjectFactoryPrototype_createSearchManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	OIPFObjectFactory_createSomeObject(in_engine, in_argv, SLIM_DOM822_IF_SearchManager, in_obj);
}
#endif
static slim_bool
OIPFObjectFactory_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj = slim_nil;
	obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_OipfObjectFactory, in_argv,slim_nil,slim_nil,SLIM_DOMEXT_CREATIONREASON_NEW_OIPFOBJECTFACTORY);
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

slim_bool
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
#ifndef STB_PATCHES_ST20
	{ SLIM_T("isObjectSupported"), 17, OIPFOipfObjectFactoryPrototype_isObjectSupported, 1},
	{ SLIM_T("createApplicationManagerObject"), 30, OIPFOipfObjectFactoryPrototype_createApplicationManagerObject, 0},
	{ SLIM_T("createCapabilitiesObject"), 24, OIPFOipfObjectFactoryPrototype_createCapabilitiesObject, 0},
	{ SLIM_T("createConfigurationObject"), 25, OIPFOipfObjectFactoryPrototype_createConfigurationObject, 0},
	{ SLIM_T("createDownloadManagerObject"), 27, OIPFOipfObjectFactoryPrototype_createDownloadManagerObject, 0},
	{ SLIM_T("createDownloadTriggerObject"), 27, OIPFOipfObjectFactoryPrototype_createDownloadTriggerObject, 0},
	{ SLIM_T("createParentalControlManagerObject"), 34, OIPFOipfObjectFactoryPrototype_createParentalControlManagerObject, 0},
	{ SLIM_T("createVideoBroadcastObject"), 26, OIPFOipfObjectFactoryPrototype_createVideoBroadcastObject, 0},
	{ SLIM_T("createVideoMpegObject"), 21, OIPFOipfObjectFactoryPrototype_createVideoMpegObject, 0},
	{ SLIM_T("createDrmAgentObject"), 20, OIPFOipfObjectFactoryPrototype_createDrmAgentObject, 0}
#else
	{ (slim_wchar*) SLIM_T("isObjectSupported"), 17, (js_ccode) OIPFOipfObjectFactoryPrototype_isObjectSupported, 1},
	{ (slim_wchar*) SLIM_T("createApplicationManagerObject"), 30, (js_ccode) OIPFOipfObjectFactoryPrototype_createApplicationManagerObject, 0},
	{ (slim_wchar*) SLIM_T("createCapabilitiesObject"), 24, (js_ccode) OIPFOipfObjectFactoryPrototype_createCapabilitiesObject, 0},
	{ (slim_wchar*) SLIM_T("createConfigurationObject"), 25, (js_ccode) OIPFOipfObjectFactoryPrototype_createConfigurationObject, 0},
	{ (slim_wchar*) SLIM_T("createDownloadManagerObject"), 27, (js_ccode) OIPFOipfObjectFactoryPrototype_createDownloadManagerObject, 0},
	{ (slim_wchar*) SLIM_T("createDownloadTriggerObject"), 27, (js_ccode) OIPFOipfObjectFactoryPrototype_createDownloadTriggerObject, 0},
	{ (slim_wchar*) SLIM_T("createParentalControlManagerObject"), 34, (js_ccode) OIPFOipfObjectFactoryPrototype_createParentalControlManagerObject, 0},
	{ (slim_wchar*) SLIM_T("createVideoBroadcastObject"), 26, (js_ccode) OIPFOipfObjectFactoryPrototype_createVideoBroadcastObject, 0},
	{ (slim_wchar*) SLIM_T("createVideoMpegObject"), 21, (js_ccode) OIPFOipfObjectFactoryPrototype_createVideoMpegObject, 0},
	{ (slim_wchar*) SLIM_T("createDrmAgentObject"), 20, (js_ccode) OIPFOipfObjectFactoryPrototype_createDrmAgentObject, 0}
#endif
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFObjectFactoryClass = 
{
	SLIM_DOM822_IF_Application,
	SLIM_OBJCLASS_DOM_EXT_OIPF_OBJECTFACTORY,
	SLIM_T("oipfObjectFactory"),	
	17,
	0,
	{0}, /* fMIMETypeList */
	slim_nil,
	DOMBind_OIPFObjectFactoryClass_Init,
	slim_nil,
	0,
	slim_nil,
	0,
	OIPFObjectFactoryPrototype_Get,
	OIPFObjectFactoryPrototype_Set,
	OIPFObjectFactory_New,
	OIPFObjectFactoryObj_Finalize,
	slim_nil, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};
/*
TJSObject
JSFactory_New(TJSThread in_thread, TJSObject in_context_object, slim_int in_state)
{
	TDOMObj obj;
	obj = DOMExt_NewProtoInstance(in_thread, SLIM_DOM822_IF_OipfObjectFactory, slim_nil,slim_nil,slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);

	return obj; 

}

SLIM_ROM TJSDelayObject cSlim_JSDelayObject_Factory =
{
	JSDelayObject_New,
	JSFactory_New	
};
*/
#endif /* SLIM_CONFIG_USE_HBBTV */
