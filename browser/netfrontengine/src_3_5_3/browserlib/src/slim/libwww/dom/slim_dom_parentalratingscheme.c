/*
	slim_dom_parentalratingscheme.c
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
	SLIM_OIPFPARENTALRATINGSCHEME_NAME,
	SLIM_OIPFPARENTALRATINGSCHEME_LENGTH,
	SLIM_OIPFPARENTALRATINGSCHEME_THRESHOLD
};


#if 0
static void 
prvHbbTVParentalRatingScheme_parsevalue(TScriptEngine in_engine,TDOMObj in_obj, slim_char* in_value, iTOIPFParentalRatingSchemeInfo *in_info)
{
	TJSString ts;
	slim_pix g_pix = slim_nil;
	slim_bool found1 = slim_false;
	slim_split_ss type_ss[2];
	
	TScriptEngineClass *engine_class = slim_nil;
	
	if(!in_engine||!in_obj||!in_value)
		return;
	
	SLIM_SPLIT_SS_SET(type_ss[0], in_value, slim_strlen(in_value));
	do {
		found1 = slim_splboth_char(type_ss, SLIM_C(','));
		slim_ss_zapwhite(&type_ss[1].s, &type_ss[1].len); 	
		ts = JSString_NewSS(type_ss[1].s,type_ss[1].len );	
		g_pix = TSpecList_Append(&in_info->fPrlist,&ts);		
		if (g_pix == slim_pix_nil) 
		{
			TJSString_Delete(ts);
			return;
		}	
		
	} while(found1);

	return;
}

#endif

slim_bool
OIPFParentalRatingScheme_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;

	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_PARENTALRATINGSCHEME_SEQID, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFParentalRatingSchemeObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue value;
	TParentalRatingSchemePData* pData = slim_nil;
	slim_handle hndl;
	TDOMObj_DOMValue(in_engine_class, in_obj, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		if (pData->fParentalRatingScheme.fName) {
			if (TString_Length(pData->fParentalRatingScheme.fName) > 0) {
				slim_char * id;
				id = TString_Lock(pData->fParentalRatingScheme.fName);
				Oipf_DiscardOipfObjectByIDPeer(slim_nil, &pData->oipfInstanceID, id);
				TString_Unlock(pData->fParentalRatingScheme.fName);
			}
			TString_Delete(pData->fParentalRatingScheme.fName);
			pData->fParentalRatingScheme.fName = slim_nil;
		}    
		slim_handle_unlock(hndl); 
		slim_handle_free(hndl);
	}
}


static slim_bool
OIPFParentalRatingSchemePrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TDOMValue value;
	slim_handle hndl;
	TOIPFInstanceID instanceId;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TParentalRatingSchemePData* pData;
	TOIPFParentalRatingSchemeProperty property;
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
	slim_handle_unlock(hndl);
	if (!pData->fParentalRatingScheme.fName) {
		TScriptEngine_SetReturn_null(self);
		return slim_false;
	}
	strProperty = TString_Lock(pData->fParentalRatingScheme.fName);
	TString_Unlock(pData->fParentalRatingScheme.fName);
	if (!strProperty) return slim_false;
	switch (in_tokenID)
	{
		case SLIM_OIPFPARENTALRATINGSCHEME_NAME:
			{
				TDOMString tmpDomString;
				if (strProperty) {
					tmpDomString = DOMString_NewSS(strProperty, slim_strlen(strProperty));
				} else {
					tmpDomString = DOMString_NewSS(SLIM_T("UNKNOWN"), 7);
				}
				if (!tmpDomString)
				{
					TScriptEngine_SetMemoryError(self);
					return slim_false;
				}
				TDOMValue_SetNewDOMString(out_v, tmpDomString);
			}
			break;
		case SLIM_OIPFPARENTALRATINGSCHEME_LENGTH:
			property.fPropertyType = PARENTALRATINGSCHEME_PROPERTY_LENGTH;
			propertygetstatus = OIPFParentalRatingScheme_GetPropertyForNamePeer(slim_nil, &instanceId, strProperty, &property);
			if (SLIM_E_OK == propertygetstatus) {
				TDOMValue_SetInt(out_v,property.fPropertyValue.fLength);
			}
			break;
		case SLIM_OIPFPARENTALRATINGSCHEME_THRESHOLD:
			property.fPropertyType = PARENTALRATINGSCHEME_PROPERTY_THRESHOLD_PARENTALRATINGID;
			propertygetstatus = OIPFParentalRatingScheme_GetPropertyForNamePeer(slim_nil, &instanceId, strProperty, &property);
			if (SLIM_E_OK == propertygetstatus) {
				TDOMObj obj = slim_nil;
				TString thresholdId = (TString)property.fPropertyValue.fThresholdParentalRatingId;
				obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_PARENTALRATING_SEQID, slim_nil, in_obj, (slim_opaque)thresholdId, SLIM_DOMEXT_CREATIONREASON_PARENTALRATINGSCHEME_THRESHOLD);
				TString_Delete(thresholdId);
				if (!obj) {
					TScriptEngine_SetMemoryError(self);
					return slim_false;
				}
				TDOMValue_SetObj(out_v, engine_class, obj);
			}
			break;
		default: 
			SLIM_ASSERT(slim_false);
			return slim_false;
			break;
	}
	return slim_true;
}

static slim_bool
OIPFParentalRatingSchemePrototype_Set(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* nothing to do here, cause class has no mutable properties */
	return slim_true;
}


static void
OIPFParentalRatingSchemePrototype_iconUri(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue value;
	slim_handle hndl;
	TOIPFInstanceID instanceId;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TParentalRatingSchemePData* pData;
	TOIPFParentalRatingSchemeItemProperty property;
	slim_int propertygetstatus;
	slim_int index;
	slim_char* strProperty = slim_nil;
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 0, &index)) {
		return;
	}
	
	TDOMObj_DOMValue(engine_class, in_obj, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);
	if (!hndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	pData = slim_handle_lock(hndl);
	instanceId = pData->oipfInstanceID;
	slim_handle_unlock(hndl);
	
	propertygetstatus = SLIM_E_GENERIC;
	pData = slim_handle_lock(hndl);
	strProperty = TString_Lock(pData->fParentalRatingScheme.fName);
	TString_Unlock(pData->fParentalRatingScheme.fName);
	property.fPropertyType = PARENTALRATINGSCHEMEITEM_ICONURI_BYINDEX;
	property.fPropertyInValue.fIndex = index;
	propertygetstatus = OIPFParentalRatingScheme_GetValueByKeyForNamePeer(slim_nil, &instanceId, strProperty, &property);
	if (propertygetstatus == SLIM_E_OK)
	{
		TDOMString tmpDomString;
		tmpDomString = DOMString_NewTS((TString)property.fPropertyOutValue.fIconURI);
		if (!tmpDomString)
		{
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		TString_Delete((TString)property.fPropertyOutValue.fIconURI);
		TScriptEngine_SetReturn_DOMString(in_engine, tmpDomString);
		return;
	}
	TScriptEngine_SetReturn_null(in_engine);
}

static void
OIPFParentalRatingSchemePrototype_indexOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue value;
	slim_handle hndl;
	TOIPFInstanceID instanceId;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TParentalRatingSchemePData* pData;
	TOIPFParentalRatingSchemeItemProperty property;
	slim_int propertygetstatus;
	slim_char* ratingvalue;
	slim_char* strProperty = slim_nil;
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_String(in_engine, in_argv, slim_true, 0, &ratingvalue)) {
		return;
	}
	
	if (slim_strlen(ratingvalue) == 0) {
		TScriptEngine_SetReturn_long(in_engine, -1);

		return;
	}
	
	TDOMObj_DOMValue(engine_class, in_obj, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);
	if (!hndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	pData = slim_handle_lock(hndl);
	instanceId = pData->oipfInstanceID;
	slim_handle_unlock(hndl);
	
	propertygetstatus = SLIM_E_GENERIC;
	pData = slim_handle_lock(hndl);
	strProperty = TString_Lock(pData->fParentalRatingScheme.fName);
	TString_Unlock(pData->fParentalRatingScheme.fName);
	property.fPropertyType = PARENTALRATINGSCHEMEITEM_INDEXOFRATINGVALUE;
	property.fPropertyInValue.fRatingValue = ratingvalue;
	propertygetstatus = OIPFParentalRatingScheme_GetValueByKeyForNamePeer(slim_nil, &instanceId, strProperty, &property);
	if (propertygetstatus == SLIM_E_OK)
	{
		TScriptEngine_SetReturn_long(in_engine, property.fPropertyOutValue.fIndexOf);
		return;
	}
	TScriptEngine_SetReturn_long(in_engine, -1);
}

static void
OIPFParentalRatingSchemePrototype_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue value;
	slim_handle hndl;
	TOIPFInstanceID instanceId;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TParentalRatingSchemePData* pData;
	TOIPFParentalRatingSchemeItemProperty property;
	slim_int propertygetstatus;
	slim_int index;
	slim_char* strProperty = slim_nil;

	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 0, &index)) {
		return;
	}
	
	TDOMObj_DOMValue(engine_class, in_obj, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);
	if (!hndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	pData = slim_handle_lock(hndl);
	instanceId = pData->oipfInstanceID;
	slim_handle_unlock(hndl);
	
	propertygetstatus = SLIM_E_GENERIC;
	pData = slim_handle_lock(hndl);
	strProperty = TString_Lock(pData->fParentalRatingScheme.fName);
	TString_Unlock(pData->fParentalRatingScheme.fName);
	property.fPropertyType = PARENTALRATINGSCHEMEITEM_ITEM_BYINDEX;
	property.fPropertyInValue.fIndex = index;
	propertygetstatus = OIPFParentalRatingScheme_GetValueByKeyForNamePeer(slim_nil, &instanceId, strProperty, &property);
	if (propertygetstatus == SLIM_E_OK)
	{
		TDOMString tmpDomString;
		tmpDomString = DOMString_NewTS((TString)property.fPropertyOutValue.fItem);
		if (!tmpDomString)
		{
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		TString_Delete((TString)property.fPropertyOutValue.fItem);
		TScriptEngine_SetReturn_DOMString(in_engine, tmpDomString);
		return;
	}
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFParentalRatingSchemeObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TDOMValue value;
	slim_char* pId = slim_nil;
	slim_handle hndl;
	slim_handle phndl;
	TOIPFInstanceID instanceId;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TParentalRatingSchemeListPData* parentData;
	TDOMObj pparent = slim_nil;
	TParentalRatingSchemePData* pData;
	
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
	
	parentData = (TParentalRatingSchemeListPData*)slim_handle_lock(phndl);
	instanceId = parentData->oipfInstanceID;
	slim_handle_unlock(phndl);
	
	hndl = slim_handle_zeroalloc(sizeof(TParentalRatingSchemePData));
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
		
		pData->fParentalRatingScheme.fName = idcopy;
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
DOMBind_OIPFParentalRatingSchemeClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtAttribute cDOMExtOIPFParentalRatingSchemeAttributes[] = {
	/* readonly String name */
	{ SLIM_OIPFPARENTALRATINGSCHEME_NAME, SLIM_T("name"), 4,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_STRING, 0 },
	/* readonly Integer length */
	{ SLIM_OIPFPARENTALRATINGSCHEME_LENGTH, SLIM_T("length"), 6,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0 },
	/* readonly ParentalRating threshold */
	{ SLIM_OIPFPARENTALRATINGSCHEME_THRESHOLD, SLIM_T("threshold"), 9,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_UNDEFINED, 0 }
};

SLIM_ROM TDOMExtMethod cDOMExtOIPFParentalRatingSchemeMethods[] = {
	/* String iconUri( Integer index ) */
	{ SLIM_T("iconUri"), 7, OIPFParentalRatingSchemePrototype_iconUri, 0 },
	/* Integer indexOf( String ratingValue ) */
	{ SLIM_T("indexOf"), 7, OIPFParentalRatingSchemePrototype_indexOf, 0 },
	/* String item( Integer index ) */
	{ SLIM_T("item"), 4, OIPFParentalRatingSchemePrototype_item, 0 }
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFParentalRatingSchemeClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATINGSCHEME, /* fClassID */
	SLIM_T("ParentalRatingScheme"),	/* fClassName */
	20, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFParentalRatingSchemeClass_Init, /* fInitializer */
	cDOMExtOIPFParentalRatingSchemeMethods, /* fMethods */
	sizeof(cDOMExtOIPFParentalRatingSchemeMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFParentalRatingSchemeAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFParentalRatingSchemeAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFParentalRatingSchemePrototype_Get, /* fAttributesGetter */
	OIPFParentalRatingSchemePrototype_Set, /* fAttributesSetter */
	OIPFParentalRatingScheme_New, /* fConstructor */
	OIPFParentalRatingSchemeObj_Finalize, /* fDestructor */
	OIPFParentalRatingSchemeObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
