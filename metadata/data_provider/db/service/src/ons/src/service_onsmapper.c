/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************/

/*! \file onsmapper.c
 *  \brief
 *  Interface to deal with Other Network Service, Contains Mappers for
 *  Other Network service
 *
 *  \author
 *  \see
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "type.h"


#include "device.h"

#include "xtv1_037.h"

#include "system_common.h"

#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "memcfg.h"
#include "locator.h"
#include "service_common.h"

#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "dp_api.h"

#include "service_log.h"
#include "vws_mem.h"

#include "dp_common.h"
#include "service_internal.h"
#include "service_onsdb.h"
#include "service_onsutil.h"
#include "service_onsmapper.h"
#include "dp_mem.h"

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

#define DEFAULT_SATELLITE_ID    (1)

/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/
#ifdef FEATURE_FFS
static BOOLEAN  IsMapperNeeded(UBYTE* file_name, ULONG* file_id);
static BOOLEAN  IsONSStorageChanged(void);
static STATUS   ExecuteMapper1(STORED_SERVICE* ons, ULONG file_id);
static STATUS   ExecuteMapper2(STORED_SERVICE* ons, ULONG file_id);
static STATUS   ExecuteMapper3(STORED_SERVICE* ons, ULONG file_id);
static STATUS   ExecuteStorageChangedMapper(STORED_SERVICE* ons);
#ifdef FEATURE_SATELLITE_SUPPORT
static STATUS   ExecuteMapper3SatelliteDelivery(STORED_SERVICE* ons,
    ULONG file_id);
#if 0
static USHORT   AddSatelliteDelivery(STORED_SERVICE* ons,
    STORED_OTHER_NETWORK_SERVICE_MAPPER_3_SAT* ons_data);
#endif
static STATUS   CopySatelliteInfo(STORED_SERVICE *ons,
    STORED_OTHER_NETWORK_SERVICE_MAPPER_3_SAT *ons_data);
#endif /* FEATURE_SATELLITE_SUPPORT */
#ifdef FEATURE_CABLE_SUPPORT
static STATUS   ExecuteMapper3CableDelivery(STORED_SERVICE* ons,
    ULONG file_id);
#if 0
static USHORT   AddCableDelivery(STORED_SERVICE* ons, EPG_DELIVERY_DESC_EX* desc,
    SERVICE_REF* srv_ref);
#endif
static STATUS   CopyCableInfo(STORED_SERVICE *ons,
    STORED_OTHER_NETWORK_SERVICE_MAPPER_3_CAB *ons_data);
#endif /* FEATURE_CABLE_SUPPORT */
static STATUS   MapNwInfoIndexToSatelliteID(STORED_SERVICE* ons);
static STATUS   ReadData(STORED_SERVICE* ons, ULONG file_id,
    ULONG* file_size, UBYTE** ons_file_data);

/*******************************************************************************
 *                          Public Function Definitions                        *
 ******************************************************************************/
STATUS ONSMAPPER_RunMapper(STORED_SERVICE* ons)
{
    STATUS status = ERROR;
    ULONG file_id = 0;

    DBS_DECLARE_FUNCTION("ONSMAPPER_RunMapper");
    DBS_LOG_FN_ENTRY();

    /* For a box one mapper will be needed, mutiple mappers are not needed */
    if (IsMapperNeeded((UBYTE*)ONS_FFS_FILE_NAME_FFS_MAPPER1, &file_id) == TRUE)
    {
        /*  Mapper1 need to executed - this is file was created when the
            single linked list was used for storing FTA services (Dogan Project) */
        status = ExecuteMapper1(ons, file_id);
        DBS_LOG_INFO3(("ExecuteMapper1: status[%d]", status));

        STORAGE_API_CloseFile(file_id);
        STORAGE_API_DeleteFile((UBYTE*)ONS_FFS_FILE_NAME_FFS_MAPPER1);
    }
    else if (IsMapperNeeded((UBYTE*)ONS_FFS_FILE_NAME_FFS_MAPPER2,
                &file_id) == TRUE)
    {
        /*  Mapper2 need to executed - this is file was created for
            Cable FTA channels (TeleColumbus project) */
        status = ExecuteMapper2(ons, file_id);
        DBS_LOG_INFO3(("ExecuteMapper2: status[%d]", status));

        STORAGE_API_CloseFile(file_id);
        STORAGE_API_DeleteFile((UBYTE*)ONS_FFS_FILE_NAME_FFS_MAPPER2);
    }
    else if (IsMapperNeeded((UBYTE*)ONS_FFS_FILE_NAME_FFS_MAPPER3,
                &file_id) == TRUE)
    {
        /*  Mapper3 need to executed - this is the current FFS file which holds
            support for one type of delivery descriptor */
        status = ExecuteMapper3(ons, file_id);
        DBS_LOG_INFO3(("ExecuteMapper3: status[%d]", status));

        STORAGE_API_CloseFile(file_id);
        STORAGE_API_DeleteFile((UBYTE*)ONS_FFS_FILE_NAME_FFS_MAPPER3);
    }
    else if (IsONSStorageChanged() == TRUE)
    {
        /*  Mapper4 need to be executed - this is need if the ONS storage has
            been changed from NVRAM to FFS  */
        status = ExecuteStorageChangedMapper(ons);
        DBS_LOG_INFO3(("ExecuteMapper4: status[%d]", status));
    }
    else
    {
        /* This is fresh box where no mapper is needed */
        DBS_LOG_INFO3(("FFS Mapper is not needed "));
        status = OK;
    }

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;

}

STATUS ONSMAPPER_RunVersionChangeMapper(STORED_SERVICE* ons)
{
    STATUS status = OK;

    DBS_DECLARE_FUNCTION("ONSMAPPER_RunVersionChangeMapper");
    DBS_LOG_FN_ENTRY();

    if (CLIENT_GetOtherNetworkServicesStorage() ==
        OTHER_NETWORK_SERVICES_STORAGE_TYPE_FLASH)
    {
        if (ONS_FFS_SERVICE_FILE_VERSION_CURRENT > ons->header->file_version)
        {
            /* Version Mismatched - Check for version change mappers */
            if (ons->header->file_version <=
                ONS_FFS_SERVICE_FILE_VERSION_INITIAL)
            {
                status = MapNwInfoIndexToSatelliteID(ons);
            }
        }
    }

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;

}
#endif /*FEATURE_FFS*/

void ONSMAPPER_GetSatelliteIDFromNVRAM(UBYTE nvram_index, UBYTE* satellite_id)
{
    STATUS status = ERROR;
    NVRAM_NETWORK_INFO  nv_nw_info = {0};

    DBS_DECLARE_FUNCTION("ONSMAPPER_GetSatelliteIDFromNVRAM");
    DBS_LOG_FN_ENTRY();

    *satellite_id = DEFAULT_SATELLITE_ID;
    status = STORAGE_API_GetNetworkInfo(&nv_nw_info, nvram_index);
    if (status == OK)
    {
        /* Network_id value is less than or equal to 255 than only the mapping
        of network index will be done.Otherwise not.Because satellite_id
        can hold the values range from 0 to 255 */
        if (nv_nw_info.network_id <= 255)
        {
            *satellite_id = nv_nw_info.network_id;
        }
        DBS_LOG_INFO3(("satellite_id[%d] network_id[%d]", *satellite_id,
            nv_nw_info.network_id));
    }

    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
}

/*******************************************************************************
 *                          Local Function Definitions                         *
 ******************************************************************************/

#ifdef FEATURE_FFS
static BOOLEAN IsMapperNeeded(UBYTE* file_name, ULONG* file_id)
{
    FFS_ERROR   ffs_status          =   FFS_ERR_OK;
    BOOLEAN     is_file_present     =   FALSE;

    DBS_DECLARE_FUNCTION("IsMapperNeeded");
    DBS_LOG_FN_ENTRY();

    ffs_status = STORAGE_API_GetFile(file_name, O_RDONLY, 0, FALSE, file_id);
    DBS_LOG_INFO3(("IsMapperNeeded: STORAGE_API_GetFile: Opening file[%s] - ffs"
        " status[%d]", file_name, ffs_status));

    if (ffs_status == FFS_ERR_OK)
    {
        DBS_LOG_INFO3(("IsMapperNeeded: File is present - Mapper needes to be "
            "executed for the corresponding file"));
        is_file_present = TRUE;
    }
    else
    {
        DBS_LOG_INFO3(("IsMapperNeeded: File does not exist - Mapper not required"));
        is_file_present = FALSE;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return is_file_present;
}

static BOOLEAN IsONSStorageChanged(void)
{
    BOOLEAN is_storage_changed      =   FALSE;
    ULONG   num_of_nvram_services   =   EPGE_NV_MAX_OTHER_NETWORK_SERVICES;

    if (num_of_nvram_services > 0)
    {
        /* In the build where the mapper needs to be run from NVRAM to FFS,
           NVRAM data will be present along with a client configuration for
           other network storage will be change to FLASH. Since there is no
           ffs file present in the build, the mapper is running, if there are
           no other mapper required, this will be the final mapper to be checked
        */
        is_storage_changed = TRUE;
    }
    return is_storage_changed;
}

static STATUS ReadData(STORED_SERVICE* ons, ULONG file_id, ULONG* file_size,
        UBYTE** ons_file_data)
{
    STATUS      status      = ERROR;
    FFS_ERROR   ffs_status  = FFS_ERR_OK;
    ULONG       size        = 0;

    DBS_DECLARE_FUNCTION("ReadData");
    DBS_LOG_FN_ENTRY();

    ffs_status = STORAGE_API_GetFileSize(file_id, file_size);
    DBS_LOG_INFO3(("ReadData: STORAGE_API_GetSize: ffs status[%d] file size[%d]",
        ffs_status, *file_size));

    if (ffs_status == FFS_ERR_OK)
    {
        *ons_file_data = (UBYTE *)DP_Malloc(*file_size);
        if (*ons_file_data != NULL)
        {
            size = *file_size;
            ffs_status = STORAGE_API_ReadFile(file_id, 0, *ons_file_data, &size);
            DBS_LOG_INFO3(("ReadData: ENGAPIFFSINFRead: ffs status[%d] "
                "read size[%d]", ffs_status, size));

            if ((ffs_status == FFS_ERR_OK) && (size == *file_size))
            {
                /* file data read, now parse the corresponding file format */
                status = OK;
            }
            else
            {
                DBS_LOG_ERROR(("ReadData: Actual size and file read size "
                    "does not match or file read failed"));
            }
        }
        else
        {
            DBS_LOG_ERROR(("ReadData: Unable to allocate memory"));
        }
    }
    else
    {
        DBS_LOG_ERROR(("ReadData: Failed to get the file size"));
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

/* Mapper for FFSFTA.bin */
static STATUS ExecuteMapper1(STORED_SERVICE* ons, ULONG file_id)
{
    STATUS                                  status          = ERROR;
    ULONG                                   file_size       = 0;
    UBYTE*                                  ons_file_data   = NULL;
    USHORT                                  slot_num        = 0;
    USHORT                                  serv_count      = 0;
    USHORT                                  num_of_services = EPGE_PREV_ONS_MAX_STORED_SERVICES;
    NVRAM_GENERAL_SETTINGS                  nvram_data      = {0};
    DELIVERY_DESC*                          desc            = NULL;
    ONS_SERVICE_INFO                        epg_svc_info    = {{{0}}};
    STORED_OTHER_NETWORK_SERVICE_MAPPER_1*  ons_data        = NULL;
    EPG_SERVICE_INFO *                      epg_info        = NULL;

    DBS_DECLARE_FUNCTION("ExecuteMapper1");
    DBS_LOG_FN_ENTRY();

    epg_info = &epg_svc_info.epg_svc_info;
    desc = &epg_svc_info.desc_info.desc;

    status = ReadData(ons, file_id, &file_size, &ons_file_data);

    if (status == OK)
    {
        status = STORAGE_API_GetGeneralSettings(&nvram_data);
        if (status == OK)
        {
            if ((file_size != 0) && (ons_file_data != NULL))
            {
                slot_num = nvram_data.ffs_list_start_index;
                ons_data = (STORED_OTHER_NETWORK_SERVICE_MAPPER_1*)ons_file_data;
                for (serv_count = 0; serv_count < num_of_services; serv_count++)
                {
                    if ((slot_num == INVALID_ONS_SERVICE_INDEX) ||
                        (ONSUTIL_IsValidServiceRef(&ons_data[slot_num].serv_ref) == FALSE))
                    {
                        break;
                    }
                    memset(&epg_svc_info, 0, sizeof(ONS_SERVICE_INFO));

                    /* Fill Required Service Info */
                    ONSMAPPER_GetSatelliteIDFromNVRAM(
                        ons_data[slot_num].network_info_index,
                        &epg_svc_info.desc_info.satellite_id);
                    epg_info->serv_type = ons_data[slot_num].serv_type;
                    epg_info->serv_info.free_ca_mode = ons_data[slot_num].free_ca_mode;
                    epg_info->serv_info.eitpf_flag = 0;
                    epg_info->serv_info.eitsc_flag = 0;
                    epg_info->serv_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                    epg_info->serv_locator.loc.srv_ref =
                        ons_data[slot_num].serv_ref;
                    epg_svc_info.desc_info.srv_ref = ons_data[slot_num].serv_ref;
                    APIStrnCpy(epg_svc_info.short_name, ons_data[slot_num].serv_name,
                        EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME);

                    /* Fill Required Delivery Descriptor Info */
                    desc->tag = SATELLITE_DELIVERY_TAG;
                    desc->network.satellite.frequency = ons_data[slot_num].desc.desc_frequency;
                    desc->network.satellite.symbol_rate = ons_data[slot_num].desc.desc_symbol_rate;
                    ONSUTIL_GetSatelliteDeliveryParams(
                            &ons_data[slot_num].desc, desc);

                    epg_info->pseudo_ch = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
                    /* Set the service at the slot */
                    status = ONSDB_SetEPGServiceAtSlot(ons, &epg_svc_info,
                        serv_count);

                    if (status == OK)
                    {
                        /* Traverse to next service in list. */
                        slot_num = ons_data[slot_num].next_slot;

                        if (slot_num == ons_data[slot_num].next_slot)
                        {
                            /* FFS Data is corrupted. System has to restore defaults */
                            DBS_LOG_ERROR(("ExecuteMapper1: ONS Info Falsh "
                                    "DATA corrupted "));
                            status = ONS_ERROR_DATA_CORRUPTED;
                            break;
                        }
                    }
                    else
                    {
                        DBS_LOG_ERROR(("ExecuteMapper1: Unable to Add the data "
                            "to the stored list "));
                        status = ONS_ERROR_DATA_CORRUPTED;
                        break;
                    }
                }

                if (status == OK)
                {
                    DBS_LOG_INFO3(("ExecuteMapper1: Number of Service Mapped[%d]",
                            serv_count));
                    ons->header->num_services_stored = serv_count;
                }
#if 0
                SDBMFAVDB_MapperRetainOldServiceList();
#endif
            }
        }
        else
        {
            DBS_LOG_ERROR(("ExecuteMapper1: Unable to read NVRAM general "
                "settings to read ffs start slot - status[%d]", status));
        }
    }
    else
    {
        DBS_LOG_ERROR(("ExecuteMapper1: Unable to read data file the ffs file"));
    }

    if (ons_file_data != NULL)
    {
        DP_Free(ons_file_data);
        ons_file_data = NULL;
    }

    DBS_LOG_FN_EXIT(DP_API_STATUS_NOT_OK);
    return ERROR;
}

/* Mapper for FFSTC.bin */
static STATUS ExecuteMapper2(STORED_SERVICE* ons, ULONG file_id)
{
    STATUS                              status          = ERROR;
    FFS_ERROR                           ffs_status      = FFS_ERR_NOT_SUPPORTED;
    ULONG                               cache_offset    = 0;
    ULONG                               cache_size      = 0;
    ULONG                               svc_index       = 0;
    ULONG                               serv_count      = 0;
    STORED_SCAN_NETWORK_SERVICE_HEADER  *header         = NULL;
    SCAN_TS_INFO                        *ts_list        = NULL;
    SCAN_SERVICE_LIST                   *stored_svc_list= NULL;
    EPG_SERVICE_INFO                    *epg_info       = NULL;
    DVB_CHANNEL_INFO_M2                 *stored_dvb_info= NULL;
    DELIVERY_DESC                       *desc           = NULL;
    USHORT                              duplicate_slot  = 0;
    ONS_SERVICE_INFO                    epg_svc_info    = {{{0}}};
    LOCATOR                             loc             = {0};
    UBYTE                               file_version    = CLIENT_GetFFSFTAFileVersion();

    DBS_DECLARE_FUNCTION("ExecuteMapper2");
    DBS_LOG_FN_ENTRY();

    epg_info = &epg_svc_info.epg_svc_info;
    desc = &epg_svc_info.desc_info.desc;

    cache_size = sizeof(STORED_SCAN_NETWORK_SERVICE_HEADER);
    DBS_LOG_INFO3(("ExecuteMapper2: Header - Size[%d] Offset[%d]",
        cache_size, cache_offset));
    header = (STORED_SCAN_NETWORK_SERVICE_HEADER*)DP_Malloc(cache_size);
    if (header == NULL)
    {
        DBS_LOG_ERROR(("ExecuteMapper2: Failed to allocate memory of size[%d]",
            cache_size));
        goto Exit;
    }

    ffs_status = STORAGE_API_ReadFile(file_id, cache_offset, (UBYTE*)header,
        &cache_size);
    if (ffs_status != FFS_ERR_OK)
    {
        DBS_LOG_ERROR(("ExecuteMapper2: Failed to read header data - "
            "ffs status[%d]", ffs_status));
        goto Exit;
    }

    if (file_version < header->file_version)
    {
        DBS_LOG_ERROR(("ExecuteMapper2: Fle Version not matched to run mapper"));
        goto Exit;
    }

    /* Version Changed */
    DBS_LOG_INFO3(("ExecuteMapper2: Header Info Read - NumOfTs[%d] "
        "NumOfService[%d] NumOfBatService[%d]", header->total_num_ts,
        header->total_num_services_stored, header->number_of_bat_services));

    cache_offset += cache_size;
    cache_size = header->total_num_ts * sizeof(SCAN_TS_INFO);
    DBS_LOG_INFO3(("ExecuteMapper2: TS Info - Size[%d] Offset[%d]",
        cache_size, cache_offset));
    ts_list = (SCAN_TS_INFO*)DP_Malloc(cache_size);
    if (ts_list == NULL)
    {
        DBS_LOG_ERROR(("ExecuteMapper2: Failed to allocate memory of size[%d]",
            cache_size));
        goto Exit;
    }

    ffs_status = STORAGE_API_ReadFile(file_id, cache_offset, (UBYTE*)ts_list,
        &cache_size);
    if (ffs_status != FFS_ERR_OK)
    {
        DBS_LOG_ERROR(("ExecuteMapper2: Failed to read ts data - ffs status[%d]",
            ffs_status));
        goto Exit;
    }

    cache_offset += cache_size;
    cache_size = header->total_num_services_stored * sizeof(SCAN_SERVICE_LIST);
    DBS_LOG_INFO3(("ExecuteMapper2: Service Info - Size[%d] Offset[%d]",
        cache_size, cache_offset));
    stored_svc_list = (SCAN_SERVICE_LIST*)DP_Malloc(cache_size);
    if (stored_svc_list == NULL)
    {
        DBS_LOG_ERROR(("ExecuteMapper2: Failed to allocate memory of size[%d]",
            cache_size));
        goto Exit;
    }

    ffs_status = STORAGE_API_ReadFile(file_id, cache_offset,
        (UBYTE*)stored_svc_list, &cache_size);
    if (ffs_status != FFS_ERR_OK)
    {
        DBS_LOG_ERROR(("ExecuteMapper2: Failed to read service data - "
            "ffs status[%d]", ffs_status));
        goto Exit;
    }

    for (svc_index = 0; (svc_index < header->total_num_services_stored) &&
            (svc_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED); svc_index++)
    {
        if (stored_svc_list[svc_index].is_valid == TRUE)
        {
            memset(&epg_svc_info, 0, sizeof(ONS_SERVICE_INFO));

            /* Fill Required Service Info */
            stored_dvb_info = &stored_svc_list[svc_index].entry.service_info.ch_info.dvb_info;
            epg_svc_info.desc_info.satellite_id = svc_index;
            epg_info->serv_type = stored_dvb_info->service_type;
            epg_info->serv_info.free_ca_mode = stored_dvb_info->free_ca_mode;
            epg_info->serv_info.eitpf_flag = stored_dvb_info->eitpf_flag;
            epg_info->serv_info.eitsc_flag = stored_dvb_info->eitsc_flag;
            epg_info->serv_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
            epg_info->serv_locator.loc.srv_ref = stored_dvb_info->service_ref;
            epg_svc_info.desc_info.srv_ref = stored_dvb_info->service_ref;
            APIStrnCpy(epg_svc_info.short_name, stored_dvb_info->short_name,
                BYTES_DVB_CHANNEL_NAME_LEN_M2);

            /* Fill Required Delivery Descriptor Info */
            desc->tag = CABLE_DELIVERY_TAG;
            desc->network.cable = ts_list[stored_svc_list[svc_index].index_to_ts].dd.network.cable;

            CONTENT_DBG(("Cable: Tripplet[%d:%d:%d] freq[0x%x]",
                epg_info->serv_locator.loc.srv_ref.service_id,
                epg_info->serv_locator.loc.srv_ref.transport_stream_id,
                epg_info->serv_locator.loc.srv_ref.original_network_id,
                desc->network.cable.frequency));

            loc.loc.srv_ref = epg_info->serv_locator.loc.srv_ref;
            if (ONSDB_IsServiceStored(ons, &loc, svc_index, &duplicate_slot) == FALSE)
            {
                epg_info->pseudo_ch = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
                /* Set the service at the slot */
                status = ONSDB_SetEPGServiceAtSlot(ons, &epg_svc_info, serv_count);

                if (status != OK)
                {
                    DBS_LOG_ERROR(("ExecuteMapper2: Failed to add service "
                        "at slot[%d]", serv_count));
                    break;
                }
                serv_count++;
            }
            else
            {
                DBS_LOG_ERROR(("ExecuteMapper2: Duplicate service "));
            }
        }
    }

    if (status == OK)
    {
        DBS_LOG_INFO3(("ExecuteMapper2: Max Stored Services[%d]", serv_count));
        ons->header->num_services_stored = serv_count;
    }


Exit:

    if (stored_svc_list)
        DP_Free(stored_svc_list);
    if (ts_list)
        DP_Free(ts_list);
    if (header)
        DP_Free(header);

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

/* Mapper for FFSFTA2.bin */
static STATUS ExecuteMapper3(STORED_SERVICE* ons, ULONG file_id)
{
    STATUS  status      = ERROR;
    USHORT  entry_type  = CLIENT_EntryPointType();

    DBS_DECLARE_FUNCTION("ExecuteMapper3");
    DBS_LOG_FN_ENTRY();

    switch (entry_type)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        case SATELLITE_DELIVERY_TAG:
            DBS_LOG_INFO3(("ExecuteMapper3: Satellite Entry Point"));
            status = ExecuteMapper3SatelliteDelivery(ons, file_id);
            break;
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
        case CABLE_DELIVERY_TAG:
            DBS_LOG_INFO3(("ExecuteMapper3: Cable Entry Point"));
            status = ExecuteMapper3CableDelivery(ons, file_id);
            break;
#endif /* FEATURE_CABLE_SUPPORT */

        default:
            DBS_LOG_INFO3(("ExecuteMapper3: Invalid Entry Point type[%d] "
                "to execute Mapper 3", entry_type));
            break;
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

#ifdef FEATURE_SATELLITE_SUPPORT
static STATUS CopySatelliteInfo(STORED_SERVICE *ons,
        STORED_OTHER_NETWORK_SERVICE_MAPPER_3_SAT* ons_data)
{
    STATUS  status      = OK;
#if 0
    ULONG   ons_index   = 0;
    /* This is just copy - no need for traversal as the indexing is not changed */
    for (ons_index = 0; ons_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;
            ons_index++)
    {
        memset(&ons->service_info[ons_index], 0, sizeof(STORED_SERVICE_INFO));
        if (ONSUTIL_IsValidServiceRef(&ons_data[ons_index].serv_ref) == TRUE)
        {
            CONTENT_DBG(("Tripplet[%d:%d:%d] freq[0x%x] SymRat[0x%x]",
            ons_data[ons_index].serv_ref.service_id,
            ons_data[ons_index].serv_ref.transport_stream_id,
            ons_data[ons_index].serv_ref.original_network_id,
            ons_data[ons_index].desc.desc_frequency,
            ons_data[ons_index].desc.desc_symbol_rate));

            ons->service_info[ons_index].serv_type = ons_data[ons_index].serv_type;

            ons->service_info[ons_index].flag_delivery_type = 0;
            if (ons_data[ons_index].free_ca_mode != 0)
                ons->service_info[ons_index].flag_delivery_type |=
                STORED_SERVICE_INFO_FLAG_FREE_CA_MODE_MASK;

            ons->service_info[ons_index].flag_delivery_type |= (DELIVERY_TYPE_SATELLITE &
                STORED_SERVICE_INFO_FLAG_DELIVERY_MASK);
            ons->service_info[ons_index].service_id = ons_data[ons_index].serv_ref.service_id;

            ons->service_info[ons_index].delivery_list_index =
                AddSatelliteDelivery(ons, &ons_data[ons_index]);
            if (ons->service_info[ons_index].delivery_list_index == ONS_INVALID_SLOT_ID)
            {
                DBS_LOG_INFO3(("CopySatelliteInfo: Unable to add delivery to "
                    "list index[%d]", ons_index));
                status = ERROR;
                break;
            }

            APIStrnCpy(ons->service_info[ons_index].serv_name,
                ons_data[ons_index].serv_name,
                EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME);
        }
        else
        {
            ons->service_info[ons_index].flag_delivery_type = DELIVERY_TYPE_INVALID;
        }

        ons->service_info[ons_index].pseudo_ch_number = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
        ons->service_info[ons_index].prev_service = ons_data[ons_index].prev_service;
        ons->service_info[ons_index].next_service = ons_data[ons_index].next_service;

        ons->service_info[ons_index].checksum = STORAGE_API_CheckSum(
            &ons->service_info[ons_index], sizeof(STORED_SERVICE_INFO));
    }
#endif
    return status;
}

static STATUS ExecuteMapper3SatelliteDelivery(STORED_SERVICE* ons, ULONG file_id)
{
    STATUS                                          status          = ERROR;
    FFS_ERROR                                       ffs_status      = FFS_ERR_NOT_SUPPORTED;
    ULONG                                           cache_size      = 0;
    ULONG                                           offset          = 0;
    UBYTE                                           header_checksum = 0;
    STORED_OTHER_NETWORK_SERVICE_HEADER_MAPPER_3*   header          = NULL;
    STORED_OTHER_NETWORK_SERVICE_MAPPER_3_SAT*      ons_data        = NULL;

    DBS_DECLARE_FUNCTION("ExecuteMapper3SatelliteDelivery");
    DBS_LOG_FN_ENTRY();

    cache_size = sizeof(STORED_OTHER_NETWORK_SERVICE_HEADER_MAPPER_3);
    header = (STORED_OTHER_NETWORK_SERVICE_HEADER_MAPPER_3*)DP_Malloc(cache_size);
    if (header != NULL)
    {
        memset(header, 0, cache_size);
        ffs_status = STORAGE_API_ReadFile(file_id, offset, (UBYTE*)header,
            &cache_size);
        if (ffs_status == FFS_ERR_OK)
        {
            offset += cache_size;
            cache_size = (EPGE_MAX_OTHER_NETWORK_SERVICES_STORED *
                            sizeof(STORED_OTHER_NETWORK_SERVICE_MAPPER_3_SAT));
            ons_data = (STORED_OTHER_NETWORK_SERVICE_MAPPER_3_SAT*)DP_Malloc(cache_size);
            if (ons_data != NULL)
            {
                ffs_status = STORAGE_API_ReadFile(file_id, offset,
                    (UBYTE*)ons_data, &cache_size);
                if (ffs_status == FFS_ERR_OK)
                {
                    header_checksum = STORAGE_API_CheckSum(header,
                            sizeof(STORED_OTHER_NETWORK_SERVICE_HEADER_MAPPER_3));
                    if (header_checksum == header->checksum)
                    {
                        /* ons->header->file_version - Do not change -
                           Control from the first time file creation - */
                        ons->header->last_free_slot = header->last_free_slot;
                        ons->header->last_used_slot = header->last_used_slot;
                        ons->header->first_service_slot = header->first_service;
                        ons->header->num_services_stored = header->total_num_services_stored;
                        ons->header->checksum = STORAGE_API_CheckSum(ons->header, sizeof(STORED_SERVICE_HEADER));
                        status = CopySatelliteInfo(ons, ons_data);
                    }
                    else
                    {
                        DBS_LOG_INFO3(("ExecuteMapper3SatelliteDelivery: "
                            "Header Checksum didn't match"));
                    }
                }
                else
                {
                    DBS_LOG_ERROR(("ExecuteMapper3SatelliteDelivery: "
                        "Failed to read ons data - ffs status[%d]", ffs_status));
                }
                DP_Free(ons_data);
            }
            else
            {
                DBS_LOG_ERROR(("ExecuteMapper3SatelliteDelivery: "
                    "Failed to allocate memory of size[%d]", cache_size));
            }
        }
        else
        {
            DBS_LOG_ERROR(("ExecuteMapper3SatelliteDelivery: "
                "Failed to read ons header - ffs status[%d]", ffs_status));
        }
        DP_Free(header);
    }
    else
    {
        DBS_LOG_ERROR(("ExecuteMapper3SatelliteDelivery: "
            "Failed to allocate memory of size[%d]", cache_size));
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

#if 0
static USHORT AddSatelliteDelivery(STORED_SERVICE* ons,
        STORED_OTHER_NETWORK_SERVICE_MAPPER_3_SAT* ons_data)
{
    USHORT                  delivery_index  = ONS_INVALID_SLOT_ID;
    ONS_DELIVERY            delivery_info   = {0};
    DELIVERY_DESC           desc            = {0};
    SATELLITE_DELIVERY*     sat_desc        = NULL;
    EPG_DELIVERY_DESC*      epg_desc        = NULL;
    SERVICE_REF*            srv_ref         = NULL;

    epg_desc = &ons_data->desc;
    srv_ref = &ons_data->serv_ref;

    delivery_info.type = DELIVERY_TYPE_SATELLITE;
    delivery_info.delivery.sat.ts_id = delivery_info.ts_id =
        srv_ref->transport_stream_id;
    delivery_info.delivery.sat.network_id = delivery_info.network_id =
        srv_ref->original_network_id;

    ONSUTIL_GetSatelliteDeliveryParams(epg_desc, &desc);
    sat_desc = &desc.network.satellite;

    /*
     * Converting above format to the below format to align the bits properly
     *
     * -------------------------------------------------------------------------------------------------
     * | Bit-7          | Bit-6 | Bit-5 | Bit-4    | Bit-3    | Bit-2    | Bit-1       | Bit-0         |
     * -------------------------------------------------------------------------------------------------
     * | west_east_flag | NA    | NA    | NA       | DVBS2   &   modulation  (3 bits)  | polarisation  |
     * -------------------------------------------------------------------------------------------------
     *
     */
    delivery_info.delivery.sat.flag  = (sat_desc->polarisation) &
        DELIVERY_SAT_POLARISATION_MASK;
    delivery_info.delivery.sat.flag |= (sat_desc->modulation & DELIVERY_SAT_MODULATION_MASK) <<
        DELIVERY_SAT_MODULATION_SHIFT;
    delivery_info.delivery.sat.flag |= (sat_desc->west_east_flag & DELIVERY_SAT_WEST_EAST_MASK) <<
        DELIVERY_SAT_WEST_EAST_SHIFT;
    ONSMAPPER_GetSatelliteIDFromNVRAM(ons_data->network_info_index,
        &delivery_info.delivery.sat.satellite_id);
    delivery_info.delivery.sat.frequency = sat_desc->frequency;
    delivery_info.delivery.sat.symbol_rate_fec_inner =
        (sat_desc->symbol_rate & DELIVERY_SAT_SYMBOL_RATE_MASK) << DELIVERY_SAT_SYMBOL_RATE_SHIFT;
    delivery_info.delivery.sat.symbol_rate_fec_inner |= sat_desc->FEC_inner &
        DELIVERY_SAT_FEC_INNER_MASK;

    delivery_index = ONSDB_AddDelivery(ons, &delivery_info, MASK_DELIVERY_ADDED_BY_NEW_SERVICE);
    return delivery_index;
}
#endif

#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
static STATUS CopyCableInfo(STORED_SERVICE *ons,
        STORED_OTHER_NETWORK_SERVICE_MAPPER_3_CAB *ons_data)
{

    STATUS  status      = OK;
#if 0
    ULONG   ons_index   = 0;
    /* This is just copy - no need for traversal as the indexing is not changed */
    for (ons_index = 0; ons_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;
        ons_index++)
    {
        memset(&ons->service_info[ons_index], 0, sizeof(STORED_SERVICE_INFO));
        if (ONSUTIL_IsValidServiceRef(&ons_data[ons_index].serv_ref) == TRUE)
        {
            CONTENT_DBG(("Tripplet[%d:%d:%d] freq[0x%x]",
                ons_data[ons_index].serv_ref.service_id,
                ons_data[ons_index].serv_ref.transport_stream_id,
                ons_data[ons_index].serv_ref.original_network_id,
                ons_data[ons_index].desc.desc_frequency));
            /* Not Required for Cable as it is used to map LNB config
            ons->service_info[ons_index].network_info_index = ons_data[ons_index].network_info_index;*/
            ons->service_info[ons_index].serv_type = ons_data[ons_index].serv_type;

            ons->service_info[ons_index].flag_delivery_type = 0;
            if (ons_data[ons_index].free_ca_mode != 0)
                ons->service_info[ons_index].flag_delivery_type |= STORED_SERVICE_INFO_FLAG_FREE_CA_MODE_MASK;
            if ((ons_data[ons_index].eit_sc_pf_flag & 0xf0) != 0)
                ons->service_info[ons_index].flag_delivery_type |= STORED_SERVICE_INFO_FLAG_EIT_PF_MASK;
            if ((ons_data[ons_index].eit_sc_pf_flag & 0x0f) != 0)
                ons->service_info[ons_index].flag_delivery_type |= STORED_SERVICE_INFO_FLAG_EIT_SC_MASK;

            ons->service_info[ons_index].flag_delivery_type |= (DELIVERY_TYPE_CABLE &
                STORED_SERVICE_INFO_FLAG_DELIVERY_MASK);

            ons->service_info[ons_index].service_id = ons_data[ons_index].serv_ref.service_id;
            ons->service_info[ons_index].delivery_list_index = AddCableDelivery(ons, &ons_data[ons_index].desc,
                &ons_data[ons_index].serv_ref);
            if (ons->service_info[ons_index].delivery_list_index == ONS_INVALID_SLOT_ID)
            {
                DBS_LOG_ERROR(("ExecuteMapper3CableDelivery: "
                    "Unable to add delivery to list index[%d]", ons_index));
                status = ERROR;
                break;
            }
            ons->service_info[ons_index].pseudo_ch_number = ons_data[ons_index].pseudo_ch_number;
            APIStrnCpy(ons->service_info[ons_index].serv_name, ons_data[ons_index].serv_name,
                EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME);
        }
        else
        {
            ons->service_info[ons_index].flag_delivery_type = DELIVERY_TYPE_INVALID;
        }

        ons->service_info[ons_index].prev_service = ons_data[ons_index].prev_service;
        ons->service_info[ons_index].next_service = ons_data[ons_index].next_service;

        ons->service_info[ons_index].checksum = STORAGE_API_CheckSum(
            &ons->service_info[ons_index], sizeof(STORED_SERVICE_INFO));
    }
#endif
    return status;
}

static STATUS ExecuteMapper3CableDelivery(STORED_SERVICE* ons, ULONG file_id)
{
    STATUS                                          status          = ERROR;
    FFS_ERROR                                       ffs_status      = FFS_ERR_NOT_SUPPORTED;
    ULONG                                           cache_size      = 0;
    ULONG                                           offset          = 0;
    UBYTE                                           header_checksum = 0;
    STORED_OTHER_NETWORK_SERVICE_HEADER_MAPPER_3*   header          = NULL;
    ONS_LAST_STORED_TIME_MAPPER_3_CAB*              ons_time        = NULL;
    STORED_OTHER_NETWORK_SERVICE_MAPPER_3_CAB*      ons_data        = NULL;

    DBS_DECLARE_FUNCTION("ExecuteMapper3CableDelivery");
    DBS_LOG_FN_ENTRY();

    cache_size = sizeof(STORED_OTHER_NETWORK_SERVICE_HEADER_MAPPER_3);
    header = (STORED_OTHER_NETWORK_SERVICE_HEADER_MAPPER_3*)DP_Malloc(cache_size);
    if (header != NULL)
    {
        memset(header, 0, cache_size);
        ffs_status = STORAGE_API_ReadFile(file_id, offset, (UBYTE*)header,
            &cache_size);
        if (ffs_status == FFS_ERR_OK)
        {
            offset += cache_size;
            cache_size = sizeof(ONS_LAST_STORED_TIME_MAPPER_3_CAB);
            ons_time = (ONS_LAST_STORED_TIME_MAPPER_3_CAB*)DP_Malloc(cache_size);
            if (ons_time != NULL)
            {
                ffs_status = STORAGE_API_ReadFile(file_id, offset,
                    (UBYTE*)ons_time, &cache_size);
                if (ffs_status == FFS_ERR_OK)
                {
                    offset += cache_size;
                    cache_size = EPGE_MAX_OTHER_NETWORK_SERVICES_STORED *
                        sizeof(STORED_OTHER_NETWORK_SERVICE_MAPPER_3_CAB);
                    ons_data = (STORED_OTHER_NETWORK_SERVICE_MAPPER_3_CAB*)
                                    DP_Malloc(cache_size);

                    if (ons_data != NULL)
                    {
                        ffs_status = STORAGE_API_ReadFile(file_id, offset,
                            (UBYTE*)ons_data, &cache_size);
                        if (ffs_status == FFS_ERR_OK)
                        {
                            header_checksum = STORAGE_API_CheckSum(header,
                                sizeof(STORED_OTHER_NETWORK_SERVICE_HEADER_MAPPER_3));
                            if (header_checksum == header->checksum)
                            {
                                /* ons->header->file_version - Do not change -
                                   Control from the first time file creation - */
                                ons->header->last_free_slot = header->last_free_slot;
                                ons->header->last_used_slot = header->last_used_slot;
                                ons->header->first_service_slot = header->first_service;
                                ons->header->num_services_stored =
                                    header->total_num_services_stored;
                                ons->header->modified_time =
                                    ons_time->last_stored_time;
                                ons->header->checksum = STORAGE_API_CheckSum(ons->header,
                                    sizeof(STORED_SERVICE_HEADER));

                                status = CopyCableInfo(ons, ons_data);
                            }
                            else
                            {
                                DBS_LOG_ERROR(("ExecuteMapper3CableDelivery: "
                                    "Header checksum didn't match"));
                            }
                        }
                        else
                        {
                            DBS_LOG_ERROR(("ExecuteMapper3CableDelivery: "
                                "Failed to read ons data - ffs status = [%d]",
                                ffs_status));
                        }
                        DP_Free(ons_data);
                    }
                    else
                    {
                        DBS_LOG_ERROR(("ExecuteMapper3SatelliteDelivery: "
                            "Failed to allocate memory of size[%d]", cache_size));
                    }
                }
                else
                {
                    DBS_LOG_ERROR(("ExecuteMapper3CableDelivery: "
                        "Failed to read ons time - ffs status[%d]", ffs_status));
                }
                DP_Free(ons_time);
            }
            else
            {
                DBS_LOG_ERROR(("ExecuteMapper3SatelliteDelivery: "
                    "Failed to allocate memory of size[%d]", cache_size));
            }
        }
        else
        {
            DBS_LOG_ERROR(("ExecuteMapper3CableDelivery: ",\
                "Failed to read ons header - ffs status[%d]", ffs_status));
        }
        DP_Free(header);
    }
    else
    {
        DBS_LOG_ERROR(("ExecuteMapper3SatelliteDelivery: "
            "Failed to allocate memory of size[%d]", cache_size));
    }

    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}

#if 0
static USHORT AddCableDelivery(STORED_SERVICE* ons, EPG_DELIVERY_DESC_EX* epg_desc,
    SERVICE_REF* srv_ref)
{
    USHORT                  delivery_index  =   ONS_INVALID_SLOT_ID;
    ONS_DELIVERY           delivery_info   =   {0};
    DELIVERY_DESC           desc            =   {0};
    CABLE_DELIVERY*         cab_desc        =   NULL;

    delivery_info.type = DELIVERY_TYPE_CABLE;
    delivery_info.delivery.cab.ts_id = delivery_info.ts_id = srv_ref->transport_stream_id;
    delivery_info.delivery.cab.network_id = delivery_info.network_id = srv_ref->original_network_id;

    ONSUTIL_GetCableDeliveryParams(epg_desc, &desc);
    cab_desc = &desc.network.cable;

    delivery_info.delivery.cab.fec_inner_outer =
            ((cab_desc->FEC_inner & 0x0f) << 0x4) | (cab_desc->FEC_outer& 0x0f);
    delivery_info.delivery.cab.frequency = epg_desc->desc_frequency;
    delivery_info.delivery.cab.modulation = cab_desc->modulation;
    delivery_info.delivery.cab.symbol_rate = epg_desc->desc_symbol_rate;

    delivery_index = ONSDB_AddDelivery(ons, &delivery_info,
                                        MASK_DELIVERY_ADDED_BY_NEW_SERVICE);

    return delivery_index;
}
#endif
#endif /* FEATURE_CABLE_SUPPORT */

static STATUS MapNwInfoIndexToSatelliteID(STORED_SERVICE* ons)
{
    STATUS  status                          = OK;
    USHORT  del_index                       = 0;
    ONS_DELIVERY_BUCKET* delivery_bucket    = NULL;
    ONS_SATELLITE_DELIVERY* sat_delivery    = NULL;

    delivery_bucket = ons->delivery_bucket_list[DELIVERY_TYPE_SATELLITE];
    while (delivery_bucket != NULL)
    {
        sat_delivery = delivery_bucket->list.sat;
        for (del_index = 0; del_index < delivery_bucket->delivery_bucket_size; del_index++)
        {
            if (sat_delivery[del_index].usage_count != 0)
            {
                ONSMAPPER_GetSatelliteIDFromNVRAM(sat_delivery[del_index].satellite_id,
                &sat_delivery[del_index].satellite_id);
                sat_delivery[del_index].checksum = ONS_DELIVERY_MODIFIED_MASK |
                    STORAGE_API_CheckSum((void*)&sat_delivery[del_index],
                        sizeof(ONS_SATELLITE_DELIVERY));
            }
        }
        /* Delivery header checksum is not changed because only
        mapping of network info index is done .There is no delivery
        has been added and deleted in this scenario */
        delivery_bucket->modified_flag = ONS_DELIVERY_BUCKET_MODIFIED_FLAG;
        delivery_bucket = (ONS_DELIVERY_BUCKET*)delivery_bucket->next_bucket;
    }

    /*  In this case the FFS file version is mismatched,so The satellite delivery
    n/w info index is mapped with satellite id and also file version is also
    incremented before writing into flash. */
    ons->header->file_version = ONS_FFS_SERVICE_FILE_VERSION_15;
    status = ONSDB_WriteCache(ons, 0, NULL);
    return status;
}

/* Mapper for NVRAM to FFS Storage change - defined in client configuration */
static STATUS ExecuteStorageChangedMapper(STORED_SERVICE* ons)
{
    STATUS                              status              = ERROR;
    NVRAM_OTHER_NETWORK_SERVICE_INFO*   nvram_buffer        = NULL;
    ULONG                               nvram_buffer_size   = 0;
    USHORT                              nvram_index         = 0;
    USHORT                              serv_count          = 0;
    USHORT                              num_svc             = EPGE_NV_MAX_OTHER_NETWORK_SERVICES;

    DBS_DECLARE_FUNCTION("ExecuteStorageChangedMapper");
    DBS_LOG_FN_ENTRY();

    nvram_buffer_size = (sizeof(NVRAM_OTHER_NETWORK_SERVICE_INFO) * num_svc);
    DBS_LOG_INFO3(("ExecuteStorageChangedMapper: num_svc[%d]", num_svc));

    if (nvram_buffer_size != 0)
    {
        nvram_buffer = (NVRAM_OTHER_NETWORK_SERVICE_INFO*) DP_Malloc((size_t)nvram_buffer_size);

        if (nvram_buffer != NULL)
        {
            status = STORAGE_API_GetOtherNetworkServiceInfo(nvram_buffer);

            if(status == OK)
            {
                for (;nvram_index < num_svc; nvram_index++)
                {
                    if ((ONSUTIL_IsValidServiceRef(&nvram_buffer[nvram_index].serv_ref) == TRUE))
                    {
                        DBS_LOG_INFO3(("ExecuteStorageChangedMapper: "
                            "Service Ref[%d:%d:%d] Added to service list",
                            nvram_buffer[nvram_index].serv_ref.service_id,
                            nvram_buffer[nvram_index].serv_ref.transport_stream_id,
                            nvram_buffer[nvram_index].serv_ref.original_network_id));

                        status = ONSDB_SetNVRAMServiceAtSlot(ons,
                            &nvram_buffer[nvram_index], serv_count, NULL);

                        if (status != OK)
                        {
                            DBS_LOG_ERROR(("ExecuteStorageChangedMapper: "
                                "Failed to add service at slot[%d]",
                                serv_count));
                            break;
                        }

                        serv_count++;
                    }
                }

                if (status == OK)
                {
                    DBS_LOG_ERROR(("ExecuteStorageChangedMapper: "
                        "Number of Service Mapped[%d]", serv_count));
                    ons->header->num_services_stored = serv_count;
                }
#if 0
                SDBMFAVDB_MapperRetainOldServiceList();
#endif
                memset(nvram_buffer, 0, nvram_buffer_size);

                /* After Copy Invalidating the NVRAM Other Network area to
                   remove all service */
                STORAGE_API_PutOtherNetworkServiceInfo(nvram_buffer);
            }
            else
            {
                DBS_LOG_ERROR(("ExecuteStorageChangedMapper: "
                    "NVRAM failed to retrieve ONS Info"));
            }
            DP_Free(nvram_buffer);
            nvram_buffer = NULL;
        }
        else
        {
            DBS_LOG_ERROR(("ExecuteStorageChangedMapper: "
                "Memory Allocation failed for retrieveing old ONS Info"));
        }
    }
    else
    {
        DBS_LOG_ERROR(("ExecuteStorageChangedMapper: NVRAM buffer size is 0"));
    }
    DBS_LOG_FN_EXIT((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    return status;
}
#endif /* FEATURE_FFS */


