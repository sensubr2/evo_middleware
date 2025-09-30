/*
	slim_dom_AVComponentArray.c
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
#include "slim_dom_ext_private.h"

#ifdef SLIM_CONFIG_USE_HBBTV


slim_bool
OIPFAVComponentArray_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj	= slim_nil;
	TScriptEngineClass * engine_class = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_AVComponentArray, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW_AVCOMPONENTARRAY);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFAVComponentArrayObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	slim_handle	hndl;  /* slim_handle pointing to TAVComponentArrayPData that stores fCount */

	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	SLIM_ASSERT(hndl != slim_nil);

	slim_handle_free(hndl);
	hndl = slim_nil;
	
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFAVComponentArray_NewAVComponentInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj)
{
	TScriptEngineClass	*engine_class = slim_nil;
	TAVComponentArrayObjectValue *pData = slim_nil;
	slim_handle	hndl = slim_nil;
	slim_bool ret = slim_false;

	engine_class = TScriptEngine_Class(self);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return slim_true; /* TODO: slim_true?, slim_int return with SLIM_E_NOMEM? */
	}

	pData = (TAVComponentArrayObjectValue*)slim_handle_lock(hndl);
	if ((in_index >= 0) && (in_index < TSpecArray_Length(&pData->fList)))
	{
		TSpecArray_GetItem(&pData->fList, in_index, out_obj);
		ret = slim_true;
	}
	slim_handle_unlock(hndl);
	return ret;

}

slim_bool
OIPFAVComponentArrayPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	switch (in_tokenID)
	{
	case SLIM_TKID_DOM822A_length:
		{
			slim_handle hndl = slim_nil;
			TAVComponentArrayObjectValue * pData = slim_nil;
			slim_int count = 0;

			hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
			if (!hndl) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}

			SLIM_ASSERT(hndl != slim_nil);
			pData = (TAVComponentArrayObjectValue*)slim_handle_lock(hndl);
			if (pData)
			{
/*				count = pData->fList.fCount;*/
				count = TSpecArray_Length(&pData->fList);
			}
			slim_handle_unlock(hndl);
			TDOMValue_SetInt(self, out_v, count);
		}
		break;
	}
	return slim_true;
}

static slim_bool
OIPFAVComponentArrayPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* empty, 'cause class has no mutable properties */
	return slim_true;
}

static void
DOMBind_OIPFAVComponentArrayClass_Init(TDOMObjClass *in_class)
{
}

static void
OIPFAVComponentArrayObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	slim_handle hndl = slim_nil;
	slim_handle parentHndl = slim_nil;
	TAVComponentArrayObjectValue * pData = slim_nil;
	TDOMObj pparent = slim_nil;
	TScriptEngineClass * engine_class  = slim_nil;

	engine_class = TScriptEngine_Class(self);
	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)slim_nil);
	pparent = (TDOMObj)in_ctor_ctx;
	if (!pparent) {
		TScriptEngine_SetMemoryError(self);
		return;
	}

	parentHndl = TDOMObj_GetObjectValue(engine_class, pparent);
	if (!parentHndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}

	hndl = (slim_handle)slim_handle_zeroalloc(sizeof(TAVComponentArrayObjectValue));
	if (!hndl){
		TScriptEngine_SetMemoryError(self);
		return;
	}

	switch (in_reason) {
	case SLIM_DOMEXT_CREATIONREASON_METHOD_VIDEOBROADCAST_GETCOMPONENTS:
		/* fall through */
	case SLIM_DOMEXT_CREATIONREASON_METHOD_AVCONTROL_GETCOMPONENTS:
		{
			THbbTvGenericObjectValue* parentData = slim_nil;
			parentData = (THbbTvGenericObjectValue*)slim_handle_lock(parentHndl);
			if (parentData)
	{
	pData = (TAVComponentArrayObjectValue*)slim_handle_lock(hndl);
#ifdef STB_PATCHES_218
				pData->ancestorOipfInstanceID = &parentData->fOipfInstanceID;
#else
				pData->ancestorOipfInstanceID = parentData->fOipfInstanceID;
#endif
	slim_handle_unlock(hndl);

	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
				slim_handle_unlock(parentHndl);
			}
		break;
		}
	case SLIM_DOMEXT_CREATIONREASON_NEW:
		/* fall through */
	default:
		return;
	}
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFAVComponentArrayClass =
{
	SLIM_DOM822_IF_AVComponentArray,
	SLIM_OBJCLASS_DOM_EXT_OIPF_AVCOMPONENTARRAY, /* fClassID */
	SLIM_T("AVComponentArray"), /* fClassName */
	11, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFAVComponentArrayClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFAVComponentArrayPrototype_Get, /* fAttributeGetter */
	OIPFAVComponentArrayPrototype_Set, /* fAttributeSetter */
	OIPFAVComponentArray_New, /* fConstructor */
	OIPFAVComponentArrayObj_Finalize, /* fDestructor */
OIPFAVComponentArrayObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	OIPFAVComponentArray_NewAVComponentInstance /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */

