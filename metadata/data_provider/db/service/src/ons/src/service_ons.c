/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : SERVICE
*  File Name            : service_ons.c
*  Author               : Devendhiran S
*  Originated           : 03-Dec-2013
*
*  Description          : Handles ONS (Other Network Service) data population

*******************************************************************************/
#ifdef __cplusplus
    extern "C" {
#endif

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>

/* General Includes */
#include "type.h"
#include "xtvtypes.h"
#include "device.h"

/* API Includes */
#include "apitype.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidbm.h"
#include "locator.h"
#include "service_common.h"

/* CMCF Includes */
#include "system_common.h"

/* Service includes */
#include "dp_api.h"
#include "dp_common.h"
#include "dp_internal.h"
#include "db_client_api.h"
#include "service_db_cfg.h"
#include "service_cfg.h"
#include "service_internal.h"
#include "service_db.h"
#include "service_onsdb.h"
#include "service_onsutil.h"
#include "service_log.h"
#include "service_ons.h"
#include "service_onsdb.h"
#include "client_cfg.h"
#include "transportstream.h"
#include "networksearch.h"

/* AppEngine includes */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "xtvsim.h"
#include "x37_priorities.h"
#include "x37_pvr.h"
#include "apicagen.h"
#include "apicontext.h"
#include "apidld.h"
#include "epgads.h"
#include "gimtypes.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "states.h"
#include "onsim.h"
#include "favourites.h"
#include "system.h"
#include "streamstate.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "navitypes.h"
#include "naviapi.h"
#include "dlna.h"
#include "clientdef.h"
#include "db_onsim.h"
#include "dp_cfg.h"


typedef struct _SCAN_DELIVERY_INFO
{
    SCAN_DELIVERY_LIST desc_list[EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED];
    USHORT descriptor_count;
    USHORT service_count; /* Added temporarily */
} SCAN_DELIVERY_INFO;

/* Static variables */
static SCAN_DELIVERY_INFO f_scan_info;

#ifdef FEATURE_SATELLITE_SUPPORT
static USHORT f_search_ts_id = 0;
#endif /* FEATURE_SATELLITE_SUPPORT */

/* Static functions */
static void ProcessNewChannel(CHANNEL_INFO_EX *pl, SCAN_RESULT *scan_result);

static STATUS HandleNewChannelFound(CHANNEL_INFO_EX *payload, UBYTE scan_mode,
        SCAN_RESULT *result);

static BOOLEAN CheckIfFilterMatches(DVB_CHANNEL_INFO *dvb_info, UBYTE scan_mode);

static USHORT GetDescriptorCountScanned(void);

static USHORT GetServiceCountScanned(void);

static void UpdateDeliveryOnChannelFound(USHORT desc_index,
        USHORT ts_id, USHORT on_id, ULONG *delivery_type, uint32_t *delivery_id);

#ifdef FEATURE_SATELLITE_SUPPORT
static USHORT GenerateSingleScanTSID(_in_ DELIVERY_DESC *tuning_data);

static STATUS NewSatelliteTsFound(_in_ DELIVERY_DESC *desc,
    _in_ NETWORK_SEARCH_SCAN_TYPE scan_type);

static BOOLEAN IsTransportStreamStored(_in_ DELIVERY_DESC *tuning_data,
    _out_ USHORT *found_ts_id);

static BOOLEAN IsExcludeScannedServices(_in_ USHORT scanned_network_id);

static USHORT GetTotalDeliveryCount(_in_ ULONG count_mask);

static DELIVERY_TYPE GetStoredDeliveryType(UBYTE delivery_tag);
#endif /* FEATURE_SATELLITE_SUPPORT */

/* Public functions */
SYSTEM_STATUS DBS_ONS_ProcessNewTsFound(void *payload, bool *notify)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    STATUS status = ERROR;
    PL_SEARCH_MODE_TS_FOUND *new_ts_info = NULL;
    SCAN_DELIVERY_LIST *scan_desc = NULL;
    USHORT network_id = 0;
    USHORT num_network_ts = 0;

    DBS_DECLARE_FUNCTION("DBS_ONS_ProcessNewTsFound");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO1(("search_type[%d]", g_dp_configurations.network_scan.search_type));
    if (g_dp_configurations.network_scan.search_type == NETWORK_SEARCH_TYPE_OTHER)
    {
        if ((NULL == payload) ||
            (GetDescriptorCountScanned() >= EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED))
        {
            DBS_LOG_ERROR(("Payload is NULL or Max Limit[%d] Reached",
                    GetDescriptorCountScanned()));
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            return_status = DP_API_STATUS_OK;

            scan_desc = &f_scan_info.desc_list[f_scan_info.descriptor_count];
            memset(scan_desc, 0, sizeof(SCAN_DELIVERY_LIST));

            new_ts_info = (PL_SEARCH_MODE_TS_FOUND *)payload;

            DBS_LOG_INFO3(("Delivery Tag:%d", new_ts_info->found.tag));

            ONSIM_GetNetworkInfo(&network_id, &num_network_ts);
            if (new_ts_info->found.tag == SATELLITE_DELIVERY_TAG)
            {
#ifdef FEATURE_SATELLITE_SUPPORT
                NewSatelliteTsFound(&new_ts_info->found,
                    g_dp_configurations.network_scan.scan_type);
                /* NewSatelliteTsFound API will generate the TS ID and will be
                   stored in f_search_ts_id */
                scan_desc->desc_info.srv_ref.transport_stream_id = f_search_ts_id;
                scan_desc->desc_info.srv_ref.original_network_id =
                    CLIENT_NIT_OTHER_NETWORK_ID;
                scan_desc->desc_info.satellite_id = network_id;
                status = OK;
#endif /* FEATURE_SATELLITE_SUPPORT */
            }
            else
            {
                status = OK;
            }

            if (status == OK)
            {
                *notify = TRUE;
                scan_desc->desc_info.desc = new_ts_info->found;
                f_scan_info.descriptor_count ++;
            }
        }
    }
    else
    {
        return_status = DP_API_STATUS_OK;
        *notify = TRUE;
    }
    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_ONS_ProcessNewTsFoundEx(void *payload, bool *notify)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    STATUS status = ERROR;
    PL_SEARCH_MODE_TS_FOUND_EX *new_ts_info = NULL;
    SCAN_DELIVERY_LIST *scan_desc = NULL;
    TABLE_TYPE table_type = 0;
    LINKAGE_REF linkage_ref = {0};
#ifdef FEATURE_SATELLITE_SUPPORT
    USHORT network_id = 0;
    USHORT num_network_ts = 0;
#endif /* FEATURE_SATELLITE_SUPPORT */

    DBS_DECLARE_FUNCTION("DBS_ONS_ProcessNewTsFoundEx");
    DBS_LOG_FN_ENTRY();

    if (g_dp_configurations.network_scan.search_type == NETWORK_SEARCH_TYPE_OTHER)
    {
        if ((NULL == payload) ||
            (GetDescriptorCountScanned() >= EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED))
        {
            DBS_LOG_ERROR(("Payload is NULL or Max Limit[%d] Reached",
                    GetDescriptorCountScanned()));
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            return_status = DP_API_STATUS_OK;

            scan_desc = &f_scan_info.desc_list[f_scan_info.descriptor_count];
            memset(scan_desc, 0, sizeof(SCAN_DELIVERY_LIST));

            new_ts_info = (PL_SEARCH_MODE_TS_FOUND_EX *)payload;

            DBS_LOG_INFO3(("DBS_ONS_ProcessNewTsFoundEx: Delivery Tag:%d",
                new_ts_info->found.tag));

            if (new_ts_info->found.tag == SATELLITE_DELIVERY_TAG)
            {
#ifdef FEATURE_SATELLITE_SUPPORT
                ONSIM_GetNetworkInfo(&network_id, &num_network_ts);

                NewSatelliteTsFound(&new_ts_info->found,
                    g_dp_configurations.network_scan.scan_type);
                /* NewSatelliteTsFound API will generate the TS ID and will be
                   stored in f_search_ts_id */
                scan_desc->desc_info.srv_ref.transport_stream_id = f_search_ts_id;
                scan_desc->desc_info.srv_ref.original_network_id =
                    CLIENT_NIT_OTHER_NETWORK_ID;
                scan_desc->desc_info.satellite_id = network_id;
#endif /* FEATURE_SATELLITE_SUPPORT */
            }
            else
            {
                CLIENT_GetLinkageDescriptorInfo(&table_type, &linkage_ref);
#ifdef FEATURE_CABLESCAN
                if (linkage_ref.linkage_type == LINKAGE_TYPE_UNKNOWN)
                {
                    CABLESCAN_UpdateTSServiceRef(new_ts_info);
                }
#endif /* FEATURE_CABLESCAN */
                scan_desc->desc_info.srv_ref.transport_stream_id =
                    new_ts_info->transport_stream_id;
                scan_desc->desc_info.srv_ref.original_network_id =
                    new_ts_info->original_network_id;
                scan_desc->desc_info.satellite_id = 0;
            }

            scan_desc->desc_info.desc = new_ts_info->found;
            scan_desc->desc_info.signal_quality = new_ts_info->signal_quality.signal_margin;
            scan_desc->desc_info.signal_strength = new_ts_info->signal_quality.signal_level;
            scan_desc->usage_count = 0;

            *notify = TRUE;
            status = OK;
        }
    }
    else
    {
        return_status = DP_API_STATUS_OK;
        *notify = TRUE;
    }
    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_ONS_ProcessNewChannelFound(
                        void *payload,
                        DBS_PL_APP_NEW_CHANNEL_FOUND *app_new_channel_payload,
                        bool *notify)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    CHANNEL_INFO_EX ch_info_ex = {{{0}},0};
#ifdef CHANNEL_FOUND_EVENT_ROLLBACK
    CHANNEL_INFO*    ch_info = NULL;
#endif
    PL_NEW_CHANNEL_DEFINITION_EX *new_channel =
                (PL_NEW_CHANNEL_DEFINITION_EX *)payload;
    USHORT ch_index = 0;

    DBS_DECLARE_FUNCTION("DBS_ONS_ProcessNewChannelFound");
    DBS_LOG_FN_ENTRY();

    if (g_dp_configurations.network_scan.search_type == NETWORK_SEARCH_TYPE_OTHER)
    {
        if ((NULL == payload) || (new_channel->no_of_services == 0))
        {
            DBS_LOG_ERROR(("Payload is NULL Or Invalid payload received"));
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            DBS_LOG_INFO3(("no_of_services[%d]", new_channel->no_of_services));

            app_new_channel_payload->scan_result = (SCAN_RESULT *)
                DP_Malloc(sizeof(SCAN_RESULT) * new_channel->no_of_services);

            if (NULL != app_new_channel_payload->scan_result)
            {
                memset(app_new_channel_payload->scan_result,
                        0x00,
                        (sizeof(SCAN_RESULT) * new_channel->no_of_services));
                app_new_channel_payload->no_of_services = new_channel->no_of_services;

                for (; ch_index < new_channel->no_of_services; ch_index ++)
                {
#ifdef CHANNEL_FOUND_EVENT_ROLLBACK
                    ch_info = (CHANNEL_INFO *)(new_channel->service_list_buff) + ch_index;
                    ConvertOldToNewChannelInfo(ch_info, &ch_info_ex);
#else
                    memcpy(&ch_info_ex,
                        (CHANNEL_INFO_EX*)(new_channel->service_list_buff) + ch_index,
                        sizeof(CHANNEL_INFO_EX));
#endif
                    DBS_LOG_INFO3(("service_no[%d] service_name[%s]", ch_index,
                            ch_info_ex.ch_info.dvb_info_ex.short_name));

                    ProcessNewChannel(&ch_info_ex,
                        (app_new_channel_payload->scan_result + ch_index));
                }
                return_status = DP_API_STATUS_OK;
                DBS_DB_CommitTransaction(TRUE);
            }
            else
            {
                DBS_LOG_WARN(("Malloc failed"));
            }
        }
    }
    else
    {
        return_status = DP_API_STATUS_OK;
        *notify = TRUE;
    }

    *notify = TRUE;

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

void DB_ONS_FlushScanList(void)
{
    f_scan_info.descriptor_count = 0;
    f_scan_info.service_count = 0; // Need to flush DB records

    DBS_DB_ONSFlushScanList();
}

DELIVERY_DESC_INFO *DBS_ONS_GetDeliveryDescriptor(uint16_t descriptor_index)
{
    DELIVERY_DESC_INFO *desc_info = NULL;
    if (descriptor_index < EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED)
    {
        desc_info = &(f_scan_info.desc_list[descriptor_index].desc_info);
    }
    return desc_info;
}

/* Internal functions */
static USHORT GetDescriptorCountScanned(void)
{
    return f_scan_info.descriptor_count;
}

static USHORT GetServiceCountScanned(void)
{
    uint16_t service_count = 0;
#if 0
    DBS_GET_NUM_SERVICE_FILTER filter = {{0},};

    filter.flags_which_set = BIT_IN_3RD_PARTY_SCAN;
    filter.fetch_type_mask = SERVICE_FETCH_MASK_FLAGS_WHICH_SET;
    DBS_DB_GetNumberOfService(&filter, &service_count);
#else
    service_count = f_scan_info.service_count;
#endif
    return service_count;
}

#ifdef FEATURE_SATELLITE_SUPPORT
static BOOLEAN IsExcludeScannedServices(USHORT scanned_network_id)
{
    STATUS status = ERROR;
    USHORT local_index = 0;
    USHORT num_of_item = 0;
    USHORT *scan_exclude_network_id = NULL;
    BOOLEAN exclude_scanned_services = FALSE;

    DBS_DECLARE_FUNCTION("IsExcludeScannedServices");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("IsExcludeScannedServices: scanned_network_id[%u]",
            scanned_network_id));

    status = CLIENT_GetServiceScanExcludeNetworkID(&num_of_item,
                &scan_exclude_network_id);
    DBS_LOG_INFO3(("IsExcludeScannedServices: status[%u], num_of_item[%u]",
                status, num_of_item));
    if (status == OK)
    {
        for (local_index = 0; local_index < num_of_item; local_index ++)
        {
            if (scan_exclude_network_id[local_index] == scanned_network_id)
            {
                exclude_scanned_services = TRUE;
                break;
            }
        }
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return exclude_scanned_services;
}

/* Generates the transport stream id for a single scan.
   Implementation of CQ168251.
   ---------------------------
 - Transport stream id needs to be generated before every single scan which is
   unique to a given transport stream.

 - If the transport stream has been searched for earlier, then the same tsid is
   used. Else, a new transport stream id is generated which is one greater than
   the last tsid used.

 - In case of the overflow of the tsid (65530), the tsid is reset to the default
   value and all the stored services are removed starting a fresh scan.

*/
static USHORT GenerateSingleScanTSID(DELIVERY_DESC *tuning_data)
{
    USHORT          last_tsid           = 0;
    DELIVERY_DESC   delivery_desc       = {0};
    BOOLEAN         compare             = FALSE;
    DELIVERY_TYPE   delivery_type       = DELIVERY_TYPE_MAX;
    STATUS          status              = ERROR;
    USHORT          ts_id               = 0;
    USHORT          network_id          = 0;
    USHORT          num_ons_ts          = 0;
    USHORT          generated_ts_id   = 0;
    BOOLEAN         is_tsid_generated = FALSE;

    DBS_DECLARE_FUNCTION("GenerateSingleScanTSID");
    DBS_LOG_FN_ENTRY();

    delivery_type = GetStoredDeliveryType(tuning_data->tag);
    num_ons_ts = GetTotalDeliveryCount(MASK_DELIVERY_COUNT_ALL);

    status = ONSDB_DeliveryIteratorInit(delivery_type);
    if (status == OK)
    {
        while ((status =/*intentional*/ ONSDB_DeliveryIteratorNext(&ts_id,
                &network_id, &delivery_desc)) == OK)
        {
            if(ts_id > last_tsid)
            {
                last_tsid = ts_id;
            }

            ONSUTIL_CompareSATDeliveryDescriptor(&delivery_desc,
                &tuning_data[0], &compare);

            if (compare == TRUE)
            {
                /* Transport stream already present, reuse the existing tsid */
                generated_ts_id = ts_id;
                is_tsid_generated = TRUE;
                break;
            }
        }
    }

    if (is_tsid_generated == FALSE)
    {
        if (last_tsid == OTHER_NETWORKS_MAX_TSID)
        {
            /* tsid reached max range, so reset tsid and remove all stored services*/
            last_tsid = OTHER_NETWORKS_DEFAULT_TSID;
            ENGAPIOnSimResetOtherNetworkServices();
        }

        if (num_ons_ts > 0 && generated_ts_id < last_tsid)
        {
            if (OTHER_NETWORKS_DEFAULT_TSID > (last_tsid + 1))
            {
                generated_ts_id = OTHER_NETWORKS_DEFAULT_TSID;
            }
            else
            {
                generated_ts_id = (last_tsid + 1);
            }
        }
        else
        {
            /* There are no stored services  */
            generated_ts_id = OTHER_NETWORKS_DEFAULT_TSID;
        }
        DBS_LOG_INFO3(("GenerateSingleScanTSID: New transport stream id is "
            "created - generated_ts_id[%d]", generated_ts_id));
        is_tsid_generated = TRUE;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);

    return generated_ts_id;
}

static BOOLEAN IsTransportStreamStored(DELIVERY_DESC *tuning_data,
        USHORT *found_ts_id)
{
    BOOLEAN is_ts_stored = FALSE;

    DBS_DECLARE_FUNCTION("IsTransportStreamStored");
    DBS_LOG_FN_ENTRY();

    ONSDB_GetTransportStreamStoredStatus(tuning_data, &is_ts_stored, found_ts_id);
    DBS_LOG_INFO3(("IsTransportStreamStored: is_ts_stored[%d]", is_ts_stored));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);

    return is_ts_stored;
}

static STATUS NewSatelliteTsFound(DELIVERY_DESC *desc,
        NETWORK_SEARCH_SCAN_TYPE scan_type)
{
    STATUS status = ERROR;
    USHORT onsim_index = 0;
    BOOLEAN is_found = FALSE;
    DELIVERY_DESC delivery_desc = {0};
    CLIENT_NETWORK_INFO client_net_info = {{0}};
    USHORT network_id = 0;
    USHORT num_network_ts = 0;

    if (scan_type == NETWORK_SEARCH_SCAN_TYPE_SINGLE)
    {
        /* Single Scan */
        f_search_ts_id = GenerateSingleScanTSID(desc);
        status = OK;
    }
    else
    {
        ONSIM_GetNetworkInfo(&network_id, &num_network_ts);
        ENGAPIOnSimGetClientNetworkInfo(network_id, &client_net_info);

        /* Auto Scan */
        /* Step 1: look for the delivery desc first in the list of stored transponders */
        is_found = IsTransportStreamStored(desc, &f_search_ts_id);
        if (is_found == FALSE)
        {
            /* TS has not been stored already - get the delivery from client */
            for (onsim_index = 0; onsim_index < num_network_ts - 1;
                onsim_index++)
            {
                memcpy(&delivery_desc,
                    &(client_net_info.ts_list[onsim_index].ts_delivery_descriptor),
                    sizeof(DELIVERY_DESC));

                ONSUTIL_CompareSATDeliveryDescriptor(&delivery_desc, desc,
                    &is_found);
                if (is_found == TRUE)
                {
                    f_search_ts_id = client_net_info.ts_list[onsim_index].ts_tid;
                    status = OK;
                    break;
                }
            }
        }

        if (is_found == FALSE)
        {
            /* TS not found in stored list and client list, might be a
               user TP which is added in auto scan for which all channels
               are deleted from the stored list - generate */
            f_search_ts_id = GenerateSingleScanTSID(desc);
            status = OK;
        }
    }
    return status;
}

static USHORT GetTotalDeliveryCount(ULONG count_mask)
{
    STORED_SERVICE* ons = NULL;
    USHORT total_delivery_count = 0;

    DBS_DECLARE_FUNCTION("GetTotalDeliveryCount");
    DBS_LOG_FN_ENTRY();

    ons = ONSDB_GetStoredServiceContainer();
    total_delivery_count = ONSUTIL_GetTotalDeliveryCount(ons, count_mask);
    DBS_LOG_INFO3(("GetTotalDeliveryCount: total_delivery_count[%d]",
            total_delivery_count));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return total_delivery_count;
}

static DELIVERY_TYPE GetStoredDeliveryType(UBYTE delivery_tag)
{
    DELIVERY_TYPE type = DELIVERY_TYPE_MAX;

    DBS_DECLARE_FUNCTION("GetStoredDeliveryType");
    DBS_LOG_FN_ENTRY();

    type = ONSUTIL_GetStoredDeliveryType(delivery_tag);
    DBS_LOG_INFO3(("GetStoredDeliveryType: delivery type[%d]", type));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);

    return type;
}
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef CHANNEL_FOUND_EVENT_ROLLBACK
static void ConvertOldToNewChannelInfo(CHANNEL_INFO *ch_info,
        CHANNEL_INFO_EX *ch_info_ex)
{
    memset(ch_info_ex, 0, sizeof(CHANNEL_INFO_EX));

    ch_info_ex->type_tag = ch_info->type_tag;
    if (ch_info->type_tag == NETWORK_DVB_EX)
    {
        memcpy(&(ch_info_ex->ch_info.dvb_info_ex.service_ref), &(ch_info->ch_info.dvb_info_ex.service_ref),
            sizeof(SERVICE_REF));
        ch_info_ex->ch_info.dvb_info_ex.eitsc_flag = ch_info->ch_info.dvb_info_ex.eitsc_flag;
        ch_info_ex->ch_info.dvb_info_ex.eitpf_flag = ch_info->ch_info.dvb_info_ex.eitpf_flag;
        ch_info_ex->ch_info.dvb_info_ex.free_ca_mode = ch_info->ch_info.dvb_info_ex.free_ca_mode;
        ch_info_ex->ch_info.dvb_info_ex.running_status = ch_info->ch_info.dvb_info_ex.running_status;
        ch_info_ex->ch_info.dvb_info_ex.service_type = ch_info->ch_info.dvb_info_ex.service_type;
        memcpy(&(ch_info_ex->ch_info.dvb_info_ex.short_name), &(ch_info->ch_info.dvb_info_ex.short_name),
            (sizeof(UBYTE)* BYTES_DVB_CHANNEL_NAME_LEN));
        ch_info_ex->ch_info.dvb_info_ex.pseudo_channel_no = ch_info->ch_info.dvb_info_ex.pseudo_channel_no;
    }
    else
    {
        memcpy(&(ch_info_ex->ch_info.dvb_info.service_ref), &(ch_info->ch_info.dvb_info.service_ref),
            sizeof(SERVICE_REF));
        ch_info_ex->ch_info.dvb_info.eitsc_flag = ch_info->ch_info.dvb_info.eitsc_flag;
        ch_info_ex->ch_info.dvb_info.eitpf_flag = ch_info->ch_info.dvb_info.eitpf_flag;
        ch_info_ex->ch_info.dvb_info.free_ca_mode = ch_info->ch_info.dvb_info.free_ca_mode;
        ch_info_ex->ch_info.dvb_info.running_status = ch_info->ch_info.dvb_info.running_status;
        ch_info_ex->ch_info.dvb_info.service_type = ch_info->ch_info.dvb_info.service_type;
        memcpy(&(ch_info_ex->ch_info.dvb_info.short_name), &(ch_info->ch_info.dvb_info.short_name),
            (sizeof(UBYTE)* BYTES_DVB_CHANNEL_NAME_LEN));
        ch_info_ex->ch_info.dvb_info_ex.pseudo_channel_no = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
    }
}
#endif

static void ProcessNewChannel(CHANNEL_INFO_EX *pl, SCAN_RESULT *scan_result)
{
    SERVICE_REF service_ref = {0, 0, 0};
    UBYTE search_state = 0;
    UBYTE scan_mode = g_dp_configurations.network_scan.scan_mode;

    DBS_DECLARE_FUNCTION("ProcessNewChannel");
    DBS_LOG_FN_ENTRY();

    if (pl->type_tag == NETWORK_DVB_EPG_INFO)
    {
        memcpy(&service_ref, &(pl->ch_info.dvb_info_epg.service_ref),
            sizeof(SERVICE_REF));
    }
    else if (pl->type_tag == NETWORK_DVB_EX)
    {
        memcpy(&service_ref, &(pl->ch_info.dvb_info_ex.service_ref),
            sizeof(SERVICE_REF));
    }
    else
    {
        memcpy(&service_ref, &(pl->ch_info.dvb_info.service_ref),
            sizeof(SERVICE_REF));
    }

    DBS_LOG_INFO3(("Service Ref [%d:%d:%d]", service_ref.service_id,
        service_ref.transport_stream_id, service_ref.original_network_id));

    if ((CLIENT_IsHomeNwServiceNotAllowedInAutoScan() == TRUE) &&
        (service_ref.original_network_id == CLIENT_GetPrimaryBroadcasterNetworkId()))
    {
        search_state = NETWORK_SEARCH_STATE_FOUND_SERVICE_TYPE_HOME;
        scan_result->notify_app = TRUE;
    }
    else
    {
        search_state = NETWORK_SEARCH_STATE_FOUND_SERVICE_TYPE_OTHER;
    }

    DBS_LOG_INFO3(("search_state[%d] network_type[%d]", search_state,
        g_dp_configurations.network_scan.network_info_type));

    if (search_state == NETWORK_SEARCH_STATE_FOUND_SERVICE_TYPE_OTHER)
    {
        switch (g_dp_configurations.network_scan.network_info_type)
        {
        case NETWORK_TYPE_CABLE:
        case NETWORK_TYPE_PRESET_CABLE:
#ifdef FEATURE_CABLE_SUPPORT
/**** NOTE: To be taken up once CABLE support available with EMD ****/
#if 0
            DBS_LOG_INFO3(("CABLE_DELIVERY_TAG"));
            if ((service_ref.original_network_id == f_network_search_result.original_network_id) &&
                (service_ref.transport_stream_id == f_network_search_result.transport_stream_id))
            {
                scan_mode = NETWORK_SEARCH_SCAN_MODE_ALL;
                HandleNewChannelFound(pl, scan_mode, scan_result);
            }
#endif
#endif /* FEATURE_CABLE_SUPPORT */
            break;

        default:
            DBS_LOG_INFO3(("Default: others"));
            HandleNewChannelFound(pl, scan_mode, scan_result);
            break;
        }
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

static STATUS HandleNewChannelFound(CHANNEL_INFO_EX *payload, UBYTE scan_mode,
        SCAN_RESULT *result)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    STATUS              status = ERROR;
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    BOOLEAN             is_service_found = FALSE;
    USHORT              service_index = 0;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
    USHORT              lcn = 0;
    DVB_CHANNEL_INFO    dvb_info = {{0}};
    UBYTE               xtv_record_replay_info = 0;
    UBYTE               num_of_genres       = 0;
    UBYTE               service_genre_bytes[BYTES_SERVICE_GENRE_LEN];
    USHORT              descriptor_count = 0;
    USHORT              service_count = 0;
    DBS_SERVICE_INFO    service_info = {{0}, 0};
    DBS_SERVICE_INFO    svc_info_temp = {{0}, 0};
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};
    USHORT              genre_index = 0;
    ULONG               serv_delivery_type = 0;
    USHORT              service_name_len = 0;
    bool                ch_found = FALSE;

    DBS_DECLARE_FUNCTION("HandleNewChannelFound");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO3(("channel info Tag:%d", payload->type_tag));

    memset(service_genre_bytes, 0, BYTES_SERVICE_GENRE_LEN);
    if (payload->type_tag == NETWORK_DVB_EPG_INFO)
    {
        DBS_LOG_INFO3(("epg_info locator: [%d:%d:%d]",
                payload->ch_info.dvb_info_epg.service_ref.service_id,
                payload->ch_info.dvb_info_epg.service_ref.transport_stream_id,
                payload->ch_info.dvb_info_epg.service_ref.original_network_id));

        memcpy(&(dvb_info.service_ref),
            &(payload->ch_info.dvb_info_epg.service_ref),
            sizeof(SERVICE_REF));
        dvb_info.eitsc_flag = payload->ch_info.dvb_info_epg.eitsc_flag;
        dvb_info.eitpf_flag = payload->ch_info.dvb_info_epg.eitpf_flag;
        dvb_info.free_ca_mode = payload->ch_info.dvb_info_epg.free_ca_mode;
        dvb_info.running_status =
            payload->ch_info.dvb_info_epg.running_status;
        dvb_info.service_type = payload->ch_info.dvb_info_epg.service_type;
        memcpy(&(dvb_info.short_name),
            &(payload->ch_info.dvb_info_epg.short_name),
            (sizeof(UBYTE)* BYTES_DVB_CHANNEL_NAME_LEN));
        num_of_genres = payload->ch_info.dvb_info_epg.num_of_genres;
        memcpy(service_genre_bytes,
            &(payload->ch_info.dvb_info_epg.service_genre_bytes),
            BYTES_SERVICE_GENRE_LEN);
        xtv_record_replay_info =
            payload->ch_info.dvb_info_epg.xtv_record_replay_info;
        lcn = payload->ch_info.dvb_info_epg.pseudo_channel_no;
    }
    else if (payload->type_tag == NETWORK_DVB_EX)
    {
        DBS_LOG_INFO3(("dvb_ex locator: [%d:%d:%d]",
                payload->ch_info.dvb_info_ex.service_ref.service_id,
                payload->ch_info.dvb_info_ex.service_ref.transport_stream_id,
                payload->ch_info.dvb_info_ex.service_ref.original_network_id));

        memcpy(&(dvb_info.service_ref),
            &(payload->ch_info.dvb_info_ex.service_ref),
            sizeof(SERVICE_REF));

        dvb_info.eitsc_flag = payload->ch_info.dvb_info_ex.eitsc_flag;
        dvb_info.eitpf_flag = payload->ch_info.dvb_info_ex.eitpf_flag;
        dvb_info.free_ca_mode = payload->ch_info.dvb_info_ex.free_ca_mode;
        dvb_info.running_status = payload->ch_info.dvb_info_ex.running_status;
        dvb_info.service_type = payload->ch_info.dvb_info_ex.service_type;

        memcpy(&(dvb_info.short_name),
            &(payload->ch_info.dvb_info_ex.short_name),
            (sizeof(UBYTE)* BYTES_DVB_CHANNEL_NAME_LEN));
        lcn = payload->ch_info.dvb_info_ex.pseudo_channel_no;
    }
    else
    {
        DBS_LOG_INFO3(("dvb locator: [%d:%d:%d]",
                payload->ch_info.dvb_info.service_ref.service_id,
                payload->ch_info.dvb_info.service_ref.transport_stream_id,
                payload->ch_info.dvb_info.service_ref.original_network_id));

        memcpy(&(dvb_info), &(payload->ch_info.dvb_info),
            sizeof(dvb_info));
        lcn = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
    }

    DBS_LOG_INFO3(("dvb_info locator: [%d:%d:%d]",
        dvb_info.service_ref.service_id,
        dvb_info.service_ref.transport_stream_id,
        dvb_info.service_ref.original_network_id));

    result->locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    result->locator.extra_info.cache_info.cache_type =
                LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH;

    DBS_LOG_INFO3(("channel info tag[%d] network_info_type[%d] on_id[%d]",
        payload->type_tag,
        g_dp_configurations.network_scan.network_info_type,
        dvb_info.service_ref.original_network_id));

    switch (g_dp_configurations.network_scan.network_info_type)
    {
    case NETWORK_TYPE_SATELLITE:
#ifdef FEATURE_SATELLITE_SUPPORT
        if (!IsExcludeScannedServices(dvb_info.service_ref.original_network_id))
        {
            dvb_info.service_ref.original_network_id = CLIENT_NIT_OTHER_NETWORK_ID;
            if (f_search_ts_id != 0)
            {
                dvb_info.service_ref.transport_stream_id = f_search_ts_id;
            }
            status = OK;
        }
        else
        {
            DBS_LOG_INFO3(("Scanned services are excluded as network id is "
                "found for the list & notification will be ignored"));
        }
#endif /* FEATURE_SATELLITE_SUPPORT */
        break;

    case NETWORK_TYPE_TERRESTRIAL:
    case NETWORK_TYPE_ISDB_TERRESTRIAL:
#ifdef FEATURE_TERRESTRIAL_SUPPORT
        if (g_dp_configurations.network_scan.search_source == NETWORK_SEARCH_SOURCE_NIT)
        {
            /* Channels should not be added while MFN scanning */
            status = ERROR;
        }
        else
        {
            result->locator.loc.srv_ref = dvb_info.service_ref;

            /* Use the same TS & Nw id as it is for terrestrial.
               As we are not hardcoding the nw id, the duplicate channels
               with BAT has to be removed while adding a service to the list */
            status = DVBSIM_CheckIfServRefIsInTable(&result->locator,
                        &is_service_found, &service_index);
            if ((status == OK) && (is_service_found == TRUE))
            {
                /* Do not add to the scanned list as it is already
                   present in the BAT list */
                status = ERROR;
                DBS_LOG_INFO3(("Service Ref[%d:%d:%d] Name[%s] found in "
                    "BAT list - not added", dvb_info.service_ref.service_id,
                    dvb_info.service_ref.transport_stream_id,
                    dvb_info.service_ref.original_network_id,
                    dvb_info.short_name));
            }
        }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
        break;

    case NETWORK_TYPE_CABLE:
    case NETWORK_TYPE_PRESET_CABLE:
        status = OK;
        break;

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
    case NETWORK_TYPE_ATSC_TERRESTRIAL:
        status = OK;
        break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

    default:
        break;
    }

    if (status == OK)
    {
        descriptor_count = GetDescriptorCountScanned();
        service_count = GetServiceCountScanned();
        DBS_LOG_INFO3(("descriptor_count[%d] service_count[%d]",
            descriptor_count, service_count));

        if ((service_count < EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED) &&
            (descriptor_count < EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED) &&
            (descriptor_count > 0))
        {
            filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
            filter.serv_ref = dvb_info.service_ref;
            if ((DP_API_STATUS_OK == DBS_DB_GetServiceInfo(&filter, &svc_info_temp)) &&
                ((svc_info_temp.system_flags & BIT_IN_3RD_PARTY_SCAN) > 0))
            {
                ch_found = TRUE;
            }
            DBS_LOG_INFO3(("ch_found[%d] [%d %d %d]", ch_found,
                dvb_info.service_ref.service_id,
                dvb_info.service_ref.transport_stream_id,
                dvb_info.service_ref.original_network_id));

            /* Check for duplicates in already searched list */
            if (!ch_found)
            {
                /* Check with FTA/CAS filter with free_ca_mode bit before
                   adding to the list */
                if (CheckIfFilterMatches(&payload->ch_info.dvb_info, scan_mode))
                {
                    APIStrLen(dvb_info.short_name, &service_name_len);
                    (void)DPUTIL_ConvertToDBString(dvb_info.short_name,
                                                    &service_name_len,
                                                    MAX_SERVICE_NAME);

                    DBS_LOG_INFO3(("Service Ref[%d:%d:%d] Name[%s] len[%d] added "
                            "at index = [%d]", dvb_info.service_ref.service_id,
                            dvb_info.service_ref.transport_stream_id,
                            dvb_info.service_ref.original_network_id,
                            dvb_info.short_name, service_name_len,
                            service_count));

                    service_info.serv_ref = dvb_info.service_ref;
                    service_info.serv_type = dvb_info.service_type;
                    service_info.pseudo_ch = lcn;
                    service_info.display_order = (service_count +
                                    ONS_SCAN_SERVICES_DISPLAY_OFFSET);
                    service_info.system_flags = BIT_SERVICE_PRIMARY |
                            BIT_SERVICE_NEW | BIT_IN_3RD_PARTY_SERVICE |
                            BIT_IN_3RD_PARTY_SCAN;

                    if (dvb_info.eitsc_flag)
                    {
                        service_info.system_flags |= BIT_EIT_SCH_AVAIL;
                    }
                    if (dvb_info.eitpf_flag)
                    {
                        service_info.system_flags |= BIT_EIT_PF_AVAIL;
                    }
                    if (dvb_info.free_ca_mode)
                    {
                        service_info.system_flags |= BIT_FREE_CA_MODE;
                    }
                    if (dvb_info.running_status)
                    {
                        service_info.system_flags |= (dvb_info.running_status << 3);
                    }

                    APIStrnCpy(service_info.service_name, dvb_info.short_name,
                        MAX_SERVICE_NAME);

                    UpdateDeliveryOnChannelFound((descriptor_count - 1),
                        dvb_info.service_ref.transport_stream_id,
                        dvb_info.service_ref.original_network_id,
                        &serv_delivery_type, &service_info.delivery_id);
                    service_info.delivery_type = (UBYTE)serv_delivery_type;

                    service_info.system_flags |=
                        ((xtv_record_replay_info & DP_BIT_MASK_RECORDABLE) << RECORD_REPLAY_INFO_VALUE_SHIFT);

                    if (xtv_record_replay_info & DP_BIT_MASK_CATCHUP)
                    {
                        service_info.system_flags |= BIT_IS_CATCHUP;
                    }

                    if (xtv_record_replay_info & DP_BIT_MASK_RESTARTABLE)
                    {
                        service_info.system_flags |= BIT_IS_RESTART;
                    }

                    for (genre_index = 0; genre_index < num_of_genres; genre_index ++)
                    {
                        DBS_DB_Insert_Genre(lcn, service_genre_bytes[genre_index]);
                    }

                    service_info.descriptor_index = (descriptor_count - 1);

                    return_status = DBS_DB_BATInsert(&service_info);
                    DBS_LOG_INFO3(("DBS_DB_BATInsert: return_status[0x%8X]",
                        return_status));
                    if (DP_API_STATUS_INVALID_PARAMETER == return_status)
                    {
                        /* Entry is already present. So just update the scan and display order property */
                        DBS_DB_ONSUpdateInfo(
                                DP_GET_SERVICE_TRIPLET(
                                    dvb_info.service_ref.original_network_id,
                                    dvb_info.service_ref.transport_stream_id,
                                    dvb_info.service_ref.service_id),
                                    (svc_info_temp.system_flags | BIT_IN_3RD_PARTY_SCAN),
                                    (service_count + ONS_SCAN_SERVICES_DISPLAY_OFFSET),
                                    svc_info_temp.pseudo_ch,
                                    svc_info_temp.descriptor_index);
                    }

                    // Updated temporarily
                    f_scan_info.service_count ++;

                    result->locator.loc.srv_ref = dvb_info.service_ref;
                    result->locator.extra_info.cache_info.cache_index = service_count -1;
                    result->notify_app = TRUE;
                    status = OK;
                }
                else
                {
                    DBS_LOG_INFO3(("Filter doesn not match to add to list "));
                }
            }
            else
            {
                DBS_DB_ONSUpdateInfo(
                        DP_GET_SERVICE_TRIPLET(
                            dvb_info.service_ref.original_network_id,
                            dvb_info.service_ref.transport_stream_id,
                            dvb_info.service_ref.service_id),
                            (svc_info_temp.system_flags | BIT_IN_3RD_PARTY_SCAN),
                            (service_count + ONS_SCAN_SERVICES_DISPLAY_OFFSET),
                            svc_info_temp.pseudo_ch,
                            svc_info_temp.descriptor_index);

                DBS_LOG_INFO3(("Service already present"));
            }
        }
        else
        {
            DBS_LOG_INFO3(("Max count reached - Services[%d] Delivery[%d]",
                service_count, descriptor_count));
        }
    }
    DBS_LOG_FN_EXIT(status);
    return status;
}

static BOOLEAN CheckIfFilterMatches(DVB_CHANNEL_INFO *dvb_info, UBYTE scan_mode)
{
    BOOLEAN is_matching = FALSE;

    DBS_DECLARE_FUNCTION("CheckIfFilterMatches");
    DBS_LOG_FN_ENTRY();

    switch (scan_mode)
    {
        case NETWORK_SEARCH_SCAN_MODE_FTA:
            if (dvb_info->free_ca_mode == 0)
                is_matching = TRUE;
            break;

        case NETWORK_SEARCH_SCAN_MODE_CAS:
            if (dvb_info->free_ca_mode != 0)
                is_matching = TRUE;
            break;

        case NETWORK_SEARCH_SCAN_MODE_ALL:
            is_matching = TRUE;
            break;

        default:
            DBS_LOG_INFO3(("CheckIfFilterMatches: Unknown Type Scanmode[%d]",
                scan_mode));
            break;
    }
    DBS_LOG_INFO3(("CheckIfFilterMatches: scan_mode[%d] is_matching[%d]",
        scan_mode, is_matching));

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);

    return is_matching;
}

static void UpdateDeliveryOnChannelFound(USHORT desc_index,
        USHORT ts_id, USHORT on_id, ULONG *delivery_type, uint32_t *delivery_id)
{
    DELIVERY_TYPE del_type = DELIVERY_TYPE_INVALID;

    if (desc_index < EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED)
    {
        f_scan_info.desc_list[desc_index].usage_count += 1;

        /* This is required for TS_FOUND notification as we do
           not receive TS & Nw id along with TS_FOUND */
        if ((f_scan_info.desc_list[desc_index].desc_info.srv_ref.transport_stream_id == 0) ||
            (f_scan_info.desc_list[desc_index].desc_info.srv_ref.original_network_id == 0))
        {
            f_scan_info.desc_list[desc_index].desc_info.srv_ref.transport_stream_id =
                ts_id;
            f_scan_info.desc_list[desc_index].desc_info.srv_ref.original_network_id =
                on_id;
        }
        /* Get delivery type from tag */
        del_type = ONSUTIL_GetStoredDeliveryType(
            f_scan_info.desc_list[desc_index].desc_info.desc.tag);

        *delivery_id = f_scan_info.desc_list[desc_index].desc_info.satellite_id;

        /* Get service delivery type from delivery type */
        ONSUTIL_ConvertDeliveryTypeToServiceDeliveryType(
                del_type, delivery_type);

    }
}

#ifdef __cplusplus
}
#endif
