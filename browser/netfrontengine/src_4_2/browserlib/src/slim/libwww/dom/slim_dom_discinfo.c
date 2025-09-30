/*
	slim_dom_discinfo.c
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
#include <slim/hbbtv/oipfpeer_download.h>

#include "slim_dom_ext_framework.h"

#ifdef SLIM_CONFIG_USE_HBBTV


enum {
	SLIM_OIPFDISCINFO_FREE,
	SLIM_OIPFDISCINFO_TOTAL,
	SLIM_OIPFDISCINFO_RESERVED
};

slim_bool
OIPFDiscInfo_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_DiscInfo, in_func, in_argv,slim_nil,slim_nil,SLIM_DOMEXT_CREATIONREASON_NEW_DISCINFO);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

void
OIPFDiscInfoObjCreator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
 	slim_char * pId = slim_nil;
 	slim_handle hndl = slim_nil;
 	slim_handle phndl = slim_nil;
 	TDownloadManagerObjectValue * parentData = slim_nil;
 	TDOMObj pparent = slim_nil;
 	TDiscInfoObjectValue * pData = slim_nil;
 	TScriptEngineClass * engine_class = slim_nil;
	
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
	
	parentData = (TDownloadManagerObjectValue*)slim_handle_lock(phndl);
#ifdef STB_PATCHES_218
	instanceId = &parentData->fOipfInstanceID;
#else
	instanceId = parentData->fOipfInstanceID;
#endif
	slim_handle_unlock(phndl);
	
	hndl = slim_handle_zeroalloc(sizeof(TDiscInfoObjectValue));
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		pData->ancestorOipfInstanceID = instanceId;
		slim_handle_unlock(hndl);
	}
	else{
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
}

static void
OIPFDiscInfoObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFDiscInfoPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	switch (in_tokenID)
	{

	case SLIM_TKID_DOM822A_free:
	case SLIM_TKID_DOM822A_total:
	case SLIM_TKID_DOM822A_reserved:
	{
		slim_int di = -1;
		TOIPFDiscInfoProperty discInfo;
		TDiscInfoObjectValue * pData;
		slim_handle hndl = slim_nil;

		hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		pData = (TDiscInfoObjectValue*)slim_handle_lock(hndl);

		discInfo.fPropertyType = (SLIM_OIPFDISCINFO_FREE == in_tokenID )
					   ? DISCINFO_PROPERTY_FREE 
					   : (SLIM_OIPFDISCINFO_TOTAL == in_tokenID)
					   ? DISCINFO_PROPERTY_TOTAL
					   : DISCINFO_PROPERTY_RESERVED;
#ifdef STB_PATCHES_218
		if (SLIM_E_OK == OIPFDownloadManager_GetDiscInfoPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, &discInfo))
#else
			if (SLIM_E_OK == OIPFDownloadManager_GetDiscInfoPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, &discInfo))
#endif
		{
				di = (SLIM_OIPFDISCINFO_FREE == in_tokenID )
					   ? discInfo.fPropertyValue.fFree 
					   : (SLIM_OIPFDISCINFO_TOTAL == in_tokenID)
					   ? discInfo.fPropertyValue.fTotal
					   : discInfo.fPropertyValue.fReserved;
		}
		TDOMValue_SetInt(self, out_v, di);
		slim_handle_unlock(hndl);
	}
	break;

	default: 
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}

static slim_bool
OIPFDiscInfoPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* nothing to do here, because class has no mutable properties */
	return slim_true;
}

static void
DOMBind_OIPFDiscInfoClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDiscInfoClass = 
{
	SLIM_DOM822_IF_DiscInfo,
	SLIM_OBJCLASS_DOM_EXT_OIPF_DISCINFO, /* fClassID */
	SLIM_T("DiscInfo"),	/* fClassName */
	8, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFDiscInfoClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFDiscInfoPrototype_Get, /* fAttributeGetter */
	OIPFDiscInfoPrototype_Set, /* fAttributeSetter */
	OIPFDiscInfo_New, /* fConstructor */
	OIPFDiscInfoObj_Finalize, /* fDestructor */
	OIPFDiscInfoObjCreator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
