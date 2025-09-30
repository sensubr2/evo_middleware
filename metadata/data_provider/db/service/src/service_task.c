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
*  File Name            : service_task.c
*  Author               : Pravallika Choudhary T
*  Originated           : 22-Aug-2013
*
*  Description          : Handles Creation of EMD service task
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* General Includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"

/* XTV includes */
#include "x37_ctlg.h"

/* API includes */
#include "dp_common.h"
#include "apitype.h"
#include "apisvm.h"
#include "api_ffs.h"
#include "apievent.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiprov.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "systemconfig_common.h"

/* Service includes */
#include "dp_api.h"
#include "dp_db_service.h"
#include "dp_internal.h"
#include "service_log.h"
#include "service_cfg.h"
#include "service_db_cfg.h"
#include "service_internal.h"
#include "event_internal.h"
#include "systemconfig.h"

#include "service_db.h"
#include "appbase.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "favourites.h"
#include "blocked.h"
#include "onsim.h"
#include "profile.h"
#include "storage.h"
#include "autofav.h"
#include "servicequery.h"
#include "service_ons.h"
#include "service_onsdb.h"
#include "service_query.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "ucos.h"
#include "oob.h"
#include "apirtc.h"
#include "rtc.h"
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
#ifdef ENABLE_UPDATE_VIEWED_DURATION
#include "service_statistics.h"
#endif


/* Global diag trace for service DB */
DIAG_LOG_uiSegmentId_t              g_dbs_logging_id = DIAG_LOG_INVALID_SEGMENTID;

/* Message queue for service task */
static SYSTEMITC_API_QUEUE          f_dbs_message_queue;

/* Service thread & stack pointer */
static SYSTEMUTIL_THR_Thread_t      f_dbs_thread = SYSTEMUTIL_THR_INITIALIZER;

/* Last saved TOT Offset */
static LONG f_last_tot_offset = -1;

/* ************* Static functions ********************** */
static void * DBS_Task(void * payload);


static SYSTEM_STATUS DBS_ProcessEvent(
                            uint32_t    event,
                            void *      payload);

static bool isServiceTableProcessAllowed(uint32_t event);

static SYSTEM_STATUS DBS_InitTask();

/* For details refer to header file */
SYSTEM_STATUS DBS_Init (void)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE     cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                string_length = MAX_THREAD_NAME_LENGTH;
    char                    thread_name_buffer[MAX_THREAD_NAME_LENGTH] = {0};
    SYSTEMUTIL_CTX_Context  db_context = {0};

    DBS_DECLARE_FUNCTION("DBS_Init");
    DBS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_Init())))
    {
        DBS_LOG_FATAL(("DIAG_LOG_Init() failed with 0x%08X", return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_RegisterTraceSegment(
                                            (const char*)DBS_COMP_NAME,
                                            (uint32_t)strlen((const char*)DBS_COMP_NAME),
                                            NULL,
                                            &g_dbs_logging_id))))
    {
        DBS_LOG_FATAL(("DIAG_LOG_RegisterTraceSegment(Comp name: '%s') failed with 0x%08X",
            DBS_COMP_NAME, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMITC_API_Init())))
    {
        DBS_LOG_FATAL(("SYSTEMITC_API_Init() failed with 0x%08X", return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMITC_API_CreateEventQueue(
                                                        &f_dbs_message_queue))))
    {
        DBS_LOG_FATAL(("SYSTEMITC_API_CreateEventQueue(&f_dbs_message_queue: 0x%08x) failed with 0x%08X",
            &f_dbs_message_queue, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if(!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_OpenFile(
                                                        DBS_CONFIG_FILE,
                                                        &cfg_handle))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_OpenFile(DBS_CONFIG_FILE: '%s', &cfg_handle: 0x%08x) "\
            "failed with 0x%08X",
                DBS_CONFIG_FILE, &cfg_handle, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetStringValue(
                                                        cfg_handle,
                                                        "SYSTEMUTIL_THREAD",
                                                        "DBS_THREAD_NAME",
                                                        &string_length,
                                                        &thread_name_buffer[0]))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_GetStringValue(cfg_handle: 0x%08x, 'DBS_THREAD_CONFIG', " \
                "'DBS_THREAD_NAME') failed with 0x%08X",
                    cfg_handle, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_CloseFile(
                                                        cfg_handle))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_CloseFile(cfg_handle: 0x%08x) failed with 0x%08X",
            cfg_handle, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(
                                                        &f_dbs_thread,
                                                        DBS_CONFIG_FILE,
                                                        (const char *)&thread_name_buffer[0]))))
    {
        DBS_LOG_FATAL(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile() failed with 0x%08X",
            return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = DBS_InitTask())))
    {
        DBS_LOG_FATAL(("DBS_InitTask failed with 0x%08X", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMUTIL_THR_Create(
                                                        &f_dbs_thread,
                                                        thread_name_buffer,
                                                        DBS_Task,
                                                        NULL,
                                                        db_context))))
    {
        DBS_LOG_FATAL(("SYSTEMUTIL_THR_Create(thread_name_buffer: %s) failed with 0x%08X",
            thread_name_buffer, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    DBS_LOG_FN_EXIT (return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_PostEvent(
                    uint32_t            event,
                    const void *        payload,
                    uint32_t            payload_size)
{
#ifdef ENABLE_LP64_SUPPORT
    return SYSTEMITC_API_PostEvent (
                            &f_dbs_message_queue,
                            (uintptr_t)event,
                            payload,
                            (size_t)payload_size);
#else
    return SYSTEMITC_API_PostEvent (
                            &f_dbs_message_queue,
                            event,
                            payload,
                            payload_size);
#endif
}

static SYSTEM_STATUS DBS_InitTask()
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    STATUS          status = ERROR;

    DBS_DECLARE_FUNCTION("DBS_InitTask");
    DBS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(return_status = DBS_InitAccess()))
    {
        DBS_LOG_FATAL(("DBS_InitAccess(void) failed with 0x%08X",
            return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = DBS_CFG_ReadConfigValues()))
    {
        DBS_LOG_FATAL(("DBS_CFG_ReadConfigValues(void) failed with 0x%08X",
            return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = DBS_DB_Init()))
    {
        DBS_LOG_FATAL(("DBS_DB_Init(void) failed with 0x%08X",
            return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    /* This patch need to be moved to proper place */
    else if (OK != (status = SERVICEQUERY_InitServiceListManager()))
    {
        DBS_LOG_FATAL (("SERVICEQUERY_InitServiceListManager() failed with 0x%08X",
            status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    return return_status;
}

static void * DBS_Task(void * payload)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    STATUS          status = ERROR;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t       event;
    size_t        payload_size;
#else
    uint32_t        event;
    uint32_t        payload_size;
#endif
    char            event_payload[255];

    DBS_DECLARE_FUNCTION("DBS_Task");
    DBS_LOG_FN_ENTRY();

    /* Remove warnings */
    payload = payload;


    for (;;)
    {
        payload_size = 255;
        DBS_LOG_INFO1(("DB service task pends on event"));

        if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMITC_API_PendEvent(
                                        &f_dbs_message_queue,
                                        SYSTEMITC_API_PEND_FOREVER))))
        {
             DBS_LOG_FATAL(("SYSTEMITC_API_PendEvent() failed with 0x%08X",
                return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMITC_API_ReadEvent(
                                            &f_dbs_message_queue,
                                            &event,
                                            &event_payload[0],
                                            &payload_size))))
        {
             DBS_LOG_FATAL(("SYSTEMITC_API_ReadEvent() failed with 0x%08X",
                return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else if (!SYSTEM_STATUS_IS_OK((return_status =
                        DBS_ProcessEvent(event, &event_payload[0]))))
        {
             DBS_LOG_FATAL(("DBS_ProcessEvents(event: 0x%08X, event_payload: 0x%08X, " \
                "payload_size: %d) failed with 0x%08X",
                event, &event_payload[0], payload_size, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
    }
    return (void*)NULL;
}

static SYSTEM_STATUS DBS_ProcessEvent(
                            uint32_t    event,
                            void *      payload)
{
    SYSTEM_STATUS                   return_status = DP_API_STATUS_NOT_OK;
    bool                            notify = FALSE;
    DBS_PL_APP_NEW_BAT_SUB_TABLE    app_bat_payload = {0};
    DBS_PL_APP_NEW_SDT_SUB_TABLE    app_sdt_payload = {0};
    DBS_PL_APP_NEW_NIT_SUB_TABLE    app_nit_payload = {0};
    DBS_PL_APP_NEW_CHANNEL_FOUND    app_new_channel_payload = {0};
    DBS_PL_APP_SVC_LIST_STATUS      app_svc_list_status = {0};
    DBS_PL_APP_NEW_EIT_REF_SUB_TABLE    app_eitref_payload = {{0}};
    DBS_PL_APP_NEW_EIT_SCH_SUB_TABLE    app_eitsch_payload = {{0}, };
    DBS_PL_APP_SEARCH_MODE_STOP         app_search_stop_payload = {0};
    PL_NEW_BAT_SUB_TABLE    pl_new_bat_subtable = {0};
    PL_SEARCH_MODE_STOP     *search_stop_payload = NULL;


    DBS_DECLARE_FUNCTION("DBS_ProcessEvent");
    DBS_LOG_FN_ENTRY();

    if ((payload != NULL) && isServiceTableProcessAllowed(event))
    {
        switch (event)
        {
            case EV_NEW_NIT_SUB_TABLE:
                DBS_LOG_INFO2(("EV_NEW_NIT_SUB_TABLE"));

                if (!SYSTEM_STATUS_IS_OK((return_status = DBS_BAT_ProcessNewNIT(
                                                payload,
                                                &app_nit_payload,
                                                &notify))))
                {
                     DBS_LOG_ERROR(("DBS_BAT_ProcessNewNIT() failed with 0x%08X",
                        return_status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else if (TRUE == notify)
                {
#ifdef ENABLE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT
                    /* Ignoring the returned status */
                    (void)DBS_DB_WalCheckPoint();
#endif /* ENABLE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT */
                    return_status = DBC_NotifyClient(
                                        DP_API_INVALID_HANDLE,
                                        EVENT_DBS_NIT_UPDATED,
                                        (void*)&app_nit_payload);
                }
                break;

#ifdef ENABLE_FEATURE_ENC

            case DP_EV_RMD_SERVICE_LOGO_DB_UPDATED:
                DBS_LOG_INFO2(("DP_EV_RMD_SERVICE_LOGO_DB_UPDATED"));

                if (!SYSTEM_STATUS_IS_OK((return_status =
                    DBS_DB_UpdateServiceMediaAndServiceKey( payload))))
                {
                     DBS_LOG_ERROR(("DBS_DB_UpdateServiceMediaAndServiceKey() failed with 0x%08X",
                        return_status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                /*Analysis: Channel caching is not having logo caching  when dCTAP init or bat client event is given, as channel logo db is collected after bat collection.
                            so channel logos are not shown in timeline.
                  Solution: From MW sending BAT update to application when channel logo db is collected.*/
                else
                {
                    if (g_dp_configurations.bouquet_id != INVALID_BOUQUET_ID)
                    {
                        if (!SYSTEM_STATUS_IS_OK((return_status = DBS_DB_UpdateMedia())))
                        {
                            DBS_LOG_ERROR(("DBS_DB_UpdateMedia() failed with 0x%08X", return_status));
                            return_status = DP_API_STATUS_NOT_OK;
                        }
                        else
                        {
#ifdef ENABLE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT
                            /* Ignoring the returned status */
                            (void)DBS_DB_WalCheckPoint();
#endif /* ENABLE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT */
                            return_status = DBC_NotifyClient(
                                                DP_API_INVALID_HANDLE,
                                                EVENT_DBS_SERVICE_LOGO_DB_UPDATED,
                                                (void*)&app_bat_payload);
                        }
                    }

                    /* Post EVENT_DBS_SERVICE_KEY_UPDATED notification for service key update.*/
                    if(SYSTEM_STATUS_IS_OK(return_status))
                    {
#ifdef ENABLE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT
                        /* Ignoring the returned status */
                        (void)DBS_DB_WalCheckPoint();
#endif /* ENABLE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT */
                        return_status = DBC_NotifyClient(
                                            DP_API_INVALID_HANDLE,
                                            EVENT_DBS_SERVICE_KEY_UPDATED,
                                            (void*)NULL);
                    }

                }
                break;
#endif

            case DP_EV_CLSYNC_SEK_UPDATE:
                DBS_LOG_INFO2(("DP_EV_CLSYNC_SEK_UPDATE"));

                if (!SYSTEM_STATUS_IS_OK((return_status =
                    DBS_DB_UpdateMediaAndServiceKeyByLCN( payload))))
                {
                     DBS_LOG_ERROR(("DBS_DB_UpdateMediaAndServiceKeyByLCN() failed with 0x%08X",
                        return_status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                /*Analysis: Channel caching is not having logo caching  when dCTAP init or bat client event is given, as channel logo db is collected after bat collection.
                            so channel logos are not shown in timeline.
                            Solution: From MW sending BAT update to application when channel logo uri is updated in service db.*/
                else
                {
                    DP_PL_SERVICE_SEK_UPDATE_BY_LCN *sek_update_payload = NULL;
                    if(payload != NULL)
                    {
                        sek_update_payload = (DP_PL_SERVICE_SEK_UPDATE_BY_LCN *) *(DP_PL_SERVICE_SEK_UPDATE_BY_LCN **)payload;
                        DBS_LOG_INFO1(("sek update event sek_update_payload->partial  %d", sek_update_payload->partial ));
                        if(( (sek_update_payload->update_event == SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST)
                            || (sek_update_payload->update_event == SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST) )
                            && (sek_update_payload->partial == FALSE) )
                        {
                            DBS_LOG_INFO1(("Notify application about the availability of service list"));
                            app_bat_payload.is_bat_changed = 1;
                            app_bat_payload.bouquet_id = g_dp_configurations.bouquet_id;
#ifdef ENABLE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT
                            /* Ignoring the returned status */
                            (void)DBS_DB_WalCheckPoint();
#endif /* ENABLE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT */
                            return_status = DBC_NotifyClient(
                                                    DP_API_INVALID_HANDLE,
                                                    EVENT_DBS_BAT_UPDATED,
                                                    (void*)&app_bat_payload);
                        }
                        /*Post BAT notification only for service logo uri update.*/
                        else if(sek_update_payload->update_event == SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI)
                        {
                            /* Updating the bouquet manually here from global */
                            pl_new_bat_subtable.bouquet_id = g_dp_configurations.bouquet_id;
                            if (!SYSTEM_STATUS_IS_OK((return_status = DBS_BAT_ProcessNewBAT(
                                                            &pl_new_bat_subtable,
                                                            &app_bat_payload,
                                                            &notify))))
                            {
                                DBS_LOG_ERROR(("DBS_BAT_ProcessNewBAT() failed with 0x%08X",
                                    return_status));
                                /* This statement is to avoid empty block in case of release mode  */
                                return_status = DP_API_STATUS_NOT_OK;
                            }
                            else
                            {
                                app_bat_payload.is_bat_changed = 1;
#ifdef ENABLE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT
                                /* Ignoring the returned status */
                                (void)DBS_DB_WalCheckPoint();
#endif /* ENABLE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT */
                                return_status = DBC_NotifyClient(
                                                    DP_API_INVALID_HANDLE,
                                                    EVENT_DBS_BAT_UPDATED,
                                                    (void*)&app_bat_payload);
                            }
                        }
                        /*Post EVENT_DBS_SERVICE_KEY_UPDATED notification for service key update.*/
                        else if(sek_update_payload->update_event == SEK_UPDATE_EVENT_TYPE_SEK)
                        {
#ifdef ENABLE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT
                            /* Ignoring the returned status */
                            (void)DBS_DB_WalCheckPoint();
#endif /* ENABLE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT */
                            return_status = DBC_NotifyClient(
                                                DP_API_INVALID_HANDLE,
                                                EVENT_DBS_SERVICE_KEY_UPDATED,
                                                (void*)NULL);
                        }
                    }
                }
                break;

            case EV_NIT_SUB_TABLE_SIGN_FAILED:
                DBS_LOG_INFO2(("EV_NIT_SUB_TABLE_SIGN_FAILED"));

                if (!SYSTEM_STATUS_IS_OK((return_status = DBS_BAT_ProcessNITSignFailed(
                                                payload,
                                                &app_nit_payload,
                                                &notify))))
                {
                     DBS_LOG_ERROR(("DBS_BAT_ProcessNITSignFailed() failed with 0x%08X",
                        return_status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else if (TRUE == notify)
                {
                    return_status = DBC_NotifyClient(
                                        DP_API_INVALID_HANDLE,
                                        EVENT_DBS_NIT_SUB_TABLE_SIGN_FAILED,
                                        (void*)&app_nit_payload);
                }
                break;

            case EV_NEW_BAT_SUB_TABLE:
                DBS_LOG_INFO2(("EV_NEW_BAT_SUB_TABLE"));

                if (!SYSTEM_STATUS_IS_OK((return_status = DBS_BAT_ProcessNewBAT(
                                                payload,
                                                &app_bat_payload,
                                                &notify))))
                {
                     DBS_LOG_ERROR(("DBS_BAT_ProcessNewBAT() failed with 0x%08X",
                        return_status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else if (TRUE == notify)
                {
#if defined DP_CONFIG_BROADCAST_DATA_OVER_IP
                    /* Request for the Satilite services from CMDC to do the mapping
                    for BAT satilite services Vs CMDC Satilite Services */
                    CAL_CheckAndRequest_SAT_ServiceList();
#endif
#ifdef ENABLE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT
                    /* Ignoring the returned status */
                    (void)DBS_DB_WalCheckPoint();
#endif /* ENABLE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT */

                    return_status = DBC_NotifyClient(
                                        DP_API_INVALID_HANDLE,
                                        EVENT_DBS_BAT_UPDATED,
                                        (void*)&app_bat_payload);
                }
#ifdef ENABLE_UPDATE_VIEWED_DURATION
                /* DB is populated. Start stastitics update*/
                (void)DBS_STAT_StartStatisticsUpdate();
#endif
                break;

            case EV_NEW_SDT_SUB_TABLE:
                DBS_LOG_INFO2(("EV_NEW_SDT_SUB_TABLE"));

                if (!SYSTEM_STATUS_IS_OK((return_status = DBS_SDT_ProcessNewSDT(
                                                payload,
                                                &app_sdt_payload,
                                                &notify))))
                {
                     DBS_LOG_ERROR(("DBS_SDT_ProcessNewSDT() failed with 0x%08X",
                        return_status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else if (TRUE == notify)
                {
#ifdef ENABLE_SYNC_ALWAYS_WITH_WAL_CHECKPOINT
                    /* Ignoring the returned status */
                    (void)DBS_DB_WalCheckPoint();
#endif /* ENABLE_WAL_CHECKPOINT_SYNC_ALWAYS */
                    return_status = DBC_NotifyClient(
                                            DP_API_INVALID_HANDLE,
                                            EVENT_DBS_SDT_UPDATED,
                                            (void*)&app_sdt_payload);
                }
                break;

            case EV_SERVICE_LIST_ACQUISITION_STATUS:
                DBS_LOG_INFO2(("EV_SERVICE_LIST_ACQUISITION_STATUS"));

                if (!SYSTEM_STATUS_IS_OK((return_status = DBS_ProcessCMDCServiceList(
                                                                payload,
                                                                &app_svc_list_status,
                                                                &notify))))
                {
                     DBS_LOG_ERROR(("DBS_ProcessCMDCServiceList() failed with 0x%08X",
                        return_status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else if (TRUE == notify)
                {
                    return_status = DBC_NotifyClient(
                                            DP_API_INVALID_HANDLE,
                                            EVENT_DBS_SVC_LIST_STATUS,
                                            (void*)&app_svc_list_status);
                }
                break;

            case EV_NEW_EIT_REF_SUB_TABLE:
                DBS_LOG_INFO2(("EV_NEW_EIT_REF_SUB_TABLE"));

                if (!SYSTEM_STATUS_IS_OK((return_status = DBS_BAT_ProcessNewEITREF(
                                                                payload,
                                                                &app_eitref_payload,
                                                                &notify))))
                {
                     DBS_LOG_ERROR(("DBS_BAT_ProcessNewEITREF() failed with 0x%08X",
                        return_status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else if (TRUE == notify)
                {
                    return_status = DBC_NotifyClient(
                                            DP_API_INVALID_HANDLE,
                                            EVENT_DBS_EITREF_UPDATED,
                                            (void*)&app_eitref_payload);
                }
                break;

            case EV_NEW_EIT_SCH_SUB_TABLE:
                DBS_LOG_INFO2(("EV_NEW_EIT_SCH_SUB_TABLE"));

                if (!SYSTEM_STATUS_IS_OK((return_status = DBS_BAT_ProcessNewEITSCH(
                                                                payload,
                                                                &app_eitsch_payload,
                                                                &notify))))
                {
                     DBS_LOG_ERROR(("DBS_BAT_ProcessNewEITSCH() failed with 0x%08X",
                        return_status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else if (TRUE == notify)
                {
                    return_status = DBC_NotifyClient(
                                            DP_API_INVALID_HANDLE,
                                            EVENT_DBS_EITSCH_UPDATED,
                                            (void*)&app_eitsch_payload);
                }
                break;

            case EV_NETWORK_SEARCH_MODE_TS_FOUND:
                DBS_LOG_INFO2(("EV_NETWORK_SEARCH_MODE_TS_FOUND"));

                if (!SYSTEM_STATUS_IS_OK((return_status =
                    DBS_ONS_ProcessNewTsFound(payload, &notify))))
                {
                     DBS_LOG_ERROR (("DBS_ONS_ProcessNewTsFound() failed with 0x%08X",
                        return_status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else if (TRUE == notify)
                {
                    return_status = DBC_NotifyClient(
                                            DP_API_INVALID_HANDLE,
                                            EVENT_DBS_ONS_NEW_TS_FOUND,
                                            (void*)payload);
                }
                break;

            case EV_NETWORK_SEARCH_MODE_TS_FOUND_EX:
                DBS_LOG_INFO2(("EV_NETWORK_SEARCH_MODE_TS_FOUND_EX"));

                if (!SYSTEM_STATUS_IS_OK((return_status =
                    DBS_ONS_ProcessNewTsFoundEx(payload, &notify))))
                {
                     DBS_LOG_ERROR (("DBS_ONS_ProcessNewTsFoundEx() failed with 0x%08X",
                        return_status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else if (TRUE == notify)
                {
                    return_status = DBC_NotifyClient(
                                            DP_API_INVALID_HANDLE,
                                            EVENT_DBS_ONS_NEW_TS_FOUND_EX,
                                            (void*)payload);
                }
                break;

            case EV_NEW_CHANNEL_DEFINITION:
            case EV_NEW_CHANNEL_DEFINITION_EX:
                DBS_LOG_INFO2(("EV_NEW_CHANNEL_DEFINITION_EX"));

                if (!SYSTEM_STATUS_IS_OK((return_status =
                    DBS_ONS_ProcessNewChannelFound(payload,
                        &app_new_channel_payload, &notify))))
                {
                     DBS_LOG_ERROR (("DBS_ONS_ProcessNewChannelFound() failed with 0x%08X",
                        return_status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else if (TRUE == notify)
                {
                    return_status = DBC_NotifyClient(
                                            DP_API_INVALID_HANDLE,
                                            EVENT_DBS_ONS_NEW_CHANNEL_FOUND,
                                            (void*)&app_new_channel_payload);
                }
                break;

            case EV_NETWORK_SEARCH_MODE_STOP:
                DBS_LOG_INFO2(("EV_NETWORK_SEARCH_MODE_STOP"));

                search_stop_payload = (PL_SEARCH_MODE_STOP *)payload;
                app_search_stop_payload.tsFound = search_stop_payload->tsFound;
                app_search_stop_payload.tsTotal = search_stop_payload->tsTotal;

                return_status = DBC_NotifyClient(
                                            DP_API_INVALID_HANDLE,
                                            EVENT_DBS_ONS_SEARCH_STOP,
                                            (void*)&app_search_stop_payload);
                break;

            case EV_NEW_EIT_PF_SUB_TABLE:
                DBS_LOG_INFO2(("EV_NEW_EIT_PF_SUB_TABLE"));

                return_status = DBC_NotifyClient(
                                            DP_API_INVALID_HANDLE,
                                            EVENT_DBS_EITPF_UPDATED,
                                            payload);
                break;

            case EV_NEW_TOT_SUB_TABLE:
                DBS_LOG_INFO2(("EV_NEW_TOT_SUB_TABLE"));
                PL_NEW_TOT_SUB_TABLE            *tot_table  = (PL_NEW_TOT_SUB_TABLE *)payload;

                return_status = DP_API_STATUS_OK;

                if(f_last_tot_offset != tot_table->offset)
                {
                    f_last_tot_offset = tot_table->offset;
                    return_status = DBC_NotifyClient(
                                                DP_API_INVALID_HANDLE,
                                                EVENT_DBS_TOT_UPDATED,
                                                &tot_table->offset);
                }

                break;

#ifdef ENABLE_UPDATE_VIEWED_DURATION
            case DP_EV_STATISTICS_UPDATE_TIMER:
                (void)DBS_STAT_UpdateStatisticsData();
                break;

#endif
            case DP_EV_CLSYNC_CHANNEL_LIST_UPDATE:
                DBS_LOG_INFO1(("DP_EV_CLSYNC_CHANNEL_LIST_UPDATE Notify application about the availability of service list"));
                app_bat_payload.is_bat_changed = 1;
                app_bat_payload.bouquet_id = g_dp_configurations.bouquet_id;
                return_status = DBC_NotifyClient(
                                        DP_API_INVALID_HANDLE,
                                        EVENT_DBS_BAT_UPDATED,
                                        (void*)&app_bat_payload);

                break;

            default:
               DBS_LOG_WARN(("Default"));
               break;
       }
    }

    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}

static bool isServiceTableProcessAllowed(uint32_t event)
{
    bool        process_status = FALSE;
    uint32_t    mask = CLIENT_MonitorSITableLoadStatusWhileScanning();

    DBS_DECLARE_FUNCTION("isServiceTableProcessAllowed");
    DBS_LOG_FN_ENTRY();

    if (TRUE == g_dp_configurations.network_scan.nw_scan_started)
    {
        switch(event)
        {
            case EV_NEW_BAT_SUB_TABLE:
                process_status = (bool)(((SI_EVENT_MASK)mask & SI_EVENT_MASK_BAT) ==
                                  (SI_EVENT_MASK_BAT));
                break;

            case EV_NEW_SDT_SUB_TABLE:
                process_status = (bool)(((SI_EVENT_MASK)mask & SI_EVENT_MASK_SDT) ==
                                  (SI_EVENT_MASK_SDT));
                break;

            case EV_NEW_NIT_SUB_TABLE:
                process_status = (bool)(((SI_EVENT_MASK)mask & SI_EVENT_MASK_NIT) ==
                                  (SI_EVENT_MASK_NIT));
                break;

            case EV_NIT_SUB_TABLE_SIGN_FAILED:
                process_status = (bool)(((bool)mask & SI_EVENT_MASK_NIT_SUB_TABLE_SIGN_FAILED) ==
                     (SI_EVENT_MASK_NIT_SUB_TABLE_SIGN_FAILED));
                break;

            case EV_NEW_EIT_REF_SUB_TABLE:
                process_status = (bool)(((bool)mask & SI_EVENT_MASK_EIT_REF) ==
                     (SI_EVENT_MASK_EIT_REF));
                break;

            case EV_NEW_EIT_SCH_SUB_TABLE:
                process_status = (bool)(((bool)mask & SI_EVENT_MASK_EIT_SCH) ==
                     (SI_EVENT_MASK_EIT_SCH));
                break;

            case EV_SERVICE_LIST_ACQUISITION_STATUS:
            case EV_NETWORK_SEARCH_MODE_TS_FOUND:
            case EV_NETWORK_SEARCH_MODE_TS_FOUND_EX:
            case EV_NEW_CHANNEL_DEFINITION_EX:
            case EV_NETWORK_SEARCH_MODE_STOP:
                process_status = TRUE;
                break;

            default:
                DBS_LOG_FATAL(("Event not found [0x%08X]", event));
                process_status = FALSE;
                break;
        }
    }
    else
    {
        process_status = TRUE;
    }

    DBS_LOG_INFO1(("process_status: %d", process_status));
    DBS_LOG_FN_EXIT(DP_API_STATUS_OK);
    return process_status;
}

#ifdef __cplusplus

}

#endif

