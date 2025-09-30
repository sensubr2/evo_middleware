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

#ifdef SLIM_CONFIG_USE_HBBTV

#include <slim/hbbtv/oipfpeer.h>

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_util.h"




enum {
	SLIM_OIPFDRMCONTROLINFOCOLLECTION_LENGTH
};

static slim_bool 
OIPFDRMControlInfoCollection_NewDRMControlInformationInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj)
{
	TScriptEngineClass *engine_class = slim_nil;
	TDrmControlInfoListPData *pData = slim_nil;	
	TDOMValue v;
	slim_handle	hndl = slim_nil;
	slim_handle collection = slim_nil;
	slim_int count;

	engine_class = TScriptEngine_Class(self);
	TDOMObj_DOMValue(engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return slim_true; /* TODO: slim_true?, slim_int return with SLIM_E_NOMEM? */
	}

	pData = (TDrmControlInfoListPData*)slim_handle_lock(hndl);
	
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
		*out_obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_DRMCONTROLINFORMATION_SEQID, slim_nil, in_obj, (slim_opaque)objId, SLIM_DOMEXT_CREATIONREASON_NONE);
		return slim_true;
	}
	
	return slim_false;
}

slim_bool
OIPFDRMControlInfoCollectionObj_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_DRMCONTROLINFOCOLLECTION_SEQID, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
	if(!obj) {
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFDRMControlInfoCollectionObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue v;
	slim_handle hndl = slim_nil;
	TDrmControlInfoListPData *pData = slim_nil;
	
	TDOMObj_DOMValue(in_engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	SLIM_ASSERT(hndl != slim_nil);
	if (hndl)
	{

		slim_handle_unlock(hndl);
		slim_handle_free(hndl);
		hndl = slim_nil;
	}
}

static slim_bool
OIPFDRMControlInfoCollectionObj_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	
	switch (in_tokenID)
	{
	case SLIM_OIPFDRMCONTROLINFOCOLLECTION_LENGTH:
		{
			slim_handle hndl = slim_nil;
			TDOMValue value;
			TDrmControlInfoListPData *pData = slim_nil;
			slim_int count = 0;
			
			TDOMObj_DOMValue(engine_class, in_obj, &value);
			hndl = (slim_handle)TDOMValue_UserData(&value);
			if (!hndl) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			
			pData = (TDrmControlInfoListPData*)slim_handle_lock(hndl);
			count = pData->fList.fCount;
			slim_handle_unlock(hndl);
			TDOMValue_SetInt(out_v, count);
		}
		break;
	default:
		break;
	}
	
	return slim_true;
}

static slim_bool
OIPFDRMControlInfoCollectionObj_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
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
	TDOMValue				value;
	slim_handle				hndl = slim_nil;
	slim_handle				phndl = slim_nil;
	TDownloadPData                   * parentData = slim_nil;
	TDrmControlInfoListPData	* pData = slim_nil;
	TOIPFInstanceID			instanceId;
	slim_int				peerChannelCount = 0;
	slim_int				index = 0;
	slim_int				i = 0; 
	slim_int				j = 0; 
	slim_bool				bExcept = slim_false;
	TOIPFDrmControlInformationID	* pcontrolinfos = slim_nil;
	TOIPFDrmControlInformationID	* pcontrolinfo = slim_nil;
	
	TScriptEngineClass		* engine_class = TScriptEngine_Class(self);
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
	
	parentData = (TDownloadPData*)slim_handle_lock(phndl);
	instanceId = parentData->oipfInstanceID;
	slim_handle_unlock(phndl);
	hndl = slim_handle_zeroalloc(sizeof(TDrmControlInfoListPData));
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	switch(in_reason)
	{
		case SLIM_DOMEXT_CREATIONREASON_DRMCONTROLINFOCOLLECTION:
		{

		pData = (TDrmControlInfoListPData*)slim_handle_lock(hndl);
		pData->oipfInstanceID = instanceId;
	/*
		pData->fList.fCount = OIPFCollection_GetNumDRMControlInfoPeer(slim_nil,&instanceId, string_param_id);
	*/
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
			for(i = 0; i < pData->fList.fCount; i++)
			{
				pcontrolinfo = &pcontrolinfos[i];
	/*
				if(SLIM_E_GENERIC == OIPFParentalRatingCollection_GetRatingForIDIndexPeer(slim_nil, &instanceId, i, (OIPFString *) &(pcontrolinfo->fStringId)))
				{
					bExcept = slim_true;
					break;
				}
	*/
			}
			slim_handle_unlock(pData->fList.fDrmControlInfomations);				
			if (bExcept)
			{
				for (j = 0; j < i; j++)
				{
					pcontrolinfo = &pcontrolinfos[j];;
					pcontrolinfo->fId = slim_nil;
				}
				slim_handle_free(pData->fList.fDrmControlInfomations);
				TString_Delete(pcontrolinfo->fId);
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
		TDOMValue_SetUserData(&value, (slim_opaque)hndl);
		TDOMObj_SetDOMValue(engine_class, in_obj, &value);	
		}
		break;
	}
	return;
}

SLIM_ROM TDOMExtAttribute cDOMExtOIPFDrmControlInfoCollectionAttributes[] = {
 	{ SLIM_OIPFDRMCONTROLINFOCOLLECTION_LENGTH, SLIM_T("length"), 6,
		SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0 }	
};

SLIM_ROM TDOMExtMethod cDOMExtOIPFDrmControlInfoCollectionMethods[] = { 0 };

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDrmControlInfoCollectionClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_DRMCONTROLINFOCOLLECTION, /* fClassID */
	SLIM_T("DRMControlInfoCollection"), /* fClassName */
	24, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFDRMControlInfoCollectionClass_Init, /* fInitializer */
	cDOMExtOIPFDrmControlInfoCollectionMethods, /* fMethods */
	sizeof(cDOMExtOIPFDrmControlInfoCollectionMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFDrmControlInfoCollectionAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFDrmControlInfoCollectionAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFDRMControlInfoCollectionObj_Get, /* fAttributeGetter */
	OIPFDRMControlInfoCollectionObj_Set, /* fAttributeSetter */
	OIPFDRMControlInfoCollectionObj_New, /* fConstructor */
	OIPFDRMControlInfoCollectionObj_Finalize, /* fDestructor */
	OIPFDRMControlInfoCollectionObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	OIPFDRMControlInfoCollection_NewDRMControlInformationInstance /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
