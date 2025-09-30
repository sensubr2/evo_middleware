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

#ifdef SLIM_CONFIG_USE_HBBTV

#include <slim/hbbtv/oipfpeer.h>

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"

enum {
	/* constants */
	SLIM_OIPFPROGRAMME_ID_TVA_CRID,
	SLIM_OIPFPROGRAMME_ID_DVB_EVENT,
	/* properties */
	SLIM_OIPFPROGRAMME_DURATION,
	SLIM_OIPFPROGRAMME_STARTTIME,
	SLIM_OIPFPROGRAMME_PARENTALRATING,
	SLIM_OIPFPROGRAMME_CHANNELID,
	SLIM_OIPFPROGRAMME_DESCRIPTION,
	SLIM_OIPFPROGRAMME_NAME
};

slim_bool
OIPFProgramme_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_PROGRAMME_SEQID, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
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
	TDOMValue value;
	slim_char* pId = slim_nil;
	slim_handle hndl;
	slim_handle phndl;
	TOIPFInstanceID instanceId;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TProgrammeListPData* parentData;
	TDOMObj pparent = slim_nil;
	TProgrammePData* pData;
	
	pparent = (TDOMObj)in_ctor_ctx;
	
	TDOMValue_SetUserData(&value, (slim_opaque)0);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);	
	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	
	TDOMObj_DOMValue(engine_class, pparent, &value);
	phndl = (slim_handle)TDOMValue_UserData(&value);
	if (!phndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	parentData = (TProgrammeListPData*)slim_handle_lock(phndl);
	instanceId = parentData->oipfInstanceID;
	slim_handle_unlock(phndl);
	
	TDOMValue_SetUserData(&value, (slim_opaque)0);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);	
	hndl = slim_handle_zeroalloc(sizeof(TProgrammePData));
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
		
		pData->fProgramme.fId = idcopy;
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
OIPFProgrammeObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue value;
	TProgrammePData* pData = slim_nil;
	slim_handle hndl;
	TDOMObj_DOMValue(in_engine_class, in_obj, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		if (pData->fProgramme.fId) {
			if (TString_Length(pData->fProgramme.fId) > 0) {
				slim_char * id;
				id = TString_Lock(pData->fProgramme.fId);
				Oipf_DiscardOipfObjectByIDPeer(slim_nil, &pData->oipfInstanceID, id);
				TString_Unlock(pData->fProgramme.fId);
			}
			TString_Delete(pData->fProgramme.fId);
			pData->fProgramme.fId = slim_nil;
		}    
		slim_handle_unlock(hndl); 
		slim_handle_free(hndl);
	}
}

static slim_bool
OIPFProgrammePrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TDOMValue value;
	slim_handle hndl;
	TOIPFInstanceID instanceId;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TProgrammePData* pData;
	TOIPFProgrammeProperty property;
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
	strProperty = TString_Lock(pData->fProgramme.fId);
	TString_Unlock(pData->fProgramme.fId);
	switch (in_tokenID) {
	case SLIM_OIPFPROGRAMME_DURATION:
		property.fPropertyType = PROGRAMME_PROPERTY_DURATION;
		propertygetstatus = OIPFProgramme_GetPropertyForIDPeer(slim_nil, &instanceId, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(out_v,property.fPropertyValue.fDuration);
		break;
	case SLIM_OIPFPROGRAMME_STARTTIME:
		property.fPropertyType = PROGRAMME_PROPERTY_STARTTIME;
		propertygetstatus = OIPFProgramme_GetPropertyForIDPeer(slim_nil, &instanceId, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(out_v,property.fPropertyValue.fStartTime);
		break;
	case SLIM_OIPFPROGRAMME_PARENTALRATING:
		{
/*			property.fPropertyType = PROGRAMME_PROPERTY_PARENTALRATINGCOLLECTIONID;
			propertygetstatus = OIPFProgramme_GetPropertyForIDPeer(slim_nil,&instanceId,strProperty, &property);
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMString tmpDomString;
				tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fParentalRatingCollectionId);
				if (!tmpDomString)
				{
					TScriptEngine_SetMemoryError(self);
					return slim_false;
				}
				TString_Delete((TString)property.fPropertyValue.fParentalRatingCollectionId);
				TDOMValue_SetNewDOMString(out_v, tmpDomString);
			}
*/
			TDOMObj obj = slim_nil;
			property.fPropertyType = PROGRAMME_PROPERTY_PARENTALRATINGCOLLECTIONID;
				
			obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_PARENTALRATINGCOLLECTION_SEQID, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_PROGRAMME_PARENTALRATING);
			if (!obj) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			TDOMValue_SetObj(out_v, engine_class, obj);
		}
		break;
	case SLIM_OIPFPROGRAMME_CHANNELID:
		{
			property.fPropertyType = PROGRAMME_PROPERTY_CHANNELID;
			propertygetstatus = OIPFProgramme_GetPropertyForIDPeer(slim_nil,&instanceId,strProperty, &property);
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMString tmpDomString;
				tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fChannelID);
				if (!tmpDomString)
				{
					TScriptEngine_SetMemoryError(self);
					return slim_false;
				}
				TString_Delete((TString)property.fPropertyValue.fChannelID);
				TDOMValue_SetNewDOMString(out_v, tmpDomString);
			}
		}
		break;
	case SLIM_OIPFPROGRAMME_DESCRIPTION:
		{
			property.fPropertyType = PROGRAMME_PROPERTY_DESCRIPTION;
			propertygetstatus = OIPFProgramme_GetPropertyForIDPeer(slim_nil,&instanceId,strProperty, &property);
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMString tmpDomString;
				tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fDescription);
				if (!tmpDomString)
				{
					TScriptEngine_SetMemoryError(self);
					return slim_false;
				}
				TString_Delete((TString)property.fPropertyValue.fDescription);
				TDOMValue_SetNewDOMString(out_v, tmpDomString);
			}
		}
		break;
	case SLIM_OIPFPROGRAMME_NAME:
		{
			property.fPropertyType = PROGRAMME_PROPERTY_NAME;
			propertygetstatus = OIPFProgramme_GetPropertyForIDPeer(slim_nil,&instanceId,strProperty, &property);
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
	default: 
		SLIM_ASSERT(slim_false);
		break;
	}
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

SLIM_ROM TDOMExtMethod cDOMExtOIPFProgrammeMethods[] = {0};

SLIM_ROM TDOMExtAttribute cDOMExtOIPFProgrammeAttributes[] = {
	{ SLIM_OIPFPROGRAMME_ID_TVA_CRID, SLIM_T("ID_TVA_CRID"), 11,
		SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)0},
	{ SLIM_OIPFPROGRAMME_ID_DVB_EVENT, SLIM_T("ID_DVB_EVENT"), 12,
		SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)1},
	/* Integer duration */
	{ SLIM_OIPFPROGRAMME_DURATION, SLIM_T("duration"), 8,
		SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_INT, 0},
	/* Integer startTime */
	{ SLIM_OIPFPROGRAMME_STARTTIME, SLIM_T("startTime"), 9,
		SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_INT, 0},
	/* readonly ParentalRatingCollection parentalRating */
	{ SLIM_OIPFPROGRAMME_PARENTALRATING, SLIM_T("parentalRating"), 14,
		SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_OBJECT, 0},
	/* String channelID */
	{ SLIM_OIPFPROGRAMME_CHANNELID, SLIM_T("channelID"), 9,
		SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_STRING, 0},
	/* String description */
	{ SLIM_OIPFPROGRAMME_DESCRIPTION, SLIM_T("description"), 11,
		SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_STRING, 0},
	/* String name */
	{ SLIM_OIPFPROGRAMME_NAME, SLIM_T("name"), 4,
		SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_STRING, 0}
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFProgrammeClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_PROGRAMME, /* fClassID */
	SLIM_T("Programme"), /* fClassName */
	9, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFProgrammeClass_Init, /* fInitializer */
	cDOMExtOIPFProgrammeMethods, /* fMethods */
	sizeof(cDOMExtOIPFProgrammeMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFProgrammeAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFProgrammeAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFProgrammePrototype_Get, /* fAttributeGetter */
	OIPFProgrammePrototype_Set, /* fAttributeSetter */
	OIPFProgramme_New, /* fConstructor */
	OIPFProgrammeObj_Finalize, /* fDestructor */
	OIPFProgrammeObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
