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

#include <slim/hbbtv/oipfpeer.h>
#include "oipf_peerwrapper.h"

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_util.h"

#ifdef SLIM_CONFIG_USE_HBBTV

void
OIPFParentalRatingSchemeCollectionPrototype_getParentalRatingScheme(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_char *name = slim_nil;
	TDOMObj obj = slim_nil;
	TDOMValue v;
	TParentalRatingSchemeCollectionObjectValue *pData = slim_nil;
	slim_handle hndl = slim_nil;
	slim_handle parentalRatingSchemeList = slim_nil;
	TDOMString tdomstr_name = slim_nil;
	TScriptEngineClass * engine_class = TScriptEngine_Class(in_engine);
	TString tstr_name = slim_nil;
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 0, &tdomstr_name)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl) {
		TDOMString_Delete(tdomstr_name);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	pData = (TParentalRatingSchemeCollectionObjectValue*)slim_handle_lock(hndl);
	parentalRatingSchemeList = (slim_handle)pData->fList.fParentalRatingSchemes;
	
	name = TDOMString_Lock(tdomstr_name);
	
	if(!name) 
	{
		slim_handle_unlock(hndl);
		TDOMString_Delete(tdomstr_name);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	tstr_name = String_NewCS(name); /* DOMExt_NewProtoInstance needs the TString, its crashing with TDOMString */
	TDOMString_Unlock(tdomstr_name);
	if (name)
	{
#ifdef STB_PATCHES_218
		if (OIPFParentalRatingSchemeCollection_VerifyRatingSchemeNamePeer(slim_nil, pData->ancestorOipfInstanceID, name))
#else
			if (OIPFParentalRatingSchemeCollection_VerifyRatingSchemeNamePeer(slim_nil, &pData->ancestorOipfInstanceID, name))
#endif
		{	
			obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_ParentalRatingScheme, slim_nil,in_obj,(TString)tstr_name,SLIM_DOMEXT_CREATIONREASON_METHOD_PARENTALRATINGSCHEMECOLLECTION_GETPARENTALRATINGSCHEME);
		}
	}
	
	TDOMString_Delete(tdomstr_name);
	TString_Delete(tstr_name);
	slim_handle_unlock(hndl);
	
	if (obj){
		TDOMValue_SetObj(&v,engine_class,obj);
	}
	else{
		TDOMValue_SetUndefined(&v);
	}
	TScriptEngine_SetReturn_value(in_engine, &v);
}

slim_bool 
OIPFParentalRatingSchemeCollection_NewParentalRatingSchemeInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj)
{
	TScriptEngineClass *engine_class = slim_nil;
	TParentalRatingSchemeCollectionObjectValue *pData = slim_nil;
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

	pData = (TParentalRatingSchemeCollectionObjectValue*)slim_handle_lock(hndl);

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
		*out_obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_ParentalRatingScheme, slim_nil, in_obj, (TString)objId, SLIM_DOMEXT_CREATIONREASON_INDEXED_PARENTALRATINGSCHEMECOLLECTION_PARENTALRATINGSCHEME);
		return slim_true;
	}

	return slim_false;
}

slim_bool
OIPFParentalRatingSchemeCollection_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_ParentalRatingSchemeCollection, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW_PARENTALRATINGSCHEMECOLLECTION);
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
	slim_handle hndl = slim_nil;
	TParentalRatingSchemeCollectionObjectValue *pData = slim_nil;
	
	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	SLIM_ASSERT(hndl != slim_nil);
	if (hndl)
	{
		pData = (TParentalRatingSchemeCollectionObjectValue*)slim_handle_lock(hndl);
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
	
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFParentalRatingSchemeCollectionPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	
	switch (in_tokenID)
	{
	case SLIM_TKID_DOM822A_length:
		{
			slim_handle hndl = slim_nil;
			TParentalRatingSchemeCollectionObjectValue *pData = slim_nil;
			slim_int count = 0;
			
			hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
			if (!hndl) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			
			pData = (TParentalRatingSchemeCollectionObjectValue*)slim_handle_lock(hndl);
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
	slim_handle				hndl = slim_nil;
	slim_handle				parentHndl = slim_nil;
	TParentalRatingSchemeCollectionObjectValue	* pData = slim_nil;
	TParentalControlManagerObjectValue * parentData = slim_nil;
	slim_int				peerChannelCount = 0;
	slim_int				index = 0;
	TDOMObj					pparent = slim_nil;
	TOIPFParentalRatingSchemeID	* pparentalratingschemes = slim_nil;
	TOIPFParentalRatingSchemeID	* pparentalratingscheme = slim_nil;
	slim_int		i = 0; 
	slim_int		j = 0; 
	slim_bool   bExcept = slim_false;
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
	
	parentHndl = TDOMObj_GetObjectValue(engine_class, pparent);
	parentData = (TParentalControlManagerObjectValue*)slim_handle_lock(parentHndl);

	
	hndl = slim_handle_zeroalloc(sizeof(TParentalRatingSchemeCollectionObjectValue));
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	pData = (TParentalRatingSchemeCollectionObjectValue*)slim_handle_lock(hndl);

#ifdef STB_PATCHES_218
	pData->ancestorOipfInstanceID = &parentData->fOipfInstanceID;
	pData->fList.fCount = OIPFParentalRatingSchemeCollection_GetNumRatingSchemesPeerWrapper(slim_nil,pData->ancestorOipfInstanceID);
#else
	pData->ancestorOipfInstanceID = parentData->fOipfInstanceID;
	pData->fList.fCount = OIPFParentalRatingSchemeCollection_GetNumRatingSchemesPeerWrapper(slim_nil,&pData->ancestorOipfInstanceID);
#endif
	if (pData->fList.fCount > 0)
	{
		pData->fList.fParentalRatingSchemes = slim_handle_zeroalloc((sizeof(TOIPFParentalRatingSchemeID)*pData->fList.fCount));
		if (!pData->fList.fParentalRatingSchemes)
		{
			slim_handle_unlock(parentHndl);
			slim_handle_free(hndl);
			hndl = slim_nil;
			TScriptEngine_SetMemoryError(self);
			return;
		}
		pparentalratingschemes = (TOIPFParentalRatingSchemeID*)slim_handle_lock(pData->fList.fParentalRatingSchemes);			
		for(i = 0; i < pData->fList.fCount; i++)
		{
			pparentalratingscheme = &pparentalratingschemes[i];
#ifdef STB_PATCHES_218
			if(SLIM_E_GENERIC == OIPFParentalRatingSchemeCollection_GetRatingSchemeNameForIndexPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, i, (OIPFString *) &(pparentalratingscheme->fName)))
#else
			if(SLIM_E_GENERIC == OIPFParentalRatingSchemeCollection_GetRatingSchemeNameForIndexPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, i, (OIPFString *) &(pparentalratingscheme->fName)))
#endif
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
			slim_handle_unlock(parentHndl);
			slim_handle_free(hndl);
			hndl = slim_nil;
			return;
		}
	}
	else 
	{
		pData->fList.fParentalRatingSchemes = slim_nil;
	}
	slim_handle_unlock(parentHndl);
	slim_handle_unlock(hndl);
	
	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
	return;
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFParentalRatingSchemeCollectionClass = 
{
	SLIM_DOM822_IF_ParentalRatingSchemeCollection,
	SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATINGSCHEMECOLLECTION, /* fClassID */
	SLIM_T("ParentalRatingSchemeCollection"), /* fClassName */
	30, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFParentalRatingSchemeCollectionClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFParentalRatingSchemeCollectionPrototype_Get, /* fAttributeGetter */
	OIPFParentalRatingSchemeCollectionPrototype_Set, /* fAttributeSetter */
	OIPFParentalRatingSchemeCollection_New, /* fConstructor */
	OIPFParentalRatingSchemeCollectionObj_Finalize, /* fDestructor */
	OIPFParentalRatingSchemeCollectionObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	OIPFParentalRatingSchemeCollection_NewParentalRatingSchemeInstance /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
