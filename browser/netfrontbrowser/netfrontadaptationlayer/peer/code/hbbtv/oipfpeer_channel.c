/*****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :
*  File Name           :  oipfpeer_channel.c
*  Author              :  Ravi Sarda
*
*  Description         :
*
******************************************************************************/
#include <string.h>
#include "type.h"

#include <ebl.h>
#ifdef SLIM_CONFIG_USE_HBBTV


#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apicagen.h"
#include "device.h"
#include "apigui.h"
#include "apievent.h"
#include "apiplay.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appbase.h"
#include "transportstream.h"
#include "storage.h"
#include "dvbsim.h"
#include "stream.h"
#include "favourites.h"
#include "blocked.h"
#include "onsim.h"
#include "autofav.h"
#include "profile.h"
#include "servicequery.h"


#include "netfrontdebug.h"
#include "netfrontmemory.h"
#include "nfengine_intf.h"
#include "nfengine_inc.h"
#include "nfplugin.h"
#include "netappdef.h"
#include "netfrontdebug.h"
#include "netfrontpanel.h"
#include "netfrontmemory.h"
#include "netfronteventhandler.h"

#include <slim/basis/base.h>
#include <slim/hbbtv/oipfpeer.h>
#include "nfutil.h"
#include "servicelist.h"


#ifdef NF_DEBUG
    #define NF_DBG(params)
#else
    #define NF_DBG(params)
#endif



/*static functions*/
static STATUS GetCcidByIndex(slim_byte list_id, slim_int in_channelIndex, slim_char* ccid);
static STATUS GetChannelName(slim_char* in_ccid, slim_char* channel_name, slim_short* size);
static slim_int GetNetworkId(slim_char* in_ccid);
static slim_int GetTransportId(slim_char* in_ccid);
static slim_int GetServiceId(slim_char* in_ccid);
static slim_int GetServiceType(slim_char* in_ccid);



slim_int OIPFChannelList_GetNumChannelsPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    slim_int srv_count = 0;
    VIDEOBROADCAST_OBJECT_DATA* videobroadcast_object_data = NULL;

    NF_ENTRY_DBG(("OIPFChannelList_GetNumChannelsPeer"));
    if (in_instance->fUserData != slim_nil)
    {

        videobroadcast_object_data = (VIDEOBROADCAST_OBJECT_DATA*)(in_instance->fUserData);
        srv_count = videobroadcast_object_data->serv_list.list_size;
    }

    return srv_count;
}


slim_int OIPFChannelList_GetCcIDByIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_channelIndex, OIPFString* out_ccid)
{
    STATUS status = ERROR;
    slim_int ret_val = SLIM_E_GENERIC;
    char ccid[MAX_CCID_LEN] = {0};

    NF_ENTRY_DBG(("Peer Api call: OIPFChannelList_GetCcIDByIndexPeer"));

    if (in_instance->fUserData != slim_nil)
    {
        slim_byte list_id = (in_instance->fUserData->fDummy);
        status = GetCcidByIndex(list_id, in_channelIndex, (slim_char *)ccid);

        if (status == OK)
        {
            NF_DBG(("ccid = [%s]", ccid));
            *out_ccid = OIPF_AllocateString((const slim_char *)ccid, slim_strlen((slim_char *)ccid));
            ret_val = SLIM_E_OK;
        }
    }

    return ret_val;
}

slim_int OIPFChannel_GetPropertyForCCIDPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_ccid, TOIPFChannelProperty *inout_property)
{
    STATUS status = ERROR;
    slim_bool found = slim_false;
    slim_char channel_name[MAX_DVB_TITLE + 1] = {0};
    slim_short size = MAX_DVB_TITLE + 1;
	slim_int return_value = SLIM_E_GENERIC;

    NF_ENTRY_DBG(("Peer API call: OIPFChannel_GetPropertyForCCIDPeer"));

    switch(inout_property->fPropertyType)
    {

    case CHANNEL_PROPERTY_CHANNELTYPE:
        inout_property->fPropertyValue.fChannelType = GetServiceType(in_ccid);
        NF_DBG(("CHANNEL_PROPERTY_CHANNELTYPE channel type = [%d]",
                                inout_property->fPropertyValue.fChannelType));
        found = slim_true;
        break;

    case CHANNEL_PROPERTY_NAME:
        status = GetChannelName(in_ccid, channel_name, &size);
        if (status == OK)
        {
            NF_DBG(("CHANNEL_PROPERTY_NAME channel name = [%s]", channel_name));
            inout_property->fPropertyValue.fName = OIPF_AllocateString(channel_name, size);
            found = slim_true;
        }
        break;

    case CHANNEL_PROPERTY_ONID:
        inout_property->fPropertyValue.fOnId = GetNetworkId( in_ccid);
        NF_DBG(("CHANNEL_PROPERTY_ONID N/w id = [%d]",
                                inout_property->fPropertyValue.fOnId));
        found = slim_true;
        break;

    case CHANNEL_PROPERTY_SID:
        inout_property->fPropertyValue.fSid = GetServiceId( in_ccid);
        NF_DBG(("CHANNEL_PROPERTY_SID service id = [%d]",
                                inout_property->fPropertyValue.fSid));

        found = slim_true;
        break;

    case CHANNEL_PROPERTY_TSID:
        inout_property->fPropertyValue.fTsid = GetTransportId( in_ccid);
        NF_DBG(("CHANNEL_PROPERTY_TSID service id = [%d]",
                                inout_property->fPropertyValue.fTsid));
        found = slim_true;
        break;

        /*we dont suport ID_DVB_SI_DIRECT, so this property is not required for now.*/
    case CHANNEL_PROPERTY_DSD:
    default:

        NF_ERROR_DBG(("PROPERTY TYPE NOT SUPPORTED"));
        found = slim_false;
        break;

    }

    if (found)
	{
        return_value = SLIM_E_OK;
	}

    return return_value;

}

slim_bool OIPFChannelList_IsValidChannelPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_ccid)
{
    LOCATOR loc = {0};
    UBYTE list_id = 0;
    BOOLEAN ch_found = FALSE;
    USHORT srv_index = 0;

    NF_ENTRY_DBG(("Peer API call: OIPFChannelList_IsValidChannelPeer"));
    if (in_instance->fUserData != slim_nil)
    {
        list_id = (*(UBYTE*)in_instance->fUserData);
        loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        SERVICELIST_GetServiceRefByCcid(in_ccid, &loc.loc.srv_ref);

        ch_found = SERVICELIST_FindService(&loc, list_id, &srv_index);
        NF_DBG(("ch_found = [%d]", ch_found));
    }

    return (slim_bool) ch_found;
}

slim_int OIPFChannelList_GetCcIDByTripletPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_onid, slim_int in_tsid, slim_int in_sid, OIPFString* out_ccid)
{
    LOCATOR serv_loc = {0};
    BOOLEAN ch_found = FALSE;
    USHORT srv_index = 0;
    UBYTE list_id = 0;
    slim_int ret_val = SLIM_E_GENERIC;
    slim_char ccid[MAX_CCID_LEN] = {0};

    NF_ENTRY_DBG(("Peer API call: OIPFChannelList_GetCcIDByTripletPeer"));

    if (in_instance->fUserData != slim_nil)
    {
        list_id = (* (UBYTE *)(in_instance->fUserData));
        serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;

        serv_loc.loc.srv_ref.original_network_id = in_onid;
        serv_loc.loc.srv_ref.transport_stream_id = in_tsid;
        serv_loc.loc.srv_ref.service_id = in_sid;

        ch_found = SERVICELIST_FindService(&serv_loc, list_id, &srv_index);

        NF_DBG(("ch_found = [%d]", ch_found));
        if (ch_found == TRUE)
        {
            SERVICELIST_GetCcidByServiceRef(&serv_loc.loc.srv_ref, ccid);
            *out_ccid = OIPF_AllocateString(ccid, slim_strlen(ccid) );
            ret_val =  SLIM_E_OK;
        }
    }

    return ret_val;
}


/*statisc functions*/
static STATUS GetCcidByIndex(slim_byte list_id, slim_int in_channelIndex, slim_char* ccid)
{
    STATUS status = ERROR;
    LOCATOR loc = {0};

    status = SERVICELIST_GetServicelocAtIndex(list_id, in_channelIndex, &loc);
    if (status == OK)
    {
        SERVICELIST_GetCcidByServiceRef(&loc.loc.srv_ref, ccid);
        NF_DBG(("GetCcidByIndex : ccid at in_channelIndex [%d] is [%s]", in_channelIndex, ccid));
    }

    return status;

}

static STATUS GetChannelName(slim_char* in_ccid, slim_char* channel_name, slim_short* size)
{
    LOCATOR loc = {0};
    STATUS status;
    loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    SERVICELIST_GetServiceRefByCcid(in_ccid, &loc.loc.srv_ref);
    status = ENGAPIDvbSimGetServiceName(&loc, (UBYTE *)channel_name, (USHORT *)size);
    NF_DBG(("channel_name = [%S] ", channel_name));
    return status;
}

static slim_int GetServiceType(slim_char* in_ccid)
{
    LOCATOR serv_loc = {0};
    int channel_type = CHANNEL_TYPE_OTHER;
    SERVICE_TYPE service_type = 0;

    serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;

    SERVICELIST_GetServiceRefByCcid(in_ccid, &serv_loc.loc.srv_ref);
    ENGAPIDvbSimGetServiceType(&serv_loc, &service_type);

    switch (service_type)
    {
    case SRVC_TYPE_DIGITAL_TV:
    case SRVC_TYPE_MPEG2_HD_DIGITAL_TV:
    case SRVC_TYPE_AVC_HD_DIGITAL_TV:
    case SRVC_TYPE_AVC_SD_DIGITAL_TV:
        channel_type = CHANNEL_TYPE_TV;
        break;


    case SRVC_TYPE_DIGITAL_RADIO:
    case SRVC_TYPE_FM_RADIO:
        channel_type = CHANNEL_TYPE_RADIO;
        break;

    default:
        channel_type = CHANNEL_TYPE_OTHER;
        break;
    }
    return channel_type;
}
static slim_int GetNetworkId(slim_char* in_ccid)
{
    SERVICE_REF srv_ref = {0};
    SERVICELIST_GetServiceRefByCcid(in_ccid, &srv_ref);
    return srv_ref.original_network_id;
}

static slim_int GetTransportId(slim_char* in_ccid)
{
    SERVICE_REF srv_ref = {0};
    SERVICELIST_GetServiceRefByCcid(in_ccid, &srv_ref);
    return srv_ref.transport_stream_id;
}

static slim_int GetServiceId(slim_char* in_ccid)
{
    SERVICE_REF srv_ref = {0};
    SERVICELIST_GetServiceRefByCcid(in_ccid, &srv_ref);
    return srv_ref.service_id;
}

#endif /*SLIM_CONFIG_USE_HBBTV*/

