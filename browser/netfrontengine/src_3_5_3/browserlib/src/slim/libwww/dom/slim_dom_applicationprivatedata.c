/*
	slim_dom_applicationprivatedata.c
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


enum {
	SLIM_OIPFAPPLICATIONPRIVATEDATA_KEYSET = 0
};

slim_int HbbTVApplicationPrivateData_GetFreeMemPeer();
static void
OIPFApplicationPrivateDataPrototype_getFreeMem(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TJSValue v;
	slim_int freemem = 0;
	slim_int paramcount = 0;

	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 0)
	{
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}

	freemem = HbbTVApplicationPrivateData_GetFreeMemPeer();
	TDOMValue_SetInt(&v,freemem);
	TScriptEngine_SetReturn_value(in_engine, &v);
}

void
OIPFApplicationPrivateDataObjCreator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TDOMValue			v;
	TOIPFInstanceID		instanceId;
	slim_char			* pId = slim_nil;
	slim_handle			hndl = slim_nil;
	slim_handle			phndl = slim_nil;
	TApplicationPData   * parentData = slim_nil;
	TDOMObj				pparent = slim_nil;
	TApplicationPrivateDataPData		* pData = slim_nil;
	TScriptEngineClass  * engine_class = slim_nil;
	TString			appid;
	
	engine_class = TScriptEngine_Class(self);
	pparent = (TDOMObj)in_ctor_ctx;
	if (!pparent) {
		TScriptEngine_SetMemoryError(self);
		return;
	}	
	
	TDOMObj_DOMValue(engine_class, pparent, &v);
	phndl = (slim_handle)TDOMValue_UserData(&v);
	if (!phndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	parentData = (TApplicationPData*)slim_handle_lock(phndl);
	instanceId = parentData->oipfInstanceID;
	appid = String_NewTS(parentData->fApplication.fId);
	slim_handle_unlock(phndl);
	
	if (appid == slim_nil)
	{
		TScriptEngine_SetMemoryError(self);
		return;
	}
	hndl = slim_handle_zeroalloc(sizeof(TApplicationPrivateDataPData));
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		pData->oipfInstanceID = instanceId;
		pData->fApplication.fId = appid;
		slim_handle_unlock(hndl);
	}
	else{
		TString_Delete(appid);
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	TDOMValue_SetUserData(&v, (slim_opaque)hndl);
	TDOMObj_SetDOMValue(engine_class, in_obj, &v);	
}

slim_bool
OIPFApplicationPrivateData_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_APPLICATIONPRIVATEDATA_SEQID, in_func, in_argv,slim_nil,slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFApplicationPrivateDataObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue v;
	TApplicationPrivateDataPData		* pData = slim_nil;
	slim_handle hndl;

	TDOMObj_DOMValue(in_engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	if (hndl)
	{
		pData = (TApplicationPrivateDataPData *)slim_handle_lock(hndl);
		if (pData->fApplication.fId)
			TString_Delete(pData->fApplication.fId);
		slim_handle_unlock(hndl);
		slim_handle_free(hndl);
	}
	TDOMValue_SetUserData(&v, (slim_opaque)0);
	TDOMObj_SetDOMValue(in_engine_class, in_obj, &v);
}

static slim_bool
OIPFApplicationPrivateDataPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	if (in_tokenID == SLIM_OIPFAPPLICATIONPRIVATEDATA_KEYSET)
	{
		TDOMObj obj;
		obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_KEYSET_SEQID, slim_nil,in_obj,slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);
		TDOMValue_SetObj(out_v,engine_class, obj);
	}
	return slim_true;
}

static slim_bool
OIPFApplicationPrivateDataPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	return slim_true;
}

static void
DOMBind_OIPFApplicationPrivateDataClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtAttribute cDOMExtOIPFApplicationPrivateDataAttributes[] = {
	{
	SLIM_OIPFAPPLICATIONPRIVATEDATA_KEYSET,
		SLIM_T("keyset"),	
		6,
		SLIM_DOMEXT_ATTR_FLAG_READONLY,
		JS_PRM_OBJECT,
		0
	}
};

SLIM_ROM TDOMExtMethod cDOMExtOIPFApplicationPrivateDataMethods[] = {
	{
		SLIM_T("getFreeMem"),
		10,
		OIPFApplicationPrivateDataPrototype_getFreeMem,
		0
	}
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationPrivateDataClass = 
{

	SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATIONPRIVATEDATA,	 /* fClassID */
	SLIM_T("ApplicationPrivateData"),			/* fClassName */
	22,											 /* fClassNameLen */
	0,											  /* fClassType */
	{ 0 },											  /* fMIMETypeList */
	slim_nil,									  /* fPluginRegistrar */
	DOMBind_OIPFApplicationPrivateDataClass_Init,	/* fInitializer */
	cDOMExtOIPFApplicationPrivateDataMethods,		/* fMethods */
	sizeof(cDOMExtOIPFApplicationPrivateDataMethods)/sizeof(TDOMExtMethod),	/* fMethodsCount */
	cDOMExtOIPFApplicationPrivateDataAttributes,	/* fAttributes */	
	sizeof(cDOMExtOIPFApplicationPrivateDataAttributes)/sizeof(TDOMExtAttribute),/* fAttributesCount */
	OIPFApplicationPrivateDataPrototype_Get,		   /* fAttributesGetter */
	OIPFApplicationPrivateDataPrototype_Set,		  /* fAttributesSetter */
	OIPFApplicationPrivateData_New,					 /* fConstructor */
	OIPFApplicationPrivateDataObj_Finalize,			/* fDestructor */
	OIPFApplicationPrivateDataObjCreator,	/* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};


#endif /* SLIM_CONFIG_USE_HBBTV */
