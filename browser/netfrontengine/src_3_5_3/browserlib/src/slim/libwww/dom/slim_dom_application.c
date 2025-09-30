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
enum {
	SLIM_OIPFAPPLICATION_APPLICATIONPRIVATEDATA = 0,
	SLIM_OIPFAPPLICATION_PROPERTY1, 
	SLIM_OIPFAPPLICATION_PROPERTY2, 
	SLIM_OIPFAPPLICATION_PROPERTY_DATE,
	SLIM_OIPFAPPLICATION_PROPERTY_VISIBLE,
	SLIM_OIPFAPPLICATION_PROPERTY_ACTIVE,
	SLIM_OIPFAPPLICATION_PROPERTY_ISPRIMARYRECEIVER,
	SLIM_OIPFAPPLICATION_PROPERTY_WINDOW,
	SLIM_OIPFAPPLICATION_PROPERTY_URI,
	SLIM_OIPFAPPLICATION_PROPERTY_ID,
	SLIM_OIPFAPPLICATION_PROPERTY_ONAPPLICATIONACTIVATED,
	SLIM_OIPFAPPLICATION_PROPERTY_ONAPPLICATIONDEACTIVATED,
	SLIM_OIPFAPPLICATION_PROPERTY_ONAPPLICATIONSHOWN,
	SLIM_OIPFAPPLICATION_PROPERTY_ONAPPLICATIONHIDDEN,
	SLIM_OIPFAPPLICATION_PROPERTY_ONAPPLICATIONDESTROYREQUEST,
	SLIM_OIPFAPPLICATION_CONSTANT1	
};

static void
OIPFApplicationPrototype_createApplication(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue value;
	TApplicationPData* pData = slim_nil;
	slim_handle hndl;
	TString appid;
	TString newappid;
	TOIPFAppMgr appmgr;
	TOIPFInstanceID instanceId;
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
		TScriptEngine_SetSyntaxError(in_engine);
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
		urldomstring = TDOMValue_GetDOMString(&value);
		TDOMArgs_GetItem(in_argv,1,&value);
		child = TDOMValue_GetBool(&value);	
	}
	
	if (typeerror)
	{
		TScriptEngine_SetTypeError(in_engine);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	
	TDOMObj_DOMValue(engine_class, in_obj, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		appid = (TString)pData->fApplication.fId;    
		instanceId = pData->oipfInstanceID;
		slim_handle_unlock(hndl); 
		appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(in_obj, in_engine, engine_class, slim_nil);
		url = TDOMString_Lock(urldomstring);
		ret = TOIPFApplication_CreateApp(appmgr,slim_nil,&instanceId,appid,url,child,&newappid);
		TDOMString_Unlock(urldomstring);
		if (ret == SLIM_E_OK)
		{
			retobj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM_EXT_APPLICATION_SEQID, slim_nil,in_obj, (slim_opaque)newappid, SLIM_DOMEXT_CREATIONREASON_CREATEAPPLICATION_WITHAPPID);
		}
		if (retobj)
		{
			TScriptEngine_SetReturn_obj(in_engine,retobj);
			return;
		}
	}
	TScriptEngine_SetReturn_null(in_engine);
}

static void
OIPFApplicationPrototype_destroyApplication(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue value;
	TApplicationPData* pData = slim_nil;
	slim_handle hndl;
	TString appid;
	TOIPFInstanceID instanceId;
	TBrowserPane* pane;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TOIPFAppMgr appmgr;
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}
	
	TDOMObj_DOMValue(engine_class, in_obj, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		appid = pData->fApplication.fId;    
		instanceId = pData->oipfInstanceID;
		slim_handle_unlock(hndl); 
		appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(in_obj, in_engine, engine_class, &pane);
		TOIPFApplication_Destroy(appmgr,slim_nil,&instanceId,appid,pane);
	}
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFApplicationPrototype_show(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue value;
	TApplicationPData* pData = slim_nil;
	slim_handle hndl;
	TString appid;
	TOIPFInstanceID instanceId;
	TOIPFAppMgr appmgr;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}
	
	TDOMObj_DOMValue(engine_class, in_obj, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		appid = pData->fApplication.fId;    
		instanceId = pData->oipfInstanceID;
		slim_handle_unlock(hndl); 
		appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(in_obj, in_engine, engine_class, slim_nil);
		TOIPFApplication_Show(appmgr,slim_nil,&instanceId,appid);
	}
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFApplicationPrototype_hide(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue value;
	TApplicationPData* pData = slim_nil;
	slim_handle hndl;
	TString appid;
	TOIPFInstanceID instanceId;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TOIPFAppMgr appmgr;	
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0)) {
		return;
	}

	TDOMObj_DOMValue(engine_class, in_obj, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		appid = pData->fApplication.fId;    
		instanceId = pData->oipfInstanceID;
		slim_handle_unlock(hndl); 
		appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(in_obj, in_engine, engine_class, slim_nil);
		TOIPFApplication_Hide(appmgr,slim_nil,&instanceId,appid);
	}
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFApplicationPrototype_gc(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFApplicationPrototype_activateInput(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFApplicationPrototype_deactivateInput(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}

slim_bool
OIPFApplication_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_APPLICATION_SEQID, in_func, in_argv,slim_nil,slim_nil,SLIM_DOMEXT_CREATIONREASON_NEW);
	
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
	TDOMValue value;
	slim_char* pId = slim_nil;
	slim_handle hndl;
	slim_handle phndl;
	TOIPFInstanceID instanceId;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TApplicationListPData* parentData;
	TApplicationManagerPData* parentDataAppMgr = slim_nil;
	TDOMObj pparent = slim_nil;
	TApplicationPData* pData;
	TBrowserPane* bp;
	TOIPFAppMgr appmgr;

	TDOMValue_SetUserData(&value, (slim_opaque)0);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);	
	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	pparent = (TDOMObj)in_ctor_ctx;
	appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(pparent, self, engine_class, &bp);
	

	if (in_reason == SLIM_DOMEXT_CREATIONREASON_CREATEAPPLICATION_WITHAPPID)
	{
		TDOMObj_DOMValue(engine_class, pparent, &value);
		phndl = (slim_handle)TDOMValue_UserData(&value);
		if (!phndl) {
			TScriptEngine_SetMemoryError(self);
			return;
		}
		parentData = (TApplicationListPData*)slim_handle_lock(phndl);
		instanceId = parentData->oipfInstanceID;
		slim_handle_unlock(phndl);
	}
	else
	{
		slim_int err;
		err = TDOMExt_GetPluginDataFromDomObj(self, pparent, (slim_opaque*)&parentDataAppMgr);
		if (err == SLIM_E_WOULDBLOCK) {
			return;
		}
/*		parentDataAppMgr = (TApplicationManagerPData*)slim_handle_lock(phndl);
		instanceId = parentDataAppMgr->oipfInstanceID;
		slim_handle_unlock(phndl);*/
		instanceId = parentDataAppMgr->oipfInstanceID;
	}

	hndl = slim_handle_zeroalloc(sizeof(TApplicationPData));
	if (!hndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	} else {
		slim_char* sappid;
		slim_pix apppix;
		pData = slim_handle_lock(hndl);
		pData->oipfInstanceID = instanceId;
		pData->fAppMgr = appmgr;
		pData->fPane = bp;
		if (in_reason == SLIM_DOMEXT_CREATIONREASON_CREATEAPPLICATION_WITHAPPID)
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
		slim_handle_unlock(hndl);
		TOIPFApplicationManager_SetApplicationMapped(appmgr, in_obj, bp, apppix);
	}
	
	TDOMValue_SetUserData(&value, (slim_opaque)hndl);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);	
	
}

static void
OIPFApplicationObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue value;
	TApplicationPData* pData = slim_nil;
	slim_handle hndl;
	TOIPFAppMgr appmgr;
	TBrowserPane* doc_pane;	
	
	TDOMObj_DOMValue(in_engine_class, in_obj, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
/*		SLIM_DP(("OIPFApplicationObj_Finalize: %x, BP: %x", in_obj, doc_pane));*/
		if (pData->fApplication.fId) {
			TString_Delete(pData->fApplication.fId);
		}    
		appmgr = pData->fAppMgr;
		doc_pane = pData->fPane;
		slim_handle_unlock(hndl); 
		slim_handle_free(hndl);
		/* if the pane is removed not from JS, appmgr will not be accessible, so let's skip unmapping */
		if (appmgr && doc_pane) /* Ugh! it should always be available? */
			TOIPFApplicationManager_SetApplicationUnmapped(appmgr, in_obj, doc_pane);
	}
}

static slim_bool
OIPFApplicationPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TDOMValue value;
	TApplicationPData* pData = slim_nil;
	slim_handle hndl;

	
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TDOMObj_DOMValue(engine_class, in_obj, &value);
	hndl = (slim_handle)TDOMValue_UserData(&value);
	if (!hndl) {
		TDOMValue_SetUndefined(out_v);
		return slim_true;
	}
	
	switch(in_tokenID)
	{
	case SLIM_OIPFAPPLICATION_APPLICATIONPRIVATEDATA:
		{
			TDOMObj obj;
			obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_APPLICATIONPRIVATEDATA_SEQID, slim_nil,in_obj,slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);
			TDOMValue_SetObj(out_v,engine_class, obj);
		}	
		break;
	case SLIM_OIPFAPPLICATION_PROPERTY_ID:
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
			TDOMValue_SetNewDOMString(out_v, tmpDomString);
		}
		break;
	default:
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

SLIM_ROM TDOMExtAttribute cDOMExtOIPFApplicationAttributes[] = {
	{
		SLIM_OIPFAPPLICATION_APPLICATIONPRIVATEDATA,
		SLIM_T("private"),	
		7,
		SLIM_DOMEXT_ATTR_FLAG_READONLY,
		JS_PRM_OBJECT,
		0
	},
	{ SLIM_OIPFAPPLICATION_APPLICATIONPRIVATEDATA, SLIM_T("privateData"), 11,
		SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_OBJECT, 0
	},
	{ 
		SLIM_OIPFAPPLICATION_PROPERTY_DATE,
		SLIM_T("datetime"),	
		8,
		0,
		JS_PRM_TIME,
		0
	},
	{ 
		SLIM_OIPFAPPLICATION_PROPERTY_VISIBLE,
		SLIM_T("visible"),	
		7,
		SLIM_DOMEXT_ATTR_FLAG_READONLY,
		JS_PRM_BOOL,
		0
	},
	{ 
		SLIM_OIPFAPPLICATION_PROPERTY_ACTIVE,
		SLIM_T("active"),	
		6,
		SLIM_DOMEXT_ATTR_FLAG_READONLY,
		JS_PRM_BOOL,
		0
	},
	{ 
		SLIM_OIPFAPPLICATION_PROPERTY_ISPRIMARYRECEIVER,
		SLIM_T("isPrimaryReceiver"),	
		17,
		SLIM_DOMEXT_ATTR_FLAG_READONLY,
		JS_PRM_BOOL,
		0
	},
	{ 
		SLIM_OIPFAPPLICATION_PROPERTY_WINDOW,
		SLIM_T("window"),	
		6,
		SLIM_DOMEXT_ATTR_FLAG_READONLY,
		JS_PRM_OBJECT,
		0
	},
	{ 
		SLIM_OIPFAPPLICATION_PROPERTY_URI,
		SLIM_T("uri"),	
		3,
		0,
		JS_PRM_STRING,
		0
	},
	{ 
		SLIM_OIPFAPPLICATION_PROPERTY_ID, /* Ugh! for debugging purposes only */
		SLIM_T("__id"),	
		4,
		SLIM_DOMEXT_ATTR_FLAG_READONLY,
		JS_PRM_STRING,
		0
	}

};

SLIM_ROM TDOMExtMethod cDOMExtOIPFApplicationMethods[] = {
	{ SLIM_T("createApplication"),
	17,
	OIPFApplicationPrototype_createApplication,
	2},
	{ SLIM_T("destroyApplication"),
	18,
	OIPFApplicationPrototype_destroyApplication,
	0},
	{ SLIM_T("show"),
	4,
	OIPFApplicationPrototype_show,
	0},
	{ SLIM_T("hide"),
	4,
	OIPFApplicationPrototype_hide,
	0}/*,
	{
	SLIM_T("gc"),
	2,
	OIPFApplicationPrototype_gc,
	0,
	},
	{
	SLIM_T("activateInput"),
	13,
	OIPFApplicationPrototype_activateInput,
	1,
	},
	{
	SLIM_T("deactivateInput"),
	15,
	OIPFApplicationPrototype_deactivateInput,
	1,
	},*/
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION,	/* fClassID */
	SLIM_T("Application"), /* fClassname */
	11, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFApplicationClass_Init, /* fInitializer */
	cDOMExtOIPFApplicationMethods, /* fMethods */
	sizeof(cDOMExtOIPFApplicationMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFApplicationAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFApplicationAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFApplicationPrototype_Get, /* fAttributeGetter */
	OIPFApplicationPrototype_Set, /* fAttributeSetter */
	OIPFApplication_New, /* fConstructor */
	OIPFApplicationObj_Finalize, /* fDestructor */
	OIPFApplicationObj_Creator,  /* fCreator */
	slim_nil,   /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
