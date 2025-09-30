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

#ifdef SLIM_CONFIG_USE_HBBTV

#include <slim/hbbtv/oipfpeer.h>

#include "slim_dom_ext_framework.h"

enum {
	SLIM_OIPFPARENTALRATING_LABELS,
	SLIM_OIPFPARENTALRATING_NAME,
	SLIM_OIPFPARENTALRATING_REGION,
	SLIM_OIPFPARENTALRATING_SCHEME,
	SLIM_OIPFPARENTALRATING_VALUE
};

slim_bool
OIPFParentalRating_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_PARENTALRATING_SEQID, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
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
	TDOMValue value;
	slim_char* pId = slim_nil;
	slim_handle hndl;
	slim_handle phndl;
	TOIPFInstanceID instanceId;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TDOMObj pparent = slim_nil;
	TParentalRatingPData* pData;
	
	TDOMValue_SetUserData(&value, (slim_opaque)0);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);	
	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	
	pparent = (TDOMObj)in_ctor_ctx;
	
	TDOMObj_DOMValue(engine_class, pparent, &value);
	phndl = (slim_handle)TDOMValue_UserData(&value);
	if (!phndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	if (SLIM_DOMEXT_CREATIONREASON_PARENTALRATINGSCHEME_THRESHOLD == in_reason) {
		TParentalRatingSchemePData *scheme_pdata;

		scheme_pdata = (TParentalRatingSchemePData *)slim_handle_lock(phndl);
		instanceId = scheme_pdata->oipfInstanceID;
		slim_handle_unlock(phndl);
	} else {
		TParentalRatingListPData *list_pdata;

		list_pdata = (TParentalRatingListPData*)slim_handle_lock(phndl);
		instanceId = list_pdata->oipfInstanceID;
		slim_handle_unlock(phndl);
	}
	
	hndl = slim_handle_zeroalloc(sizeof(TParentalRatingPData));
	if (hndl)
	{
		TString idcopy = slim_nil;
		pData = slim_handle_lock(hndl);
		pData->oipfInstanceID = instanceId;
		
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
	
	TDOMValue_SetUserData(&value, (slim_opaque)hndl);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);	
}

static void
OIPFParentalRatingObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue value;
	TParentalRatingPData* pData = slim_nil;
	slim_handle hndl;
	TDOMObj_DOMValue(in_engine_class, in_obj, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		if (pData->fParentalRating.fId) {
			if (TString_Length(pData->fParentalRating.fId) > 0) {
				slim_char * id;
				id = TString_Lock(pData->fParentalRating.fId);
				Oipf_DiscardOipfObjectByIDPeer(slim_nil, &pData->oipfInstanceID, id);
				TString_Unlock(pData->fParentalRating.fId);
			}
			TString_Delete(pData->fParentalRating.fId);
			pData->fParentalRating.fId = slim_nil;
		}    
		slim_handle_unlock(hndl); 
		slim_handle_free(hndl);
	}
}

static void
DOMBind_OIPFParentalRatingClass_Init(TDOMObjClass *in_class)
{
}

static slim_bool
OIPFParentalRatingPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TDOMValue value;
	slim_handle hndl;
	TOIPFInstanceID instanceId;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TParentalRatingPData* pData;
	TOIPFParentalRatingProperty property;
	slim_int propertygetstatus;
	slim_char* strProperty = slim_nil;
	engine_class = TScriptEngine_Class(self);
	
	
	TDOMObj_DOMValue(engine_class, in_obj, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);
	if (!hndl) {
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}
	
	pData = slim_handle_lock(hndl);
	instanceId = pData->oipfInstanceID;
	slim_handle_unlock(hndl);
	
	propertygetstatus = SLIM_E_GENERIC;
	pData = slim_handle_lock(hndl);
	strProperty = TString_Lock(pData->fParentalRating.fId);
	TString_Unlock(pData->fParentalRating.fId);
	switch (in_tokenID) {
	case SLIM_OIPFPARENTALRATING_LABELS:
		property.fPropertyType = PARENTALRATING_PROPERTY_LABELS;
		propertygetstatus = OIPFParentalRating_GetPropertyForIDPeer(slim_nil, &instanceId, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(out_v,property.fPropertyValue.fLabels);
		break;
	case SLIM_OIPFPARENTALRATING_NAME:
		{
			property.fPropertyType = PARENTALRATING_PROPERTY_NAME;
			propertygetstatus = OIPFParentalRating_GetPropertyForIDPeer(slim_nil,&instanceId,strProperty, &property);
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
				TDOMValue_SetNewDOMString(out_v, tmpDomString);
			}
		}
		break;
	case SLIM_OIPFPARENTALRATING_REGION:
		{
			property.fPropertyType = PARENTALRATING_PROPERTY_REGION;
			propertygetstatus = OIPFParentalRating_GetPropertyForIDPeer(slim_nil,&instanceId,strProperty, &property);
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
				TDOMValue_SetNewDOMString(out_v, tmpDomString);
			}
		}
		break;
	case SLIM_OIPFPARENTALRATING_SCHEME:
		{
			property.fPropertyType = PARENTALRATING_PROPERTY_SCHEME;
			propertygetstatus = OIPFParentalRating_GetPropertyForIDPeer(slim_nil,&instanceId,strProperty, &property);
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
				TDOMValue_SetNewDOMString(out_v, tmpDomString);
			}
		}
		break;
	case SLIM_OIPFPARENTALRATING_VALUE:
		property.fPropertyType = PARENTALRATING_PROPERTY_VALUE;
		propertygetstatus = OIPFParentalRating_GetPropertyForIDPeer(slim_nil, &instanceId, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(out_v,property.fPropertyValue.fValue);
		break;
		default: 
			SLIM_ASSERT(slim_false);
			break;
	}
	return slim_true;
}

static slim_bool
OIPFParentalRatingPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	return slim_true;
}

SLIM_ROM TDOMExtMethod cDOMExtOIPFParentalRatingMethods[] = {0};

SLIM_ROM TDOMExtAttribute cDOMExtOIPFParentalRatingAttributes[] = {
	/* readonly Integer labels */
	{ SLIM_OIPFPARENTALRATING_LABELS, SLIM_T("labels"), 6,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0 },
	/* readonly String name */
	{ SLIM_OIPFPARENTALRATING_NAME, SLIM_T("name"), 4,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_STRING, 0 },
	/* readonly String region */
	{ SLIM_OIPFPARENTALRATING_REGION, SLIM_T("region"), 6,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_STRING, 0 },
	/* readonly String scheme */  
	{ SLIM_OIPFPARENTALRATING_SCHEME, SLIM_T("scheme"), 6,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_STRING, 0 },
	/* readonly Integer value */  
	{ SLIM_OIPFPARENTALRATING_VALUE, SLIM_T("value"), 5,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0 }
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFParentalRatingClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATING, /* fClassID */
	SLIM_T("ParentalRating"), /* fClassName */
	14, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFParentalRatingClass_Init, /* fInitializer */
	cDOMExtOIPFParentalRatingMethods, /* fMethods */
	sizeof(cDOMExtOIPFParentalRatingMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFParentalRatingAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFParentalRatingAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFParentalRatingPrototype_Get, /* fAttributesGetter */
	OIPFParentalRatingPrototype_Set, /* fAttributesSetter */
	OIPFParentalRating_New, /* fConstructor */
	OIPFParentalRatingObj_Finalize, /* fDestructor */
	OIPFParentalRatingObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
