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

#ifdef SLIM_CONFIG_USE_HBBTV

#include <slim/hbbtv/oipfpeer.h>

#include "slim_dom_ext_framework.h"

slim_int keySetValue = 0;
slim_int keySetMaximumValue = OIPF_KEYSET_RED | OIPF_KEYSET_GREEN | OIPF_KEYSET_YELLOW | OIPF_KEYSET_BLUE
							  | OIPF_KEYSET_NAVIGATION | OIPF_KEYSET_VCR | OIPF_KEYSET_SCROLL
							  | OIPF_KEYSET_INFO | OIPF_KEYSET_NUMERIC | OIPF_KEYSET_ALPHA;

enum {
	SLIM_OIPFKEYSET_VALUE,
	SLIM_OIPFKEYSET_MAXIMUMVALUE,
	SLIM_OIPFKEYSET_CONST_RED,
	SLIM_OIPFKEYSET_CONST_GREEN,
	SLIM_OIPFKEYSET_CONST_YELLOW,
	SLIM_OIPFKEYSET_CONST_BLUE,
	SLIM_OIPFKEYSET_CONST_NAVIGATION,
	SLIM_OIPFKEYSET_CONST_VCR,
	SLIM_OIPFKEYSET_CONST_SCROLL,
	SLIM_OIPFKEYSET_CONST_INFO,
	SLIM_OIPFKEYSET_CONST_NUMERIC,
	SLIM_OIPFKEYSET_CONST_ALPHA,
	SLIM_OIPFKEYSET_CONST_OTHER
};

/*LP: when including the corresponding header the mayhem unleashes */
extern slim_handle TDOMObj_getApplicationManagerAndBrowserPane(TDOMObj in_obj, TScriptEngine in_engine,
															   TScriptEngineClass *in_engine_class,
															   TBrowserPane** out_bp);
extern slim_word
OIPFApplicationManager_SetAppCurrentKeySet(TOIPFAppMgr self, slim_char* in_appID, slim_int in_keyset);



static void
OIPFKeySetPrototype_setValue(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int valueParam;
	slim_int paramCount = 0;
	TDOMValue v;
	TDOMValue value;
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

	TDOMObj_DOMValue(engine_class, in_obj, &value);
	phndl = (slim_handle)TDOMValue_UserData(&value);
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
	TOIPFInstanceID		instanceId;
	slim_char			* pId = slim_nil;
	slim_handle			hndl = slim_nil;
	slim_handle			phndl = slim_nil;
	TApplicationPrivateDataPData   * parentData = slim_nil;
	TDOMObj				pparent = slim_nil;
	TKeySetObjectValue		* pData = slim_nil;
	TScriptEngineClass  * engine_class = slim_nil;
	TString			appid;
	TDOMValue value;
	
	engine_class = TScriptEngine_Class(self);
	pparent = (TDOMObj)in_ctor_ctx;
	if (!pparent) {
		TScriptEngine_SetMemoryError(self);
		return;
	}	
	
	TDOMObj_DOMValue(engine_class, pparent, &value);
	phndl = (slim_handle)TDOMValue_UserData(&value);
	if (!phndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	parentData = (TApplicationPrivateDataPData*)slim_handle_lock(phndl);
	instanceId = parentData->oipfInstanceID;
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
	
	TDOMValue_SetUserData(&value, (slim_opaque)hndl);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);
}

slim_bool
OIPFKeySet_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj = slim_nil;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_KEYSET_SEQID, in_func, in_argv, slim_nil, slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);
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
	TDOMValue value;
	
	TDOMObj_DOMValue(in_engine_class, in_obj, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);

	if (hndl)
	{
		pData = (TKeySetObjectValue*)slim_handle_lock(hndl);
		if (pData->fApplication.fId)
			TString_Delete(pData->fApplication.fId);
		slim_handle_unlock(hndl);
		slim_handle_free(hndl);
	}
	
	TDOMValue_SetUserData(&value, (slim_opaque)slim_nil);
	TDOMObj_SetDOMValue(in_engine_class, in_obj, &value);
}

static slim_bool
OIPFKeySetPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TDOMValue value;
	slim_opaque v;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	switch(in_tokenID)
	{
	case SLIM_OIPFKEYSET_MAXIMUMVALUE:
		TDOMObj_DOMValue(engine_class, in_obj, &value);
		v = TDOMValue_UserData(&value);
		TDOMValue_SetInt(out_v,999);
		break;
	case SLIM_OIPFKEYSET_VALUE:
		TDOMValue_SetInt(out_v,1001);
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

TJSObject
JSSomeKeySetObject_New(TJSThread in_thread, TJSObject in_context_object, slim_int in_state)
{
	return slim_nil;
}

SLIM_PRIVATE SLIM_ROM TJSDelayObject cSlim_JSDelayObject_Some =
{
	JSDelayObject_New,	/* fDelayNewProc */
	JSSomeKeySetObject_New	/* fObjNew */
};

SLIM_ROM TDOMExtAttribute cDOMExtOIPFKeySetAttributes[] = {
	{ SLIM_OIPFKEYSET_VALUE,SLIM_T("value"), 5,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY,JS_PRM_INT,(slim_opaque)0},
	{ SLIM_OIPFKEYSET_MAXIMUMVALUE,SLIM_T("maximumValue"), 12,
		SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, (slim_opaque)(OIPF_KEYSET_RED | OIPF_KEYSET_GREEN | OIPF_KEYSET_YELLOW | OIPF_KEYSET_BLUE
	| OIPF_KEYSET_NAVIGATION | OIPF_KEYSET_VCR | OIPF_KEYSET_SCROLL
	| OIPF_KEYSET_INFO | OIPF_KEYSET_NUMERIC | OIPF_KEYSET_ALPHA)},

	{ SLIM_OIPFKEYSET_CONST_RED, SLIM_T("RED"), 3,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)OIPF_KEYSET_RED},
	{ SLIM_OIPFKEYSET_CONST_GREEN, SLIM_T("GREEN"), 5,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)OIPF_KEYSET_GREEN},
	{ SLIM_OIPFKEYSET_CONST_YELLOW, SLIM_T("YELLOW"), 6,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)OIPF_KEYSET_YELLOW},
	{ SLIM_OIPFKEYSET_CONST_BLUE, SLIM_T("BLUE"), 4,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)OIPF_KEYSET_BLUE},
	{ SLIM_OIPFKEYSET_CONST_NAVIGATION, SLIM_T("NAVIGATION"), 10,
      SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)OIPF_KEYSET_NAVIGATION},
	{ SLIM_OIPFKEYSET_CONST_VCR, SLIM_T("VCR"), 3,
      SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)OIPF_KEYSET_VCR},
	{ SLIM_OIPFKEYSET_CONST_SCROLL, SLIM_T("SCROLL"), 6,
      SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)OIPF_KEYSET_SCROLL},
	{ SLIM_OIPFKEYSET_CONST_INFO, SLIM_T("INFO"), 4,
      SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)OIPF_KEYSET_INFO},
	{ SLIM_OIPFKEYSET_CONST_NUMERIC, SLIM_T("NUMERIC"), 7,
      SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)OIPF_KEYSET_NUMERIC},
	{ SLIM_OIPFKEYSET_CONST_ALPHA, SLIM_T("ALPHA"), 5,
      SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)OIPF_KEYSET_ALPHA},
	{ SLIM_OIPFKEYSET_CONST_OTHER, SLIM_T("OTHER"), 5,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)OIPF_KEYSET_OTHER}
};

SLIM_ROM TDOMExtMethod cDOMExtOIPFKeySetMethods[] = {
	{
		SLIM_T("setValue"),
		8,
		OIPFKeySetPrototype_setValue,
		0
	}
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFKeySetClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_KEYSET,
	SLIM_T("Keyset"),	
	6,
	0,
	{0}, /* fMIMETypeList */
	slim_nil,
	DOMBind_OIPFKeySetClass_Init,
	cDOMExtOIPFKeySetMethods,
	sizeof(cDOMExtOIPFKeySetMethods)/sizeof(TDOMExtMethod),
	cDOMExtOIPFKeySetAttributes,
	sizeof(cDOMExtOIPFKeySetAttributes)/sizeof(TDOMExtAttribute),
	OIPFKeySetPrototype_Get,
	OIPFKeySetPrototype_Set,
	OIPFKeySet_New,
	OIPFKeySetObj_Finalize,
	OIPFKeySetObjCreator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};
#endif /* SLIM_CONFIG_USE_HBBTV */
