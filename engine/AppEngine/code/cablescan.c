/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Cable Network Search Module                         *
*  File Name           :  CableScan.c                                         *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Cable Network Search         *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apidld.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_eve.h"
#include "api_ffs.h"
#include "appevent.h"
#include "apimodem.h"
#include "apicontext.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine */
#include "appbase.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "istorage.h"
#include "favourites.h"
#include "blocked.h"
#include "onsim.h"
#include "stream.h"
#include "cablescan.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

/*For Logger*/
#include "applog.h"

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)          EPGE_CABLESCAN_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*
    The below structure will be used to store the single service
    reference form each Home Transport stream through BAT linkage.
    The structure reference *f_home_ts_service* will be update at the
    function UpdateHomeTSServieref. Before accessing *f_home_ts_service*
    it has to get updated through function UpdateHomeTSServieref.
*/
typedef struct
    _HOME_TS_SERVICE_REFERENCE_
    {
        SERVICE_REF svc_ref_home_ts[EPGE_NV_MAX_ENTRY_POINTS];
        USHORT      list_size;
    }HOME_TS_SERVICE_REFERENCE;

static SERVICE_REF f_home_ts;

static HOME_TS_SERVICE_REFERENCE f_home_ts_service = {{{0}}};

static BOOLEAN f_is_home_network_found = FALSE;

static BOOLEAN f_home_ts_nit_acquired;

static STATUS CheckHomeTSUpdateAndStore(void);
static void UpdateHomeTSServiceref(void);
static BOOLEAN isTSRefAddedToCache(SERVICE_REF *serv_ref);
static void StoreHomeTS(_in_ ULONG loc_cache_to_get_home_ts);

static STATUS GetPredefinedDeliveryList(_in_out_ USHORT *max_num_ts,
    _out_ DELIVERY_DESC *dd_list);

static STATUS GetHomeTSDeliveryList(_in_out_ USHORT *max_num_ts,
    _out_ DELIVERY_DESC *dd_list);

static STATUS GetCableDeliveryListFromNetworkConfig(_in_ CABLE_NETWORK_INFO *cable_network_config,
    _in_out_ USHORT *max_num_ts, _out_ DELIVERY_DESC *dd_list);

#ifdef FEATURE_SARFT_SUPPORT
static STATUS GetCableDeliveryListFromApplication(_in_ NETWORK_SEARCH_PARAM *search_param,
    _in_out_ USHORT *max_num_ts, _out_ DELIVERY_DESC *dd_list);
#endif

/******************************** Functions****************************************************/

STATUS ENGAPICableScanGetHomeTSServiceRef(_out_ LOCATOR *serv_loc)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPICableScanGetHomeTSServiceRef"));

    if (serv_loc != NULL)
    {
        if (f_is_home_network_found)
        {
            serv_loc->loc_type  = LOCATOR_TYPE_DVB_SERVICE;
            serv_loc->loc.srv_ref.service_id = f_home_ts.service_id;
            serv_loc->loc.srv_ref.transport_stream_id = f_home_ts.transport_stream_id;
            serv_loc->loc.srv_ref.original_network_id = f_home_ts.original_network_id;
            status = OK;
        }
        else
        {
            EPGE_DBG(("ENGAPICableScanGetHomeTSServiceRef() Home TS not availabe"));
        }
    }
    EPGE_DBG(("ENGAPICableScanGetHomeTSServiceRef status = %d", status));
    EPGE_DBG(("srvid[%d] TSId[%d] NID[%d] ", serv_loc->loc.srv_ref.service_id,
            serv_loc->loc.srv_ref.transport_stream_id, serv_loc->loc.srv_ref.original_network_id));
    EPGE_EXIT_DBG(("ENGAPICableScanGetHomeTSServiceRef"));
    return status;
}

/*********************************** AppEngine Internal Function ***********************************/
STATUS CABLESCAN_SearchInit(_in_ CABLE_NETWORK_INFO *cable_network_config,
    _out_ NETWORK_SEARCH_PARAM *search_param,_in_ BOOLEAN flush)
{
    STATUS  status = ERROR;
    USHORT  dd_index = 0;
    USHORT ts_source_idx = 0;
    USHORT max_ts = 0;
    DELIVERY_DESC *dd_list = NULL;
    SERVICE_REF srv_ref = {0};

    EPGE_ENTRY_DBG(("CABLESCAN_SearchInit"));

    if ((NULL != search_param) && (NULL != cable_network_config) &&
        (search_param->delivery_descriptor_list != NULL))
    {
        dd_list = search_param->delivery_descriptor_list;
        status = OK;
    }

    if (status != OK)
        goto Exit;

    if (flush == TRUE)
    {
        DVBSIM_ClearServices();
    }

    while ((ts_source_idx < TS_SOURCE_MAX) && (dd_index < EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS))
    {
        EPGE_DBG(("CABLESCAN_SearchInit:search_param->use_ts_type[%d] = %d",
            ts_source_idx, search_param->ts_sources[ts_source_idx]));

        max_ts = EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS - dd_index;
        switch (search_param->ts_sources[ts_source_idx])
        {
        case TS_SOURCE_HOME_TS:
            status = GetHomeTSDeliveryList(&max_ts, &dd_list[dd_index]);
            EPGE_DBG(("CABLESCAN_SearchInit: TS_SOURCE_HOME_TS:max_ts[%d]", max_ts));
            break;
        case TS_SOURCE_STORED_SERVICE:
            status = ONSIM_GetDeliveryList(CABLE_DELIVERY_TAG, &max_ts, &dd_list[dd_index]);
            EPGE_DBG(("CABLESCAN_SearchInit: TS_SOURCE_STORED_SERVICE:max_ts[%d]", max_ts));
            break;
        case TS_SOURCE_PRE_DEFINED:
            status = GetPredefinedDeliveryList(&max_ts, &dd_list[dd_index]);
            EPGE_DBG(("CABLESCAN_SearchInit: TS_SOURCE_PRE_DEFINED:max_ts[%d]", max_ts));
            break;
        case TS_SOURCE_APPLICATION:
#ifdef FEATURE_SARFT_SUPPORT
            EPGE_DBG(("CABLESCAN_SearchInit: TS_SOURCE_APPLICATION:max_ts[%d] dd_index[%d]", max_ts, dd_index));
            status = GetCableDeliveryListFromApplication(search_param, &max_ts,
                &dd_list[dd_index]);
#else
            status = GetCableDeliveryListFromNetworkConfig(cable_network_config, &max_ts,
                &dd_list[dd_index]);
#endif
            EPGE_DBG(("CABLESCAN_SearchInit: TS_SOURCE_APPLICATION:max_ts[%d]", max_ts));
            break;
        default:
            EPGE_DBG(("CABLESCAN_SearchInit: Invalid TS type"));
            search_param->ts_sources[ts_source_idx] = TS_SOURCE_INVALID;
            status = ERROR;
            break;
        }

        ts_source_idx++;

        if (status == OK)
            dd_index += max_ts;
    }
    /* If able to get delivery from atleast one source, populating delivery list is success */
    if (dd_index > 0)
        status = OK;

    search_param->delivery_desc_num = dd_index;
    EPGE_DBG((" CABLESCAN_SearchInit: Total num Delivery desc[%d]  status %d",
        search_param->delivery_desc_num, status));

    /* Resetting Scanned Home TS info */
    f_is_home_network_found = FALSE;
    CABLESCAN_SetHomeTS(&srv_ref);
    CABLESCAN_SetHomeTSNITAcquired(FALSE);

Exit:
    EPGE_EXIT_DBG(("CABLESCAN_SearchInit"));
    return status;
}

STATUS CABLESCAN_ProcessHomeTS(void)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("CABLESCAN_ProcessHomeTS"));

    UpdateHomeTSServiceref();
    status = CheckHomeTSUpdateAndStore();

    EPGE_DBG((" CABLESCAN_ProcessHomeTS  status %d", status));
    EPGE_EXIT_DBG(("CABLESCAN_ProcessHomeTS"));
    return status;
}

void CABLESCAN_DoPostProcess(void)
{
    TABLE_TYPE table_type = PMT;
    LINKAGE_REF linkage_ref;
    STATUS status = ERROR;
    BOOLEAN got_nit_bat = FALSE;

    EPGE_ENTRY_DBG(("CABLESCAN_DoPostProcess"));

    /* Reorder the scanned services according to LCN */
    ONSIM_ReOrderScannedServicesAccordingToNIT();

    /*
    * if table type is NIT, it means find HOME TS info in NIT
    * else in BAT */
    CLIENT_GetLinkageDescriptorInfo(&table_type, &linkage_ref);

    if (table_type == NIT)
        status = ENGAPIDvbSimGetSITableLoadStatus(NIT_TABLE_ID, &got_nit_bat);
    else
        status = ENGAPIDvbSimGetSITableLoadStatus(BAT_TABLE_ID, &got_nit_bat);

    EPGE_DBG((" CABLESCAN_DoPostProcess  got_nit_bat %d", got_nit_bat));
    if (status == OK && got_nit_bat == TRUE)
    {
        UpdateHomeTSServiceref();
        StoreHomeTS(LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH);

        if (f_is_home_network_found == FALSE)
        {
            EPGE_DBG((" CABLESCAN_DoPostProcess  Home TS Not Found"));
            /* This block of code has to be implemented */
            /* at the time of enabling the EIT for scanned services*/
        }
        else
        {
            /* Perform NIT Post Processing only if NIT of HomeTS is acquired */
            if (f_home_ts_nit_acquired == TRUE)
            {
                ONSIM_DoNITPostProcessing();
            }
        }
    }

    EPGE_DBG((" CABLESCAN_DoPostProcess  f_is_home_network_found %d, status %d",
        f_is_home_network_found, status));
    EPGE_EXIT_DBG(("CABLESCAN_DoPostProcess"));
}

void CABLESCAN_SetHomeTS(_in_ SERVICE_REF *srv_ref)
{
    EPGE_DBG(("CABLESCAN_SetHomeTS() SrvRef:[%d:%d:%d]", srv_ref->original_network_id,
        srv_ref->transport_stream_id, srv_ref->service_id));
    f_home_ts.original_network_id = srv_ref->original_network_id;
    f_home_ts.transport_stream_id = srv_ref->transport_stream_id;
    f_home_ts.service_id = srv_ref->service_id;
}

void CABLESCAN_SetHomeTSNITAcquired(_in_ BOOLEAN acquired)
{
    f_home_ts_nit_acquired = acquired;
    EPGE_DBG(("CABLESCAN_SetHomeTSNITAcquired() Home TS NIT Acquired:%d",
        f_home_ts_nit_acquired));
}

BOOLEAN CABLESCAN_IsHomeNetworkFound(void)
{
    BOOLEAN is_home_network_found = FALSE;

    EPGE_ENTRY_DBG(("CABLESCAN_IsHomeNetworkFound"));

    is_home_network_found = f_is_home_network_found;
    EPGE_DBG((" CABLESCAN_IsHomeNetworkFound  Home TS  = %d ",is_home_network_found));

    EPGE_EXIT_DBG(("CABLESCAN_IsHomeNetworkFound"));
    return is_home_network_found;
}

/*********************************** static Function ***********************************/

/* Function to check any changes on Home TS, if changes found then update the persistent store accordingly */
static STATUS CheckHomeTSUpdateAndStore(void)
{
    STATUS    status               = OK;
    USHORT    home_ts_index_new    = 0;
    USHORT    home_ts_index_old    = 0;
    USHORT    nv_num_of_home_ts_ref   = 0;
    BOOLEAN   home_ts_desc_changed = FALSE;
    BOOLEAN curr_home_ts_changed = FALSE;
    NVRAM_HOME_TS_REF home_ts_ref[EPGE_NV_MAX_ENTRY_POINTS] = {{0}};
    USHORT entry_point_index;
    ULONG front_end_type = INVALID_FRONTEND;

    f_is_home_network_found = TRUE;

    /* If new home ts list size is zero don't touch stored info */
    if (!f_home_ts_service.list_size)
        goto Exit;

    for (home_ts_index_old = 0; (home_ts_index_old < EPGE_NV_MAX_ENTRY_POINTS);
        home_ts_index_old++)
    {
        status = STORAGE_GetHomeTSRef(
            &(home_ts_ref[home_ts_index_old]), home_ts_index_old);
        if (status == OK &&
            (home_ts_ref[home_ts_index_old].ts_id != INVALID_TS_ID) &&
            (home_ts_ref[home_ts_index_old].nw_id != INVALID_NW_ID))
        {
            nv_num_of_home_ts_ref++;
        }
    }

    if (nv_num_of_home_ts_ref != f_home_ts_service.list_size)
    {
        home_ts_desc_changed = TRUE;
    }
    else
    {
        for (home_ts_index_old = 0; (home_ts_index_old < nv_num_of_home_ts_ref) &&
            (home_ts_desc_changed == FALSE); home_ts_index_old++)
        {
            for (home_ts_index_new = 0;
                (home_ts_index_new < f_home_ts_service.list_size);
                home_ts_index_new++)
            {
                if (home_ts_ref[home_ts_index_old].ts_id ==
                    f_home_ts_service.svc_ref_home_ts[home_ts_index_new].transport_stream_id &&
                    home_ts_ref[home_ts_index_old].nw_id ==
                    f_home_ts_service.svc_ref_home_ts[home_ts_index_new].original_network_id)
                {
                    break;
                }
            }

            if (home_ts_index_new == f_home_ts_service.list_size)
            {
                home_ts_desc_changed = TRUE;
            }
        }
    }

    EPGE_DBG((" CheckHomeTSUpdateAndStore  home_ts_desc_changed [%d] ", home_ts_desc_changed));

    if (home_ts_desc_changed == TRUE)
    {
        ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);
        status = ENGAPIStorageGetStartupEntryPointIndex(&entry_point_index,
            front_end_type);
        if (status == OK)
        {
            /*check if our currently tuned Home TS has got changed.*/
            for (home_ts_index_new = 0;
                (home_ts_index_new < f_home_ts_service.list_size);
                home_ts_index_new++)
            {
                if (home_ts_ref[entry_point_index].ts_id ==
                    f_home_ts_service.svc_ref_home_ts[home_ts_index_new].transport_stream_id &&
                    home_ts_ref[entry_point_index].nw_id ==
                    f_home_ts_service.svc_ref_home_ts[home_ts_index_new].original_network_id)
                {
                    break;
                }
            }
            if (home_ts_index_new == f_home_ts_service.list_size)
            {
                curr_home_ts_changed = TRUE;
            }
        }
        EPGE_DBG((" CheckHomeTSUpdateAndStore  curr_home_ts_changed [%d] ", curr_home_ts_changed));

        if (TRUE == curr_home_ts_changed)
        {
            /*Now the currently tuned Home TS has got changed.In the new Home TS descriptor list, we don't
            * know the exact homeTS where we shall be locked. So by default, assume the first HomeTS
            * in the descriptor and next NTWK/HomeTS scan shall take care of locking to proper one.*/
            home_ts_index_new = 0;
        }
        CABLESCAN_SetHomeTS(&f_home_ts_service.svc_ref_home_ts[home_ts_index_new]);
        StoreHomeTS(LOCATOR_CACHE_TYPE_DVB_FTA_STORED);
    }

Exit:
    EPGE_DBG((" CheckHomeTSUpdateAndStore  status %d", status));
    return status;
}

void CABLESCAN_UpdateTSServiceRef(_in_ PL_SEARCH_MODE_TS_FOUND_EX *payload)
{
    STATUS                      status              = ERROR;
    UBYTE                       list_index          = 0;
    USHORT                      ts_index            = 0;
    USHORT                      max_ts              = 0;
    DELIVERY_DESC               delivery_desc       = {0};
    BOOLEAN                     is_true             = FALSE;
    CLIENT_NETWORK_INFO         client_net_info     = {{0}};
    USHORT                      network_id          = CLIENT_GetPrimaryBroadcasterNetworkId();
    NVRAM_HOME_TS_REF           nvram_home_ts_ref   = {0};
    TRANSPORT_STREAM            transport_stream    = {{0}};
    ULONG front_end_type = INVALID_FRONTEND;

    EPGE_DBG((" CABLESCAN_UpdateTSServiceRef before update f_home_ts_service.list_size %d",
        f_home_ts_service.list_size));

    /* If list size is greater then max num of entry points in NVRAM then return
    from this function */
    if (f_home_ts_service.list_size >= EPGE_NV_MAX_ENTRY_POINTS)
        return;

    status = ENGAPIOnSimGetClientNetworkInfo(network_id, &client_net_info);
    max_ts = client_net_info.num_transponder;
    ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);
    delivery_desc.tag = TRANSPORTSTREAM_GetEntryPointTypeFromFrontEndType(front_end_type);
    /* Update TS Ref If delivery descriptor matches with client.h */
    for (ts_index = 0; ts_index < max_ts && !is_true;
        ts_index++)
    {
        status = CLIENT_getDefaultTuningData(ts_index, &delivery_desc);
        if (status == OK)
        {
            TRANSPORTSTREAM_CompareDeliveryDescriptor(&payload->found, &delivery_desc, &is_true);
        }
    }

    if (is_true)
    {
        EPGE_DBG(("ProcessNewTSFoundEx: delivery desc is matching"));
        status = ENGAPIStorageGetTransportStream(ts_index, &transport_stream,
            front_end_type);
        list_index = f_home_ts_service.list_size;
        f_home_ts_service.svc_ref_home_ts[list_index].transport_stream_id = payload->transport_stream_id;
        f_home_ts_service.svc_ref_home_ts[list_index].original_network_id = payload->original_network_id;
        nvram_home_ts_ref.ts_id = f_home_ts_service.svc_ref_home_ts[list_index].transport_stream_id;
        nvram_home_ts_ref.nw_id = f_home_ts_service.svc_ref_home_ts[list_index].original_network_id;
        status |= STORAGE_SetHomeTSRef(&nvram_home_ts_ref, list_index);
        memcpy(&(transport_stream.ts_delivery_descriptor), &delivery_desc,
            sizeof(DELIVERY_DESC));
        status |= ENGAPIStorageSetTransportStream (list_index, &transport_stream);
        f_home_ts_service.list_size++;
    }
}

static void UpdateHomeTSServiceref(void)
{
    STATUS              status              = ERROR;
    DESC_INPUT_DATA     desc_input          = {0};
    LINKAGE_REF         linkage_ref         = {0};
    UBYTE               info_buffer[sizeof(SERVICE_REF)];
    USHORT              info_buffer_length  = 0;
    USHORT              desc_index          = 1;
    SERVICE_REF         srv_ref             = {0};
    TABLE_TYPE          table_type;

    status = CLIENT_GetLinkageDescriptorInfo(&table_type, &linkage_ref);

    EPGE_DBG((" UpdateHomeTSServiceref  before update f_home_ts_service.list_size %d",
        f_home_ts_service.list_size));

    if ((status != OK) || (f_home_ts_service.list_size > EPGE_NV_MAX_ENTRY_POINTS)
        || (linkage_ref.linkage_type == LINKAGE_TYPE_UNKNOWN))
    {
        goto Exit;
    }

    if (table_type == BAT)
    {
        USHORT bouquet_id = 0;

        VIDEOGUARD_GetBouquetID(&bouquet_id);
        linkage_ref.bat_nit_id = bouquet_id;
        EPGE_DBG((" UpdateHomeTSServiceref  bouquet_id 0x%x", bouquet_id));
    }
    else if (table_type == NIT)
    {
        /* invalid id, core will search in all available NITs */
        linkage_ref.bat_nit_id = 0;

    }

    desc_input.tag              = LOCATE_LINKAGE_REF;
    desc_input.type.linkage_ref = &linkage_ref;
    f_home_ts_service.list_size = 0;

    while (status == OK && f_home_ts_service.list_size < EPGE_NV_MAX_ENTRY_POINTS)
    {
        desc_input.desc_num = desc_index;
        info_buffer_length = sizeof(SERVICE_REF);
        status = APIGetDescriptor(LINKAGE_DESC_TAG, table_type, (ULONG)0,
            desc_input, &(info_buffer[0]), &info_buffer_length);

        EPGE_DBG((" UpdateHomeTSServiceref  table_type 0x%x status:%d",
            table_type, status));

        if (status == OK && info_buffer_length == sizeof(SERVICE_REF))
        {
            info_buffer_length          = 0;
            srv_ref.transport_stream_id = APPBASE_RetrieveShortFromBytes(
                &(info_buffer[0]), &info_buffer_length);
            srv_ref.original_network_id = APPBASE_RetrieveShortFromBytes(
                &(info_buffer[0]), &info_buffer_length);
            srv_ref.service_id          = APPBASE_RetrieveShortFromBytes(
                &(info_buffer[0]), &info_buffer_length);
            if (isTSRefAddedToCache(&srv_ref) == FALSE)
            {
                EPGE_DBG(("HOME TS original_network_id:%d, TS_id:%d, service_id:%d",
                    srv_ref.original_network_id, srv_ref.transport_stream_id,
                    srv_ref.service_id));
                f_home_ts_service.svc_ref_home_ts[f_home_ts_service.list_size] =
                    srv_ref;
                f_home_ts_service.list_size++;
            }
            desc_index++;
        }
    }

Exit:
    EPGE_DBG(("UpdateHomeTSServiceref: status %d, after update f_home_ts_service.list_size %d",
        status, f_home_ts_service.list_size));
}

static BOOLEAN isTSRefAddedToCache(SERVICE_REF *serv_ref)
{
    USHORT srv_ref_index = 0;
    BOOLEAN is_added = FALSE;

    for(srv_ref_index = 0;(srv_ref_index < f_home_ts_service.list_size) &&
        (srv_ref_index < EPGE_NV_MAX_ENTRY_POINTS) ; ++srv_ref_index)
    {
        if((serv_ref->transport_stream_id == f_home_ts_service.svc_ref_home_ts[srv_ref_index].transport_stream_id) &&
            (serv_ref->original_network_id == f_home_ts_service.svc_ref_home_ts[srv_ref_index].original_network_id))
        {
            is_added = TRUE;
            break;
        }
    }
    EPGE_DBG((" isTSRefAddedToCache: is already added [%d]", is_added));
    return is_added;
}

static void StoreHomeTS(_in_ ULONG loc_cache_to_get_home_ts)
{
    STATUS status = ERROR;
    USHORT ts_index = 0;
    USHORT loop_index = 0;
    USHORT num_of_home_ts = 0;
    LOCATOR serv_loc = {0};
    TRANSPORT_STREAM transport_stream = {{0}};
    NVRAM_HOME_TS_REF nvram_home_ts_ref = {0};
    ONS_SERVICE_INFO home_ts_info = {{{0}}};
    TABLE_TYPE table_type = 0;
    LINKAGE_REF linkage_ref = {0};
    ULONG front_end_type = INVALID_FRONTEND;

    EPGE_DBG((" StoreHomeTS"));

    CLIENT_GetLinkageDescriptorInfo(&table_type, &linkage_ref);
    ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);

    for (loop_index = 0, ts_index = 0; (loop_index < EPGE_NV_MAX_ENTRY_POINTS) &&
        (loop_index < f_home_ts_service.list_size); loop_index++)
    {
        if (linkage_ref.linkage_type == LINKAGE_TYPE_UNKNOWN)
        {
            status = STORAGE_GetHomeTSRef(&nvram_home_ts_ref, ts_index);
            if (status == OK)
            {
                num_of_home_ts++;
            }
        }
        else
        {
            serv_loc.extra_info.cache_info.cache_type = loc_cache_to_get_home_ts;
            serv_loc.extra_info.cache_info.cache_index = 0;
            serv_loc.loc.srv_ref = f_home_ts_service.svc_ref_home_ts[loop_index];

            status = ENGAPIOnSimGetOtherNetworkServiceInfo(&serv_loc, &home_ts_info);
            /* If the Service ref is present in scan list then corresponding TS will be Home TS */
            if (status == OK)
            {
                num_of_home_ts++;
                status = ENGAPIStorageGetTransportStream(ts_index, &transport_stream,
                    front_end_type);
            }

            if (status == OK)
            {
                memcpy(&(transport_stream.ts_delivery_descriptor),
                    &(home_ts_info.desc_info.desc), sizeof(DELIVERY_DESC));
                nvram_home_ts_ref.ts_id =
                    home_ts_info.epg_svc_info.serv_locator.loc.srv_ref.transport_stream_id;
                nvram_home_ts_ref.nw_id =
                    home_ts_info.epg_svc_info.serv_locator.loc.srv_ref.original_network_id;
                status = STORAGE_SetHomeTSRef(&nvram_home_ts_ref, ts_index);
                status |= ENGAPIStorageSetTransportStream (ts_index, &transport_stream);
            }
        }
        if (status == OK)
        {
            if ((f_home_ts.original_network_id == nvram_home_ts_ref.nw_id) &&
                (f_home_ts.transport_stream_id == nvram_home_ts_ref.ts_id))
            {
                ENGAPIStorageSetStartupEntryPointIndex(ts_index, front_end_type);
            }
            ts_index++;
        }
    }

    if (num_of_home_ts > 0)
    {
        if ((f_home_ts_service.list_size > 0)  && (status == OK))
        {
            /* Set the remaining to invalid, so that we can calculate the valid entry later */
            for (; ts_index < EPGE_NV_MAX_ENTRY_POINTS; ts_index++)
            {
                nvram_home_ts_ref.ts_id = INVALID_TS_ID;
                nvram_home_ts_ref.nw_id = INVALID_NW_ID;
                status = STORAGE_SetHomeTSRef(&nvram_home_ts_ref, ts_index);
            }
        }
        f_is_home_network_found = TRUE;
    }

    EPGE_DBG((" StoreHomeTS num_of_home_ts %d, f_is_home_network_found %d",
        num_of_home_ts, f_is_home_network_found));
}

static STATUS GetHomeTSDeliveryList(_in_out_ USHORT *max_num_ts, _out_ DELIVERY_DESC *dd_list)
{
    STATUS status = ERROR;
    USHORT entry_point_index = 0;
    USHORT ts_index = 0;
    USHORT nv_read_index = 0;
    NVRAM_HOME_TS_REF home_ts_ref;
    ULONG front_end_type = INVALID_FRONTEND;

    ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);
    status = ENGAPIStorageGetStartupEntryPointIndex(&entry_point_index,
        front_end_type);
    if (status == OK)
    {
        status = STORAGE_GetHomeTSRef(&home_ts_ref, entry_point_index);
        if ((status == OK) && (home_ts_ref.ts_id != INVALID_TS_ID) && (home_ts_ref.nw_id != INVALID_NW_ID))
        {
            status = ENGAPIStorageGetDeliveryDescriptor(entry_point_index,
                &(dd_list[ts_index]), front_end_type);
            ts_index++;
        }
    }

    for (;status == OK && ts_index < *max_num_ts &&
        nv_read_index < EPGE_NV_MAX_ENTRY_POINTS; nv_read_index++)
    {
        if (nv_read_index != entry_point_index)
        {
            status = STORAGE_GetHomeTSRef(&home_ts_ref, nv_read_index);
            if ((status == OK) && (home_ts_ref.ts_id != INVALID_TS_ID) && (home_ts_ref.nw_id != INVALID_NW_ID))
            {
                status = ENGAPIStorageGetDeliveryDescriptor (nv_read_index,
                    &(dd_list[ts_index]), front_end_type);
            }
            else
            {
                break;
            }
            ts_index++;
        }
    }
    *max_num_ts = ts_index;
    EPGE_DBG(("GetHomeTSDeliveryList: max num of TS [%d] status[%d]", *max_num_ts, status));

    return status;
}

static STATUS GetPredefinedDeliveryList(_in_out_ USHORT *max_num_ts,
    _out_ DELIVERY_DESC *dd_list)
{
    STATUS status = ERROR;
    USHORT network_id = CLIENT_GetPrimaryBroadcasterNetworkId();
    USHORT dd_index = 0;
    CLIENT_NETWORK_INFO client_net_info = {{0}};

    status = ENGAPIOnSimGetClientNetworkInfo(network_id, &client_net_info);
    if (status == OK)
    {
        *max_num_ts = *max_num_ts < client_net_info.num_transponder? *max_num_ts: client_net_info.num_transponder;

        for (dd_index = 0; dd_index < *max_num_ts; dd_index++)
        {
            memcpy(&(dd_list[dd_index]), &((client_net_info.ts_list[dd_index]).ts_delivery_descriptor),
                sizeof(DELIVERY_DESC));
        }
    }

    *max_num_ts = dd_index;
    EPGE_DBG(("GetPredefinedDeliveryList:max num of TS [%d] status[%d]",
        *max_num_ts, status));

    return status;
}

static STATUS GetCableDeliveryListFromNetworkConfig(_in_ CABLE_NETWORK_INFO *cable_network_config,
    _in_out_ USHORT *max_num_ts, _out_ DELIVERY_DESC *dd_list)
{
    ULONG   freq = 0;
    USHORT  mod_index = 0;
    USHORT  dd_index = 0;
    USHORT  symrate_index = 0;

    for (freq = cable_network_config->start_freq; (dd_index < *max_num_ts) &&
        (freq <= cable_network_config->end_freq); freq += cable_network_config->step_freq)
    {
        for ( symrate_index = 0; (dd_index <*max_num_ts) &&
            (symrate_index < cable_network_config->sym_rate_len); symrate_index++)
        {
            for (mod_index = 0; (dd_index < *max_num_ts) &&
                (mod_index < cable_network_config->mod_len); mod_index++)
            {
                dd_list[dd_index].tag                         = CABLE_DELIVERY_TAG;
                dd_list[dd_index].network.cable.frequency     = APPBASE_ConvertDecimalToBCD(freq);
                dd_list[dd_index].network.cable.symbol_rate   = APPBASE_ConvertDecimalToBCD(
                    cable_network_config->sym_rate[symrate_index]);
                dd_list[dd_index].network.cable.modulation    = cable_network_config->modulation[mod_index];
                dd_list[dd_index].network.cable.FEC_inner     = cable_network_config->FEC_inner;
                dd_list[dd_index].network.cable.FEC_outer     = cable_network_config->FEC_outer;
                dd_index++;
            }
        }
        if (cable_network_config->step_freq == 0)
            break;
    }

    *max_num_ts = dd_index;
    EPGE_DBG(("GetCableDeliveryListFromNetworkConfig:max num of TS[%d]", *max_num_ts));

    return OK;
}

#ifdef FEATURE_SARFT_SUPPORT
static STATUS GetCableDeliveryListFromApplication(_in_ NETWORK_SEARCH_PARAM *search_param,
    _in_out_ USHORT *max_num_ts, _out_ DELIVERY_DESC *dd_list)
{
     USHORT  idx = 0;

     for (idx = 0; idx < search_param->delivery_desc_num; idx++)
     {
         dd_list[idx].tag                         = CABLE_DELIVERY_TAG;
         dd_list[idx].network.cable.frequency     = APPBASE_ConvertDecimalToBCD(
            search_param->delivery_descriptor_list[idx].network.cable.frequency);
         dd_list[idx].network.cable.symbol_rate   = APPBASE_ConvertDecimalToBCD(
             search_param->delivery_descriptor_list[idx].network.cable.symbol_rate);

         EPGE_DBG(("GetCableDeliveryListFromApplication:dd_index[%d]", idx));
     }
	 *max_num_ts = idx;
     EPGE_DBG(("GetCableDeliveryListFromApplication:max num of TS[%d]", *max_num_ts));

	return OK;
}
#endif

