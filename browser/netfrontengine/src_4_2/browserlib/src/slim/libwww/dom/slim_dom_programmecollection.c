/*
	slim_dom_programmecollection.c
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
OIPFProgrammeCollection_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj	= slim_nil;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_ProgrammeCollection, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW_PROGRAMMECOLLECTION);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

slim_bool 
OIPFProgrammeCollection_NewProgrammeInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj)
{
	TScriptEngineClass *engine_class = slim_nil;
	TProgrammeCollectionObjectValue *pData = slim_nil;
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

	pData = (TProgrammeCollectionObjectValue*)slim_handle_lock(hndl);

	count = pData->fList.fCount;
	collection = (slim_handle)pData->fList.fProgrammes;
	slim_handle_unlock(hndl);

	if (collection && 
		in_index >= 0 && 
		in_index < count)
	{
		TOIPFProgrammeID *pobjects = slim_nil;
		TOIPFProgrammeID *pobject = slim_nil;
		TString objId = slim_nil;
		pobjects = (TOIPFProgrammeID*)slim_handle_lock(collection);
		pobject = &pobjects[in_index];
		objId = pobject->fId;
		slim_handle_unlock(collection);
		*out_obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_Programme, slim_nil, in_obj, (TString)objId, SLIM_DOMEXT_CREATIONREASON_INDEXED_PROGRAMMECOLLECTION_PROGRAMME);
		return slim_true;
	}

	return slim_false;
}

static void
OIPFProgrammeCollectionObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	slim_handle hndl = slim_nil;
	slim_handle parentHndl = slim_nil;
	TProgrammeCollectionObjectValue *pData = slim_nil;
	TDOMObj pparent = slim_nil;
	TVideoBroadcastObjectValue *parentData = slim_nil;
	TOIPFProgrammeID *pprogrammes = slim_nil;
	TOIPFProgrammeID *pprogramme = slim_nil;
	slim_int i = 0; 
	int	j = 0;
	slim_bool bExcept = slim_false;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	
	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)slim_nil);
	pparent = (TDOMObj)in_ctor_ctx;
	if (!pparent) {
		TScriptEngine_SetMemoryError(self);
		return;
	}	
	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	parentHndl = TDOMObj_GetObjectValue(engine_class, pparent);
	parentData = (TVideoBroadcastObjectValue*)slim_handle_lock(parentHndl);

	hndl = slim_handle_zeroalloc(sizeof(TProgrammeCollectionObjectValue));
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return;
	}

	pData = (TProgrammeCollectionObjectValue*)slim_handle_lock(hndl);
#ifdef STB_PATCHES_218
	pData->ancestorOipfInstanceID = &parentData->fOipfInstanceID;
	pData->fList.fCount = OIPFProgrammeCollection_GetNumProgrammesPeerWrapper(slim_nil,pData->ancestorOipfInstanceID);
#else
	pData->ancestorOipfInstanceID = parentData->fOipfInstanceID;
	pData->fList.fCount = OIPFProgrammeCollection_GetNumProgrammesPeerWrapper(slim_nil,&pData->ancestorOipfInstanceID);
#endif
	if (pData->fList.fCount > 0)
	{
		pData->fList.fProgrammes = slim_handle_zeroalloc((sizeof(TOIPFProgrammeID)*pData->fList.fCount));
		if (!pData->fList.fProgrammes)
		{
			slim_handle_unlock(parentHndl);
			slim_handle_free(hndl);
			hndl = slim_nil;
			TScriptEngine_SetMemoryError(self);
			return;
		}
		pprogrammes = (TOIPFProgrammeID*)slim_handle_lock(pData->fList.fProgrammes);			
		for(i = 0; i < pData->fList.fCount; i++)
		{
			pprogramme = &pprogrammes[i];
#ifdef STB_PATCHES_218
			if(SLIM_E_GENERIC == OIPFProgrammeCollection_GetProgrammeIDByIndexPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, i,(OIPFString *) &(pprogramme->fId)))
#else
				if(SLIM_E_GENERIC == OIPFProgrammeCollection_GetProgrammeIDByIndexPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, i,(OIPFString *) &(pprogramme->fId)))
#endif
			{
				bExcept = slim_true;
				break;
			}
		}
		slim_handle_unlock(pData->fList.fProgrammes);
		if (bExcept)
		{
			for (j = 0; j < i; j++)
			{
				pprogramme = &pprogrammes[j];
				TString_Delete(pprogramme->fId);
				pprogramme->fId = slim_nil;
			}
			slim_handle_free(pData->fList.fProgrammes);
			pData->fList.fProgrammes = slim_nil;
			slim_handle_unlock(parentHndl);
			slim_handle_free(hndl);
			hndl = slim_nil;
			return;
		}
	}
	else 
	{
		pData->fList.fProgrammes = slim_nil;
	}
	slim_handle_unlock(parentHndl);
	slim_handle_unlock(hndl);
	
	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
	return;

}

static void
OIPFProgrammeCollectionObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	slim_handle hndl = slim_nil;
	TProgrammeCollectionObjectValue *pData = slim_nil;
	
	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	SLIM_ASSERT(hndl != slim_nil);
	if (hndl)
	{	
		slim_int i = 0;
		TOIPFProgrammeID *pprogrammes = slim_nil;
		TOIPFProgrammeID *pprogramme = slim_nil;
		pData = (TProgrammeCollectionObjectValue*)slim_handle_lock(hndl);
		if (pData->fList.fCount)
		{
			pprogrammes = slim_handle_lock(pData->fList.fProgrammes);			
			for(i = 0; i < pData->fList.fCount; i++)
			{
				pprogramme = &pprogrammes[i];
				/*pprogramme could be 0 */
				if (pprogramme->fId)
				{
					TString_Delete(pprogramme->fId);
					pprogramme->fId = slim_nil;
				}
			}
			slim_handle_unlock(pData->fList.fProgrammes);			
			slim_handle_free(pData->fList.fProgrammes);
			pData->fList.fProgrammes = slim_nil;
		}
		slim_handle_unlock(hndl);
		slim_handle_free(hndl);
		hndl = slim_nil;
	}
	
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFProgrammeCollectionPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	
	switch (in_tokenID)
	{
	case SLIM_TKID_DOM822A_length:
		{
			slim_handle hndl = slim_nil;
			TProgrammeCollectionObjectValue *pData = slim_nil;
			slim_int count = 0;

			hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
			if (!hndl) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			
			pData = (TProgrammeCollectionObjectValue*)slim_handle_lock(hndl);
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

static slim_bool
OIPFProgrammeCollectionPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* empty, cause no mutable properties */
	return slim_true;
}

static void
DOMBind_OIPFProgrammeCollectionClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFProgrammeCollectionClass = 
{
	SLIM_DOM822_IF_ProgrammeCollection,
	SLIM_OBJCLASS_DOM_EXT_OIPF_PROGRAMMECOLLECTION, /* fClassID */
	SLIM_T("ProgrammeCollection"), /* fClassName */
	19, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFProgrammeCollectionClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFProgrammeCollectionPrototype_Get, /* fAttributeGetter */
	OIPFProgrammeCollectionPrototype_Set, /* fAttributeSetter */
	OIPFProgrammeCollection_New, /* fConstructor */
	OIPFProgrammeCollectionObj_Finalize, /* fDestructor */
	OIPFProgrammeCollectionObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	OIPFProgrammeCollection_NewProgrammeInstance /* fProtoInstanceForIndex */

};

#endif /* SLIM_CONFIG_USE_HBBTV */

