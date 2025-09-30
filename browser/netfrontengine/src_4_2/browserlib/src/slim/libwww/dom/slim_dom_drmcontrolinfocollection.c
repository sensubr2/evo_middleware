/*
	slim_dom_drmcontrolinfocolection.c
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
#include "slim_dom_ext_util.h"

#ifdef SLIM_CONFIG_USE_HBBTV


slim_bool 
OIPFDRMControlInfoCollection_NewDRMControlInformationInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj)
{
	TScriptEngineClass *engine_class = slim_nil;
	TDRMControlInfoCollectionObjectValue *pData = slim_nil;	
	slim_handle	hndl = slim_nil;
	slim_handle collection = slim_nil;
	slim_int count;

	engine_class = TScriptEngine_Class(self);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return slim_true; /* TODO: slim_true?, slim_int return with SLIM_E_NOMEM? */
	}

	pData = (TDRMControlInfoCollectionObjectValue*)slim_handle_lock(hndl);
	
	count = pData->fList.fCount;
	collection = (slim_handle)pData->fList.fDrmControlInfomations;
	slim_handle_unlock(hndl);

	if (collection && 
		in_index >= 0 && 
		in_index < count)
	{
		TOIPFDrmControlInformationID *pobjects = slim_nil;
		TOIPFDrmControlInformationID *pobject = slim_nil;
		TString objId = slim_nil;
		pobjects = (TOIPFDrmControlInformationID*)slim_handle_lock(collection);
		pobject = &pobjects[in_index];
		objId = pobject->fId;
		slim_handle_unlock(collection);
		*out_obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_DRMControlInformation, slim_nil, in_obj, (TString)objId, SLIM_DOMEXT_CREATIONREASON_INDEXED_DRMCONTROLINFOCOLLECTION_DRMCONTROLINFORMATION);
		return slim_true;
	}
	
	return slim_false;
}

slim_bool
OIPFDRMControlInfoCollection_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_DRMControlInfoCollection, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW_DRMCONTROLINFOCOLLECTION);
	if(!obj) {
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

void
OIPFDRMControlInfoCollectionObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	slim_handle hndl = slim_nil;
	TDRMControlInfoCollectionObjectValue *pData = slim_nil;
	
	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	SLIM_ASSERT(hndl != slim_nil);
	if (hndl)
	{

		slim_handle_unlock(hndl);
		slim_handle_free(hndl);
		hndl = slim_nil;
	}
	
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFDRMControlInfoCollectionPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	
	switch (in_tokenID)
	{
	case SLIM_TKID_DOM822A_length:
		{
			slim_handle hndl = slim_nil;
			TDRMControlInfoCollectionObjectValue *pData = slim_nil;
			slim_int count = 0;
			
			hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
			if (!hndl) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			
			pData = (TDRMControlInfoCollectionObjectValue*)slim_handle_lock(hndl);
			count = pData->fList.fCount;
			slim_handle_unlock(hndl);
			TDOMValue_SetInt(self, out_v, count);
		}
		break;
	default:
		break;
	}
	
	return slim_true;
}

slim_bool
OIPFDRMControlInfoCollectionPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* empty, because class has no mutable properties */
	return slim_true;
}

static void
DOMBind_OIPFDRMControlInfoCollectionClass_Init(TDOMObjClass *in_class)
{
}

static void
OIPFDRMControlInfoCollectionObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TDOMObj					pparent = slim_nil;
	slim_handle				hndl = slim_nil;
	slim_handle				phndl = slim_nil;
	TDownloadObjectValue *parentData = slim_nil;
	TDRMControlInfoCollectionObjectValue	* pData = slim_nil;
	slim_int				peerChannelCount = 0;
	slim_int				index = 0;
	slim_int				i = 0; 
	slim_int				j = 0; 
	slim_bool				bExcept = slim_false;
	TOIPFDrmControlInformationID	* pcontrolinfos = slim_nil;
	TOIPFDrmControlInformationID	* pcontrolinfo = slim_nil;
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	slim_char						* downloadID = slim_nil;

	TScriptEngineClass		* engine_class = TScriptEngine_Class(self);

	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)slim_nil);

	pparent = (TDOMObj)in_ctor_ctx;
	if (!pparent) {
		TScriptEngine_SetMemoryError(self);
		return;
	}	
	
	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	
	phndl = TDOMObj_GetObjectValue(engine_class, pparent);
	if (!phndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	parentData = (TDownloadObjectValue*)slim_handle_lock(phndl);
	instanceId = parentData->ancestorOipfInstanceID;
	slim_handle_unlock(phndl);
	
	
	switch(in_reason)
	{
		case SLIM_DOMEXT_CREATIONREASON_ATTR_DOWNLOAD_DRMCONTROL:
		{
			TOIPFDownloadProperty property;
			slim_int propertygetstatus = SLIM_E_GENERIC;
			hndl = slim_handle_zeroalloc(sizeof(TDRMControlInfoCollectionObjectValue));
			if (!hndl)
			{
				TScriptEngine_SetMemoryError(self);
				return;
			}


		pData = (TDRMControlInfoCollectionObjectValue*)slim_handle_lock(hndl);
		pData->ancestorOipfInstanceID = instanceId;


		downloadID = TString_Lock(parentData->fDownload.fId);
		property.fPropertyType = DOWNLOAD_PROPERTY_NUM_DRMCONTROLINFO;
#ifdef STB_PATCHES_218
		OIPFDownload_GetPropertyForIDPeer(slim_nil, instanceId, downloadID, &property);
#else
		OIPFDownload_GetPropertyForIDPeer(slim_nil, &instanceId, downloadID, &property);
#endif
		if (propertygetstatus == SLIM_E_OK) {
			slim_handle_free(hndl);
			TString_Unlock(parentData->fDownload.fId);
			hndl = slim_nil;
			TScriptEngine_SetMemoryError(self);
			return;
		}
		pData->fList.fCount = property.fPropertyValue.fNumDrmControlInfo;
		TString_Unlock(parentData->fDownload.fId);

	  if (pData->fList.fCount > 0)
		{
			pData->fList.fDrmControlInfomations = slim_handle_zeroalloc((sizeof(TOIPFDrmControlInformationID)*pData->fList.fCount));
			if (!pData->fList.fDrmControlInfomations)
			{
				slim_handle_free(hndl);
				hndl = slim_nil;
				TScriptEngine_SetMemoryError(self);
				return;
			}
			pcontrolinfos = slim_handle_lock(pData->fList.fDrmControlInfomations);			
			downloadID = TString_Lock(parentData->fDownload.fId);
			for(i = 0; i < pData->fList.fCount; i++)
			{
				pcontrolinfo = &pcontrolinfos[i];

#ifdef STB_PATCHES_218
				if(SLIM_E_GENERIC == OIPFParentalRatingCollection_GetRatingForIDIndexPeerWrapper(slim_nil, instanceId, i, downloadID, (OIPFString *) &(pcontrolinfo->fId)))
#else
				if(SLIM_E_GENERIC == OIPFParentalRatingCollection_GetRatingForIDIndexPeerWrapper(slim_nil, &instanceId, i, downloadID, (OIPFString *) &(pcontrolinfo->fId)))
#endif
				{
					bExcept = slim_true;
					TString_Unlock(parentData->fDownload.fId);
					break;
				} 
			}
			TString_Unlock(parentData->fDownload.fId);
			slim_handle_unlock(pData->fList.fDrmControlInfomations);				
			if (bExcept)
			{
				for (j = 0; j < i; j++)
				{
					pcontrolinfo = &pcontrolinfos[j];
					TString_Delete(pcontrolinfo->fId);
					pcontrolinfo->fId = slim_nil;
				}
				slim_handle_free(pData->fList.fDrmControlInfomations);
				
				pData->fList.fDrmControlInfomations = slim_nil;
				slim_handle_free(hndl);
				hndl = slim_nil;
				return;
			}
		}
		else 
		{
			pData->fList.fDrmControlInfomations = slim_nil;
		}
		slim_handle_unlock(hndl);
		TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
		}
		break;
	default:
		/* ignore all other cases */
		break;
	}
	if(hndl)
	{
		hndl = slim_nil;
	}
	return;
}


SLIM_ROM TDOMExtAttribute cDOMExtOIPFDrmControlInfoCollectionAttributes[] = { 0 };


SLIM_ROM TDOMExtMethod cDOMExtOIPFDrmControlInfoCollectionMethods[] = { 0 };

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDrmControlInfoCollectionClass = 
{
	SLIM_DOM822_IF_DRMControlInfoCollection,
	SLIM_OBJCLASS_DOM_EXT_OIPF_DRMCONTROLINFOCOLLECTION, /* fClassID */
	SLIM_T("DRMControlInfoCollection"), /* fClassName */
	24, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFDRMControlInfoCollectionClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFDRMControlInfoCollectionPrototype_Get, /* fAttributeGetter */
	OIPFDRMControlInfoCollectionPrototype_Set, /* fAttributeSetter */
	OIPFDRMControlInfoCollection_New, /* fConstructor */
	OIPFDRMControlInfoCollectionObj_Finalize, /* fDestructor */
	OIPFDRMControlInfoCollectionObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	OIPFDRMControlInfoCollection_NewDRMControlInformationInstance /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
