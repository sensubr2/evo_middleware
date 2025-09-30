/*
	slim_dom_searchresults.c
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#include <slim/hbbtv/oipfpeer.h>

#ifdef SLIM_CONFIG_USE_HBBTV
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA

#include "oipf_peerwrapper.h"
#include <slim/hbbtv/oipfpeer_metadata.h>
#include "slim_dom_ext_framework.h"


void OIPFSearchResultsPrototype_getResults(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int offset;
	slim_int count;
	slim_handle shndl;
	if (TDOMArgs_Length(in_argv)!=2)
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &offset)) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &count)) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	shndl = TDOMObj_GetObjectValue(TScriptEngine_Class(in_engine), in_obj);
	if (!shndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	else
	{
		TSearchResultsObjectValue * srov;
		slim_bool retVal;
		srov=(TSearchResultsObjectValue*)slim_handle_lock(shndl);
		OIPFSearchResults_getResultsPeer(slim_nil,srov->ancestorOipfInstanceID,srov->fid,offset,count,&retVal);
		TScriptEngine_SetReturn_boolean(in_engine,retVal);
		slim_handle_unlock(shndl);
	}
}
void OIPFSearchResultsPrototype_abort(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_handle shndl;
	if (TDOMArgs_Length(in_argv))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	
	shndl = TDOMObj_GetObjectValue(TScriptEngine_Class(in_engine), in_obj);
	if (!shndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	else
	{
		TSearchResultsObjectValue * srov;
		srov=(TSearchResultsObjectValue*)slim_handle_lock(shndl);
		OIPFSearchResults_abortPeer(slim_nil,srov->ancestorOipfInstanceID,srov->fid);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(shndl);
	}
}
void OIPFSearchResultsPrototype_update(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_handle shndl;
	if (TDOMArgs_Length(in_argv))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	
	shndl = TDOMObj_GetObjectValue(TScriptEngine_Class(in_engine), in_obj);
	if (!shndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	else
	{
		TSearchResultsObjectValue * srov;
		srov=(TSearchResultsObjectValue*)slim_handle_lock(shndl);
		OIPFSearchResults_updatePeer(slim_nil,srov->ancestorOipfInstanceID,srov->fid);
		TScriptEngine_SetReturn_void(in_engine);
		slim_handle_unlock(shndl);
	}
}
void OIPFSearchResultsPrototype_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_handle shndl;
	if (TDOMArgs_Length(in_argv))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	
	shndl = TDOMObj_GetObjectValue(TScriptEngine_Class(in_engine), in_obj);
	if (!shndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	else
	{
		slim_int id;
		slim_int type;
		TSearchResultsObjectValue * srov;
		srov=(TSearchResultsObjectValue*)slim_handle_lock(shndl);
		OIPFSearchResults_itemPeer(slim_nil,srov->ancestorOipfInstanceID,srov->fid,&id,&type);
		switch(type)
		{
			/*sample implementation, there is no information in spec. about what kind of object this method should return*/
		case SEARCHRESULT_ITEM_PROGRAMMECOLLECTION:
			{
				TDOMObj obj;
				obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_ProgrammeCollection, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_METHOD_SEARCHRESULTS_ITEM);
				if (slim_nil != obj) {
					TScriptEngine_SetReturn_obj(in_engine, obj);
				} else {
					TScriptEngine_SetMemoryError(in_engine);
				}
			}
			break;
		case SEARCHRESULT_ITEM_UNDEFINED:
		default:
			TScriptEngine_SetReturn_void(in_engine);
		}
		slim_handle_unlock(shndl);
	}
}
slim_bool OIPFSearchResultsPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TSearchResultsObjectValue* pData;
	TOIPFSearchResultsProperty prop;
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
	case SLIM_TKID_DOM822A_length:
		{
			prop.fPropertyType = SEARCHRESULTS_PROPERTY_LENGTH;
			propertygetstatus = OIPFSearchResults_GetPropertyForIDPeer(slim_nil, pData->ancestorOipfInstanceID,pData->fid , &prop);
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMValue_SetInt(self, out_v,prop.fPropertyValue.flength);
			}
		}
		break;
	case SLIM_TKID_DOM822A_offset:
		{
			prop.fPropertyType = SEARCHRESULTS_PROPERTY_OFFSET;
			propertygetstatus = OIPFSearchResults_GetPropertyForIDPeer(slim_nil, pData->ancestorOipfInstanceID,pData->fid , &prop);
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMValue_SetInt(self, out_v,prop.fPropertyValue.foffset);
			}
		}
		break;
	case SLIM_TKID_DOM822A_totalSize:
		{
			prop.fPropertyType = SEARCHRESULTS_PROPERTY_TOTALSIZE;
			propertygetstatus = OIPFSearchResults_GetPropertyForIDPeer(slim_nil, pData->ancestorOipfInstanceID,pData->fid , &prop);
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMValue_SetInt(self, out_v,prop.fPropertyValue.ftotalSize);
			}
			else
			{
				TDOMValue_SetUndefined(out_v);
			}
		}
		break;
	}
	slim_handle_unlock(hndl);
	return slim_true;
}
slim_bool OIPFSearchResultsPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	return slim_true;
}

slim_bool
OIPFSearchResults_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
	return slim_true;
}
static void
OIPFSearchResultsObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TOIPFInstanceID * instanceId;
	slim_handle hndl = slim_nil;
	slim_handle phndl = slim_nil;
	TDOMObj pparent = slim_nil;
	TSearchResultsObjectValue * pData = slim_nil;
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
	if (in_reason==SLIM_DOMEXT_CREATIONREASON_ATTR_METADATASEARCH_RESULT)
	{
		TMetadataSearchObjectValue * parent=(TMetadataSearchObjectValue*)slim_handle_lock(phndl);
		instanceId = parent->ancestorOipfInstanceID;
		slim_handle_unlock(phndl);
		hndl = slim_handle_zeroalloc(sizeof(TSearchResultsObjectValue));
		if (hndl)
		{
			pData = slim_handle_lock(hndl);
			pData->ancestorOipfInstanceID = instanceId;
			pData->fid=(slim_int) in_ctor_param;
			slim_handle_unlock(hndl);
		}
		else{
			TScriptEngine_SetMemoryError(self);
			return;
		}
	}
	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
	TScriptEngine_SetReturn_obj(self, in_obj);
}

static void
DOMBind_OIPFSearchResultsClass_Init(TDOMObjClass *in_class)
{
}
static void
OIPFSearchResultsObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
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
SLIM_ROM TDOMExtClassEntry cDOMExtOIPFSearchResultsClass = 
{
	SLIM_DOM822_IF_MetadataSearch,
		SLIM_OBJCLASS_DOM_EXT_OIPF_METADATASEARCH, /* fClassID */
		SLIM_T("SearchResults"), /* fClassName */
		13, /* fClassNameLen */
		0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFSearchResultsClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFSearchResultsPrototype_Get, /* fAttributeGetter */
	OIPFSearchResultsPrototype_Set, /* fAttributeSetter */
	OIPFSearchResults_New, /* fConstructor */
	OIPFSearchResultsObj_Finalize, /* fDestructor */
	OIPFSearchResultsObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV_ERRATA */
#endif /* SLIM_CONFIG_USE_HBBTV */
