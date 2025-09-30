/*
	slim_dom_programme.c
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
#include "slim_dom_ext_private.h"
#include <slim/private/token/dom822const.h>

#ifdef SLIM_CONFIG_USE_HBBTV

slim_bool
OIPFProgramme_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_Programme, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW_PROGRAMME);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFProgrammeObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	slim_char* pId = slim_nil;
	slim_handle hndl;
	slim_handle phndl;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TProgrammeCollectionObjectValue* parentData;
	TDOMObj pparent = slim_nil;
	TProgrammeObjectValue* pData;

	pparent = (TDOMObj)in_ctor_ctx;

	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)slim_nil);
	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}

	phndl = TDOMObj_GetObjectValue(engine_class, pparent);
	if (!phndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}

	parentData = (TProgrammeCollectionObjectValue*)slim_handle_lock(phndl);
	slim_handle_unlock(phndl);

	hndl = slim_handle_zeroalloc(sizeof(TProgrammeObjectValue));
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

		pData->fProgramme.fId = idcopy;
		slim_handle_unlock(hndl);

	}

	if (!hndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}

	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
}


static void
OIPFProgrammeObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TProgrammeObjectValue* pData = slim_nil;
	slim_handle hndl;
	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		if (pData->fProgramme.fId) {
			if (TString_Length(pData->fProgramme.fId) > 0) {
				slim_char * id;
				id = TString_Lock(pData->fProgramme.fId);
#ifdef STB_PATCHES_218
				Oipf_DiscardOipfObjectByIDPeer(slim_nil, pData->ancestorOipfInstanceID, id);
#else
				Oipf_DiscardOipfObjectByIDPeer(slim_nil, &pData->ancestorOipfInstanceID, id);
#endif
				TString_Unlock(pData->fProgramme.fId);
			}
			TString_Delete(pData->fProgramme.fId);
			pData->fProgramme.fId = slim_nil;
		}
		slim_handle_unlock(hndl);
		slim_handle_free(hndl);
	}
	
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFProgrammePrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	slim_handle hndl;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TProgrammeObjectValue* pData;
	TOIPFProgrammeProperty property;
	slim_int propertygetstatus;
	slim_char* strProperty = slim_nil;
	engine_class = TScriptEngine_Class(self);

	propertygetstatus = SLIM_E_GENERIC;

	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl) {
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}

	pData = slim_handle_lock(hndl);
	strProperty = TString_Lock(pData->fProgramme.fId);
	TString_Unlock(pData->fProgramme.fId);
	switch (in_tokenID) {
	case SLIM_TKID_DOM822A_duration:
		property.fPropertyType = PROGRAMME_PROPERTY_DURATION;
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFProgramme_GetPropertyForIDPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, strProperty, &property);
#else
		propertygetstatus = OIPFProgramme_GetPropertyForIDPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, strProperty, &property);
#endif
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(self, out_v,property.fPropertyValue.fDuration);
		break;
	case SLIM_TKID_DOM822A_startTime:
		property.fPropertyType = PROGRAMME_PROPERTY_STARTTIME;
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFProgramme_GetPropertyForIDPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, strProperty, &property);
#else
		propertygetstatus = OIPFProgramme_GetPropertyForIDPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, strProperty, &property);
#endif
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(self, out_v,property.fPropertyValue.fStartTime);
		break;
	case SLIM_TKID_DOM822A_parentalRating:
		{
			TDOMObj obj = slim_nil;
			TDOMString dsParentalRatingId;
			slim_char *parentalRatingId;
			property.fPropertyType = PROGRAMME_PROPERTY_PARENTALRATINGCOLLECTIONID;
#ifdef STB_PATCHES_218
			propertygetstatus = OIPFProgramme_GetPropertyForIDPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, strProperty, &property);
#else
			propertygetstatus = OIPFProgramme_GetPropertyForIDPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, strProperty, &property);
#endif

			if (propertygetstatus != SLIM_E_OK)
			{
				TScriptEngine_SetReturn_void(self);
				slim_handle_unlock(hndl);
				return slim_true;
			}

			dsParentalRatingId = DOMString_NewTS((TString)property.fPropertyValue.fParentalRatingCollectionId);
			if (!dsParentalRatingId)
			{
				TScriptEngine_SetMemoryError(self);
				slim_handle_unlock(hndl);
				return slim_true;
			}
			TString_Delete((TString)property.fPropertyValue.fParentalRatingCollectionId);

			parentalRatingId = TDOMString_Lock(dsParentalRatingId);
			obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_ParentalRatingCollection, slim_nil, in_obj, (TString)parentalRatingId, SLIM_DOMEXT_CREATIONREASON_ATTR_PROGRAMME_PARENTALRATING);
			if (!obj) {
				TScriptEngine_SetMemoryError(self);
				TDOMString_Delete(dsParentalRatingId);
				slim_handle_unlock(hndl);
				return slim_true;
			}
			TDOMString_Unlock(dsParentalRatingId);
			TDOMString_Delete(dsParentalRatingId);
			TDOMValue_SetObj(out_v, engine_class, obj);
		}
		break;
	case SLIM_TKID_DOM822A_channelID:
		{
			property.fPropertyType = PROGRAMME_PROPERTY_CHANNELID;
#ifdef STB_PATCHES_218
			propertygetstatus = OIPFProgramme_GetPropertyForIDPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, strProperty, &property);
#else
			propertygetstatus = OIPFProgramme_GetPropertyForIDPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, strProperty, &property);
#endif
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMString tmpDomString;
				tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fChannelID);
				if (!tmpDomString)
				{
					TScriptEngine_SetMemoryError(self);
					slim_handle_unlock(hndl);
					return slim_true;
				}
				TString_Delete((TString)property.fPropertyValue.fChannelID);
				TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
			}
		}
		break;
	case SLIM_TKID_DOM822A_description:
		{
			property.fPropertyType = PROGRAMME_PROPERTY_DESCRIPTION;
#ifdef STB_PATCHES_218
			propertygetstatus = OIPFProgramme_GetPropertyForIDPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, strProperty, &property);
#else
			propertygetstatus = OIPFProgramme_GetPropertyForIDPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, strProperty, &property);
#endif
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMString tmpDomString;
				tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fDescription);
				if (!tmpDomString)
				{
					TScriptEngine_SetMemoryError(self);
					slim_handle_unlock(hndl);
					return slim_true;
				}
				TString_Delete((TString)property.fPropertyValue.fDescription);
				TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
			}
		}
		break;
	case SLIM_TKID_DOM822A_name:
		{
			property.fPropertyType = PROGRAMME_PROPERTY_NAME;
#ifdef STB_PATCHES_218
			propertygetstatus = OIPFProgramme_GetPropertyForIDPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, strProperty, &property);
#else
			propertygetstatus = OIPFProgramme_GetPropertyForIDPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, strProperty, &property);
#endif
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMString tmpDomString;
				tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fName);
				if (!tmpDomString)
				{
					TScriptEngine_SetMemoryError(self);
					slim_handle_unlock(hndl);
					return slim_true;
				}
				TString_Delete((TString)property.fPropertyValue.fName);
				TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
			}
		}
		break;

    case SLIM_TKID_DOM822A_ID_TVA_CRID:
        TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Programme_ID_TVA_CRID);
        break;

    case SLIM_TKID_DOM822A_ID_DVB_EVENT:
        TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Programme_ID_DVB_EVENT);
        break;

	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	slim_handle_unlock(hndl);
	return slim_true;
}

static slim_bool
OIPFProgrammePrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	return slim_true;
}

static void
DOMBind_OIPFProgrammeClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFProgrammeClass =
{
	SLIM_DOM822_IF_Programme,
	SLIM_OBJCLASS_DOM_EXT_OIPF_PROGRAMME, /* fClassID */
	SLIM_T("Programme"), /* fClassName */
	9, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFProgrammeClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFProgrammePrototype_Get, /* fAttributeGetter */
	OIPFProgrammePrototype_Set, /* fAttributeSetter */
	OIPFProgramme_New, /* fConstructor */
	OIPFProgrammeObj_Finalize, /* fDestructor */
	OIPFProgrammeObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
