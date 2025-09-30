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

#ifdef SLIM_CONFIG_USE_HBBTV

#include <slim/hbbtv/oipfpeer.h>

#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"



enum {
	SLIM_OIPFCHANNEL_CHANNELTYPE,
	SLIM_OIPFCHANNEL_CHANNELID, /*!< \REF OIPFCHANNELIDENUM */
	SLIM_OIPFCHANNEL_CCID,
	SLIM_OIPFCHANNEL_TUNERID,
	SLIM_OIPFCHANNEL_ONID,
	SLIM_OIPFCHANNEL_TSID,
	SLIM_OIPFCHANNEL_SID,
	SLIM_OIPFCHANNEL_SOURCEID,
	SLIM_OIPFCHANNEL_FREQ,
	SLIM_OIPFCHANNEL_CNI,
	SLIM_OIPFCHANNEL_NAME,
	SLIM_OIPFCHANNEL_MAJORCHANNEL,
	SLIM_OIPFCHANNEL_MINORCHANNEL,
	SLIM_OIPFCHANNEL_DSD,
	SLIM_OIPFCHANNEL_FAVOURITE,
	SLIM_OIPFCHANNEL_FAVIDS,
	SLIM_OIPFCHANNEL_LOCKED,
	SLIM_OIPFCHANNEL_MANUALLOCK,
	SLIM_OIPFCHANNEL_IPBROADCASTID,
	SLIM_OIPFCHANNEL_CHANNELMAXBITRATE,
	SLIM_OIPFCHANNEL_CHANNELTTR,
	
	/*! METADATA EXTENSIONS FROM HERE: */
	SLIM_OIPFCHANNEL_LONGNAME,
	SLIM_OIPFCHANNEL_DESCRIPTION,
	SLIM_OIPFCHANNEL_AUTHORIZED,
	SLIM_OIPFCHANNEL_GENRE,
	SLIM_OIPFCHANNEL_HIDDEN,
	SLIM_OIPFCHANNEL_FLOGOURL,
	SLIM_OIPFCHANNEL_CHANNEL,

	/* CONSTANTS */
	SLIM_OIPFCHANNEL_TYPE_TV,
	SLIM_OIPFCHANNEL_TYPE_RADIO,
	SLIM_OIPFCHANNEL_TYPE_OTHER,
	SLIM_OIPFCHANNEL_ID_ANALOG,
	SLIM_OIPFCHANNEL_ID_DVB_C,
	SLIM_OIPFCHANNEL_ID_DVB_S,
	SLIM_OIPFCHANNEL_ID_DVB_T,
	SLIM_OIPFCHANNEL_ID_DVB_SI_DIRECT,
	SLIM_OIPFCHANNEL_ID_DVB_C2,
	SLIM_OIPFCHANNEL_ID_DVB_S2,
	SLIM_OIPFCHANNEL_ID_DVB_T2,
	SLIM_OIPFCHANNEL_ID_ISDB_C,
	SLIM_OIPFCHANNEL_ID_ISDB_S,
	SLIM_OIPFCHANNEL_ID_ISDB_T,
	SLIM_OIPFCHANNEL_ID_ATSC_T,
	SLIM_OIPFCHANNEL_ID_IPTV_SDS,
	SLIM_OIPFCHANNEL_ID_IPTV_URI
};

slim_bool
OIPFChannel_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue v;
	TDOMObj obj = slim_nil;
	TScriptEngineClass  * engine_class = slim_nil;
	
	engine_class = TScriptEngine_Class(in_engine);
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_CHANNEL_SEQID, in_func, in_argv, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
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
	TDOMValue			v;
	TOIPFInstanceID		instanceId;
	slim_char		     * pId = slim_nil;
	slim_handle		      hndl = slim_nil;
	slim_handle		     phndl = slim_nil;
	TChannelListPData     * parentData = slim_nil;
	TDOMObj		           pparent = slim_nil;
	TChannelPData		   * pData = slim_nil;
	TScriptEngineClass  * engine_class = slim_nil;
	TExternChannel                *ext = slim_nil;
	TString                   ccidcopy = slim_nil;

	engine_class = TScriptEngine_Class(self);
	pparent = (TDOMObj)in_ctor_ctx;
	TDOMValue_SetUserData(&v, (slim_opaque)0);
	TDOMObj_SetDOMValue(engine_class, in_obj, &v);	
	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}
	/* this creation reason is used for event generation from the middleware
	 * in which case we receive TOIPFInstanceID and ccid in one struct */
	if (in_reason == SLIM_DOMEXT_CREATIONREASON_EXTERNAL_CHANNEL)
	{
		ext = (TExternChannel*)in_ctor_param;
		instanceId = ext->fInstanceId;	
		ccidcopy = String_NewTS(ext->ccid);
	} else if (in_reason == SLIM_DOMEXT_CREATIONREASON_VIDEOBROADCAST_CURRENTCHANNEL) {
		slim_int ret;

		ret = TDOMExt_GetOIPFInstanceID(self, pparent, &instanceId);
		switch (ret) {
		case SLIM_E_OK:
			break;

		case SLIM_E_WOULDBLOCK:
			return;

		case SLIM_E_GENERIC:
		default:
			/* Plug-in should exist... */
			SLIM_ASSERT(slim_false);
			return;
		}
	}  else if (in_reason == SLIM_DOMEXT_CREATIONREASON_APPLICATIONPRIVATEDATA_CURRENTCHANNEL) {
		
		TApplicationPrivateDataPData * parent = slim_nil; 
		TDOMObj_DOMValue(engine_class, pparent, &v);
		phndl = (slim_handle)TDOMValue_UserData(&v);
		if (!phndl) {
			TScriptEngine_SetMemoryError(self);
			return;
		}

		parent = (TApplicationPrivateDataPData*)slim_handle_lock(phndl);
		instanceId = parent->oipfInstanceID;
		slim_handle_unlock(phndl);
	} else {
		if (!pparent) {
			TScriptEngine_SetError(self);
			TScriptEngine_SetReturn_void(self);
			return;
		}	

		TDOMObj_DOMValue(engine_class, pparent, &v);
		phndl = (slim_handle)TDOMValue_UserData(&v);
		if (!phndl) {
			TScriptEngine_SetMemoryError(self);
			return;
		}

		parentData = (TChannelListPData*)slim_handle_lock(phndl);
		instanceId = parentData->oipfInstanceID;
		slim_handle_unlock(phndl);
	}
	hndl = slim_handle_zeroalloc(sizeof(TChannelPData));
	if (hndl)
	{
		
		pData = slim_handle_lock(hndl);

		pData->oipfInstanceID = instanceId;
		if (in_reason != SLIM_DOMEXT_CREATIONREASON_EXTERNAL_CHANNEL)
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

	TDOMValue_SetUserData(&v, (slim_opaque)hndl);
	TDOMObj_SetDOMValue(engine_class, in_obj, &v);	
}

static void
OIPFChannelObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue			v;
	TChannelPData		* pData = slim_nil;
	slim_handle			hndl = slim_nil;

	TDOMObj_DOMValue(in_engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	SLIM_ASSERT(hndl != slim_nil);
	if (hndl)
	{
		pData = slim_handle_lock(hndl);
		if (pData->fChannel.fCcid) {
			if (TString_Length((TString)pData->fChannel.fCcid) > 0) {
				slim_char * id;
				id = TString_Lock(pData->fChannel.fCcid);
				Oipf_DiscardOipfObjectByIDPeer(slim_nil, &pData->oipfInstanceID, id);
				TString_Unlock(pData->fChannel.fCcid);
			}
			TString_Delete(pData->fChannel.fCcid);
			pData->fChannel.fCcid = slim_nil;
 		}    
		slim_handle_unlock(hndl); 
		slim_handle_free(hndl);
	}
}

static slim_bool
OIPFChannelPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TDOMValue				v;
	TOIPFInstanceID			instanceId;
	TOIPFChannelProperty	property;
	slim_handle				hndl = slim_nil;
	TChannelPData*			pData = slim_nil;
	slim_int				propertygetstatus = SLIM_E_GENERIC;
	slim_char				* strProperty = slim_nil;
	TScriptEngineClass		*engine_class = slim_nil;
	
	engine_class = TScriptEngine_Class(self);
	TDOMObj_DOMValue(engine_class, in_obj, &v);
	hndl = (slim_handle)TDOMValue_UserData(&v);
	if (!hndl)
	{
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}

	pData = slim_handle_lock(hndl);
	instanceId = pData->oipfInstanceID;
	if (pData->fChannel.fCcid)
	{
		strProperty = TString_Lock(pData->fChannel.fCcid);
		TString_Unlock(pData->fChannel.fCcid);
	}
	else
	{
		TScriptEngine_SetReferenceError(self);
		return slim_false;
	}

	switch (in_tokenID)
	{
	case SLIM_OIPFCHANNEL_CHANNELTYPE:
		property.fPropertyType = CHANNEL_PROPERTY_CHANNELTYPE;
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeer(slim_nil, &instanceId, strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(out_v,property.fPropertyValue.fChannelType);
		break;
	case SLIM_OIPFCHANNEL_CHANNELID:
		break;
	case SLIM_OIPFCHANNEL_CCID:
		{
			TDOMString tmpDomString = slim_nil;
			tmpDomString = DOMString_NewTS((TString)pData->fChannel.fCcid);
			if (!tmpDomString)
			{
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			TDOMValue_SetNewDOMString(out_v, tmpDomString);
		}
		break;
	case SLIM_OIPFCHANNEL_TUNERID:
		break;
	case SLIM_OIPFCHANNEL_ONID:
		property.fPropertyType = CHANNEL_PROPERTY_ONID;
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeer(slim_nil,&instanceId,strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(out_v,property.fPropertyValue.fOnId);
		break;
	case SLIM_OIPFCHANNEL_TSID:
		property.fPropertyType = CHANNEL_PROPERTY_TSID;
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeer(slim_nil,&instanceId,strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(out_v,property.fPropertyValue.fTsid);
		break;

	case SLIM_OIPFCHANNEL_SID:
		property.fPropertyType = CHANNEL_PROPERTY_SID;
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeer(slim_nil,&instanceId,strProperty, &property);
		if (propertygetstatus == SLIM_E_OK)
			TDOMValue_SetInt(out_v,property.fPropertyValue.fSid);
		break;
	case SLIM_OIPFCHANNEL_SOURCEID:
		break;
	case SLIM_OIPFCHANNEL_FREQ:
		break;
	case SLIM_OIPFCHANNEL_CNI:
		break;
	case SLIM_OIPFCHANNEL_NAME:
		property.fPropertyType = CHANNEL_PROPERTY_NAME;
		strProperty = TString_Lock(pData->fChannel.fCcid);
		propertygetstatus = OIPFChannel_GetPropertyForCCIDPeer(slim_nil,&instanceId,strProperty, &property);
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
			TDOMValue_SetNewDOMString(out_v, tmpDomString);
		}
		break;
	case SLIM_OIPFCHANNEL_MAJORCHANNEL:
		break;
	case SLIM_OIPFCHANNEL_MINORCHANNEL:
		break;
	case SLIM_OIPFCHANNEL_DSD:
		{
			property.fPropertyType = CHANNEL_PROPERTY_DSD;
			propertygetstatus = OIPFChannel_GetPropertyForCCIDPeer(slim_nil,&instanceId,strProperty, &property);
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
				TDOMValue_SetNewDOMString(out_v, tmpDomString);
			}
		}
		break;
	case SLIM_OIPFCHANNEL_FAVOURITE:
		break;
	case SLIM_OIPFCHANNEL_FAVIDS:
		break;
	case SLIM_OIPFCHANNEL_LOCKED:
		break;
	case SLIM_OIPFCHANNEL_MANUALLOCK:
		break;
	case SLIM_OIPFCHANNEL_IPBROADCASTID:
		break;
	case SLIM_OIPFCHANNEL_CHANNELMAXBITRATE:
		break;
	case SLIM_OIPFCHANNEL_CHANNELTTR:
		break;
	case SLIM_OIPFCHANNEL_LONGNAME:
		break;
	case SLIM_OIPFCHANNEL_DESCRIPTION:
		break;
	case SLIM_OIPFCHANNEL_AUTHORIZED:
		break;
	case SLIM_OIPFCHANNEL_GENRE:
		break;
	case SLIM_OIPFCHANNEL_HIDDEN:
		break;
	case SLIM_OIPFCHANNEL_FLOGOURL:
		break;
	case SLIM_OIPFCHANNEL_CHANNEL:
		break;

	}	
	slim_handle_unlock(hndl);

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

SLIM_ROM TDOMExtMethod cDOMExtOIPFChannelMethods[] = {0};

SLIM_ROM TDOMExtAttribute cDOMExtOIPFChannelAttributes[] = {
	{ SLIM_OIPFCHANNEL_CCID, SLIM_T("ccid"), 4,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, slim_nil},

	{ SLIM_OIPFCHANNEL_CHANNELTYPE, SLIM_T("channelType"), 11,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, slim_nil},

	{ SLIM_OIPFCHANNEL_DSD, SLIM_T("dsd"), 3,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, slim_nil},

	{ SLIM_OIPFCHANNEL_NAME, SLIM_T("name"), 4,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_STRING, slim_nil},

	{ SLIM_OIPFCHANNEL_ONID, SLIM_T("onid"), 4,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, slim_nil},

	{ SLIM_OIPFCHANNEL_SID, SLIM_T("sid"), 3,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, slim_nil},

	{ SLIM_OIPFCHANNEL_TSID, SLIM_T("tsid"), 4,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, slim_nil},

	/* CONSTANTS */
	
	{ SLIM_OIPFCHANNEL_TYPE_TV, SLIM_T("TYPE_TV"), 7,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)0},
	  
	{ SLIM_OIPFCHANNEL_TYPE_RADIO, SLIM_T("TYPE_RADIO"), 10,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)1},
	
	{ SLIM_OIPFCHANNEL_TYPE_OTHER, SLIM_T("TYPE_OTHER"), 10,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)2},
	
	{ SLIM_OIPFCHANNEL_ID_ANALOG, SLIM_T("ID_ANALOG"), 9,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)0},
	
	{ SLIM_OIPFCHANNEL_ID_DVB_C, SLIM_T("ID_DVB_C"), 8,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)10},
	
	{ SLIM_OIPFCHANNEL_ID_DVB_S, SLIM_T("ID_DVB_S"), 8,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)11},
	
	{ SLIM_OIPFCHANNEL_ID_DVB_T, SLIM_T("ID_DVB_T"), 8,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)12},
	
	{ SLIM_OIPFCHANNEL_ID_DVB_SI_DIRECT, SLIM_T("ID_DVB_SI_DIRECT"), 16,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)13},
	
	{ SLIM_OIPFCHANNEL_ID_DVB_C2, SLIM_T("ID_DVB_C2"), 9,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)14},
	
	{ SLIM_OIPFCHANNEL_ID_DVB_S2, SLIM_T("ID_DVB_S2"), 9,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)15},
	
	{ SLIM_OIPFCHANNEL_ID_DVB_T2, SLIM_T("ID_DVB_T2"), 9,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)16},
	
	{ SLIM_OIPFCHANNEL_ID_ISDB_C, SLIM_T("ID_ISDB_C"), 9,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)20},
	
	{ SLIM_OIPFCHANNEL_ID_ISDB_S, SLIM_T("ID_ISDB_S"), 9,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)21},
	
	{ SLIM_OIPFCHANNEL_ID_ISDB_T, SLIM_T("ID_ISDB_T"), 9,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)22},
	
	{ SLIM_OIPFCHANNEL_ID_ATSC_T, SLIM_T("ID_ATSC_T"), 9,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)30},
	
	{ SLIM_OIPFCHANNEL_ID_IPTV_SDS, SLIM_T("ID_IPTV_SDS"), 11,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)40},
	
	{ SLIM_OIPFCHANNEL_ID_IPTV_URI, SLIM_T("ID_IPTV_URI"), 11,
	  SLIM_DOMEXT_ATTR_FLAG_CONSTANT, JS_PRM_INT, (slim_opaque)41}
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFChannelClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_CHANNEL, /* fClassID */
	SLIM_T("Channel"), /* fClassName */
	7, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFChannelClass_Init, /* fInitializer */
	cDOMExtOIPFChannelMethods, /* fMethods */
	sizeof(cDOMExtOIPFChannelMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFChannelAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFChannelAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFChannelPrototype_Get, /* fAttributeGetter */
	OIPFChannelPrototype_Set, /* fAttributeSetter */
	OIPFChannel_New, /* fConstructor */
	OIPFChannelObj_Finalize, /* fDestructor */
	OIPFChannelObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
