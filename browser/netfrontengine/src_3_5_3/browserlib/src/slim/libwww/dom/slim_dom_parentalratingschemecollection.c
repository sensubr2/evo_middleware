/*
	slim_dom_parentalratingschemecollection.c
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
	SLIM_OIPFPARENTALRATINGSCHEMECOLLECTION_LENGTH
};

static void
OIPFParentalRatingSchemeCollectionPrototype_getParentalRatingScheme(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_char *name = slim_nil;

	TDOMObj obj = slim_nil;
	TDOMValue v;
	TDOMValue value;
	TParentalRatingSchemeListPData *pData = slim_nil;
	slim_handle hndl;
	TOIPFInstanceID instanceId;
	slim_handle parentalRatingSchemeList;
	TString tstr_name = slim_nil;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_TString(in_engine, in_argv, slim_true, 0, &tstr_name)) {
		return;
	}
	
	TDOMObj_DOMValue(engine_class, in_obj, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);
	if (!hndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	pData = (TParentalRatingSchemeListPData*)slim_handle_lock(hndl);
	instanceId = pData->oipfInstanceID;
	parentalRatingSchemeList = (slim_handle)pData->fList.fParentalRatingSchemes;
	slim_handle_unlock(hndl);
	
	name = TString_Lock(tstr_name);
	if (name)
	{
		if (OIPFParentalRatingSchemeCollection_VerifyRatingSchemeNamePeer(slim_nil, &instanceId, name))
		{
			obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM_EXT_PARENTALRATINGSCHEME_SEQID, slim_nil,in_obj,(slim_opaque)tstr_name,SLIM_DOMEXT_CREATIONREASON_NONE);
		}
	}
	TString_Unlock(tstr_name);
	TString_Delete(tstr_name);
	
	if (obj){
		TDOMValue_SetObj(&v,engine_class,obj);
	}
	else{
		TDOMValue_SetUndefined(&v);
	}
	TScriptEngine_SetReturn_value(in_engine, &v);
}

static slim_bool 
OIPFParentalRatingSchemeCollection_NewParentalRatingSchemeInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj)
{
	TScriptEngineClass *engine_class = slim_nil;
	TParentalRatingSchemeListPData *pData = slim_nil;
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

	pData = (TParentalRatingSchemeListPData*)slim_handle_lock(hndl);

	count = pData->fList.fCount;
	collection = (slim_handle)pData->fList.fParentalRatingSchemes;
	slim_handle_unlock(hndl);

	if (collection && 
		in_index >= 0 && 
		in_index < count)
	{
		TOIPFParentalRatingSchemeID *pobjects = slim_nil;
		TOIPFParentalRatingSchemeID *pobject = slim_nil;
		TString objId = slim_nil;
		pobjects = (TOIPFParentalRatingSchemeID*)slim_handle_lock(collection);
		pobject = &pobjects[in_index];
		objId = pobject->fName;
		slim_handle_unlock(collection);
		*out_obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_PARENTALRATINGSCHEME_SEQID, slim_nil, in_obj, (slim_opaque)objId, SLIM_DOMEXT_CREATIONREASON_NONE);
		return slim_true;
	}

	return slim_false;
}

slim_bool
OIPFParentalRatingSchemeCollection_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_PARENTALRATINGSCHEMECOLLECTION_SEQID, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFParentalRatingSchemeCollectionObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue v;
	slim_handle hndl = slim_nil;
	TParentalRatingSchemeListPData *pData = slim_nil;
	
	TDOMObj_DOMValue(in_engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	SLIM_ASSERT(hndl != slim_nil);
	if (hndl)
	{
		pData = (TParentalRatingSchemeListPData*)slim_handle_lock(hndl);
		if (pData->fList.fCount)
		{
			slim_int i;
			TOIPFParentalRatingSchemeID	* pparentalratingschemes = slim_nil;
			TOIPFParentalRatingSchemeID	* pparentalratingscheme = slim_nil;
			pparentalratingschemes = slim_handle_lock(pData->fList.fParentalRatingSchemes);			
			for(i = 0; i < pData->fList.fCount; i++)
			{
				pparentalratingscheme = &pparentalratingschemes[i];
				/* pparentalratingscheme could be 0 */
				if (pparentalratingscheme && pparentalratingscheme->fName)
				{
					TString_Delete(pparentalratingscheme->fName);
					pparentalratingscheme->fName = slim_nil;
				}
			}
			slim_handle_unlock(pData->fList.fParentalRatingSchemes);			
			slim_handle_free(pData->fList.fParentalRatingSchemes);			
			pData->fList.fParentalRatingSchemes = slim_nil;
		}
		slim_handle_unlock(hndl);
		slim_handle_free(hndl);
		hndl = slim_nil;
	}
}

static slim_bool
OIPFParentalRatingSchemeCollectionPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	
	switch (in_tokenID)
	{
	case SLIM_OIPFPARENTALRATINGSCHEMECOLLECTION_LENGTH:
		{
			slim_handle hndl = slim_nil;
			TDOMValue value;
			TParentalRatingSchemeListPData *pData = slim_nil;
			slim_int count = 0;
			
			TDOMObj_DOMValue(engine_class, in_obj, &value);
			hndl = (slim_handle)TDOMValue_UserData(&value);
			if (!hndl) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			
			pData = (TParentalRatingSchemeListPData*)slim_handle_lock(hndl);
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
OIPFParentalRatingSchemeCollectionPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* empty, because class has no mutable properties */
	return slim_true;
}

static void
DOMBind_OIPFParentalRatingSchemeCollectionClass_Init(TDOMObjClass *in_class)
{
}

static void
OIPFParentalRatingSchemeCollectionObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TDOMValue				value;
	TOIPFInstanceID			instanceId;
	slim_handle				hndl = slim_nil;
	slim_handle				phndl = slim_nil;
	TParentalRatingSchemeListPData	* pData = slim_nil;
	slim_int				peerChannelCount = 0;
	slim_int				index = 0;
	TDOMObj					pparent = slim_nil;
	TParentalControlManagerPData	* parentData = slim_nil;
	TOIPFParentalRatingSchemeID	* pparentalratingschemes = slim_nil;
	TOIPFParentalRatingSchemeID	* pparentalratingscheme = slim_nil;
	slim_int		i = 0; 
	slim_int		j = 0; 
	slim_bool   bExcept = slim_false;
	TScriptEngineClass		* engine_class = TScriptEngine_Class(self);
	
	TDOMValue_SetUserData(&value, (slim_opaque)0);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);	
	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	
	pparent = (TDOMObj)in_ctor_ctx;

	if (SLIM_E_OK != TDOMExt_GetOIPFInstanceID(self, pparent, &instanceId)) {
		return;
	}

	hndl = slim_handle_zeroalloc(sizeof(TParentalRatingSchemeListPData));
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	pData = (TParentalRatingSchemeListPData*)slim_handle_lock(hndl);
	pData->oipfInstanceID = instanceId;
	pData->fList.fCount = OIPFParentalRatingSchemeCollection_GetNumRatingSchemesPeer(slim_nil,&instanceId);
	if (pData->fList.fCount > 0)
	{
#ifdef STB_PATCHES_131
		/* for the ST20 compiler */
		pData->fList.fParentalRatingSchemes = (slim_handle)slim_handle_zeroalloc((sizeof(TOIPFParentalRatingSchemeID)*pData->fList.fCount));
#else
		pData->fList.fParentalRatingSchemes = (TOIPFParentalRatingSchemeID**)slim_handle_zeroalloc((sizeof(TOIPFParentalRatingSchemeID)*pData->fList.fCount));
#endif
		if (!pData->fList.fParentalRatingSchemes)
		{
			slim_handle_free(hndl);
			hndl = slim_nil;
			TScriptEngine_SetMemoryError(self);
			return;
		}
		pparentalratingschemes = (TOIPFParentalRatingSchemeID*)slim_handle_lock(pData->fList.fParentalRatingSchemes);			
		for(i = 0; i < pData->fList.fCount; i++)
		{
			pparentalratingscheme = &pparentalratingschemes[i];
			if(SLIM_E_GENERIC == OIPFParentalRatingSchemeCollection_GetRatingSchemeNameForIndexPeer(slim_nil, &instanceId, i, (OIPFString *) &(pparentalratingscheme->fName)))
			{
				bExcept = slim_true;
				break;
			}
		}
		slim_handle_unlock(pData->fList.fParentalRatingSchemes);				
		if (bExcept)
		{
			for (j = 0; j < i; j++)
			{
				pparentalratingscheme = &pparentalratingschemes[j];
				TString_Delete(pparentalratingscheme->fName);
				pparentalratingscheme->fName = slim_nil;
			}
			slim_handle_free(pData->fList.fParentalRatingSchemes);
			pData->fList.fParentalRatingSchemes = slim_nil;
			slim_handle_free(hndl);
			hndl = slim_nil;
			return;
		}
	}
	else 
	{
		pData->fList.fParentalRatingSchemes = slim_nil;
	}
	slim_handle_unlock(hndl);
	TDOMValue_SetUserData(&value, (slim_opaque)hndl);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);	

	return;
}

SLIM_ROM TDOMExtAttribute cDOMExtOIPFParentalRatingSchemeCollectionAttributes[] = {
 	{ SLIM_OIPFPARENTALRATINGSCHEMECOLLECTION_LENGTH, SLIM_T("length"), 6,
		SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0 }
};

SLIM_ROM TDOMExtMethod cDOMExtOIPFParentalRatingSchemeCollectionMethods[] = {
	{ SLIM_T("getParentalRatingScheme"), 23, OIPFParentalRatingSchemeCollectionPrototype_getParentalRatingScheme, 1}
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFParentalRatingSchemeCollectionClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATINGSCHEMECOLLECTION, /* fClassID */
	SLIM_T("ParentalRatingSchemeCollection"), /* fClassName */
	30, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFParentalRatingSchemeCollectionClass_Init, /* fInitializer */
	cDOMExtOIPFParentalRatingSchemeCollectionMethods, /* fMethods */
	sizeof(cDOMExtOIPFParentalRatingSchemeCollectionMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFParentalRatingSchemeCollectionAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFParentalRatingSchemeCollectionAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFParentalRatingSchemeCollectionPrototype_Get, /* fAttributeGetter */
	OIPFParentalRatingSchemeCollectionPrototype_Set, /* fAttributeSetter */
	OIPFParentalRatingSchemeCollection_New, /* fConstructor */
	OIPFParentalRatingSchemeCollectionObj_Finalize, /* fDestructor */
	OIPFParentalRatingSchemeCollectionObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	OIPFParentalRatingSchemeCollection_NewParentalRatingSchemeInstance /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
