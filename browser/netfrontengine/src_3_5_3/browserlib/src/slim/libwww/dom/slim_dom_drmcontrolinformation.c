/*
	slim_dom_drmcontrolinformation.c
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
	SLIM_OIPFDRMCONTROLINFORMATION_DRMTYPE,
	SLIM_OIPFDRMCONTROLINFORMATION_DRMCONTENTID,
	SLIM_OIPFDRMCONTROLINFORMATION_RIGHTSISSUERURL,
	SLIM_OIPFDRMCONTROLINFORMATION_SILENTRIGHTSURL,
	SLIM_OIPFDRMCONTROLINFORMATION_PREVIEWRIGHTSURL,
	SLIM_OIPFDRMCONTROLINFORMATION_DRMPRIVATEDATA,
	SLIM_OIPFDRMCONTROLINFORMATION_DONOTRECORD,
	SLIM_OIPFDRMCONTROLINFORMATION_DONOTTIMESHIFT
};

slim_bool
OIPFDrmControlInformation_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue v;
	TDOMObj obj = slim_nil;
	TScriptEngineClass  * engine_class = slim_nil;
	
	engine_class = TScriptEngine_Class(in_engine);
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_DRMCONTROLINFORMATION_SEQID, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
	if(!obj){
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TDOMValue_SetObj(&v,engine_class,obj);
	TScriptEngine_SetReturn_value(in_engine, &v);
	return slim_true;
}

static void
OIPFDrmControlInformationObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TDOMValue			v;
	TOIPFInstanceID		instanceId;
	slim_char			* pId = slim_nil;
	slim_handle			hndl = slim_nil;
	slim_handle			phndl = slim_nil;
	TDrmControlInfoListPData   * parentData = slim_nil;
	TDOMObj				pparent = slim_nil;
	TDrmControlInformationPData		* pData = slim_nil;
	TScriptEngineClass  * engine_class = slim_nil;
	TExternDrmControlInformation      *ext = slim_nil;
	TString ccidcopy = slim_nil;

	engine_class = TScriptEngine_Class(self);
	pparent = (TDOMObj)in_ctor_ctx;
	TDOMValue_SetUserData(&v, (slim_opaque)0);
	TDOMObj_SetDOMValue(engine_class, in_obj, &v);	
	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	/* this creation reason is used for event generation from the middleware
	 * in which case we receive TOIPFInstanceID and ccid in one struct */
	if (in_reason == SLIM_DOMEXT_CREATIONREASON_EXTERNAL_DRMCONTROLINFORMATION)
	{
		ext = (TExternDrmControlInformation*)in_ctor_param;
		instanceId = ext->fInstanceId;	
		ccidcopy = String_NewTS(ext->id);
	}
	else 
	{
		if (!pparent) {
			TScriptEngine_SetError(self);
			TScriptEngine_SetReturn_void(self);
			return;
		}	

		TDOMObj_DOMValue(engine_class, pparent, &v);
		phndl = (slim_handle)TDOMValue_UserData(&v);
		if (!phndl) {
			TScriptEngine_SetMemoryError(self);
			return;
		}
	
		parentData = (TDrmControlInfoListPData*)slim_handle_lock(phndl);
		instanceId = parentData->oipfInstanceID;
		slim_handle_unlock(phndl);
	}
	hndl = slim_handle_zeroalloc(sizeof(TDrmControlInformationPData));
	if (hndl)
	{
		
		pData = slim_handle_lock(hndl);

		pData->oipfInstanceID = instanceId;
		if (in_reason != SLIM_DOMEXT_CREATIONREASON_EXTERNAL_DRMCONTROLINFORMATION)
			ccidcopy = String_NewTS((TString)in_ctor_param);
		if (!ccidcopy)
		{
			slim_handle_unlock(hndl);
			slim_handle_free(hndl);

			TScriptEngine_SetMemoryError(self);
			return ;
		}
		pData->fDrmControlInformation.fId = ccidcopy;
		slim_handle_unlock(hndl);
	}
	else{
		TScriptEngine_SetMemoryError(self);
		return;
	}

	TDOMValue_SetUserData(&v, (slim_opaque)hndl);
	TDOMObj_SetDOMValue(engine_class, in_obj, &v);	
}

static void
OIPFDrmControlInformationObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue			v;
	TDrmControlInformationPData		* pData = slim_nil;
	slim_handle			hndl = slim_nil;

	TDOMObj_DOMValue(in_engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	SLIM_ASSERT(hndl != slim_nil);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		if (pData->fDrmControlInformation.fId) {
			if (TString_Length(pData->fDrmControlInformation.fId) > 0) {
				slim_char * id;
				id = TString_Lock(pData->fDrmControlInformation.fId);
				Oipf_DiscardOipfObjectByIDPeer(slim_nil, &pData->oipfInstanceID, id);
				TString_Unlock(pData->fDrmControlInformation.fId);
			}
			TString_Delete(pData->fDrmControlInformation.fId);
			pData->fDrmControlInformation.fId = slim_nil;
 		}    
		slim_handle_unlock(hndl); 
		slim_handle_free(hndl);
	}
}

static slim_bool
OIPFDrmControlInformationPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TDOMValue				v;
	TOIPFInstanceID			instanceId;
	/* TOIPFDrmControlInformationProperty property; */
	slim_handle				hndl = slim_nil;
	TDrmControlInformationPData*			pData = slim_nil;
	slim_int				propertygetstatus = SLIM_E_GENERIC;
	slim_char				* strProperty = slim_nil;
	TScriptEngineClass		*engine_class = slim_nil;
	
	engine_class = TScriptEngine_Class(self);
	TDOMObj_DOMValue(engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}

	pData = slim_handle_lock(hndl);
	instanceId = pData->oipfInstanceID;
	if (pData->fDrmControlInformation.fId)
	{
		strProperty = TString_Lock(pData->fDrmControlInformation.fId);
		TString_Unlock(pData->fDrmControlInformation.fId);
	}
	else
	{
		TScriptEngine_SetReferenceError(self);
		return slim_false;
	}

	switch (in_tokenID)
	{
	case SLIM_OIPFDRMCONTROLINFORMATION_DRMTYPE:
		{
			TDOMString tmpDomString;
			tmpDomString = DOMString_NewCS(SLIM_T("dummy"));
			if (!tmpDomString)
			{
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			TDOMValue_SetNewDOMString(out_v, tmpDomString);
		}
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_DRMCONTENTID:
		{
			TDOMString tmpDomString;
			tmpDomString = DOMString_NewCS(SLIM_T("dummy"));
			if (!tmpDomString)
			{
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			TDOMValue_SetNewDOMString(out_v, tmpDomString);
		}
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_RIGHTSISSUERURL:
		{
			TDOMString tmpDomString;
			tmpDomString = DOMString_NewCS(SLIM_T("dummy"));
			if (!tmpDomString)
			{
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			TDOMValue_SetNewDOMString(out_v, tmpDomString);
		}
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_SILENTRIGHTSURL:
		{
			TDOMString tmpDomString;
			tmpDomString = DOMString_NewCS(SLIM_T("dummy"));
			if (!tmpDomString)
			{
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			TDOMValue_SetNewDOMString(out_v, tmpDomString);
		}
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_PREVIEWRIGHTSURL:
		{
			TDOMString tmpDomString;
			tmpDomString = DOMString_NewCS(SLIM_T("dummy"));
			if (!tmpDomString)
			{
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			TDOMValue_SetNewDOMString(out_v, tmpDomString);
		}
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_DRMPRIVATEDATA:
		{
			TDOMString tmpDomString;
			tmpDomString = DOMString_NewCS(SLIM_T("dummy"));
			if (!tmpDomString)
			{
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			TDOMValue_SetNewDOMString(out_v, tmpDomString);
		}
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_DONOTRECORD:
		{
			TDOMValue_SetBool(out_v, slim_false);
		}
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_DONOTTIMESHIFT:
		{
			TDOMValue_SetBool(out_v, slim_false);
		}
		break;
/*	case SLIM_OIPFDRMCONTROLINFORMATION_DRMCONTROLINFORMATIONID:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_CCID:
		{
			TDOMString tmpDomString = slim_nil;
			tmpDomString = DOMString_NewTS((TString)pData->fDrmControlInformation.fId);
			if (!tmpDomString)
			{
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			TDOMValue_SetNewDOMString(out_v, tmpDomString);
		}
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_TUNERID:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_ONID:
		property.fPropertyType = DRMCONTROLINFORMATION_PROPERTY_ONID;
		propertygetstatus = OIPFDrmControlInformation_GetPropertyForCCIDPeer(slim_nil,&instanceId,strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(out_v,property.fPropertyValue.fOnId);
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_TSID:
		property.fPropertyType = DRMCONTROLINFORMATION_PROPERTY_TSID;
		propertygetstatus = OIPFDrmControlInformation_GetPropertyForCCIDPeer(slim_nil,&instanceId,strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(out_v,property.fPropertyValue.fTsid);
		break;

	case SLIM_OIPFDRMCONTROLINFORMATION_SID:
		property.fPropertyType = DRMCONTROLINFORMATION_PROPERTY_SID;
		propertygetstatus = OIPFDrmControlInformation_GetPropertyForCCIDPeer(slim_nil,&instanceId,strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(out_v,property.fPropertyValue.fSid);
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_SOURCEID:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_FREQ:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_CNI:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_NAME:
		property.fPropertyType = DRMCONTROLINFORMATION_PROPERTY_NAME;
		strProperty = TString_Lock(pData->fDrmControlInformation.fId);
		propertygetstatus = OIPFDrmControlInformation_GetPropertyForCCIDPeer(slim_nil,&instanceId,strProperty, &property);
		TString_Unlock(pData->fDrmControlInformation.fId);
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
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_MAJORDRMCONTROLINFORMATION:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_MINORDRMCONTROLINFORMATION:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_DSD:
		{
			property.fPropertyType = DRMCONTROLINFORMATION_PROPERTY_DSD;
			propertygetstatus = OIPFDrmControlInformation_GetPropertyForCCIDPeer(slim_nil,&instanceId,strProperty, &property);
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMString tmpDomString;
				tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fDsd);
				if (!tmpDomString)
				{
					TScriptEngine_SetMemoryError(self);
					return slim_false;
				}
				TString_Delete((TString)property.fPropertyValue.fDsd);
				TDOMValue_SetNewDOMString(out_v, tmpDomString);
			}
		}
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_FAVOURITE:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_FAVIDS:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_LOCKED:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_MANUALLOCK:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_IPBROADCASTID:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_DRMCONTROLINFORMATIONMAXBITRATE:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_DRMCONTROLINFORMATIONTTR:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_LONGNAME:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_DESCRIPTION:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_AUTHORIZED:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_GENRE:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_HIDDEN:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_FLOGOURL:
		break;
	case SLIM_OIPFDRMCONTROLINFORMATION_DRMCONTROLINFORMATION:
		break;
*/
	}
	slim_handle_unlock(hndl);

	return slim_true;
}

static slim_bool
OIPFDrmControlInformationPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	return slim_true;
}

static void
DOMBind_OIPFDrmControlInformationClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtMethod cDOMExtOIPFDrmControlInformationMethods[] = {0};

SLIM_ROM TDOMExtAttribute cDOMExtOIPFDrmControlInformationAttributes[] = {
	{ SLIM_OIPFDRMCONTROLINFORMATION_DRMTYPE, SLIM_T("drmType"), 7,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_STRING, slim_nil},

	{ SLIM_OIPFDRMCONTROLINFORMATION_DRMCONTENTID, SLIM_T("drmContentId"), 12,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_STRING, slim_nil},

	{ SLIM_OIPFDRMCONTROLINFORMATION_RIGHTSISSUERURL, SLIM_T("rightsIssuerURL"), 15,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_STRING, slim_nil},

	{ SLIM_OIPFDRMCONTROLINFORMATION_SILENTRIGHTSURL, SLIM_T("silentRightsURL"), 15,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_STRING, slim_nil},

	{ SLIM_OIPFDRMCONTROLINFORMATION_PREVIEWRIGHTSURL, SLIM_T("previewRightsURL"), 16,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_STRING, slim_nil},

	{ SLIM_OIPFDRMCONTROLINFORMATION_DRMPRIVATEDATA, SLIM_T("drmPrivateData"), 14,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_STRING, slim_nil},

	{ SLIM_OIPFDRMCONTROLINFORMATION_DONOTRECORD, SLIM_T("doNotRecord"), 11,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_BOOL, slim_nil},

	{ SLIM_OIPFDRMCONTROLINFORMATION_DONOTTIMESHIFT, SLIM_T("doNotTimeShift"), 14,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_BOOL, slim_nil}
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDrmControlInformationClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_DRMCONTROLINFORMATION, /* fClassID */
	SLIM_T("DrmControlInformation"), /* fClassName */
	21, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFDrmControlInformationClass_Init, /* fInitializer */
	cDOMExtOIPFDrmControlInformationMethods, /* fMethods */
	sizeof(cDOMExtOIPFDrmControlInformationMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFDrmControlInformationAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFDrmControlInformationAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFDrmControlInformationPrototype_Get, /* fAttributeGetter */
	OIPFDrmControlInformationPrototype_Set, /* fAttributeSetter */
	OIPFDrmControlInformation_New, /* fConstructor */
	OIPFDrmControlInformationObj_Finalize, /* fDestructor */
	OIPFDrmControlInformationObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
