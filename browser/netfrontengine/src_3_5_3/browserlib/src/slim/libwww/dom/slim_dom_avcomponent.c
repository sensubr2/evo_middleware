/*
	slim_dom_avcomponent.c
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
	SLIM_OIPFAVCOMPONENT_TYPE,
	SLIM_OIPFAVCOMPONENT_AUDIOCHANNELS,
	SLIM_OIPFAVCOMPONENT_ASPECTRATIO,
	SLIM_OIPFAVCOMPONENT_ENCODING,
	SLIM_OIPFAVCOMPONENT_LANGUAGE,
	SLIM_OIPFAVCOMPONENT_ENCRYPTED,
	SLIM_OIPFAVCOMPONENT_AUDIODESCRIPTION,
	SLIM_OIPFAVCOMPONENT_HEARINGIMPAIRED
};

static slim_bool
OIPFAVComponent_GetOIPFInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID* out_instanceID) {
	
	if (SLIM_E_OK != TDOMExt_GetOIPFInstanceID(in_engine, in_obj, out_instanceID)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_VALIDATION_ERR);
		return slim_false;
	}
	return slim_true;
}

slim_bool
OIPFAVComponent_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue v;
	TDOMObj obj = slim_nil;
	TScriptEngineClass  * engine_class = slim_nil;
	
	engine_class = TScriptEngine_Class(in_engine);
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_AVCOMPONENT_SEQID, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}

	TDOMValue_SetObj(&v,engine_class,obj);
	TScriptEngine_SetReturn_value(in_engine, &v);
	return slim_true;
}

static void
OIPFAVComponentObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TDOMValue v;
	TAVComponentPData *pData = slim_nil;
	slim_handle hndl;
	slim_int peerChannelCount = 0;
	TDOMObj parent = slim_nil;
	TVideoBroadcastPData* parentData = slim_nil;

	slim_int err;
	
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	
	TDOMValue_SetUserData(&v, (slim_opaque)0);
	TDOMObj_SetDOMValue(engine_class, in_obj, &v);	
	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	
	err = TDOMExt_GetPluginDataFromDomObj(self, (TDOMObj)in_ctor_ctx,(slim_opaque*)&parentData);
	
	if (parentData)
	{
		TString idcopy = slim_nil;
		hndl = (slim_handle)slim_handle_zeroalloc(sizeof(TAVComponentPData));
		if (hndl)
		{
			pData = (TAVComponentPData*)slim_handle_lock(hndl);
			pData->oipfInstanceID = parentData->oipfInstanceID;
			idcopy = String_NewTS((TString)in_ctor_param);
			if (!idcopy)
			{
				slim_handle_unlock(hndl);
				slim_handle_free(hndl);
				TScriptEngine_SetMemoryError(self);
				return ;
			}
			TString_Delete(in_ctor_param);
			in_ctor_param = slim_nil;
			pData->fId = (OIPFString)idcopy;
			slim_handle_unlock(hndl);
		}
		TDOMValue_SetUserData(&v, (slim_opaque)hndl);
		TDOMObj_SetDOMValue(engine_class, in_obj, &v);	
	}
}

static void
OIPFAVComponentObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
 	TDOMValue			v;
 	TAVComponentPData		* pData = slim_nil;
 	slim_handle			hndl = slim_nil;
 	
 	TDOMObj_DOMValue(in_engine_class, in_obj, &v);
 	hndl = (slim_handle)TDOMValue_UserData(&v);
 	SLIM_ASSERT(hndl != slim_nil);
 	if (hndl)
 	{
 		pData = slim_handle_lock(hndl);
 		if (pData->fId) {
 			TString_Delete(pData->fId);
			pData->fId = slim_nil;
 		}    
 		slim_handle_unlock(hndl); 
 		slim_handle_free(hndl);
		hndl = slim_nil;
 	}
}

static slim_bool
OIPFAVComponentPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TDOMValue				v;
	TOIPFInstanceID			instanceId;
	TOIPFAVComponentProperty	property;
	slim_handle				hndl = slim_nil;
	TAVComponentPData*			pData = slim_nil;
	slim_int				propertygetstatus = SLIM_E_GENERIC;
	slim_char				* strProperty = slim_nil;
	TScriptEngineClass		*engine_class = slim_nil;

	engine_class = TScriptEngine_Class(self);
	TDOMObj_DOMValue(engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return slim_true;
	}
	
	pData = slim_handle_lock(hndl);
	instanceId = pData->oipfInstanceID;
 	strProperty = TString_Lock(pData->fId);
 	TString_Unlock(pData->fId);

	switch (in_tokenID)
	{
	case SLIM_OIPFAVCOMPONENT_TYPE:
		property.fPropertyType = AVCOMPONENT_PROPERTY_TYPE;
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer(slim_nil, &instanceId, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(out_v,property.fPropertyValue.fType);
		break;
	case SLIM_OIPFAVCOMPONENT_AUDIOCHANNELS:
		property.fPropertyType = AVCOMPONENT_PROPERTY_AUDIOCHANNELS;
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer(slim_nil, &instanceId, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(out_v,property.fPropertyValue.fAudioChannels);
		break;
	case SLIM_OIPFAVCOMPONENT_ASPECTRATIO:
		property.fPropertyType = AVCOMPONENT_PROPERTY_ASPECTRATIO;
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer(slim_nil, &instanceId, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetDouble(out_v, property.fPropertyValue.fAspectRatio);
		break;
	case SLIM_OIPFAVCOMPONENT_ENCODING:
		property.fPropertyType = AVCOMPONENT_PROPERTY_ENCODING;
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer(slim_nil, &instanceId, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
		{
			TDOMString s;
			slim_char* conv = TString_Locate(property.fPropertyValue.fEncoding);
			SLIM_ASSERT(slim_strlen(conv) != 0);
			s = DOMString_NewSS(conv, slim_strlen(conv));
			TDOMValue_SetDOMString(out_v, s);
		}
		break;
	case SLIM_OIPFAVCOMPONENT_LANGUAGE:
		property.fPropertyType = AVCOMPONENT_PROPERTY_LANGUAGE;
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer(slim_nil, &instanceId, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
		{
			TDOMString s;
			slim_char* conv = TString_Locate(property.fPropertyValue.fLanguage);
			SLIM_ASSERT(slim_strlen(conv) != 0);
			s = DOMString_NewSS(conv, slim_strlen(conv));
			TDOMValue_SetDOMString(out_v, s);
		}
		
		break;
	case SLIM_OIPFAVCOMPONENT_ENCRYPTED:
		property.fPropertyType = AVCOMPONENT_PROPERTY_ENCRYPTED;
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer(slim_nil, &instanceId, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetBool(out_v, property.fPropertyValue.fEncrypted);
		break;
	case SLIM_OIPFAVCOMPONENT_AUDIODESCRIPTION:
		property.fPropertyType = AVCOMPONENT_PROPERTY_AUDIODESCRIPTION;
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer(slim_nil, &instanceId, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetBool(out_v, property.fPropertyValue.fAudioDescription);
		break;
	case SLIM_OIPFAVCOMPONENT_HEARINGIMPAIRED:
		property.fPropertyType = AVCOMPONENT_PROPERTY_HEARINGIMPAIRED;
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer(slim_nil, &instanceId, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetBool(out_v, property.fPropertyValue.fHearingImpaired);
		break;
	}

	return slim_true;
}

static slim_bool
OIPFAVComponentPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	return slim_true;
}

static void
DOMBind_OIPFAVComponentClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtMethod cDOMExtOIPFAVComponentMethods[] = {
	0
};
SLIM_ROM TDOMExtAttribute cDOMExtOIPFAVComponentAttributes[] = {
	/* readonly Integer type */
	{ SLIM_OIPFAVCOMPONENT_TYPE, SLIM_T("type"), 4,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0 },
	/* readonly Integer audioChannels */
	{ SLIM_OIPFAVCOMPONENT_AUDIOCHANNELS, SLIM_T("audioChannels"), 13,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0 },
	/* readonly Number aspectRatio */
	{ SLIM_OIPFAVCOMPONENT_ASPECTRATIO, SLIM_T("aspectRatio"), 11,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0 },
	/* readonly String encoding */  
	{ SLIM_OIPFAVCOMPONENT_ENCODING, SLIM_T("encoding"), 8,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_STRING, 0 },
	/* readonly String language */  
	{ SLIM_OIPFAVCOMPONENT_LANGUAGE, SLIM_T("language"), 8,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_STRING, 0 },
	/* readonly Boolean encrypted */  
	{ SLIM_OIPFAVCOMPONENT_ENCRYPTED, SLIM_T("encrypted"), 9,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_BOOL, 0 },
	/* readonly Boolean audioDescription */  
	{ SLIM_OIPFAVCOMPONENT_AUDIODESCRIPTION, SLIM_T("audioDescription"), 16,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_BOOL, 0 },
	/* readonly Boolean hearingImpaired */  
	{ SLIM_OIPFAVCOMPONENT_HEARINGIMPAIRED, SLIM_T("hearingImpaired"), 15,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_BOOL, 0 }
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFAVComponentClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_AVCOMPONENT, /* fClassID */
	SLIM_T("AVComponent"), /* fClassName */	
	11, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFAVComponentClass_Init, /* fInitializer */
	cDOMExtOIPFAVComponentMethods, /* fMethods */
	sizeof(cDOMExtOIPFAVComponentMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFAVComponentAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFAVComponentAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFAVComponentPrototype_Get, /* fAttributeGetter */
	OIPFAVComponentPrototype_Set, /* fAttributeSetter */
	OIPFAVComponent_New, /* fConstructor */
	OIPFAVComponentObj_Finalize, /* fDestructor */
	OIPFAVComponentObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
