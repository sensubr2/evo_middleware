/*
	slim_dom_searchmanager.c
	Copyright(c) 1996-2012 ACCESS CO., LTD.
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

#ifdef SLIM_CONFIG_USE_HBBTV
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
extern TOIPFInstanceID *Oipf_GetOipfInstancePeer(TOIPFContext in_ctx, OipfInstanceType in_type);

slim_bool OIPFMetadataSearchEventPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TMetadataSearchEventValue* pData;
	TOIPFMetadataSearchEventProperty prop;
	slim_int propertygetstatus=SLIM_E_GENERIC;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	slim_handle hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	if (!hndl) {
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}
	
	pData = slim_handle_lock(hndl);
	switch(in_tokenID)
	{
	case SLIM_TKID_DOM822A_id:
		{
			prop.fPropertyType = METADATASEARCHEVENT_PROPERTY_ID;
			propertygetstatus = OIPFMetadataSearchEvent_GetPropertyForIDPeer(slim_nil, pData->ancestorOipfInstanceID,pData->fid , &prop);
			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(self, out_v,prop.fPropertyValue.fid);
			else
				TDOMValue_SetUndefined(out_v);
		}
		break;
	case SLIM_TKID_DOM822A_state:
		{
			prop.fPropertyType = METADATASEARCHEVENT_PROPERTY_STATE;
			propertygetstatus = OIPFMetadataSearchEvent_GetPropertyForIDPeer(slim_nil, pData->ancestorOipfInstanceID,pData->fid , &prop);
			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(self, out_v,prop.fPropertyValue.fstate);
			else
				TDOMValue_SetUndefined(out_v);
		}
		break;
	}
	slim_handle_unlock(hndl);
	return slim_true;
}

slim_bool OIPFMetadataUpdateEventPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TOIPFMetadataUpdateEventProperty prop;
	slim_int propertygetstatus=SLIM_E_GENERIC;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TOIPFInstanceID* instance=Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceSearchManager);
	if (!instance) {
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}
	
	switch(in_tokenID)
	{
	case SLIM_TKID_DOM822A_info:
		{
			prop.fPropertyType = METADATAUPDATEEVENT_PROPERTY_INFO;
			propertygetstatus = OIPFMetadataUpdateEvent_GetPropertyForIDPeer(slim_nil, instance, &prop);
			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(self, out_v, prop.fPropertyValue.finfo);
			else
				TDOMValue_SetUndefined(out_v);
		}
		break;
	case SLIM_TKID_DOM822A_action:
		{
			prop.fPropertyType = METADATAUPDATEEVENT_PROPERTY_ACTION;
			propertygetstatus = OIPFMetadataUpdateEvent_GetPropertyForIDPeer(slim_nil, instance, &prop);
			if (propertygetstatus == SLIM_E_OK)
				TDOMValue_SetInt(self, out_v, prop.fPropertyValue.faction);
			else
				TDOMValue_SetUndefined(out_v);
		}
		break;
	case SLIM_TKID_DOM822A_object:
		{
			prop.fPropertyType = METADATAUPDATEEVENT_PROPERTY_OBJECT;
			propertygetstatus = OIPFMetadataUpdateEvent_GetPropertyForIDPeer(slim_nil, instance, &prop);
			if (propertygetstatus == SLIM_E_OK)
			{
				switch(prop.fPropertyValue.fobject.ftype)
				{
				case METADATAUPDATEEVENT_OBJECT_NULL:
					TDOMValue_SetNull(out_v);
					break;
				case METADATAUPDATEEVENT_OBJECT_PROGRAMME:
					{
						TDOMObj obj= DOMExt_NewProtoInstance(self,SLIM_DOM822_IF_Programme,slim_nil,in_obj,prop.fPropertyValue.fobject.fid,SLIM_DOMEXT_CREATIONREASON_ATTR_METADATAUPDATEEVENT_OBJECT_PROGRAMME);
						if (slim_nil != obj) {
							TDOMValue_SetObj(out_v, engine_class, obj);
						} else {
							TDOMValue_SetUndefined(out_v);
						}
						break;
					}
				case METADATAUPDATEEVENT_OBJECT_CHANNEL:
					{
						TDOMObj obj= DOMExt_NewProtoInstance(self,SLIM_DOM822_IF_Channel,slim_nil,in_obj,prop.fPropertyValue.fobject.fid,SLIM_DOMEXT_CREATIONREASON_ATTR_METADATAUPDATEEVENT_OBJECT_CHANNEL);
						if (slim_nil != obj) {
							TDOMValue_SetObj(out_v, engine_class, obj);
						} else {
							TDOMValue_SetUndefined(out_v);
						}
						break;
					}
				default:
					TDOMValue_SetUndefined(out_v);
				}
			}
		}
		break;
	}
	return slim_true;
}
#endif
#endif
