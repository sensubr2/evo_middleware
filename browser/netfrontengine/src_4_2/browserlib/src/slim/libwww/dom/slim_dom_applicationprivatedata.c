/*
	slim_dom_applicationprivatedata.c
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
#include <libwww/dom/oipf_peerwrapper.h>

#ifdef SLIM_CONFIG_USE_HBBTV

slim_int HbbTVApplicationPrivateData_GetFreeMemPeer();
void
OIPFApplicationPrivateDataPrototype_getFreeMem(TScriptEngine self, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue v;
	slim_int freemem = 0;
	slim_int paramcount = 0;

	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 0)
	{
		TScriptEngine_ThrowException(self,SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	freemem = HbbTVApplicationPrivateData_GetFreeMemPeer();
	TDOMValue_SetInt(self, &v, freemem);
	TScriptEngine_SetReturn_value(self, &v);
}

void
OIPFApplicationPrivateDataObjCreator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	slim_char			* pId = slim_nil;
	slim_handle			hndl = slim_nil;
	slim_handle			phndl = slim_nil;
	TApplicationObjectValue   * parentData = slim_nil;
	TDOMObj				pparent = slim_nil;
	TApplicationPrivateDataObjectValue		* pData = slim_nil;
	TScriptEngineClass  * engine_class = slim_nil;
	TString			appid;
	
	engine_class = TScriptEngine_Class(self);
	
	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)slim_nil);

	pparent = (TDOMObj)in_ctor_ctx;
	if (!pparent) {
		TScriptEngine_SetMemoryError(self);
		return;
	}	
	
	phndl = TDOMObj_GetObjectValue(engine_class, pparent);
	if (!phndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	parentData = (TApplicationObjectValue*)slim_handle_lock(phndl);
	instanceId = parentData->ancestorOipfInstanceID;
	appid = String_NewTS(parentData->fApplication.fId);
	slim_handle_unlock(phndl);
	
	if (appid == slim_nil)
	{
		TScriptEngine_SetMemoryError(self);
		return;
	}
	hndl = slim_handle_zeroalloc(sizeof(TApplicationPrivateDataObjectValue));
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		pData->ancestorOipfInstanceID = instanceId;
		pData->fApplication.fId = appid;
		slim_handle_unlock(hndl);
	}
	else{
		TString_Delete(appid);
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
}

slim_bool
OIPFApplicationPrivateData_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_ApplicationPrivateData, in_func, in_argv,slim_nil,slim_nil,SLIM_DOMEXT_CREATIONREASON_NEW_APPLICATIONPRIVATEDATA);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFApplicationPrivateDataObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TApplicationPrivateDataObjectValue		* pData = slim_nil;
	slim_handle hndl;

	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	if (hndl)
	{
		pData = (TApplicationPrivateDataObjectValue*)slim_handle_lock(hndl);
		if (pData->fApplication.fId)
			TString_Delete(pData->fApplication.fId);
		slim_handle_unlock(hndl);
		slim_handle_free(hndl);
	}

	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFApplicationPrivateDataPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TDOMObj obj;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	switch(in_tokenID) {
	case SLIM_TKID_DOM822A_keyset:
		obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_Keyset, slim_nil,in_obj,slim_nil,SLIM_DOMEXT_CREATIONREASON_ATTR_APPLICATIONPRIVATEDATA_KEYSET);
		TDOMValue_SetObj(out_v,engine_class, obj);
		break;
	case SLIM_TKID_DOM822A_currentChannel:
#if 0
		obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_Channel, slim_nil,in_obj,(slim_opaque)String_NewCS("ccid:0000"),SLIM_DOMEXT_CREATIONREASON_NONE);
		TDOMValue_SetObj(out_v,engine_class, obj);
#else
		{
			slim_handle hndl = slim_nil;
			TApplicationPrivateDataObjectValue * pData = slim_nil;
#ifdef STB_PATCHES_218
			TOIPFInstanceID *instanceId;
#else
			TOIPFInstanceID instanceId;
#endif
			TDOMObj obj;
			TString peerChannelId = slim_nil;
			slim_int result;

			hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
			if (!hndl)
			{
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			pData = slim_handle_lock(hndl);
			instanceId = pData->ancestorOipfInstanceID;

#ifdef STB_PATCHES_218
			result = OIPFApplicationPrivateData_GetCurrentChannelPeerWrapper(slim_nil, instanceId, (OIPFString*)&peerChannelId);
#else
			result = OIPFApplicationPrivateData_GetCurrentChannelPeerWrapper(slim_nil, &instanceId, (OIPFString*)&peerChannelId);
#endif
			if (SLIM_E_OK == result	&& peerChannelId) 
			{
				/* added typecast to satisfy ST20 compiler */
				obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_Channel, slim_nil, in_obj, (TString)peerChannelId, SLIM_DOMEXT_CREATIONREASON_ATTR_APPLICATIONPRIVATEDATA_CURRENTCHANNEL);
				if (slim_nil != obj) {
					TDOMValue_SetObj(out_v, engine_class, obj);
				} else {
					TDOMValue_SetNull(out_v);
				}	
			}
			if (SLIM_E_NOTFOUND == result) {
				TDOMValue_SetNull(out_v);
			}

			slim_handle_unlock(hndl);
		}
#endif
		break;
	default:
		SLIM_ASSERT((slim_false));
		break;
	}
	return slim_true;
}

static slim_bool
OIPFApplicationPrivateDataPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	return slim_true;
}

static void
DOMBind_OIPFApplicationPrivateDataClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationPrivateDataClass = 
{
	SLIM_DOM822_IF_ApplicationPrivateData,
	SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATIONPRIVATEDATA,	 /* fClassID */
	SLIM_T("ApplicationPrivateData"),			/* fClassName */
	22,											 /* fClassNameLen */
	0,											  /* fClassType */
	{ 0 },											  /* fMIMETypeList */
	slim_nil,									  /* fPluginRegistrar */
	DOMBind_OIPFApplicationPrivateDataClass_Init,	/* fInitializer */
	slim_nil,		/* fMethods */
	0,	/* fMethodsCount */
	slim_nil,	/* fAttributes */	
	0,/* fAttributesCount */
	OIPFApplicationPrivateDataPrototype_Get,		   /* fAttributesGetter */
	OIPFApplicationPrivateDataPrototype_Set,		  /* fAttributesSetter */
	OIPFApplicationPrivateData_New,					 /* fConstructor */
	OIPFApplicationPrivateDataObj_Finalize,			/* fDestructor */
	OIPFApplicationPrivateDataObjCreator,	/* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};


#endif /* SLIM_CONFIG_USE_HBBTV */
