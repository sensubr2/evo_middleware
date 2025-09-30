/*
	slim_dom_xmlhttprequest.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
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
#include "slim_dom_ext_private.h"
#include <libwww/dom/private/oipf_application_manager_private.h>
#define  TDOMString_Duplicate(s) TJSString_Duplicate(s)
#define  TDOMString_Use(s, n) TJSString_Use(s, n);

void
OIPFApplicationPrototype_createApplication(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue value;
	TApplicationObjectValue * pData = slim_nil;
	slim_handle hndl;
	TString appid;
	TString newappid;
	TOIPFAppMgr appmgr;
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	TDOMString urldomstring;
	slim_int		paramcount = 0, ret;
	slim_bool		typeerror = slim_false;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_bool		child = slim_true;
	slim_char		*url = slim_nil;
	TDOMObj retobj = slim_nil;
	
	
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != 2)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	
	TDOMArgs_GetItem(in_argv,0,&value);
	
	if (!TDOMValue_IsDOMString(&value))
	{
		typeerror = slim_true;
	}
	else
	{
		urldomstring = TDOMValue_MakeDOMString(in_engine, &value);
		TDOMArgs_GetItem(in_argv,1,&value);
		child = TDOMValue_GetBool(&value);	
	}
	
	if (typeerror)
	{
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		appid = (TString)pData->fApplication.fId;    
		instanceId = pData->ancestorOipfInstanceID;
		slim_handle_unlock(hndl); 
		appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(in_obj, in_engine, engine_class, slim_nil);
		url = TDOMString_Lock(urldomstring);
#ifdef STB_PATCHES_218
		ret = TOIPFApplication_CreateApp(appmgr,slim_nil,instanceId,appid,url,child,&newappid);
#else
		ret = TOIPFApplication_CreateApp(appmgr,slim_nil,&instanceId,appid,url,child,&newappid);
#endif
		TDOMString_Unlock(urldomstring);
		if (ret == SLIM_E_OK)
		{
			/* added typecast to satisfy ST20 compiler */
	       /* (TScriptEngine self, slim_int in_classSeqID, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, TString in_ctor_param, TDOMObjCreationReason in_reason); */
			retobj = DOMExt_NewProtoInstance((TScriptEngine) in_engine, (slim_int) SLIM_DOM822_IF_Application, (TDOMArgs*) slim_nil, (TDOMObj) in_obj, (TString)newappid, SLIM_DOMEXT_CREATIONREASON_METHOD_APPLICATION_CREATEAPPLICATION);
		}
		if (retobj)
		{
			TScriptEngine_SetReturn_obj(in_engine,retobj);
			return;
		}
	}
	TScriptEngine_SetReturn_null(in_engine);
}

void
OIPFApplicationPrototype_destroyApplication(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TApplicationObjectValue* pData = slim_nil;
	slim_handle hndl;
	TString appid;
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	TBrowserPane* pane;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TOIPFAppMgr appmgr;
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}
	
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		appid = pData->fApplication.fId;    
		instanceId = pData->ancestorOipfInstanceID;
		slim_handle_unlock(hndl); 
		appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(in_obj, in_engine, engine_class, &pane);
#ifdef STB_PATCHES_218
		TOIPFApplication_Destroy(appmgr,slim_nil,instanceId,appid,pane);
#else
		TOIPFApplication_Destroy(appmgr,slim_nil,&instanceId,appid,pane);
#endif
	}
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFApplicationPrototype_show(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TApplicationObjectValue* pData = slim_nil;
	slim_handle hndl;
	TString appid;
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	TOIPFAppMgr appmgr;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}
	
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		appid = pData->fApplication.fId;    
		instanceId = pData->ancestorOipfInstanceID;
		slim_handle_unlock(hndl); 
		appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(in_obj, in_engine, engine_class, slim_nil);
#ifdef STB_PATCHES_218
		TOIPFApplication_Show(appmgr,slim_nil,instanceId,appid);
#else
		TOIPFApplication_Show(appmgr,slim_nil,&instanceId,appid);
#endif
	}
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFApplicationPrototype_hide(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TApplicationObjectValue* pData = slim_nil;
	slim_handle hndl;
	TString appid;
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TOIPFAppMgr appmgr;	
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}

	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		appid = pData->fApplication.fId;    
		instanceId = pData->ancestorOipfInstanceID;
		slim_handle_unlock(hndl); 
		appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(in_obj, in_engine, engine_class, slim_nil);
#ifdef STB_PATCHES_218
		TOIPFApplication_Hide(appmgr,slim_nil,instanceId,appid);
#else
		TOIPFApplication_Hide(appmgr,slim_nil,&instanceId,appid);
#endif
	}
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFApplicationPrototype_gc(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFApplicationPrototype_activateInput(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFApplicationPrototype_deactivateInput(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}

slim_bool
OIPFApplication_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_Application, in_func, in_argv,slim_nil,slim_nil,SLIM_DOMEXT_CREATIONREASON_NEW);
	
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}

	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFApplicationObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	slim_char* pId = slim_nil;
	slim_handle hndl;
	slim_handle phndl;
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TApplicationCollectionObjectValue* parentData;
	TApplicationManagerObjectValue* parentDataAppMgr = slim_nil;
	TDOMObj pparent = slim_nil;
	TApplicationObjectValue* pData;
	TBrowserPane* bp;
	TOIPFAppMgr appmgr;

	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)slim_nil);

	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	pparent = (TDOMObj)in_ctor_ctx;
	appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(pparent, self, engine_class, &bp);
	

	if (in_reason == SLIM_DOMEXT_CREATIONREASON_METHOD_APPLICATION_CREATEAPPLICATION)
	{
		phndl = TDOMObj_GetObjectValue(engine_class, pparent);
		if (!phndl) {
			TScriptEngine_SetMemoryError(self);
			return;
		}
		parentData = (TApplicationCollectionObjectValue*)slim_handle_lock(phndl);
		instanceId = parentData->ancestorOipfInstanceID;
		slim_handle_unlock(phndl);
	}
	else
	{
/*		slim_int err;
		err = TDOMExt_GetPluginDataFromDomObj(self, pparent, (slim_opaque*)&parentDataAppMgr);
		if (err == SLIM_E_WOULDBLOCK) {
			return;
		}*/
		phndl = TDOMObj_GetObjectValue(engine_class, pparent);
		if (!phndl) {
			TScriptEngine_SetMemoryError(self);
			return;
		}
		parentDataAppMgr = (TApplicationManagerObjectValue*)slim_handle_lock(phndl);
#ifdef STB_PATCHES_218
		instanceId = &parentDataAppMgr->fOipfInstanceID;
#else
		instanceId = parentDataAppMgr->fOipfInstanceID;
#endif
		slim_handle_unlock(phndl);
	}

	hndl = slim_handle_zeroalloc(sizeof(TApplicationObjectValue));
	if (!hndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	} else {
		slim_char* sappid;
		slim_pix apppix;
		pData = slim_handle_lock(hndl);
		pData->ancestorOipfInstanceID = instanceId;
		if (in_reason == SLIM_DOMEXT_CREATIONREASON_METHOD_APPLICATION_CREATEAPPLICATION)
		{
			pData->fApplication.fId = String_NewTS((TString)in_ctor_param);
		}
		else
		{
			pData->fApplication.fId = String_NewTS(TOIPFApplicationManager_GetOwnerApplicationID(appmgr,bp));
		}
		sappid = TString_Lock(pData->fApplication.fId);
		SLIM_DP(("OIPFApplicationObj_Creator: %s, BP: %x, BW: %x", sappid, bp, bp->fBrowserWindow));
		apppix = TOIPFApplicationManager_FindAppByAPPID(appmgr,sappid);
		TString_Unlock(pData->fApplication.fId);
		pData->fAppMgr = appmgr;
		pData->fPane = bp;
		slim_handle_unlock(hndl);
		TOIPFApplicationManager_SetApplicationMapped(appmgr, in_obj, bp, apppix);
	}
	
	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
}

static void
OIPFApplicationObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TApplicationObjectValue* pData = slim_nil;
	slim_handle hndl;
	TOIPFAppMgr appmgr = slim_nil;
	TBrowserPane* doc_pane = slim_nil;	
	
	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		appmgr = pData->fAppMgr;
		doc_pane = pData->fPane;
/*		SLIM_DP(("OIPFApplicationObj_Finalize: %x, BP: %x", in_obj, doc_pane));*/
		if (pData->fApplication.fId) {
			TString_Delete(pData->fApplication.fId);
		}    
		slim_handle_unlock(hndl); 
		slim_handle_free(hndl);
		/*appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(in_obj, in_engine_class, &doc_pane);
		/* if the pane is removed not from JS, appmgr will not be accessible, so let's skip unmapping */
		if (appmgr && doc_pane) /* Ugh! it should always be available? */
			TOIPFApplicationManager_SetApplicationUnmapped(appmgr, in_obj, doc_pane);
	}

	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFApplicationPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TApplicationObjectValue* pData = slim_nil;
	slim_handle hndl;
	
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl) {
		TDOMValue_SetUndefined(out_v);
		return slim_true;
	}
	
	switch(in_tokenID)
	{
	case SLIM_TKID_DOM822A_private:
	case SLIM_TKID_DOM822A_privateData:
		{
			TDOMObj obj;
			obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_ApplicationPrivateData, slim_nil, in_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_ATTR_APPLICATION_APPLICATIONPRIVATEDATA);
			TDOMValue_SetObj(out_v, engine_class, obj);
		}	
		break;
	case SLIM_TKID_DOM822A_id:
		{
			TDOMString tmpDomString = slim_nil;
			pData = slim_handle_lock(hndl);
			tmpDomString = DOMString_NewTS((TString)pData->fApplication.fId);
			slim_handle_unlock(hndl); 
			if (!tmpDomString)
			{
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
		}
		break;

	}
	return slim_true;
}

static slim_bool
OIPFApplicationPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	return slim_true;
}

static void
DOMBind_OIPFApplicationClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationClass = 
{
	SLIM_DOM822_IF_Application,
	SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION,	/* fClassID */
	SLIM_T("Application"), /* fClassname */
	11, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFApplicationClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFApplicationPrototype_Get, /* fAttributeGetter */
	OIPFApplicationPrototype_Set, /* fAttributeSetter */
	OIPFApplication_New, /* fConstructor */
	OIPFApplicationObj_Finalize, /* fDestructor */
	OIPFApplicationObj_Creator,  /* fCreator */
	slim_nil,   /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
