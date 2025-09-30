/*
	slim_dom_parentalrating.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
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

slim_bool
OIPFParentalRating_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_ParentalRating, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW_PARENTALRATING);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFParentalRatingObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	slim_char* pId = slim_nil;
	slim_handle hndl;
	slim_handle phndl;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TDOMObj pparent = slim_nil;
	TParentalRatingObjectValue * pData;
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	
	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)slim_nil);

	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	
	pparent = (TDOMObj)in_ctor_ctx;
	
	phndl = TDOMObj_GetObjectValue(engine_class, pparent);
	if (!phndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	if (SLIM_DOMEXT_CREATIONREASON_ATTR_PARENTALRATINGSCHEME_THRESHOLD == in_reason) {
		TParentalRatingSchemeObjectValue *scheme_pdata;

		scheme_pdata = (TParentalRatingSchemeObjectValue *)slim_handle_lock(phndl);
		instanceId = scheme_pdata->ancestorOipfInstanceID;
		slim_handle_unlock(phndl);
	} else {
		TParentalRatingCollectionObjectValue *list_pdata;

		list_pdata = (TParentalRatingCollectionObjectValue*)slim_handle_lock(phndl);
		instanceId = list_pdata->ancestorOipfInstanceID;
		slim_handle_unlock(phndl);
	}
	
	hndl = slim_handle_zeroalloc(sizeof(TParentalRatingObjectValue));
	if (hndl)
	{
		TString idcopy = slim_nil;
		pData = slim_handle_lock(hndl);
		pData->ancestorOipfInstanceID = instanceId;
		
		idcopy = String_NewTS((TString)in_ctor_param);
		if (!idcopy)
		{
			slim_handle_unlock(hndl);
			slim_handle_free(hndl);
			
			TScriptEngine_SetMemoryError(self);
			return ;
		}
		
		pData->fParentalRating.fId = idcopy;
		slim_handle_unlock(hndl);
		
	}
	
	if (!hndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
}

static void
OIPFParentalRatingObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TParentalRatingObjectValue* pData = slim_nil;
	slim_handle hndl;
	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		if (pData->fParentalRating.fId) {
			if (TString_Length(pData->fParentalRating.fId) > 0) {
				slim_char * id;
				id = TString_Lock(pData->fParentalRating.fId);
#ifdef STB_PATCHES_218
				Oipf_DiscardOipfObjectByIDPeer(slim_nil, pData->ancestorOipfInstanceID, id);
#else
				Oipf_DiscardOipfObjectByIDPeer(slim_nil, &pData->ancestorOipfInstanceID, id);
#endif
				TString_Unlock(pData->fParentalRating.fId);
			}
			TString_Delete(pData->fParentalRating.fId);
			pData->fParentalRating.fId = slim_nil;
		}    
		slim_handle_unlock(hndl); 
		slim_handle_free(hndl);
	}
	
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

static void
DOMBind_OIPFParentalRatingClass_Init(TDOMObjClass *in_class)
{
}

slim_bool
OIPFParentalRatingPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	slim_handle hndl;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TParentalRatingObjectValue* pData;
	TOIPFParentalRatingProperty property;
	slim_int propertygetstatus;
	slim_char* strProperty = slim_nil;
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl) {
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}
	
	pData = slim_handle_lock(hndl);
	instanceId = pData->ancestorOipfInstanceID;
	slim_handle_unlock(hndl);
	
	propertygetstatus = SLIM_E_GENERIC;
	pData = slim_handle_lock(hndl);
	strProperty = TString_Lock(pData->fParentalRating.fId);
	TString_Unlock(pData->fParentalRating.fId);
	switch (in_tokenID) {
	case SLIM_TKID_DOM822A_labels:
		property.fPropertyType = PARENTALRATING_PROPERTY_LABELS;
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFParentalRating_GetPropertyForIDPeerWrapper(slim_nil, instanceId, strProperty, &property);
#else
		propertygetstatus = OIPFParentalRating_GetPropertyForIDPeerWrapper(slim_nil, &instanceId, strProperty, &property);
#endif
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(self, out_v,property.fPropertyValue.fLabels);
		break;
	case SLIM_TKID_DOM822A_name:
		{
			property.fPropertyType = PARENTALRATING_PROPERTY_NAME;
#ifdef STB_PATCHES_218
			propertygetstatus = OIPFParentalRating_GetPropertyForIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
			propertygetstatus = OIPFParentalRating_GetPropertyForIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
#endif
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMString tmpDomString;
				tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fName);
				if (!tmpDomString)
				{
					TScriptEngine_SetMemoryError(self);
					return slim_false;
				}
				TString_Delete((TString)property.fPropertyValue.fName);
				TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
			}
		}
		break;
	case SLIM_TKID_DOM822A_region:
		{
			property.fPropertyType = PARENTALRATING_PROPERTY_REGION;
#ifdef STB_PATCHES_218
			propertygetstatus = OIPFParentalRating_GetPropertyForIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
			propertygetstatus = OIPFParentalRating_GetPropertyForIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
#endif
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMString tmpDomString;
				tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fRegion);
				if (!tmpDomString)
				{
					TScriptEngine_SetMemoryError(self);
					return slim_false;
				}
				TString_Delete((TString)property.fPropertyValue.fRegion);
				TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
			}
		}
		break;
	case SLIM_TKID_DOM822A_scheme:
		{
			property.fPropertyType = PARENTALRATING_PROPERTY_SCHEME;
#ifdef STB_PATCHES_218
			propertygetstatus = OIPFParentalRating_GetPropertyForIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
			propertygetstatus = OIPFParentalRating_GetPropertyForIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
#endif
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMString tmpDomString;
				tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fScheme);
				if (!tmpDomString)
				{
					TScriptEngine_SetMemoryError(self);
					return slim_false;
				}
				TString_Delete((TString)property.fPropertyValue.fScheme);
				TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
			}
		}
		break;
	case SLIM_TKID_DOM822A_value:
		property.fPropertyType = PARENTALRATING_PROPERTY_VALUE;
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFParentalRating_GetPropertyForIDPeerWrapper(slim_nil, instanceId, strProperty, &property);
#else
		propertygetstatus = OIPFParentalRating_GetPropertyForIDPeerWrapper(slim_nil, &instanceId, strProperty, &property);
#endif
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(self, out_v,property.fPropertyValue.fValue);
		break;
		default: 
			SLIM_ASSERT(slim_false);
			return slim_false;
			break;
	}
	if (propertygetstatus != SLIM_E_OK){
		TDOMValue_SetUndefined(out_v);	
	}
	return slim_true;
}

static slim_bool
OIPFParentalRatingPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	return slim_true;
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFParentalRatingClass = 
{
	SLIM_DOM822_IF_ParentalRating,
	SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATING, /* fClassID */
	SLIM_T("ParentalRating"), /* fClassName */
	14, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFParentalRatingClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFParentalRatingPrototype_Get, /* fAttributesGetter */
	OIPFParentalRatingPrototype_Set, /* fAttributesSetter */
	OIPFParentalRating_New, /* fConstructor */
	OIPFParentalRatingObj_Finalize, /* fDestructor */
	OIPFParentalRatingObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
