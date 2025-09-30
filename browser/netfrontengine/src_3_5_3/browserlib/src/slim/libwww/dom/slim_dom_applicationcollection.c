/*
	slim_dom_applicationcollection.c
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
#include "slim_dom_ext_private.h"
#include <libwww/dom/private/oipf_application_manager_private.h>

enum {
	SLIM_OIPFAPPLICATIONCOLLECTION_LENGTH = 0
};

static void
OIPFApplicationCollectionPrototype_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj	obj = slim_nil;
	slim_int	index = 0;
	TDOMValue	v;
	TApplicationListPData	*pData = slim_nil;
	slim_handle	hndl = slim_nil;
	TOIPFInstanceID	instanceId;
	slim_int	peerApplicationCount = 0;
	TDOMObj	pparent = slim_nil;
	TApplicationListPData	*parentData = slim_nil;
	slim_bool outofrange = slim_false;
	slim_int count = 0;
	slim_handle applicationList = slim_nil;
	TOIPFAppMgr appmgr;
	TBrowserPane *doc_pane;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 0, &index)) {
		return;
	}
	
	TDOMObj_DOMValue(engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	if (!hndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	pData = (TApplicationListPData*)slim_handle_lock(hndl);
	instanceId = pData->oipfInstanceID;
	count = pData->fList.fCount;
	applicationList = (slim_handle)pData->fList.fApplications;
	slim_handle_unlock(hndl);
	
	if ((count <= index) || (index < 0))
	{
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (applicationList)
	{
		TOIPFApplicationID	*papplications = slim_nil;
		TOIPFApplicationID	*papplication = slim_nil;
		TString	applicationid = slim_nil;
		
		papplications = (TOIPFApplicationID*)slim_handle_lock(applicationList);
		papplication = &papplications[index];
		applicationid = papplication->fId;
		slim_handle_unlock(applicationList);
		
		appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(in_obj, in_engine, engine_class, &doc_pane);

		obj = TOIPFApplicationManager_IsApplicationMapped(appmgr, engine_class, doc_pane,TString_Lock(applicationid));
		TString_Unlock(applicationid);
		if (obj == slim_nil)
		{
			obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM_EXT_APPLICATION_SEQID, slim_nil,in_obj,(slim_opaque)applicationid,SLIM_DOMEXT_CREATIONREASON_CREATEAPPLICATION_WITHAPPID);
			if (!obj)
			{
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
		}
	}
	if (obj){
		TScriptEngine_SetReturn_obj(in_engine, obj);
	}
	else{
		TScriptEngine_SetReturn_void(in_engine);
	}
}

void
OIPFApplicationCollectionObjCreator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TDOMValue	value;
	TOIPFInstanceID	instanceId;
	slim_handle	hndl = slim_nil;
	slim_handle	phndl = slim_nil;
	TApplicationListPData	*pData = slim_nil;
	slim_int	peerChannelCount = 0;
	slim_int	index = 0;
	TDOMObj	pparent = slim_nil;
	TApplicationManagerPData	*parentData = slim_nil;
	TOIPFApplicationID	*papplications = slim_nil;
	TOIPFApplicationID	*papplication = slim_nil;
	slim_int	i = 0; 
	slim_bool   bExcept = slim_false;
	int	j = 0;
	TScriptEngineClass	*engine_class = TScriptEngine_Class(self);
	
	pparent = (TDOMObj)in_ctor_ctx;

	/* pparent is OIPFApplicationManager */
	if (SLIM_E_OK != TDOMExt_GetOIPFInstanceID(self, pparent, &instanceId)) {
		return;
	}
	hndl = slim_handle_zeroalloc(sizeof(TApplicationListPData));
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return;
	}

	switch(in_reason)
	{
	case SLIM_DOMEXT_CREATIONREASON_APPLICATIONMANAGER_GETCHILDAPPLICATIONS:
		{
			TOIPFAppMgr appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(pparent, self, engine_class, slim_nil);
			slim_char* sparentappid;
			TString parentappid = slim_nil;
			{
				slim_handle apphndl;
				TApplicationPData* pData = slim_nil;
				TDOMObj appobj = (TDOMObj)in_ctor_param;
				TDOMObj_DOMValue(engine_class, appobj, &value);
				apphndl = (slim_handle)TDOMValue_UserData(&value);	
				if (apphndl)
				{
					pData = slim_handle_lock(apphndl);
					parentappid = pData->fApplication.fId;    
					slim_handle_unlock(apphndl); 
				}

			}
			
			pData = (TApplicationListPData*)slim_handle_lock(hndl);
			pData->oipfInstanceID = instanceId;
			if (parentappid)
			{
				sparentappid = TString_Lock(parentappid);
				pData->fList.fCount = TOIPFApplicationManager_GetNumChildApplicationsForAppIDPeer(appmgr,slim_nil,&instanceId, sparentappid);
				TString_Unlock(parentappid);
			}
			else
			{
				pData->fList.fCount = 0;
			}

			if (pData->fList.fCount > 0)
			{
#ifdef STB_PATCHES_131
				/* for the ST20 compiler */
				pData->fList.fApplications = (slim_handle)slim_handle_zeroalloc((sizeof(TOIPFApplicationID)*pData->fList.fCount));
#else
				pData->fList.fApplications = (TOIPFApplicationID**)slim_handle_zeroalloc((sizeof(TOIPFApplicationID)*pData->fList.fCount));
#endif
				if (!pData->fList.fApplications)
				{
					slim_handle_free(hndl);
					hndl = slim_nil;
					TScriptEngine_SetMemoryError(self);
					return;
				}
				papplications = (TOIPFApplicationID*)slim_handle_lock(pData->fList.fApplications);			
				sparentappid = TString_Lock(parentappid);
				for(i = 0; i < pData->fList.fCount; i++)
				{
					papplication = &papplications[i];
					if(SLIM_E_GENERIC == TOIPFApplicationManager_GetChildApplicationForAppIDByIndexPeer(appmgr, slim_nil, &instanceId, sparentappid, i, (OIPFString*)&(papplication->fId)))
					{
						bExcept = slim_true;
						break;
					}
				}
				TString_Unlock(parentappid);

				slim_handle_unlock(pData->fList.fApplications);
				if (bExcept)
				{
					for (j = 0; j < i; j++)
					{
						papplication = &papplications[j];
						TString_Delete(papplication->fId);
						papplication->fId = slim_nil;
					}
					slim_handle_free(pData->fList.fApplications);
					pData->fList.fApplications = slim_nil;
					slim_handle_free(hndl);
					hndl = slim_nil;
					return;
				}
			}
			else 
			{
				pData->fList.fApplications = slim_nil;
			}
			slim_handle_unlock(hndl);
		}
		break;
	default:
		SLIM_DP(("OIPFApplicationCollectionObjCreator(): Enumeration value not handled by switch"));
		break;
	}
	TDOMValue_SetUserData(&value, (slim_opaque)hndl);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);	
	
	return;
}

slim_bool
OIPFApplicationCollection_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_APPLICATIONCOLLECTION_SEQID, in_func, in_argv,slim_nil,slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);
	
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}

	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFApplicationCollectionObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue v;
	slim_handle	hndl = slim_nil;
	TApplicationListPData	*pData = slim_nil;
	
	TDOMObj_DOMValue(in_engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	SLIM_ASSERT(hndl != slim_nil);
	if (hndl)
	{	
		slim_int	i = 0;
		TOIPFApplicationID	*papplications = slim_nil;
		TOIPFApplicationID	*papplication = slim_nil;
		pData = (TApplicationListPData*)slim_handle_lock(hndl);
		if (pData->fList.fCount)
		{
			papplications = slim_handle_lock(pData->fList.fApplications);			
			for(i = 0; i < pData->fList.fCount; i++)
			{
				papplication = &papplications[i];
				/*papplications could be 0 */
				if (papplications && papplication->fId)
				{
					TString_Delete(papplication->fId);
					papplication->fId = slim_nil;
				}
			}
			slim_handle_unlock(pData->fList.fApplications);			
			slim_handle_free(pData->fList.fApplications);
			pData->fList.fApplications = slim_nil;
		}
		slim_handle_unlock(hndl);
		slim_handle_free(hndl);
		hndl = slim_nil;
	}
}


static slim_bool
OIPFApplicationCollectionObjArrayNotation(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMValue *out_v)
{
	TDOMObj obj = slim_nil;
	TDOMValue v;
	TApplicationListPData *pData = slim_nil;
	slim_handle hndl = slim_nil;
	TOIPFInstanceID instanceId;
	slim_int peerApplicationCount = 0;
	TDOMObj pparent = slim_nil;
	slim_bool outofrange = slim_false;
	slim_int count = 0;
	slim_handle applicationList = slim_nil;
	TOIPFAppMgr appmgr;
	TBrowserPane *doc_pane;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	
	TDOMObj_DOMValue(engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	if (!hndl) {
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}
	
	pData = (TApplicationListPData*)slim_handle_lock(hndl);
	instanceId = pData->oipfInstanceID;
	count = pData->fList.fCount;
	applicationList = (slim_handle)pData->fList.fApplications;
	slim_handle_unlock(hndl);
	if ((count <= in_index) || (in_index < 0))
	{
		TDOMValue_SetUndefined(out_v);
		return slim_true;
	}
	
	if (applicationList)
	{
		TOIPFApplicationID* papplications;
		TOIPFApplicationID* papplication;
		TString applicationid;
		slim_char* s;
		papplications = (TOIPFApplicationID*)slim_handle_lock(applicationList);
		papplication = &papplications[in_index];
		applicationid = papplication->fId;
		slim_handle_unlock(applicationList);
		appmgr = (TOIPFAppMgr)TDOMObj_getApplicationManagerAndBrowserPane(in_obj, self, engine_class, &doc_pane);
		
		s = TString_Lock(applicationid);
		obj = TOIPFApplicationManager_IsApplicationMapped(appmgr, engine_class, doc_pane,s);
		TString_Unlock(applicationid);
		if (obj == slim_nil)
		{
			obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_APPLICATION_SEQID, slim_nil,in_obj,(slim_opaque)applicationid,SLIM_DOMEXT_CREATIONREASON_CREATEAPPLICATION_WITHAPPID);
			if (!obj)
			{
				TScriptEngine_SetMemoryError(self);
				return slim_true;
			}
		}
		SLIM_DP(("Requested app at position %d: %x %s",in_index, obj,s));
	}
	if (obj){
		TDOMValue_SetObj(out_v,engine_class,obj);
	}
	else{
		TDOMValue_SetUndefined(out_v);
	}
	return slim_true;
}

static slim_bool
OIPFApplicationCollectionPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	
	switch (in_tokenID)
	{
	case SLIM_OIPFAPPLICATIONCOLLECTION_LENGTH:
		{
			TDOMValue value;
			slim_handle hndl = slim_nil;
			TApplicationListPData *pData = slim_nil;
			slim_int count = 0;
			
			TDOMObj_DOMValue(engine_class, in_obj, &value);
			hndl = (slim_handle)TDOMValue_UserData(&value);
			if (!hndl) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			
			pData = (TApplicationListPData*)slim_handle_lock(hndl);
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
OIPFApplicationCollectionPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	return slim_true;
}

static void
DOMBind_OIPFApplicationCollectionClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtAttribute cDOMExtOIPFApplicationCollectionAttributes[] = {
	{ SLIM_OIPFAPPLICATIONCOLLECTION_LENGTH,
		SLIM_T("length"),	
		6,
		SLIM_DOMEXT_ATTR_FLAG_READONLY,
		JS_PRM_INT,
		(slim_opaque)0}

};

SLIM_ROM TDOMExtMethod cDOMExtOIPFApplicationCollectionMethods[] = {
	{
		SLIM_T("item"),
		4,
		OIPFApplicationCollectionPrototype_item,
		1
	}
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationCollectionClass = 
{

	SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATIONCOLLECTION,	 /* fClassID */
	SLIM_T("ApplicationCollection"),			/* fClassName */
	23,											 /* fClassNameLen */
	0,											  /* fClassType */
	{ 0 },											  /* fMIMETypeList */
	slim_nil,									  /* fPluginRegistrar */
	DOMBind_OIPFApplicationCollectionClass_Init,	/* fInitializer */
	cDOMExtOIPFApplicationCollectionMethods,		/* fMethods */
	sizeof(cDOMExtOIPFApplicationCollectionMethods)/sizeof(TDOMExtMethod),	/* fMethodsCount */
	cDOMExtOIPFApplicationCollectionAttributes,	/* fAttributes */	
	sizeof(cDOMExtOIPFApplicationCollectionAttributes)/sizeof(TDOMExtAttribute),/* fAttributesCount */
	OIPFApplicationCollectionPrototype_Get,		   /* fAttributesGetter */
	OIPFApplicationCollectionPrototype_Set,		  /* fAttributesSetter */
	OIPFApplicationCollection_New,					 /* fConstructor */
	OIPFApplicationCollectionObj_Finalize,			/* fDestructor */
	OIPFApplicationCollectionObjCreator,	/* fCreator */
	OIPFApplicationCollectionObjArrayNotation, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /*SLIM_CONFIG_USE_HBBTV*/

