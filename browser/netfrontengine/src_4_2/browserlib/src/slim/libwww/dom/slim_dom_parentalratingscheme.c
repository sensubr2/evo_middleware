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

#include <slim/hbbtv/oipfpeer.h>
#include "oipf_peerwrapper.h"

#include "slim_dom_ext_framework.h"

#ifdef SLIM_CONFIG_USE_HBBTV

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

	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_ParentalRatingScheme, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW_PARENTALRATINGSCHEME);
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
	TParentalRatingSchemeObjectValue* pData = slim_nil;
	slim_handle hndl;
	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		if (pData->fParentalRatingScheme.fName) {
			if (TString_Length(pData->fParentalRatingScheme.fName) > 0) {
				slim_char * id;
				id = TString_Lock(pData->fParentalRatingScheme.fName);
#ifdef STB_PATCHES_218
				Oipf_DiscardOipfObjectByIDPeer(slim_nil, pData->ancestorOipfInstanceID, id);
#else
				Oipf_DiscardOipfObjectByIDPeer(slim_nil, &pData->ancestorOipfInstanceID, id);
#endif
				TString_Unlock(pData->fParentalRatingScheme.fName);
			}
			TString_Delete(pData->fParentalRatingScheme.fName);
			pData->fParentalRatingScheme.fName = slim_nil;
		}    
		slim_handle_unlock(hndl); 
		slim_handle_free(hndl);
	}
	
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}


slim_bool
OIPFParentalRatingSchemePrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	slim_handle hndl;
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TParentalRatingSchemeObjectValue* pData;
	TOIPFParentalRatingSchemeProperty property;
	slim_int propertygetstatus;
	slim_char* strProperty = slim_nil;
	engine_class = TScriptEngine_Class(self);
	
	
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
		case SLIM_TKID_DOM822A_name:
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
				TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
				propertygetstatus = SLIM_E_OK;
			}
			break;
		case SLIM_TKID_DOM822A_length:
			property.fPropertyType = PARENTALRATINGSCHEME_PROPERTY_LENGTH;
#ifdef STB_PATCHES_218
			propertygetstatus = OIPFParentalRatingScheme_GetPropertyForNamePeerWrapper(slim_nil, instanceId, strProperty, &property);
#else
			propertygetstatus = OIPFParentalRatingScheme_GetPropertyForNamePeerWrapper(slim_nil, &instanceId, strProperty, &property);
#endif
			if (SLIM_E_OK == propertygetstatus) {
				TDOMValue_SetInt(self, out_v,property.fPropertyValue.fLength);
			}
			break;
		case SLIM_TKID_DOM822A_threshold:
			property.fPropertyType = PARENTALRATINGSCHEME_PROPERTY_THRESHOLD_PARENTALRATINGID;
#ifdef STB_PATCHES_218
			propertygetstatus = OIPFParentalRatingScheme_GetPropertyForNamePeerWrapper(slim_nil, instanceId, strProperty, &property);
#else
			propertygetstatus = OIPFParentalRatingScheme_GetPropertyForNamePeerWrapper(slim_nil, &instanceId, strProperty, &property);
#endif
			if (SLIM_E_OK == propertygetstatus) {
				TDOMObj obj = slim_nil;
				TString thresholdId = (TString)property.fPropertyValue.fThresholdParentalRatingId;
				obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_ParentalRating, slim_nil, in_obj, (TString)thresholdId, SLIM_DOMEXT_CREATIONREASON_ATTR_PARENTALRATINGSCHEME_THRESHOLD);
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
	if (SLIM_E_OK != propertygetstatus) {
		TDOMValue_SetUndefined(out_v);
	}

	return slim_true;
}

static slim_bool
OIPFParentalRatingSchemePrototype_Set(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* nothing to do here, cause class has no mutable properties */
	return slim_true;
}


void
OIPFParentalRatingSchemePrototype_iconUri(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_handle hndl;
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TParentalRatingSchemeObjectValue* pData;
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
	
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	pData = slim_handle_lock(hndl);
	instanceId = pData->ancestorOipfInstanceID;
	slim_handle_unlock(hndl);
	
	propertygetstatus = SLIM_E_GENERIC;
	pData = slim_handle_lock(hndl);
	strProperty = TString_Lock(pData->fParentalRatingScheme.fName);
	TString_Unlock(pData->fParentalRatingScheme.fName);
	property.fPropertyType = PARENTALRATINGSCHEMEITEM_ICONURI_BYINDEX;
	property.fPropertyInValue.fIndex = index;
#ifdef STB_PATCHES_218
	propertygetstatus = OIPFParentalRatingScheme_GetValueByKeyForNamePeerWrapper(slim_nil, instanceId, strProperty, &property);
#else
	propertygetstatus = OIPFParentalRatingScheme_GetValueByKeyForNamePeerWrapper(slim_nil, &instanceId, strProperty, &property);
#endif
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

void
OIPFParentalRatingSchemePrototype_indexOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_handle hndl;
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TParentalRatingSchemeObjectValue* pData;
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
	
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	pData = slim_handle_lock(hndl);
	instanceId = pData->ancestorOipfInstanceID;
	slim_handle_unlock(hndl);
	
	propertygetstatus = SLIM_E_GENERIC;
	pData = slim_handle_lock(hndl);
	strProperty = TString_Lock(pData->fParentalRatingScheme.fName);
	TString_Unlock(pData->fParentalRatingScheme.fName);
	property.fPropertyType = PARENTALRATINGSCHEMEITEM_INDEXOFRATINGVALUE;
	property.fPropertyInValue.fRatingValue = ratingvalue;
#ifdef STB_PATCHES_218
	propertygetstatus = OIPFParentalRatingScheme_GetValueByKeyForNamePeerWrapper(slim_nil, instanceId, strProperty, &property);
#else
	propertygetstatus = OIPFParentalRatingScheme_GetValueByKeyForNamePeerWrapper(slim_nil, &instanceId, strProperty, &property);
#endif
	if (propertygetstatus == SLIM_E_OK)
	{
		TScriptEngine_SetReturn_long(in_engine, property.fPropertyOutValue.fIndexOf);
		return;
	}
	TScriptEngine_SetReturn_long(in_engine, -1);
}

void
OIPFParentalRatingSchemePrototype_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_handle hndl;
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TParentalRatingSchemeObjectValue* pData;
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
	
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	pData = slim_handle_lock(hndl);
	instanceId = pData->ancestorOipfInstanceID;
	slim_handle_unlock(hndl);
	
	propertygetstatus = SLIM_E_GENERIC;
	pData = slim_handle_lock(hndl);
	strProperty = TString_Lock(pData->fParentalRatingScheme.fName);
	TString_Unlock(pData->fParentalRatingScheme.fName);
	property.fPropertyType = PARENTALRATINGSCHEMEITEM_ITEM_BYINDEX;
	property.fPropertyInValue.fIndex = index;
#ifdef STB_PATCHES_218
	propertygetstatus = OIPFParentalRatingScheme_GetValueByKeyForNamePeerWrapper(slim_nil, instanceId, strProperty, &property);
#else
	propertygetstatus = OIPFParentalRatingScheme_GetValueByKeyForNamePeerWrapper(slim_nil, &instanceId, strProperty, &property);
#endif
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
	slim_char* pId = slim_nil;
	slim_handle hndl;
	slim_handle phndl;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TParentalRatingSchemeCollectionObjectValue* parentData;
	TDOMObj pparent = slim_nil;
	TParentalRatingSchemeObjectValue* pData;
	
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
	
	parentData = (TParentalRatingSchemeCollectionObjectValue*)slim_handle_lock(phndl);
	slim_handle_unlock(phndl);
	
	hndl = slim_handle_zeroalloc(sizeof(TParentalRatingSchemeObjectValue));
	if (hndl)
	{
		TString idcopy = slim_nil;
		pData = slim_handle_lock(hndl);
		pData->ancestorOipfInstanceID = parentData->ancestorOipfInstanceID;
		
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
	
	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
}

static void
DOMBind_OIPFParentalRatingSchemeClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFParentalRatingSchemeClass = 
{
	SLIM_DOM822_IF_ParentalRatingScheme,
	SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATINGSCHEME, /* fClassID */
	SLIM_T("ParentalRatingScheme"),	/* fClassName */
	20, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFParentalRatingSchemeClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFParentalRatingSchemePrototype_Get, /* fAttributesGetter */
	OIPFParentalRatingSchemePrototype_Set, /* fAttributesSetter */
	OIPFParentalRatingScheme_New, /* fConstructor */
	OIPFParentalRatingSchemeObj_Finalize, /* fDestructor */
	OIPFParentalRatingSchemeObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
