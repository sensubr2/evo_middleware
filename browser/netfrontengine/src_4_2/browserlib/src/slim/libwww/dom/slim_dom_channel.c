/*
	slim_dom_channel.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#include <slim/private/token/dom822const.h>
#include <slim/hbbtv/oipfpeer.h>
#include "oipf_peerwrapper.h"

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"
#include <slim/private/token/dom822const.h>

#ifdef SLIM_CONFIG_USE_HBBTV

slim_bool
OIPFChannel_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue v;
	TDOMObj obj = slim_nil;
	TScriptEngineClass * engine_class = slim_nil;
	
	engine_class = TScriptEngine_Class(in_engine);
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_Channel, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
	if(!obj){
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}
	TDOMValue_SetObj(&v,engine_class,obj);
	TScriptEngine_SetReturn_value(in_engine, &v);
	return slim_true;
}

static void
OIPFChannelObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	slim_char * pId = slim_nil;
	slim_handle hndl = slim_nil;
	slim_handle phndl = slim_nil;
	TChannelListObjectValue * parentData = slim_nil;
	TDOMObj pparent = slim_nil;
	TChannelObjectValue * pData = slim_nil;
	TScriptEngineClass * engine_class = slim_nil;
	TExternChannel *ext = slim_nil;
	TString ccidcopy = slim_nil;

	engine_class = TScriptEngine_Class(self);

	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)slim_nil);

	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}

	if (!in_ctor_ctx) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	pparent = (TDOMObj)in_ctor_ctx;
	phndl = TDOMObj_GetObjectValue(engine_class, pparent);
	if (!phndl) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	
	/* this creation reason is used for event generation from the middleware
	 * in which case we receive TOIPFInstanceID and ccid in one struct */
	if ((in_reason == SLIM_DOMEXT_CREATIONREASON_EVENT_CHANNELCHANGESUCCEEDED) ||
		(in_reason == SLIM_DOMEXT_CREATIONREASON_EVENT_CHANNELCHANGEERROR))
	{
		ext = (TExternChannel*)in_ctor_param;
		instanceId = ext->fInstanceId;	
		ccidcopy = String_NewTS(ext->ccid);
	} else if (in_reason == SLIM_DOMEXT_CREATIONREASON_ATTR_VIDEOBROADCAST_CURRENTCHANNEL) {
		TVideoBroadcastObjectValue * parent = (TVideoBroadcastObjectValue*)slim_handle_lock(phndl);
#ifdef STB_PATCHES_218
		instanceId = &parent->fOipfInstanceID;
#else
		instanceId = parent->fOipfInstanceID;
#endif
		slim_handle_unlock(phndl);
	} else if (in_reason == SLIM_DOMEXT_CREATIONREASON_ATTR_APPLICATIONPRIVATEDATA_CURRENTCHANNEL) {
		TApplicationPrivateDataObjectValue * parent = (TApplicationPrivateDataObjectValue*)slim_handle_lock(phndl);
		instanceId = parent->ancestorOipfInstanceID;
		slim_handle_unlock(phndl);
	} else {
		if (!pparent) {
			TScriptEngine_SetError(self);
			TScriptEngine_SetReturn_void(self);
			return;
		}	

		parentData = (TChannelListObjectValue*)slim_handle_lock(phndl);
		instanceId = parentData->ancestorOipfInstanceID;
		slim_handle_unlock(phndl);
	}
	hndl = slim_handle_zeroalloc(sizeof(TChannelObjectValue));
	if (hndl)
	{
		
		pData = slim_handle_lock(hndl);

		pData->ancestorOipfInstanceID = instanceId;
		if ((in_reason != SLIM_DOMEXT_CREATIONREASON_EVENT_CHANNELCHANGEERROR) &&
			(in_reason != SLIM_DOMEXT_CREATIONREASON_EVENT_CHANNELCHANGESUCCEEDED))
			ccidcopy = String_NewTS((TString)in_ctor_param);
		if (!ccidcopy)
		{
			slim_handle_unlock(hndl);
			slim_handle_free(hndl);

			TScriptEngine_SetMemoryError(self);
			return ;
		}
		pData->fChannel.fCcid = (OIPFString)ccidcopy;
		slim_handle_unlock(hndl);
	}
	else{
		TScriptEngine_SetMemoryError(self);
		return;
	}

	TDOMObj_SetObjectValue(engine_class, in_obj, hndl);
}

static void
OIPFChannelObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TChannelObjectValue *pData = slim_nil;
	slim_handle hndl = slim_nil;

	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	SLIM_ASSERT(hndl != slim_nil);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		if (pData->fChannel.fCcid) {
			if (TString_Length((TString)pData->fChannel.fCcid) > 0) {
				slim_char * id;
				id = TString_Lock(pData->fChannel.fCcid);
#ifdef STB_PATCHES_218
				Oipf_DiscardOipfObjectByIDPeer(slim_nil, pData->ancestorOipfInstanceID, id);
#else
				Oipf_DiscardOipfObjectByIDPeer(slim_nil, &pData->ancestorOipfInstanceID, id);
#endif
				TString_Unlock(pData->fChannel.fCcid);
			}
			TString_Delete(pData->fChannel.fCcid);
			pData->fChannel.fCcid = slim_nil;
 		}    
		slim_handle_unlock(hndl); 
		slim_handle_free(hndl);
	}
	
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFChannelPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
#ifdef STB_PATCHES_218
	TOIPFInstanceID *instanceId;
#else
	TOIPFInstanceID instanceId;
#endif
	TOIPFChannelProperty	property;
	slim_handle				hndl = slim_nil;
	TChannelObjectValue*	pData = slim_nil;
	/* bugfix: default status has to be SLIM_E_OK */
	slim_int				propertygetstatus = SLIM_E_OK;
	slim_char				* strProperty = slim_nil;
	TScriptEngineClass		*engine_class = slim_nil;
	
	engine_class = TScriptEngine_Class(self);
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}

	pData = slim_handle_lock(hndl);
	instanceId = pData->ancestorOipfInstanceID;
	if (pData->fChannel.fCcid)
	{
		strProperty = TString_Lock(pData->fChannel.fCcid);
		TString_Unlock(pData->fChannel.fCcid);
	}
	else
	{
		TScriptEngine_ThrowException(self, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return slim_false;
	}

	switch (in_tokenID)
	{
	case SLIM_TKID_DOM822A_channelType:
		property.fPropertyType = CHANNEL_PROPERTY_CHANNELTYPE;
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeerWrapper(slim_nil, instanceId, strProperty, &property);
#else
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeerWrapper(slim_nil, &instanceId, strProperty, &property);
#endif
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(self, out_v,property.fPropertyValue.fChannelType);
		break;
	case SLIM_TKID_DOM822A_ccid:
		{
			TDOMString tmpDomString = slim_nil;
			tmpDomString = DOMString_NewTS((TString)pData->fChannel.fCcid);
			if (!tmpDomString)
			{
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
		}
		break;
	case SLIM_TKID_DOM822A_onid:
		property.fPropertyType = CHANNEL_PROPERTY_ONID;
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
#endif
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(self, out_v,property.fPropertyValue.fOnId);
		break;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	case SLIM_TKID_DOM822A_nid:
		property.fPropertyType = CHANNEL_PROPERTY_NID;
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
#endif
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(self, out_v,property.fPropertyValue.fNid);
		break;
#endif
	case SLIM_TKID_DOM822A_tsid:
		property.fPropertyType = CHANNEL_PROPERTY_TSID;
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
#endif
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(self, out_v,property.fPropertyValue.fTsid);
		break;

	case SLIM_TKID_DOM822A_sid:
		property.fPropertyType = CHANNEL_PROPERTY_SID;
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
#endif
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(self, out_v,property.fPropertyValue.fSid);
		break;
	case SLIM_TKID_DOM822A_name:
		property.fPropertyType = CHANNEL_PROPERTY_NAME;
		strProperty = TString_Lock(pData->fChannel.fCcid);
#ifdef STB_PATCHES_218
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
#endif
		TString_Unlock(pData->fChannel.fCcid);
		if (propertygetstatus == SLIM_E_OK)
		{
			TDOMString tmpDomString;
			tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fName);
			if (!tmpDomString)
			{
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			TString_Delete((TString)property.fPropertyValue.fName);
			TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
		}
		break;
	case SLIM_TKID_DOM822A_dsd:
		{
			property.fPropertyType = CHANNEL_PROPERTY_DSD;
#ifdef STB_PATCHES_218
			propertygetstatus = OIPFChannel_GetPropertyForCCIDPeerWrapper(slim_nil,instanceId,strProperty, &property);
#else
			propertygetstatus = OIPFChannel_GetPropertyForCCIDPeerWrapper(slim_nil,&instanceId,strProperty, &property);
#endif
			if (propertygetstatus == SLIM_E_OK)
			{
				TDOMString tmpDomString;
				tmpDomString = DOMString_NewTS((TString)property.fPropertyValue.fDsd);
				if (!tmpDomString)
				{
					TScriptEngine_SetMemoryError(self);
					return slim_false;
				}
				TString_Delete((TString)property.fPropertyValue.fDsd);
				TDOMValue_SetNewDOMString(self, out_v, tmpDomString);
			}
		}
		break;
	case SLIM_TKID_DOM822A_TYPE_OTHER:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_TYPE_OTHER);
		break;
	case SLIM_TKID_DOM822A_TYPE_RADIO:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_TYPE_RADIO);
		break;
	case SLIM_TKID_DOM822A_TYPE_TV:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_TYPE_TV);
		break;
	case SLIM_TKID_DOM822A_ID_ANALOG:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_ID_ANALOG);
		break;
	case SLIM_TKID_DOM822A_ID_ATSC_T:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_ID_ATSC_T);
		break;
	case SLIM_TKID_DOM822A_ID_DVB_C:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_ID_DVB_C);
		break;
	case SLIM_TKID_DOM822A_ID_DVB_C2:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_ID_DVB_C2);
		break;
	case SLIM_TKID_DOM822A_ID_DVB_S:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_ID_DVB_S);
		break;
	case SLIM_TKID_DOM822A_ID_DVB_S2:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_ID_DVB_S2);
		break;
	case SLIM_TKID_DOM822A_ID_DVB_SI_DIRECT:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_ID_DVB_SI_DIRECT);
		break;
	case SLIM_TKID_DOM822A_ID_DVB_T:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_ID_DVB_T);
		break;
	case SLIM_TKID_DOM822A_ID_DVB_T2:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_ID_DVB_T2);
		break;
	case SLIM_TKID_DOM822A_ID_IPTV_SDS:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_ID_IPTV_SDS);
		break;
	case SLIM_TKID_DOM822A_ID_IPTV_URI:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_ID_IPTV_URI);
		break;
	case SLIM_TKID_DOM822A_ID_ISDB_C:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_ID_ISDB_C);
		break;
	case SLIM_TKID_DOM822A_ID_ISDB_S:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_ID_ISDB_S);
		break;
	case SLIM_TKID_DOM822A_ID_ISDB_T:
		TDOMValue_SetInt(self, out_v, SLIM_DOM822_C_Channel_ID_ISDB_T);
		break;
	default:
		TDOMValue_SetUndefined(out_v);
	}	
	slim_handle_unlock(hndl);
	
	if (propertygetstatus != SLIM_E_OK){
		TDOMValue_SetUndefined(out_v);
	}

	return slim_true;
}

static slim_bool
OIPFChannelPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	return slim_true;
}

static void
DOMBind_OIPFChannelClass_Init(TDOMObjClass *in_class)
{
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFChannelClass = 
{
	SLIM_DOM822_IF_Channel,
	SLIM_OBJCLASS_DOM_EXT_OIPF_CHANNEL, /* fClassID */
	SLIM_T("Channel"), /* fClassName */
	7, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFChannelClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFChannelPrototype_Get, /* fAttributeGetter */
	OIPFChannelPrototype_Set, /* fAttributeSetter */
	OIPFChannel_New, /* fConstructor */
	OIPFChannelObj_Finalize, /* fDestructor */
	OIPFChannelObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
