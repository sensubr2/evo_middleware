/*
	slim_dom_download.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#include <slim/hbbtv/oipfpeer.h>

#include "slim_dom_ext_framework.h"

#ifdef SLIM_CONFIG_USE_HBBTV


enum {
	SLIM_OIPFDOWNLOAD_STARTTIME,
	SLIM_OIPFDOWNLOAD_DRMCONTROL,
	SLIM_OIPFDOWNLOAD_AMOUNTDOWNLOADED,
	SLIM_OIPFDOWNLOAD_STATE,
	SLIM_OIPFDOWNLOAD_TIMEELAPSED,
	SLIM_OIPFDOWNLOAD_TIMEREMAINING,
	SLIM_OIPFDOWNLOAD_TOTALSIZE,
	SLIM_OIPFDOWNLOAD_PARENTALRATINGS,
	SLIM_OIPFDOWNLOAD_CONTENTID,
	SLIM_OIPFDOWNLOAD_CONTENTURL,
	SLIM_OIPFDOWNLOAD_DESCRIPTION,
	SLIM_OIPFDOWNLOAD_ICONURL,
	SLIM_OIPFDOWNLOAD_ID,
	SLIM_OIPFDOWNLOAD_NAME,
	SLIM_OIPFDOWNLOAD_ORIGINSITE,
	SLIM_OIPFDOWNLOAD_ORIGINSITENAME,
	SLIM_OIPFDOWNLOAD_TRANSFERTYPE
};

slim_bool
OIPFDownload_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_DOWNLOAD_SEQID, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFDownloadObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TDOMValue value;
	slim_char* pId = slim_nil;
	slim_handle hndl;
	slim_handle phndl;
	TOIPFInstanceID instanceId;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TDownloadListPData* parentData;
	TDOMObj pparent = slim_nil;
	TDownloadPData* pData;
	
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
	
	parentData = (TDownloadListPData*)slim_handle_lock(phndl);
	instanceId = parentData->oipfInstanceID;
	slim_handle_unlock(phndl);
	
	TDOMValue_SetUserData(&value, (slim_opaque)0);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);	
	hndl = slim_handle_zeroalloc(sizeof(TDownloadPData));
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
		
		pData->fDownload.fId = idcopy;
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
OIPFDownloadObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue value;
	TDownloadPData* pData = slim_nil;
	slim_handle hndl;

	TDOMObj_DOMValue(in_engine_class, in_obj, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		if (pData->fDownload.fId) {
			if (TString_Length(pData->fDownload.fId) > 0) {
				slim_char * id;
				id = TString_Lock(pData->fDownload.fId);
				Oipf_DiscardOipfObjectByIDPeer(slim_nil, &pData->oipfInstanceID, id);
				TString_Unlock(pData->fDownload.fId);
			}
			TString_Delete(pData->fDownload.fId);
			pData->fDownload.fId = slim_nil;
		}
		slim_handle_unlock(hndl);
		slim_handle_free(hndl);
	}
}

void
TJSDateObject_SetTimeFromTime(TJSClass *in_class, TJSObject self, slim_time *in_time);

static slim_bool
OIPFDownloadPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TDOMValue value;
	slim_handle hndl;
	TOIPFInstanceID instanceId;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TDownloadPData* pData;
	TOIPFDownloadProperty property;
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
	
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return slim_true;
	}
	
	propertygetstatus = SLIM_E_GENERIC;
	pData = slim_handle_lock(hndl);
	if (!pData->fDownload.fId) {
		TScriptEngine_SetReturn_null(self);
		return slim_false;
	}
	strProperty = TString_Lock(pData->fDownload.fId);
	TString_Unlock(pData->fDownload.fId);
	switch (in_tokenID) {
		case SLIM_OIPFDOWNLOAD_AMOUNTDOWNLOADED:
			property.fPropertyType = DOWNLOAD_PROPERTY_AMOUNTDOWNLOADED;
			propertygetstatus = OIPFDownload_GetPropertyForIDPeer(slim_nil, &instanceId, strProperty, &property);
			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(out_v,property.fPropertyValue.fAmountDownloaded);
			break;
		case SLIM_OIPFDOWNLOAD_CONTENTID:
			{
				property.fPropertyType = DOWNLOAD_PROPERTY_CONTENTID;
				propertygetstatus = OIPFDownload_GetPropertyForIDPeer(slim_nil,&instanceId,strProperty, &property);
				if (propertygetstatus == SLIM_E_OK)
				{
					TDOMString tmpDomString;
					tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fContentID);
					if (!tmpDomString)
					{
						TScriptEngine_SetMemoryError(self);
						return slim_false;
					}
					TString_Delete((TString)property.fPropertyValue.fContentID);
					TDOMValue_SetNewDOMString(out_v, tmpDomString);
				}
			}
			break;
		case SLIM_OIPFDOWNLOAD_CONTENTURL:
			{
				property.fPropertyType = DOWNLOAD_PROPERTY_CONTENTURL;
				propertygetstatus = OIPFDownload_GetPropertyForIDPeer(slim_nil,&instanceId,strProperty, &property);
				if (propertygetstatus == SLIM_E_OK)
				{
					TDOMString tmpDomString;
					tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fContentURL);
					if (!tmpDomString)
					{
						TScriptEngine_SetMemoryError(self);
						return slim_false;
					}
					TString_Delete((TString)property.fPropertyValue.fContentURL);
					TDOMValue_SetNewDOMString(out_v, tmpDomString);
				}
			}
			break;
		case SLIM_OIPFDOWNLOAD_DESCRIPTION:
			{
				property.fPropertyType = DOWNLOAD_PROPERTY_DESCRIPTION;
				propertygetstatus = OIPFDownload_GetPropertyForIDPeer(slim_nil,&instanceId,strProperty, &property);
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
		case SLIM_OIPFDOWNLOAD_ICONURL:
			{
				property.fPropertyType = DOWNLOAD_PROPERTY_ICONURL;
				propertygetstatus = OIPFDownload_GetPropertyForIDPeer(slim_nil,&instanceId,strProperty, &property);
				if (propertygetstatus == SLIM_E_OK)
				{
					TDOMString tmpDomString;
					tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fIconURL);
					if (!tmpDomString)
					{
						TScriptEngine_SetMemoryError(self);
						return slim_false;
					}
					TString_Delete((TString)property.fPropertyValue.fIconURL);
					TDOMValue_SetNewDOMString(out_v, tmpDomString);
				}
			}
			break;
		case SLIM_OIPFDOWNLOAD_ID:
			{
				TDOMString tmpDomString;
				if (!pData->fDownload.fId) {
					return slim_false;
				}
				tmpDomString = DOMString_NewTS((TString)pData->fDownload.fId);
				if (!tmpDomString)
				{
					TScriptEngine_SetMemoryError(self);
					return slim_false;
				}
				TDOMValue_SetNewDOMString(out_v, tmpDomString);
			}
			break;
		case SLIM_OIPFDOWNLOAD_NAME:
			{
				property.fPropertyType = DOWNLOAD_PROPERTY_NAME;
				propertygetstatus = OIPFDownload_GetPropertyForIDPeer(slim_nil,&instanceId,strProperty, &property);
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
		case SLIM_OIPFDOWNLOAD_ORIGINSITE:
			{
				property.fPropertyType = DOWNLOAD_PROPERTY_ORIGINSITE;
				propertygetstatus = OIPFDownload_GetPropertyForIDPeer(slim_nil,&instanceId,strProperty, &property);
				if (propertygetstatus == SLIM_E_OK)
				{
					TDOMString tmpDomString;
					tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fOriginSite);
					if (!tmpDomString)
					{
						TScriptEngine_SetMemoryError(self);
						return slim_false;
					}
					TString_Delete((TString)property.fPropertyValue.fOriginSite);
					TDOMValue_SetNewDOMString(out_v, tmpDomString);
				}
			}
			break;
		case SLIM_OIPFDOWNLOAD_ORIGINSITENAME:
			{
				property.fPropertyType = DOWNLOAD_PROPERTY_ORIGINSITENAME;
				propertygetstatus = OIPFDownload_GetPropertyForIDPeer(slim_nil,&instanceId,strProperty, &property);
				if (propertygetstatus == SLIM_E_OK)
				{
					TDOMString tmpDomString;
					tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fOriginSiteName);
					if (!tmpDomString)
					{
						TScriptEngine_SetMemoryError(self);
						return slim_false;
					}
					TString_Delete((TString)property.fPropertyValue.fOriginSiteName);
					TDOMValue_SetNewDOMString(out_v, tmpDomString);
				}
			}
			break;
		case SLIM_OIPFDOWNLOAD_PARENTALRATINGS:
			{
				TDOMObj obj = slim_nil;
				property.fPropertyType = DOWNLOAD_PROPERTY_PARENTALRATINGS;
			/*	propertygetstatus = OIPFDownload_GetPropertyForIDPeer(slim_nil,&instanceId,strProperty, &property);*/
				
				
				obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_PARENTALRATINGCOLLECTION_SEQID, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_DOWNLOAD_PARENTALRATINGS);
				if (!obj) {
					TScriptEngine_SetMemoryError(self);
					return slim_false;
				}
				TDOMValue_SetObj(out_v, engine_class, obj);
				
				/*if (propertygetstatus == SLIM_E_OK)
				{
					TDOMString tmpDomString;
					tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fParentalRatings);
					if (!tmpDomString)
					{
						TScriptEngine_SetMemoryError(self);
						return slim_false;
					}
					TString_Delete((TString)property.fPropertyValue.fParentalRatings);
					TDOMValue_SetNewDOMString(out_v, tmpDomString);
				}*/
			}
			break;
		case SLIM_OIPFDOWNLOAD_STARTTIME:
			property.fPropertyType = DOWNLOAD_PROPERTY_STARTTIME;
			propertygetstatus = OIPFDownload_GetPropertyForIDPeer(slim_nil, &instanceId, strProperty, &property);
			{
				TScriptEngineContext ctx = TScriptEngine_GetContext(self);
				if (propertygetstatus == SLIM_E_OK)
				{
					TJSObject ob;
					TDOMObj context_object;
					TJSObject date_prototype;
					context_object = TScriptEngineContext_ContextObject(ctx);
					ob = JSObject_New(self, SLIM_JSGC_GEN_TEMPORARY);

					date_prototype = JSDateConstructor_GetPrototype(self, context_object);
					TJSObject_SetClass(engine_class, ob, engine_class->fJSDateObjectClass);
					TJSObject_SetPrototype(engine_class, ob, date_prototype);
					TJSDateObject_SetTimeFromTime(engine_class, ob, &property.fPropertyValue.fStartTime);
					
					TDOMValue_SetObj(out_v,engine_class,ob);
				}				
			}
			break;
		case SLIM_OIPFDOWNLOAD_STATE:
			property.fPropertyType = DOWNLOAD_PROPERTY_STATE;
			propertygetstatus = OIPFDownload_GetPropertyForIDPeer(slim_nil, &instanceId, strProperty, &property);
			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(out_v,property.fPropertyValue.fState);
			break;
		case SLIM_OIPFDOWNLOAD_TIMEELAPSED:
			property.fPropertyType = DOWNLOAD_PROPERTY_TIMEELAPSED;
			propertygetstatus = OIPFDownload_GetPropertyForIDPeer(slim_nil, &instanceId, strProperty, &property);
			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(out_v,property.fPropertyValue.fTimeElapsed);
			break;
		case SLIM_OIPFDOWNLOAD_TIMEREMAINING:
			property.fPropertyType = DOWNLOAD_PROPERTY_TIMEREMAINING;
			propertygetstatus = OIPFDownload_GetPropertyForIDPeer(slim_nil, &instanceId, strProperty, &property);
			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(out_v,property.fPropertyValue.fTimeRemaining);
			break;
		case SLIM_OIPFDOWNLOAD_TOTALSIZE:
			property.fPropertyType = DOWNLOAD_PROPERTY_TOTALSIZE;
			propertygetstatus = OIPFDownload_GetPropertyForIDPeer(slim_nil, &instanceId, strProperty, &property);
			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(out_v,property.fPropertyValue.fTotalSize);
			break;
		case SLIM_OIPFDOWNLOAD_TRANSFERTYPE:
			{
				property.fPropertyType = DOWNLOAD_PROPERTY_TRANSFERTYPE;
				propertygetstatus = OIPFDownload_GetPropertyForIDPeer(slim_nil,&instanceId,strProperty, &property);
				if (propertygetstatus == SLIM_E_OK)
				{
					TDOMString tmpDomString;
					tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fTransferType);
					if (!tmpDomString)
					{
						TScriptEngine_SetMemoryError(self);
						return slim_false;
					}
					TString_Delete((TString)property.fPropertyValue.fTransferType);
					TDOMValue_SetNewDOMString(out_v, tmpDomString);
				}
			}
			break;
		case SLIM_OIPFDOWNLOAD_DRMCONTROL:
			{
				
				TDOMObj obj = slim_nil;
	
				obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_DRMCONTROLINFOCOLLECTION_SEQID, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_DRMCONTROLINFOCOLLECTION);
				if (!obj) {
					TScriptEngine_SetMemoryError(self);
					return slim_false;
				}
				TDOMValue_SetObj(out_v, engine_class, obj);		
			}
			break;
		default: 
			SLIM_ASSERT(slim_false);
			break;
	}
	return slim_true;
}

static slim_bool
OIPFDownloadPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* nothing to do here, because class has no mutable properties */
	return slim_true;
}

static void
DOMBind_OIPFDownloadClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtAttribute cDOMExtOIPFDownloadAttributes[] = {
	/* readonly Date startTime */
	{ SLIM_OIPFDOWNLOAD_STARTTIME,
	SLIM_T("startTime"),	
	9,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_TIME,
	0},
	/* readonly DRMControlInfoCollection drmControl */
	{ SLIM_OIPFDOWNLOAD_DRMCONTROL,
	SLIM_T("drmControl"),	
	10,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_UNDEFINED,
	0},
	/* readonly Integer amountDownloaded */
	{ SLIM_OIPFDOWNLOAD_AMOUNTDOWNLOADED,
	SLIM_T("amountDownloaded"),	
	16,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_INT,
	0},
	/* readonly Integer state */
	{ SLIM_OIPFDOWNLOAD_STATE,
	SLIM_T("state"),	
	5,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_INT,
	0},
	/* readonly Integer timeElapsed */
	{ SLIM_OIPFDOWNLOAD_TIMEELAPSED,
	SLIM_T("timeElapsed"),	
	11,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_INT,
	0},
	/* readonly Integer timeRemaining */
	{ SLIM_OIPFDOWNLOAD_TIMEREMAINING,
	SLIM_T("timeRemaining"),	
	13,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_INT,
	0},
	/* readonly Integer totalSize */
	{ SLIM_OIPFDOWNLOAD_TOTALSIZE,
	SLIM_T("totalSize"),	
	9,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_INT,
	0},
	/* readonly ParentalRatingCollection parentalRatings */
	{ SLIM_OIPFDOWNLOAD_PARENTALRATINGS,
	SLIM_T("parentalRatings"),	
	15,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_UNDEFINED,
	0},
	/* readonly String contentID */
	{ SLIM_OIPFDOWNLOAD_CONTENTID,
	SLIM_T("contentID"),	
	9,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_STRING,
	0},
	/* readonly String contentURL */
	{ SLIM_OIPFDOWNLOAD_CONTENTURL,
	SLIM_T("contentURL"),	
	10,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_STRING,
	0},
	/* readonly String description */
	{ SLIM_OIPFDOWNLOAD_DESCRIPTION,
	SLIM_T("description"),	
	11,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_STRING,
	0},
	/* readonly String iconURL */
	{ SLIM_OIPFDOWNLOAD_ICONURL,
	SLIM_T("iconURL"),	
	7,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_STRING,
	0},
	/* readonly String id */
	{ SLIM_OIPFDOWNLOAD_ID,
	SLIM_T("id"),	
	2,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_STRING,
	0},
	/* readonly String name */
	{ SLIM_OIPFDOWNLOAD_NAME,
	SLIM_T("name"),	
	4,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_STRING,
	0},
	/* readonly String originSite */
	{ SLIM_OIPFDOWNLOAD_ORIGINSITE,
	SLIM_T("originSite"),	
	10,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_STRING,
	0},
	/* readonly String originSiteName */
	{ SLIM_OIPFDOWNLOAD_ORIGINSITENAME,
	SLIM_T("originSiteName"),	
	14,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_STRING,
	0},
	/* readonly String transferType */
	{ SLIM_OIPFDOWNLOAD_TRANSFERTYPE,
	SLIM_T("transferType"),	
	12,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_STRING,
	0}
};

SLIM_ROM TDOMExtMethod cDOMExtOIPFDownloadMethods[] = {0};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDownloadClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOAD, /* fClassID */
	SLIM_T("Download"),	/* fClassName */
	8, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFDownloadClass_Init, /* fInitializer */
	cDOMExtOIPFDownloadMethods, /* methods */
	sizeof(cDOMExtOIPFDownloadMethods)/sizeof(TDOMExtMethod), /* method count */
	cDOMExtOIPFDownloadAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFDownloadAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFDownloadPrototype_Get, /* fAttributesGetter */
	OIPFDownloadPrototype_Set, /* fAttributesSetter */
	OIPFDownload_New, /* fConstructor */
	OIPFDownloadObj_Finalize, /* fDestructor */
	OIPFDownloadObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
