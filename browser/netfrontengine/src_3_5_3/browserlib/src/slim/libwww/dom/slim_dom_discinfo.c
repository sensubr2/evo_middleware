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

#ifdef SLIM_CONFIG_USE_HBBTV

#include <slim/hbbtv/oipfpeer.h>
#include <slim/hbbtv/oipfpeer_download.h>

#include "slim_dom_ext_framework.h"

enum {
	SLIM_OIPFDISCINFO_FREE,
	SLIM_OIPFDISCINFO_TOTAL,
	SLIM_OIPFDISCINFO_RESERVED
};

slim_bool
OIPFDiscInfo_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_DISCINFO_SEQID, in_func, in_argv,slim_nil,slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFDiscInfoObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue value;
	TDOMValue_SetUserData(&value, (slim_opaque)0);
	TDOMObj_SetDOMValue(in_engine_class, in_obj, &value);
}

static slim_bool
OIPFDiscInfoPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	switch (in_tokenID)
	{

	case SLIM_OIPFDISCINFO_FREE:
	case SLIM_OIPFDISCINFO_TOTAL:
	case SLIM_OIPFDISCINFO_RESERVED:
	{
		slim_int di = -1;
		TOIPFInstanceID instanceId;
		TOIPFDiscInfoProperty discInfo;
		if (SLIM_E_OK == TDOMExt_GetOIPFInstanceID(self, in_obj, &instanceId)) 
		{
			discInfo.fPropertyType = (SLIM_OIPFDISCINFO_FREE == in_tokenID )
					       ? DISCINFO_PROPERTY_FREE 
					       : (SLIM_OIPFDISCINFO_TOTAL == in_tokenID)
					       ? DISCINFO_PROPERTY_TOTAL
					       : DISCINFO_PROPERTY_RESERVED;
			if (SLIM_E_OK == OIPFDownloadManager_GetDiscInfoPeer(slim_nil,&instanceId,&discInfo))
			{
					di = (SLIM_OIPFDISCINFO_FREE == in_tokenID )
					       ? discInfo.fPropertyValue.fFree 
					       : (SLIM_OIPFDISCINFO_TOTAL == in_tokenID)
					       ? discInfo.fPropertyValue.fTotal
					       : discInfo.fPropertyValue.fReserved;
			}
		}
		TDOMValue_SetInt(out_v, di);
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

SLIM_ROM TDOMExtMethod cDOMExtOIPFDiscInfoMethods[] = {0};

SLIM_ROM TDOMExtAttribute cDOMExtOIPFDiscInfoAttributes[] = {
	/* readonly Integer free */
	{ SLIM_OIPFDISCINFO_FREE,
	SLIM_T("free"),	
	4,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_INT,
	0},
	/* readonly Integer total */
	{ SLIM_OIPFDISCINFO_TOTAL,
	SLIM_T("total"),	
	5,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_INT,
	0},
	/* readonly Integer reserved */
	{ SLIM_OIPFDISCINFO_RESERVED,
	SLIM_T("reserved"),	
	8,
	SLIM_DOMEXT_ATTR_FLAG_READONLY,
	JS_PRM_INT,
	0}
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDiscInfoClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_DISCINFO, /* fClassID */
	SLIM_T("DiscInfo"),	/* fClassName */
	8, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFDiscInfoClass_Init, /* fInitializer */
	cDOMExtOIPFDiscInfoMethods, /* fMethods */
	sizeof(cDOMExtOIPFDiscInfoMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFDiscInfoAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFDiscInfoAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFDiscInfoPrototype_Get, /* fAttributeGetter */
	OIPFDiscInfoPrototype_Set, /* fAttributeSetter */
	OIPFDiscInfo_New, /* fConstructor */
	OIPFDiscInfoObj_Finalize, /* fDestructor */
	slim_nil, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
