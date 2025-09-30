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
*  File Name           :  servicelist.c
*  Author              :  Ravi Sarda
*
*  Description         :
*
******************************************************************************/


#include <ctype.h> /* for toupper */
#include <string.h>
#include <time.h>
#include "type.h"
#include <ebl.h>

#ifdef SLIM_CONFIG_USE_HBBTV

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specefic headers */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apicagen.h"
#include "api_eve.h"
#include "apimodem.h"
#include "apigui.h"
#include "appmgr.h"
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

/* AppEngine specific headers */
#include "appbase.h"
#include "transportstream.h"
#include "storage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "mosaic.h"
#include "appevent.h"
#include "onsim.h"
#include "blocked.h"
#include "favourites.h"
#include "autofav.h"
#include "profile.h"
#include "servicequery.h"
#include "stream.h"

#include <slim/hbbtv/oipfpeer.h>

#include "netfrontdebug.h"
#include "servicelist.h"

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_HBBTV_DBG(params)
#else
    #define NF_DBG(params)
#endif

#define IS_HEX(c)   (isdigit(c) || ((tolower(c)>='a') && (tolower(c)<='f')))
#define HEX_TO_DEC(c)   (isdigit(c) ? (c-'0') : ((tolower(c)-'a')+10))

/*static variables*/
static VIDEOBROADCAST_OBJECT_DATA f_videobraodcast_object_data = {{0}, {0}, 0, 0, 0};

/*static functions*/
static USHORT ParseHex(UBYTE **ppURL);
static BOOLEAN IsValidObject(VIDEOBROADCAST_OBJECT_DATA *data);
static BOOLEAN IsCcidPrefix(const UBYTE* in_ccid);

/*global functions*/
VIDEOBROADCAST_OBJECT_DATA* SERVICELIST_CreateInstance(NDSVideoBroadcastData *data, VideoBroadcastClbk clbk)
{
    STATUS status = ERROR;
    EPG_SERVICE_LIST* serv_list = NULL;
    EPG_SERVICE_LIST_STATUS list_status;
    LIST_SORT_CRITERIA criteria = {0};
    EPG_SERVICE_LIST_FILTER service_filter[2];

    VIDEOBROADCAST_OBJECT_DATA *videobroadcast_object_data = NULL;

    NF_ENTRY_DBG(("SERVICELIST_CreateInstance"));
    NF_DBG(("f_videobraodcast_object_data.is_in_use = [%d]", f_videobraodcast_object_data.is_in_use));

    if (f_videobraodcast_object_data.is_in_use == FALSE)
    {
        memset(&service_filter[0], 0, sizeof(EPG_SERVICE_LIST_FILTER));
        memset(&service_filter[1], 0, sizeof(EPG_SERVICE_LIST_FILTER));

        serv_list = &(f_videobraodcast_object_data.serv_list);

        /*need to give configuration option if projects want specific filters.*/

        service_filter[0].net_type = NETWORK_TYPE_MASK_BROADCASTER;
        service_filter[0].fav_user_id_mask =  USER_INFO_NONE;
        service_filter[0].list_type = EPG_SERVICE_LIST_TYPE_AUTO;
        service_filter[0].list_sub_type = EPG_SERVICE_LIST_SUB_TYPE_ALL;
        service_filter[0].serv_type_mask = SERV_TYPE_MASK_ALL;

        service_filter[0].filter_mask = ( DVB_SERVICE_FILTER_MASK_NETWORK_TYPE |
                                       DVB_SERVICE_FILTER_MASK_FAVOURITE_GROUP |
                                       DVB_SERVICE_FILTER_MASK_LIST_TYPE);

        service_filter[1].net_type = NETWORK_TYPE_MASK_OTHER;
        service_filter[1].fav_user_id_mask = USER_INFO_NONE;
        service_filter[1].list_type = EPG_SERVICE_LIST_TYPE_AUTO;
        service_filter[1].list_sub_type = EPG_SERVICE_LIST_SUB_TYPE_ALL;
        service_filter[1].serv_type_mask = SERV_TYPE_MASK_ALL;
        service_filter[1].other_nw_source_mask = OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED;

        service_filter[1].filter_mask = ( DVB_SERVICE_FILTER_MASK_NETWORK_TYPE |
                                       DVB_SERVICE_FILTER_MASK_FAVOURITE_GROUP |
                                       DVB_SERVICE_FILTER_MASK_LIST_TYPE |
                                       DVB_SERVICE_FILTER_MASK_OTHER_NW_SOURCE);

        serv_list->filter_count = 2;
        serv_list->service_filter[0] = service_filter[0];

        serv_list->service_filter[1] = service_filter[1];

        status  = ENGAPIServiceQueryGetEPGServiceList(serv_list, &list_status, &criteria);

        NF_DBG(("ENGAPIServiceQueryGetEPGServiceList return status = %d list_id = %d f_serv_list.list_size = %d ",
                            status, serv_list->list_id, serv_list->list_size));

        f_videobraodcast_object_data.user_data = *data;
        f_videobraodcast_object_data.is_in_use = TRUE;
        f_videobraodcast_object_data.clbk = clbk;
        videobroadcast_object_data = &f_videobraodcast_object_data;
    }

    NF_EXIT_DBG(("SERVICELIST_CreateInstance"));
    return videobroadcast_object_data;
}

void SERVICELIST_DiscardInstance(VIDEOBROADCAST_OBJECT_DATA* videobraodcast_object_data)
{
    NF_ENTRY_DBG(("SERVICELIST_DiscardInstance"));
    if (videobraodcast_object_data != NULL)
    {
        ENGAPIServiceQueryDestroyEPGServiceList(videobraodcast_object_data->serv_list.list_id);
    }
    else
    {
        NF_ERROR_DBG(("SERVICELIST_DiscardInstance: videobraodcast_object_data is NULL"));
    }
    memset(&f_videobraodcast_object_data, 0, sizeof(VIDEOBROADCAST_OBJECT_DATA));

    NF_EXIT_DBG(("SERVICELIST_DiscardInstance"));
}

BOOLEAN SERVICELIST_FindService(LOCATOR* loc, UBYTE list_id, USHORT* srv_index)
{
    BOOLEAN found = FALSE;

    NF_ENTRY_DBG(("SERVICELIST_FindService"));
    found = ENGAPIServiceQueryFindService(*loc, list_id, srv_index);
    NF_DBG(("SERVICELIST_FindService: found[%d]", found));
    NF_EXIT_DBG(("SERVICELIST_FindService"));
    return found;
}

STATUS SERVICELIST_GetServicelocAtIndex(UBYTE list_id, USHORT srv_index, LOCATOR* loc)
{
    STATUS status = ERROR;
    EPG_SERVICE_INFO serv_info;

    NF_ENTRY_DBG(("SERVICELIST_GetServicelocAtIndex"));
    memset(&serv_info, 0, sizeof(EPG_SERVICE_INFO));
    status = ENGAPIServiceQueryGetServiceInfoAtIndex(list_id, srv_index, &serv_info);
    *loc = serv_info.serv_locator;
    NF_DBG(("SERVICELIST_GetServicelocAtIndex status[%d]", status));
    NF_EXIT_DBG(("SERVICELIST_GetServicelocAtIndex"));
    return status;
}

STATUS SERVICELIST_SetObjectState(VIDEOBROADCAST_OBJECT_DATA *videobroadcast_object_data, OIPFVideoBroadCastPlaystateEnum play_state)
{
    STATUS status = ERROR;

    NF_ENTRY_DBG(("SERVICELIST_SetObjectState"));

    /* in case of multiple objects need to search this instance in the
       linked list and set active instance. no other instance should be in
       play state presenting or connecting.*/

    if (videobroadcast_object_data != NULL)
    {
        videobroadcast_object_data->play_state = play_state;
        status = OK;
    }
    else
    {
        NF_ERROR_DBG(("SERVICELIST_SetObjectState: videobroadcast_object_data is NULL"));
    }
    NF_EXIT_DBG(("SERVICELIST_SetObjectState return status = [%d]", status));
    return status;
}


VIDEOBROADCAST_OBJECT_DATA* SERVICELIST_GetActiveObject(void)
{
    VIDEOBROADCAST_OBJECT_DATA *ret_obj = NULL;

    NF_ENTRY_DBG(("SERVICELIST_GetActiveObject"));

    /* in case of multiple video/broadcast object need to find the active
       object in the linked list.*/
    if ((f_videobraodcast_object_data.play_state == OIPF_VIDEOBROADCAST_PLAYSTATE_CONNECTING) ||
        (f_videobraodcast_object_data.play_state == OIPF_VIDEOBROADCAST_PLAYSTATE_PRESENTING))
    {
        ret_obj = &f_videobraodcast_object_data;
    }
    NF_DBG(("SERVICELIST_GetActiveObject: play_state[%d], ret_obj[%p]", f_videobraodcast_object_data.play_state, ret_obj));
    NF_EXIT_DBG(("SERVICELIST_GetActiveObject"));
    return ret_obj;
}


void SERVICELIST_GetCcidByServiceRef(SERVICE_REF *serv_ref, UBYTE* out_ccid)
{

    NF_ENTRY_DBG(("SERVICELIST_GetCcidByServiceRef"));
    if (out_ccid != NULL && serv_ref != NULL)
    {
        APISprintf(0, out_ccid, (const UBYTE *)"%s%x.%x.%x",
            CCID_PREFIX,
            serv_ref->original_network_id,
            serv_ref->transport_stream_id,
            serv_ref->service_id);
        NF_DBG(("SERVICELIST_GetCcidByServiceRef: out_ccid = [%s]", out_ccid));
    }
    else
    {
        NF_ERROR_DBG(("SERVICELIST_GetCcidByServiceRef: Invalid param(s): out_ccid[%p] serv_ref[%p]",
                                            out_ccid, serv_ref));
    }
    NF_EXIT_DBG(("SERVICELIST_GetCcidByServiceRef"));
}

void SERVICELIST_GetXTVProgIdString(ULONG program_id, UBYTE* out_progid)
{
    NF_ENTRY_DBG(("SERVICELIST_GetXTVProgIdString"));

     if (out_progid != NULL)
    {
        APISprintf(0, out_progid, (const UBYTE *)"%s%x", PROGID_PREFIX, program_id);
        NF_DBG(("SERVICELIST_GetXTVProgIdString: out_progid = [%s]", out_progid));
    }
    else
    {
        NF_ERROR_DBG(("SERVICELIST_GetXTVProgIdString: out_progid is NULL"));
    }
    NF_EXIT_DBG(("SERVICELIST_GetXTVProgIdString"));
}


void SERVICELIST_GetServiceRefByCcid(UBYTE* in_ccid, SERVICE_REF* srv_ref)
{
    UBYTE* ccid = in_ccid;
    BOOLEAN ccid_prefix = FALSE;

    NF_ENTRY_DBG(("SERVICELIST_GetServiceRefByCcid"));

    if (ccid != NULL)
    {
        NF_DBG(("SERVICELIST_GetServiceRefByCcid: ccid = [%s] ", ccid));
        ccid_prefix = IsCcidPrefix(ccid);

        if (ccid_prefix)
        {
            ccid += CCID_PREFIX_LENGTH; /* Should be pointing to network_id */
            srv_ref->original_network_id = ParseHex(&ccid);
            NF_DBG(("srv_ref->original_network_id = [%d]", srv_ref->original_network_id));

            if (*ccid == '.')
            {
                ccid++; /* Should be pointing to ts_id or . */
                srv_ref->transport_stream_id = ParseHex(&ccid);

                NF_DBG(("SERVICELIST_GetServiceRefByCcid: srv_ref->transport_stream_id = [%d]", srv_ref->transport_stream_id));

                if (*ccid == '.')
                {
                    ccid++; /* Should be pointing to service_id */
                    srv_ref->service_id = ParseHex(&ccid);
                    NF_DBG(("SERVICELIST_GetServiceRefByCcid: srv_ref->service_id = [%d]", srv_ref->service_id));

                }
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("SERVICELIST_GetServiceRefByCcid ccid is NULL"));
    }
    NF_EXIT_DBG(("SERVICELIST_GetServiceRefByCcid"));
}

STATUS SERVICELIST_GetCurrentChannelccid(slim_char* out_ccid)
{
    STATUS status = ERROR;
    LOCATOR loc = {0};

    NF_ENTRY_DBG(("SERVICELIST_GetCurrentChannelccid"));
    status = ENGAPIStreamStateGetCurrentDecoderLocator(&loc) ;
    if(status == OK)
    {
        if (loc.loc_type == LOCATOR_TYPE_XTV_EVENT)
        {
            /*Create xtv progId string.*/
            SERVICELIST_GetXTVProgIdString(loc.loc.xtv_prog_id, out_ccid);
        }

        else
        {
            SERVICELIST_GetCcidByServiceRef(&loc.loc.srv_ref, out_ccid);
        }
    }
    else
    {
        NF_ERROR_DBG(("SERVICELIST_GetCurrentChannelccid: ENGAPIStreamStateGetCurrentDecoderLocator returned ERROR"));
    }
    NF_DBG(("SERVICELIST_GetCurrentChannelccid: ccid = [%s] ", out_ccid));
    NF_EXIT_DBG(("SERVICELIST_GetCurrentChannelccid"));
    return status;
}

STATUS SERVICELIST_HandleChannelChange(ULONG event, void *payload)
{
    CHANNEL_CHANGE_STATUS *pl = NULL;

    NF_ENTRY_DBG(("SERVICELIST_HandleChannelChange"));
    pl = (CHANNEL_CHANGE_STATUS*) payload;
    if (IsValidObject(pl->video_broadcast_data) == TRUE)
    {
        pl->video_broadcast_data->clbk(pl, &(pl->video_broadcast_data->user_data));
    }
    else
    {
        NF_ERROR_DBG(("SERVICELIST_HandleChannelChange: IsValidObject returned FALSE"));
    }
    NF_EXIT_DBG(("Exit SERVICELIST_HandleChannelChange"));
    return OK;
}

STATUS SERVICELIST_HandleServiceStatus(ULONG event, void *payload)
{
    CHANNEL_CHANGE_STATUS channel_change_status;
    PL_SERVICE_STATUS *service_status_payload = NULL;

    NF_ENTRY_DBG(("SERVICELIST_HandleServiceStatus"));

    service_status_payload = (PL_SERVICE_STATUS*) payload;
    memset (&channel_change_status, 0, sizeof(CHANNEL_CHANGE_STATUS));
    channel_change_status.error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_NONE;
    channel_change_status.video_broadcast_data = SERVICELIST_GetActiveObject();

    if (channel_change_status.video_broadcast_data != NULL)
    {

        /* notifying the browser for the parental block event */
        SERVICELIST_GetCurrentChannelccid(channel_change_status.in_ccid);

        switch( service_status_payload->status )
        {
            case SS_SERVICE_RUNNING:
                channel_change_status.channel_change_success = slim_true;
            break;

            case SS_NO_SIGNAL_LOCK:
                channel_change_status.channel_change_success = slim_false;
                channel_change_status.error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_CANNOT_TUNE;
                break;

            case SS_STARTUP:
            case SS_AWAITING_SIGNAL_LOCK:
            case SS_AWAITING_SERVICE_INFORMATION:
                break;

            case SS_DELIVERY_NOT_FOUND_IN_NIT:
                channel_change_status.channel_change_success = slim_false;
                channel_change_status.error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_UNKNOWN;
                break;

            case SS_SERVICE_UNAVAILABLE:
                channel_change_status.channel_change_success = slim_false;
                channel_change_status.error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_NOT_FOUND_IN_TS;
                break;

            default:
                break;
        }
        NF_DBG(("SERVICELIST_HandleServiceStatus: ccid[%s], service_status[%d], error_state[%d]", channel_change_status.in_ccid, service_status_payload->status, channel_change_status.error_state));
        channel_change_status.video_broadcast_data->clbk(&channel_change_status, &(channel_change_status.video_broadcast_data->user_data));
    }
    else
    {
        NF_ERROR_DBG(("SERVICELIST_HandleServiceStatus: channel_change_status.video_broadcast_data is NULL"));
    }
    NF_EXIT_DBG(("SERVICELIST_HandleServiceStatus"));
    return OK;
}

STATUS SERVICELIST_HandleCAStatusChange(ULONG event, void* payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    PL_CA_EVENT_VIEWING_STATUS* parental_payload = NULL;
    PL_BLOCKED_STATUS *blocked_payload = NULL;
    PL_CA_CARD_STATUS* card_status_payload = NULL;
    CHANNEL_CHANGE_STATUS channel_change_status = {0};

    NF_ENTRY_DBG(("SERVICELIST_HandleCAStatusChange"));

    memset (&channel_change_status, 0, sizeof(CHANNEL_CHANGE_STATUS));
    channel_change_status.error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_NONE;
    channel_change_status.video_broadcast_data = SERVICELIST_GetActiveObject();

    if (channel_change_status.video_broadcast_data != NULL)
    {
        SERVICELIST_GetCurrentChannelccid(channel_change_status.in_ccid);

        switch (event)
        {
        case AP_EV_EPG_RESTRICTION_PARENTAL_RATING:
            parental_payload = (PL_CA_EVENT_VIEWING_STATUS*)payload;
            if (parental_payload->viewing_problem & CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK)
            {
				channel_change_status.error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_PARENTAL_LOCK;
			}
            status = OK;
            break;

        case AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL:
            blocked_payload = (PL_BLOCKED_STATUS*)payload;
            if (blocked_payload->blocked)
            {
                /* its same as parental lock.*/
				channel_change_status.error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_PARENTAL_LOCK;
            }
            status = OK;
            break;

            case EV_CA_UNKNOWN_CAS:
                channel_change_status.error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_ENCRYPTED;
                status = OK;
                break;

            case EV_CA_CARD_STATUS:
                card_status_payload = (PL_CA_CARD_STATUS*)payload;
                switch(card_status_payload->card_status)
                {
                    case CA_CARD_REMOVED:
                    case CA_CARD_FAILURE:
                    case CA_CARD_INVALID:
                        channel_change_status.error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_ENCRYPTED;
                        status = OK;
                        break;

                    default:
                        break;
                }

            default:
                break;
        }
    }
    else
    {
        NF_ERROR_DBG(("SERVICELIST_HandleCAStatusChange: channel_change_status.video_broadcast_data is NULL"));
    }

    if (channel_change_status.error_state != OIPF_VIDEOBROADCAST_ERRORSTATE_NONE)
    {
        channel_change_status.channel_change_success = slim_false;
        channel_change_status.video_broadcast_data->clbk(&channel_change_status, &(channel_change_status.video_broadcast_data->user_data));
    }
    NF_DBG(("SERVICELIST_HandleCAStatusChange: ccid[%s], event[0x%x], error_state[%d]", channel_change_status.in_ccid, event, channel_change_status.error_state));
    NF_EXIT_DBG(("SERVICELIST_HandleCAStatusChange status [%d]", status));
    return status;
}


/*static functions */
static USHORT ParseHex(UBYTE **pccid)
{
    USHORT ret=0;
    UBYTE numbytes=0;

    while (IS_HEX(**pccid) && (numbytes<4))
    {
        ret*=16;
        ret+=(USHORT)HEX_TO_DEC(**pccid);
        (*pccid)++;
        numbytes++;
    }
    return(ret);
}

static BOOLEAN IsCcidPrefix(const UBYTE* in_ccid)
{
    BOOLEAN found = TRUE;
    UBYTE str_index = 0;
    UBYTE* ccid_prefix = (UBYTE *)CCID_PREFIX;

    while (str_index < CCID_PREFIX_LENGTH)
    {
        if (in_ccid[str_index] != ccid_prefix[str_index])
        {
            found = FALSE;
        }
        str_index++;
    }
    return found;
}


static BOOLEAN IsValidObject(VIDEOBROADCAST_OBJECT_DATA *data)
{
    BOOLEAN is_valid = FALSE;

    if (data != NULL)
    {
        /* In case of multiple instance once the event is received, the data
           has to be validated with the existing list (linked list of data).
           This will be a new implementation */
        /* If an object is destroyed and created immediately, the self post for
           the previous object will be notified with the new object, which creates
           unrequested event notification to application. */
        if (data->is_in_use == TRUE)
        {
            is_valid = TRUE;
        }
    }
    else
    {
        NF_ERROR_DBG(("IsValidObject: data is NULL"));
    }
    return is_valid;
}

#endif

