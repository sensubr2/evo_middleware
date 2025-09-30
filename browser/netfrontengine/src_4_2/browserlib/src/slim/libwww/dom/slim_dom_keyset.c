/*
	slim_dom_keyset.c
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


slim_int keySetValue = 0;
slim_int keySetMaximumValue = OIPF_KEYSET_RED | OIPF_KEYSET_GREEN | OIPF_KEYSET_YELLOW | OIPF_KEYSET_BLUE
							  | OIPF_KEYSET_NAVIGATION | OIPF_KEYSET_VCR | OIPF_KEYSET_SCROLL
							  | OIPF_KEYSET_INFO | OIPF_KEYSET_NUMERIC | OIPF_KEYSET_ALPHA;

slim_handle TDOMObj_getApplicationManagerAndBrowserPane(TDOMObj in_obj, TScriptEngine in_engine,
														TScriptEngineClass *in_engine_class,
														TBrowserPane** out_bp);
slim_word OIPFApplicationManager_SetAppCurrentKeySet(TOIPFAppMgr self, slim_char* in_appID, slim_int in_keyset);

void
OIPFKeySetPrototype_setValue(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int valueParam;
	slim_int paramCount = 0;
	TDOMValue v;
	TOIPFAppMgr appmgr;
	TScriptEngineClass  * engine_class = slim_nil;
	TString			appid;
	TKeySetObjectValue		* pData = slim_nil;
	slim_handle			phndl = slim_nil;
	slim_char* sappid;
	
	engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMUtil_checkDOMArgCountRange(in_engine, in_argv, 1, 2, &paramCount)) {
		return;
	}

	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 0, &valueParam)) {
		return;
	}
	if (valueParam < 0) {
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	if (2 == paramCount) {
		TDOMArgs_GetItem(in_argv, 1, &v);
		if (!TDOMValue_IsObj(&v)) {
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_SYNTAX_ERR);
			return;
		}
		/* TODO, implement functionality for otherKeys, when supported */
	}

	phndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pData = (TKeySetObjectValue*)slim_handle_lock(phndl);
	appid = pData->fApplication.fId;
	slim_handle_unlock(phndl);
	appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(in_obj, in_engine, engine_class, slim_nil);
	sappid = TString_Lock(appid);
	valueParam = OIPFApplicationManager_SetAppCurrentKeySet(appmgr, sappid, valueParam);
	TString_Unlock(appid);
	TScriptEngine_SetReturn_long(in_engine, valueParam);
}

void
OIPFKeySetObjCreator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	slim_char			* pId = slim_nil;
	slim_handle			hndl = slim_nil;
	slim_handle			phndl = slim_nil;
	TApplicationPrivateDataObjectValue   * parentData = slim_nil;
	TDOMObj				pparent = slim_nil;
	TKeySetObjectValue		* pData = slim_nil;
	TScriptEngineClass  * engine_class = slim_nil;
	TString			appid;
	
	engine_class = TScriptEngine_Class(self);
	
	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)slim_nil);

	pparent = (TDOMObj)in_ctor_ctx;
	if (!pparent) {
		TScriptEngine_SetMemoryError(self);
		return;
	}	
	
	phndl = TDOMObj_GetObjectValue(engine_class, pparent);
	if (!phndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	parentData = (TApplicationPrivateDataObjectValue*)slim_handle_lock(phndl);
	instanceId = parentData->ancestorOipfInstanceID;
	appid = String_NewTS(parentData->fApplication.fId);
	slim_handle_unlock(phndl);
	
	if (appid == slim_nil)
	{
		TScriptEngine_SetMemoryError(self);
		return;
	}
	hndl = slim_handle_zeroalloc(sizeof(TKeySetObjectValue));
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		pData->ancestorOipfInstanceID = instanceId;
		pData->fApplication.fId = appid;
		slim_handle_unlock(hndl);
	}
	else{
		TString_Delete(appid);
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
}

slim_bool
OIPFKeySet_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj = slim_nil;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_KeySet, in_func, in_argv, slim_nil, slim_nil,SLIM_DOMEXT_CREATIONREASON_NEW_KEYSET);
	if (!obj) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFKeySetObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TKeySetObjectValue		* pData = slim_nil;
	slim_handle hndl;
	
	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	if (hndl)
	{
		pData = (TKeySetObjectValue*)slim_handle_lock(hndl);
		if (pData->fApplication.fId)
			TString_Delete(pData->fApplication.fId);
		slim_handle_unlock(hndl);
		slim_handle_free(hndl);
	}
	
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFKeySetPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	switch(in_tokenID)
	{
	case SLIM_TKID_DOM822A_maximumValue:
		TDOMValue_SetInt(self, out_v, 999);
		break;
	case SLIM_TKID_DOM822A_value:
		TDOMValue_SetInt(self, out_v, 1001);
		break;
	case SLIM_TKID_DOM822A_RED:
		TDOMValue_SetInt(self, out_v, 0x01);
		break;
	case SLIM_TKID_DOM822A_GREEN:
		TDOMValue_SetInt(self, out_v, 0x02);
		break;
	case SLIM_TKID_DOM822A_YELLOW:
		TDOMValue_SetInt(self, out_v, 0x04);
		break;
	case SLIM_TKID_DOM822A_BLUE:
		TDOMValue_SetInt(self, out_v, 0x08);
		break;
	case SLIM_TKID_DOM822A_NAVIGATION:
		TDOMValue_SetInt(self, out_v, 0x10);
		break;
	case SLIM_TKID_DOM822A_VCR:
		TDOMValue_SetInt(self, out_v, 0x20);
		break;
	case SLIM_TKID_DOM822A_SCROLL:
		TDOMValue_SetInt(self, out_v, 0x40);
		break;
	case SLIM_TKID_DOM822A_INFO:
		TDOMValue_SetInt(self, out_v, 0x80);
		break;
	case SLIM_TKID_DOM822A_NUMERIC:
		TDOMValue_SetInt(self, out_v, 0x100);
		break;
	case SLIM_TKID_DOM822A_ALPHA:
		TDOMValue_SetInt(self, out_v, 0x200);
		break;
	case SLIM_TKID_DOM822A_OTHER:
		TDOMValue_SetInt(self, out_v, 0x400);
		break;
	}
	return slim_true;
}

static slim_bool
OIPFKeySetPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* nothing to do here, because class has no mutable properties */
	return slim_true;
}

static void
DOMBind_OIPFKeySetClass_Init(TDOMObjClass *in_class)
{
}


SLIM_ROM TDOMExtClassEntry cDOMExtOIPFKeySetClass = 
{
	SLIM_DOM822_IF_KeySet,
	SLIM_OBJCLASS_DOM_EXT_OIPF_KEYSET,
	SLIM_T("Keyset"),	
	6,
	0,
	{0}, /* fMIMETypeList */
	slim_nil,
	DOMBind_OIPFKeySetClass_Init,
	slim_nil,
	0,
	slim_nil,
	0,
	OIPFKeySetPrototype_Get,
	OIPFKeySetPrototype_Set,
	OIPFKeySet_New,
	OIPFKeySetObj_Finalize,
	OIPFKeySetObjCreator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
