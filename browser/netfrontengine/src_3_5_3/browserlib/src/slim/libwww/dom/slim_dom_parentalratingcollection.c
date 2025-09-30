/*
	slim_dom_parentalratingcollection.c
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

typedef struct TParentalRatingPDataObj_ TParentalRatingPDataObj;

struct TParentalRatingPDataObj_ {
	TDOMObj domobj;
};


enum {
	SLIM_OIPFPARENTALRATINGCOLLECTION_LENGTH
};

static slim_bool 
OIPFParentalRatingCollection_NewParentalRatingInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj)
{
	TScriptEngineClass *engine_class = slim_nil;
	TParentalRatingListPData *pData = slim_nil;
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

	pData = (TParentalRatingListPData*)slim_handle_lock(hndl);

	count = pData->fList.fCount;
	collection = (slim_handle)pData->fList.fParentalRatings;
	slim_handle_unlock(hndl);

	if (collection && 
		in_index >= 0 && 
		in_index < count)
	{
		TOIPFParentalRatingID *pobjects = slim_nil;
		TOIPFParentalRatingID *pobject = slim_nil;
		TString objId = slim_nil;
		pobjects = (TOIPFParentalRatingID*)slim_handle_lock(collection);
		pobject = &pobjects[in_index];
		objId = pobject->fId;
		slim_handle_unlock(collection);
		*out_obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_PARENTALRATING_SEQID, slim_nil, in_obj, (slim_opaque)objId, SLIM_DOMEXT_CREATIONREASON_NONE);
		return slim_true;
	}

	return slim_false;
}

slim_bool
OIPFParentalRatingCollection_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_PARENTALRATINGCOLLECTION_SEQID, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFParentalRatingCollectionObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue v;
	slim_handle hndl = slim_nil;
	TParentalRatingListPData *pData = slim_nil;
	
	TDOMObj_DOMValue(in_engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	SLIM_ASSERT(hndl != slim_nil);
	if (hndl)
	{
		pData = (TParentalRatingListPData*)slim_handle_lock(hndl);
		if (pData)
		{
			slim_int i = 0;
			TOIPFParentalRatingID *pparentalratings = slim_nil;
			TOIPFParentalRatingID *pparentalrating = slim_nil;

			if (pData->fList.fCount)
			{
				pparentalratings = slim_handle_lock(pData->fList.fParentalRatings);			
				for(i = 0; i < pData->fList.fCount; i++)
				{
					pparentalrating = &pparentalratings[i];
					/* pparentalrating could be 0 */
					if (pparentalrating && pparentalrating->fId)
					{
						TString_Delete(pparentalrating->fId);
						pparentalrating->fId = slim_nil;

					}
				}
				slim_handle_unlock(pData->fList.fParentalRatings);			
				slim_handle_free(pData->fList.fParentalRatings);
				pData->fList.fParentalRatings = slim_nil;
			}
		}
		slim_handle_unlock(hndl);
		slim_handle_free(hndl);
		hndl = slim_nil;
	}
}

static slim_bool
OIPFParentalRatingCollectionPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	
	switch (in_tokenID)
	{
	case SLIM_OIPFPARENTALRATINGCOLLECTION_LENGTH:
		{
			slim_handle hndl = slim_nil;
			TDOMValue value;
			TParentalRatingListPData *pData = slim_nil;
			slim_int count = 0;

			TDOMObj_DOMValue(engine_class, in_obj, &value);
			hndl = (slim_handle)TDOMValue_UserData(&value);
			if (!hndl) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			
			pData = (TParentalRatingListPData*)slim_handle_lock(hndl);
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
OIPFParentalRatingCollectionPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* no mutable properties defined, nothing to be done here */
	return slim_true;
}

static void
DOMBind_OIPFParentalRatingCollectionClass_Init(TDOMObjClass *in_class)
{
}

static void
OIPFParentalRatingCollectionObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TDOMValue value;
	TOIPFInstanceID instanceId;
	slim_handle hndl = slim_nil;
	slim_handle phndl = slim_nil;
	TParentalRatingListPData *pData = slim_nil;
	slim_int peerChannelCount = 0;
	slim_int index = 0;
	TDOMObj pparent = slim_nil;

	TOIPFParentalRatingID *pparentalratings = slim_nil;
	TOIPFParentalRatingID *pparentalrating = slim_nil;
	slim_int i = 0; 
	slim_int j = 0;
	slim_bool bExcept = slim_false;
	slim_char *in_id;

	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	
	TDOMValue_SetUserData(&value, (slim_opaque)0);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);	
	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	
	hndl = slim_handle_zeroalloc(sizeof(TParentalRatingListPData));
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return;
	}

	switch(in_reason)
	{
	case SLIM_DOMEXT_CREATIONREASON_VIDEOBROADCAST_ONPARENTALRATINGCHANGE:
		in_id = SLIM_T("");
		slim_memcpy(&instanceId, in_ctor_param, sizeof(TOIPFInstanceID));
		break;
	case SLIM_DOMEXT_CREATIONREASON_DOWNLOAD_PARENTALRATINGS:
		{
			TDownloadPData *parentData = slim_nil;

			in_id = (slim_char*)in_ctor_param;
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
		}
		break;
	case SLIM_DOMEXT_CREATIONREASON_PROGRAMME_PARENTALRATING:
		{
			TProgrammePData *parentData = slim_nil;

			in_id = (slim_char*)in_ctor_param;
			pparent = (TDOMObj)in_ctor_ctx;
			TDOMObj_DOMValue(engine_class, pparent, &value);
			phndl = (slim_handle)TDOMValue_UserData(&value);
			if (!phndl) {
				TScriptEngine_SetMemoryError(self);
				return;
			}

			parentData = (TProgrammePData*)slim_handle_lock(phndl);
			instanceId = parentData->oipfInstanceID;
			slim_handle_unlock(phndl);
		}
		break;
	default:
		TScriptEngine_ThrowException(self, SLIM_DOM_EXCEPTION_INVALID_ACCESS_ERR);
		return;
	}

	pData = (TParentalRatingListPData*)slim_handle_lock(hndl);
	pData->oipfInstanceID = instanceId;
	pData->fList.fCount = OIPFParentalRatingCollection_GetNumRatingsForIDPeer(slim_nil,&instanceId, in_id);
	if (pData->fList.fCount > 0)
	{
		pData->fList.fParentalRatings = slim_handle_zeroalloc((sizeof(TOIPFParentalRatingID)*pData->fList.fCount));
		if (!pData->fList.fParentalRatings)
		{
			slim_handle_unlock(hndl);
			slim_handle_free(hndl);
			hndl = slim_nil;
			TScriptEngine_SetMemoryError(self);
			return;
		}
		pparentalratings = (TOIPFParentalRatingID*)slim_handle_lock(pData->fList.fParentalRatings);
		for(i = 0; i < pData->fList.fCount; i++)
		{
			pparentalrating = &pparentalratings[i];
			if (SLIM_E_GENERIC == OIPFParentalRatingCollection_GetRatingForIDIndexPeer(slim_nil, &instanceId, i, in_id, (OIPFString *) &pparentalrating->fId))
			{
				bExcept = slim_true;
			}
		}
		slim_handle_unlock(pData->fList.fParentalRatings);
		if (bExcept)
		{
			for (j = 0; j < i; j++)
			{
				pparentalrating = &pparentalratings[j];
				TString_Delete(pparentalrating->fId);
				pparentalrating->fId = slim_nil;
			}
			slim_handle_free(pData->fList.fParentalRatings);
			pData->fList.fParentalRatings = slim_nil;
			slim_handle_unlock(hndl);
			slim_handle_free(hndl);
			hndl = slim_nil;
			return;
		}
	} else {
		pData->fList.fParentalRatings = slim_nil;
	}
	slim_handle_unlock(hndl);
	TDOMValue_SetUserData(&value, (slim_opaque)hndl);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);	

	return;
}

SLIM_ROM TDOMExtAttribute cDOMExTOIPFParentalRatingCollectionAttributes[] = {
	{ SLIM_OIPFPARENTALRATINGCOLLECTION_LENGTH, SLIM_T("length"), 6,
		SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0 }
};

SLIM_ROM TDOMExtMethod cDOMExTOIPFParentalRatingCollectionMethods[] = { 0 };

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFParentalRatingCollectionClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATINGCOLLECTION, /* fClassID */
	SLIM_T("ParentalRatingCollection"), /* fClassName */
	24, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFParentalRatingCollectionClass_Init, /* fInitializer */
	cDOMExTOIPFParentalRatingCollectionMethods, /* fMethods */
	sizeof(cDOMExTOIPFParentalRatingCollectionMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExTOIPFParentalRatingCollectionAttributes, /* fAttributes */
	sizeof(cDOMExTOIPFParentalRatingCollectionAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFParentalRatingCollectionPrototype_Get, /* fAttributeGetter */
	OIPFParentalRatingCollectionPrototype_Set, /* fAttributeSetter */
	OIPFParentalRatingCollection_New, /* fConstructor */
	OIPFParentalRatingCollectionObj_Finalize, /* fDestructor */
	OIPFParentalRatingCollectionObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	OIPFParentalRatingCollection_NewParentalRatingInstance /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
