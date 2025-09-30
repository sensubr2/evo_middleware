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

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"
#include <slim/hbbtv/oipfpeer.h>

#ifdef SLIM_CONFIG_USE_HBBTV


slim_bool
OIPFChannelConfig_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_ChannelConfig, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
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
	TChannelConfigObjectValue *pData = slim_nil;
	slim_handle hndl;
	slim_handle parentHndl;
	slim_int peerChannelCount = 0;
	TDOMObj parent = slim_nil;
	TVideoBroadcastObjectValue* parentData = slim_nil;

	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)slim_nil);

	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	
	parentHndl = TDOMObj_GetObjectValue(engine_class, (TDOMObj)in_ctor_ctx);
	parentData = (TVideoBroadcastObjectValue*)slim_handle_lock(parentHndl);
	
	if (parentData)
	{
		hndl = slim_handle_zeroalloc(sizeof(TChannelConfigObjectValue));
		if (hndl)
		{
			pData = (TChannelConfigObjectValue*)slim_handle_lock(hndl);
#ifdef STB_PATCHES_218
			pData->ancestorOipfInstanceID = &parentData->fOipfInstanceID;
#else
			pData->ancestorOipfInstanceID = parentData->fOipfInstanceID;
#endif
			slim_handle_unlock(hndl);
		}

		TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
	}
	slim_handle_unlock(parentHndl);
}

static void
OIPFChannelConfigObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	slim_handle data = slim_nil;

	data = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	if (data)
	{
		slim_handle_free(data);
		data = slim_nil;
	}	
	
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFChannelConfigPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	if ( in_tokenID == SLIM_TKID_DOM822A_channelList)
	{
		TDOMObj obj;
		obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_ChannelList, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_ATTR_CHANNELCONFIG_CHANNELLIST);
		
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

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFChannelConfigClass = 
{
	SLIM_DOM822_IF_ChannelConfig,
	SLIM_OBJCLASS_DOM_EXT_OIPF_CHANNELCONFIG, /* fClassID */
	SLIM_T("ChannelConfig"), /* fClassName */
	13, /* fClassNameLen */
	0, /* fClassType */
	{ 0 }, /* fMIMEType */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFChannelConfigClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFChannelConfigPrototype_Get, /* fAttributeGetter */
	OIPFChannelConfigPrototype_Set, /* fAttributeSetter */
	OIPFChannelConfig_New, /* fConstructor */
	OIPFChannelConfigObj_Finalize, /* fDestructor */
	OIPFChannelConfigObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
