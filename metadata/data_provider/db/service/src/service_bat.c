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
*  File Name            : service_bat.c
*  Author               : Pravallika Choudhary T & D.G.Patel
*  Originated           : 22-Aug-2013
*
*  Description          : Handles BAT data population

*******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* General Includes */
#include "type.h"
#include "xtvtypes.h"
#include "device.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

/* API Includes */
#include "apitype.h"
#include "apisvm.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "locator.h"
#include "service_common.h"

/* App Engine Includes */
#include "locator.h"

/* CMCF Includes */
#include "system_common.h"

/* Service includes */
#include "dp_common.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "db_client_api.h"
#include "dbsadapter.h"
#include "service_db_cfg.h"
#include "service_cfg.h"
#include "service_internal.h"
#include "service_db.h"
#include "client_cfg.h"

#define NIT_OTHER_NETWORK_ID    (0xFFF0)
#define SERV_NULL_PSEUDO        (0xFFFFU)

typedef enum _DBS_PSEUDO_CHANNEL_ITERATOR
{
    DBS_PSEUDO_CHANNEL_ITERATOR_PREV = 0,
    DBS_PSEUDO_CHANNEL_ITERATOR_CURR = 1,
    DBS_PSEUDO_CHANNEL_ITERATOR_NEXT = 2
} DBS_PSEUDO_CHANNEL_ITERATOR;

typedef struct __DBS_BAT_SERVICE_INFO
{
    DBS_SERVICE_INFO    *svc_info;
    uint16_t            num_service;
    uint16_t            serv_index;
    bool                is_bat_updated;
} DBS_BAT_SERVICE_INFO;

/* Static variables */
static DBS_UNAUTHORIZE_NIT_TABLE_STATUS
                    f_dbs_nit_authorization_status = {DBS_AUTHORIZATION_STATUS_NONE, {0}};
static bool         f_dbs_bat_acquired = FALSE;
static uint16_t     f_dbs_nit_table_network_id = 0;
static bool         f_dbs_bat_commence_flag = FALSE;
static bool         f_dbs_nit_commence_flag = FALSE;
static bool         f_dbs_sdt_commence_flag = FALSE;
static int16_t      f_dbs_bat_version_number = -1;

/* Static functions */
static uint16_t getNetworkID(void);
static SYSTEM_STATUS insertBatServices(DBS_PL_APP_NEW_BAT_SUB_TABLE *bat_table, UBYTE version_number);
static SYSTEM_STATUS insertServiceDeliveryInfo(
                            DBS_SERVICE_INFO               *svc_info,
                            bool                            is_update);
static SYSTEM_STATUS commenceServiceTableEnquiry(
                            TABLE_TYPE table);
static SYSTEM_STATUS getBATEntry (
                            uint16_t            bat_index,
                            uint16_t            bouquet_id,
                            DBS_SERVICE_INFO *  svc_info);
static SYSTEM_STATUS getPseudoChannelFromCore(
                            SERVICE_REF                     serv_ref,
                            SERVICE_CHANNEL_NUM *           channel_num,
                            DBS_PSEUDO_CHANNEL_ITERATOR    reteriew_dir,
                            uint16_t                        bouquet_id,
                            TABLE_TYPE                      table);
static SYSTEM_STATUS finishServiceTableEnquiry (
                            TABLE_TYPE table);
static bool enableEITScheduleInfo(SERVICE_TYPE serv_type, SERVICE_REF *serv_ref);

extern STATUS GetDeliverySystemDescriptorTag(TRANSPORT_REF *transport_ref, UBYTE *delivery_tag);
extern UBYTE ConvertCoreDelTagToApiDelTag(UBYTE core_tag);
extern void GetCurrentDeliveryTag(UBYTE * delivery_tag);

static int32_t updateNITinfo(DBS_SERVICE_INFO  *serv_info,
                             void              *user_info);

static SYSTEM_STATUS GetBatServiceInfo(uint16_t         bouquet_id,
                                       uint16_t         num_services,
                                       uint16_t         *collected_service_count,
                                       DBS_SERVICE_INFO *svc_info);

static int32_t DbServiceInfoCb(DBS_SERVICE_INFO  *service_info, void *user_info);

static bool IsBatUpdated(uint16_t num_services, DBS_SERVICE_INFO *svc_info);

/* Public functions */
SYSTEM_STATUS DBS_BAT_ProcessNewNIT (
                        void *                          payload,
                        DBS_PL_APP_NEW_NIT_SUB_TABLE *  app_nit_payload,
                        bool *                          notify)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    STATUS                  status = ERROR;
    PL_NEW_NIT_SUB_TABLE    *nit_payload = {0};
    uint16_t *              broadcaster_network_ids = NULL;
    uint8_t                 no_of_network_ids = 0;
    uint16_t                test_network_id = 0;
    uint16_t                network_id = 0;
    uint8_t                 count = 0;
    SERVICE_REF             service_ref_prev = {0};
    SERVICE_REF             service_ref = {0};

    DBS_DECLARE_FUNCTION("DBS_BAT_ProcessNewNIT");
    DBS_LOG_FN_ENTRY();

    if (NULL == payload)
    {
        DBS_LOG_ERROR(("Payload is NULL"));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        nit_payload = (PL_NEW_NIT_SUB_TABLE*)payload;
        network_id = getNetworkID();

        status = CLIENT_GetTestNetworkId(&test_network_id);
        if ((status == OK) && (nit_payload->network_id == test_network_id))
        {
            /* Since the NIT is matching with the test Network the
             * broadcaster NIT stored in NVRAM should be changed to
             * test network ID which is done in apptask */
            if (network_id != test_network_id)
            {
                network_id = test_network_id;
            }

            DBS_LOG_INFO2(("test_network_id: %d", network_id));
        }
        else if (OK == CLIENT_GetBroadcasterNetworkIdList(
                                &broadcaster_network_ids,
                                &no_of_network_ids))
        {
            for (count = 0; count < no_of_network_ids; count++)
            {
                if (broadcaster_network_ids[count] == nit_payload->network_id)
                {
                    /*
                     * ULive00954926 - Since the NIT is matching with the Broadcaster NIT,
                     * the Test Network Id stored in NVRAM should be changed to Broadcaster
                     * Network Id.
                     */
                    if (network_id != broadcaster_network_ids[count])
                    {
                        network_id = broadcaster_network_ids[count];
                        break;
                    }
                    DBS_LOG_INFO2(("broadcaster_network_id: %d", network_id));
                }
            }
        }

#ifdef WIN32
        nit_payload->network_id = network_id;
#endif

        if ((nit_payload->network_id == network_id || network_id == 0) &&
            (nit_payload->network_id != NIT_OTHER_NETWORK_ID))
        {
            if ((TRUE == g_dp_configurations.process_new_table) &&
                (TRUE == CLIENT_IsSignedNITEnable()))
            {
                f_dbs_nit_authorization_status.nit_authorization_status
                        = DBS_AUTHORIZED_SI_TABLE;
                if ( (TRUE == f_dbs_bat_acquired) &&
                     (FALSE == CLIENT_IsOpenBATFilteringEnabled()))
                {
                    app_nit_payload->enable_bouquet = TRUE;
                    f_dbs_bat_acquired = FALSE;
                }
            }

            app_nit_payload->network_id = network_id;
            f_dbs_nit_table_network_id = network_id;

            /* Fix for deliveryType not populated for other network services.*/
            /* service_ref.original_network_id = network_id; */
            DBS_DB_GetServiceByTripletMask(service_ref,
                updateNITinfo, (void *)&service_ref_prev);

            return_status = DP_API_STATUS_OK;

            *notify = TRUE;
            DBS_LOG_INFO1(("Notifying New NIT: network_id[%d]",
                        app_nit_payload->network_id));
        }
        else if (nit_payload->network_id == NIT_OTHER_NETWORK_ID)
        {
            /* Register NIT supplementary section, triggers the new NIT notification from Core.
             * The same has to be notified to AppEngine for Service list update.
             */
            app_nit_payload->network_id = nit_payload->network_id;
            *notify = TRUE;
            DBS_LOG_INFO1(("Notifying New NIT: network_id[%d]", app_nit_payload->network_id));
            return_status = DP_API_STATUS_OK;
        }
    }

    /* Updating the cache service entries into actual db */
    DBS_DB_CommitTransaction(TRUE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_BAT_ProcessNITSignFailed(
                        void *                          payload,
                        DBS_PL_APP_NEW_NIT_SUB_TABLE *  app_nit_payload,
                        bool *                          notify)
{
    SYSTEM_STATUS               return_status = DP_API_STATUS_NOT_OK;
    PL_NEW_NIT_SUB_TABLE *      nit_table  = NULL;

    DBS_DECLARE_FUNCTION("DBS_BAT_ProcessNITSignFailed");
    DBS_LOG_FN_ENTRY();

    if (NULL == payload)
    {
        DBS_LOG_ERROR(("Payload is NULL"));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (CLIENT_IsSignedNITEnable())
    {
        nit_table = (PL_NEW_NIT_SUB_TABLE *)payload;

        DBS_LOG_INFO2(("network_id: %d", nit_table->network_id));

        f_dbs_nit_authorization_status.nit_authorization_status =
            DBS_UNAUTHORIZED_SI_TABLE;
        f_dbs_nit_authorization_status.unauthorized_nit_payload.network_id =
            nit_table->network_id;

        /* Notify NIT status to client */
        app_nit_payload->network_id = nit_table->network_id;
        *notify = TRUE;

        return_status = DP_API_STATUS_OK;
    }

    DBS_LOG_FN_EXIT (return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_BAT_ProcessNewBAT(
                        void *                          payload,
                        DBS_PL_APP_NEW_BAT_SUB_TABLE *  app_bat_payload,
                        bool *                          notify)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    bool                    table_load_status = FALSE;
    PL_NEW_BAT_SUB_TABLE *  bat_payload = NULL;
    uint16_t                bouquet_id = 0;

    DBS_DECLARE_FUNCTION("DBS_BAT_ProcessNewBAT");
    DBS_LOG_FN_ENTRY();

    if (NULL == payload)
    {
        DBS_LOG_ERROR(("Payload is NULL"));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
        bat_payload = (PL_NEW_BAT_SUB_TABLE *)payload;
        bouquet_id = g_dp_configurations.bouquet_id;

        if ((TRUE == CLIENT_IsOpenBATFilteringEnabled()) &&
            (bouquet_id != bat_payload->bouquet_id))
        {
            DP_API_SetConfigParams(
                DP_API_CONFIG_PARAMS_BOUQUET_ID,
                (void*)&(bat_payload->bouquet_id));
            bouquet_id = bat_payload->bouquet_id;
        }

        DBS_LOG_INFO2(("bouquet_id: %d, bat_payload->bouquet_id: %d process_new_table: %d version_number: %d f_dbs_bat_version_number: %d",
            bouquet_id, bat_payload->bouquet_id, g_dp_configurations.process_new_table, bat_payload->version_number, f_dbs_bat_version_number));

#ifdef WIN32 /* For simulator */
        bat_payload->bouquet_id = bouquet_id;
#endif

        if ( (bat_payload->bouquet_id == bouquet_id) ||
             (DBS_IsValidCMDCBouquetID(bouquet_id, bat_payload->bouquet_id)) )
        {
            /* Check the table processing is enabled */
            if (TRUE == g_dp_configurations.process_new_table)
            {
                DBS_LOG_INFO2(("EV_NEW_BAT_SUB_TABLE Process NEW BAT Table"));

                if ((FALSE == CLIENT_IsSignedNITEnable()) ||
                    (f_dbs_nit_authorization_status.nit_authorization_status ==
                        DBS_AUTHORIZED_SI_TABLE))
                {
                    DBS_LOG_INFO2(("Authorized nit has collected"));
                    table_load_status = TRUE;
                }
                else if (TRUE == CLIENT_IsSignedNITEnable())
                {
                    /*
                     * when "NIT authorization status" set as invalid,
                     * if STB receive the new bat sub table notification,
                     * we should not build the service list at this moment.
                     * But have to rebuild the service list when the
                     * "nit_authorization_status" flag become as valid.
                     */
                    DBS_LOG_WARN(("authorized nit was not collected"));

                    f_dbs_bat_acquired = TRUE;
                }

                if (TRUE == table_load_status)
                {
                    app_bat_payload->bouquet_id = bat_payload->bouquet_id;
                    if(SYSTEM_STATUS_IS_OK((return_status =
                            insertBatServices(app_bat_payload, bat_payload->version_number))))
                    {
                        *notify = TRUE;
                    }
                }
            }
        }
    }
    DBS_LOG_INFO1(("DBS_BAT_ProcessNewBAT: return_status[0x%X] *notify[%d]", return_status, *notify));
    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_EnableAllEITScheduleInfo(
                            DBS_SERVICE_INFO * svc_info)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    uint32_t        eit_enable_flag = 0;

    DBS_DECLARE_FUNCTION("DBS_EnableAllEITScheduleInfo");
    DBS_LOG_FN_ENTRY();

    if ((svc_info->system_flags & BIT_SERVICE_IN_BAT) &&
        (BIT_EIT_ENABLE_STATUS_SAT != (svc_info->system_flags & BIT_EIT_ENABLE_STATUS_SAT)) &&
        (TRUE == CLIENT_IsEITAcquisitionEnabledFromSource(EIT_ACQUISTION_SOURCE_BROADCAST)))
    {
        eit_enable_flag = BIT_EIT_ENABLE_STATUS_SAT;
    }
    else if ((svc_info->system_flags & BIT_SERVICE_IN_IP) &&
        (BIT_EIT_ENABLE_STATUS_IP != (svc_info->system_flags & BIT_EIT_ENABLE_STATUS_IP)) &&
        (TRUE == CLIENT_IsEITAcquisitionEnabledFromSource(EIT_ACQUISTION_SOURCE_IP)))
    {
        eit_enable_flag = BIT_EIT_ENABLE_STATUS_IP;
    }

    if (eit_enable_flag != 0)
    {
        DBS_LOG_INFO1(("Enable EIT for ServRef[%d %d %d] flag[%u]",
            svc_info->serv_ref.service_id,
            svc_info->serv_ref.transport_stream_id,
            svc_info->serv_ref.original_network_id,
            eit_enable_flag));

        if (TRUE == enableEITScheduleInfo(svc_info->serv_type, &(svc_info->serv_ref)))
        {
            svc_info->system_flags |= eit_enable_flag;
        }
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_GetNITAuthorizationStatus(
                        DBS_UNAUTHORIZE_NIT_TABLE_STATUS* nit_status)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_GetNITAuthorizationStatus");
    DBS_LOG_FN_ENTRY();

    nit_status->nit_authorization_status =
            f_dbs_nit_authorization_status.nit_authorization_status;
    nit_status->unauthorized_nit_payload =
            f_dbs_nit_authorization_status.unauthorized_nit_payload;

    return_status = DP_API_STATUS_OK;
    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_BAT_EnableAllEITScheduleInfo(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DBS_DECLARE_FUNCTION("DBS_BAT_EnableAllEITScheduleInfo");
    DBS_LOG_FN_ENTRY();

    DBS_DB_EnableAllEITScheduleInfo();

    /* Reset queries, to remove cache info */
    DBC_NotifyClient(DBSAdapter_GetClientHandle(), EVENT_DBS_EPG_LANG_UPDATED, NULL);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_BAT_DisableAllEITScheduleInfo(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DBS_DECLARE_FUNCTION("DBS_BAT_DisableAllEITScheduleInfo");
    DBS_LOG_FN_ENTRY();

    DBS_DB_DisableAllEITScheduleInfo();

    APIDisableAllEitServices(EIT_SCHED);
    APIDisableAllEitServices(EIT_REF);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_BAT_DisableEITScheduleInfo(uint8_t delivery_tag)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DBS_DECLARE_FUNCTION("DBS_BAT_DisableEITScheduleInfo");
    DBS_LOG_FN_ENTRY();

    DBS_DB_DisableEITScheduleInfo(delivery_tag);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_BAT_ProcessNewEITREF(
                        void *                              payload,
                        DBS_PL_APP_NEW_EIT_REF_SUB_TABLE *  app_eitref_payload,
                        bool *                              notify)
{
    SYSTEM_STATUS                   return_status = DP_API_STATUS_NOT_OK;
    PL_APP_NEW_EIT_REF_SUB_TABLE *  eitref_payload = NULL;

    DBS_DECLARE_FUNCTION("DBS_BAT_ProcessNewEITREF");
    DBS_LOG_FN_ENTRY();

    if (NULL == payload)
    {
        DBS_LOG_ERROR(("Payload is NULL"));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        eitref_payload = (PL_APP_NEW_EIT_REF_SUB_TABLE *)payload;

        return_status = DBS_DB_UpdateSystemFlag(IGNORE_DB_SERVICE_TYPE,
                            DP_GET_SERVICE_TRIPLET(
                                eitref_payload->service.original_network_id,
                                eitref_payload->service.transport_stream_id,
                                eitref_payload->service.service_id),
                            IGNORE_FLAG_RESET, BIT_EIT_TABLE1_LOADED);
        if (DP_API_STATUS_OK == return_status)
        {
            app_eitref_payload->service = eitref_payload->service;
            *notify = TRUE;
        }
    }

    /* Updating the cache service entries into actual db */
    DBS_DB_CommitTransaction(TRUE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_BAT_ProcessNewEITSCH(
                        void *                              payload,
                        DBS_PL_APP_NEW_EIT_SCH_SUB_TABLE *  app_eitsch_payload,
                        bool *                              notify)
{
    SYSTEM_STATUS                   return_status = DP_API_STATUS_NOT_OK;
    uint32_t                        system_flag = BIT_EIT_TABLE1_LOADED;
    PL_APP_NEW_EIT_SCH_SUB_TABLE *  eitsch_payload = NULL;

    DBS_DECLARE_FUNCTION("DBS_BAT_ProcessNewEITSCH");
    DBS_LOG_FN_ENTRY();

    if (NULL == payload)
    {
        DBS_LOG_ERROR(("Payload is NULL"));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        eitsch_payload = (PL_APP_NEW_EIT_SCH_SUB_TABLE *)payload;

        if (eitsch_payload->days == DAYS_4_7)
        {
            system_flag = BIT_EIT_TABLE2_LOADED;
        }
        return_status = DBS_DB_UpdateSystemFlag(IGNORE_DB_SERVICE_TYPE,
                            DP_GET_SERVICE_TRIPLET(
                                eitsch_payload->service.original_network_id,
                                eitsch_payload->service.transport_stream_id,
                                eitsch_payload->service.service_id),
                            IGNORE_FLAG_RESET, system_flag);
        if (DP_API_STATUS_OK == return_status)
        {
            app_eitsch_payload->service = eitsch_payload->service;
            app_eitsch_payload->days = eitsch_payload->days;
            *notify = TRUE;
        }
    }

    /* Updating the cache service entries into actual db */
    DBS_DB_CommitTransaction(TRUE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

void DBS_BAT_ResetBatVersionNumber(void)
{
    DBS_DECLARE_FUNCTION("DBS_BAT_ResetBatVersionNumber");

    f_dbs_bat_version_number = -1;

    DBS_LOG_INFO1(("BAT update version resetted"));
}

static uint16_t getNetworkID(void)
{
    uint16_t                broadcaster_network_id  = 0;
    NVRAM_GENERAL_SETTINGS  nvram_data = {0};

    DBS_DECLARE_FUNCTION("getNetworkID");
    DBS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetGeneralSettings(&nvram_data))
    {
        broadcaster_network_id = CLIENT_GetPrimaryBroadcasterNetworkId();
    }
    else
    {
        broadcaster_network_id = nvram_data.broadcaster_network_id;
    }

    DBS_LOG_FN_EXIT (broadcaster_network_id);
    return (broadcaster_network_id);
}

static SYSTEM_STATUS insertBatServices(DBS_PL_APP_NEW_BAT_SUB_TABLE *bat_table, UBYTE version_number)
{
    SYSTEM_STATUS               return_status = DP_API_STATUS_NOT_OK;
    STATUS                      status = ERROR;
    DBS_SERVICE_INFO            *svc_info = NULL;
    DBS_SERVICE_INFO            svc_info_temp = {{0}, 0};
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};
    uint16_t                    num_services = 0;
    bool                        is_bat_changed = FALSE;
    bool                        enable_eit = TRUE;
    bool                        update_system_flag = FALSE;
    uint16_t                    counter = 0;
    SERVICE_CHANNEL_NUM         pseudo_ch = 0;
    bool                        is_update = false;
    uint16_t                    old_service_count = 0;
    uint16_t                    collected_service_count = 0;
    DBS_DB_SERVICE_TYPE         db_service_type = DBS_DB_SERVICE_TYPE_INVALID;

    DBS_DECLARE_FUNCTION("insertBatServices");
    DBS_LOG_FN_ENTRY();

    /* Start Table Enquiry */
    if (!SYSTEM_STATUS_IS_OK((return_status = commenceServiceTableEnquiry(BAT))))
    {
        DBS_LOG_ERROR(("commenceServiceTableEnquiry(BAT) failed with 0x%08X",
            return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (OK != (status = APINumBouquetServices(
                                    SRVC_TYPE_NDS_ALL_TYPES,
                                    bat_table->bouquet_id,
                                    &num_services)))
    {
        DBS_LOG_ERROR(("APINumBouquetServices(bouquet_id: %d) failed with 0x%08X",
            bat_table->bouquet_id, status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    /* BAT with zero services will get ignored */
    else if (NULL == (svc_info = (DBS_SERVICE_INFO *)DP_Malloc(num_services * sizeof(DBS_SERVICE_INFO))))
    {
        DBS_LOG_ERROR(("Failed to allocate memory, num_services[%d]", num_services));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (OK != (status = APICommenceScheduleOrder()))
    {
        DBS_LOG_WARN(("APICommenceScheduleOrder() failed with 0x%08X", status));
        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (DP_API_STATUS_OK != GetBatServiceInfo(bat_table->bouquet_id,
                num_services, &collected_service_count, svc_info))
    {
        DBS_LOG_ERROR(("Failed to GetBatServiceInfo"));

        APIFinishScheduleOrder();
        finishServiceTableEnquiry(BAT);

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        DBS_LOG_INFO1(("insertBatServices: num_services_in_bat[%d] collected_service_count[%d]",
                        num_services, collected_service_count));
        bat_table->list_size  = num_services;
        if ((version_number != f_dbs_bat_version_number) || (IsBatUpdated(collected_service_count, svc_info)))
        {
            /* All services from BAT are marked BIT_SERVICE_IN_BAT */
            db_service_type = DBS_DB_SERVICE_TYPE_SAT;

            /* Reset BIT_SERVICE_NEW for all SAT services */
            (void)DBS_DB_UpdateSystemFlag(db_service_type,
                        IGNORE_SERVICE_TRIPLET, BIT_SERVICE_NEW, IGNORE_FLAG_SET);

            for (counter = 0; counter < collected_service_count; counter++)
            {
                enable_eit = TRUE;
                update_system_flag = FALSE;
                is_bat_changed = FALSE;

                return_status = DBS_DB_BATInsert(&svc_info[counter]);
                DBS_LOG_INFO3(("DBS_DB_BATInsert: status[0x%X] "
                    "ServRef[%d %d %d] lcn[%d] display_order[%d] serv_type[%d]",
                    return_status, svc_info[counter].serv_ref.service_id,
                    svc_info[counter].serv_ref.transport_stream_id,
                    svc_info[counter].serv_ref.original_network_id,
                    svc_info[counter].pseudo_ch, svc_info[counter].display_order,
                    svc_info[counter].serv_type));

                /* Entry already present in DB, so update the information */
                if (DP_API_STATUS_INVALID_PARAMETER == return_status)
                {
                    is_update = true;

                    memzero_s(&svc_info_temp, sizeof(DBS_SERVICE_INFO));
                    filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
                    filter.serv_ref = svc_info[counter].serv_ref;

                    if (DP_API_STATUS_OK == DBS_DB_GetServiceInfo(&filter, &svc_info_temp))
                    {
                        if (BIT_EIT_ENABLE_STATUS_SAT == (BIT_EIT_ENABLE_STATUS_SAT & svc_info_temp.system_flags))
                        {
                            /* EIT collection is already triggered for this service */
                            enable_eit = FALSE;
                        }

                        /*
                         * BAT change crieria:
                         * Service type, LCN or Display order changed
                         * system_flags2(TIMESHIFT_AVAILABLE) applicable only for CMDC service list.
                         */
                        if ((svc_info_temp.serv_type != svc_info[counter].serv_type) ||
                            (svc_info_temp.pseudo_ch != svc_info[counter].pseudo_ch) ||
                            (svc_info_temp.display_order != svc_info[counter].display_order))
                        {
                            is_bat_changed = TRUE;
                        }
                        DBS_LOG_INFO3(("is_bat_changed[%d] "
                            "new[Type:%d LCN:%d Order:%d] old[Type:%d LCN:%d Order:%d]",
                                is_bat_changed, svc_info[counter].serv_type, svc_info[counter].pseudo_ch,
                                svc_info[counter].display_order, svc_info_temp.serv_type,
                                svc_info_temp.pseudo_ch, svc_info_temp.display_order));
                    }

                    /* Service entery present, so update values only */
                    return_status = DBS_DB_BATUpdate(&svc_info[counter]);
                    if ((TRUE == is_bat_changed) &&
                        (bat_table->is_bat_changed == FALSE))
                    {
                       bat_table->is_bat_changed = TRUE;
                    }
                }
                else if (SYSTEM_STATUS_IS_OK(return_status))
                {
                     bat_table->is_bat_changed = TRUE;
                }

                if (SYSTEM_STATUS_IS_OK(return_status))
                {
                    return_status = insertServiceDeliveryInfo(&svc_info[counter], is_update);
                    DBS_LOG_INFO1(("insertServiceDeliveryInfo: status 0x%0x", return_status));
                }

                if (TRUE == enable_eit)
                {
                     if(SYSTEM_STATUS_IS_OK(return_status =
                                DBS_EnableAllEITScheduleInfo(&svc_info[counter])))
                     {
                        update_system_flag = TRUE;
                     }
                }

                if (TRUE == update_system_flag)
                {
                    /* Query to update the system flag */
                    DBS_DB_UpdateSystemFlag(IGNORE_DB_SERVICE_TYPE,
                            DP_GET_SERVICE_TRIPLET(
                                svc_info[counter].serv_ref.original_network_id,
                                svc_info[counter].serv_ref.transport_stream_id,
                                svc_info[counter].serv_ref.service_id),
                            IGNORE_FLAG_RESET, svc_info[counter].system_flags);
                }

                /* ULive02378431 : If older genre value of LCN is present, genre
                value of the LCN has to be deleted in order to avoid duplicates in
                genre table before insertion*/
                if(SYSTEM_STATUS_IS_OK(return_status =
                    DBS_DB_DeleteGenreByLCN(svc_info[counter].pseudo_ch)))
                {
                    (void)DBS_SDT_StoreSDTGenreData(svc_info[counter].serv_ref, svc_info[counter].pseudo_ch);
                }
            }

            return_status = DBS_DB_RemoveService(db_service_type,
                                            TRUE, &old_service_count);
            if ((DP_API_STATUS_OK == return_status) && (old_service_count > 0))
            {
               bat_table->is_bat_changed = TRUE;
            }

            /* Update hybrid and priority flags */
            if (DP_API_STATUS_OK != (return_status |=
                    DBS_DB_UpdateHybridAndPriorityFlags(db_service_type)))
            {
                DBS_LOG_ERROR(("DBS_DB_UpdateHybridAndPriorityFlags failed with status[0x%08X]",
                               return_status));
            }
            /* Updating the cache service entries into actual db */
            DBS_DB_CommitTransaction(TRUE);

            /* Update channel logo on BAT update */
            DBS_DB_UpdateMedia();
        }
        else
        {
            return_status = DP_API_STATUS_OK;
            bat_table->is_bat_changed = true;

            /* Enable EIT collection for all the services */
            for (counter = 0; counter < collected_service_count; counter ++)
            {
                if (!SYSTEM_STATUS_IS_OK(return_status = DBS_EnableAllEITScheduleInfo(&svc_info[counter])))
                {
                    DBS_LOG_WARN(("Failed to enable EIT for service: %d at %d", svc_info[counter].pseudo_ch, counter));
                }
            }

            DBS_LOG_INFO1(("Same BAT version[%d] received. Ignoring...f_dbs_bat_version_number[%d]",
                        version_number, f_dbs_bat_version_number));
        }

        /* Finish schedule order to collect SI */
        APIFinishScheduleOrder();
        finishServiceTableEnquiry(BAT);

        if (NULL != svc_info)
        {
            DP_FREE(svc_info);
        }

        /* update the BAT version number processed */
        f_dbs_bat_version_number = version_number;
    }
    DBS_LOG_INFO1(("insertBatServices: return_status[0x%X] is_bat_changed[%d]", return_status, bat_table->is_bat_changed));
    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static SYSTEM_STATUS insertServiceDeliveryInfo(
                                DBS_SERVICE_INFO               *svc_info,
                                bool                            is_update)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    char           *service_delivery_json = NULL;
    SERVICE_DEL_SUB_TYPE   sub_type = SERVICE_DEL_SUB_TYPE_UNKNOWN;

    DBS_DECLARE_FUNCTION("insertServiceDeliveryInfo");
    DBS_LOG_FN_ENTRY();

    /* In case of update delete old entry and then insert.
       This scific query is not yet optimized as DELEVERY table primary key
       is combination of service triplet and service type */
    if (is_update)
    {
        sstatus = DBS_DB_DeleteDelivery(
                        IGNORE_DB_SERVICE_TYPE,
                        DP_GET_SERVICE_TRIPLET(
                            svc_info->serv_ref.original_network_id,
                            svc_info->serv_ref.transport_stream_id,
                            svc_info->serv_ref.service_id),
                        FALSE);
        DBS_LOG_INFO1(("DBS_DB_DeleteDeliverystatus[0x%08X]", sstatus));
    }

    if(NULL != (service_delivery_json = DP_Malloc(MAX_TEMP_BUFFER)))
    {
        if(svc_info->delivery_type == SERVICE_DELIVERY_TYPE_IP)
        {
            /* NOTE: Multicast is only sub type that for whom BAT is
                       * delivered in section.
                       */
            sub_type = SERVICE_DEL_SUB_TYPE_MULITCAST;
        }

        sstatus = DBS_UTIL_BatCreateDeliveryJson(&svc_info->delivery_desc,
                                                        svc_info->serv_ref,service_delivery_json);

        if(sstatus == SYSTEM_STATUS_OK)
        {
            sstatus =
                    DBS_DB_InsertDelivery(&(svc_info->serv_ref),
                                          DBS_BUILD_DELIVERY_TYPE_FOR_DB(svc_info->delivery_type, sub_type),
                                          service_delivery_json,
                                          strlen(service_delivery_json));
        }

        DP_Free((void*) service_delivery_json);
    }

    DBS_LOG_FN_EXIT(sstatus);
    return (sstatus);
}

static SYSTEM_STATUS commenceServiceTableEnquiry (
                            TABLE_TYPE table)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    STATUS          status = ERROR;

    DBS_DECLARE_FUNCTION("commenceServiceTableEnquiry");
    DBS_LOG_FN_ENTRY();
    DBS_LOG_PARAMS(("table: %d, f_dbs_bat_commence_flag: %d, " \
        "f_dbs_nit_commence_flag: %d, f_dbs_sdt_commence_flag: %d",
        table, f_dbs_bat_commence_flag,
        f_dbs_nit_commence_flag, f_dbs_sdt_commence_flag));

    switch (table)
    {
        case BAT:
            if (FALSE == f_dbs_bat_commence_flag)
            {
                if (OK != (status = APICommenceBouquetEnquiry()))
                {
                    DBS_LOG_ERROR(("APICommenceBouquetEnquiry() failed with 0x%08X", status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    f_dbs_bat_commence_flag = TRUE;
                    return_status = DP_API_STATUS_OK;
                }
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

        case NIT:
            if (FALSE == f_dbs_nit_commence_flag)
            {
                if (OK != (status = APICommenceNetworkEnquiry()))
                {
                    DBS_LOG_ERROR(("APICommenceNetworkEnquiry() failed with 0x%08X", status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    f_dbs_nit_commence_flag = TRUE;
                    return_status = DP_API_STATUS_OK;
                }
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

        case SDT:
            if (FALSE == f_dbs_sdt_commence_flag)
            {
                if (OK != (status = APICommenceServiceEnquiry()))
                {
                    DBS_LOG_ERROR(("APICommenceServiceEnquiry() failed with 0x%08X", status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    f_dbs_sdt_commence_flag = TRUE;
                    return_status = DP_API_STATUS_OK;
                }
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

        default:
            return_status = DP_API_STATUS_NOT_OK;
            break;
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static SYSTEM_STATUS getBATEntry (
                            uint16_t            bat_index,
                            uint16_t            bouquet_id,
                            DBS_SERVICE_INFO *  svc_info)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    STATUS              status = ERROR;
    TRANSPORT_REF       transport_ref = {0};
    uint8_t             delivery_tag = 0;

    DBS_DECLARE_FUNCTION("getBATEntry");
    DBS_LOG_FN_ENTRY();

    svc_info->serv_type = SRVC_TYPE_NDS_ALL_TYPES;
    svc_info->pseudo_ch = SERV_NULL_PSEUDO;

    /* Get service ref & fill in slot in Bat Service Data structure */
    if (OK != (status = APIBouquetServiceRef(
                            SRVC_TYPE_NDS_ALL_TYPES,
                            bouquet_id,
                            bat_index,
                            &(svc_info->serv_ref))))
    {
        DBS_LOG_ERROR(("APIBouquetServiceRef(service_type: %d, bouquet_id: " \
            "0x%08X, bat_index: %d) failed with 0x%08X",
                SRVC_TYPE_NDS_ALL_TYPES, bouquet_id, bat_index, status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        transport_ref.original_network_id = svc_info->serv_ref.original_network_id;
        transport_ref.transport_stream_id = svc_info->serv_ref.transport_stream_id;
        transport_ref.valid = TRUE;
        delivery_tag = 0;
        svc_info->delivery_type = (uint8_t)SERVICE_DELIVERY_TYPE_NONE;

        /* Get service type & fill in slot in Bat Service Data structure */
        if (OK != (status = APIBouquetServiceType(
                                bouquet_id,
                                &(svc_info->serv_ref),
                                &(svc_info->serv_type))))
        {
            DBS_LOG_ERROR(("APIBouquetServiceType(bouquet_id: 0x%08X, serv_ref: %d.%d.%d) " \
                "failed with 0x%08X",
                    bouquet_id, svc_info->serv_ref.service_id,
                    svc_info->serv_ref.transport_stream_id,
                    svc_info->serv_ref.original_network_id, status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else if (!SYSTEM_STATUS_IS_OK((return_status = getPseudoChannelFromCore(
                                            svc_info->serv_ref,
                                            &(svc_info->pseudo_ch),
                                            DBS_PSEUDO_CHANNEL_ITERATOR_CURR,
                                            bouquet_id,
                                            BAT))))
        {
            DBS_LOG_ERROR(("getPseudoChannelFromCore(serv_ref: %d.%d.%d, bouquet_id: 0x%08X) " \
                "failed with 0x%08X",
                    svc_info->serv_ref.service_id,
                    svc_info->serv_ref.transport_stream_id,
                    svc_info->serv_ref.original_network_id, bouquet_id, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        /* Get delivery type & fill in slot in Bat Service Data structure */
        else if (OK != (status = GetDeliverySystemDescriptorTag(
                                        &transport_ref,
                                        &delivery_tag)))
        {
            /* At times when BAT arrives before NIT, and there is no delivery desc
                       * So get the TAG from current XCONN
                       */
            GetCurrentDeliveryTag(&delivery_tag);

            DBS_LOG_WARN(("GetDeliverySystemDescriptorTag(transport_ref: %d.%d.%d) " \
                "return 0x%08X, Obtained delivery_tag:%d from xconn.",
                    transport_ref.valid,
                    transport_ref.transport_stream_id,
                    transport_ref.original_network_id, status,delivery_tag));
        }
        /* Get delivery type & fill in slot in Bat Service Data structure */
        else if (0 != delivery_tag)
        {
            svc_info->delivery_desc.tag = delivery_tag;
            if (OK != (status = APIGetDeliveryDescriptor(
                                        &svc_info->serv_ref,
                                        &svc_info->delivery_desc)))
            {
                DBS_LOG_WARN(("APIGetDeliveryDescriptor(serv_ref: %d.%d.%d) " \
                    "return 0x%08X, Assuming no descriptor for transport ref.",
                        svc_info->serv_ref.service_id,
                        svc_info->serv_ref.transport_stream_id,
                        svc_info->serv_ref.original_network_id, status));
            }
            else
            {
                svc_info->delivery_type = (uint8_t)DBS_DB_GetServiceDeliveryType(
                                                ConvertCoreDelTagToApiDelTag(delivery_tag));
            }
        }

        svc_info->system_flags |= BIT_SERVICE_NEW;
        svc_info->system_flags |= BIT_SERVICE_IN_BAT;

        if (!SYSTEM_STATUS_IS_OK((return_status = DBS_SDT_PopulateSDTData(svc_info))))
        {
            DBS_LOG_ERROR(("DBS_SDT_PopulateSDTData(serv_ref: %d.%d.%d, bouquet_id: 0x%08X) " \
                "failed with 0x%08X !!! Ignoring error [0x%08X] !!!",
                    svc_info->serv_ref.service_id,
                    svc_info->serv_ref.transport_stream_id,
                    svc_info->serv_ref.original_network_id, bouquet_id,
                    return_status, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_OK;
        }
    }
    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static SYSTEM_STATUS getPseudoChannelFromCore(
                            SERVICE_REF                     serv_ref,
                            SERVICE_CHANNEL_NUM *           channel_num,
                            DBS_PSEUDO_CHANNEL_ITERATOR     reteriew_dir,
                            uint16_t                        bouquet_id,
                            TABLE_TYPE                      table)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    STATUS                  status = ERROR;
    SERVICE_CHANNEL_NUM     current_channel = 0;

    DBS_DECLARE_FUNCTION("getPseudoChannelFromCore");
    DBS_LOG_FN_ENTRY();

    if (DBS_PSEUDO_CHANNEL_ITERATOR_CURR == reteriew_dir)
    {
        if (OK != (status = APIServiceRefToPseudoCh(&serv_ref, channel_num, table)))
        {
            DBS_LOG_ERROR(("APIServiceRefToPseudoCh(serv_ref: %d.%d.%d, table: %d) " \
                "failed with 0x%08X",
                    serv_ref.service_id, serv_ref.transport_stream_id,
                    serv_ref.original_network_id,
                    table, status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            return_status = DP_API_STATUS_OK;
        }
    }
    else
    {
        if (DBS_PSEUDO_CHANNEL_ITERATOR_PREV == reteriew_dir)
        {
            current_channel = *channel_num;
            if (OK != (status = APIPrevPseudoChNum(
                                    current_channel,
                                    channel_num,
                                    bouquet_id,
                                    table)))
            {
                DBS_LOG_ERROR(("APIPrevPseudoChNum(current_channel: %d, bouquet_id: 0x%08X, table: %d) " \
                    "failed with 0x%08X",
                        current_channel, bouquet_id, table, status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
        }
        else
        {
            current_channel = *channel_num;
            if (OK != (status = APINextPseudoChNum(
                                    current_channel,
                                    channel_num,
                                    bouquet_id,
                                    table)))
            {
                DBS_LOG_ERROR(("APINextPseudoChNum(current_channel: %d, bouquet_id: 0x%08X, table: %d) " \
                    "failed with 0x%08X",
                        current_channel, bouquet_id, table, status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
        }

        if (OK == status)
        {
            if (OK != (status = APIPseudoChToServiceRef(*channel_num, &serv_ref, table)))
            {
                DBS_LOG_ERROR(("APIPseudoChToServiceRef(serv_ref: %d.%d.%d, table: %d) " \
                    "failed with 0x%08X",
                        serv_ref.service_id, serv_ref.transport_stream_id,
                        serv_ref.original_network_id, table, status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
        }
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

/** Finish Table Enquiry calls appropriate functions for either NIT, BAT or SDT
 */
static SYSTEM_STATUS finishServiceTableEnquiry (
                            TABLE_TYPE table)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    STATUS          status = ERROR;

    DBS_DECLARE_FUNCTION("finishServiceTableEnquiry");
    DBS_LOG_FN_ENTRY();
    DBS_LOG_PARAMS(("table: %d, f_dbs_bat_commence_flag: %d, " \
        "f_dbs_nit_commence_flag: %d, f_dbs_sdt_commence_flag: %d",
        table, f_dbs_bat_commence_flag,
        f_dbs_nit_commence_flag, f_dbs_sdt_commence_flag));

    switch (table)
    {
        case BAT:
            if (TRUE == f_dbs_bat_commence_flag)
            {
                if (OK != (status = APIFinishBouquetEnquiry()))
                {
                    DBS_LOG_ERROR(("APIFinishBouquetEnquiry() failed with 0x%08X", status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    f_dbs_bat_commence_flag = FALSE;
                    return_status = DP_API_STATUS_OK;
                }
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

        case NIT:
            if (TRUE == f_dbs_nit_commence_flag)
            {
                if (OK != (status = APIFinishNetworkEnquiry()))
                {
                    DBS_LOG_ERROR(("APIFinishNetworkEnquiry() failed with 0x%08X", status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    f_dbs_nit_commence_flag = FALSE;
                    return_status = DP_API_STATUS_OK;
                }
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

        case SDT:
            if (TRUE == f_dbs_sdt_commence_flag)
            {
                if (OK != (status = APIFinishServiceEnquiry()))
                {
                    DBS_LOG_ERROR(("APIFinishServiceEnquiry() failed with 0x%08X", status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    f_dbs_sdt_commence_flag = FALSE;
                    return_status = DP_API_STATUS_OK;
                }
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

        default:
            return_status = DP_API_STATUS_NOT_OK;
            break;
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static bool enableEITScheduleInfo(SERVICE_TYPE serv_type, SERVICE_REF *serv_ref)
{
    STATUS          status = ERROR;
    TABLE_TYPE      table = EIT_SCHED;
    uint8_t         count = 0;
    uint16_t        nv_nw_id = 0;
    uint16_t *      nw_ids = NULL;
    uint8_t         no_of_nw_ids = 0;
    uint16_t        test_nw_id = 0;
    bool            is_schedule_eit = FALSE;
    bool            is_brodcaster_nw_srv = FALSE;
    bool            is_enabled = FALSE;

    DBS_DECLARE_FUNCTION("enableEITScheduleInfo");
    DBS_LOG_FN_ENTRY();

    is_schedule_eit = TRUE;
    if (FALSE == CLIENT_IsEITEnabledForThirdPartyServicesInBouquet())
    {
        is_brodcaster_nw_srv = FALSE;
        nv_nw_id = getNetworkID();
        status = CLIENT_GetTestNetworkId(&test_nw_id);
        if ((status == OK) && (nv_nw_id == test_nw_id))
        {
            /* Condition checks the n/w id value with test_network_id */
            if (test_nw_id == serv_ref->original_network_id)
            {
                is_brodcaster_nw_srv = TRUE;
            }
        }
        else
        {
            status = CLIENT_GetBroadcasterNetworkIdList(&nw_ids, &no_of_nw_ids);
            if (status == OK)
            {
                for (count = 0; count < no_of_nw_ids; count++)
                {
                    /* Condition checks the n/w id value with client network id list */
                    if ((nw_ids[count] != 0) &&
                        (nw_ids[count] == serv_ref->original_network_id))
                    {
                        is_brodcaster_nw_srv = TRUE;
                        break;
                    }

                    /* Condition checks the n/w id value with RAM cached value f_nit_table_network_id */
                    else if ( (nw_ids[count] == 0) &&
                              (serv_ref->original_network_id == f_dbs_nit_table_network_id))
                    {
                        is_brodcaster_nw_srv = TRUE;
                        break;
                    }
                }
            }
        }

        if (FALSE == is_brodcaster_nw_srv)
        {
            is_schedule_eit = FALSE;
            DBS_LOG_INFO2(("Not scheduling EIT for 3rd party service"));
        }
    }

    if (TRUE == is_schedule_eit)
    {
        if (SRVC_TYPE_NVOD_REFERENCE == serv_type)
        {
            table = EIT_REF;
        }
#ifdef ENABLE_SKEVT_B_SCHEDULE
        if (SRVC_TYPE_BROADCASTER_DOWNLOAD != serv_type)
#endif
        {
            status = APIEnableEitService (serv_ref, table);
        }
        is_enabled = TRUE;
    }
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return is_enabled;
}

static int32_t updateNITinfo(DBS_SERVICE_INFO  *serv_info,
                             void              *user_info)
{
    STATUS              status = ERROR;
    SERVICE_REF         *prev_serv_ref = (SERVICE_REF *)user_info;
    TRANSPORT_REF       transport_ref = {0};
    uint8_t             delivery_tag = 0;
    uint8_t             delivery_type = 0;

    DBS_DECLARE_FUNCTION("updateNITinfo");
    DBS_LOG_INFO2(("updateNITinfo: Prev <%d %d %d> New <%d %d %d>",
        prev_serv_ref->service_id, prev_serv_ref->transport_stream_id,
        prev_serv_ref->original_network_id, serv_info->serv_ref.service_id,
        serv_info->serv_ref.transport_stream_id,
        serv_info->serv_ref.original_network_id));

    /* Update the delivery type for all TS */
    if (prev_serv_ref->transport_stream_id != serv_info->serv_ref.transport_stream_id)
    {
        transport_ref.original_network_id = serv_info->serv_ref.original_network_id;
        transport_ref.transport_stream_id = serv_info->serv_ref.transport_stream_id;
        transport_ref.valid = TRUE;

        if (OK != (status = GetDeliverySystemDescriptorTag(
                                        &transport_ref, &delivery_tag)))
        {
            DBS_LOG_WARN(("GetDeliverySystemDescriptorTag(transport_ref: %d.%d.%d) " \
                "return 0x%08X, Assuming no descriptor for transport ref.",
                    transport_ref.valid,
                    transport_ref.transport_stream_id,
                    transport_ref.original_network_id, status));
        }
        else if (0 != delivery_tag)
        {
            delivery_type = (uint8_t)DBS_DB_GetServiceDeliveryType(
                                    ConvertCoreDelTagToApiDelTag(delivery_tag));

            //When the BAT is received before NIT in IPMC mode, the delivery type of the service is not updated.
            //So updating it here based on NIT info. It will be used in insertServiceDeliveryInfo()
            if(serv_info->delivery_type == SERVICE_DELIVERY_TYPE_NONE)
            {
                serv_info->delivery_type = delivery_type;
            }

            /* Query to update delivery type for all nwts ids */
            DBS_DB_UpdateDeliveryType(transport_ref.original_network_id,
                        transport_ref.transport_stream_id, delivery_type);

            DBS_LOG_INFO1(("delivery_type[%d] update to ts_id[%d] on_id[%d]",
                delivery_type, transport_ref.transport_stream_id,
                transport_ref.original_network_id));
        }
    }

    /* Get the sdt data and update for every service */
    serv_info->delivery_desc.tag = delivery_tag;
    if (OK != (status = APIGetDeliveryDescriptor(
                    &serv_info->serv_ref, &serv_info->delivery_desc)))
    {
        DBS_LOG_WARN(("APIGetDeliveryDescriptor(serv_ref: %d.%d.%d) " \
            "return 0x%08X, Assuming no descriptor for transport ref.",
                serv_info->serv_ref.service_id,
                serv_info->serv_ref.transport_stream_id,
                serv_info->serv_ref.original_network_id, status));
    }
    else
    {
        status = insertServiceDeliveryInfo(serv_info, FALSE);
    }

    /* Update the previous service ref */
    *prev_serv_ref = serv_info->serv_ref;
    return SQLITE_OK;
}

static SYSTEM_STATUS GetBatServiceInfo(uint16_t         bouquet_id,
                                       uint16_t         num_services,
                                       uint16_t         *collected_service_count,
                                       DBS_SERVICE_INFO *svc_info)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    STATUS              status = OK;
    SERVICE_CHANNEL_NUM pseudo_ch = 0;
    uint16_t            counter = 0;

    DBS_DECLARE_FUNCTION("GetBatServiceInfo");

    /* initialize svc_info */
    memzero_s(svc_info, (num_services * sizeof(DBS_SERVICE_INFO)));

    *collected_service_count = 0;

    DBS_LOG_INFO1(("GetBatServiceInfo: num_services[%d]", num_services));

    /* Get BAT service info */
    pseudo_ch = CLIENT_GetInvalidPseudoChannelNumber();
    for (counter = 0; counter < num_services; counter++)
    {
        if (DP_API_STATUS_OK != (return_status = getBATEntry(counter, bouquet_id, &svc_info[*collected_service_count])))
        {
            DBS_LOG_WARN(("getBATEntry(counter: %d, collected_service_count: %d bouquet_id: %d) failed with 0x%08X",
                counter, *collected_service_count, bouquet_id, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            (*collected_service_count) ++;
            svc_info[*collected_service_count].display_order = *collected_service_count;
            if ((svc_info[*collected_service_count].pseudo_ch == SERV_NULL_PSEUDO) &&
                (svc_info[*collected_service_count].serv_type != SRVC_TYPE_NVOD_TIME_SHIFT))
            {
                svc_info[*collected_service_count].pseudo_ch = pseudo_ch++;
            }
            svc_info[*collected_service_count].delivery_id = svc_info[*collected_service_count].serv_ref.original_network_id;
        }
    }
    if (*collected_service_count > 0)
    {
        if (*collected_service_count != num_services)
        {
            DBS_LOG_WARN(("GetBatServiceInfo: Service count mismatch (num_services_in_bat: %d, *collected_service_count: %d) !!!",
                            num_services, *collected_service_count));
            /* Return success if we found more than one service in the BAT */
            return_status = DP_API_STATUS_OK;
        }
    }
    else
    {
        DBS_LOG_ERROR(("GetBatServiceInfo: Zero Service found (num_services_in_bat: %d, *collected_service_count: %d) !!!",
                        num_services, *collected_service_count));
    }
    return return_status;
}

static int32_t DbServiceInfoCb(DBS_SERVICE_INFO  *service_info, void *user_info)
{
    int32_t                 status = SQLITE_OK;
    DBS_BAT_SERVICE_INFO    *bat_serv_info = (DBS_BAT_SERVICE_INFO *)user_info;
    DBS_SERVICE_INFO        *svc_info = &bat_serv_info->svc_info[bat_serv_info->serv_index];

    DBS_DECLARE_FUNCTION("DbServiceInfoCb");

    if ((svc_info->display_order != service_info->display_order) ||
        (svc_info->pseudo_ch != service_info->pseudo_ch) ||
        (svc_info->serv_type != service_info->serv_type) ||
        (svc_info->serv_ref.service_id != service_info->serv_ref.service_id) ||
        (svc_info->serv_ref.transport_stream_id != service_info->serv_ref.transport_stream_id) ||
        (svc_info->serv_ref.original_network_id != service_info->serv_ref.original_network_id))
    {
        DBS_LOG_INFO1(("BAT changed at index %d", bat_serv_info->serv_index));
        bat_serv_info->is_bat_updated = true;
        status = SQLITE_DONE;
    }
    bat_serv_info->serv_index ++;
    return status;
}

/* Compares the BAT services received and stored in DB */
static bool IsBatUpdated(uint16_t num_services, DBS_SERVICE_INFO *svc_info)
{
    uint16_t                    bat_service_count_in_db = 0;
    DBS_BAT_SERVICE_INFO        bat_serv_info = {0};
    DBS_GET_SERVICE_INFO_FILTER service_info_filter = {{0},};

    DBS_DECLARE_FUNCTION("IsBatUpdated");

    /* 1. Check whether num_services received in BAT and services present in DB same */
    service_info_filter.fetch_type_mask = SERVICE_FETCH_MASK_FLAGS_WHICH_SET;
    service_info_filter.flags_which_set = BIT_SERVICE_IN_BAT;
    (void)DBS_DB_GetNumberOfService(&service_info_filter, &bat_service_count_in_db);

    /* Service added or Removed in new BAT */
    if (bat_service_count_in_db != num_services)
    {
        bat_serv_info.is_bat_updated = true;
        DBS_LOG_INFO1(("bat_service_count_in_db: %d num_services_bat: %d", bat_service_count_in_db, num_services));
    }
    else
    {
        bat_serv_info.serv_index = 0;
        bat_serv_info.num_service = num_services;
        bat_serv_info.svc_info = svc_info;
        bat_serv_info.is_bat_updated = false;

        /* 2. Check whether BAT info changed */
        service_info_filter.fetch_type_mask = SERVICE_FETCH_MASK_FLAGS_WHICH_SET;
        service_info_filter.flags_which_set = BIT_SERVICE_IN_BAT;
        (void)DBS_DB_GetServiceInfoCb(&service_info_filter, DbServiceInfoCb, (void *)&bat_serv_info);
    }

    DBS_LOG_INFO1(("is_bat_updated: %d", bat_serv_info.is_bat_updated));
    return bat_serv_info.is_bat_updated;
}
#ifdef __cplusplus

}

#endif

