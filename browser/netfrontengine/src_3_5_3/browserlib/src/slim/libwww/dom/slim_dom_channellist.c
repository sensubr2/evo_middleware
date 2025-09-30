/*
	slim_dom_channellist.c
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




enum {
	SLIM_OIPFChannelList_CHANNEL,
	SLIM_OIPFChannelList_LENGTH
};

slim_int
TDOMObj_GetPluginInstance(TScriptEngine in_engine, TDOMObj self, TNSPlugin **out_plugin, slim_pix *out_pix);

static slim_bool
OIPFChannelList_GetOIPFInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID* out_instanceID) {
	
	if (SLIM_E_OK != TDOMExt_GetOIPFInstanceID(in_engine, in_obj, out_instanceID)) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	}
	return slim_true;
}

static void
OIPFChannelListPrototype_getChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue			v;
	TOIPFInstanceID		instanceId;
	TDOMObj				obj = slim_nil;
	slim_handle			hndl = slim_nil;
	TChannelListPData	* pData = slim_nil;
	slim_handle			phndl = slim_nil;
	slim_int			count = 0;
	slim_char			* str_ccid = slim_nil;
	TString tstr_ccid = slim_nil;
	OIPFString			ccidcopy = slim_nil;
	TScriptEngineClass	*engine_class = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_TString(in_engine, in_argv, slim_true, 0, &tstr_ccid)) {
		return;
	}

	TDOMObj_DOMValue(engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	if (!hndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	pData = (TChannelListPData*)slim_handle_lock(hndl);
	instanceId = pData->oipfInstanceID;
	count = pData->fList.fCount;
	slim_handle_unlock(hndl);

	str_ccid = TString_Lock(tstr_ccid);
	if (!OIPFChannelList_IsValidChannelPeer(slim_nil, &instanceId, str_ccid))
	{
		TString_Unlock(tstr_ccid);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	TString_Unlock(tstr_ccid);
	obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM_EXT_CHANNEL_SEQID, slim_nil, in_obj, (slim_opaque)tstr_ccid, SLIM_DOMEXT_CREATIONREASON_NONE);
	TString_Delete(tstr_ccid);
	if (!obj)
	{
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine,obj);
}

static void
OIPFChannelListPrototype_getChannelByTriplet(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue			v;
	TOIPFInstanceID instanceId;
	slim_int			onid = 0;
	slim_int			tsid = 0;
	slim_int			sid = 0;
	TDOMObj				obj = slim_nil;
	TChannelListPData	* pData = slim_nil;
	slim_handle			hndl = slim_nil;
	slim_handle			phndl = slim_nil;
	slim_int			count = 0;
	TString				ccid = slim_nil;
	slim_char			* str_ccid = slim_nil;
	TScriptEngineClass	* engine_class  = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 3)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 0, &onid)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 1, &tsid)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 2, &sid)) {
		return;
	}

	TDOMObj_DOMValue(engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	pData = (TChannelListPData*)slim_handle_lock(hndl);
	instanceId = pData->oipfInstanceID;
	count = pData->fList.fCount;
	slim_handle_unlock(hndl);
	
	if (OIPFChannelList_GetCcIDByTripletPeer(slim_nil, &instanceId, onid, tsid, sid, (OIPFString*)&ccid) == SLIM_E_OK)
	{
		obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM_EXT_CHANNEL_SEQID, slim_nil, in_obj, (slim_opaque)ccid, SLIM_DOMEXT_CREATIONREASON_NONE);	
	}

	if (obj){
		TScriptEngine_SetReturn_obj(in_engine,obj);
	}
	else{
		TScriptEngine_SetReturn_null(in_engine);
	}
}



slim_bool
OIPFChannelList_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj					obj	= slim_nil;
	TScriptEngineClass		* engine_class = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_CHANNELLIST_SEQID, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFChannelListObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue	v;
	slim_handle	hndl;  /* slim_handle pointing to TChannelListPData that stores fCount */

	TDOMObj_DOMValue(in_engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	SLIM_ASSERT(hndl != slim_nil);
	
	slim_handle_free(hndl);
	hndl = slim_nil;
}

static slim_bool
OIPFChannelList_NewChannelInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj)
{
	TScriptEngineClass	*engine_class = slim_nil;
	TChannelListPData *pData = slim_nil;
	TDOMValue v;
	slim_handle	hndl = slim_nil;
	slim_int count;
	TString ccid;
	slim_bool haveCcid = slim_false;
	TOIPFInstanceID instanceId;

	engine_class = TScriptEngine_Class(self);
	TDOMObj_DOMValue(engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return slim_true; /* TODO: slim_true?, slim_int return with SLIM_E_NOMEM? */
	}

	pData = (TChannelListPData*)slim_handle_lock(hndl);
	count = pData->fList.fCount;
	instanceId = pData->oipfInstanceID;
	slim_handle_unlock(hndl);

	if (SLIM_E_OK == OIPFChannelList_GetCcIDByIndexPeer(slim_nil, &instanceId, in_index, (OIPFString*)&ccid))
	{
		haveCcid = slim_true;
	}

	if (haveCcid && TString_Length(ccid) > 0 && in_index >= 0 && in_index < count)
	{
		*out_obj = DOMExt_NewProtoInstance(self, SLIM_DOM_EXT_CHANNEL_SEQID, slim_nil, in_obj, (slim_opaque)ccid, SLIM_DOMEXT_CREATIONREASON_NONE);
		return slim_true;
	}

	return slim_false;
}

static slim_bool
OIPFChannelListPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	switch (in_tokenID)
	{
	case SLIM_OIPFChannelList_LENGTH:
		{
			TDOMValue				v;
			slim_handle				hndl = slim_nil;
			TChannelListPData		* pData = slim_nil;
			slim_int				count = 0;
			
			TDOMObj_DOMValue(engine_class, in_obj, &v);
			hndl = (slim_handle)TDOMValue_UserData(&v);
			if (!hndl) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			
			SLIM_ASSERT(hndl != slim_nil);
			pData = (TChannelListPData*)slim_handle_lock(hndl);
			if (pData)
			{
				count = pData->fList.fCount;
			}
			slim_handle_unlock(hndl);
			TDOMValue_SetInt(out_v, count);
		}
		break;
	}
	return slim_true;
}

static slim_bool
OIPFChannelListPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	/* empty, 'cause class has no mutable properties */
	return slim_true;
}

static void
DOMBind_OIPFChannelListClass_Init(TDOMObjClass *in_class)
{
}

static void
DOMBind_OIPFChannelListClass_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TDOMValue				v;
	TOIPFInstanceID			instanceId;
	slim_handle				hndl = slim_nil;
	slim_handle				phndl = slim_nil;
	TChannelListPData		* pData = slim_nil;
	slim_int				peerChannelCount = 0;
	slim_int				index = 0;
	TDOMObj					pparent = slim_nil;
	TChannelConfigPData		* parentData = slim_nil;
	slim_int				i = 0; 
	slim_int j = 0;
	TScriptEngineClass		* engine_class  = slim_nil;
	slim_bool bExcept = slim_false;

	engine_class = TScriptEngine_Class(self);

	TDOMValue_SetUserData(&v, (slim_opaque)0);
	TDOMObj_SetDOMValue(engine_class, in_obj, &v);	
	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	
	pparent = (TDOMObj)in_ctor_ctx;
	
	TDOMObj_DOMValue(engine_class, pparent, &v);
	phndl = (slim_handle)TDOMValue_UserData(&v);
	if (!phndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	parentData = (TChannelConfigPData*)slim_handle_lock(phndl);
	instanceId = parentData->oipfInstanceID;
	slim_handle_unlock(phndl);
	hndl = slim_handle_zeroalloc(sizeof(TChannelListPData));
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return;
	}
	pData = (TChannelListPData*)slim_handle_lock(hndl);
	pData->oipfInstanceID = instanceId;
	pData->fList.fCount = OIPFChannelList_GetNumChannelsPeer(slim_nil,&instanceId);

	slim_handle_unlock(hndl);
	TDOMValue_SetUserData(&v, (slim_opaque)hndl);
	TDOMObj_SetDOMValue(engine_class, in_obj, &v);	
}

TJSObject
JSSomeChannelListObject_New(TJSThread in_thread, TJSObject in_context_object, slim_int in_state)
{
	return slim_nil;
}

SLIM_PRIVATE SLIM_ROM TJSDelayObject cSlim_JSDelayObject_Some =
{
	JSDelayObject_New,	/* fDelayNewProc */
	JSSomeChannelListObject_New	/* fObjNew */
};

SLIM_ROM TDOMExtAttribute cDOMExtOIPFChannelListAttributes[] = {
 	{ SLIM_OIPFChannelList_LENGTH,
 	SLIM_T("length"),	
 	6,
 	SLIM_DOMEXT_ATTR_FLAG_READONLY,
 	JS_PRM_INT,
 	0}
};

SLIM_ROM TDOMExtMethod cDOMExtOIPFChannelListMethods[] = {
	{ SLIM_T("getChannel"), 10, OIPFChannelListPrototype_getChannel, 1},
	{ SLIM_T("getChannelByTriplet"), 19, OIPFChannelListPrototype_getChannelByTriplet, 3}
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFChannelListClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_CHANNELLIST, /* fClassID */
	SLIM_T("ChannelList"), /* fClassName */
	11, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFChannelListClass_Init, /* fInitializer */
	cDOMExtOIPFChannelListMethods, /* fMethods */
	sizeof(cDOMExtOIPFChannelListMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFChannelListAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFChannelListAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFChannelListPrototype_Get, /* fAttributeGetter */
	OIPFChannelListPrototype_Set, /* fAttributeSetter */
	OIPFChannelList_New, /* fConstructor */
	OIPFChannelListObj_Finalize, /* fDestructor */
	DOMBind_OIPFChannelListClass_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	OIPFChannelList_NewChannelInstance /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */

