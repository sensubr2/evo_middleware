/*
	slim_dom_searchmanager.c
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
#include <slim/hbbtv/oipfpeer_metadata.h>
slim_bool
OIPFMetadataSearch_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
	return slim_true;
}

static void
OIPFMetadataSearchObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	slim_handle hndl = slim_nil;
	slim_handle phndl = slim_nil;
	TDOMObj pparent = slim_nil;
	TMetadataSearchObjectValue * pData = slim_nil;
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
	if (in_reason==SLIM_DOMEXT_CREATIONREASON_METHOD_SEARCHMANAGER_CREATESEARCH)
	{
		TSearchManagerObjectValue * parent=(TSearchManagerObjectValue*)slim_handle_lock(phndl);
#ifdef STB_PATCHES_218
		instanceId = &parent->fOipfInstanceID;
#else
		instanceId = parent->fOipfInstanceID;
#endif
		slim_handle_unlock(phndl);
		hndl = slim_handle_zeroalloc(sizeof(TMetadataSearchObjectValue));
		if (hndl)
		{
			pData = slim_handle_lock(hndl);
			pData->ancestorOipfInstanceID = instanceId;
			pData->fid=(slim_int)in_ctor_param;
			slim_handle_unlock(hndl);
		}
		else{
			TScriptEngine_SetMemoryError(self);
			return;
		}
	}
	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
	TScriptEngine_SetReturn_obj(self,in_obj);
}


slim_bool OIPFMetadataSearchPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TMetadataSearchObjectValue* pData;
	TOIPFMetadataSearchProperty prop;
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
	case SLIM_TKID_DOM822A_searchTarget:
		{
			prop.fPropertyType = METADATASEARCH_PROPERTY_SEARCHTARGET;
			propertygetstatus = OIPFMetadataSearch_GetPropertyForIDPeer(slim_nil, pData->ancestorOipfInstanceID,pData->fid , &prop);
			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(self, out_v,prop.fPropertyValue.fSearchTarget);
		}
		break;
	case SLIM_TKID_DOM822A_query:
		{
			prop.fPropertyType = METADATASEARCH_PROPERTY_QUERY;
			propertygetstatus = OIPFMetadataSearch_GetPropertyForIDPeer(slim_nil, pData->ancestorOipfInstanceID,pData->fid , &prop);
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMObj obj=DOMExt_NewProtoInstance(self,SLIM_DOM822_IF_Query,slim_nil,in_obj,prop.fPropertyValue.fid,SLIM_DOMEXT_CREATIONREASON_ATTR_METADATASEARCH_QUERY);

			}
		}
		break;
	case SLIM_TKID_DOM822A_result:
		{
			prop.fPropertyType = METADATASEARCH_PROPERTY_RESULT;
			propertygetstatus = OIPFMetadataSearch_GetPropertyForIDPeer(slim_nil, pData->ancestorOipfInstanceID,pData->fid , &prop);
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMObj obj=DOMExt_NewProtoInstance(self,SLIM_DOM822_IF_SearchResults,slim_nil,in_obj,prop.fPropertyValue.fid,SLIM_DOMEXT_CREATIONREASON_ATTR_METADATASEARCH_QUERY);
				
			}
		}
		break;
	}
	slim_handle_unlock(hndl);
	return slim_true;
}
slim_bool OIPFMetadataSearchPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TMetadataSearchObjectValue* pData;
	TOIPFMetadataSearchProperty prop;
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
	case SLIM_TKID_DOM822A_query:
		{
			if(TDOMValue_IsObj(&out_v))
			{
				TDOMObj obj = TDOMValue_GetObj(&out_v);
				slim_handle shndl = TDOMObj_GetObjectValue(engine_class, obj);
				if (shndl)
				{
					TQueryObjectValue *qov=slim_handle_lock(shndl);
					prop.fPropertyType = METADATASEARCH_PROPERTY_QUERY;
					prop.fPropertyValue.fid=qov->fid;
					slim_handle_unlock(shndl);
					OIPFMetadataSearch_SetPropertyForIDPeer(slim_nil, pData->ancestorOipfInstanceID,pData->fid , &prop);
				}
			}	
		}
		break;
	}
	slim_handle_unlock(hndl);
	return slim_true;
}

void OIPFMetadataSearchPrototype_findProgrammesFromStream(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	/*Boolean findProgrammesFromStream( Channel channel, Integer startTime, Integer count )*/
	TScriptEngineClass * engine_class = slim_nil;
	TDOMObj obj;
	slim_int startTime;
	slim_int count;
	slim_int err;
	
	engine_class = TScriptEngine_Class(in_engine);
	
	if(TDOMArgs_Length(in_argv)!=3)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &startTime)) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &count)) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	err=TDOMArgs_GetDOMObj(in_argv,0,&obj);
	if (err != SLIM_E_OK || !obj) {
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	else if (SLIM_DOM822_IF_Channel==TDOMObj_GetInterface(engine_class, obj))
	{
		slim_handle phndl,shndl;
		phndl = TDOMObj_GetObjectValue(engine_class, obj);
		shndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		if (!phndl || !shndl) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		else
		{
			TChannelObjectValue * cov;
			slim_bool retVal=slim_false;
			TMetadataSearchObjectValue * msv;
			cov=(TChannelObjectValue*)slim_handle_lock(phndl);
			msv=(TMetadataSearchObjectValue*)slim_handle_lock(shndl);
			retVal=OIPFMetadataSearch_findProgrammesFromStreamPeer(slim_nil,msv->ancestorOipfInstanceID,msv->fid,cov->fChannel.fCcid,startTime,count);
			slim_handle_unlock(shndl);
			slim_handle_unlock(phndl);
			TScriptEngine_SetReturn_boolean(in_engine,retVal);
			return;
		}
	}
	else
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
}
void OIPFMetadataSearchPrototype_createQuery(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass * engine_class = slim_nil;
	/*Query createQuery( String field, Integer comparison, String value )*/
	slim_int comparision;
	TString tfield,tvalue;
	slim_handle shndl;
	TDOMString field,val;

	engine_class = TScriptEngine_Class(in_engine);
	
	if(TDOMArgs_Length(in_argv)!=3)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &comparision)) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	
	field=TDOMArgs_ToString(in_engine,in_argv,0);
	if (!field) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	val=TDOMArgs_ToString(in_engine,in_argv,0);
	if (!val) {
		TDOMString_Delete(field);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	tfield=String_NewSS(TDOMString_Lock(field),TDOMString_Length(field));
	if(!tfield)
	{
		TDOMString_Unlock(field);
		TDOMString_Delete(field);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	tvalue=String_NewSS(TDOMString_Lock(val),TDOMString_Length(val));
	if(!tvalue)
	{
		TString_Delete(tfield);
		TDOMString_Unlock(field);
		TDOMString_Delete(field);
		TDOMString_Unlock(val);
		TDOMString_Delete(val);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	shndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!shndl) {
		TScriptEngine_SetMemoryError(in_engine);
	}
	else
	{
		slim_bool retVal=slim_false;
		slim_int err;
		slim_int queryId;
		TMetadataSearchObjectValue * msv;
		msv=(TMetadataSearchObjectValue*)slim_handle_lock(shndl);
		err=OIPFMetadataSearch_createQueryPeer(slim_nil, msv->ancestorOipfInstanceID,msv->fid,tfield,comparision,tvalue,&queryId);
		if(err!=SLIM_E_OK)
		{
			TScriptEngine_SetReturn_void(in_engine);
		}
		else
		{
			DOMExt_NewProtoInstance(in_engine,SLIM_DOM822_IF_Query,in_argv,in_obj,queryId,SLIM_DOMEXT_CREATIONREASON_METHOD_METADATASEARCH_CREATEQUERY);
		}
		slim_handle_unlock(shndl);
	}
	TString_Delete(tfield);
	TString_Delete(tvalue);
	TDOMString_Unlock(field);
	TDOMString_Delete(field);
	TDOMString_Unlock(val);
	TDOMString_Delete(val);
}
void OIPFMetadataSearchPrototype_orderBy(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	/*void orderBy( String field, Boolean ascending )*/
	/*void orderBy( null, Boolean ascending )*/
	TScriptEngineClass * engine_class = slim_nil;
	TDOMValue val;
	slim_bool ascending;

	engine_class = TScriptEngine_Class(in_engine);

	if(TDOMArgs_Length(in_argv)!=2)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	ascending=TDOMArgs_ToBoolean(in_engine, in_argv, 1);

	TDOMArgs_GetItem(in_argv, 0, &val);
	if(jsFValue_IsNull(val))
	{
		slim_handle shndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		if (!shndl) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		else
		{
			TMetadataSearchObjectValue * msv;	
			msv=(TMetadataSearchObjectValue*)slim_handle_lock(shndl);
			OIPFMetadataSearch_orderByPeer(slim_nil,msv->ancestorOipfInstanceID,msv->fid,slim_nil,ascending);
			slim_handle_unlock(shndl);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
	}
	else
	{
		slim_handle shndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		if (!shndl) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		else
		{
			TString tfield;
			TDOMString field;
			TMetadataSearchObjectValue * msv;
			
			field=TDOMArgs_ToString(in_engine,in_argv,0);
			if (!field) {
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			tfield=String_NewSS(TDOMString_Lock(field),TDOMString_Length(field));
			if(!tfield)
			{
				TDOMString_Unlock(field);
				TDOMString_Delete(field);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			
			msv=(TMetadataSearchObjectValue*)slim_handle_lock(shndl);
			OIPFMetadataSearch_orderByPeer(slim_nil,msv->ancestorOipfInstanceID,msv->fid,(OIPFString)tfield,ascending);
			slim_handle_unlock(shndl);
			TDOMString_Unlock(field);
			TDOMString_Delete(field);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		
	}
}
void OIPFMetadataSearchPrototype_addChannelConstraint(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	/*void addChannelConstraint( Channel channel )*/
	/*void addChannelConstraint( ChannelList channels )*/
	/*void addChannelConstraint( null )*/
	TScriptEngineClass * engine_class = slim_nil;
	
	TDOMObj obj=slim_nil;
	slim_int err;
	TDOMValue val;
	
	engine_class = TScriptEngine_Class(in_engine);
	
	if(TDOMArgs_Length(in_argv)!=1)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	
	TDOMArgs_GetItem(in_argv, 0, &val);
	if(jsFValue_IsNull(val))
	{
		slim_handle shndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		if (!shndl) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		else
		{
			TMetadataSearchObjectValue * msv;
			msv=(TMetadataSearchObjectValue*)slim_handle_lock(shndl);
			OIPFMetadataSearch_addChannelConstraintPeer(slim_nil,msv->ancestorOipfInstanceID,msv->fid,slim_nil);
			slim_handle_unlock(shndl);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
	}
	err=TDOMArgs_GetDOMObj(in_argv,0,&obj);
	if (err != SLIM_E_OK || !obj) {
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	else if (SLIM_DOM822_IF_ChannelList==TDOMObj_GetInterface(engine_class, obj))
	{
		slim_handle phndl,shndl;
		phndl = TDOMObj_GetObjectValue(engine_class, obj);
		shndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		if (!phndl || !shndl) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		else
		{
			slim_int i=0;
			TChannelListObjectValue * clov;
			OIPFString str;
			TMetadataSearchObjectValue * msv;
			clov=(TChannelListObjectValue*)slim_handle_lock(phndl);
			msv=(TMetadataSearchObjectValue*)slim_handle_lock(shndl);
			for(;i<clov->fList.fCount;i++)
			{
				OIPFChannelList_GetCcIDByIndexPeer(slim_nil, clov->ancestorOipfInstanceID,i,&str);
				OIPFMetadataSearch_addChannelConstraintPeer(slim_nil,msv->ancestorOipfInstanceID,msv->fid,str);
			}
			slim_handle_unlock(shndl);
			slim_handle_unlock(phndl);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
	}
	else if (SLIM_DOM822_IF_Channel==TDOMObj_GetInterface(engine_class, obj))
	{
		slim_handle phndl,shndl;
		phndl = TDOMObj_GetObjectValue(engine_class, obj);
		shndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		if (!phndl || !shndl) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		else
		{
			TChannelObjectValue * cov;
			TMetadataSearchObjectValue * msv;
			cov=(TChannelObjectValue*)slim_handle_lock(phndl);
			msv=(TMetadataSearchObjectValue*)slim_handle_lock(shndl);
			OIPFMetadataSearch_addChannelConstraintPeer(slim_nil,msv->ancestorOipfInstanceID,msv->fid,cov->fChannel.fCcid);
			slim_handle_unlock(shndl);
			slim_handle_unlock(phndl);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
	}
	else
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
}
void OIPFMetadataSearchPrototype_addCurrentRatingConstraint(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass * engine_class = slim_nil;
	slim_handle shndl;
	engine_class = TScriptEngine_Class(in_engine);
	
	if(TDOMArgs_Length(in_argv)!=0)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}

	shndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!shndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	else
	{
		TMetadataSearchObjectValue * msv;
		msv=(TMetadataSearchObjectValue*)slim_handle_lock(shndl);
		OIPFMetadataSearch_addCurrentRatingConstraintPeer(slim_nil,msv->ancestorOipfInstanceID,msv->fid);
		slim_handle_unlock(shndl);
	}
}
void OIPFMetadataSearchPrototype_addRatingConstraint(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass * engine_class = slim_nil;
	
	TDOMObj obj=slim_nil;
	slim_int err;
	slim_int threshold;
	
	engine_class = TScriptEngine_Class(in_engine);

	if(TDOMArgs_Length(in_argv)!=2)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &threshold)) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	err=TDOMArgs_GetDOMObj(in_argv,0,&obj);
	if (err != SLIM_E_OK || !obj) {
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	else if(SLIM_DOM822_IF_ParentalRatingScheme!=TDOMObj_GetInterface(engine_class, obj))
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	else
	{
		slim_handle phndl,shndl;
		phndl = TDOMObj_GetObjectValue(engine_class, obj);
		shndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		if (!phndl || !shndl) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		else
		{
			TParentalRatingSchemeObjectValue * prsv;
			TMetadataSearchObjectValue * msv;
			prsv=(TParentalRatingSchemeObjectValue*)slim_handle_lock(phndl);
			msv=(TMetadataSearchObjectValue*)slim_handle_lock(shndl);
			OIPFMetadataSearch_addRatingConstraintPeer(slim_nil,msv->ancestorOipfInstanceID,msv->fid,(OIPFString*)(&prsv->fParentalRatingScheme.fName),threshold);
			slim_handle_unlock(shndl);
			slim_handle_unlock(phndl);
		}
	}
}


static void
DOMBind_OIPFMetadataSearchClass_Init(TDOMObjClass *in_class)
{
}
static void
OIPFMetadataSearchObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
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
SLIM_ROM TDOMExtClassEntry cDOMExtOIPFMetadataSearchClass = 
{
	SLIM_DOM822_IF_MetadataSearch,
		SLIM_OBJCLASS_DOM_EXT_OIPF_METADATASEARCH, /* fClassID */
		SLIM_T("MetadataSearch"), /* fClassName */
		14, /* fClassNameLen */
		0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFMetadataSearchClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFMetadataSearchPrototype_Get, /* fAttributeGetter */
	OIPFMetadataSearchPrototype_Set, /* fAttributeSetter */
	OIPFMetadataSearch_New, /* fConstructor */
	OIPFMetadataSearchObj_Finalize, /* fDestructor */
	OIPFMetadataSearchObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};
#endif
#endif
