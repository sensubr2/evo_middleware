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

#ifdef SLIM_CONFIG_USE_HBBTV

#include <slim/hbbtv/oipfpeer.h>

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_util.h"


enum {
	SLIM_OIPFPROGRAMMECOLLECTION_LENGTH
};

slim_bool
OIPFProgrammeCollection_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj	= slim_nil;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_PROGRAMMECOLLECTIONCLASS_SEQID, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static slim_bool 
OIPFProgrammeCollection_NewProgrammeInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj)
{
	TScriptEngineClass *engine_class = slim_nil;
	TProgrammeListPData *pData = slim_nil;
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

	pData = (TProgrammeListPData*)slim_handle_lock(hndl);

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
		*out_obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_PROGRAMME_SEQID, slim_nil, in_obj, (slim_opaque)objId, SLIM_DOMEXT_CREATIONREASON_NONE);
		return slim_true;
	}

	return slim_false;
}

static void
OIPFProgrammeCollectionObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TDOMValue v;
	TOIPFInstanceID instanceId;
	slim_handle hndl = slim_nil;
	slim_handle phndl = slim_nil;
	TProgrammeListPData *pData = slim_nil;
	TDOMObj pparent = slim_nil;
	TVideoBroadcastPData *parentData = slim_nil;
	TOIPFProgrammeID *pprogrammes = slim_nil;
	TOIPFProgrammeID *pprogramme = slim_nil;
	slim_int i = 0; 
	int	j = 0;
	slim_bool bExcept = slim_false;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	
	TDOMValue_SetUserData(&v, (slim_opaque)0);
	TDOMObj_SetDOMValue(engine_class, in_obj, &v);	
	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	
	pparent = (TDOMObj)in_ctor_ctx;
	/* pparent is VideoBroadcast */
	if (SLIM_E_OK != TDOMExt_GetOIPFInstanceID(self, pparent, &instanceId)) {
		return;
	}

	hndl = slim_handle_zeroalloc(sizeof(TProgrammeListPData));
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return;
	}

	pData = (TProgrammeListPData*)slim_handle_lock(hndl);
	pData->oipfInstanceID = instanceId;
	pData->fList.fCount = OIPFProgrammeCollection_GetNumProgrammesPeer(slim_nil,&instanceId);
	if (pData->fList.fCount > 0)
	{
#ifdef STB_PATCHES_131
		/* for the ST20 compiler */
		pData->fList.fProgrammes = (slim_handle)slim_handle_zeroalloc((sizeof(TOIPFProgrammeID)*pData->fList.fCount));
#else
		pData->fList.fProgrammes = (TOIPFProgrammeID**)slim_handle_zeroalloc((sizeof(TOIPFProgrammeID)*pData->fList.fCount));
#endif
		if (!pData->fList.fProgrammes)
		{
			slim_handle_free(hndl);
			hndl = slim_nil;
			TScriptEngine_SetMemoryError(self);
			return;
		}
		pprogrammes = (TOIPFProgrammeID*)slim_handle_lock(pData->fList.fProgrammes);			
		for(i = 0; i < pData->fList.fCount; i++)
		{
			pprogramme = &pprogrammes[i];
			if(SLIM_E_GENERIC == OIPFProgrammeCollection_GetProgrammeIDByIndexPeer(slim_nil, &instanceId, i,(OIPFString *) &(pprogramme->fId)))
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
			slim_handle_free(hndl);
			hndl = slim_nil;
			return;
		}
	}
	else 
	{
		pData->fList.fProgrammes = slim_nil;
	}
	slim_handle_unlock(hndl);
	TDOMValue_SetUserData(&v, (slim_opaque)hndl);
	TDOMObj_SetDOMValue(engine_class, in_obj, &v);	
	
	return;

}

static void
OIPFProgrammeCollectionObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue v;
	slim_handle hndl = slim_nil;
	TProgrammeListPData *pData = slim_nil;
	
	TDOMObj_DOMValue(in_engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	SLIM_ASSERT(hndl != slim_nil);
	if (hndl)
	{	
		slim_int i = 0;
		TOIPFProgrammeID *pprogrammes = slim_nil;
		TOIPFProgrammeID *pprogramme = slim_nil;
		pData = (TProgrammeListPData*)slim_handle_lock(hndl);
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
}

static slim_bool
OIPFProgrammeCollectionPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	
	switch (in_tokenID)
	{
	case SLIM_OIPFPROGRAMMECOLLECTION_LENGTH:
		{
			TDOMValue value;
			slim_handle hndl = slim_nil;
			TProgrammeListPData *pData = slim_nil;
			slim_int count = 0;

			TDOMObj_DOMValue(engine_class, in_obj, &value);
			hndl = (slim_handle)TDOMValue_UserData(&value);
			if (!hndl) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			
			pData = (TProgrammeListPData*)slim_handle_lock(hndl);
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
OIPFProgrammeCollectionPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* empty, cause no mutable properties */
	return slim_true;
}

static void
DOMBind_OIPFProgrammeCollectionClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtAttribute cDOMExtOIPFProgrammeCollectionAttributes[] = {
 	{ SLIM_OIPFPROGRAMMECOLLECTION_LENGTH, SLIM_T("length"), 6,
		SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0 }
};

SLIM_ROM TDOMExtMethod cDOMExtOIPFProgrammeCollectionMethods[] = { 0 };

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFProgrammeCollectionClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_PROGRAMMECOLLECTION, /* fClassID */
	SLIM_T("ProgrammeCollection"), /* fClassName */
	19, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFProgrammeCollectionClass_Init, /* fInitializer */
	cDOMExtOIPFProgrammeCollectionMethods, /* fMethods */
	sizeof(cDOMExtOIPFProgrammeCollectionMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFProgrammeCollectionAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFProgrammeCollectionAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFProgrammeCollectionPrototype_Get, /* fAttributeGetter */
	OIPFProgrammeCollectionPrototype_Set, /* fAttributeSetter */
	OIPFProgrammeCollection_New, /* fConstructor */
	OIPFProgrammeCollectionObj_Finalize, /* fDestructor */
	OIPFProgrammeCollectionObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	OIPFProgrammeCollection_NewProgrammeInstance /* fProtoInstanceForIndex */

};

#endif /* SLIM_CONFIG_USE_HBBTV */

