/*******************************************************************************
 *                      Copyright (c) 2012  : NDS                              *
 *                                                                             *
 *          P R O P R I E T A R Y        C O N F I D E N T I A L               *
 *                                                                             *
 *  The copyright of this document is vested in NDS Limited. without           *
 *  whose prior written permission its contents must not be published,adapted  *
 *  or reproduced in any form or disclosed or issued to any third party.       *
 ******************************************************************************/

/*! \file sdbm_event.c
 *  \brief This module is resposible for event handling.
 *
 *  \author RavichandranR
 */


/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include <string.h>
#include "type.h"
#include "device.h"
#include "apitype.h"

/* XTV specific headers */
#include "xtv1_037.h"

#include "apievent.h"
#include "apirtc.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apisvm.h"
#include "ucos.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "sdbm_util.h"
#include "sdbm.h"
#include "sdbm_common.h"
#include "sdbm_core.h"
#include "sdbm_batdb.h"
#include "sdbm_debug.h"
#include "sdbm_init.h"
#include "sdbm_event.h"
#include "sdbm_config.h"
#include "sdbm_helpers.h"

/*******************************************************************************
 *                            Typedef enumerations                            *
 ******************************************************************************/

#define BAT_TIMER_DELAY     (500) /*500 ms */


/*!
 *  \brief - SI_EVENT_MASK used for configuration updates
 *  \todo Is there a better way of doing it.  What if the values change in
 * dvbsim.h?  Can we try to refer it to a common location?
 */
typedef enum _SDBM_SI_EVENT_MASK
{
    SDBM_SI_EVENT_MASK_NONE                          = 0x0000,
    SDBM_SI_EVENT_MASK_BAT                           = 0x0001,
    SDBM_SI_EVENT_MASK_SDT                           = 0x0002,
    SDBM_SI_EVENT_MASK_NIT                           = 0x0004,
    SDBM_SI_EVENT_MASK_EIT_PF                        = 0x0008,
    SDBM_SI_EVENT_MASK_EIT_REF                       = 0x0010,
    SDBM_SI_EVENT_MASK_EIT_SCH                       = 0x0020,
    SDBM_SI_EVENT_MASK_NIT_SUB_TABLE_SIGN_FAILED     = 0x0040
} SDBM_SI_EVENT_MASK;

/*
 *..Stucture to cache bat update payload
*/
typedef struct _SDBM_BAT_TIMER_EVENT_PL
{
    ULONG event;
    union
    {
        PL_SERVICE_LIST_ACQUIRED pl_srv_list;
        PL_NEW_BAT_SUB_TABLE pl_bat_table;
    }payload;
}SDBM_BAT_TIMER_EVENT_PL;

static SDBM_BAT_TIMER_EVENT_PL f_sdbm_bat_timer_event_pl;
static ULONG f_bat_timer_id = INVALID_TIMER_ID;


/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/

static BOOLEAN IsSiTableProcessAllowed(ULONG event);
static STATUS ProcessSITableEvent(ULONG event, void *payload);
static void BatTimerExpiryCallback(_in_ ULONG timer_id, _in_ TAG user_data);
static void StartBATTimerDelay(ULONG event, void *payload);

/*******************************************************************************
 *                Public Function Definitions (Intra Module)                   *
 ******************************************************************************/

STATUS SDBMEVENT_Handler(ULONG event, void *payload)
{
    STATUS status = OK;
    BOOLEAN is_bat_received_on_bootup = FALSE;
    switch (event)
    {
        case EV_NEW_BAT_SUB_TABLE:
        case EV_SERVICE_LIST_ACQUISITION_STATUS:
            is_bat_received_on_bootup = SDBMBATDB_IsBatReceivedOnBootup();

            /*Need to clear timer call back when New bat update comes during timer is running*/
            if (f_bat_timer_id != INVALID_TIMER_ID)
            {
                APIClearTimerCallback(f_bat_timer_id);
                f_bat_timer_id = INVALID_TIMER_ID;
            }

            if ((FALSE != is_bat_received_on_bootup) && (TRUE == SDBMBATDB_IsBATHandlingInProgress()))
            {
                StartBATTimerDelay(event,payload);
            }
            else
            {
                /** On receiving batupdate on Bootup, baseinfo copy will be processed
                 so SDBM lock has to be acquired ,by default shadow lock has to be acquired **/
                if (is_bat_received_on_bootup == FALSE)
                {
                    LOCK_SDBM;
                }
                LOCK_SHADOWDB;

                status = ProcessSITableEvent(event, payload); /* Process bat Update */

                UNLOCK_SHADOWDB;
                /** On receiving batupdate on Bootup,SDBM lock to be release ,
                by default shadow shadow lock to be released **/
                if (is_bat_received_on_bootup == FALSE)
                {
                    UNLOCK_SDBM;
                }
            }
            break;
        case EV_NEW_NIT_SUB_TABLE:          /*NoBreak - Fall Through*/
        case EV_NEW_SDT_SUB_TABLE:          /*NoBreak - Fall Through*/
        case EV_NEW_EIT_REF_SUB_TABLE:      /*NoBreak - Fall Through*/
        case EV_NEW_EIT_SCH_SUB_TABLE:      /*NoBreak - Fall Through*/
        case EV_NIT_SUB_TABLE_SIGN_FAILED:
        case EV_ALL_SDT_COLLECTION_STATUS:
        case EVENT_SDBM_SIMULATE_BAT_UPDATE_WITH_SKIP_SERV:
            LOCK_SDBM;

            status = ProcessSITableEvent(event, payload);

            UNLOCK_SDBM;

            break;

        case EVENT_SDBM_SDT_TIMEOUT:
           LOCK_SDBM;

           SDBMHELPERS_ProcessSDTAcquisitionTimedOutEvent(event, payload);

           UNLOCK_SDBM;
           break;

        default:
                break;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMEVENT_Handler: ",
        "status[%d]",status));

    return status;
}

STATUS SDBMEVENT_NotifySIUpdate(ULONG event, void *payload)
{
    STATUS status = ERROR;
    PL_APP_NEW_SDT_SUB_TABLE* app_sdt_payload = NULL;

    /* During bootup,when the SDBM receives the bat update,it is processed on
    base info.On receiving next bat update it will be processed on shadow copy
    to avoid synchronisation, the possible usecases are defined below

    Case1: Batupdate on bootup, both events are notifed to client based on table
    type as below.
        1)If Table type is equal to EV_NEW_BAT_SUB_TABLE
          EVENT_SDBM_BAT_UPDATE_AVAILABLE and EVENT_SDBM_BAT_UPDATED events are notified
        2) If table type is equal to EV_NEW_SDT_SUB_TABLE
        below event are notified EVENT_SDBM_SDT_UPDATE_AVAILABLE,EVENT_SDBM_SDT_UPDATED

    Case 2: On next batupdate only EVENT_SDBM_BAT_UPDATE_AVAILABLE or
    EVENT_SDBM_SDT_UPDATE_AVAILABLE will only be notified based on table type.
    Copying from shadow to base copy will be done during processing of EVENT_SDBM_BAT_UPDATED
    */

    if (event == EV_NEW_BAT_SUB_TABLE)
    {
        if (((PL_APP_NEW_BAT_SUB_TABLE*)payload)->waiting_for_sync == FALSE)
        {
            /* notify below events to all clients*/
            status = SDBMINIT_NotifyClient (INVALID_SDBM_CLIENT_HANDLE,
                EVENT_SDBM_BAT_UPDATE_AVAILABLE, payload);
            status |= SDBMINIT_NotifyClient (INVALID_SDBM_CLIENT_HANDLE,
                EVENT_SDBM_BAT_UPDATED, payload);
        }
        else
        {
            /* notify to all clients*/
            status = SDBMINIT_NotifyClient(INVALID_SDBM_CLIENT_HANDLE,
                EVENT_SDBM_BAT_UPDATE_AVAILABLE, payload);
        }
    }
    else if (event == EV_NEW_SDT_SUB_TABLE)
    {
        app_sdt_payload = (PL_APP_NEW_SDT_SUB_TABLE*)payload;
        if (app_sdt_payload->sdt_only_payload.waiting_for_sync == FALSE)
        {
            /* notify Both events to all clients*/
            status = SDBMINIT_NotifyClient(INVALID_SDBM_CLIENT_HANDLE,
                EVENT_SDBM_SDT_UPDATE_AVAILABLE, payload);
            status |= SDBMINIT_NotifyClient(INVALID_SDBM_CLIENT_HANDLE,
                EVENT_SDBM_SDT_UPDATED, payload);
        }
        else
        {
            /* notify to all clients*/
            status = SDBMINIT_NotifyClient(INVALID_SDBM_CLIENT_HANDLE,
                EVENT_SDBM_SDT_UPDATE_AVAILABLE, (void*)&app_sdt_payload);
        }
    }
    else if (event == EV_SERVICE_LIST_ACQUISITION_STATUS)
    {
        /* SDBM should not send  EVENT_SDBM_BAT_UPDATED on timeout scenario which is not a bat update.
        So will first check for bat update status and if it is available then will check for waiting_for_sync and will notify
        clients with service list update status and also will notify bat updated notifcation */
        if ((SERVICE_LIST_ACQ_STATUS_ACQUIRED == ((PL_APP_NEW_SVC_LIST_SUB_TABLE*)payload)->serv_list_acq_status) &&
            (FALSE == ((PL_APP_NEW_SVC_LIST_SUB_TABLE*)payload)->bat_sub_table.waiting_for_sync))
        {
            /* notify below events to all clients*/
            status = SDBMINIT_NotifyClient (INVALID_SDBM_CLIENT_HANDLE, 
                EVENT_SDBM_SVC_LIST_STATUS, payload);
            status |= SDBMINIT_NotifyClient (INVALID_SDBM_CLIENT_HANDLE,
               EVENT_SDBM_BAT_UPDATED, payload);
        }
        else
        {
            /* notify to all clients*/
            status = SDBMINIT_NotifyClient (INVALID_SDBM_CLIENT_HANDLE,
               EVENT_SDBM_SVC_LIST_STATUS, payload);
        }

    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMEVENT_NotifySIUpdate: ",
        "status[%d]", status));

    return status;

}

/*******************************************************************************
 *                          Local Function Definitions                         *
 ******************************************************************************/

static STATUS ProcessSITableEvent(ULONG event, void *payload)
{
    STATUS status = ERROR;
    BOOLEAN notify = FALSE;
    PL_APP_NEW_BAT_SUB_TABLE app_bat_payload = {0, };
    PL_APP_NEW_NIT_SUB_TABLE app_nit_payload = {0, };
    PL_APP_NEW_SDT_SUB_TABLE app_sdt_payload = {{0}};
    PL_APP_NEW_EIT_REF_SUB_TABLE app_eitref_payload = {{0}};
    PL_APP_NEW_EIT_SCH_SUB_TABLE app_eitsch_payload = {{0}, };
    PL_APP_NEW_SVC_LIST_SUB_TABLE app_svc_list_payload = {{0}, };
    PL_SERVICE_LIST_ACQUIRED *core_svc_list_payload = NULL;
    PL_NEW_BAT_SUB_TABLE core_bat_payload = {0, };

    if ((payload != NULL) && IsSiTableProcessAllowed(event))
    {
        switch (event)
        {
            case EV_SERVICE_LIST_ACQUISITION_STATUS:
                core_svc_list_payload = (PL_SERVICE_LIST_ACQUIRED *)payload;

                if (core_svc_list_payload->serv_list_acq_status == SERVICE_LIST_ACQ_STATUS_ACQUIRED)
                {
                    core_bat_payload.bouquet_id = core_svc_list_payload->bouquet_id;

                    status = SDBMBATDB_ProcessNewBAT(&core_bat_payload,
                        &app_bat_payload, &notify);
                }
                else if (core_svc_list_payload->serv_list_acq_status == SERVICE_LIST_ACQ_STATUS_TIMEOUT)
                {
                    notify = TRUE;
                    app_bat_payload.bouquet_id = core_svc_list_payload->bouquet_id;
                    app_svc_list_payload.serv_list_acq_status = core_svc_list_payload->serv_list_acq_status;
                }
#ifdef FEATURE_DRM_SUPPORT
                else if (core_svc_list_payload->serv_list_acq_status == SERVICE_LIST_ACQ_STATUS_SAC_TIMEOUT_ERROR)
                {
                    notify = TRUE;
                    app_bat_payload.bouquet_id = core_svc_list_payload->bouquet_id;
                    app_svc_list_payload.serv_list_acq_status = core_svc_list_payload->serv_list_acq_status;
                }
#endif
                if (notify == TRUE)
                {
                    app_svc_list_payload.bat_sub_table = app_bat_payload;
                    SDBMEVENT_NotifySIUpdate(event, (void*)&app_svc_list_payload);
                }

                break;

            case EV_NEW_BAT_SUB_TABLE:

                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "ProcessSITableEvent: ",  "EV_NEW_BAT_SUB_TABLE"));
                status = SDBMBATDB_ProcessNewBAT(payload,
                    &app_bat_payload, &notify);

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
                SDBMBATDB_UpdateSkipChannelsBySubscriptionStatus(SDBM_SKIP_CH_UPDATE_REASON_BAT_UPDATE);
#else
                SDBMBATDB_HandleSkipChannelUpdate(FALSE);
#endif
                if (notify == TRUE)
                {
                    SDBMEVENT_NotifySIUpdate(event, (void*)&app_bat_payload);
                }
                break;

            case EV_NEW_NIT_SUB_TABLE:

                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "ProcessSITableEvent: ",  "EV_NEW_NIT_SUB_TABLE"));

                status = SDBMBATDB_ProcessNewNIT(payload, &app_nit_payload, &notify);
                SDBMHELPERS_PrepareForSDTAcquisitionUpdates();
                app_nit_payload.notify = FALSE;
                SDBMBATDB_HandleSkipChannelUpdate(FALSE);
                if ((TRUE == CLIENT_IsTSBasedServiceFilteringEnabled()) && (TRUE == SDBMHELPERS_PopulateTransponderList()))
                {
                    SDBMBATDB_EnableAllEITScheduleInfo();
                    app_nit_payload.notify = TRUE;
                }
                if (notify == TRUE)
                {
                    status = SDBMINIT_NotifyClient(INVALID_SDBM_CLIENT_HANDLE,
                        EVENT_SDBM_NIT_UPDATED, (void*)&app_nit_payload);
                }
                break;

            case EV_NIT_SUB_TABLE_SIGN_FAILED:
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "ProcessSITableEvent: ",  "EV_NIT_SUB_TABLE_SIGN_FAILED"));

                status = SDBMBATDB_ProcessNITSignFailed(payload, &app_nit_payload, &notify);
                if (notify == TRUE)
                {
                    status = SDBMINIT_NotifyClient(INVALID_SDBM_CLIENT_HANDLE,
                        EVENT_SDBM_NIT_SUB_TABLE_SIGN_FAILED, (void*)&app_nit_payload);
                }
                break;

            case EV_NEW_SDT_SUB_TABLE:
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "ProcessSITableEvent: ",  "EV_NEW_SDT_SUB_TABLE"));

                status = SDBMBATDB_ProcessNewSDT(payload, &app_sdt_payload, &notify);
                SDBMHELPERS_ProcessSDTCollectionStatus(payload);

                if (notify == TRUE)
                {
                    SDBMEVENT_NotifySIUpdate(event, (void*)&app_sdt_payload);
                }
                break;

            case EV_NEW_EIT_REF_SUB_TABLE:
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "ProcessSITableEvent: ",  "EV_NEW_EIT_REF_SUB_TABLE"));

                status = SDBMBATDB_ProcessNewEITREF(payload, &app_eitref_payload, &notify);
                if (notify == TRUE)
                {
                    status = SDBMINIT_NotifyClient(INVALID_SDBM_CLIENT_HANDLE,
                        EVENT_SDBM_EITREF_UPDATED, (void*)&app_eitref_payload);
                }
                break;

            case EV_NEW_EIT_SCH_SUB_TABLE:
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "ProcessSITableEvent: ",  "EV_NEW_EIT_SCH_SUB_TABLE"));

                status = SDBMBATDB_ProcessNewEITSCH(payload,
                    &app_eitsch_payload, &notify);
                if (notify == TRUE)
                {
                    status = SDBMINIT_NotifyClient(INVALID_SDBM_CLIENT_HANDLE,
                        EVENT_SDBM_EITSCH_UPDATED, (void*)&app_eitsch_payload);
                }
                break;

            case EV_ALL_SDT_COLLECTION_STATUS:
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "ProcessSITableEvent: ",  "EV_ALL_SDT_COLLECTION_STATUS"));

#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
		   SDBMBATDB_UpdateSkipChannelList();
#endif
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
            SDBMBATDB_UpdateSkipChannelsBySubscriptionStatus(SDBM_SKIP_CH_UPDATE_REASON_ALL_SDT);
#endif

                status = SDBMINIT_NotifyClient(INVALID_SDBM_CLIENT_HANDLE,
                        EVENT_SDBM_ALL_SDT_COLLECTION_STATUS, (void*)payload);
                break;

            case EVENT_SDBM_SIMULATE_BAT_UPDATE_WITH_SKIP_SERV:
	          SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "ProcessSITableEvent: ",  "EVENT_SDBM_SIMULATE_BAT_UPDATE_WITH_SKIP_SERV"));	
#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
           SDBMBATDB_TriggerBATUpdate((void*)payload);
#endif
           break;
            default:
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "ProcessSITableEvent: ",  "Default"));
                break;
        }
    }
    else
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "ProcessSITableEvent: ",  "SITable Processing is not handled"));
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "ProcessSITableEvent: ",  "status[%d]",status));

    return OK;
}

static BOOLEAN IsSiTableProcessAllowed(ULONG event)
{
    BOOLEAN process_status = FALSE;
    ULONG mask = CLIENT_MonitorSITableLoadStatusWhileScanning(); 

    if (SDBMCONFIG_IsNetworkScanStarted() == TRUE)
    {
        switch(event)
        {
            case EV_NEW_EIT_REF_SUB_TABLE:
                process_status = ((mask & SDBM_SI_EVENT_MASK_EIT_REF) ==
                                  (SDBM_SI_EVENT_MASK_EIT_REF));
                break;

            case EV_NEW_EIT_SCH_SUB_TABLE:
                process_status = ((mask & SDBM_SI_EVENT_MASK_EIT_SCH) ==
                                  (SDBM_SI_EVENT_MASK_EIT_SCH));
                break;

            case EV_NEW_BAT_SUB_TABLE:
                process_status = ((mask & SDBM_SI_EVENT_MASK_BAT) ==
                                  (SDBM_SI_EVENT_MASK_BAT));
                break;

            case EV_NEW_SDT_SUB_TABLE:
                process_status = ((mask & SDBM_SI_EVENT_MASK_SDT) ==
                                  (SDBM_SI_EVENT_MASK_SDT));
                break;

            case EV_NEW_NIT_SUB_TABLE:
                process_status = ((mask & SDBM_SI_EVENT_MASK_NIT) ==
                                  (SDBM_SI_EVENT_MASK_NIT));
                break;

            case EV_NIT_SUB_TABLE_SIGN_FAILED:
                process_status =
                    ((mask & SDBM_SI_EVENT_MASK_NIT_SUB_TABLE_SIGN_FAILED) ==
                     (SDBM_SI_EVENT_MASK_NIT_SUB_TABLE_SIGN_FAILED));
                break;

            case EVENT_SDBM_SIMULATE_BAT_UPDATE_WITH_SKIP_SERV:
		/* This event just simulates BAT update, hence forcefuly making it TRUE */
			process_status = TRUE;
			break;
			

            default:
                process_status = FALSE;
                break;
        }
    }
    else
    {
        process_status = TRUE;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "ProcessSITableEvent: ",  "process_status[%d]", process_status));

    return process_status;
}

static void StartBATTimerDelay(ULONG event, void *payload)
{
    STATUS status = ERROR;

    if (payload != NULL)
    {
        memset(&f_sdbm_bat_timer_event_pl,0x0, sizeof(f_sdbm_bat_timer_event_pl));
        f_sdbm_bat_timer_event_pl.event = event;
        if (event == EV_NEW_BAT_SUB_TABLE)
        {
            memcpy(&f_sdbm_bat_timer_event_pl.payload.pl_bat_table, (PL_NEW_BAT_SUB_TABLE *)payload, sizeof(PL_NEW_BAT_SUB_TABLE));
        }
        else if(event == EV_SERVICE_LIST_ACQUISITION_STATUS)
        {
            memcpy(&f_sdbm_bat_timer_event_pl.payload.pl_srv_list, (PL_SERVICE_LIST_ACQUIRED *)payload, sizeof(PL_SERVICE_LIST_ACQUIRED));
        }
        status = APISetTimerCallback(BAT_TIMER_DELAY, NULL, BatTimerExpiryCallback,&f_bat_timer_id);
    }
}

/*
 * Shadow memory will be used when bat update notification comes after the boot up and shadow memory usage status will be made as in progress 
 * and it will be freed once the event is synchoronously processed by apptask.
 * Before processing this event in apptask when one one more bat update comes then that event will be ignored as shadow memory 
 * is not released yet as apptask has not get a chance to process that event.
 * To overcome this problem setting alarm with 500ms delay once the event expires we will post event to 
 * SDBM task and will be processed. by this time apptask would have processed and freed to shadow memory.
*/
static void BatTimerExpiryCallback(_in_ ULONG timer_id, _in_ TAG user_data)
{
    /*Assigning timer id to invalid as timer expired*/
    f_bat_timer_id = INVALID_TIMER_ID; 

    if (f_sdbm_bat_timer_event_pl.event == EV_NEW_BAT_SUB_TABLE)
    {
        SDBMCORE_SendSelfEvent(EV_NEW_BAT_SUB_TABLE, &(f_sdbm_bat_timer_event_pl.payload.pl_bat_table), sizeof(PL_NEW_BAT_SUB_TABLE));
    }
    else if(f_sdbm_bat_timer_event_pl.event == EV_SERVICE_LIST_ACQUISITION_STATUS)
    {
        SDBMCORE_SendSelfEvent(EV_SERVICE_LIST_ACQUISITION_STATUS, &(f_sdbm_bat_timer_event_pl.payload.pl_srv_list), sizeof(PL_SERVICE_LIST_ACQUIRED));
    }
}

