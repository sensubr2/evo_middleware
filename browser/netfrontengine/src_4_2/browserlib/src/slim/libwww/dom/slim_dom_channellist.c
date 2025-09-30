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

#include <slim/hbbtv/oipfpeer.h>
#include "oipf_peerwrapper.h"
#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"

#ifdef SLIM_CONFIG_USE_HBBTV


void
OIPFChannelListPrototype_getChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj = slim_nil;
	slim_handle hndl = slim_nil;
	TChannelListObjectValue * pData = slim_nil;
	slim_handle phndl = slim_nil;
	slim_int count = 0;
	slim_char * str_ccid = slim_nil;
	TDOMString peerCcid = slim_nil;
	TString tstr_ccid = slim_nil;
	OIPFString ccidcopy = slim_nil;
	TScriptEngineClass *engine_class = slim_nil;
	
	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 0, &peerCcid)) {
		return;
	}
	
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	pData = (TChannelListObjectValue*)slim_handle_lock(hndl);
	count = pData->fList.fCount;
	slim_handle_unlock(hndl);
	
	str_ccid = TDOMString_Lock(peerCcid);
#ifdef STB_PATCHES_218	
	if (!OIPFChannelList_IsValidChannelPeer(slim_nil, pData->ancestorOipfInstanceID, str_ccid))
#else		
		if (!OIPFChannelList_IsValidChannelPeer(slim_nil, &pData->ancestorOipfInstanceID, str_ccid))
#endif
	{
		TDOMString_Unlock(peerCcid);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	TDOMString_Unlock(peerCcid);
	tstr_ccid = String_NewCS(str_ccid);
	obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_Channel, slim_nil, in_obj, (TString)tstr_ccid, SLIM_DOMEXT_CREATIONREASON_METHOD_CHANNELLIST_GETCHANNEL);
	
	TString_Delete(tstr_ccid);
	if (!obj)
	{
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
}

void
OIPFChannelListPrototype_getChannelByTriplet(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int onid = 0;
	slim_int tsid = 0;
	slim_int sid = 0;
	TDOMObj obj = slim_nil;
	TChannelListObjectValue * pData = slim_nil;
	slim_handle hndl = slim_nil;
	slim_handle phndl = slim_nil;
	slim_int count = 0;
	TString ccid = slim_nil;
	slim_char * str_ccid = slim_nil;
	TScriptEngineClass * engine_class  = slim_nil;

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

	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	pData = (TChannelListObjectValue*) slim_handle_lock((slim_handle) hndl);
	count = pData->fList.fCount;
	slim_handle_unlock(hndl);

#ifdef STB_PATCHES_218	
	if (OIPFChannelList_GetCcIDByTripletPeer(slim_nil, pData->ancestorOipfInstanceID, onid, tsid, sid, (OIPFString*)&ccid) == SLIM_E_OK)
#else		
		if (OIPFChannelList_GetCcIDByTripletPeer(slim_nil, &pData->ancestorOipfInstanceID, onid, tsid, sid, (OIPFString*)&ccid) == SLIM_E_OK)
#endif
	{
		obj = DOMExt_NewProtoInstance(in_engine, SLIM_DOM822_IF_Channel, slim_nil, in_obj, (TString)ccid, SLIM_DOMEXT_CREATIONREASON_METHOD_CHANNELLIST_GETCHANNELBYTRIPLET);
	}

	if (ccid){
		TString_Delete(ccid);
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
	TDOMObj obj	= slim_nil;
	TScriptEngineClass * engine_class = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_ChannelList, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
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
	slim_handle	hndl;  /* slim_handle pointing to TChannelListPData that stores fCount */

	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	SLIM_ASSERT(hndl != slim_nil);

	slim_handle_free(hndl);
	hndl = slim_nil;
	
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFChannelList_NewChannelInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj)
{
	TScriptEngineClass	*engine_class = slim_nil;
	TChannelListObjectValue *pData = slim_nil;
	slim_handle	hndl = slim_nil;
	slim_int count;
	TString ccid = slim_nil;
	slim_bool haveCcid = slim_false;

	engine_class = TScriptEngine_Class(self);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return slim_true; /* TODO: slim_true?, slim_int return with SLIM_E_NOMEM? */
	}

	pData = (TChannelListObjectValue*)slim_handle_lock(hndl);
	count = pData->fList.fCount;
	slim_handle_unlock(hndl);

#ifdef STB_PATCHES_218
	if (SLIM_E_OK == OIPFChannelList_GetCcIDByIndexPeerWrapper(slim_nil, pData->ancestorOipfInstanceID, in_index, (OIPFString*)&ccid))
#else /* STB_PATCHES_218 */
		if (SLIM_E_OK == OIPFChannelList_GetCcIDByIndexPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID, in_index, (OIPFString*)&ccid))
#endif /* STB_PATCHES_218 */
	{
		haveCcid = slim_true;
	}

	if (haveCcid && TString_Length(ccid) > 0 && in_index >= 0 && in_index < count)
	{
		*out_obj = DOMExt_NewProtoInstance(self, SLIM_DOM822_IF_Channel, slim_nil, in_obj, (TString)ccid, SLIM_DOMEXT_CREATIONREASON_INDEXED_CHANNELLIST_CHANNEL);
		if (ccid){
			TString_Delete(ccid);
		}
		return slim_true;
	}

	if (ccid){
		TString_Delete(ccid);
	}

	return slim_false;
}

slim_bool
OIPFChannelListPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);

	switch (in_tokenID)
	{
	case SLIM_TKID_DOM822A_length:
		{
			slim_handle hndl = slim_nil;
			TChannelListObjectValue * pData = slim_nil;
			slim_int count = 0;

			hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
			if (!hndl) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}

			SLIM_ASSERT(hndl != slim_nil);
			pData = (TChannelListObjectValue*)slim_handle_lock(hndl);
			if (pData)
			{
				count = pData->fList.fCount;
			}
			slim_handle_unlock(hndl);
			TDOMValue_SetInt(self, out_v, count);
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
	slim_handle hndl = slim_nil;
	slim_handle phndl = slim_nil;
	TChannelListObjectValue * pData = slim_nil;
	slim_int peerChannelCount = 0;
	slim_int index = 0;
	TDOMObj pparent = slim_nil;
	TChannelConfigObjectValue * parentData = slim_nil;
	slim_int i = 0;
	slim_int j = 0;
	TScriptEngineClass * engine_class  = slim_nil;
	slim_bool bExcept = slim_false;

	engine_class = TScriptEngine_Class(self);
	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)slim_nil);

	pparent = (TDOMObj)in_ctor_ctx;
	if (!pparent) {
		TScriptEngine_SetMemoryError(self);
		return;
	}

	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}

	phndl = TDOMObj_GetObjectValue(engine_class, pparent);
	if (!phndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}

	parentData = (TChannelConfigObjectValue*)slim_handle_lock(phndl);
	slim_handle_unlock(phndl);
	hndl = slim_handle_zeroalloc(sizeof(TChannelListObjectValue));
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return;
	}
	pData = (TChannelListObjectValue*)slim_handle_lock(hndl);
	pData->ancestorOipfInstanceID = parentData->ancestorOipfInstanceID;
#ifdef STB_PATCHES_218
	pData->fList.fCount = OIPFChannelList_GetNumChannelsPeerWrapper(slim_nil, parentData->ancestorOipfInstanceID);
#else /* STB_PATCHES_218 */
	pData->fList.fCount = OIPFChannelList_GetNumChannelsPeerWrapper(slim_nil, &parentData->ancestorOipfInstanceID);
#endif /* STB_PATCHES_218 */

	slim_handle_unlock(hndl);

	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFChannelListClass =
{
	SLIM_DOM822_IF_ChannelList,
	SLIM_OBJCLASS_DOM_EXT_OIPF_CHANNELLIST, /* fClassID */
	SLIM_T("ChannelList"), /* fClassName */
	11, /* fClassNameLen */
	SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFChannelListClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFChannelListPrototype_Get, /* fAttributeGetter */
	OIPFChannelListPrototype_Set, /* fAttributeSetter */
	OIPFChannelList_New, /* fConstructor */
	OIPFChannelListObj_Finalize, /* fDestructor */
	DOMBind_OIPFChannelListClass_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	OIPFChannelList_NewChannelInstance /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */

