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
#include "oipf_peerwrapper.h"

#include "slim_dom_ext_framework.h"

#ifdef SLIM_CONFIG_USE_HBBTV

slim_bool
OIPFDownload_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_Download, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW_DOWNLOAD);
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
	slim_char* pId = slim_nil;
	slim_handle hndl;
	slim_handle phndl;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TDownloadCollectionObjectValue* parentData;
	TDOMObj pparent = slim_nil;
	TDownloadObjectValue* pData;
	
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
	
	parentData = (TDownloadCollectionObjectValue*)slim_handle_lock(phndl);
	slim_handle_unlock(phndl);
	

	hndl = slim_handle_zeroalloc(sizeof(TDownloadObjectValue));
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
		
		pData->fDownload.fId = idcopy;
		slim_handle_unlock(hndl);
		
	}
	
	if (!hndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
}

static void
OIPFDownloadObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDownloadObjectValue* pData = slim_nil;
	slim_handle hndl;

	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		if (pData->fDownload.fId) {
			if (TString_Length(pData->fDownload.fId) > 0) {
				slim_char * id;
				id = TString_Lock(pData->fDownload.fId);
#ifdef STB_PATCHES_218
				Oipf_DiscardOipfObjectByIDPeer(slim_nil, pData->ancestorOipfInstanceID, id);
#else
				Oipf_DiscardOipfObjectByIDPeer(slim_nil, &pData->ancestorOipfInstanceID, id);
#endif
				TString_Unlock(pData->fDownload.fId);
			}
			TString_Delete(pData->fDownload.fId);
			pData->fDownload.fId = slim_nil;
		}
		slim_handle_unlock(hndl);
		slim_handle_free(hndl);
	}
	
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

void
TJSDateObject_SetTimeFromTime(TJSClass *in_class, TJSObject self, slim_time *in_time);

slim_bool
OIPFDownloadPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	slim_handle hndl;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TDownloadObjectValue* pData;
	TOIPFDownloadProperty property;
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
	
	pData = (TDownloadObjectValue*)slim_handle_lock(hndl);
	instanceId = pData->ancestorOipfInstanceID;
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
		case SLIM_TKID_DOM822A_amountDownloaded:
			property.fPropertyType = DOWNLOAD_PROPERTY_AMOUNTDOWNLOADED;
#ifdef STB_PATCHES_218
			propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil, instanceId, strProperty, &property);
#else
			propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil, &instanceId, strProperty, &property);
#endif
			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(self, out_v,property.fPropertyValue.fAmountDownloaded);
			break;
		case SLIM_TKID_DOM822A_contentID:
			{
				property.fPropertyType = DOWNLOAD_PROPERTY_CONTENTID;
#ifdef STB_PATCHES_218
				propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
				propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
#endif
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
					TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
				}
			}
			break;
		case SLIM_TKID_DOM822A_contentURL:
			{
				property.fPropertyType = DOWNLOAD_PROPERTY_CONTENTURL;
#ifdef STB_PATCHES_218
				propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
				propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
#endif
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
					TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
				}
			}
			break;
		case SLIM_TKID_DOM822A_description:
			{
				property.fPropertyType = DOWNLOAD_PROPERTY_DESCRIPTION;
#ifdef STB_PATCHES_218
				propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
				propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
#endif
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
					TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
				}
			}
			break;
		case SLIM_TKID_DOM822A_iconURL:
			{
				property.fPropertyType = DOWNLOAD_PROPERTY_ICONURL;
#ifdef STB_PATCHES_218
				propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
				propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
#endif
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
					TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
				}
			}
			break;
		case SLIM_TKID_DOM822A_id:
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
				TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
			}
			break;
		case SLIM_TKID_DOM822A_name:
			{
				property.fPropertyType = DOWNLOAD_PROPERTY_NAME;
#ifdef STB_PATCHES_218
				propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
				propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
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
		case SLIM_TKID_DOM822A_originSite:
			{
				property.fPropertyType = DOWNLOAD_PROPERTY_ORIGINSITE;
#ifdef STB_PATCHES_218
				propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
				propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
#endif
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
					TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
				}
			}
			break;
		case SLIM_TKID_DOM822A_originSiteName:
			{
				property.fPropertyType = DOWNLOAD_PROPERTY_ORIGINSITENAME;
#ifdef STB_PATCHES_218
				propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
				propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
#endif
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
					TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
				}
			}
			break;
		case SLIM_TKID_DOM822A_parentalRatings:
			{
				TDOMObj obj = slim_nil;
				property.fPropertyType = DOWNLOAD_PROPERTY_PARENTALRATINGS;
				
				obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_ParentalRatingCollection, slim_nil, in_obj, (TString)strProperty, SLIM_DOMEXT_CREATIONREASON_ATTR_DOWNLOAD_PARENTALRATINGS);
				if (!obj) {
					TScriptEngine_SetMemoryError(self);
					return slim_false;
				}
				TDOMValue_SetObj(out_v, engine_class, obj);
			}
			break;
		case SLIM_TKID_DOM822A_startTime:
			property.fPropertyType = DOWNLOAD_PROPERTY_STARTTIME;
#ifdef STB_PATCHES_218
			propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil, instanceId, strProperty, &property);
#else
			propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil, &instanceId, strProperty, &property);
#endif
			{
				TScriptEngineContext ctx = TScriptEngine_GetContext(self);
				if (propertygetstatus == SLIM_E_OK)
				{
#if 1 /* Ugh!: In LOOM we need to find a different solution for Date objects */
/*					TJSObject ob;
					TDOMObj context_object;
					TJSObject date_prototype;
					context_object = TScriptEngineContext_ContextObject(ctx);
					ob = JSObject_New(self, SLIM_JSGC_GEN_TEMPORARY);

					date_prototype = JSDateConstructor_GetPrototype(self, context_object);
					TJSObject_SetClass(engine_class, ob, engine_class->fJSDateObjectClass);
					TJSObject_SetPrototype(engine_class, ob, date_prototype);
					TJSDateObject_SetTimeFromTime(engine_class, ob, &property.fPropertyValue.fStartTime);
					
					TDOMValue_SetObj(out_v,engine_class,ob);*/
					{
						jsFCellObject *obj;
						jsFCellDateObject *date;
						slim_time in_time;

						in_time.day = 39*365+300;
						in_time.msec = 1000*60*60*15;
						obj = jsFState_NewCellDateObject2(sii_reint_cast(jsbFThread *, self->fThread)); /* invalid Date object at this time */
						if (!obj) {
							return slim_false;
						}
						date = sii_down_cast(jsFCellDateObject *, obj);
						
						date->fDateTime.fDay = in_time.day;
						date->fDateTime.fMsec = in_time.msec;
						date->fValid = sii_true;
						
						/*TDOMValue_SetObj(out_v,engine_class,obj);*/
						*((jsFValue*)out_v) = jsFValue_ValueOfObject(obj);
				}
#else 
/*					TScriptEngine_SetFatalError(self);*/
					TDOMValue_SetUndefined(out_v);
#endif 
				}				
			}
			break;
		case SLIM_TKID_DOM822A_state:
			property.fPropertyType = DOWNLOAD_PROPERTY_STATE;
#ifdef STB_PATCHES_218
			propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil, instanceId, strProperty, &property);
#else
			propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil, &instanceId, strProperty, &property);
#endif
			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(self, out_v,property.fPropertyValue.fState);
			break;
		case SLIM_TKID_DOM822A_timeElapsed:
			property.fPropertyType = DOWNLOAD_PROPERTY_TIMEELAPSED;
#ifdef STB_PATCHES_218
			propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil, instanceId, strProperty, &property);
#else
			propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil, &instanceId, strProperty, &property);
#endif
			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(self, out_v,property.fPropertyValue.fTimeElapsed);
			break;
		case SLIM_TKID_DOM822A_timeRemaining:
			property.fPropertyType = DOWNLOAD_PROPERTY_TIMEREMAINING;
#ifdef STB_PATCHES_218
			propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil, instanceId, strProperty, &property);
#else
			propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil, &instanceId, strProperty, &property);
#endif
			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(self, out_v,property.fPropertyValue.fTimeRemaining);
			break;
		case SLIM_TKID_DOM822A_totalSize:
			property.fPropertyType = DOWNLOAD_PROPERTY_TOTALSIZE;
#ifdef STB_PATCHES_218
			propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil, instanceId, strProperty, &property);
#else
			propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil, &instanceId, strProperty, &property);
#endif
			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(self, out_v,property.fPropertyValue.fTotalSize);
			break;
		case SLIM_TKID_DOM822A_transferType:
			{
				property.fPropertyType = DOWNLOAD_PROPERTY_TRANSFERTYPE;
#ifdef STB_PATCHES_218
				propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
				propertygetstatus = OIPFDownload_GetPropertyForIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
#endif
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
					TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
				}
			}
			break;
		case SLIM_TKID_DOM822A_drmControl:
			{
				
				TDOMObj obj = slim_nil;
	
				obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_DRMControlInfoCollection, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_ATTR_DOWNLOAD_DRMCONTROL);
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

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDownloadClass = 
{
	SLIM_DOM822_IF_Download,
	SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOAD, /* fClassID */
	SLIM_T("Download"),	/* fClassName */
	8, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFDownloadClass_Init, /* fInitializer */
	slim_nil, /* methods */
	0, /* method count */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFDownloadPrototype_Get, /* fAttributesGetter */
	OIPFDownloadPrototype_Set, /* fAttributesSetter */
	OIPFDownload_New, /* fConstructor */
	OIPFDownloadObj_Finalize, /* fDestructor */
	OIPFDownloadObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
