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
*  Task/Module Name     : Service
*  File Name            : service_sdt.c
*  Author               : Pravallika Choudhary T & D.G.Patel
*  Originated           : 22-Aug-2013
*
*  Description          : Handles SDT data population
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>

/* General Includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apirtc.h"

#include "database.h"
#include "dvb.h"
#include "xt_t048.h"
#include "sienq.h"
#include "si_nq.h"

/* CMCF Includes */
#include "system_common.h"
#include <systemutil_thread.h>

/* Service includes */
#include "dp_common.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "service_db_cfg.h"
#include "service_internal.h"
#include "service_db.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "client_cfg.h"
#include "systemconfig.h"
#include "service_db.h"
#include "dp_cfg.h"
#include "db_util.h"

/*SafeC Includes*/
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* Intermodule Includes */
#include "ucos.h"
#include "system_common.h"
#include "rtc.h"
#include "oob.h"
#ifdef IP_REF_SI_CLIENT
#include "ref_client_api.h"
#include "ral.h"
#else
#include"cal_sienq.h"
#include "cmdc_api_pb.h"
#include "cmdc_api.h"
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#endif

//#define STREAM_TYPE_DATA_INDEX         (0)
#define COMPONENT_TYPE_DATA_INDEX        (1)
#define COMPONENT_TYPE_BUFFER_LENGTH     (COMPONENT_TYPE_DATA_INDEX + 1)
#define COMPONENT_DESCRIPTOR_TAG         (0x50)

static int32_t updateSDTinfo(DBS_SERVICE_INFO  *serv_info,
                             void              *user_info);

/* Public functions */
SYSTEM_STATUS DBS_SDT_ProcessNewSDT(
                            void                         *payload,
                            DBS_PL_APP_NEW_SDT_SUB_TABLE *app_sdt_payload,
                            bool                         *notify)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    PL_NEW_SDT_SUB_TABLE    *sdt_table = (PL_NEW_SDT_SUB_TABLE *)payload;
    SERVICE_REF             service_ref = {0};

    DBS_DECLARE_FUNCTION("DBS_SDT_ProcessNewSDT");
    DBS_LOG_FN_ENTRY();

    if (NULL == payload)
    {
        DBS_LOG_ERROR(("Payload is NULL"));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK((return_status = DBS_DB_DeleteSDTGenre(
                sdt_table->original_network_id, sdt_table->transport_stream_id))))
        {
            DBS_LOG_ERROR(("DBS_DB_DeleteSDTGenre(original_network_id: %d, " \
                "transport_stream_id: %d) failed with 0x%08X",
                    sdt_table->original_network_id,
                    sdt_table->transport_stream_id,
                    return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            service_ref.transport_stream_id = sdt_table->transport_stream_id;
            service_ref.original_network_id = sdt_table->original_network_id;
            DBS_DB_GetServiceByTripletMask(service_ref, updateSDTinfo, NULL);

            return_status = DP_API_STATUS_OK;
        }
    }

    if (DP_API_STATUS_OK == return_status)
    {
        app_sdt_payload->on_id = sdt_table->original_network_id;
        app_sdt_payload->ts_id = sdt_table->transport_stream_id;
        *notify = TRUE;

        DBS_LOG_INFO1(("Notifying New SDT: on_id[%d] ts_id[%d]",
                    app_sdt_payload->on_id, app_sdt_payload->ts_id));
    }

    /* Updating the cache service entries into actual db */
    DBS_DB_CommitTransaction(TRUE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_SDT_PopulateSDTData(
                            DBS_SERVICE_INFO * svc_info)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    STATUS              status = ERROR;
    SERV_INFO           service_info        = {0};
    DESC_INPUT_DATA     desc_input          = {0};
    uint16_t            epg_info_length     = sizeof(svc_info->epg_info_bit);
    UBYTE               rec_replay_data[RECORD_REPLAY_DESC_LENGTH]  = {0};
    USHORT              rec_replay_data_length = RECORD_REPLAY_DESC_LENGTH;
#ifdef FEATURE_VWS_SUPPORT
    UBYTE               svc_name[MAX_SERVICE_NAME] = "";
    UBYTE               svc_descr[MAX_CMDC_SERVICE_DESC_LEN] = "";
    UBYTE               svc_provider_name[MAX_PROVIDER_NAME] = "";
    USHORT              length_to_copy                       = 0;
#endif
    /* Second byte value will be our componnet type so restricting size to 2*/
    USHORT              comp_desc_buffer_length = COMPONENT_TYPE_BUFFER_LENGTH;
    UBYTE               comp_desc_info[COMPONENT_TYPE_BUFFER_LENGTH] = {0};
    uint8_t *           app_info_data = NULL;
    uint16_t            app_info_length = 0U;


    DBS_DECLARE_FUNCTION("DBS_SDT_PopulateSDTData");
    DBS_LOG_FN_ENTRY();

    if(DP_API_STATUS_OK != DBS_SDT_GetServiceName(svc_info))
    {
        DBS_LOG_WARN(("Get ServiceName failed status: 0x%08X", status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        status = DVBSI_GetServiceInfo(&(svc_info->serv_ref), &service_info);
        if ( (status != OK) &&
             (status != NOT_AVAILABLE) &&
             (status != DB_SECTION_UNAVAILABLE) &&
             (status != DB_SUB_TABLE_UNAVAILABLE) &&
             (status != DB_TABLE_TIMEOUT) )
        {
            DBS_LOG_WARN(("DVBSI_GetServiceInfo status: 0x%08X", status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            if(service_info.eitsc_flag)
                svc_info->system_flags |= BIT_EIT_SCH_AVAIL;
            if(service_info.eitpf_flag)
                svc_info->system_flags |= BIT_EIT_PF_AVAIL;
            if(service_info.free_ca_mode)
                svc_info->system_flags |= BIT_FREE_CA_MODE;
            if(service_info.running_status)
                svc_info->system_flags |= (service_info.running_status << 3);

            desc_input.type.service_ref =&(svc_info->serv_ref);
            desc_input.tag = (uint8_t)(LOCATE_SERVICE_REF);

            status = APIGetDescriptor(
                        RECORD_REPLAY_DESCRIPTOR,
                        SDT,
                        (ULONG)NDS_PRIVATE_DATA_SPECIFIER,
                        desc_input,
                        &rec_replay_data[0],
                        &rec_replay_data_length);
            DBS_LOG_INFO3(("APIGetDescriptor: status[%d] ch_no[%d] "
                "rec_replay_info_byte_0[%d] rec_replay_info_byte_1[%d] len[%d]", status, svc_info->pseudo_ch,
                 rec_replay_data[0], rec_replay_data[1], rec_replay_data_length));
            if ( (status != OK) &&
                 (status != NOT_AVAILABLE) &&
                 (status != DB_SECTION_UNAVAILABLE) &&
                 (status != DB_SUB_TABLE_UNAVAILABLE) &&
                 (status != DB_TABLE_TIMEOUT) )
            {
                DBS_LOG_WARN(("APIGetDescriptor status: 0x%08X", status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                /* record replay descriptor available */
                svc_info->system_flags |= BIT_IS_RECORD_REPLAY_DESC_AVAILABLE;
                svc_info->system_flags |= ((rec_replay_data[0] & DP_BIT_MASK_RECORDABLE) << RECORD_REPLAY_INFO_VALUE_SHIFT);
                if (rec_replay_data[0] & DP_BIT_MASK_CATCHUP)
                {
                    svc_info->system_flags |= BIT_IS_CATCHUP;
                }
                if (rec_replay_data[0] & DP_BIT_MASK_NPVR)
                {
                    svc_info->system_flags |= BIT_IS_NPVR;
                }
                if (rec_replay_data[0] & DP_BIT_MASK_RESTARTABLE)
                {
                    svc_info->system_flags |= BIT_IS_RESTART;
                }
                if (rec_replay_data[1] & DP_BIT_MASK_NLP)
                {
                    svc_info->system_flags |= (ULONG)BIT_IS_NLP;
                }
                return_status = DP_API_STATUS_OK;
            }

            status = APIGetDescriptor(
                        0xCC,
                        SDT,
                        (ULONG)NDS_PRIVATE_DATA_SPECIFIER,
                        desc_input,
                        &(svc_info->epg_info_bit),
                        &epg_info_length);
            DBS_LOG_INFO3(("APIGetDescriptor: status[%d] epg_info[%d] len[%d]",
                status, svc_info->epg_info_bit, epg_info_length));
            if ( (status != OK) &&
                 (status != NOT_AVAILABLE) &&
                 (status != DB_SECTION_UNAVAILABLE) &&
                 (status != DB_SUB_TABLE_UNAVAILABLE) &&
                 (status != DB_TABLE_TIMEOUT) )
            {
                DBS_LOG_WARN(("APIGetDescriptor status: 0x%08X", status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
#ifndef ENABLE_PRIVATE_COMPONENT_DESCRIPTOR
            status = APIGetDescriptor(COMPONENT_DESCRIPTOR_TAG, SDT, (ULONG)0,desc_input, comp_desc_info, &comp_desc_buffer_length);
#else
            status = APIGetDescriptor(COMPONENT_DESCRIPTOR_TAG, SDT, (ULONG)NDS_PRIVATE_DATA_SPECIFIER,desc_input, comp_desc_info, &comp_desc_buffer_length);
#endif/* ENABLE_PRIVATE_COMPONENT_DESCRIPTOR */
            if ( (status != OK) &&
                 (status != NOT_AVAILABLE) &&
                 (status != DB_SECTION_UNAVAILABLE) &&
                 (status != DB_SUB_TABLE_UNAVAILABLE) &&
                 (status != DB_TABLE_TIMEOUT) )
            {
                DBS_LOG_WARN(("APIGetDescriptor status: 0x%08X", status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                /*Stream type will be in (desc_info[0]&(0x0F))*/
                svc_info->component_type = comp_desc_info[COMPONENT_TYPE_DATA_INDEX];
                return_status = DP_API_STATUS_OK;
            }
            svc_info->app_info_obj = NULL;
            svc_info->app_info_obj_length = 0;
            app_info_data = DP_Malloc(APP_INFO_DESC_MAX_LENGTH);
            app_info_length = APP_INFO_DESC_MAX_LENGTH - 1; /* 1 byte for null charecter*/
            if(NULL == app_info_data)
            {
                DBS_LOG_ERROR(("failed to allocated %d bytes to read app_info descriptor", APP_INFO_DESC_MAX_LENGTH));
                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                memset_s((void*)app_info_data, APP_INFO_DESC_MAX_LENGTH, 0, APP_INFO_DESC_MAX_LENGTH);
                status = APIGetDescriptor(
                            APP_INFO_DESCRIPTOR,
                            SDT,
                            (ULONG)NDS_PRIVATE_DATA_SPECIFIER,
                            desc_input,
                            app_info_data,
                            &app_info_length);
                DBS_LOG_INFO3(("APIGetDescriptor: status[%d] app_info len[%d], app_info buffer len[%d]",
                    status, app_info_length, APP_INFO_DESC_MAX_LENGTH));
                if ( (status != OK) &&
                     (status != NOT_AVAILABLE) &&
                     (status != DB_SECTION_UNAVAILABLE) &&
                     (status != DB_SUB_TABLE_UNAVAILABLE) &&
                     (status != DB_TABLE_TIMEOUT))
                {
                    DBS_LOG_WARN(("APIGetDescriptor: app_info status: 0x%08X", status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else if ((status == OK) && (APP_INFO_LENGTH(app_info_length) > APP_INFO_DESC_MAX_LENGTH))
                {
                    DBS_LOG_WARN(("app_info data length (%d) exceeds max expected length (%d)",
                        APP_INFO_LENGTH(app_info_length),APP_INFO_DESC_MAX_LENGTH));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else if (status == OK)
                {
                    app_info_length = APP_INFO_LENGTH(app_info_length);
                    /* first byte in descriptor is 'box_types' which can be ignored
                     * descriptor raw value ex: '2AppId:netflix' => here '2' is box_type which is not used.
                     * JSON value to be set : '{"uri":"AppId:Netflix"}' */
                    if(NULL != (svc_info->app_info_obj = DP_Malloc(app_info_length)))
                    {
                        svc_info->app_info_obj_length = app_info_length - 1; /*excluding null terminator*/
                        memset_s((void*)svc_info->app_info_obj, app_info_length, 0, app_info_length);
                        snprintf(svc_info->app_info_obj,
                            app_info_length,
                            APP_INFO_JSON,
                            app_info_data + 1);
                        /*ensuring string is null terminated.*/
                        svc_info->app_info_obj[svc_info->app_info_obj_length] = 0x00;
                        return_status = DP_API_STATUS_OK;
                        DBS_LOG_INFO3(("app_info json:: %s",
                            svc_info->app_info_obj));
                    }
                    else
                    {
                        return_status = DP_API_STATUS_NOT_OK;
                        DBS_LOG_WARN(("app_info: failed to allocate memory"));
                    }
                }
                //freeing temporary buffer
                DP_Free(app_info_data);
                app_info_data = NULL;
            }
        }
    }
#ifdef FEATURE_VWS_SUPPORT
    /*ULive02383093 : Currently only service name is populated from broadcast side. But
    added the code to handle special characters for provider name
    and description for safer side if the fields are populated in future
    -2 because to have place for null termination and to handle worst case if the
    last character in string is special character length_to_copy is again
    modified in DB_UTIL_HandleSpecialCharacters function depending on last character(special or normal) of string*/

    if (svc_info->service_name)
    {
        length_to_copy = strlen((const char *)svc_info->service_name);
        length_to_copy = (length_to_copy >= (MAX_SERVICE_NAME - 2)) ? ( MAX_SERVICE_NAME - 2) : length_to_copy;
        DB_UTIL_HandleSpecialCharacters((UBYTE*)svc_info->service_name, (UBYTE*)svc_name,&length_to_copy);
        memcpy(svc_info->service_name, svc_name, length_to_copy);
    }
    if (svc_info->service_provider)
    {
        length_to_copy = strlen((const char *)svc_info->service_provider);
        length_to_copy = (length_to_copy >= (MAX_PROVIDER_NAME - 2)) ? ( MAX_PROVIDER_NAME - 2) : length_to_copy;
        DB_UTIL_HandleSpecialCharacters((UBYTE*)svc_info->service_provider, (UBYTE*)svc_provider_name,&length_to_copy);
        memcpy(svc_info->service_provider, svc_provider_name, length_to_copy);
    }
    if (svc_info->serv_descr)
    {
        svc_info->serv_descr_length = (svc_info->serv_descr_length >= (MAX_SERVICE_DESC_LEN- 2)) ? ( MAX_SERVICE_DESC_LEN - 2) : svc_info->serv_descr_length;
        DB_UTIL_HandleSpecialCharacters((UBYTE*)svc_info->serv_descr, (UBYTE*)svc_descr,(USHORT *)&svc_info->serv_descr_length);
        memcpy(svc_info->serv_descr, svc_descr, svc_info->serv_descr_length);
    }
#endif

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_SDT_GetServiceName(
                            DBS_SERVICE_INFO * svc_info)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    STATUS          status = ERROR;
    USHORT          service_name_len = 0;

    DBS_DECLARE_FUNCTION("DBS_SDT_GetServiceName");
    DBS_LOG_FN_ENTRY();

    /* Get serv_name & fill in slot in Bat Service Data structure */
    status = APIServiceName(
                &(svc_info->serv_ref),
                (uint8_t *)svc_info->service_name,
                MAX_SERVICE_NAME);
    if ( (status != OK) &&
         (status != NOT_AVAILABLE) &&
         (status != DB_SECTION_UNAVAILABLE) &&
         (status != DB_SUB_TABLE_UNAVAILABLE) &&
         (status != DB_TABLE_TIMEOUT) )
    {
        DBS_LOG_ERROR(("APIServiceName status: 0x%08X", status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        APIStrLen(svc_info->service_name, &service_name_len);
        status = DPUTIL_ConvertToDBString(svc_info->service_name,
                                          &service_name_len,
                                          MAX_SERVICE_NAME);

        DBS_LOG_INFO1(("DPUTIL_ConvertToDBString: status:%d service_name:%s length: %d",
                status, svc_info->service_name, service_name_len));
        if (OK != status)
        {
                return_status = DP_API_STATUS_NOT_OK;
        }
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}


SYSTEM_STATUS DBS_SDT_StoreSDTGenreData(
                        SERVICE_REF     serv_ref,
                        uint16_t        pseudo_ch)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    STATUS              status = ERROR;
    uint8_t             genre_desc_tag = 0;
    uint8_t             genre_index = 0;
    DESC_GENRE_INFO     genre_epg_info = {0};

    DBS_DECLARE_FUNCTION("DBS_SDT_StoreSDTGenreData");
    DBS_LOG_FN_ENTRY();
    DBS_LOG_PARAMS(("Serv_ref: %d.%d.%d pseudo_ch: %d",
        serv_ref.service_id, serv_ref.transport_stream_id,
        serv_ref.original_network_id, pseudo_ch));

    /* Get serv_genre & fill in slot in Bat Service Data structure */
    genre_desc_tag = CLIENT_GetGenreDescriptorTag();

    status = APIGetGenreInfo(serv_ref, &genre_epg_info, genre_desc_tag);
    if (status != OK)
    {
        DBS_LOG_WARN(("APIGetGenreInfo() return: 0x%08X "
                "!!! Ignoring status [0x%08X] !!!", status, status));
        return_status = DP_API_STATUS_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
        for (genre_index = 0; genre_index < genre_epg_info.num_of_genres; genre_index++)
        {
            if (!SYSTEM_STATUS_IS_OK((return_status = DBS_DB_Insert_Genre(
                        pseudo_ch, genre_epg_info.service_genre_bytes[genre_index]))))
            {
                DBS_LOG_ERROR(("genre_index: %d => DBS_DB_Insert_Genre(pseudo_ch: %d, Genre: %d) failed with 0x%08X",
                    genre_index, pseudo_ch, genre_epg_info.service_genre_bytes[genre_index], return_status));

                break;
            }
        }
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static int32_t updateSDTinfo(DBS_SERVICE_INFO  *serv_info,
                             void              *user_info)
{
    int32_t             sqlite_status = SQLITE_OK;
    SYSTEM_STATUS       int_status = DP_API_STATUS_NOT_OK;
    DBS_SERVICE_INFO    service_info = {{0}};

    DBS_DECLARE_FUNCTION("updateSDTinfo");

    service_info.serv_ref = serv_info->serv_ref;
    service_info.pseudo_ch = serv_info->pseudo_ch;

    if (!SYSTEM_STATUS_IS_OK((int_status = DBS_SDT_PopulateSDTData(&service_info))))
    {
        DBS_LOG_ERROR(("DBS_SDT_PopulateSDTData() failed with 0x%08X", int_status));

        sqlite_status = SQLITE_DONE;
    }
    else if (!SYSTEM_STATUS_IS_OK(int_status = DBS_DB_UpdateSDTInfo(&service_info)))
    {
        DBS_LOG_ERROR(("DBS_DB_UpdateSDTInfo() failed with 0x%08X", int_status));

        sqlite_status = SQLITE_DONE;
    }
    else if (!SYSTEM_STATUS_IS_OK(int_status = DBS_SDT_StoreSDTGenreData(
                    service_info.serv_ref, service_info.pseudo_ch)))
    {
        DBS_LOG_ERROR(("populateGenreData() failed with 0x%08X", int_status));

        sqlite_status = SQLITE_DONE;
    }
    else
    {
        sqlite_status = SQLITE_OK;
    }
    return sqlite_status;
}

#ifdef __cplusplus

}

#endif

