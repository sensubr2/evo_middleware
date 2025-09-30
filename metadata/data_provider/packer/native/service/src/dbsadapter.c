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
*  File Name            : dbsadapter.c
*  Author               : Devendhiran Subbaiah
*  Originated           : 05-Feb-2014
*
*  Description          : This module is resposible for configuring the
*                         data provider module and processing the SI table
*                         event notification from dp task
*
******************************************************************************/
    /* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

    /* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

    /* HDI includes */
#include "device.h"

    /* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "xtvtypes.h"
#include "ucos.h"

#include "apitype.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "dp_common.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "locator.h"
#include "service_common.h"
#include "content_util.h"

    /* Intermodule includes */
#include "cmi_cmm.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coredbg.h"
#include "rtc.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "coreid.h"
#include "enqutils.h"
#include "nwplbsi.h"
#include "mem_obj.h"
#include "crcommon.h"
#include "svmdiags.h"

#include "dp_common.h"
#include "db_client_api.h"
#include "event_internal.h"

/* Nvram Includes */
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
    /* AppEngine includes */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "stream.h"
#include "corestubs.h"
#include "parental.h"
#include "videoguard.h"
#include "states.h"
#include "onsim.h"
#include "system.h"
#include "favourites.h"
#include "cablescan.h"
#include "xtvcontrol.h"
#include "xtvappinit.h"
#include "girgitmanageradapter.h"
#include "remotebook.h"
#include "streamstate.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "blocked.h"
#include "biss.h"
#include "profile.h"
#include "lpsapi_common.h"
#include "servicequery.h"
#include "rtc.h"
#include "coredbg.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"

    /* Intramodule includes */
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "cal_common.h"
#include "system_common.h"
#include "dp_api.h"
#include "service_api.h"
#include "dp_internal.h"
#include "sqlite3.h"
#include "dbutil.h"
#include "pkn_query.h"
#include "dbsadapter.h"

/*************************** Local Macros *************************************/
#define EPGE_DBG(params) /* printf("DBSAdapter.c %d> ", __LINE__); printf params; printf("\n"); */

#define DBS_CLIENT_NAME     "APPENGINE"

/*************************** Static Data **************************************/
static DBC_CLIENT_HANDLE f_dbs_client_handle;

/****************************Static Functions Declaration *********************/
static STATUS RegisterCallback(void);

static STATUS ProcessServiceTableCallback(DBC_CLIENT_HANDLE handle,
        ULONG event, void *payload);

/*************************** EXTERNAL FUNCTIONS *******************************/
STATUS DBSAdapter_Init(void)
{
    STATUS status = ERROR;

    status = RegisterCallback();
    EPGE_DBG(("DBSAdapter_Init: status[%d]", status));

    return status;
}

STATUS DBSAdapter_SetStorageConfigParams(void)
{
    USHORT bouquet_id = 0;

    if (OK == VIDEOGUARD_GetBouquetID(&bouquet_id))
    {
        DP_API_SetConfigParams(DP_API_CONFIG_PARAMS_BOUQUET_ID,
            (void*)&bouquet_id);

        EPGE_DBG(("DBSAdapter_SetStorageConfigParams: bouquet_id[%d] set to DP",
            bouquet_id));
    }
    return OK;
}

DBC_CLIENT_HANDLE DBSAdapter_GetClientHandle(void)
{
    return f_dbs_client_handle;
}

/*************************** INTERNAL FUNCTIONS *******************************/
static STATUS RegisterCallback(void)
{
    STATUS status = ERROR;
    SYSTEM_STATUS system_status = DP_API_STATUS_NOT_OK;
    DBC_CLIENT_INFO client_info = {{0}};

    client_info.callback = (DBC_CallbackFunction)ProcessServiceTableCallback;
    client_info.db_mask = DBC_DB_SERVICE_MASK;
    APIStrCpy(client_info.name, (const UBYTE*) DBS_CLIENT_NAME);

    system_status = DBC_RegisterClient(&client_info, &f_dbs_client_handle);
    if (system_status == DP_API_STATUS_OK)
    {
        status = OK;
    }
    EPGE_DBG(("RegisterCallback: DBC_RegisterClient: system_status[0x%x] "
        "status[%d]", system_status, status));

    return status;
}

static STATUS ProcessServiceTableCallback(DBC_CLIENT_HANDLE handle,
        ULONG event, void *payload)
{
    STATUS status = ERROR;
    ULONG dummy_payload = 0;
    PL_APP_NEW_BAT_SUB_TABLE bat_subtable_payload = {0};
    PL_APP_NEW_NIT_SUB_TABLE nit_subtable_payload = {0};
    PL_APP_NEW_SDT_SUB_TABLE sdt_subtable_payload = {{0}};
    PL_APP_NEW_EIT_SCH_SUB_TABLE eitsch_subtable_payload = {{0}, };
    PL_APP_NEW_EIT_REF_SUB_TABLE eitref_subtable_payload = {{0}};
    PL_APP_NEW_SVC_LIST_SUB_TABLE svc_list_status = {{0}, };
    PL_SEARCH_MODE_STOP stop_payload = {0};

    DBS_PL_APP_NEW_CHANNEL_FOUND *app_new_ch_found = NULL;
    DBS_PL_APP_NEW_BAT_SUB_TABLE *app_bat_payload = NULL;
    DBS_PL_APP_NEW_NIT_SUB_TABLE *app_nit_payload = NULL;
    DBS_PL_APP_NEW_SDT_SUB_TABLE *app_sdt_payload = NULL;
    DBS_PL_APP_SVC_LIST_STATUS   *app_svc_list_status = NULL;
    DBS_PL_APP_NEW_EIT_REF_SUB_TABLE *app_eitref_subtable_payload = NULL;
    DBS_PL_APP_NEW_EIT_SCH_SUB_TABLE *app_eitsch_subtable_payload = NULL;
    DBS_PL_APP_SEARCH_MODE_STOP *app_search_stop = NULL;
    EPGE_DBG(("ProcessServiceTableCallback: event[%ld]", event));
    switch (event)
    {
        case EVENT_DBS_NIT_UPDATED:
        {
            app_nit_payload = (DBS_PL_APP_NEW_NIT_SUB_TABLE *)payload;

            EPGE_DBG(("EVENT_EMD_SERVICE_NIT_UPDATED: enable_bouquet[%d] network_id[%d]",
                app_nit_payload->enable_bouquet, app_nit_payload->network_id));

            nit_subtable_payload.enable_bouquet = app_nit_payload->enable_bouquet;
            nit_subtable_payload.network_id = app_nit_payload->network_id;

            status = APISendSelfEvent(AP_EV_SDBM_NIT_UPDATED,
                &nit_subtable_payload, sizeof(PL_APP_NEW_NIT_SUB_TABLE));
            break;
        }

        case EVENT_DBS_NIT_SUB_TABLE_SIGN_FAILED:
        {
            app_nit_payload = (DBS_PL_APP_NEW_NIT_SUB_TABLE *)payload;

            EPGE_DBG(("EVENT_DBS_NIT_SUB_TABLE_SIGN_FAILED: enable_bouquet[%d] network_id[%d]",
                app_nit_payload->enable_bouquet, app_nit_payload->network_id));

            nit_subtable_payload.enable_bouquet = app_nit_payload->enable_bouquet;
            nit_subtable_payload.network_id = app_nit_payload->network_id;

            status = APISendSelfEvent(AP_EV_SDBM_NIT_SUB_TABLE_SIGN_FAILED,
                &nit_subtable_payload, sizeof(PL_APP_NEW_NIT_SUB_TABLE));
            break;
        }

        case EVENT_DBS_BAT_UPDATED:
        {
            app_bat_payload = (DBS_PL_APP_NEW_BAT_SUB_TABLE *)payload;

            EPGE_DBG(("EVENT_EMD_SERVICE_BAT_UPDATED: bouquet_id[%d] "
                "list_size[%d] is_bat_changed[%d]", app_bat_payload->bouquet_id,
                app_bat_payload->list_size, app_bat_payload->is_bat_changed));

            bat_subtable_payload.bouquet_id = app_bat_payload->bouquet_id;
            bat_subtable_payload.list_size = app_bat_payload->list_size;
            bat_subtable_payload.is_bat_changed = app_bat_payload->is_bat_changed;
            status = APISendSelfEvent(AP_EV_SDBM_BAT_UPDATE_AVAILABLE,
                &bat_subtable_payload, sizeof(PL_APP_NEW_BAT_SUB_TABLE));
            break;
        }

        case EVENT_DBS_SERVICE_LOGO_DB_UPDATED:
        {
            /* Logo update notification doesn't have a purpose. Passing dummy payload */
            status = APISendSelfEvent(AP_EV_SDBM_SERVICE_LOGO_UPDATE_AVAILABLE,
                         (void *) &dummy_payload, sizeof(ULONG));
            break;
        }

        case EVENT_DBS_SDT_UPDATED:
        {
            app_sdt_payload = (DBS_PL_APP_NEW_SDT_SUB_TABLE *)payload;

            EPGE_DBG(("EVENT_EMD_SERVICE_SDT_UPDATED: on_id[%d] ts_id[%d]",
                app_sdt_payload->on_id, app_sdt_payload->ts_id));

            /* !!! PL_APP_NEW_BAT_SUB_TABLE sdt_only_payload was not filled */

            sdt_subtable_payload.original_network_id = app_sdt_payload->on_id;
            sdt_subtable_payload.transport_stream_id = app_sdt_payload->ts_id;

            status = APISendSelfEvent(AP_EV_SDBM_SDT_UPDATE_AVAILABLE,
                        &sdt_subtable_payload, sizeof(PL_APP_NEW_SDT_SUB_TABLE));
            break;
        }

        case EVENT_DBS_SVC_LIST_STATUS:
        {
            app_svc_list_status = (DBS_PL_APP_SVC_LIST_STATUS *)payload;

            EPGE_DBG(("EVENT_DBS_SVC_LIST_STATUS: bouquet_id[%d] "
                "is_bat_changed[%d] list_size[%d] acq_status[%d]",
                app_svc_list_status->bouquet_id,
                app_svc_list_status->is_bat_changed,
                app_svc_list_status->list_size,
                app_svc_list_status->serv_list_acq_status));

            svc_list_status.bat_sub_table.bouquet_id = app_svc_list_status->bouquet_id;
            svc_list_status.bat_sub_table.is_bat_changed = app_svc_list_status->is_bat_changed;
            svc_list_status.bat_sub_table.list_size = app_svc_list_status->list_size;
            svc_list_status.serv_list_acq_status = app_svc_list_status->serv_list_acq_status;

            status = APISendSelfEvent(AP_EV_SDBM_SVC_LIST_STATUS,
                &svc_list_status, sizeof(PL_APP_NEW_SVC_LIST_SUB_TABLE));
            break;
        }

        case EVENT_DBS_EITREF_UPDATED:
        {
            app_eitref_subtable_payload = (DBS_PL_APP_NEW_EIT_REF_SUB_TABLE *)payload;

            EPGE_DBG(("EVENT_DBS_EITREF_UPDATED: [%d %d %d]",
                app_eitref_subtable_payload->service.service_id,
                app_eitref_subtable_payload->service.transport_stream_id,
                app_eitref_subtable_payload->service.original_network_id));

            eitref_subtable_payload.service = app_eitref_subtable_payload->service;

            status = APISendSelfEvent(AP_EV_SDBM_EITREF_UPDATED,
                &eitref_subtable_payload, sizeof(PL_APP_NEW_EIT_REF_SUB_TABLE));
            break;
        }

        case EVENT_DBS_EITSCH_UPDATED:
        {
            app_eitsch_subtable_payload = (DBS_PL_APP_NEW_EIT_SCH_SUB_TABLE *)payload;

            EPGE_DBG(("EVENT_DBS_EITSCH_UPDATED: days[%d] [%d %d %d]",
                app_eitsch_subtable_payload->days,
                app_eitsch_subtable_payload->service.service_id,
                app_eitsch_subtable_payload->service.transport_stream_id,
                app_eitsch_subtable_payload->service.original_network_id));

            eitsch_subtable_payload.days = app_eitsch_subtable_payload->days;
            eitsch_subtable_payload.service = app_eitsch_subtable_payload->service;

            status = APISendSelfEvent(AP_EV_SDBM_EITSCH_UPDATED,
                &eitsch_subtable_payload, sizeof(PL_APP_NEW_EIT_SCH_SUB_TABLE));
            break;
        }

        case EVENT_DBS_ONS_NEW_TS_FOUND:
        {
            EPGE_DBG(("EVENT_DBS_ONS_NEW_TS_FOUND"));

            status = APISendSelfEvent(EV_NETWORK_SEARCH_MODE_TS_FOUND,
                payload, sizeof(PL_SEARCH_MODE_TS_FOUND));
            break;
        }

        case EVENT_DBS_ONS_NEW_TS_FOUND_EX:
        {
            EPGE_DBG(("EVENT_DBS_ONS_NEW_TS_FOUND_EX"));

            status = APISendSelfEvent(EV_NETWORK_SEARCH_MODE_TS_FOUND_EX,
                payload, sizeof(PL_SEARCH_MODE_TS_FOUND_EX));
            break;
        }

        case EVENT_DBS_ONS_NEW_CHANNEL_FOUND:
        {
            app_new_ch_found = (DBS_PL_APP_NEW_CHANNEL_FOUND *)payload;
            EPGE_DBG(("EVENT_DBS_ONS_NEW_CHANNEL_FOUND: no_services[%d]",
                app_new_ch_found->no_of_services));

            status = APISendSelfEvent(EV_NEW_CHANNEL_DEFINITION_EX,
                app_new_ch_found, sizeof(DBS_PL_APP_NEW_CHANNEL_FOUND));
            break;
        }

        case EVENT_DBS_ONS_SEARCH_STOP:
        {
            app_search_stop = (DBS_PL_APP_SEARCH_MODE_STOP *)payload;
            EPGE_DBG(("EVENT_DBS_ONS_SEARCH_STOP: no_services[%d]",
                app_search_stop->tsFound, app_search_stop->tsTotal));

            stop_payload.tsFound = app_search_stop->tsFound;
            stop_payload.tsTotal = app_search_stop->tsTotal;

            status = APISendSelfEvent(EV_NETWORK_SEARCH_MODE_STOP,
                &stop_payload, sizeof(PL_SEARCH_MODE_STOP));

            break;
        }

        case EVENT_DBS_FAV_UPDATED:
        case EVENT_DBS_BLK_UPDATED:
        case EVENT_DBS_EPG_LANG_UPDATED:
        {
            /*
             * Resetting the PKN service query cache information to avoid old
             * service Fav/Blocked info which would have removed
             */
            if (!SYSTEM_STATUS_IS_OK(PKN_ResetServiceStatements(
                        EVENT_DBS_BAT_UPDATED, NULL)))
            {
                EPGE_DBG(("PKN_ResetServiceStatements failed.."));
            }
        }
            break;

        default:
        {
            EPGE_DBG(("Default: event[%ld]", event));
            break;
        }
    }
    return status;
}
