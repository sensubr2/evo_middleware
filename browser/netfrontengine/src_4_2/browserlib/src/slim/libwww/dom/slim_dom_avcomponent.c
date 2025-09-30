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

#include <slim/hbbtv/oipfpeer.h>
#include "oipf_peerwrapper.h"

#include "slim_dom_ext_framework.h"

#ifdef SLIM_CONFIG_USE_HBBTV

slim_bool
OIPFAVComponent_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue v;
	TDOMObj obj = slim_nil;
	TScriptEngineClass * engine_class = slim_nil;
	
	engine_class = TScriptEngine_Class(in_engine);
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_AVComponent, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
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
	/* we get the avComponentArrayObject as parent which holds the Videobroadcast or AVControl 
	 * as its ancestorOipfInstanceID, this ancestor is set
	 * for this OIPFAVComponentObj_Creator ancestorOipfInstanceID*/
	
	TAVComponentObjectValue *pData = slim_nil;
	slim_handle hndl;
	slim_int peerChannelCount = 0;
	TDOMObj parent = slim_nil;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	
	slim_handle parentHndl = slim_nil;
	TDOMObj pparent = slim_nil;

	pparent = (TDOMObj)in_ctor_ctx;
	if (!pparent) {
						TScriptEngine_SetMemoryError(self);
						return ;
					}

	parentHndl = TDOMObj_GetObjectValue(engine_class, pparent);
	if (!parentHndl) {
		TScriptEngine_SetMemoryError(self);
			return;
		}

	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)slim_nil);

	switch (in_reason) {

	case SLIM_DOMEXT_CREATIONREASON_INDEXED_AVCONTROL_AVCOMPONENTARRAY_GETCOMPONENT:
		/* fall through */
	case SLIM_DOMEXT_CREATIONREASON_INDEXED_VIDEOBROADCAST_AVCOMPONENTARRAY_GETCOMPONENT:
		{
			TAVComponentArrayObjectValue* parentData = slim_nil;
			parentData = (TAVComponentArrayObjectValue*)slim_handle_lock(parentHndl);
			if (parentData)
			{
				TString idcopy = slim_nil;
				hndl = (slim_handle)slim_handle_zeroalloc(sizeof(TAVComponentObjectValue));
				if (hndl)
				{
					pData = (TAVComponentObjectValue*)slim_handle_lock(hndl);
#ifdef STB_PATCHES_218
					pData->ancestorOipfInstanceID = parentData->ancestorOipfInstanceID;
#else
					pData->ancestorOipfInstanceID = &parentData->ancestorOipfInstanceID;
#endif
					idcopy = String_NewTS((TString)in_ctor_param);
					if (!idcopy)
					{
						slim_handle_unlock(parentHndl);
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
				TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
				slim_handle_unlock(parentHndl);
               
			}
        break;
		}
	case SLIM_DOMEXT_CREATIONREASON_NEW:
		/* fall through */
	default:
		return;
	}
}

static void
OIPFAVComponentObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
 	TAVComponentObjectValue * pData = slim_nil;
 	slim_handle hndl = slim_nil;
 	
	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
 	SLIM_ASSERT(hndl != slim_nil);
 	if (hndl)
 	{
 		pData = (TAVComponentObjectValue*)slim_handle_lock(hndl);
 		if (pData->fId) {
 			TString_Delete(pData->fId);
			pData->fId = slim_nil;
 		}    
 		slim_handle_unlock(hndl); 
 		slim_handle_free(hndl);
		hndl = slim_nil;
 	}
	
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFAVComponentPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TOIPFAVComponentProperty property;
	slim_handle hndl = slim_nil;
	TAVComponentObjectValue * pData = slim_nil;
	slim_int propertygetstatus = SLIM_E_GENERIC;
	slim_char * strProperty = slim_nil;
	TScriptEngineClass *engine_class = slim_nil;

	engine_class = TScriptEngine_Class(self);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return slim_true;
	}
	
	pData = (TAVComponentObjectValue*)slim_handle_lock(hndl);
 	strProperty = TString_Lock(pData->fId);
 	TString_Unlock(pData->fId);

	switch (in_tokenID)
	{
	case SLIM_TKID_DOM822A_type:
		property.fPropertyType = AVCOMPONENT_PROPERTY_TYPE;
#ifdef STB_PATCHES_207
		property.fPropertyValue.fEncoding = slim_nil;
		
#endif
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, strProperty, &property);
#else
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, strProperty, &property);
#endif
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(self, out_v,property.fPropertyValue.fType);
#ifdef STB_PATCHES_207
		if ((slim_int) property.fPropertyValue.fEncoding > 0x1000)  /* check for valid TString (ugh!!! testing) */
			TString_Delete(property.fPropertyValue.fEncoding);
		#endif
		break;
	case SLIM_TKID_DOM822A_audioChannels:
		property.fPropertyType = AVCOMPONENT_PROPERTY_AUDIOCHANNELS;
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, strProperty, &property);
#else
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, strProperty, &property);
#endif

		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(self, out_v,property.fPropertyValue.fAudioChannels);
		break;
	case SLIM_TKID_DOM822A_aspectRatio:
		property.fPropertyType = AVCOMPONENT_PROPERTY_ASPECTRATIO;
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, strProperty, &property);
#else
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, strProperty, &property);
#endif
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetDouble(self, out_v, property.fPropertyValue.fAspectRatio);
		break;
	case SLIM_TKID_DOM822A_encoding:
		property.fPropertyType = AVCOMPONENT_PROPERTY_ENCODING;
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, strProperty, &property);
#else
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, strProperty, &property);
#endif
		if (propertygetstatus == SLIM_E_OK)
		{
			TDOMString s;
			slim_char* conv = TString_Locate(property.fPropertyValue.fEncoding);
			SLIM_ASSERT(slim_strlen(conv) != 0);
			s = DOMString_NewSS(conv, slim_strlen(conv));
			TDOMValue_SetDOMString(self, out_v, s);
		}
		break;
	case SLIM_TKID_DOM822A_language:
		property.fPropertyType = AVCOMPONENT_PROPERTY_LANGUAGE;
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, strProperty, &property);
#else		
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, strProperty, &property);
#endif
		if (propertygetstatus == SLIM_E_OK)
		{
			TDOMString s;
			slim_char* conv = TString_Locate(property.fPropertyValue.fLanguage);
			SLIM_ASSERT(slim_strlen(conv) != 0);
			s = DOMString_NewSS(conv, slim_strlen(conv));
			TDOMValue_SetDOMString(self, out_v, s);
			TDOMString_Delete(s);
		}
		
		break;
	case SLIM_TKID_DOM822A_encrypted:
		property.fPropertyType = AVCOMPONENT_PROPERTY_ENCRYPTED;
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, strProperty, &property);
#else
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, strProperty, &property);
#endif		
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetBool(out_v, property.fPropertyValue.fEncrypted);
		break;
	case SLIM_TKID_DOM822A_audioDescription:
		property.fPropertyType = AVCOMPONENT_PROPERTY_AUDIODESCRIPTION;
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, strProperty, &property);
#else
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, strProperty, &property);
#endif		
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetBool(out_v, property.fPropertyValue.fAudioDescription);
		break;
	case SLIM_TKID_DOM822A_hearingImpaired:
		property.fPropertyType = AVCOMPONENT_PROPERTY_HEARINGIMPAIRED;
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, strProperty, &property);
#else
		propertygetstatus = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, strProperty, &property);
#endif		
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetBool(out_v, property.fPropertyValue.fHearingImpaired);
		break;
	}
	
	if(propertygetstatus != SLIM_E_OK){
		/* setting the out value to undefined in the case that the peer delivers no data */
		TDOMValue_SetUndefined(out_v);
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

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFAVComponentClass = 
{
	SLIM_DOM822_IF_AVComponent,
	SLIM_OBJCLASS_DOM_EXT_OIPF_AVCOMPONENT, /* fClassID */
	SLIM_T("AVComponent"), /* fClassName */	
	11, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFAVComponentClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFAVComponentPrototype_Get, /* fAttributeGetter */
	OIPFAVComponentPrototype_Set, /* fAttributeSetter */
	OIPFAVComponent_New, /* fConstructor */
	OIPFAVComponentObj_Finalize, /* fDestructor */
	OIPFAVComponentObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
