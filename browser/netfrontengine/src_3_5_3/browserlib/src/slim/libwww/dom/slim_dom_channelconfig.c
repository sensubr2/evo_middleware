/*
	slim_dom_channelconfig.c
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




enum {
	SLIM_OIPFCHANNELCONFIG_CHANNELLIST
};

static slim_bool
OIPFChannelConfig_GetOIPFInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID* out_instanceID) {
	
	if (SLIM_E_OK != TDOMExt_GetOIPFInstanceID(in_engine, in_obj, out_instanceID)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_VALIDATION_ERR);
		return slim_false;
	}
	
	return slim_true;
	
}

slim_bool
OIPFChannelConfig_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_CHANNELCONFIG_SEQID, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFChannelConfigObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TDOMValue value;
	TChannelConfigPData *pData = slim_nil;
	slim_handle hndl;
	slim_int peerChannelCount = 0;
	TDOMObj parent = slim_nil;
	TVideoBroadcastPData* parentData = slim_nil;
	slim_int err;

	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	TDOMValue_SetUserData(&value, (slim_opaque)0);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);	
	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	
	err = TDOMExt_GetPluginDataFromDomObj(self, (TDOMObj)in_ctor_ctx, (slim_opaque*)&parentData);
	
	if (parentData)
	{
		hndl = slim_handle_zeroalloc(sizeof(TChannelConfigPData));
		if (hndl)
		{
			pData = (TChannelConfigPData*)slim_handle_lock(hndl);
			pData->oipfInstanceID = parentData->oipfInstanceID;
			slim_handle_unlock(hndl);
		}
		/*
		  pData->fHolder = parentData;	
		  pData->fRefListCount = 0;
		*/
		TDOMValue_SetUserData(&value, (slim_opaque)hndl);
		TDOMObj_SetDOMValue(engine_class, in_obj, &value);	
	}
}

static void
OIPFChannelConfigObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue v;
	slim_handle* data = slim_nil;

	TDOMObj_DOMValue(in_engine_class, in_obj, &v);
	data = (slim_handle*)TDOMValue_UserData(&v);
	if (data)
	{
		slim_handle_free(data);
		data = slim_nil;
	}	
}

static slim_bool
OIPFChannelConfigPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TChannelConfigPData *pData = slim_nil;
	TOIPFChannelList *pListData = slim_nil;

	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	if ( in_tokenID == SLIM_OIPFCHANNELCONFIG_CHANNELLIST)
	{
		TDOMObj obj;
		obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_CHANNELLIST_SEQID, slim_nil,in_obj,slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);
		
		if (!obj) {
			TScriptEngine_ThrowException(self, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
			return slim_false;
		}
		TDOMValue_SetObj(out_v, engine_class, obj);
	}
	
	return slim_true;
}

static slim_bool
OIPFChannelConfigPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* no mutable properties defined, nothing to be done here */
	return slim_true;
}

static void
DOMBind_OIPFChannelConfigClass_Init(TDOMObjClass *in_class)
{
}

TJSObject
JSSomeChannelConfigObject_New(TJSThread in_thread, TJSObject in_context_object, slim_int in_state)
{
	return slim_nil;
}

SLIM_PRIVATE SLIM_ROM TJSDelayObject cSlim_JSDelayObject_Some =
{
	JSDelayObject_New,	/* fDelayNewProc */
	JSSomeChannelConfigObject_New	/* fObjNew */
};

SLIM_ROM TDOMExtAttribute cDOMExtOIPFChannelConfigAttributes[] = {
	{ SLIM_OIPFCHANNELCONFIG_CHANNELLIST, SLIM_T("channelList"), 11,
		SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_OBJECT, 0}
};

SLIM_ROM TDOMExtMethod cDOMExtOIPFChannelConfigMethods[] = {
	0
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFChannelConfigClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_CHANNELCONFIG, /* fClassID */
	SLIM_T("ChannelConfig"), /* fClassName */
	13, /* fClassNameLen */
	0, /* fClassType */
	{ 0 }, /* fMIMEType */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFChannelConfigClass_Init, /* fInitializer */
	cDOMExtOIPFChannelConfigMethods, /* fMethods */
	sizeof(cDOMExtOIPFChannelConfigMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFChannelConfigAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFChannelConfigAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFChannelConfigPrototype_Get, /* fAttributeGetter */
	OIPFChannelConfigPrototype_Set, /* fAttributeSetter */
	OIPFChannelConfig_New, /* fConstructor */
	OIPFChannelConfigObj_Finalize, /* fDestructor */
	OIPFChannelConfigObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
