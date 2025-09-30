/*
	slim_dom_query.c
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#include <slim/hbbtv/oipfpeer.h>
#include "oipf_peerwrapper.h"

#include "slim_dom_ext_framework.h"

#ifdef SLIM_CONFIG_USE_HBBTV
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA

slim_bool OIPFQueryPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TQueryObjectValue* pData;
	TOIPFQueryProperty prop;
	slim_int propertygetstatus=SLIM_E_GENERIC;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	slim_handle hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl) {
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}
	
	pData = slim_handle_lock(hndl);
	switch(in_tokenID)
	{
	case SLIM_TKID_DOM822A_id:
		{
			TDOMValue_SetInt(self, out_v,pData->fid);
		}
		break;
	case SLIM_TKID_DOM822A_field:
		{
			prop.fPropertyType = QUERY_PROPERTY_FIELD;
			propertygetstatus = OIPFQuery_GetPropertyForIDPeer(slim_nil, pData->ancestorOipfInstanceID,pData->fid , &prop);
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMString str=DOMString_NewTS(prop.fPropertyValue.ffield);
				TDOMValue_SetNewDOMString(self, out_v,str);
				TDOMString_Delete(str);
			}
				
		}
		break;
	case SLIM_TKID_DOM822A_comparison:
		{
			prop.fPropertyType = QUERY_PROPERTY_COMPARISION;
			propertygetstatus = OIPFQuery_GetPropertyForIDPeer(slim_nil, pData->ancestorOipfInstanceID,pData->fid , &prop);
			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(self, out_v,prop.fPropertyValue.fcomparision);
		}
		break;
	case SLIM_TKID_DOM822A_value:
		{
			prop.fPropertyType = QUERY_PROPERTY_VALUE;
			propertygetstatus = OIPFQuery_GetPropertyForIDPeer(slim_nil, pData->ancestorOipfInstanceID,pData->fid , &prop);
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMString str=DOMString_NewTS(prop.fPropertyValue.fvalue);
				TDOMValue_SetNewDOMString(self, out_v,str);
				TDOMString_Delete(str);
			}
		}
		break;
	}
	slim_handle_unlock(hndl);
	return slim_true;
}
slim_bool OIPFQueryPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	return slim_true;
}
void OIPFQueryPrototype_and(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMObj obj=slim_nil;
	if (TDOMArgs_Length(in_argv))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
		
	obj=DOMExt_NewProtoInstance(in_engine,SLIM_DOM822_IF_MetadataSearch,in_argv,in_obj,slim_nil,SLIM_DOMEXT_CREATIONREASON_METHOD_QUERY_AND);
	if (!obj)
	{
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
}
void OIPFQueryPrototype_or(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMObj obj=slim_nil;
	if (TDOMArgs_Length(in_argv))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	
	obj=DOMExt_NewProtoInstance(in_engine,SLIM_DOM822_IF_MetadataSearch,in_argv,in_obj,slim_nil,SLIM_DOMEXT_CREATIONREASON_METHOD_QUERY_OR);
	if (!obj)
	{
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
}
void OIPFQueryPrototype_not(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMObj obj=slim_nil;
	if (TDOMArgs_Length(in_argv))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	
	obj=DOMExt_NewProtoInstance(in_engine,SLIM_DOM822_IF_MetadataSearch,in_argv,in_obj,slim_nil,SLIM_DOMEXT_CREATIONREASON_METHOD_QUERY_NOT);
	if (!obj)
	{
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
}

slim_bool
OIPFQuery_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
	return slim_true;
}
static void
OIPFQueryObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TOIPFInstanceID * instanceId;
	slim_handle hndl = slim_nil;
	slim_handle phndl = slim_nil;
	TDOMObj pparent = slim_nil;
	TQueryObjectValue * pData = slim_nil;
	TScriptEngineClass * engine_class = slim_nil;
	
	engine_class = TScriptEngine_Class(self);
	
	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)slim_nil);
	
	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	
	if (!in_ctor_ctx) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	pparent = (TDOMObj)in_ctor_ctx;
	phndl = TDOMObj_GetObjectValue(engine_class, pparent);
	if (!phndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	if (in_reason==SLIM_DOMEXT_CREATIONREASON_METHOD_METADATASEARCH_CREATEQUERY)
	{
		TMetadataSearchObjectValue * parent=(TMetadataSearchObjectValue*)slim_handle_lock(phndl);
		instanceId = parent->ancestorOipfInstanceID;
		slim_handle_unlock(phndl);
		hndl = slim_handle_zeroalloc(sizeof(TQueryObjectValue));
		if (hndl)
		{
			pData = slim_handle_lock(hndl);
			pData->ancestorOipfInstanceID = instanceId;
			pData->fid=in_ctor_param;
			slim_handle_unlock(hndl);
		}
		else{
			TScriptEngine_SetMemoryError(self);
			return;
		}
	}
	else if(in_reason==SLIM_DOMEXT_CREATIONREASON_METHOD_QUERY_AND || in_reason==SLIM_DOMEXT_CREATIONREASON_METHOD_QUERY_OR
			|| in_reason==SLIM_DOMEXT_CREATIONREASON_METHOD_QUERY_NOT)
	{
		TQueryObjectValue * parent=(TQueryObjectValue*)slim_handle_lock(phndl);

		instanceId = parent->ancestorOipfInstanceID;
		
		hndl = slim_handle_zeroalloc(sizeof(TQueryObjectValue));
		if (hndl)
		{
			slim_int err=SLIM_E_GENERIC;
			
			pData = slim_handle_lock(hndl);
			pData->ancestorOipfInstanceID = instanceId;
			slim_handle_unlock(hndl);
			if(in_reason==SLIM_DOMEXT_CREATIONREASON_METHOD_QUERY_AND)
				err=OIPFQuery_andQueryPeer(slim_nil, instanceId,parent->fid,in_ctor_param,&(pData->fid));
			else if(in_reason==SLIM_DOMEXT_CREATIONREASON_METHOD_QUERY_OR)
				err=OIPFQuery_orQueryPeer(slim_nil, instanceId,parent->fid,in_ctor_param,&(pData->fid));
			else
				err=OIPFQuery_notQueryPeer(slim_nil, instanceId,parent->fid,&(pData->fid));
			if(err!=SLIM_E_OK)
			{
				slim_handle_unlock(phndl);
				slim_handle_free(hndl);
				TScriptEngine_SetReturn_void(self);
				return;
			}
			slim_handle_unlock(phndl);
		}
		else{
			slim_handle_unlock(phndl);
			TScriptEngine_SetMemoryError(self);
			return;
		}
	}
	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
	TScriptEngine_SetReturn_obj(self, in_obj);
}

static void
DOMBind_OIPFQueryClass_Init(TDOMObjClass *in_class)
{
}
static void
OIPFQueryObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	slim_handle hndl = slim_nil;
	
	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	SLIM_ASSERT(hndl != slim_nil);
	if (hndl)
	{
		slim_handle_free(hndl);
	}
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}
SLIM_ROM TDOMExtClassEntry cDOMExtOIPFQueryClass = 
{
	SLIM_DOM822_IF_MetadataSearch,
		SLIM_OBJCLASS_DOM_EXT_OIPF_METADATASEARCH, /* fClassID */
		SLIM_T("Query"), /* fClassName */
		5, /* fClassNameLen */
		0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFQueryClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFQueryPrototype_Get, /* fAttributeGetter */
	OIPFQueryPrototype_Set, /* fAttributeSetter */
	OIPFQuery_New, /* fConstructor */
	OIPFQueryObj_Finalize, /* fDestructor */
	OIPFQueryObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};
#endif
#endif
