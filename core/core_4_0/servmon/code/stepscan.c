/*****************************************************************************
*  Copyright (c) 2000 - 2002 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :        CORE
*  Task/Module Name    :   Service Monitor
*  File Name           :          stepscan.c
*  Author              :            L J Edwards
*  Creation Date       :    05/11/2002
*
*  Description         :    Step Scan Class and function definitions
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.6  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:01:48  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif


/* General includes */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdievent.h"

#ifdef CDI
#include "hdishim_common.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apievent.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apisienq.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"
#include "apirtc.h"

/* Intermodule includes*/
#include "coretask.h"
#include "xt_t048.h"
#include "svmevent.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "dvb.h"
#include "core_cfg.h"
#include "appevent.h"
#include "coredbg.h"
#include "cmi_cmm.h"
#include "tngtable.h"
#include "rtc.h"
#include "si_nq.h"


/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "servctrl.h"
#ifdef NVRAM_MANAGER_SUPPORTED
#include "apinvram.h"
#else
#include "svmnvram.h"
#endif

#ifdef EXTENDED_NVRAM_SUPPORTED
#include "core_env.h"
#else
#include "core_nv.h"
#endif /* EXTENDED_NVRAM_SUPPORTED */

#include "hdwrctrl.h"
#include "svmdiags.h"
#include "svmmain.h"
#include "stepscan.h"
#include "svmxconn.h"
#include "dbconfig.h"
#ifdef ENABLE_SATCR_SUPPORT
#include "satcr.h"
#endif
#ifdef ENABLE_ONDB_SUPPORT
#include "ondb_fs.h"
#endif
#ifdef ENABLE_ATSC_SUPPORT
#include "tvct_nq.h"
#endif

#ifdef ENABLE_EMD_SUPPORT
#include "system_common.h"
#include "dp_api.h"
#include "db_init.h"
#endif
#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) && defined(COMMON_XCONNECTION_ENHANCEMENT)
#include "svmipcdld.h"
#endif

#ifdef ENABLE_MEDIA_GATEWAY
#include "hnsm_common.h"
#include "svmhnsm.h"
#endif

typedef     enum step_scan_state
{
    SCAN_IDLE = 0,                                           /* After box bootup stepscan is not yet started*/
    SCAN_INIT,                                                 /* Stepscan module initialised */
    SCAN_READY_TO_SEARCH,                         /* Ready to start search */
    SCAN_L1_SEARCH_IN_PROGRESS,              /* Level1 scan is in progress */
    SCAN_PLP_SEARCH_IN_PROGRESS,            /* PLP scan is in progress */
    SCAN_REGULAR_SEARCH_IN_PROGRESS,   /* Regular stepscan is in progress */
    SCAN_PLP_SEARCH_COMPLETED,               /* PLP scan completed */
    SCAN_SEARCH_COMPLETED,                       /* All types of scans are completed */
    SCAN_STOPPED                                            /* Scan stopped */
}STEP_SCAN_STATE;

typedef struct step_scan_table_entry
{
    DELIVERY_DESC delivery;
    UBYTE delivery_flags;  /*b3 to b7 are reserved, b2 denotes locked, b1 denotes tried, b0 denotes found in NIT*/
}STEP_SCAN_TABLE_ENTRY;

typedef struct step_scan_cfg
{
    ULONG tables_to_schedule;
    ULONG search_table_mask;/*this is a table mask, value must be mask of STEP_SCAN_SELECT_TABLE_BAT/STEP_SCAN_SELECT_TABLE_NIT */
    USHORT bouquet_id;
    USHORT network_id;
    UBYTE bat_linkage_type;
    UBYTE nit_linkage_type;
    CONFIG_SCAN_TYPE config_scan_type;
    SERV_LIST_BUFFER_INFO serv_list_buff_info;
    BOOLEAN is_signal_monitor_req;
    BOOLEAN is_home_nw_scan;
}STEP_SCAN_CONFIG;

/* step scan class data */
typedef struct step_scan
{
    STEP_SCAN_TABLE_ENTRY* searchTable;
    STEP_SCAN_STATE state;
    DELIVERY_DESC tempDelDesc; /* used to store the actual delivery descriptor from the HDI front end lock event */
    XCONNECTION xconnection;
    ULONG tables_to_schedule;
    TRANSPORT_REF home_ts_ref;
    HARDWARE_STATE prev_hardware_state; /* CQ902200 - To store the previous hardware state for stepscan.*/
    DELIVERY_DESC* level1_SearchTable; /* DVB T2 Level1 scan table*/

    ULONG timer_id;    /* Timer id used for stepscan. */
    USHORT level1_numEntries;
    USHORT level1_CurrentTableIndex;
    USHORT totalTSfromNIT; /* also acts a NIT processed flag - TRUE if > 0 - FALSE if == 0 */
    USHORT numTSFound;

    USHORT numEntries;
    USHORT currentTableIndex;
    USHORT num_of_addnl_search_table_slots;
    USHORT tempTsRefNetId; /* used to store Net ID if TS Ref arrives before the NIT and we still need the NIT */
    USHORT tempTsRefTsId;   /* used to store TS ID if TS Ref arrives before the NIT and we still need the NIT */

    UBYTE proceed_stepscan;     /*b7,b6,b5,b4,b3,b2,b1,b0*/
                                /*P1,P0,S1,S0,B1,B0,N1,N0*/

    UBYTE retry_count; /* Count used to retry if there is an unstable front end lock. */

    BOOLEAN abortSearch;    /* may not be needed if the event set's state = SCAN_SEARCH_COMPLETED */
    BOOLEAN tsRefAquired;      /* TS Ref event flag*/
    BOOLEAN nitAquired;          /* NIT event flag */
    BOOLEAN batAcquired;        /*BAT event flag*/
    BOOLEAN patAcquired;        /*PAT event flag*/
    BOOLEAN home_ts_found;
    BOOLEAN is_ber_timer_started;
    BOOLEAN is_signal_monitor_req;
    BOOLEAN is_tune_req_sent;
} STEP_SCAN;

/*Extern Variables*/
extern DELIVERY_DESC null_consumer_descriptor;
extern USHORT null_ts_id ;
extern USHORT null_network_id ;
extern UBYTE num_of_ts_id_registered;
/*
    Usually null consumer is created only in home network and using
    default frontend.
    When we want to do step scan in hybrid box with multiple tuner
    types we need to switch null consumer away for a while, ie have
    null consumer in a different frontend. In such cases we take
    backup of existing null consumer descriptor and restore the
    same once step scan is over or aborted.
*/
typedef struct tag_null_backup
{
    DELIVERY_DESC null_consumer_descriptor_backup;
    BOOLEAN is_valid; /*Flag to indicate whether null consumer back up is
                        valid or not. If we dont disturb null descriptor
                        we dont need to restore the same or not*/
}NULL_DELIVERY_INFO_BACKUP;

static NULL_DELIVERY_INFO_BACKUP null_consumer_backup;

/* private STEP_SCAN functions */
static STEP_SCAN step_scan_obj;
static void StepScan_Init(void);
static void StepScan_ProcessFirstTableEntry(void);
static STATUS StepScan_ProcessTunetoTransportStream(BOOLEAN is_prv_curr_del_same);
static STEP_SCAN_STATE StepScan_CheckSearchComplete(void);
#ifndef HOME_NETWORK_SCAN
static BOOLEAN StepScan_UpdateTuningTable(USHORT net_id, USHORT ts_id);
static BOOLEAN Stepscan_IsSdtaScheduled(void);
#endif /* HOME_NETWORK_SCAN */
static BOOLEAN Stepscan_IsBATScheduled(void);
static BOOLEAN Stepscan_IsPATScheduled(void);
static STATUS StepScan_CreateScanTable(USHORT num_of_entries, const DELIVERY_DESC *search_table );
static STATUS StepScan_FreeScanTable(void);
static STATUS StepScan_GetGenreAndEpgInfo(void *channel_info);
static STATUS StepScan_NotifySearchProgress(void);
static SCAN_PROGRESS_EVENT_TYPE StepScan_GetProgressType(void);
static STATUS StepScan_StopScan(void);
static BOOLEAN StepScan_IsConfigScanDvbT2(void);
static STATUS StepScan_Level1_StartScan(void *pld);
static STATUS StepScan_Level1_FreeScanTable(void);
static STEP_SCAN_STATE StepScan_UpdateT2ScanState(void);
static void StepScan_Level1_ResumeScan(void);
static STATUS StepScan_Level1_FrontEndLocked(void *payload);
static STATUS StepScan_Level1_FrontEndNotLocked(void *payload);
static void StepScan_ClearNetworkSearchConfiguration(void);

#ifdef HOME_NETWORK_SCAN
static void StepScan_ProcessScanTable(DELIVERY_DESC* descriptor);
static STATUS StepScan_GetDeliveryFromNit(TRANSPORT_REF ts_ref, DELIVERY_DESC*delivery);
void PrintDeliveryDescriptor(DELIVERY_DESC *delivery);
#endif

#if (defined(HOME_NETWORK_SCAN) || defined(CORE_DVBT2_SUPPORT))
static BOOLEAN StepScan_FrequencyEquivalent(DELIVERY_DESC *delivery_a, DELIVERY_DESC *delivery_b);
static STATUS StepScan_AddEntry(DELIVERY_DESC* delivery);
#endif

#ifdef CORE_DVBT2_SUPPORT
static STATUS StepScan_Level1_CreateScanTable(USHORT num_of_entries, const DELIVERY_DESC *search_table);
static void StepScan_Level1_FindNextIndexToTune(void);
static void StepScan_Level1_ProcessFirstTableEntry(void);
static void StepScan_Level1_ProcessNextTableEntry(void);
static BOOLEAN StepScan_Level1_IsScanComplete(void);
static BOOLEAN StepScan_PLP_IsScanComplete(void);
static void StepScan_PLP_ResetTable(void);
static STATUS StepScan_PLP_PrepareScanTable(PLP_INFO *plp_info, DIGITAL_TUNE_TPS *tps_info);
static STATUS StepScan_Level1_NotifyStart(void);
static void StepScan_PLP_StartScan(CORE_CONNECTION *pcc);
#endif /*CORE_DVBT2_SUPPORT*/

static UBYTE *scan_table = NULL;
static MEMORY_TAG scan_table_tag = NULL;
static MEMORY_TAG scan_table_level1_tag = NULL;
static STEP_SCAN_CONFIG f_step_scan_config = {SELECT_HOME_NETWORK_SCAN_TABLES,STEP_SCAN_SELECT_TABLE_NONE,0,0,INVALID_LINKAGE_TYPE,INVALID_LINKAGE_TYPE,CONFIG_SCAN_TYPE_NONE,{NULL,0}};

#define NUM_OF_ADDITIONAL_SCAN_TABLE_SLOTS (10)
#define STEPSCAN_BIT_MASK_NIT    (0x03)
#define STEPSCAN_BIT_MASK_BAT    (0x0c)
#define STEPSCAN_BIT_MASK_SDTA   (0x30)
#define STEPSCAN_BIT_MASK_PAT    (0xc0)

#define STEPSCAN_DELIVERY_FOUND_IN_NIT (0x01)
#define STEPSCAN_DELIVERY_TRIED        (0x02)
#define STEPSCAN_DELIVERY_LOCKED       (0x04)

#define STEPSCAN_NOT_LOCKED_TIMER_DLY   (100)

#define STEPSCAN_BER_TIMER_DLY   (250)

#ifdef ENABLE_SATCR_SUPPORT
extern DISEQC_SWITCH_MODE GetDiSEqCSwitchMode(void);
#endif /* ENABLE_SATCR_SUPPORT */

static BOOLEAN StepScan_IsNULLConsumerOnRequiredFrontend(const DELIVERY_DESC* new_delivery);

#ifdef ENABLE_ONDB_SUPPORT
/*Extern declarations*/
extern STATUS ONDB_AddDeliveryDesc(TRANSPORT_REF *ts_ref,DELIVERY_DESC *delivery_desc);
#endif


/**********************************************************************************
*
*    Public function definitions
*
**********************************************************************************/

/*******************************************************************************
 *
 *  Function Name : StepScan_GetTuneReqStatus
 *  Description      :
 *
 *  Parameters     :
 *  Changes         :
 *  Returns          :  TRUE / FALSE
 *
 ******************************************************************************/
BOOLEAN StepScan_GetTuneReqStatus()
{
    return step_scan_obj.is_tune_req_sent;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_SetTuneReqStatus
 *  Description      :
 *
 *  Parameters     :is_tune_req_sent - sets TRUE or FALSE
 *  Changes         :
 *  Returns          :  NONE
 *
 ******************************************************************************/
void StepScan_SetTuneReqStatus(BOOLEAN is_tune_req_sent)
{
    step_scan_obj.is_tune_req_sent = is_tune_req_sent;
}


/*******************************************************************************
 *
 *  Function Name : StepScan_IsSearching
 *  Description      :
 *
 *  Parameters     :
 *  Changes         :
 *  Returns          :  TRUE / FALSE
 *
 ******************************************************************************/
BOOLEAN StepScan_IsSearching()
{
    BOOLEAN search_in_progress = FALSE;

    /* evaluate if we are currently searching */
    if ((step_scan_obj.state == SCAN_REGULAR_SEARCH_IN_PROGRESS) ||
        (step_scan_obj.state == SCAN_PLP_SEARCH_IN_PROGRESS) ||
        (step_scan_obj.state == SCAN_L1_SEARCH_IN_PROGRESS) ||
        (step_scan_obj.state == SCAN_PLP_SEARCH_COMPLETED))
    {
        search_in_progress = TRUE;
    }
    return search_in_progress;
}

BOOLEAN StepScan_IsSearchStarted()
{
    BOOLEAN search_started = FALSE;

    if((step_scan_obj.state >= SCAN_INIT) && (step_scan_obj.state < SCAN_STOPPED))
    {
        search_started = TRUE;
    }
    return search_started;
}

/*******************************************************************************
 *
 *  Function Name    : GetStepScan_tables_to_schedule
 *  Description      : returns tables to schedule on step scan.
 *
 *  Parameters       : None
 *  Changes          : None
 *  Returns          : ULONG: tables_to_schedule
 *
 ******************************************************************************/

ULONG GetStepScan_tables_to_schedule(void)
{
    return step_scan_obj.tables_to_schedule;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_LookupDeliveryDescriptor
 *  Description      :
 *                          check state
 *                          if SCAN_READY_TO_SEARCH then act as normal
 *                          if SCAN_SEARCH_COMPLETED then call look in the tuning table
 *
 *  Parameters     :    IN - transport_ref
 *                             OUT - delivery_desc
 *  Changes         :
 *  Returns          :
 *
 ******************************************************************************/
STATUS StepScan_LookupDeliveryDescriptor(SERVICE_REF* transport_ref, DELIVERY_DESC* delivery_desc )
{
    STATUS status = ERROR;

    switch(step_scan_obj.state)
    {
        case SCAN_STOPPED:
            /* DVB streams */
            if (TuningTable_LookupEntry(transport_ref->transport_stream_id,
                                        transport_ref->original_network_id,
                                        delivery_desc) == TRUE)
            {
                status = OK;
                break;
            }
        /* fall through */
        case SCAN_IDLE:
            /* check NIT and then NIT other if descriptor not found */
            status = GetDeliveryDescriptor(transport_ref, delivery_desc);
            break;
        default:
            status = ERROR;
            break;
    }

#ifdef LAJV_CBAND
    if (status != OK)
    {
        if(TRUE == TuningTableEx_GetDeliveryDesc(transport_ref, delivery_desc))
        {
            status = OK;
        }
    }
#endif /* LAJV_CBAND */

    return status;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_ActionAbortSearch
 *  Description      :
 *                          abort search event handler
 *
 *  Parameters     :    void payload that is not used
 *  Changes         :
 *  Returns          :  NETWORK_SEARCH_NOT_IN_PROGRESS
 *                          OK
 *
 ******************************************************************************/
STATUS StepScan_ActionAbortSearch(void *payload)
{
    STATUS status = NETWORK_SEARCH_NOT_IN_PROGRESS;

    payload = payload;  /*to Remove lint warning 715*/

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ActionAbortSearch"," IN"));

    /* if we are currently in a searching state, what about INITIALISED ? */
    if(StepScan_IsSearchStarted() == TRUE)
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ActionAbortSearch","Abort search search"));

        step_scan_obj.abortSearch = TRUE;
        /* change state to SCAN_SEARCH_COMPLETED and send event to app */
        if(StepScan_CheckSearchComplete() == SCAN_SEARCH_COMPLETED)
        {
            StepScan_StopScan();
        }
        status = OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_ActionStartSearch
 *  Description      :
 *                          event handler for the SVM_EV_STEP_SCAN_START_SEARCH event
 *
 *  Parameters     :    SVM_PL_STEP_SCAN_START_SEARCH payload
 *  Changes         :
 *  Returns          :  SEARCH_IN_PROGRESS
 *                          ERROR
 *                          OK
 *
 ******************************************************************************/
STATUS StepScan_ActionStartSearch(void *payload)
{
    SVM_PL_STEP_SCAN_START_SEARCH* start_payload = (SVM_PL_STEP_SCAN_START_SEARCH*) payload;
    STATUS status = SEARCH_IN_PROGRESS;
    DBM_PL_STEP_SCAN_TABLES_TO_SCHEDULE pl_tables = {0};
    ULONG tables_to_schedule_backup = HOME_NETWORK_SCAN_NO_TABLES;
    XCONNECTION ref_xconn = XCONNECTION_INVALID;
    DBM_PL_STEP_SCAN_STATE_CHANGED   pl_step_scan = {FALSE};
#ifdef ENABLE_SATCR_SUPPORT
    SATCR_PL_STEP_SCAN_STATE_CHANGED   pl_satcr_step_scan = {FALSE};
#endif /* ENABLE_SATCR_SUPPORT */
    USHORT indx;
    ULONG ret_ev;
    DBM_PL_SYNC_RETURN dbm_returned_payload; /* CQ 872249 Returned payload is filled up by DBM return event */
    DBM_PL_STEP_SCAN_REMOVE_NIT pl_remove_nit;
    CORE_CONNECTION *pcc = NULL;
    HARDWARE_STATE transport_stream_state = HS_STARTUP;
    DBM_PL_STEP_SCAN_UPDATE_NW_TYPE pl_nw_type = {FALSE};

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ActionStartSearch","stepscan started num_entries=%d", start_payload->num_entries));
    if((step_scan_obj.state == SCAN_IDLE) ||(step_scan_obj.state == SCAN_STOPPED))
    {
        /* CQ 1738975: Moved this to down */
        /* Reset the TS and networ ID for null connection */
        null_ts_id = 0;
        null_network_id = 0;
        /*null consumer is not created during scan start so resetting this variable*/
#ifdef HOME_NETWORK_SCAN
        num_of_ts_id_registered = 0;
#ifdef HOME_TS_MON_ENHANCEMENT
        SetHomeTSMonitoringStatus(FALSE);
#endif /* HOME_TS_MON_ENHANCEMENT */
#endif
        /* initialise step scan */
        StepScan_Init();
        TuningTable_DestroyTable();

        /* Inform Database Manager about the stepscan state */
        pl_step_scan.step_scan_running  = TRUE;

        status = OSQEasyPost(&pl_step_scan,
                            sizeof(DBM_PL_STEP_SCAN_STATE_CHANGED),
                            DBM_EV_QUEUE,
                            SVM_TASK,
                            DBM_TASK,
                            DBM_EV_STEP_SCAN_STATE_CHANGED);

        /* Inform Database Manager about the stepscan nw type */
        pl_nw_type.is_home_nw_scan = f_step_scan_config.is_home_nw_scan;
        status = OSQEasyPost(&pl_nw_type,
                            sizeof(DBM_PL_STEP_SCAN_UPDATE_NW_TYPE),
                            DBM_EV_QUEUE,
                            SVM_TASK,
                            DBM_TASK,
                            DBM_EV_STEP_SCAN_UPDATE_NW_TYPE);

        /*If IP Client software image download in progress, notify to stop download as NULL consumer will be used for step scan*/
#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) && defined(COMMON_XCONNECTION_ENHANCEMENT)
        SVM_IpcSwDld_ConnectionUpdate((XCONNECTION)STARTUP_XCONNECTION, NULL_UPDATED, UPDATE_REASON_STEPSCAN_STARTED);
#endif

        /* CQ773482 */
        /*CQ 871865: STB hang in MFN scan screen through menu when signal feed is removed*/
        /*CQ984251: Network ID is read from nit actual table instead of from the list of network ID
        set by engine*/
        /*Remove the NIT only if has been scheduled during scanning*/
        if(step_scan_obj.tables_to_schedule & HOME_NETWORK_SCAN_NIT)
        {
            pl_remove_nit.network_id = ExtractNetworkIdFromNitTable();

            status = OSQEasyPostSync(&pl_remove_nit,
                                                        sizeof(DBM_PL_STEP_SCAN_REMOVE_NIT),
                                                        DBM_EV_QUEUE,
                                                        SVM_TASK,
                                                        DBM_TASK,
                                                        DBM_EV_STEP_SCAN_REMOVE_NIT,
                                                        &ret_ev,
                                                        &dbm_returned_payload,
                                                        sizeof(dbm_returned_payload));
        }

#ifdef ENABLE_SATCR_SUPPORT
        if ((SWITCH_MODE_SATCR == GetDiSEqCSwitchMode())
            || (SWITCH_MODE_EN50607 == GetDiSEqCSwitchMode()))
        {
            /* Inform SATCR Task about the stepscan state */
            pl_satcr_step_scan.step_scan_running  = TRUE;

            status = OSQEasyPost(&pl_satcr_step_scan,
                                                sizeof(SATCR_PL_STEP_SCAN_STATE_CHANGED),
                                                SATCR_EV_QUEUE,
                                                SVM_TASK,
                                                SATCR_TASK,
                                                SATCR_EV_STEP_SCAN_STATE_CHANGED);
        }
#endif /* ENABLE_SATCR_SUPPORT */


        if (0 == null_consumer_descriptor.tag)  /*CQ1117324: If the ApiManualTune() is not called before StepScan_Init()*/
        {
            /*copy the first entry of the DELIVERY DESC to null_consumer_descriptor
            so that NULL Xconn gets a valid Tuning parameters and hence NULL xconn will remain Alive*/
            null_consumer_descriptor = start_payload->search_table[0];

            null_consumer_descriptor.tag = ConvertApiDelTagToCoreTag(null_consumer_descriptor.tag);

            null_consumer_backup.is_valid = FALSE;

#ifdef ENABLE_MEDIA_GATEWAY
            /*In case of home network search on boot-up update HNSM */
            SendSystemStatusInfoUpdate(HNSM_SI_NO_TABLE_ID_MASK);
#endif
        }
        else
        {
            /* CQ 1738975: In case of thirdparty scanning with common xconn enhancement, we are not destorying the null consumer. As a result, NULL consumer will be tuned to
                       Third party TS and SI updates will not happen. Hence always take the back-up of null consumer */
            memset(&null_consumer_backup,0,sizeof(NULL_DELIVERY_INFO_BACKUP));

            null_consumer_backup.is_valid = TRUE;
            memcpy((void *)&null_consumer_backup.null_consumer_descriptor_backup,(void *)&null_consumer_descriptor, sizeof(DELIVERY_DESC));

            /*Incase of Hybrid boxes it may be required to do scanning using both the frontends
             we need to check null consumer is in the required frontend or not. If its not
             there we need to get the null consumer to the required frontend and then once
             scaning is over we need to take it back to the orginal frontend*/
            if((FALSE == StepScan_IsNULLConsumerOnRequiredFrontend(start_payload->search_table)) || (IP_DELIVERY_TAG == start_payload->search_table[0].tag))
            {
                /*                Destroy now to be recreated latter in new frontend             */
                XCDestroyNullConsumer();
                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ActionStartSearch",
                                                          "NULL consumer on different frontend destroying the same"));
                 /*CQ 1483518 => Assigning the first search descriptor to null consumer. Witout this the Null consumer descriptor values
                            in this scenario are all 0 which is invalid*/
                null_consumer_descriptor = start_payload->search_table[0];
                /*                Assign new value            */
                null_consumer_descriptor.tag = ConvertApiDelTagToCoreTag(start_payload->search_table->tag);
            }
        }

        /* CQ768978: to configure list of tables to be scheduled, from engine during stepscan */
        pl_tables.tables_to_schedule = step_scan_obj.tables_to_schedule;

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ActionStartSearch","pl_tables.tables_to_schedule: 0x%X",
                      pl_tables.tables_to_schedule));

        status = OSQEasyPost(&pl_tables,
                            sizeof(DBM_PL_STEP_SCAN_TABLES_TO_SCHEDULE),
                            DBM_EV_QUEUE,
                            SVM_TASK,
                            DBM_TASK,
                            DBM_EV_STEP_SCAN_TABLES_TO_SCHEDULE);
        /*Intentionally overriden the global to none inorder to not to schedule any tables during null creation*/
        if(step_scan_obj.tables_to_schedule)
        {
            tables_to_schedule_backup = step_scan_obj.tables_to_schedule;
            step_scan_obj.tables_to_schedule = HOME_NETWORK_SCAN_NO_TABLES;
        }
        /*Check for null consumer before doing scan*/
        XCCheckNullConsumer(&ref_xconn);
        StepScan_SetTuneReqStatus(TRUE);
        /*restore the global with the required tables to schedule after null creation*/
        if(tables_to_schedule_backup)
        {
            step_scan_obj.tables_to_schedule = tables_to_schedule_backup;
        }
        if((StepScan_IsConfigScanDvbT2() == TRUE) &&
            (IsTuneRequestDvbT2Level1(&start_payload->search_table[0]) == TRUE))
        {
            status = StepScan_Level1_StartScan(start_payload);
        }
        else
        {
            if(StepScan_CreateScanTable(start_payload->num_entries, start_payload->search_table) == OK)
            {
                for(indx=0; indx<start_payload->num_entries; indx++)
                {
                    step_scan_obj.searchTable[indx].delivery.tag = ConvertApiDelTagToCoreTag(step_scan_obj.searchTable[indx].delivery.tag);
                }
            }
            step_scan_obj.numEntries = start_payload->num_entries;
            step_scan_obj.currentTableIndex = 0; /* as a precaution */
            step_scan_obj.xconnection = start_payload->xconnection;

            (void)XCGetCoreConnection(step_scan_obj.xconnection, &pcc);
            /* Setting below tune type is required for DVBT2 MFN scan */
            if(StepScan_IsConfigScanDvbT2() == TRUE)
            {
                if(pcc != NULL)
                {
                    SetDigitalTuneType(pcc, DIGITAL_TUNE_ALL);
                }
            }

            status = OSQEasyPost(NULL,
                                             0,
                                             APP_EV_QUEUE,
                                             SVM_TASK,
                                             APP_TASK,
                                             EV_NETWORK_SEARCH_MODE_START);
            /*If null is already created and not in awaiting lock state then only process first table entry
            else wait for the signal lock status of null creation and process first table entry in lock or unlock notification.*/
            if(pcc != NULL)
            {
               EnquireCurrentHardwareControlState(pcc, &transport_stream_state);
               if (HS_AWAITING_SIGNAL_LOCK != transport_stream_state)
               {
                    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ActionStartSearch",
                                            "StepScan_ProcessFirstTableEntry"));
                    step_scan_obj.state = SCAN_REGULAR_SEARCH_IN_PROGRESS;
                    StepScan_ProcessFirstTableEntry();
                }
                /*If null is created on required front end just before scan init and if it is not yet locked then
                we need to move scan hardware state to awaiting lock*/
                else
                {
                    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ActionStartSearch",
                                            "HS_AWAITING_SIGNAL_LOCK for NULL"));
                    Stepscan_SetHardwareState(HS_AWAITING_SIGNAL_LOCK);
                }
            }
        }
        status = OK;
    }
#ifdef BOOTUP_PROFILING_ENABLED
         BOOTUP_DBG((INS_FILE_LINE, "StepScan_ActionStartSearch","Stepscan start "));
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_FrontEndLocked
 *  Description      :
 *                          front end locked event handler
 *                          Called when Hardware Control receives HDI_EV_*_LOCKED
 *                          post DBM_EV_NEW_TS_STATUS (TRANSPORT_STREAM_ACTIVE)
 *                          to get new NIT etc..
 *
 *  Parameters     :    IN - descriptor - from HDI lock
 *  Changes         :
 *  Returns          :
 *
 ******************************************************************************/
void StepScan_FrontEndLocked(DELIVERY_DESC* descriptor, void* payload)
{
    DBM_PL_NEW_TS_STATUS new_ts_status;
    STATUS status = OK;
    XCONN_HANDLE_STATUS xc_handle_status = XC_HANDLE_OK;
    XCONNECTION_HANDLE req_xc_handle = XCONNECTION_HANDLE_ILLEGAL;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "StepScan_FrontEndLocked", "Got Locked for current index[%d] is_tune_req_sent[%d]",
                                step_scan_obj.currentTableIndex, StepScan_GetTuneReqStatus()));

    if ((TRUE == StepScan_IsSearchStarted()) && (TRUE == StepScan_GetTuneReqStatus()) && (NULL != payload))
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_FrontEndLocked","front end locked for index[%u] HW_State=%d scan_state=%d",
                                                                                    step_scan_obj.currentTableIndex, Stepscan_GetHardwareState(), step_scan_obj.state));

            req_xc_handle = ((HDI_PL_SAT_FRONT_END_LOCKED_XT *)payload)->xconn_handle;
            xc_handle_status = XCCompareXconnHandle(step_scan_obj.xconnection, req_xc_handle);

            if(XC_HANDLE_MISMATCH == xc_handle_status)
            {
                /*Retry tuning to same index again if hardware state is awaiting lock*/
                if(HS_AWAITING_SIGNAL_LOCK == Stepscan_GetHardwareState())
                {
                    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StepScan_FrontEndLocked",
                                    "HS_AWAITING_SIGNAL_LOCK hence retry for tune to same index[%d] again",
                                     step_scan_obj.currentTableIndex));
                    /*As we are retry tuning  to the same index, set the delivaries as same so that new handle wont be generated*/
                    (void)StepScan_ProcessTunetoTransportStream(TRUE);
                    /*wait for the new lock status*/
                }
                /*exit the current API.*/
                status = NOT_OK;
            }
        }

        if(OK == status)
        {
            /*still we didnt send request for even first index. we came here because of null consumer creation in start search*/
            if((HS_AWAITING_SIGNAL_LOCK == Stepscan_GetHardwareState()) && (SCAN_INIT == step_scan_obj.state))
            {
                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_FrontEndLocked","Null is locked hence StepScan_ProcessFirstTableEntry"));
                Stepscan_SetHardwareState(HS_SIGNAL_LOCKED);
                step_scan_obj.state = SCAN_REGULAR_SEARCH_IN_PROGRESS;
                StepScan_ProcessFirstTableEntry();
            }
            else
            {
                if((StepScan_IsConfigScanDvbT2() == TRUE) && (StepScan_GetProgressType() == PROGRESS_TYPE_LEVEL1))
                {
                    (void)StepScan_Level1_FrontEndLocked(payload);
                }
                else
                {
                    if(HS_SIGNAL_NOT_LOCKED == Stepscan_GetHardwareState())
                    {
                        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                        "StepScan_FrontEndLocked","Already not locked and getting locked for same entry hence start timer for index[%u]", step_scan_obj.currentTableIndex));
                        /*In case unlock to lock, already we would have initiated tune to next index.
                        In case if it is lock - unlock then timer is started in unlock and if we receive lock before the timer expires then change the state to locked*/
                        Stepscan_SetHardwareState(HS_SIGNAL_LOCKED);
                    }
                    else if(HS_AWAITING_SIGNAL_LOCK == Stepscan_GetHardwareState())
                    {
                        Stepscan_SetHardwareState(HS_SIGNAL_LOCKED);
                        /* store the descriptor for use later in StepScan_UpdateTuningTable()*/
                        step_scan_obj.tempDelDesc = *descriptor;
                        new_ts_status.ts_status = TRANSPORT_STREAM_ACTIVE;
                        new_ts_status.xconnection = step_scan_obj.xconnection;
                        /*Start Timer for reliable BER value if app requests for Signal Strength and Quality*/
                        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                        "StepScan_FrontEndLocked","Got locked for index[%u] and is_signal_monitor_req[%d] by APP", step_scan_obj.currentTableIndex, step_scan_obj.is_signal_monitor_req));
                        if(step_scan_obj.is_signal_monitor_req == TRUE)
                        {
                            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                            "StepScan_FrontEndLocked","start BER Timer for index[%u] ", step_scan_obj.currentTableIndex));
                            status = Stepscan_ActionStartTimer(STEPSCAN_BER_TIMER_DLY, SCAN_START_TIMER_BER_STABILITY);
                        }
                        if(OK == status)
                        {
                            if(HOME_NETWORK_SCAN_NO_TABLES == step_scan_obj.tables_to_schedule)
                            {
                                if(FALSE == step_scan_obj.is_ber_timer_started)
                                {
                                    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                                    "StepScan_FrontEndLocked","Got locked for index[%u] So call SendAppTSInfo and StepScan_ProcessNextTableEntry", step_scan_obj.currentTableIndex));
                                    (void)SendAppNewDeliveryDescriptor(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery),DEFAULT_TS_ID, DEFAULT_NW_ID);
                                    (void)SendAppTSInfo(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery));
                                    (void)StepScan_TuneToNextIndex(NULL);
                                }
                                else
                                {
                                    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                                    "StepScan_FrontEndLocked","BER Timer Started for index[%u] and wait for BER timer[%d] to expire ", step_scan_obj.currentTableIndex, STEPSCAN_BER_TIMER_DLY));
                                }
                            }
                            /* if post is not not OK then we won't get the NIT / TS Ref events so process next entry */
                            else if (OSQEasyPost(&new_ts_status, sizeof(DBM_PL_NEW_TS_STATUS), DBM_EV_QUEUE, SVM_TASK, DBM_TASK,
                                        DBM_EV_NEW_TS_STATUS) != OK)
                            {
                                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                                "StepScan_FrontEndLocked","Post DBM_EV_NEW_TS_STATUS FAILED!!! for index[%u] So call SendAppTSInfo and StepScan_ProcessNextTableEntry", step_scan_obj.currentTableIndex));
                                /*Clear the BER Timer*/
                                Stepscan_ClearTimer();
                                (void)SendAppTSInfo(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery));
                                (void)StepScan_TuneToNextIndex(NULL);
                            }
                            /* CQ902200 - Send the notification to application only for the scan which does not schedule any tables. */

                            /* now wait for DB events - NIT and TS Ref */
#ifdef ENABLE_SARFT_SUPPORT
                            if(!(step_scan_obj.tables_to_schedule & HOME_NETWORK_SCAN_SDTA))
                            {
                                SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_FrontEndLocked","Posting EV_NETWORK_SEARCH_MODE_TS_FOUND_EX to APPLN"));
                                (void)SendAppNewDeliveryDescriptor(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery),DEFAULT_TS_ID, DEFAULT_NW_ID);
                            }
#endif /* ENABLE_SARFT_SUPPORT */
                        }
                    }
                }
            }
        }
}


/*******************************************************************************
 *
 *  Function Name : StepScan_FrontEndNotLocked
 *  Description      :
 *                          front end NOT locked event handler
 *                          Called when Hardware Control receives HDI_EV_*_NOT_LOCKED
 *
 *  Parameters     :
 *  Changes         :
 *  Returns          :
 *
 ******************************************************************************/
void StepScan_FrontEndNotLocked(void* payload)
{
    STATUS status = OK;
    XCONN_HANDLE_STATUS xc_handle_status = XC_HANDLE_OK;
    XCONNECTION_HANDLE req_xc_handle = XCONNECTION_HANDLE_ILLEGAL;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "StepScan_FrontEndNotLocked", "Got Unlocked for current index[%d] is_tune_req_sent[%d]",
                                step_scan_obj.currentTableIndex, StepScan_GetTuneReqStatus()));

    if ((TRUE == StepScan_IsSearchStarted()) && (TRUE == StepScan_GetTuneReqStatus()) && (NULL != payload))
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "StepScan_FrontEndNotLocked","front end locked for index[%u] HW_State=%d scan_state=%d",
                        step_scan_obj.currentTableIndex, Stepscan_GetHardwareState(), step_scan_obj.state));

        req_xc_handle = ((HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT *)payload)->xconn_handle;
        xc_handle_status = XCCompareXconnHandle(step_scan_obj.xconnection, req_xc_handle);

        if(XC_HANDLE_MISMATCH == xc_handle_status)
        {
            /*Retry tuning to same index again if hardware state is awaiting lock*/
            if(HS_AWAITING_SIGNAL_LOCK == Stepscan_GetHardwareState())
            {
                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StepScan_FrontEndNotLocked",
                                "HS_AWAITING_SIGNAL_LOCK hence retry for tune to same index[%d] again",
                                 step_scan_obj.currentTableIndex));
                /*As we are retry tuning  to the same index, set the delivaries as same so that new handle wont be generated*/
                (void)StepScan_ProcessTunetoTransportStream(TRUE);
                /*wait for the new lock status*/
            }
            /*exit the current API.*/
            status = NOT_OK;
        }

        if(OK == status)
        {
            /*still we didnt send request for even first index. we came here because of null consumer creation in start search*/
            if((HS_AWAITING_SIGNAL_LOCK == Stepscan_GetHardwareState()) && (SCAN_INIT == step_scan_obj.state))
            {
                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_FrontEndNotLocked","Null is not locked hence StepScan_ProcessFirstTableEntry"));
                Stepscan_SetHardwareState(HS_SIGNAL_NOT_LOCKED);
                step_scan_obj.state = SCAN_REGULAR_SEARCH_IN_PROGRESS;
                StepScan_ProcessFirstTableEntry();
            }
            else
            {
                if((StepScan_IsConfigScanDvbT2() == TRUE) && (StepScan_GetProgressType() == PROGRESS_TYPE_LEVEL1))
                {
                    (void)StepScan_Level1_FrontEndNotLocked(payload);
                }
                else
                {
                    /* CQ902200 - If previous hardware state is locked, it indicates an unstable lock condition
                    * of the TP. So, set timer to wait for two seconds to confirm if its a proper signal loss.*/
                    if((HS_SIGNAL_LOCKED == Stepscan_GetHardwareState()) && (step_scan_obj.retry_count))
                    {
                        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                        "StepScan_FrontEndNotLocked","Already locked and getting unlocked for same entry hence start timer for index[%u]", step_scan_obj.currentTableIndex));
                        Stepscan_SetHardwareState(HS_SIGNAL_NOT_LOCKED);
                        /*Clear the BER Timer*/
                        Stepscan_ClearTimer();
                        /*Start New Timer for Signal Stability*/
                        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                        "StepScan_FrontEndNotLocked","Stability timer started for index[%u] ", step_scan_obj.currentTableIndex));
                        (void)Stepscan_ActionStartTimer(STEPSCAN_NOT_LOCKED_TIMER_DLY, SCAN_START_TIMER_SIGNAL_FLUCTUATION);
                    }
                    /* CQ966435: Increment index only if TP is in initial hardware state or three times retry is done. */
                    else if((HS_AWAITING_SIGNAL_LOCK == Stepscan_GetHardwareState()) || (!(step_scan_obj.retry_count)))
                    {
                        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                        "StepScan_FrontEndNotLocked","SendAppTSInfo and post SVM_EV_STEP_SCAN_TUNE_NEXT_INDEX for index[%u]", step_scan_obj.currentTableIndex));
                        Stepscan_SetHardwareState(HS_SIGNAL_NOT_LOCKED);
                        (void)SendAppTSInfo(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery));
                        status = OSQEasyPost(NULL,
                                                0,
                                                SVM_EV_QUEUE,
                                                SVM_TASK,
                                                SVM_TASK,
                                                SVM_EV_STEP_SCAN_TUNE_NEXT_INDEX);
                        if(OK != status)
                        {
                            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                            "StepScan_FrontEndNotLocked","SVM_EV_STEP_SCAN_TUNE_NEXT_INDEX event post FAILED!!!for index[%u]", step_scan_obj.currentTableIndex));
                        }
                    }
                }
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : Stepscan_ActionStartTimer
 *  Description   : Start Timer on Signal fluctuation
 *
 *  Parameters    : None
 *  Returns       : OK on Timer success else NOT_OK
 *
 ******************************************************************************/
STATUS Stepscan_ActionStartTimer(USHORT delay, STEP_SCAN_START_TIMER_REASON reason)
{
    STATUS    status = NOT_OK;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Stepscan_ActionStartTimer","entered"));
    if(SCAN_START_TIMER_BER_STABILITY == reason)
    {
        step_scan_obj.is_ber_timer_started = TRUE;
    }
    status = TimerSetTimerEx(&step_scan_obj.timer_id,
                            delay,
                            SVM_EV_QUEUE,
                            SVM_TASK,
                            OSGetTaskID(),
                            SVM_EV_STEP_SCAN_TIMER_EXPIRED);

    if (OK != status)
    {
        step_scan_obj.is_ber_timer_started = FALSE;
        step_scan_obj.timer_id = INVALID_TIMER_ID;
        SCAN_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"Stepscan_ActionStartTimer",
                                                        "TimerSetTimerEx FAILED ret stat %u",status));
        (void)SendAppTSInfo(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery));
        (void)StepScan_TuneToNextIndex(NULL);
    }
    else
    {
        step_scan_obj.retry_count--;
    }
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Stepscan_ActionStartTimer","status %d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name   : StepScan_ActionTimerExpired
 *  Description     : Front end NOT locked for more than 2 seconds for a TP is
 *                    an indication of signal unavailable.
 *                    So, proceed to next entry. CQ902200.
 *
 *  Parameters     : payload
 *  Returns        : OK, NOT_OK
 *
 ******************************************************************************/
STATUS StepScan_ActionTimerExpired(void *payload)
{
    STATUS    status = NOT_OK;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ActionTimerExpired","entered"));
    payload = payload;  /*to Remove lint warning 715*/

    step_scan_obj.timer_id = INVALID_TIMER_ID;
    if (TRUE == StepScan_IsSearching())
    {
        if(TRUE == step_scan_obj.is_ber_timer_started)
        {
            step_scan_obj.is_ber_timer_started = FALSE;
        }

        /*Stability timer is expired and we didn't locke notification within that time hence proceed for new entry */
        if(Stepscan_CheckToProceedNextEntry())
        {
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ActionTimerExpired","process next table entry"));
            if(HS_SIGNAL_LOCKED == Stepscan_GetHardwareState())
            {
                (void)SendAppNewDeliveryDescriptor(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery),DEFAULT_TS_ID, DEFAULT_NW_ID);
            }
            (void)SendAppTSInfo(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery));
            (void)StepScan_TuneToNextIndex(NULL);
            status = OK;
        }
    }

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ActionTimerExpired","status %d", status));
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : StepScan_TuneToNextIndex
 *  Description      :
 *                          event handler for the SVM_EV_STEP_SCAN_TUNE_NEXT_INDEX event
 *
 *  Parameters     :    void payload that is not used
 *  Changes         :
 *  Returns          :  OK
 *
 ******************************************************************************/
STATUS StepScan_TuneToNextIndex(void *payload)
{
    payload = payload;  /*to Remove lint warning 715*/

    StepScan_FindNextIndexToTune();
    StepScan_ProcessNextTableEntry();

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : Stepscan_CheckToProceedNextEntry
 *  Description   : Depending on the flag, check if the next entry can be tried
 *                  for scan
 *
 *  Parameters    : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN Stepscan_CheckToProceedNextEntry(void)
{
    UBYTE wait_for_table_complete = 0;
    BOOLEAN ret_value = TRUE;

    if(step_scan_obj.tables_to_schedule & HOME_NETWORK_SCAN_BAT)
    {
        if(!(step_scan_obj.proceed_stepscan & STEPSCAN_BIT_MASK_BAT))
        {
                wait_for_table_complete |= STEPSCAN_BIT_MASK_BAT;
        }
    }
    if(step_scan_obj.tables_to_schedule & HOME_NETWORK_SCAN_NIT)
    {
        if(!(step_scan_obj.proceed_stepscan & STEPSCAN_BIT_MASK_NIT))
        {
                wait_for_table_complete |= STEPSCAN_BIT_MASK_NIT;
        }
    }
    if((step_scan_obj.tables_to_schedule & HOME_NETWORK_SCAN_SDTA))
    {
        if(!(step_scan_obj.proceed_stepscan & STEPSCAN_BIT_MASK_SDTA))
        {
                wait_for_table_complete |= STEPSCAN_BIT_MASK_SDTA;
        }
    }
    if((step_scan_obj.tables_to_schedule & HOME_NETWORK_SCAN_PAT))
    {
        if(!(step_scan_obj.proceed_stepscan & STEPSCAN_BIT_MASK_PAT))
        {
                wait_for_table_complete |= STEPSCAN_BIT_MASK_PAT;
        }
    }

    /* Non-zero indicates that CORE is waiting for table to be acquired,
     * before proceeding to next Stepscan entry
     */
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Stepscan_CheckToProceedNextEntry",
                "tables_to_schedule: 0x%X proceed_step_scan:0x%X wait_for_table_complete: 0x%X",
                step_scan_obj.tables_to_schedule, step_scan_obj.proceed_stepscan , wait_for_table_complete));
    if((wait_for_table_complete) || (TRUE == step_scan_obj.is_ber_timer_started))
    {
        ret_value = FALSE;
    }
    return ret_value;
}

/*******************************************************************************
 *
 *  Function Name : Stepscan_GetScheduledTableAcquiredList
 *  Description   : Depending on the flag, check if the any of the scheduled table
 *                  for scan is acquired or not
 *
 *  Parameters    : tables acquired mask
 *  Returns       : None
 *
 ******************************************************************************/
void Stepscan_GetScheduledTableAcquiredList(UBYTE *tables_acquired)
{
    *tables_acquired  = 0;

    if(step_scan_obj.tables_to_schedule & HOME_NETWORK_SCAN_BAT)
    {
        if((step_scan_obj.proceed_stepscan & STEPSCAN_BIT_MASK_BAT) && (step_scan_obj.batAcquired))
        {
            *tables_acquired |= STEPSCAN_BIT_MASK_BAT;
        }
    }
    if(step_scan_obj.tables_to_schedule & HOME_NETWORK_SCAN_NIT)
    {
        if((step_scan_obj.proceed_stepscan & STEPSCAN_BIT_MASK_NIT) && (step_scan_obj.nitAquired))
        {
            *tables_acquired |= STEPSCAN_BIT_MASK_NIT;
        }
    }
    if((step_scan_obj.tables_to_schedule & HOME_NETWORK_SCAN_SDTA))
    {
        if((step_scan_obj.proceed_stepscan & STEPSCAN_BIT_MASK_SDTA))
        {
            /*as of now there is no flag set to check whether table is acquired or time out
            add the flag based on the requirement*/
            *tables_acquired |= STEPSCAN_BIT_MASK_SDTA;
        }
    }
    if((step_scan_obj.tables_to_schedule & HOME_NETWORK_SCAN_PAT))
    {
        if((step_scan_obj.proceed_stepscan & STEPSCAN_BIT_MASK_PAT) && (step_scan_obj.patAcquired))
        {
            *tables_acquired |= STEPSCAN_BIT_MASK_PAT;
        }
    }
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Stepscan_GetScheduledTableAcquiredList",
                "tables_to_schedule: 0x%X proceed_step_scan:0x%X table_acquired: 0x%X",
                step_scan_obj.tables_to_schedule, step_scan_obj.proceed_stepscan , *tables_acquired));

}

/*******************************************************************************
 *
 *  Function Name : Stepscan_CompareDeliveryDescriptor
 *  Description   : Compare given two delivary descriptors
 *
 *  Parameters    : desc_1 and desc_2
 *  Returns       : TRUE if both descriptors matched else FALSE
 *
 ******************************************************************************/
BOOLEAN Stepscan_CompareDeliveryDescriptor(_in_ DELIVERY_DESC *desc_1, _in_ DELIVERY_DESC *desc_2)
{
    BOOLEAN is_del_desc_matched = FALSE;
    SATELLITE_DELIVERY *sat_1, *sat_2;

    if ((NULL != desc_1) && (NULL != desc_2))
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Stepscan_CompareDeliveryDescriptor",
                                                                                                "desc_1->tag %d desc_2->tag %d" ,
                                                                                                desc_1->tag, desc_2->tag));
        if((desc_1->tag == desc_2->tag))
        {
            switch (desc_1->tag)
            {
                case DT_SAT_DELIVERY_SYSTEM:
                sat_1 = &(desc_1->network.satellite);
                sat_2 = &(desc_2->network.satellite);
                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Stepscan_CompareDeliveryDescriptor",
                        "sat_1: FEC_inner %d frequency %lu modulation %d orbital_position %d polarisation %d symbol_rate %lu west_east_flag %d" ,
                        sat_1->FEC_inner, sat_1->frequency , sat_1->modulation, sat_1->orbital_position, sat_1->polarisation, sat_1->symbol_rate, sat_1->west_east_flag));

                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Stepscan_CompareDeliveryDescriptor",
                        "sat_2: FEC_inner %d frequency %lu modulation %d orbital_position %d polarisation %d symbol_rate %lu west_east_flag %d" ,
                        sat_2->FEC_inner, sat_2->frequency , sat_2->modulation, sat_2->orbital_position, sat_2->polarisation, sat_2->symbol_rate, sat_2->west_east_flag));

                if((sat_1->frequency == sat_2->frequency) &&
                (sat_1->modulation == sat_2->modulation) &&
                (sat_1->symbol_rate == sat_2->symbol_rate))
                {
                    if(((DVB_FEC_INNER_AUTO != sat_1->FEC_inner) && (DVB_FEC_INNER_NONE != sat_1->FEC_inner) &&
                    (DVB_FEC_INNER_AUTO != sat_2->FEC_inner) && (DVB_FEC_INNER_NONE != sat_2->FEC_inner) &&
                    (sat_1->FEC_inner == sat_2->FEC_inner)) ||
                    ((DVB_FEC_INNER_AUTO == sat_1->FEC_inner) || (DVB_FEC_INNER_NONE == sat_1->FEC_inner) ||
                    (DVB_FEC_INNER_AUTO == sat_2->FEC_inner) || (DVB_FEC_INNER_NONE == sat_2->FEC_inner)))
                    {
                        is_del_desc_matched = TRUE;
                    }
                }
                break;

                default:
                break;
            }
        }
    }
    else
    {
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Stepscan_CompareDeliveryDescriptor",
                                                                                                        "either of the desc is null"));
    }
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Stepscan_CompareDeliveryDescriptor",
                "is_del_desc_matched %d" , is_del_desc_matched));
    return is_del_desc_matched;
}

#ifdef HOME_NETWORK_SCAN
/*******************************************************************************
 *
 *  Function Name : StepScan_AddTransportStream
 *  Description      :
 *                           called when a transport ref event has been received
 *                           add transport stream to tuning table!
 *                           Also used as a timeout handler if ts_ref->valid = FALSE
 *
 *  Parameters     : IN - ts_ref
 *  Changes         :
 *  Returns          :
 *
 ******************************************************************************/
void StepScan_AddTransportStream(TRANSPORT_REF* ts_ref)
{
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_AddTransportStream","entry"));

    step_scan_obj.proceed_stepscan |= STEPSCAN_BIT_MASK_SDTA;

    if (ts_ref->valid == TRUE)
    {
        if ((step_scan_obj.state == SCAN_REGULAR_SEARCH_IN_PROGRESS) ||
        (step_scan_obj.state == SCAN_PLP_SEARCH_IN_PROGRESS))
        {
            /* event received flag - set per seach table entry that we try */
            step_scan_obj.tsRefAquired = TRUE;
            step_scan_obj.tempTsRefNetId = ts_ref->original_network_id;
            step_scan_obj.tempTsRefTsId = ts_ref->transport_stream_id;
        }
    }
    else  /* if valid == FALSE and ts ref event has timed out */
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_AddTransportStream",
            "SDTA timedout, proceed_stepscan=0x%x",
            step_scan_obj.proceed_stepscan));

        if(Stepscan_CheckToProceedNextEntry())
        {
            /* try next entry */
            (void)StepScan_TuneToNextIndex(NULL);
        }
    }

}

/*******************************************************************************
 *
 *  Function Name : StepScan_ProcessNit
 *  Description   : will get called when a new Nit event arrives in the service monitor
 *                  This version is implemented only for projects HOME_NETWORK_SCAN
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void StepScan_ProcessNit(void)
{
    if ((step_scan_obj.state == SCAN_REGULAR_SEARCH_IN_PROGRESS) ||
        (step_scan_obj.state == SCAN_PLP_SEARCH_IN_PROGRESS))
    {
        if((HS_SIGNAL_LOCKED == Stepscan_GetHardwareState()) && (TRUE == Stepscan_IsNitScheduled()))
        {
            step_scan_obj.nitAquired = TRUE;

            StepScan_SearchForHomeTransportStream();
            StepScan_SearchAndAddEntriesFromNIT();

            step_scan_obj.proceed_stepscan |= STEPSCAN_BIT_MASK_NIT;
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessNit",
                "NIT acquired, proceed_stepscan=0x%x", step_scan_obj.proceed_stepscan));
            if(Stepscan_CheckToProceedNextEntry())
            {
                /* try next entry */
                (void)StepScan_TuneToNextIndex(NULL);
            }
        }
    } /* end if state = SCAN_SEARCHING*/
}

#else
/*******************************************************************************
 *
 *  Function Name : StepScan_AddTransportStream
 *  Description      :
 *                           called when a transport ref event has been received
 *                           add transport stream to tuning table!
 *                           Also used as a timeout handler if ts_ref->valid = FALSE
 *
 *  Parameters     : IN - ts_ref
 *  Changes         :
 *  Returns          :
 *
 ******************************************************************************/
void StepScan_AddTransportStream(TRANSPORT_REF* ts_ref)
{
    step_scan_obj.proceed_stepscan |= STEPSCAN_BIT_MASK_SDTA;
    if (ts_ref->valid == TRUE)
    {
        if ((step_scan_obj.state == SCAN_REGULAR_SEARCH_IN_PROGRESS) ||
        (step_scan_obj.state == SCAN_PLP_SEARCH_IN_PROGRESS))
        {
            /* event received flag - set per seach table entry that we try */
            step_scan_obj.tsRefAquired = TRUE;

            /* if we need to wait for the NIT for this entry - store the TS and Net ID's */
            if ((step_scan_obj.totalTSfromNIT == 0) && (step_scan_obj.nitAquired == FALSE))
            {
                step_scan_obj.tempTsRefNetId = ts_ref->original_network_id;
                step_scan_obj.tempTsRefTsId = ts_ref->transport_stream_id;
                /* return and wait for the NIT event */
            }
            else
            {
                /* if we have processed the NIT */
                if ((step_scan_obj.totalTSfromNIT > 0) && (step_scan_obj.nitAquired == TRUE))
                {
                    StepScan_UpdateTuningTable(ts_ref->original_network_id, ts_ref->transport_stream_id);
                }
            }
        }
    }
    else  /* if valid == FALSE and ts ref event has timed out */
    {
        if(Stepscan_CheckToProceedNextEntry())
        {
            /* try next entry */
            (void)StepScan_TuneToNextIndex(NULL);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : StepScan_ProcessNit
 *  Description   : will get called when a new Nit event arrives in the service monitor
 *                          SPACE and LAJV use StepScan_ProcessSDT instead
 *  Parameters     :
 *  Changes         :
 *  Returns          :
 *
 ******************************************************************************/
void StepScan_ProcessNit()
{
    USHORT counter;
    TRANSPORT_REF ts_ref;
    STATUS status = ERROR;

    if ((step_scan_obj.state == SCAN_REGULAR_SEARCH_IN_PROGRESS) ||
    	(step_scan_obj.state == SCAN_PLP_SEARCH_IN_PROGRESS))
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessNit","HW_State=%d Nit_Sch=%d", Stepscan_GetHardwareState(), Stepscan_IsNitScheduled()));
        if((HS_SIGNAL_LOCKED == Stepscan_GetHardwareState()) && (TRUE == Stepscan_IsNitScheduled()))
        {
            /* set a flag in case the NIT processing fails */
            step_scan_obj.nitAquired = TRUE;
            step_scan_obj.proceed_stepscan |= STEPSCAN_BIT_MASK_NIT;

            if (step_scan_obj.totalTSfromNIT == 0)
            {
                /* get TS's from NIT */
                /* add to tuning table */
                status = NumberOfTransportReferences(&step_scan_obj.totalTSfromNIT, NIT);
                if ((status == OK) && (step_scan_obj.totalTSfromNIT != 0))
                {
                    /* should only ever be called once ! */
                    /* this function creates the table and locks the memory - will be unlocked at the end of the search */
                    if (TuningTable_Create(step_scan_obj.totalTSfromNIT) == TRUE)
                    {
                        for (counter = 0 ; counter < step_scan_obj.totalTSfromNIT ; counter++)
                        {
                            if (GetTransportReference(counter, &ts_ref, NIT) == OK)
                            {
                                /* check tuning table return status ? */
                                TuningTable_AddEntry(ts_ref.transport_stream_id, ts_ref.original_network_id);
                            }
                        }

                        /* if we got the TS Ref event before this NIT event - used stored TS Ref */
                        if ((Stepscan_IsSdtaScheduled()) && (step_scan_obj.tsRefAquired == TRUE))
                        {
                            /* update table with previously stored TS Ref */
                            if (StepScan_UpdateTuningTable(step_scan_obj.tempTsRefNetId, step_scan_obj.tempTsRefTsId) == TRUE)
                            {
                                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessNit","SendAppNewDeliveryDescriptor"));
                                SendAppNewDeliveryDescriptor(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery),
                                                              step_scan_obj.tempTsRefTsId, step_scan_obj.tempTsRefNetId);
                            }
                        }
#ifndef MFN_SCAN
                        else if(!(Stepscan_IsSdtaScheduled()))
                        {
                            /*
                             * SDTA is not scheduled, hence tsRefAquired is need not be referred
                             * step_scan_obj.tempTsRefTsId & step_scan_obj.tempTsRefNetId might
                             * be having some unexpected value.Since these are not used in
                             * SendAppNewDeliveryDescriptor() if MFN_SCAN is not defined, we can pass it.
                             */
                            SendAppNewDeliveryDescriptor(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery),
                                                           step_scan_obj.tempTsRefTsId, step_scan_obj.tempTsRefNetId);
                        }
#endif
                    }/* failed to create tuning table */
                    else /* failed to create tuning table - big problem! */
                    {
                        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessNit","abort scanning"));
                        /* abort the search */
                        step_scan_obj.abortSearch = TRUE;
                        if(StepScan_CheckSearchComplete() == SCAN_SEARCH_COMPLETED)
                        {
                            (void)StepScan_StopScan();
                        }
                    }
                }
            } /* end if state = SCAN_SEARCHING*/

            if(Stepscan_CheckToProceedNextEntry())
            {
                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessNit","StepScan_ProcessNextTableEntry"));
                /* CQ902200 - Check for configuration flag before proceeding to next entry, so
                 * that unnecessary move to next index does not happen, resulting in AV loss.*/
                /* try next entry */
                (void)SendAppNewDeliveryDescriptor(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery),DEFAULT_TS_ID, DEFAULT_NW_ID);
                (void)SendAppTSInfo(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery));
                (void)StepScan_TuneToNextIndex(NULL);
            }
        }
    }
}
#endif /*HOME_NETWORK_SCAN*/

/*******************************************************************************
 *
 *  Function Name : StepScan_FindNextIndexToTune
 *  Description   : Finds the next entry to tune.
 *  Parameters    : none
 *  Changes       : step_scan_obj.searchTable
 *  Returns       : none
 *
 ******************************************************************************/
void StepScan_FindNextIndexToTune(void)
{
#ifdef HOME_NETWORK_SCAN
    USHORT indx;
    BOOLEAN entry_found = FALSE;

    if((step_scan_obj.home_ts_found == TRUE) && (step_scan_obj.totalTSfromNIT != 0))
    {
        /*Check for the untried TS found in Home TS NIT*/
        for(indx = step_scan_obj.currentTableIndex + 1 ; indx < step_scan_obj.numEntries ; indx++)
        {
            if(!(step_scan_obj.searchTable[indx].delivery_flags & STEPSCAN_DELIVERY_TRIED))
            {
                    if(step_scan_obj.searchTable[indx].delivery_flags & STEPSCAN_DELIVERY_FOUND_IN_NIT)
                    {
                        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_FindNextIndexToTune",
                                                "pick indx which is found in NIT, indx=%d",indx));

                        step_scan_obj.currentTableIndex = indx;
                        entry_found = TRUE;
                        break;
                    }
                }
            }
        }
    else
    {
        for(indx = step_scan_obj.currentTableIndex +1 ; indx < step_scan_obj.numEntries ; indx++)
        {
            if(!(step_scan_obj.searchTable[indx].delivery_flags & STEPSCAN_DELIVERY_TRIED))
            {
                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_FindNextIndexToTune",
                                            "pick indx which is not tried, indx=%d",indx));
                step_scan_obj.currentTableIndex = indx;
                entry_found = TRUE;
                break;
            }
        }
    }

    if(entry_found == FALSE)
    {
        /*Could not find entry to tune. So finish stepscan by forcin indx to be greater
          than total number of entries*/
        step_scan_obj.currentTableIndex = step_scan_obj.numEntries + 1;

        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_FindNextIndexToTune",
                "Could not find next entry to tune, All entries are processed"));
    }
#else
    step_scan_obj.currentTableIndex++;
#endif
}

/*******************************************************************************
 *
 *  Function Name : StepScan_CreateScanTable
 *  Description   : allocates scan list memory and copy scan table.
 *
 *  Parameters     :IN:num_of_entries,search_table
 *  Changes       : num_of_entries, search_table
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS StepScan_CreateScanTable(USHORT num_of_entries, const DELIVERY_DESC *search_table )
{
    STATUS status = NOT_OK;
    USHORT indx = 0;

    if (CMIMemoryRequest(&scan_table_tag, NO_DISCARD, (num_of_entries * sizeof(STEP_SCAN_TABLE_ENTRY))) == OK)
    {
        if (CMIMemoryLock(scan_table_tag, (void**)&scan_table) == OK)
        {
            step_scan_obj.searchTable = (STEP_SCAN_TABLE_ENTRY*)(void*)scan_table;
            for(indx=0 ; indx<num_of_entries ; indx++)
            {
                (void)memcpy((void *)&(step_scan_obj.searchTable[indx].delivery), &search_table[indx], sizeof(DELIVERY_DESC));
                step_scan_obj.searchTable[indx].delivery_flags = 0;
                status = OK;
            }
        }
        else
        {
            (void)CMIMemoryRelease(&scan_table_tag);
            scan_table_tag = NULL;
        }
    }
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_CreateScanTable","status=%d",status ));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_ClearNetworkSearchConfiguration
 *  Description      :Clear the newtork search configuration set by client.
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
static void StepScan_ClearNetworkSearchConfiguration(void)
{
    f_step_scan_config.tables_to_schedule = SELECT_HOME_NETWORK_SCAN_TABLES;
    f_step_scan_config.search_table_mask = STEP_SCAN_SELECT_TABLE_NONE;
    f_step_scan_config.bouquet_id = 0;
    f_step_scan_config.network_id= 0;
    f_step_scan_config.bat_linkage_type = INVALID_LINKAGE_TYPE;
    f_step_scan_config.nit_linkage_type = INVALID_LINKAGE_TYPE;
    f_step_scan_config.config_scan_type = CONFIG_SCAN_TYPE_NONE;
    f_step_scan_config.serv_list_buff_info.buff_ptr  = NULL;
    f_step_scan_config.serv_list_buff_info.buff_size = 0;
    f_step_scan_config.is_signal_monitor_req = FALSE;
    f_step_scan_config.is_home_nw_scan = FALSE;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_GetServiceListBufferInfo
 *  Description   : Get the service list buffer information
 *  Parameters    : pointer to SERV_LIST_BUFFER_INFO
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
static void StepScan_GetServiceListBufferInfo(SERV_LIST_BUFFER_INFO *serv_list_buff_info)
{
    if ( NULL != serv_list_buff_info)
    {
        serv_list_buff_info->buff_ptr  = f_step_scan_config.serv_list_buff_info.buff_ptr;
        serv_list_buff_info->buff_size = f_step_scan_config.serv_list_buff_info.buff_size;
    }
}
/*******************************************************************************
 *
 *  Function Name : ScanListFree
 *  Description      :free scan list memory
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS StepScan_FreeScanTable(void)
{
    STATUS status = NOT_OK;
    if(scan_table_tag != NULL)
    {
        status = CMIMemoryRelease(&scan_table_tag);
    }
    return status;
}

#ifdef HOME_NETWORK_SCAN
/*******************************************************************************
 *
 *  Function Name : StepScan_ProcessScanTable
 *  Description   : process the scan table;sets the frequency as tried, with
 *                  different symbolrates and Qam.
 *
 *  Parameters    : descriptor
 *  Changes       : step_scan_obj
 *  Returns       : none
 *
 ******************************************************************************/
static void StepScan_ProcessScanTable(DELIVERY_DESC* descriptor)
{
    USHORT indx;

    /* When lock is achieved, mark all the entries with the same frequency as Tried = True.*/
    step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery_flags |= STEPSCAN_DELIVERY_LOCKED;

    for(indx = 0 ; indx < step_scan_obj.numEntries ; indx++)
    {
        if(StepScan_FrequencyEquivalent(&step_scan_obj.searchTable[indx].delivery, descriptor) == TRUE)
        {
            step_scan_obj.searchTable[indx].delivery_flags |= STEPSCAN_DELIVERY_TRIED;
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessScanTable",
                                    " Freq=%x matching, set tried flag at indx=%d ",
                                    descriptor->network.cable.frequency,
                                    indx));
        }
    }

}

#ifdef HOME_NETWORK_SCAN
/*******************************************************************************
 *
 *  Function Name : StepScan_GetDeliveryFromNit
 *  Description   : gets the delivery descriptor from the NIT for corresponding
 *                  TS ref
 *
 *  Parameters    : ts_ref, *delivery
 *  Changes       : delivery
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS StepScan_GetDeliveryFromNit(TRANSPORT_REF ts_ref, DELIVERY_DESC*delivery)
{
    SERVICE_REF transport_ref;
    STATUS status = NOT_OK;


    transport_ref.transport_stream_id = ts_ref.transport_stream_id;
    transport_ref.original_network_id = ts_ref.original_network_id;

    /*CQ 866431: Box tries for cable lock after HOME TS is found during step scan.*/
    delivery->tag = null_consumer_descriptor.tag;
    status = GetDeliveryDescriptor(&transport_ref, delivery);

    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : PrintDeliveryDescriptor
 *  Description   : prints the step scan delivery descriptor params
 *
 *
 *  Parameters    : *delivery
 *  Changes       : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/
void PrintDeliveryDescriptor(DELIVERY_DESC *delivery)
{
  switch(delivery->tag)
    {
        case DT_SAT_DELIVERY_SYSTEM:
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeliveryDescriptor",
                                        "fre=%x, Sym_rate:%x, orbit_pos:%d, QAM:%d, FEC_I:%d, w_E_flag:%d, polarisation:%d",
                                                                            delivery->network.satellite.frequency,
                                                                            delivery->network.satellite.symbol_rate,
                                                                            delivery->network.satellite.orbital_position,
                                                                            delivery->network.satellite.modulation,
                                                                            delivery->network.satellite.FEC_inner,
                                                                            delivery->network.satellite.west_east_flag,
                                                                            delivery->network.satellite.polarisation));
            break;
        case DT_CABLE_DELIVERY_SYSTEM:
             SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeliveryDescriptor",
                                        "fre=%x,Sym_rate:%x,QAM:%d,FEC_I:%d,FEC_O:%d",
                                                                            delivery->network.cable.frequency,
                                                                            delivery->network.cable.symbol_rate,
                                                                            delivery->network.cable.modulation,
                                                                            delivery->network.cable.FEC_inner,
                                                                            delivery->network.cable.FEC_outer));
            break;
        case DT_IP_DELIVERY_SYSTEM:
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeliveryDescriptor",
                                        "port=%d, Stream_type:%d, address_type:%d",
                                                                            delivery->network.ip.port,
                                                                            delivery->network.ip.stream_type,
                                                                            delivery->network.ip.address_type));
            break;
        case DT_TERRESTRIAL_DELIVERY_SYSTEM:
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeliveryDescriptor",
                                        "fre=%x, BW:%d, Hier_info:%d, CR_L:%d, CR_H:%d, conste:%d, guard_int:%d, trans_mode:%d, other_fre_flag:%d",
                                                                            delivery->network.terrestrial.frequency,
                                                                            delivery->network.terrestrial.bandwidth,
                                                                            delivery->network.terrestrial.hierarchy_info,
                                                                            delivery->network.terrestrial.code_rate_lo,
                                                                            delivery->network.terrestrial.code_rate_hi,
                                                                            delivery->network.terrestrial.constellation,
                                                                            delivery->network.terrestrial.guard_interval,
                                                                            delivery->network.terrestrial.transmission_mode,
                                                                            delivery->network.terrestrial.other_frequency_flag));
            break;
        case DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM:
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeliveryDescriptor",
                                        "fre=%x, modulation: %d",
                                                                            delivery->network.atsc_terrestrial_delivery.frequency,
                                                                            delivery->network.atsc_terrestrial_delivery.modulation));
            break;
        case DT_ANALOGUE_CABLE_DELIVERY_SYSTEM:
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeliveryDescriptor",
                                        "ch_num:%d, serv_id:%d",
                                                                            delivery->network.analogue_cable.channel_number,
                                                                            delivery->network.analogue_cable.service_id));
            break;
        case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeliveryDescriptor",
                                        "fre=%x, BW:%d, plp_id:%d, siso_miso:%d, guard_int:%d, trans_mode:%d, other_fre_flag:%d",
                                                                            delivery->network.t2_terrestrial.frequency,
                                                                            delivery->network.t2_terrestrial.bandwidth,
                                                                            delivery->network.t2_terrestrial.plp_id,
                                                                            delivery->network.t2_terrestrial.siso_miso,
                                                                            delivery->network.t2_terrestrial.guard_interval,
                                                                            delivery->network.t2_terrestrial.transmission_mode,
                                                                            delivery->network.t2_terrestrial.other_frequency_flag));
            break;
#ifdef ENABLE_ISDBTb_SUPPORT
        case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeliveryDescriptor",
                                        "fre=%x, , area_code:%d, guard_interval:%d, transmission_mode:%d",
                                                                            delivery->network.isdb_tb_delivery.frequency,
                                                                            delivery->network.isdb_tb_delivery.area_code,
                                                                            delivery->network.isdb_tb_delivery.guard_interval,
                                                                            delivery->network.isdb_tb_delivery.transmission_mode));
            break;
#endif /* ENABLE_ISDBTb_SUPPORT */
        default:
            break;

    }
}
#endif

#if (defined(HOME_NETWORK_SCAN) || defined(CORE_DVBT2_SUPPORT))
/*******************************************************************************
 *
 *  Function Name : StepScan_FrequencyEquivalent
 *  Description   : compares the frequency in the two delivery descriptors
 *
 *  Parameters    : delivery_a, delivery_b
 *  Changes       : none
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN StepScan_FrequencyEquivalent(DELIVERY_DESC *delivery_a, DELIVERY_DESC *delivery_b)
{
    BOOLEAN equiv = FALSE;

    switch (delivery_a->tag)
    {
    default:
    case DT_SAT_DELIVERY_SYSTEM:
        if ((delivery_a->tag == delivery_b->tag) &&
            (delivery_a->network.satellite.frequency == delivery_b->network.satellite.frequency) &&
            (delivery_a->network.satellite.polarisation == delivery_b->network.satellite.polarisation))
        {
            equiv = TRUE;
        }
        break;

    case DT_CABLE_DELIVERY_SYSTEM:
        if ((delivery_a->tag == delivery_b->tag) &&
            (delivery_a->network.cable.frequency == delivery_b->network.cable.frequency))
        {
            equiv = TRUE;
        }
        break;

#ifndef ENABLE_ISDBTb_SUPPORT
    case DT_TERRESTRIAL_DELIVERY_SYSTEM:
        if ((delivery_a->tag == delivery_b->tag) &&
            (delivery_a->network.terrestrial.frequency == delivery_b->network.terrestrial.frequency))
        {
            equiv = TRUE;
        }
        break;

    case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
        if ((delivery_a->tag == delivery_b->tag) &&
            (delivery_a->network.t2_terrestrial.frequency == delivery_b->network.t2_terrestrial.frequency) &&
            (delivery_a->network.t2_terrestrial.plp_id == delivery_b->network.t2_terrestrial.plp_id))
        {
            equiv = TRUE;
        }
        break;
#else
    case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
        if ((delivery_a->tag == delivery_b->tag) &&
            (delivery_a->network.isdb_tb_delivery.frequency == delivery_b->network.isdb_tb_delivery.frequency))
        {
            equiv = TRUE;
        }
        break;
#endif /* !ENABLE_ISDBTb_SUPPORT */

    }
    return (equiv);
}

/*******************************************************************************
 *
 *  Function Name : StepScan_AddEntry
 *  Description   : adds the new delivery descriptor to the scan table, which is
 *                  obtained from NIT
 *
 *  Parameters    : *delivery
 *  Changes       : delivery
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS StepScan_AddEntry(DELIVERY_DESC* delivery)
{
    USHORT indx;
    BOOLEAN delivery_exists = FALSE;
    BOOLEAN freq_already_locked = FALSE;
    STATUS status = NOT_OK;
    UBYTE *temp_scan_table = NULL;
    MEMORY_TAG temp_scan_table_tag = NULL;

    /*1.Check if delivery is already present in the scan table.
      2.If not present in the scan table and not already locked add to the scan table
      3.If empty scan slots are not present, allocate memory for few more slots and add.
    */
    for(indx=0 ; indx < step_scan_obj.numEntries ; indx++)
    {
        if(TRUE == StepScan_FrequencyEquivalent(&step_scan_obj.searchTable[indx].delivery, delivery))
        {
            if(step_scan_obj.searchTable[indx].delivery_flags & STEPSCAN_DELIVERY_LOCKED)
            {
                freq_already_locked = TRUE;
                break;
            }

            if(DeliveryEquivalent(&step_scan_obj.searchTable[indx].delivery, delivery) == TRUE)
            {
                delivery_exists = TRUE;
                if(StepScan_IsConfigScanDvbT2() != TRUE)
                {
                    step_scan_obj.searchTable[indx].delivery_flags |= STEPSCAN_DELIVERY_FOUND_IN_NIT;
                }
                break;
            }
        }
    }

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StepScan_AddEntry","delivery_exists=%d freq_already_locked=%d", delivery_exists, freq_already_locked));

    if((delivery_exists != TRUE) && (freq_already_locked != TRUE))
    {
        if((scan_table != NULL) && (step_scan_obj.numEntries < (step_scan_obj.numEntries + step_scan_obj.num_of_addnl_search_table_slots)))
        {
            (void)memcpy((void *)&step_scan_obj.searchTable[step_scan_obj.numEntries].delivery,
                            (const void *)delivery,
                            sizeof(DELIVERY_DESC));
            step_scan_obj.searchTable[step_scan_obj.numEntries].delivery_flags = 0;
            if(StepScan_IsConfigScanDvbT2() != TRUE)
            {
                step_scan_obj.searchTable[step_scan_obj.numEntries].delivery_flags |= STEPSCAN_DELIVERY_FOUND_IN_NIT;
            }
            step_scan_obj.numEntries++;
            step_scan_obj.num_of_addnl_search_table_slots--;
            status = OK;
        }
        else
        {
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StepScan_AddEntry","This log should come Once for every 10 slots!!!"));
            step_scan_obj.num_of_addnl_search_table_slots += NUM_OF_ADDITIONAL_SCAN_TABLE_SLOTS;
            if (CMIMemoryRequest(&temp_scan_table_tag, NO_DISCARD, ((step_scan_obj.num_of_addnl_search_table_slots + step_scan_obj.numEntries) * sizeof(STEP_SCAN_TABLE_ENTRY))) == OK)
            {
                if (CMIMemoryLock(temp_scan_table_tag, (void**)&temp_scan_table) == OK)
                {
                    /*reallocate memory of with new request, copy the original data to allocated memory*/
                    (void)memset((void *)temp_scan_table,0,((step_scan_obj.num_of_addnl_search_table_slots + step_scan_obj.numEntries) * sizeof(STEP_SCAN_TABLE_ENTRY)));
                    (void)memcpy((void *)temp_scan_table, (const void *)step_scan_obj.searchTable, (sizeof(STEP_SCAN_TABLE_ENTRY) * step_scan_obj.numEntries));
                    step_scan_obj.searchTable = (STEP_SCAN_TABLE_ENTRY*)temp_scan_table;

                    /*memory is allocated, free the previous allocated memory*/
                    if(scan_table_tag != NULL)
                    {
                        (void)CMIMemoryRelease(&scan_table_tag);
                    }

                    scan_table = temp_scan_table;
                    scan_table_tag = temp_scan_table_tag;

                    /*add the entry to the scan table list*/

                    (void)memcpy((void *)&(step_scan_obj.searchTable[step_scan_obj.numEntries].delivery), delivery, sizeof(DELIVERY_DESC));
                    step_scan_obj.searchTable[step_scan_obj.numEntries].delivery_flags = 0;
                    if(StepScan_IsConfigScanDvbT2() != TRUE)
                    {
                        step_scan_obj.searchTable[step_scan_obj.numEntries].delivery_flags |= STEPSCAN_DELIVERY_FOUND_IN_NIT;
                    }
                    step_scan_obj.numEntries++;
                    step_scan_obj.num_of_addnl_search_table_slots--;

                    status = OK;
                }
            }

        }
    }

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StepScan_AddEntry",
                "numEntries=%d num_of_addnl_search_table_slots=%d status=%d",
                step_scan_obj.numEntries, step_scan_obj.num_of_addnl_search_table_slots, status));

    return status;
}
#endif /*#if (defined(HOME_NETWORK_SCAN) || defined(CORE_DVBT2_SUPPORT)) */

/*******************************************************************************
 *
 *  Function Name : StepScan_ActionNITTimeout
 *  Description      :
 *
 *  should only ever get one DB Man time out (NIT or TS Ref) as the call to TuneToTransportStream()
 *  in StepScan_ProcessNextTableEntry() will cause the DB Man to flush the tables and clear the timers
 *
 *  Parameters     :  void payload that is not used
 *  Changes         :
 *  Returns          :
 *
 ******************************************************************************/
STATUS StepScan_ActionNITTimeout(void* payload)
{
    STATUS status = ERROR;

    payload = payload;  /*to Remove lint warning 715*/
    if ((step_scan_obj.state == SCAN_REGULAR_SEARCH_IN_PROGRESS) ||
    (step_scan_obj.state == SCAN_PLP_SEARCH_IN_PROGRESS))
    {
        if((Stepscan_GetHardwareState() > HS_AWAITING_SIGNAL_LOCK) && (TRUE == Stepscan_IsNitScheduled()))
        {
            /*CQ 897978: STB gets stuck during automatic scan if home NIT and BAT is not trasmitted in the stream*/
            /*Removed the third party service switch*/
            /* CQ 953662: Process NIT and BAT timeout only for home network scan*/
            /* CQ 1949784: Removed FD for home network scan*/
            step_scan_obj.proceed_stepscan |= STEPSCAN_BIT_MASK_NIT;
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ActionNITTimeout","NIT timedout,proceed_stepscan=0x%x",step_scan_obj.proceed_stepscan));
            if(Stepscan_CheckToProceedNextEntry())
            {
                if(INVALID_TIMER_ID != step_scan_obj.timer_id)
                {
                    (void)TimerClearTimerEx(OSGetTaskID(), step_scan_obj.timer_id);
                    step_scan_obj.timer_id = INVALID_TIMER_ID;
                }
                (void)SendAppTSInfo(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery));
                /* try next entry */
                (void)StepScan_TuneToNextIndex(NULL);
            }
            status = OK;
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_ActionBATTimeout
 *  Description      :
 *
 *  should only ever get one DB Man time out (BAT,NIT or TS Ref) as the call to TuneToTransportStream()
 *  in StepScan_ProcessNextTableEntry() will cause the DB Man to flush the tables and clear the timers
 *
 *  Parameters     :  void payload that is not used
 *  Changes         :
 *  Returns          :
 *
 ******************************************************************************/
STATUS StepScan_ActionBATTimeout(void* payload)
{
    STATUS status = ERROR;

    payload = payload;  /*to Remove lint warning 715*/

    if ((step_scan_obj.state == SCAN_REGULAR_SEARCH_IN_PROGRESS) ||
    (step_scan_obj.state == SCAN_PLP_SEARCH_IN_PROGRESS))
    {
        if((Stepscan_GetHardwareState() > HS_AWAITING_SIGNAL_LOCK) && (TRUE == Stepscan_IsBATScheduled()))
        {
            /*CQ 897978: STB gets stuck during automatic scan if home NIT and BAT is not trasmitted in the stream*/
            /*Removed the third party service switch*/
            /* CQ 953662: Process NIT and BAT timeout only for home network scan*/
#ifdef HOME_NETWORK_SCAN
            step_scan_obj.proceed_stepscan |= STEPSCAN_BIT_MASK_BAT;
            /* CQ902200 - Removed NIT mask as this func deals only with BAT. Having NIT mask
             * would wrongly assume NIT aslo got timeout and hence proceed to next entry.*/
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ActionBATTimeout","BAT timedout,proceed_stepscan=0x%x",step_scan_obj.proceed_stepscan));
            if(Stepscan_CheckToProceedNextEntry())
            {
                if(INVALID_TIMER_ID != step_scan_obj.timer_id)
                {
                    (void)TimerClearTimerEx(OSGetTaskID(), step_scan_obj.timer_id);
                    step_scan_obj.timer_id = INVALID_TIMER_ID;
                }
                /* try next entry */
                (void)StepScan_TuneToNextIndex(NULL);
            }
#endif
        status = OK;
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_ActionPATTimeout
 *  Description      :
 *
 *  should only ever get one DB Man time out (PAT)
 *
 *  Parameters     :  void payload that is not used
 *  Changes         :
 *  Returns          :
 *
 ******************************************************************************/
STATUS StepScan_ActionPATTimeout(void* payload)
{
    STATUS status = ERROR;

    payload = payload;  /*to Remove lint warning 715*/
    if ((step_scan_obj.state == SCAN_REGULAR_SEARCH_IN_PROGRESS) ||
    (step_scan_obj.state == SCAN_PLP_SEARCH_IN_PROGRESS))
    {
        if((Stepscan_GetHardwareState() > HS_AWAITING_SIGNAL_LOCK) && (TRUE == Stepscan_IsPATScheduled()))
        {
            step_scan_obj.proceed_stepscan |= STEPSCAN_BIT_MASK_PAT;
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ActionPATTimeout","PAT timedout,proceed_stepscan=0x%x",step_scan_obj.proceed_stepscan));
            if(Stepscan_CheckToProceedNextEntry())
            {
                if(INVALID_TIMER_ID != step_scan_obj.timer_id)
                {
                    (void)TimerClearTimerEx(OSGetTaskID(), step_scan_obj.timer_id);
                    step_scan_obj.timer_id = INVALID_TIMER_ID;
                }
                (void)SendAppTSInfo(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery));
                /* try next entry */
                (void)StepScan_TuneToNextIndex(NULL);
            }
            status = OK;
        }
    }
    return status;
}

#ifdef ENABLE_SARFT_SUPPORT
/*******************************************************************************
 *
 *  Function Name : StepScan_ActionBATFinished
 *  Description   : Post BAT finsihed event to Application. This event is posted
 *                  if timeout of BAT open filter is reached or configure number of BAT's are acquired.
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

STATUS StepScan_ActionBATFinished (void * payload)
{
    STATUS status = ERROR;

    payload = payload;

    if (step_scan_obj.state == SCAN_REGULAR_SEARCH_IN_PROGRESS)
    {
        if((HS_SIGNAL_LOCKED == Stepscan_GetHardwareState()) && (TRUE == Stepscan_IsBATScheduled()))
        {
            status = OSQEasyPost(NULL,
                                    0,
                                    APP_EV_QUEUE,
                                    SVM_TASK,
                                    APP_TASK,
                                    EV_NETWORK_SEARCH_MODE_BAT_FINISHED);

            SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ActionBATFinished","Posting BAT Finished event <EV_NETWORK_SEARCH_MODE_BAT_FINISHED>... status(%X)", status));
        }
    }
    return status;
}
#endif /* ENABLE_SARFT_SUPPORT */

/**********************************************************************************
*
*    Private function definitions
*
**********************************************************************************/

/*******************************************************************************
 *
 *  Function Name : StepScan_ProcessNextTableEntry
 *  Description      :
 *                          should increment the current table entry before this is called
 *                          will actually process the current indexed entry
 *
 *                          Post EV_NETWORK_SEARCH_MODE_PROGRESS
 *                          call attempt a signal lock
 *
 *                          SVM task now processes events as normal
 *                          StepScan is waiting for a signal lock
 *
 *  Parameters     :
 *  Changes         :
 *  Returns          :
 *
 ******************************************************************************/
void StepScan_ProcessNextTableEntry()
{
    STATUS status = ERROR;
#ifdef HOME_NETWORK_SCAN
    DBM_PL_STEP_SCAN_TABLES_TO_SCHEDULE pl_tables = {0};
#endif
    STEP_SCAN_STATE scan_state = SCAN_INIT;
    BOOLEAN is_prv_curr_del_same = FALSE;

    scan_state = StepScan_CheckSearchComplete();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessNextTableEntry","scan_state=%d", scan_state));
    switch(scan_state)
    {
         case SCAN_REGULAR_SEARCH_IN_PROGRESS: /* Fall through is intensional */
         case SCAN_PLP_SEARCH_IN_PROGRESS:
        {
            status = StepScan_NotifySearchProgress();
            step_scan_obj.proceed_stepscan = 0x00;
#ifdef HOME_NETWORK_SCAN
            /*initialise proceed_stepscan to zero for every table entry*/
            step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery_flags |= STEPSCAN_DELIVERY_TRIED;
            if(step_scan_obj.home_ts_found == TRUE)
            {
                step_scan_obj.tables_to_schedule = HOME_NETWORK_SCAN_SDTA;
                pl_tables.tables_to_schedule = step_scan_obj.tables_to_schedule;
                OSQEasyPost(&pl_tables,
                        sizeof(DBM_PL_STEP_SCAN_TABLES_TO_SCHEDULE),
                        DBM_EV_QUEUE,
                        SVM_TASK,
                        DBM_TASK,
                        DBM_EV_STEP_SCAN_TABLES_TO_SCHEDULE);
            }
#endif
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessNextTableEntry",
                                "currentTableIndex=%u proceed_stepscan: 0x%X tables_to_schedule: 0x%X",
                                step_scan_obj.currentTableIndex, step_scan_obj.proceed_stepscan, step_scan_obj.tables_to_schedule));

            /* The StepScan_NotifySearchProgress() is an OSQSyncpost , which can fail once it reaches the timeout.
                This failure shall not end up in stopping the scan */
            is_prv_curr_del_same = Stepscan_CompareDeliveryDescriptor(&(step_scan_obj.searchTable[(step_scan_obj.currentTableIndex)-1].delivery),
                                                                                                                    &(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery));
            if(OK != StepScan_ProcessTunetoTransportStream(is_prv_curr_del_same))
            {
                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessNextTableEntry",
                                                "StepScan_ProcessTunetoTransportStream FAILED for index[%d]!!!",
                                                step_scan_obj.currentTableIndex));
            }
        }
        break;

        case SCAN_PLP_SEARCH_COMPLETED:
        StepScan_Level1_ResumeScan();
        break;

        case SCAN_SEARCH_COMPLETED:
        default:
        {
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessNextTableEntry","StepScan_StopScan curr_index[%u]", step_scan_obj.currentTableIndex));
            StepScan_StopScan();
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : StepScan_ProcessFirstTableEntry
 *  Description   :
 *                          should increment the first table entry before this is called
 *                          will actually process the first entry
 *
 *                          Synchronus posting is removed to avoid dead lock when called
 *                          by APISetNetworkSearchTable
 *
 *                          Post EV_NETWORK_SEARCH_MODE_PROGRESS
 *                          call attempt a signal lock
 *
 *                          SVM task now processes events as normal
 *                          StepScan is waiting for a signal lock
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void StepScan_ProcessFirstTableEntry()
{
    STATUS status = ERROR;
    STEP_SCAN_STATE scan_state = SCAN_INIT;
    PL_NETWORK_SEARCH_MODE_PROGRESS pld_network_search = { PROGRESS_TYPE_NONE };
    BOOLEAN is_prv_curr_del_same = FALSE;

    scan_state = StepScan_CheckSearchComplete();
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessFirstTableEntry","scan_state=%d", scan_state));
    switch(scan_state)
    {
        case SCAN_REGULAR_SEARCH_IN_PROGRESS: /* Fall through is intensional */
        case SCAN_PLP_SEARCH_IN_PROGRESS:
        {
            pld_network_search.progress_type = StepScan_GetProgressType();
            status = OSQEasyPost(&pld_network_search,
                                 sizeof(PL_NETWORK_SEARCH_MODE_PROGRESS),
                                 APP_EV_QUEUE,
                                 SVM_TASK,
                                 APP_TASK,
                                 EV_NETWORK_SEARCH_MODE_PROGRESS);

            step_scan_obj.proceed_stepscan = 0x00;
#ifdef HOME_NETWORK_SCAN
            /*initialise proceed_stepscan to zero for every table entry*/
            step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery_flags |= STEPSCAN_DELIVERY_TRIED;
#endif
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessFirstTableEntry",
                    "num_of_entries=%u currentTableIndex=%u proceed_stepscan:0x%X tables_to_schedule:0x%X",
                    step_scan_obj.numEntries, step_scan_obj.currentTableIndex, step_scan_obj.proceed_stepscan, step_scan_obj.tables_to_schedule));
                is_prv_curr_del_same = Stepscan_CompareDeliveryDescriptor(&null_consumer_descriptor,
                                                                                                                        &(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery));
                if(OK != StepScan_ProcessTunetoTransportStream(is_prv_curr_del_same))
                {
                    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessFirstTableEntry",
                                                    "StepScan_ProcessTunetoTransportStream FAILED for index[%d]!!!",
                                                    step_scan_obj.currentTableIndex));
                }
        }
        break;

        case SCAN_SEARCH_COMPLETED:
        default:
        {
            StepScan_StopScan();
        }
    }
}

static STATUS StepScan_ProcessTunetoTransportStream(BOOLEAN is_prv_curr_del_same)
{
    STATUS status = ERROR;
    TRANSPORT_REF ts_ref;
    XCONNECTION ref_xconn = XCONNECTION_INVALID;
    CORE_CONNECTION * pcc = NULL;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessTunetoTransportStream","entered"));
    /* CQ902200 - Since new TP is requested to be tuned to - Reset count to maximum */
            step_scan_obj.retry_count = STEPSCAN_MAX_RETRY;

            ts_ref.original_network_id = DEFAULT_NW_ID;
            ts_ref.transport_stream_id = DEFAULT_TS_ID;
            ts_ref.valid = FALSE;
            if((UBYTE)DT_IP_DELIVERY_SYSTEM == step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery.tag)
            {
                XCDestroyNullConsumer();
        /*copy the curent entry point DELIVERY DESC to null_consumer_descriptor
        so that NULL Xconn will be created with current entry index*/
                null_consumer_descriptor = step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery;
                /*                Assign new value            */
                null_consumer_descriptor.tag = step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery.tag;
                XCCheckNullConsumer(&ref_xconn);
                StepScan_SetTuneReqStatus(TRUE);
            }
            else if((UBYTE)DT_SAT_DELIVERY_SYSTEM == step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery.tag)
            {
                /*If first entry is same as null consumer desc then we will get lock or unlock status in between TuneToTransportStream API */
                if(TRUE == is_prv_curr_del_same)
                {
                    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessTunetoTransportStream",
                                                                                            "prev del desc is same as currentIndex[%d] desc",
                                                                                            step_scan_obj.currentTableIndex));
                    StepScan_SetTuneReqStatus(TRUE);
                }
                else
                {
                    StepScan_SetTuneReqStatus(FALSE);
                }
            }
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessTunetoTransportStream",
                                                                                        "calling TuneToTransportStream  for index[%u]",
                                                                                        step_scan_obj.currentTableIndex));
            if (TuneToTransportStream(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery), step_scan_obj.xconnection, &ts_ref) == OK)
            {
                status = OK;
                step_scan_obj.tsRefAquired = FALSE;
                step_scan_obj.nitAquired = FALSE;
                step_scan_obj.batAcquired = FALSE;
                step_scan_obj.patAcquired = FALSE;
                /*This set handle has to be done in general for all types of xconn. when it is made generic, this code has to be removed.*/
                if(FALSE == StepScan_GetTuneReqStatus())
                {
                    StepScan_SetTuneReqStatus(TRUE);
                    if((UBYTE)DT_SAT_DELIVERY_SYSTEM == step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery.tag)
                    {
                        (void)XCGetCoreConnection(step_scan_obj.xconnection, &pcc);
                        if(NULL != pcc)
                        {
                            pcc->xconn_handle = XCGenerateXconnHandle();
                            if(OK != HDISHIMSetXconnHandle(pcc->pprod->selected_fe, pcc->pprod->prod_device.dev_no, pcc->xconnection, pcc->xconn_handle))
                            {
                                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessTunetoTransportStream",
                                                                "xconn[%lu] is not sharing the devivce no[%lu] or xconn_handle is not valid\n",
                                                                pcc->xconnection, pcc->pprod->prod_device.dev_no));
                            }
                            else
                            {
                                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessTunetoTransportStream",
                                                                                                                            "xconn_handle[%lu] for index[%u]",
                                                                                                                            pcc->xconn_handle, step_scan_obj.currentTableIndex));
                            }
                        }
                    }
                }
                /* now wait for HDI lock event */
            }
            else /* invalid delivery desc so try next entry in the table */
            {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StepScan_ProcessTunetoTransportStream",
                                        "TuneToTransportStream FAILED!!!for index[%u] hence post SVM_EV_STEP_SCAN_TUNE_NEXT_INDEX",
                                        step_scan_obj.currentTableIndex));
                StepScan_SetTuneReqStatus(FALSE);
                (void)SendAppTSInfo(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery));
                status = OSQEasyPost(NULL,
                                                    0,
                                                    SVM_EV_QUEUE,
                                                    SVM_TASK,
                                                    SVM_TASK,
                                                    SVM_EV_STEP_SCAN_TUNE_NEXT_INDEX);
                if(OK != status)
                {
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StepScan_ProcessTunetoTransportStream",
                                            "SVM_EV_STEP_SCAN_TUNE_NEXT_INDEX event post FAILED!!! for index[%u]",
                                            step_scan_obj.currentTableIndex));
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_CheckSearchComplete
 *  Description      : Gets the current scan state
 *
 *      check if all TS's found OR end_of_table OR abortSearch is TRUE
 *     if TRUE then post EV_NETWORK_SEARCH_MODE_STOP and set state to SCAN_SEARCH_COMPLETED
 *
 *  Parameters     : none
 *  Changes         : step_scan_obj.state
 *  Returns          : STEP_SCAN_STATE
 *
 ******************************************************************************/
static STEP_SCAN_STATE StepScan_CheckSearchComplete(void)
{
#ifdef ENABLE_USB_FRONTEND_SUPPORT
    /*If tuner disconnected during search, end it.
      This can happen only for external tuners(USB)*/
      if (XCCheckTunerConnectivityForXconn(step_scan_obj.xconnection) !=OK)
      {
         step_scan_obj.abortSearch = TRUE;
      }
#endif
    if(step_scan_obj.abortSearch == TRUE)
    {
        step_scan_obj.state = SCAN_SEARCH_COMPLETED;
    }
    else if(StepScan_IsConfigScanDvbT2() == TRUE)
    {
        step_scan_obj.state = StepScan_UpdateT2ScanState();
    }
    else if((step_scan_obj.currentTableIndex >= step_scan_obj.numEntries)
#ifndef HOME_NETWORK_SCAN
      ||((step_scan_obj.totalTSfromNIT > 0) && (step_scan_obj.numTSFound >= step_scan_obj.totalTSfromNIT))
#endif
    )
    {
        step_scan_obj.state = SCAN_SEARCH_COMPLETED;
    }

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_CheckSearchComplete","step_scan_obj.state=%d", step_scan_obj.state));
    return (step_scan_obj.state);
}

/*******************************************************************************
 *
 *  Function Name : StepScan_StopScan
 *  Description   : Notify components about scan complete
 *
 *  Parameters    : void
 *
 *  Returns       : none
 *
 ******************************************************************************/
static STATUS StepScan_StopScan(void)
{
    PL_SEARCH_MODE_STOP payload;
    STATUS status = ERROR;
    DBM_PL_STEP_SCAN_STATE_CHANGED   pl_step_scan = {FALSE};
#ifdef ENABLE_SATCR_SUPPORT
    SATCR_PL_STEP_SCAN_STATE_CHANGED   pl_satcr_step_scan = {FALSE};
#endif /* ENABLE_SATCR_SUPPORT */
    XCONNECTION ref_xconn = XCONNECTION_INVALID;
    CORE_CONNECTION *pcc = NULL;
#ifdef ENABLE_EMD_SUPPORT
    SYSTEM_STATUS system_status = DP_API_STATUS_NOT_OK;
#endif
    DBM_PL_STEP_SCAN_UPDATE_NW_TYPE pl_nw_type = {FALSE};

    step_scan_obj.state = SCAN_STOPPED;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_StopScan","abortSearch(%d) currentTableIndex(%d) numEntries(%d)",
        step_scan_obj.abortSearch,
        step_scan_obj.currentTableIndex,
        step_scan_obj.numEntries));

    /* Inform Database Manager about the stepscan state */
    pl_step_scan.step_scan_running  = FALSE;

    /*This handle has to be done in general for all types of xconn. when it is made generic, this code has to be removed.*/
    (void)XCGetCoreConnection(step_scan_obj.xconnection, &pcc);
    if(NULL != pcc)
    {
        (void)HDISHIMReSetXconnHandle(pcc->pprod->selected_fe, pcc->pprod->prod_device.dev_no, pcc->xconnection);
        pcc->xconn_handle = XCONNECTION_HANDLE_ILLEGAL;
    }

    status = OSQEasyPost(&pl_step_scan,
                      sizeof(DBM_PL_STEP_SCAN_STATE_CHANGED),
                      DBM_EV_QUEUE,
                      SVM_TASK,
                      DBM_TASK,
                      DBM_EV_STEP_SCAN_STATE_CHANGED);

    /* Inform Database Manager about the stepscan nw type */
    status = OSQEasyPost(&pl_nw_type,
                        sizeof(DBM_PL_STEP_SCAN_UPDATE_NW_TYPE),
                        DBM_EV_QUEUE,
                        SVM_TASK,
                        DBM_TASK,
                        DBM_EV_STEP_SCAN_UPDATE_NW_TYPE);

#ifdef ENABLE_SATCR_SUPPORT
    if ((SWITCH_MODE_SATCR == GetDiSEqCSwitchMode())
        || (SWITCH_MODE_EN50607 == GetDiSEqCSwitchMode()))
    {
        /* Inform SATCR Task about the stepscan state */
        pl_step_scan.step_scan_running  = FALSE;

        status = OSQEasyPost(&pl_satcr_step_scan,
                          sizeof(SATCR_PL_STEP_SCAN_STATE_CHANGED),
                          SATCR_EV_QUEUE,
                          SVM_TASK,
                          SATCR_TASK,
                          SATCR_EV_STEP_SCAN_STATE_CHANGED);
    }
#endif /* ENABLE_SATCR_SUPPORT */

    /* unlock the tuning table memory */
    TuningTable_UpdateComplete();
    (void)StepScan_FreeScanTable();
    (void)StepScan_Level1_FreeScanTable();
     StepScan_ClearNetworkSearchConfiguration();
#ifdef ENABLE_ONDB_SUPPORT
     /*CQ1483518 => On step scan stop storing the ONDB to flash to retain the saved scanned service details*/
     ONDB_StoreInFlash();
#endif

#ifdef HOME_NETWORK_SCAN
    ResetNullConsumerDescriptorKeepTag();
#endif

    /* On completion of stepscan set the tune type as DIGITAL_TUNE_ALL for safety*/
    (void)XCGetCoreConnection(step_scan_obj.xconnection,  &pcc);
    if(StepScan_IsConfigScanDvbT2() == TRUE)
    {
        SetDigitalTuneType(pcc, DIGITAL_TUNE_ALL);
    }

    payload.tsFound = step_scan_obj.numTSFound;
    payload.tsTotal = step_scan_obj.totalTSfromNIT;
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_StopScan","stepscan stopped"));

#ifndef ENABLE_EMD_SUPPORT
    status = OSQEasyPost(&payload,
                       sizeof(payload),
                       APP_EV_QUEUE,
                       SVM_TASK,
                       APP_TASK,
                       EV_NETWORK_SEARCH_MODE_STOP);
#else
    system_status = DB_PostEvent(DP_API_DATA_TYPE_SERVICE,
                EV_NETWORK_SEARCH_MODE_STOP, (void *)&payload, sizeof(payload));
    status = SYSTEM_STATUS_IS_OK(system_status) ? OK : ERROR;
#endif

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    /* Since this is not required for hybrid use case, we are flushing the tuning table entries here */
    TuningTable_DestroyTable();
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */

    if(null_consumer_backup.is_valid == TRUE)
    {
         null_consumer_backup.is_valid = FALSE;
         memcpy((void *)&null_consumer_descriptor,(void *)&null_consumer_backup.null_consumer_descriptor_backup, sizeof(DELIVERY_DESC));
         XCDestroyNullConsumer();
         XCCheckNullConsumer(&ref_xconn);
    }
    /*NULL consumer will be used for IP Client software download, so notify once step scan completed*/
#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) && defined(COMMON_XCONNECTION_ENHANCEMENT)
    SVM_IpcSwDld_ConnectionUpdate((XCONNECTION)STARTUP_XCONNECTION, NULL_UPDATED, UPDATE_REASON_STEPSCAN_STOPPED);
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_IsHybridScan
 *  Description      : The function returns TRUE if the scan is hybrid, i.e
 *                    the scan is being done on a frontend different from the
 *                    one used in APImanual tune.
 *                    FALSE otherwise.
 *
 *  Parameters     : void
 *  Changes         : none
 *
 ******************************************************************************/
BOOLEAN StepScan_IsHybridScan(void)
{
    return  (null_consumer_backup.is_valid);
}
/*******************************************************************************
 *
 *  Function Name : StepScan_Init
 *  Description      : Initialise StepScan at the start of a new search
 *
 *  Parameters     :
 *  Changes         :
 *  Returns          :
 *
 ******************************************************************************/
static void StepScan_Init(void)
{
    DELIVERY_DESC null_del_desc =  {0};

    step_scan_obj.abortSearch = FALSE;
    step_scan_obj.tempDelDesc = null_del_desc;
    step_scan_obj.tempTsRefNetId = 0;
    step_scan_obj.tempTsRefTsId = 0;
    step_scan_obj.currentTableIndex = 0;
    step_scan_obj.tsRefAquired = FALSE;
    step_scan_obj.nitAquired = FALSE;
    step_scan_obj.batAcquired = FALSE;
    step_scan_obj.proceed_stepscan = 0;
    step_scan_obj.num_of_addnl_search_table_slots = 0;
    step_scan_obj.numEntries = 0;
    step_scan_obj.searchTable = NULL;
    step_scan_obj.totalTSfromNIT = 0;
    step_scan_obj.numTSFound = 0;
    step_scan_obj.state = SCAN_INIT;
    step_scan_obj.home_ts_found = FALSE;
    step_scan_obj.prev_hardware_state = HS_STARTUP; /* CQ902200 */
    step_scan_obj.timer_id = INVALID_TIMER_ID;
    step_scan_obj.retry_count = STEPSCAN_MAX_RETRY;
    step_scan_obj.level1_SearchTable = NULL;
    step_scan_obj.level1_numEntries = 0;
    step_scan_obj.level1_CurrentTableIndex = 0;
    /* Each time Load config value to step_scan_obj while start step scan */
    step_scan_obj.tables_to_schedule = f_step_scan_config.tables_to_schedule;
    step_scan_obj.is_signal_monitor_req = f_step_scan_config.is_signal_monitor_req;
    step_scan_obj.is_ber_timer_started = FALSE;
    step_scan_obj.is_tune_req_sent = FALSE;
    memset(&step_scan_obj.home_ts_ref, 0, sizeof(step_scan_obj.home_ts_ref));
}

#ifndef HOME_NETWORK_SCAN
/*******************************************************************************
 *
 *  Function Name : StepScan_UpdateTuningTable
 *  Description      :
 *
 *   attempt to update the entry in the tuning table with a valid delivery desciptor
 *   using the descriptor that we got with the HDI Lock if it is valid.
 *   also send event to application and increment number of TS's found
 *
 *  Parameters     : IN - net_id
 *                          IN - ts_id
 *  Changes         :
 *  Returns          : BOOLEAN,table_updated
 *
 ******************************************************************************/
static BOOLEAN StepScan_UpdateTuningTable(USHORT net_id, USHORT ts_id)
{
    PL_SEARCH_MODE_TS_FOUND ts_found_payload;
    BOOLEAN table_updated = FALSE;

    /* forbidden tag so use the descriptor given to us by the app in the search table */
    if (step_scan_obj.tempDelDesc.tag == (UBYTE)DT_FORBIDDEN)
    {
        if ((table_updated = (TuningTable_UpdateEntry(ts_id, net_id, &(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery)))) == TRUE)
        {
            ts_found_payload.found = step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery ;
        }
    }
    else
    {
        /* not a forbidden tag so use the descriptor we got from the drivers - currently cable signal lock only */
        if ((table_updated = TuningTable_UpdateEntry(ts_id, net_id, &step_scan_obj.tempDelDesc)) == TRUE)
        {
            ts_found_payload.found = step_scan_obj.tempDelDesc;
        }
    }

    if (table_updated == TRUE)
    {
        step_scan_obj.numTSFound++;
    }

    return (table_updated);
}

/*******************************************************************************
*
*  Function Name : Stepscan_IsSdtaScheduled
*  Changes       :
*  Returns       : BOOLEAN, sdta_schedule_status
*
******************************************************************************/
static BOOLEAN Stepscan_IsSdtaScheduled(void)
{
    BOOLEAN sdta_schedule_status = FALSE;
    sdta_schedule_status = (step_scan_obj.tables_to_schedule & HOME_NETWORK_SCAN_SDTA) ? TRUE : FALSE;
    return (sdta_schedule_status);
}
#endif /* HOME_NETWORK_SCAN */

/*******************************************************************************
 *
*  Function Name : Stepscan_IsPATScheduled
*  Changes       :
*  Returns       : BOOLEAN, sdta_schedule_status
*
******************************************************************************/
static BOOLEAN Stepscan_IsPATScheduled(void)
{
    BOOLEAN pat_schedule_status = FALSE;
    pat_schedule_status = (step_scan_obj.tables_to_schedule & HOME_NETWORK_SCAN_PAT) ? TRUE : FALSE;
    return (pat_schedule_status);
}

/*******************************************************************************
*
*  Function Name : Stepscan_IsBATScheduled
*  Changes       :
*  Returns       : BOOLEAN, sdta_schedule_status
*
******************************************************************************/
static BOOLEAN Stepscan_IsBATScheduled(void)
{
    BOOLEAN bat_schedule_status = FALSE;
    bat_schedule_status = (step_scan_obj.tables_to_schedule & HOME_NETWORK_SCAN_BAT) ? TRUE : FALSE;
    return (bat_schedule_status);
}

/*******************************************************************************
 *
 *  Function Name : Stepscan_IsNitScheduled
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
BOOLEAN Stepscan_IsNitScheduled(void)
 {
      BOOLEAN nit_schedule_status = FALSE;
      nit_schedule_status = (step_scan_obj.tables_to_schedule & HOME_NETWORK_SCAN_NIT) ? TRUE : FALSE;
      return (nit_schedule_status);
 }

/*******************************************************************************
 *
 *  Function Name : Stepscan_IsNitAcquired
 *  Description   :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
BOOLEAN Stepscan_IsNitAcquired(void)
{
    BOOLEAN nit_acquisition_status = FALSE;
    nit_acquisition_status = ( (step_scan_obj.nitAquired) && (step_scan_obj.totalTSfromNIT > 0) );
    return (nit_acquisition_status);
}

#ifdef ENABLE_ATSC_SUPPORT
/****************************************************************************
 *
 *  Function Name : StepScan_ProcessTVCT
 *  Description   : Parses the current TVCT for channel definitions, and sends
 *                  them to the application.
 *
 *  Input Params  : [in]ts_ref => Ts Ref of the tuned TS
 *                : [in]xconnection => XConnection on which the TS is tuned
 *  Output Params :
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS StepScan_ProcessTVCT(TRANSPORT_REF* ts_ref,XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL   access;
    STATUS              status = NOT_OK;
    UBYTE *             section;
    DELIVERY_DESC*      current_ts_delivery_desc = NULL;
    SERV_LIST_BUFFER_INFO serv_list_buff_info = {0};
#ifdef CHANNEL_FOUND_EVENT_ROLLBACK
    CHANNEL_INFO channel_info = {{{0}}};
#else
    CHANNEL_INFO_EX channel_info = {{{0}}};
#endif
    UBYTE *             curr_wr_ptr = 0;
    UBYTE *             end_of_buffer = 0;
    USHORT            no_of_services = 0;
    BOOLEAN           is_serv_list_buff_valid = FALSE;


    if((SCAN_REGULAR_SEARCH_IN_PROGRESS == step_scan_obj.state)&&(ts_ref->valid == TRUE))
    {
        /*CQ01491405*/
        /* Get Service List Buffer Info */
        StepScan_GetServiceListBufferInfo(&serv_list_buff_info);

        /*Check service list buffer. If it is NULL dont parse SDTA  for services and only TS found notification will be sent to Engine.*/
        if ( (serv_list_buff_info.buff_ptr != NULL) && (serv_list_buff_info.buff_size > 0))
        {
            is_serv_list_buff_valid = TRUE;
            curr_wr_ptr    = serv_list_buff_info.buff_ptr;
            end_of_buffer  = curr_wr_ptr + serv_list_buff_info.buff_size;
        }
        else
        {
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessTVCT", "Service List Buffer not set by application"));
        }

        if(InitTableAccess(&access,&section,TVCT,ts_ref->transport_stream_id,xconnection) == OK)
        {
            current_ts_delivery_desc = &(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery);
            status = ONDB_AddDeliveryDesc(ts_ref,current_ts_delivery_desc);

            SCAN_DEBUG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                              "StepScan_ProcessTVCT","ONDB_AddDeliveryDesc Status: %d",status));

            status |= SendAppNewDeliveryDescriptor(current_ts_delivery_desc,ts_ref->transport_stream_id,
                                                                           ts_ref->original_network_id);

            if ((status == OK) && (is_serv_list_buff_valid == TRUE))
            {
                do
                {
                    /*Parse the TVCT and notify the services found in the current TVCT section for this TS ID*/
                    ProcessTVCTServices(section,ts_ref->transport_stream_id, &curr_wr_ptr, end_of_buffer , &no_of_services);

                } while (((curr_wr_ptr + sizeof(channel_info)) < end_of_buffer)
                    && (LocateNextSection(&access, &section) == OK));
            }

            CloseTable(&access);
        }

        if (no_of_services > 0)
        {
            /*Sending the TVCT channel definition to APP*/
            status = SendAppNewChannelDefinition(serv_list_buff_info.buff_ptr, no_of_services);
        }
    } /* stepscan in progress */

    (void)StepScan_TuneToNextIndex(NULL);
    return status;
}
#endif

/****************************************************************************
 *
 *  Function Name : StepScan_ProcessSDTActual
 *  Description   : Parses the current SDT for channel definitions, and sends
 *                  them to the application.
 *
 *  Input Params  : NONE
 *  Output Params :
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS StepScan_ProcessSDTActual(TRANSPORT_REF* ts_ref)
{
    DB_ACCESS_CONTROL   access;
    SERVICE_HEADER      service_head;
    SDT_HEADER          sdthead;
    STATUS              status = NOT_OK;
    USHORT              bits_processed = 0;
    UBYTE *             section;
    SERVICE_REF         service_reference;
    BOOLEAN             delivery_sent = FALSE;
    BOOLEAN             is_serv_list_buff_valid = FALSE;
    SERV_LIST_BUFFER_INFO serv_list_buff_info = {0};
#ifdef CHANNEL_FOUND_EVENT_ROLLBACK
    CHANNEL_INFO        channel_info = {{{0}}};
#else
    CHANNEL_INFO_EX     channel_info = {{{0}}};
#endif
    UBYTE *             curr_wr_ptr = 0;
    UBYTE *             end_of_buffer = 0;
    USHORT            no_of_services = 0;

    if ((SCAN_REGULAR_SEARCH_IN_PROGRESS == step_scan_obj.state) ||
        (SCAN_PLP_SEARCH_IN_PROGRESS == step_scan_obj.state))
    {
        if((HS_SIGNAL_LOCKED == Stepscan_GetHardwareState()) && (TRUE == Stepscan_IsSdtaScheduled()))
        {
            /*CQ01491405*/
            /* Get Service List Buffer Info */
            StepScan_GetServiceListBufferInfo(&serv_list_buff_info);

            /*Check if service list buffer. If it is NULL dont parse SDTA  for services and only TS found notification will be sent to Engine.*/
            if ( (serv_list_buff_info.buff_ptr != NULL) && (serv_list_buff_info.buff_size > 0))
            {
                is_serv_list_buff_valid = TRUE;
                curr_wr_ptr    = serv_list_buff_info.buff_ptr;
                end_of_buffer  = curr_wr_ptr + serv_list_buff_info.buff_size;
            }
            else
            {
                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessSDTActual", "Service List Buffer not set by application"));
            }

            channel_info.type_tag = NETWORK_DVB;

            service_reference.transport_stream_id = ts_ref->transport_stream_id;
            service_reference.original_network_id = ts_ref->original_network_id;

            if (InitSdtAccess(&service_reference, SDTA, &access, &section) == OK)
            {
                do
                {   /* Look in each section of the SDT */

                    bits_processed = 0;
                    status = ExtractSdtHeader(section, &bits_processed, &sdthead);
                    if (OK == status)
                    {   /* good header, lets get the service IDs, and names for each service */
                        if(delivery_sent == FALSE)
                        {
                            status = SendAppNewDeliveryDescriptor(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery),
                                                                                                ts_ref->transport_stream_id,
                                                                                                ts_ref->original_network_id);

                            if (status == OK)
                            {
                                delivery_sent = TRUE;
                            }
                        }
                        if ((OK == status) && (delivery_sent == TRUE) && (is_serv_list_buff_valid== TRUE))
                        {
                            /* only parse services after successful sending of delivery descriptor*/
                            channel_info.ch_info.dvb_info.service_ref.transport_stream_id = ts_ref->transport_stream_id;
                            channel_info.ch_info.dvb_info.service_ref.original_network_id = ts_ref->original_network_id;

                            while ( (bits_processed < sdthead.end_of_section) && ((curr_wr_ptr + sizeof(channel_info)) < end_of_buffer) )
                            {
                                /* For Each service... */
                                if (OK == ExtractServiceHeader(section, &bits_processed, &service_head))
                                {
                                    channel_info.ch_info.dvb_info.service_ref.service_id    = service_head.service_id;
                                    channel_info.ch_info.dvb_info.eitsc_flag                = service_head.eit_schedule_flag;
                                    channel_info.ch_info.dvb_info.eitpf_flag                = service_head.eit_present_following_flag;
                                    channel_info.ch_info.dvb_info.free_ca_mode          = service_head.free_ca_mode;
                                    channel_info.ch_info.dvb_info.running_status            = service_head.running_status;

                                    channel_info.type_tag = NETWORK_DVB;

                                    status = GetServiceType(&channel_info.ch_info.dvb_info.service_ref,
                                                                            &channel_info.ch_info.dvb_info.service_type);

                                    status = ProcessServiceTitles(  section,
                                                                                    &channel_info.ch_info.dvb_info.service_ref,
                                                                                    channel_info.ch_info.dvb_info.short_name,
                                                                                    BYTES_DVB_CHANNEL_NAME_LEN,
                                                                                    SERVICE_NAME);

                                    channel_info.ch_info.dvb_info_ex.pseudo_channel_no = INVALID_PSEUDO_CHANNEL_NUMBER;
                                    status = SdtServiceRefToPseudoCh(section, &channel_info.ch_info.dvb_info_ex.service_ref,
                                    &channel_info.ch_info.dvb_info_ex.pseudo_channel_no);
                                    if(status == OK)
                                    {
                                        channel_info.type_tag = NETWORK_DVB_EX;
                                    }

                                    /*ULive01149891*/
                                    status = StepScan_GetGenreAndEpgInfo(&channel_info);
                                    if(status == OK)
                                    {
                                        channel_info.type_tag = NETWORK_DVB_EPG_INFO;
                                    }
                                    memcpy(curr_wr_ptr, &channel_info, sizeof(channel_info));
                                    curr_wr_ptr += sizeof(channel_info);
                                    no_of_services++;
                                    bits_processed = service_head.end_of_service;
                                }
                            }   /* For Each service... */

                            status = OK;
                        }  /* SendAppNewDeliveryDescriptor OK */
                    } /* ExtractSdtHeader OK */
                } while ((OK == status)
                                                && (TRUE == is_serv_list_buff_valid)
                                                && ((curr_wr_ptr + sizeof(channel_info)) < end_of_buffer)
                                                && (LocateNextSection(&access, &section) == OK));

                CloseTable(&access);
            } /* InitSdtAccess OK*/

            if ( no_of_services > 0 )
            {
                /* Post Channel Defination Notification to Application */
                status = SendAppNewChannelDefinition(serv_list_buff_info.buff_ptr, no_of_services);
            }
            /*
            * progress onto next table entry after processing SDT actual
            * Note SDT will be invalidated so no service enquiries can be used after that point
            */
#ifdef HOME_NETWORK_SCAN
            step_scan_obj.proceed_stepscan |= STEPSCAN_BIT_MASK_SDTA;
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ProcessSDTActual","SDTA Acquired, proceed_stepscan=0x%x",
            step_scan_obj.proceed_stepscan));
            StepScan_SearchForHomeTransportStream();
            StepScan_SearchAndAddEntriesFromNIT();
            StepScan_ProcessScanTable(&step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery);
#endif
        }
    } /* stepscan in progress */

    return status;
}

#if defined(LAJV_CBAND) /* Not required for Space TV */
/******************************************************************************
 *
 *  Function Name : APISetTuningTable
 *  Description   : This function will set the pointer to the tunning table
 *                : passed from the EPG.
 *                : it is ok that this is not done within the context of
 *                : service monitor as this fucntion will only be called
 *                : during the initialisation of the application
 *
 *  Parameters    : const USHORT table_entries
 *                :                     - number of elements in tuning_table
 *                : const CHANNEL_DEF *tuning_table
 *                :                     - pointer to tuning table
 *  Modifies      :
 *  Returns       : STATUS
 *
 *****************************************************************************/
STATUS APISetTuningTable(const USHORT table_entries,
                         const CHANNEL_DEF *tuning_table)
{
    STATUS status = ILLEGAL_PARAMETER;

    if((table_entries > 0) && (tuning_table != NULL))
    {
        status = TuningTableEx_SetTuningTable(table_entries, tuning_table);
    }

    return(status);
}
#endif /* LAJV_CBAND */

/****************************************************************************
 *
 *  Function Name : ActionNewBat
 *  Description   :
 *
 *  Input Params  : NONE
 *  Output Params :
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS StepScan_ActionNewBat( void* payload )
{
    payload = payload;  /*to Remove lint warning 715*/
#ifdef HOME_NETWORK_SCAN

    if (TRUE == StepScan_IsSearching())
    {
        if((HS_SIGNAL_LOCKED == Stepscan_GetHardwareState()) && (TRUE == Stepscan_IsBATScheduled()))
        {
            step_scan_obj.proceed_stepscan |= STEPSCAN_BIT_MASK_BAT;
            step_scan_obj.batAcquired = TRUE;
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ActionNewBat",
                "BAT acquired, proceed_stepscan=0x%x", step_scan_obj.proceed_stepscan));

            StepScan_SearchForHomeTransportStream();
            StepScan_SearchAndAddEntriesFromNIT();
            if(Stepscan_CheckToProceedNextEntry())
            {
                (void)StepScan_TuneToNextIndex(NULL);
            }
        }
    }

#endif /*HOME_NETWORK_SCAN*/

    return(OK);
}

/****************************************************************************
 *
 *  Function Name : ActionNewPAT
 *  Description   :
 *
 *  Input Params  : NONE
 *  Output Params :
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS StepScan_ActionNewPat( void* payload )
{
    payload = payload;  /*to Remove lint warning 715*/
    if (TRUE == StepScan_IsSearching())
    {
        if((HS_SIGNAL_LOCKED == Stepscan_GetHardwareState()) && (TRUE == Stepscan_IsPATScheduled()))
        {
            step_scan_obj.patAcquired = TRUE;
            step_scan_obj.proceed_stepscan |= STEPSCAN_BIT_MASK_PAT;
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_ActionNewPat",
                "PAT acquired, proceed_stepscan=0x%x", step_scan_obj.proceed_stepscan));
            if(Stepscan_CheckToProceedNextEntry())
            {
                (void)SendAppNewDeliveryDescriptor(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery),DEFAULT_TS_ID, DEFAULT_NW_ID);
                (void)SendAppTSInfo(&(step_scan_obj.searchTable[step_scan_obj.currentTableIndex].delivery));
                (void)StepScan_TuneToNextIndex(NULL);
            }
        }
    }

    return OK;
}

/******************************************************************************
 *
 *  Function Name : StepScan_IsNULLConsumerOnRequiredFrontend
 *  Description   :This function will check null consumer is on required
 *                :frontend or not.
 *
 *  Parameters    : DELIVERY_DESC* new_delivery : new desc given by app
 *                :
 *  Modifies      :
 *  Returns       : TRUE or FALSE
 *
 *****************************************************************************/
static BOOLEAN StepScan_IsNULLConsumerOnRequiredFrontend(const DELIVERY_DESC* new_delivery)
{
    BOOLEAN ret_val = FALSE;
    if(new_delivery != NULL)
    {
        if(ConvertApiDelTagToCoreTag(new_delivery->tag)== null_consumer_descriptor.tag)
        {
            ret_val = TRUE;
        }
    }

    return ret_val;
}

ULONG GetScheduledTablesFromStepScanObj(void)
{
    return step_scan_obj.tables_to_schedule;
}

XCONNECTION GetXconnectionFromStepScanObj()
{
    return step_scan_obj.xconnection;
}

void  GetTSInfoFromStepScanObj(PL_SEARCH_MODE_TS_STATUS* ts_info)
{
    PL_SIGNAL_QUALITY_XT signal_quality = { /* error_count  */ 1,
                                                                        /* error_window  */ 1,
                                                                        /* signal_level */ 0,
                                                                        /* signal_margin */ 0,
                                                                        /*carrier_noise*/0,
                                                                        /* invalid xconn */ XCONNECTION_INVALID,
                                                                        0} ;
    CORE_CONNECTION *pcc = NULL;
    XC_FRONTEND_PRODUCER *pprod = NULL;
    if(ts_info != NULL)
    {
        if (XCGetCoreConnection(GetXconnectionFromStepScanObj(), &pcc) == OK)
        {
            pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
            ts_info->tables_acquired = 0xFF;
            ts_info->original_network_id = pprod->current_service.original_network_id;
            ts_info->transport_stream_id = pprod->current_service.transport_stream_id;
            ts_info->lock_status = TUNER_NOT_LOCKED;
            if(HS_SIGNAL_LOCKED == Stepscan_GetHardwareState())
            {
                ts_info->lock_status = TUNER_LOCKED;
                if(GetScheduledTablesFromStepScanObj())
                {
                    Stepscan_GetScheduledTableAcquiredList(&ts_info->tables_acquired);
                }
                if(OK == GetSignalStrengthAndQuality(pcc, &signal_quality))
                {
                    memcpy(&ts_info->signal_quality, &signal_quality, sizeof(PL_SIGNAL_QUALITY_XT));
                }
            }
        }
    }
}

#ifdef HOME_NETWORK_SCAN
/*******************************************************************************
 *
 *  Function Name : StepScan_SearchForHomeTransportStream
 *  Description   : Searches for Home TS in the following manner.
 *                  1. Checks if Home TS if found.
 *                  2. Checks if SDTA and NIT/BAT are acquired.
 *                  3. Searches for Home TS in NIT BAT.
 *                  4. Compares Home TS's TS_REF with SDTA TS_REF.
 *                      If it matches we have Home TS
 *
 *
 *  Parameters    : None
 *  Changes       : step_scan_obj.home_ts_found
 *                  step_scan_obj.home_ts_ref
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS StepScan_SearchForHomeTransportStream(void)
{
    ULONG desc_num = 0;
    UBYTE home_ts_buf[6];
    USHORT home_ts_buf_length;
    LINKAGE_REF linkage_ref;
    DESC_INPUT_DATA desc_input;
    STATUS status = OK;
    BOOLEAN search_for_home_ts = FALSE;
    BOOLEAN notify_home_ts = FALSE;
    PL_NOTIFY_HOME_TS_FOUND pl_home_ts_found = {0};
    TABLE_TYPE home_ts_search_table = 0;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_SearchForHomeTransportStream","HomeTSfnd(%d)TsRefAcqd(%d)BatAcqd(%d) NitAcqd(%d)",
            step_scan_obj.home_ts_found,
            step_scan_obj.tsRefAquired,
            step_scan_obj.batAcquired,
            step_scan_obj.nitAquired));

     /* Home TS can be searched in NIT or BAT based on project configuration.
         If Home TS is not already found than only it  needs to be searched from NIT or BAT or both.*/
    if ((TRUE != step_scan_obj.home_ts_found) && (TRUE == step_scan_obj.tsRefAquired))
    {
        /*1. For OCN project the applications sets only the table type mast as NIT and the linkage type as 0xFF as linkage descriptor
                is not sent. When NIT is found considered as Home TS*/
        /*2. For KBW/TC project the applications sets only the table type mast as NIT or BAT and the valid linkage type
                When NIT or BAT is found then check for linkage descriptor to detect the Home TS*/
        /*3. For Sarkar Exp (Indian Cable project)  the applications sets table type mask both NIT & BAT and the linkage type as 0xFF as linkage descriptor
                is not sent. When NIT & BAT is found then considered as Home TS*/
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "StepScan_SearchForHomeTransportStream",
                            "f_step_scan_config.search_table_mask:= 0x%X ",
                           " step_scan_obj.batAcquired = 0x%X",
                           " step_scan_obj.nitAquired  = 0x%X ",
                            "f_step_scan_config.nit_linkage_type  = 0x%X ",
                            "f_step_scan_config.bat_linkage_type=0x%x",
                            "f_step_scan_config.config_scan_type=0x%x",
                            f_step_scan_config.search_table_mask,
                            step_scan_obj.batAcquired ,
                            step_scan_obj.nitAquired ,
                            f_step_scan_config.nit_linkage_type,
                            f_step_scan_config.bat_linkage_type,
                            f_step_scan_config.config_scan_type));

        switch (f_step_scan_config.search_table_mask)
        {
            case STEP_SCAN_SELECT_TABLE_BAT:
                if (TRUE == step_scan_obj.batAcquired)
                {
                    search_for_home_ts = TRUE;
                    home_ts_search_table = BAT;
                    linkage_ref.bat_nit_id = f_step_scan_config.bouquet_id;
                    linkage_ref.linkage_type = f_step_scan_config.bat_linkage_type;
                }
                break;

            case STEP_SCAN_SELECT_TABLE_NIT:
                if (TRUE == step_scan_obj.nitAquired)
                {
                    if (INVALID_LINKAGE_TYPE != f_step_scan_config.nit_linkage_type)
                    {
                        search_for_home_ts = TRUE;
                        home_ts_search_table = NIT;
                        linkage_ref.bat_nit_id = f_step_scan_config.network_id;
                        linkage_ref.linkage_type = f_step_scan_config.nit_linkage_type;
                    }
                    else
                    {
                        /*Notify the HOME TS as no linkage descriptor check required*/
                        notify_home_ts = TRUE;
                    }
                }
                break;

            case (STEP_SCAN_SELECT_TABLE_BAT | STEP_SCAN_SELECT_TABLE_NIT):
                if ((TRUE == step_scan_obj.batAcquired) && (TRUE == step_scan_obj.nitAquired))
                {
                    if ((INVALID_LINKAGE_TYPE == f_step_scan_config.nit_linkage_type) && (INVALID_LINKAGE_TYPE == f_step_scan_config.bat_linkage_type))
                    {   /*Notify the HOME TS as no linkage descriptor check required*/
                        notify_home_ts = TRUE;
                    }
                    else
                    {
                        /*Checking the NIT & BAT both linkage descriptor is not supported as of now. We need to enhance it as on
                         when some project has such requirement.*/
                    }
                }
                break;

            default:
                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StepScan_SearchForHomeTransportStream"," search_table_mask = 0x%x Not supported",
                    f_step_scan_config.search_table_mask));
                break;
        }

    }

    if (TRUE == search_for_home_ts)
    {
        while (OK == status)
        {
            desc_num++;
            desc_input.desc_num = desc_num;
            desc_input.tag = LOCATE_LINKAGE_REF;
            desc_input.type.linkage_ref = &linkage_ref;
            home_ts_buf_length = sizeof(home_ts_buf);
            status = DVBSI_GetDescriptorInfo((DESC_TAG)DT_LINKAGE,home_ts_search_table,0,desc_input,home_ts_buf ,&home_ts_buf_length);
            if (OK == status)
            {
                step_scan_obj.home_ts_ref.transport_stream_id = (USHORT)(((USHORT)home_ts_buf[0]<<8) | home_ts_buf[1]);
                step_scan_obj.home_ts_ref.original_network_id = (USHORT)(((USHORT)home_ts_buf[2]<<8) | home_ts_buf[3]);
                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "StepScan_SearchForHomeTransportStream",
                    "Found Home TS descriptor TS_Ref {0x%X 0x%X}, ",
                    step_scan_obj.home_ts_ref.transport_stream_id,
                    step_scan_obj.home_ts_ref.original_network_id));

                if ((step_scan_obj.home_ts_ref.transport_stream_id == step_scan_obj.tempTsRefTsId) &&
                    (step_scan_obj.home_ts_ref.original_network_id == step_scan_obj.tempTsRefNetId))
                {
                    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "StepScan_SearchForHomeTransportStream",
                        "Home TS descriptor matched with SDTA TS_Ref {0x%X 0x%X}, ",
                        step_scan_obj.home_ts_ref.transport_stream_id,
                        step_scan_obj.home_ts_ref.original_network_id));

                    notify_home_ts = TRUE;
                    break;
                }
            }
        }
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "StepScan_SearchForHomeTransportStream",
                            "No more descriptors. Break"));
    }

    if (TRUE == notify_home_ts)
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_SearchForHomeTransportStream",
                               "Home TS found notify_home_ts = 0x%x",notify_home_ts));

        step_scan_obj.home_ts_ref.transport_stream_id = step_scan_obj.tempTsRefTsId;
        step_scan_obj.home_ts_ref.original_network_id = step_scan_obj.tempTsRefNetId;
        pl_home_ts_found.transport_stream_id = step_scan_obj.home_ts_ref.transport_stream_id;
        pl_home_ts_found.original_network_id = step_scan_obj.home_ts_ref.original_network_id;
        step_scan_obj.home_ts_found = TRUE;

        OSQEasyPost(&pl_home_ts_found,
                    sizeof(PL_NOTIFY_HOME_TS_FOUND),
                    APP_EV_QUEUE,
                    SVM_TASK,
                    APP_TASK,
                    EV_NOTIFY_HOME_TS_FOUND);
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "StepScan_SearchForHomeTransportStream", "Home TS found: 0x%X 0x%X",
            pl_home_ts_found.transport_stream_id,
            pl_home_ts_found.original_network_id));
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_SearchAndAddEntriesFromNIT
 *  Description   : Searches and add new TSes from NIT if they are not already
 *                  found in the Scan table
 *
 *  Parameters    : None
 *  Changes       : step_scan_obj.totalTSfromNIT
 *                  step_scan_obj.searchTable
 *  Returns       : OK -Success, ERROR-if home ts is not found
 *
 ******************************************************************************/
STATUS StepScan_SearchAndAddEntriesFromNIT(void)
{
    USHORT counter = 0;
    USHORT network_id = 0;
    USHORT indx = 0;
    ULONG ret_ev = 0;
    TRANSPORT_REF ts_ref = {0, 0, FALSE};
    STATUS status = ERROR;
    DELIVERY_DESC delivery = {0};
    USHORT temp_num_ts = 0;
    PL_NIT_ACQUIRED_ON_HOME_TS pl_nit_acquired = {0};
    DBM_PL_STEP_SCAN_REMOVE_NIT pl_remove_nit = {0};
    BOOLEAN valid_nit_found = FALSE;
    DBM_PL_SYNC_RETURN dbm_returned_payload = {0, NULL}; /* CQ 872249 Returned payload is filled up by DBM return event */

    /*If Home TS is found we need to update Scan Table with TSes found in Home TS NIT.
      Remember NIT TS entries have to be processed only if NIT is from Home TS*/
    if((step_scan_obj.home_ts_found == TRUE) && (step_scan_obj.nitAquired == TRUE) && (step_scan_obj.totalTSfromNIT == 0))
    {
#ifndef CORE_DVBT2_SUPPORT
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "StepScan_SearchAndAddEntriesFromNIT",
                    "Found Home TS , Looking for more TSes in NIT"));

        status = NumberOfTransportReferences(&step_scan_obj.totalTSfromNIT, NIT);
        if ((status == OK) && (step_scan_obj.totalTSfromNIT != 0))
        {
            for (counter = 0 ; counter < step_scan_obj.totalTSfromNIT ; counter++)
            {
                if (GetTransportReference(counter, &ts_ref, NIT) == OK)
                {
                    if(StepScan_GetDeliveryFromNit(ts_ref, &delivery) == OK)
                    {
                        valid_nit_found = TRUE;
                        (void)StepScan_AddEntry(&delivery);
                    }
                }
            }

            network_id = ExtractNetworkIdFromNitTable();

            if( valid_nit_found == TRUE )
            {
                /*calculate number of nit entries which are not tried*/
                for( indx = 0 ; indx < step_scan_obj.numEntries ; indx++ )
                {
                    if(( step_scan_obj.searchTable[indx].delivery_flags & STEPSCAN_DELIVERY_FOUND_IN_NIT)&&
                    (!(step_scan_obj.searchTable[indx].delivery_flags & STEPSCAN_DELIVERY_TRIED)))
                    {
                        temp_num_ts++;
                    }
                }

                pl_nit_acquired.number_of_new_transports = temp_num_ts;
                pl_nit_acquired.network_id = network_id;

                /*Found the valid NIT, so inform APP about the NIT acquired in home TS*/
                status = OSQEasyPost(&pl_nit_acquired,
                                sizeof(PL_NIT_ACQUIRED_ON_HOME_TS),
                                APP_EV_QUEUE,
                                SVM_TASK,
                                APP_TASK,
                                EV_NIT_ACQUIRED_ON_HOME_TS);

                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_SearchAndAddEntriesFromNIT",
                    "New TS from NIT = %d, Last_scan_index: %d", temp_num_ts, step_scan_obj.numEntries));
            }
            else
            {
                /*Not found the valid NIT, so inform DBM to flush the acquired invalid NIT*/
                step_scan_obj.totalTSfromNIT = 0;
                pl_remove_nit.network_id = network_id;
                status = OSQEasyPostSync(&pl_remove_nit,
                                    sizeof(DBM_PL_STEP_SCAN_REMOVE_NIT),
                                    DBM_EV_QUEUE,
                                    SVM_TASK,
                                    DBM_TASK,
                                    DBM_EV_STEP_SCAN_REMOVE_NIT,
                                    &ret_ev,
                                    &dbm_returned_payload,
                                    sizeof(dbm_returned_payload));

                SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_SearchAndAddEntriesFromNIT",
                    "Found Invalid NIT, inform DBM to flush it"));


            }
        }
#else

        /*To avoid pc lint*/
        dbm_returned_payload = dbm_returned_payload;
        valid_nit_found = valid_nit_found;
        pl_remove_nit = pl_remove_nit;
        delivery = delivery;
        ts_ref = ts_ref;
        ret_ev = ret_ev;
        indx = indx;
        counter = counter;

        /*Post below event if any NIT is acquired*/
        network_id = ExtractNetworkIdFromNitTable();
        pl_nit_acquired.number_of_new_transports = temp_num_ts;
        pl_nit_acquired.network_id = network_id;

        /*Found the valid NIT, so inform APP about the NIT acquired in home TS*/
        status = OSQEasyPost(&pl_nit_acquired,
                        sizeof(PL_NIT_ACQUIRED_ON_HOME_TS),
                        APP_EV_QUEUE,
                        SVM_TASK,
                        APP_TASK,
                        EV_NIT_ACQUIRED_ON_HOME_TS);
#endif
    }
    return status;
}

#endif /*HOME_NETWORK_SCAN*/

/*******************************************************************************
 *
 *  Function Name : SetNetworkSearchConfiguration
 *  Description   : Sets the configuration required for performing a step scan.
 *
 *  Parameters    : config - Pointer to a structure which contains the network
 *                  search configuration
 *  Changes       : step_scan_obj.totalTSfromNIT
 *                  step_scan_obj.searchTable
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS SetNetworkSearchConfiguration(NETWORK_SEARCH_CONFIG *config)
{
    STATUS status = OK;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetNetworkSearchConfiguration", "config->tag=%d", config->tag));

    f_step_scan_config.is_signal_monitor_req = config->is_signal_monitor_req;
    switch (config->tag)
    {
        case HOME_TS_PARAMS_TAG:
            if (config->type.home_ts_params.home_ts_search_table == NIT)
            {
                f_step_scan_config.search_table_mask |= STEP_SCAN_SELECT_TABLE_NIT;
                f_step_scan_config.network_id = config->type.home_ts_params.bat_nit_id;
                f_step_scan_config.nit_linkage_type = config->type.home_ts_params.linkage_type;
            }
            else if (config->type.home_ts_params.home_ts_search_table == BAT)
            {
                f_step_scan_config.search_table_mask |= STEP_SCAN_SELECT_TABLE_BAT;
                f_step_scan_config.bouquet_id = config->type.home_ts_params.bat_nit_id;
                f_step_scan_config.bat_linkage_type = config->type.home_ts_params.linkage_type;
            }
            break;

                /* CQ768978: to configure list of tables to be scheduled, from engine during stepscan */
        case STEP_SCAN_TABLES_TAG:
            f_step_scan_config.tables_to_schedule = config->type.step_scan_tables;
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetNetworkSearchConfiguration","f_step_scan_config.tables_to_schedule: 0x%X",
                          f_step_scan_config.tables_to_schedule));
            break;

        case STEP_SCAN_TYPE_TAG:
            f_step_scan_config.config_scan_type = config->type.config_scan_type;
            break;

        case STEP_SCAN_NETWORK_TYPE_TAG:
            f_step_scan_config.is_home_nw_scan = config->type.is_home_nw_scan;
            break;

        case STEP_SCAN_SERV_LIST_BUFF_TAG:
            f_step_scan_config.serv_list_buff_info.buff_ptr  = config->type.serv_list_buff_info->buff_ptr;
            f_step_scan_config.serv_list_buff_info.buff_size = config->type.serv_list_buff_info->buff_size;

             XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "SetNetworkSearchConfiguration","f_step_scan_config.serv_list_buff_info.buff_ptr=%lu , f_step_scan_config.serv_list_buff_info.buff_size =%lu",
                          f_step_scan_config.serv_list_buff_info.buff_ptr,
                          f_step_scan_config.serv_list_buff_info.buff_size));
            break;
        default:
            status = ILLEGAL_PARAMETER;
            break;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : Stepscan_SetHardwareState
 *  Description   : Sets the previous hardware state in stepscan object.
 *
 *  Parameters    : hardware_state
 *
 *  Returns       : none
 *
 ******************************************************************************/
void Stepscan_SetHardwareState(HARDWARE_STATE hardware_state)
{
    step_scan_obj.prev_hardware_state = hardware_state;
}

/*******************************************************************************
 *
 *  Function Name : Stepscan_UpdateHardwareState
 *  Description   : Gets the previous hardware state in stepscan object.
 *
 *  Parameters    : void
 *
 *  Returns       : hardware_state
 *
 ******************************************************************************/
HARDWARE_STATE Stepscan_GetHardwareState(void)
{
    return (step_scan_obj.prev_hardware_state);
}

/*******************************************************************************
 *
 *  Function Name : Stepscan_ClearTimer
 *  Description   : Clears the timer id in stepscan object.
 *
 *  Parameters    : void
 *
 *  Returns       : none
 *
 ******************************************************************************/
void Stepscan_ClearTimer(void)
{
    STATUS status = NOT_OK;

    if(INVALID_TIMER_ID != step_scan_obj.timer_id)
    {
        status = TimerClearTimerEx(OSGetTaskID(), step_scan_obj.timer_id);
        if(OK == status)
        {
            step_scan_obj.timer_id = INVALID_TIMER_ID;
            if(TRUE == step_scan_obj.is_ber_timer_started)
            {
                step_scan_obj.is_ber_timer_started = FALSE;
            }
        }
        else
        {
            SCAN_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"Stepscan_ClearTimer",
                                                            "TimerClearTimerEx FAILED ret stat %u",status));
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : StepScan_GetGenreAndEpgInfo
 *  Description   : Gets genre and epg info from SDT
 *
 *  Parameters    : void
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS StepScan_GetGenreAndEpgInfo(void *channel)
{
    STATUS status = NOT_OK;
#ifndef CHANNEL_FOUND_EVENT_ROLLBACK
    EPG_INFO_FROM_SDT   epg_info = {0};
    CHANNEL_INFO_EX *channel_info = (CHANNEL_INFO_EX*) (channel);

    channel_info->ch_info.dvb_info_epg.xtv_record_replay_info = 0;
    (void)GetSDTRecordReplayAccessInfo(&(channel_info->ch_info.dvb_info_epg.service_ref),
                                    &(channel_info->ch_info.dvb_info_epg.xtv_record_replay_info));

    memset(&epg_info, 0, sizeof(EPG_INFO_FROM_SDT));
    (void)GetSDTEpgInformation(&(channel_info->ch_info.dvb_info_epg.service_ref), &epg_info);
    channel_info->ch_info.dvb_info_epg.num_of_genres = epg_info.num_of_genres;
    if(epg_info.num_of_genres > 0 && epg_info.num_of_genres <= BYTES_SERVICE_GENRE_LENGTH)
    {
        memcpy(channel_info->ch_info.dvb_info_epg.service_genre_bytes,
            epg_info.service_genre_bytes,
            epg_info.num_of_genres);
    }

    if(channel_info->ch_info.dvb_info_epg.xtv_record_replay_info > 0 || epg_info.num_of_genres > 0)
    {
        status = OK;
    }
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_NotifySearchProgress
 *  Description   :
 *
 *  Parameters    : void
 *
 *  Returns       : none
 *
 ******************************************************************************/
static STATUS StepScan_NotifySearchProgress(void)
{
    STATUS status = NOT_OK;
    STATUS api_status = ERROR;
    ULONG ret_ev = ERROR;
    APP_PL_SYNC_RETURN ret_pl = {NOT_OK};
    PL_NETWORK_SEARCH_MODE_PROGRESS pld_network_search = { PROGRESS_TYPE_NONE };
    SERV_LIST_BUFFER_INFO serv_list_buff_info = {0};

    pld_network_search.progress_type = StepScan_GetProgressType();

    /*CQ1736388*/
    /*Only of service list buffer is registered by Engine,then post to AppTask with infinite timeout as
    Engine needs to parse the buffer and only then SVM will proceed to the next entry.
    In case service scan is not required, the buffer will not be set by Engine and SVM will post progress
    event with finite timeout.The sync post in this case will prevent possible deadlock between Apptask and
    SVM task.*/
    StepScan_GetServiceListBufferInfo(&serv_list_buff_info);

    if (serv_list_buff_info.buff_ptr == NULL)
    {
        status = OSQEasyPostSync(&pld_network_search,
                               sizeof(PL_NETWORK_SEARCH_MODE_PROGRESS),
                               APP_EV_QUEUE,
                               SVM_TASK,
                               APP_TASK,
                               EV_NETWORK_SEARCH_MODE_PROGRESS,
                               &ret_ev,
                               &ret_pl,
                               sizeof(ret_pl));
    }
    else
    {
        status = OSQEasyPostSyncTimeout(&pld_network_search,
                               sizeof(PL_NETWORK_SEARCH_MODE_PROGRESS),
                               APP_EV_QUEUE,
                               SVM_TASK,
                               APP_TASK,
                               EV_NETWORK_SEARCH_MODE_PROGRESS,
                               &ret_ev,
                               &ret_pl,
                               sizeof(ret_pl),
                               OS_NO_TIMEOUT);
    }

    if(status == OK)
    {
        api_status = ret_pl.status;
    }

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_NotifySearchProgress",
            "pld_network_search.progress_type=%d api_status=%d", pld_network_search.progress_type, api_status));
    return (api_status);
}

/*******************************************************************************
 *
 *  Function Name : StepScan_IsConfigScanDvbT2
 *  Description   : Gets the scan type configured by application
 *
 *  Parameters    : void
 *
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN StepScan_IsConfigScanDvbT2(void)
{
    BOOLEAN dvbT2Scan = FALSE;

    if(f_step_scan_config.config_scan_type == CONFIG_SCAN_TYPE_DVB_T2)
    {
        dvbT2Scan = TRUE;
    }
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_IsConfigScanDvbT2","dvbT2Scan=%d", dvbT2Scan));
    return dvbT2Scan;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_Level1_FreeScanTable
 *  Description   : free level1 scan table memory
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS StepScan_Level1_FreeScanTable(void)
{
    STATUS status = NOT_OK;
    if(scan_table_level1_tag != NULL)
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_Level1_FreeScanTable","scan_table_level1_tag=0x%x", scan_table_level1_tag));

        status = CMIMemoryRelease(&scan_table_level1_tag);
        scan_table_level1_tag = NULL;
        step_scan_obj.level1_SearchTable = NULL;
    }
    return status;
}

#ifdef CORE_DVBT2_SUPPORT
/*******************************************************************************
 *
 *  Function Name : StepScan_Level1_StartScan
 *  Description   : Starts DVBT2 Level1 scan
 *
 *  Parameters    : void *pld
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS StepScan_Level1_StartScan(void *pld)
{
    SVM_PL_STEP_SCAN_START_SEARCH* payload = (SVM_PL_STEP_SCAN_START_SEARCH*)pld;
    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc = NULL;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_Level1_StartScan","started"));
    status = XCGetCoreConnection(payload->xconnection, &pcc);
    if(pcc != NULL)
    {
        status = StepScan_Level1_CreateScanTable(payload->num_entries, payload->search_table);

        step_scan_obj.level1_numEntries = payload->num_entries;
        step_scan_obj.level1_CurrentTableIndex = 0;
        step_scan_obj.xconnection = payload->xconnection;
        /* TBD: Below param can be obtained from scan config param API*/
        step_scan_obj.state = SCAN_L1_SEARCH_IN_PROGRESS;

        SetDigitalTuneType(pcc, DIGITAL_TUNE_L1);
        (void)StepScan_Level1_NotifyStart();
        StepScan_Level1_ProcessFirstTableEntry();
    }
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_Level1_StartScan","status=%d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_Level1_ProcessFirstTableEntry
 *  Description   : Processes the first table entry of level1 scan table
 *
 *  Parameters    : void
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void StepScan_Level1_ProcessFirstTableEntry(void)
{
    BOOLEAN stillGoing = TRUE;
    STATUS status = ERROR;
    PL_NETWORK_SEARCH_MODE_PROGRESS pld_network_search = {PROGRESS_TYPE_NONE};

    while (stillGoing == TRUE)
    {
        if (StepScan_CheckSearchComplete() == SCAN_L1_SEARCH_IN_PROGRESS)
        {
            pld_network_search.progress_type = StepScan_GetProgressType();
            status = OSQEasyPost(&pld_network_search,
                         sizeof(PL_NETWORK_SEARCH_MODE_PROGRESS),
                         APP_EV_QUEUE,
                         SVM_TASK,
                         APP_TASK,
                         EV_NETWORK_SEARCH_MODE_PROGRESS);

            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_Level1_ProcessFirstTableEntry",
                            "level1_CurrentTableIndex=%u", step_scan_obj.level1_CurrentTableIndex));
            status = TuneToTransportStreamLevel1(&(step_scan_obj.level1_SearchTable[step_scan_obj.level1_CurrentTableIndex]), step_scan_obj.xconnection);
            if(status == OK)
            {
                stillGoing = FALSE;
            }
            else
            {
                /* invalid delivery desc so try next entry in the table */
                StepScan_Level1_FindNextIndexToTune();
            }
        }
        else
        {
            stillGoing = FALSE;
            StepScan_StopScan();
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : StepScan_Level1_ProcessNextTableEntry
 *  Description   : Processes the next table entry of level1 scan table
 *
 *  Parameters    : void
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void StepScan_Level1_ProcessNextTableEntry(void)
{
    BOOLEAN stillGoing = TRUE;
    STATUS status = ERROR;

    while (stillGoing == TRUE)
    {
        if (StepScan_CheckSearchComplete() == SCAN_L1_SEARCH_IN_PROGRESS)
        {
            status = StepScan_NotifySearchProgress();
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_Level1_ProcessNextTableEntry",
                        "level1_CurrentTableIndex=%u", step_scan_obj.level1_CurrentTableIndex));
            status = TuneToTransportStreamLevel1(&(step_scan_obj.level1_SearchTable[step_scan_obj.level1_CurrentTableIndex]), step_scan_obj.xconnection);
            if(status == OK)
            {
                stillGoing = FALSE;
            }
            else
            {
                /* invalid delivery desc so try next entry in the table */
                StepScan_Level1_FindNextIndexToTune();
            }
        }
        else
        {
            stillGoing = FALSE;
            StepScan_StopScan();
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : StepScan_Level1_CreateScanTable
 *  Description   : Creates the level1 step scan table
 *
 *  Parameters    : IN:num_of_entries,search_table
 *  Changes       : num_of_entries, search_table
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS StepScan_Level1_CreateScanTable(USHORT num_of_entries, const DELIVERY_DESC *search_table)
{
    STATUS status = NOT_OK;
    USHORT indx = 0;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_Level1_CreateScanTable","num_of_entries=%d", num_of_entries));
    if (CMIMemoryRequest(&scan_table_level1_tag, NO_DISCARD, (num_of_entries * sizeof(DELIVERY_DESC))) == OK)
    {
        if (CMIMemoryLock(scan_table_level1_tag, (void**)&step_scan_obj.level1_SearchTable) == OK)
        {
            for(indx=0 ; indx<num_of_entries ; indx++)
            {
                (void)memcpy((void *)&(step_scan_obj.level1_SearchTable[indx]), &search_table[indx], sizeof(DELIVERY_DESC));
                step_scan_obj.level1_SearchTable[indx].tag = ConvertApiDelTagToCoreTag(step_scan_obj.level1_SearchTable[indx].tag);
                status = OK;
            }
        }
        else
        {
            (void)CMIMemoryRelease(&scan_table_level1_tag);
            scan_table_level1_tag = NULL;
        }
    }
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_Level1_CreateScanTable","status=%d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_Level1_FrontEndLocked
 *  Description   : Processes the front end locked event for stepscan
 *
 *  Parameters    : void *payload
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS StepScan_Level1_FrontEndLocked(void *payload)
{
    HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT *pld = (HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT *)payload;
    STATUS status = NOT_OK;
    PLP_INFO plp_info = {0};
    CORE_CONNECTION *pcc = NULL;
    XC_FRONTEND_PRODUCER * pprod=NULL;
    DIGITAL_TUNE_TPS tps_info;

    if(XCGetCoreConnection(pld->xconnection, &pcc) == OK)
    {
        pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
        if((ULONG)pld->tag == pprod->tune_request_qualifier)
        {
            if((GetDigitalTunePlpList(pcc, &plp_info) == OK) &&
                (GetDigitalTuneTps(pcc, &tps_info) == OK))
            {
                StepScan_PLP_ResetTable();
                if(StepScan_PLP_PrepareScanTable(&plp_info, &tps_info) == OK)
                {
                    StepScan_PLP_StartScan(pcc);
                    status = OK;
                }
            }
            else
            {
                status = OK;
                StepScan_Level1_FindNextIndexToTune();
                StepScan_Level1_ProcessNextTableEntry();
            }
        }
        else
        {
            SCAN_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"StepScan_Level1_FrontEndLocked","tune_request_qualifier mismatch"));
        }
    }

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_Level1_FrontEndLocked","status=%d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_Level1_FrontEndNotLocked
 *  Description   : Processes the front end not locked event for stepscan
 *
 *  Parameters    : void *payload
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS StepScan_Level1_FrontEndNotLocked(void *payload)
{
    HDI_PL_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT *pld = (HDI_PL_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT *)payload;
    CORE_CONNECTION *pcc = NULL;
    XC_FRONTEND_PRODUCER * pprod=NULL;
    STATUS status = NOT_OK;

    if(XCGetCoreConnection(pld->xconnection, &pcc) == OK)
    {
        pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
        if((ULONG)pld->tag == pprod->tune_request_qualifier)
        {
            StepScan_Level1_FindNextIndexToTune();
            StepScan_Level1_ProcessNextTableEntry();
            status = OK;
        }
        else
        {   /*wait indefinitely until tune_request_qualifier matches with payload tag */
            SCAN_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,"StepScan_Level1_FrontEndNotLocked",
                       "tag=%d tune_request_qualifier=%d", pld->tag, pprod->tune_request_qualifier));
        }
    }
    else
    {
        SCAN_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"StepScan_Level1_FrontEndNotLocked",
                                                                                "XCGetCoreConnection() failed"));
    }
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_Level1_FrontEndNotLocked","status=%d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_Level1_ResumeScan
 *  Description   : Resumes the level1 scan
 *
 *  Parameters    : void
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void StepScan_Level1_ResumeScan(void)
{
    CORE_CONNECTION *pcc = NULL;

    (void)XCGetCoreConnection(step_scan_obj.xconnection, &pcc);
    if(step_scan_obj.abortSearch != TRUE)
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_Level1_ResumeScan","Resume L1 scan"));
        step_scan_obj.state = SCAN_L1_SEARCH_IN_PROGRESS;
        SetDigitalTuneType(pcc, DIGITAL_TUNE_L1);
        StepScan_Level1_FindNextIndexToTune();
        StepScan_Level1_ProcessNextTableEntry();
    }
}

/*******************************************************************************
 *
 *  Function Name : StepScan_Level1_FindNextIndexToTune
 *  Description   : Increments the level1 CurrentTableIndex
 *
 *  Parameters    : void
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void StepScan_Level1_FindNextIndexToTune(void)
{
    step_scan_obj.level1_CurrentTableIndex++;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_Level1_IsScanComplete
 *  Description   :
 *
 *  Parameters    : void
 *
 *  Returns       : none
 *
 ******************************************************************************/
static BOOLEAN StepScan_Level1_IsScanComplete(void)
{
    BOOLEAN complete = FALSE;
    if(step_scan_obj.level1_CurrentTableIndex >= step_scan_obj.level1_numEntries)
    {
        complete = TRUE;
    }
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_Level1_IsScanComplete","complete=%d", complete));
    return complete;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_Level1_NotifyStart
 *  Description   : Notifies the stepscan start event to application
 *
 *  Parameters    : void
 *
 *  Returns       : none
 *
 ******************************************************************************/
static STATUS StepScan_Level1_NotifyStart(void)
{
    STATUS status = NOT_OK;

    status = OSQEasyPost(NULL,
                     0,
                     APP_EV_QUEUE,
                     SVM_TASK,
                     APP_TASK,
                     EV_NETWORK_SEARCH_MODE_START);

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_Level1_NotifyStart","status=%d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_PLP_IsScanComplete
 *  Description   :
 *
 *  Parameters    : void
 *
 *  Returns       : none
 *
 ******************************************************************************/
static BOOLEAN StepScan_PLP_IsScanComplete(void)
{
    BOOLEAN complete = FALSE;

    if(step_scan_obj.currentTableIndex >= step_scan_obj.numEntries)
    {
        complete = TRUE;
    }
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_PLP_IsScanComplete","complete=%s", complete?"TRUE":"FALSE"));
    return complete;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_PLP_StartScan
 *  Description   : Starts the level2 scan
 *
 *  Parameters    : void
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void StepScan_PLP_StartScan(CORE_CONNECTION *pcc)
{

    if(step_scan_obj.abortSearch != TRUE)
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_PLP_StartScan","Start PLP scan"));
        step_scan_obj.state = SCAN_PLP_SEARCH_IN_PROGRESS;
        SetDigitalTuneType(pcc, DIGITAL_TUNE_PLP);
        StepScan_ProcessNextTableEntry();
    }
}

/*******************************************************************************
 *
 *  Function Name : StepScan_PLP_PrepareScanTable
 *  Description   : Prepares the level2 scan table
 *
 *  Parameters    : plp_info, tps_info
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS StepScan_PLP_PrepareScanTable(PLP_INFO *plp_info, DIGITAL_TUNE_TPS *tps_info)
{
    STATUS status = NOT_OK;
    USHORT indx = 0;
    DELIVERY_DESC delivery = {0};

    if((plp_info->num_plp - plp_info->num_common_plp) > 0)
    {
        for(indx = plp_info->num_common_plp; indx < plp_info->num_plp; indx++)
        {
            delivery.tag = (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM;
            delivery.network.t2_terrestrial.frequency       = step_scan_obj.level1_SearchTable[step_scan_obj.level1_CurrentTableIndex].network.t2_terrestrial.frequency;
            delivery.network.t2_terrestrial.bandwidth       = step_scan_obj.level1_SearchTable[step_scan_obj.level1_CurrentTableIndex].network.t2_terrestrial.bandwidth;
            delivery.network.t2_terrestrial.plp_id              = plp_info->plp_ids[indx];
            delivery.network.t2_terrestrial.siso_miso       = DTTVConvertHDIToApiIOMode(tps_info->tps.dvbt2.io_mode);
            delivery.network.t2_terrestrial.guard_interval  = DTTVConvertHDIToApiGuardInterval(tps_info->tps.dvbt2.guard);
            delivery.network.t2_terrestrial.transmission_mode = DTTVConvertHDIToApiCarrierMode(tps_info->tps.dvbt2.carrier_mode);
            /*Other TPS parameters from "tps_info" are not mandatory so ignoring them */

            status = StepScan_AddEntry(&delivery);
        }
    }
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_PLP_PrepareScanTable","status=%d",status ));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StepScan_PLP_ResetTable
 *  Description   : Resets the level2 scan table
 *
 *  Parameters    : void
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void StepScan_PLP_ResetTable(void)
{
    step_scan_obj.numEntries = 0;
    step_scan_obj.currentTableIndex = 0;
    step_scan_obj.num_of_addnl_search_table_slots = 0;
    step_scan_obj.searchTable = NULL;
    (void)StepScan_FreeScanTable();
}

/*******************************************************************************
 *
 *  Function Name : StepScan_UpdateT2ScanState
 *  Description   : Checks whether T2 scan is complete
 *
 *  Parameters    : void
 *
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static STEP_SCAN_STATE StepScan_UpdateT2ScanState( void )
{
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_UpdateT2ScanState","step_scan_obj.state=%d", step_scan_obj.state));
    switch(step_scan_obj.state)
    {
        case SCAN_L1_SEARCH_IN_PROGRESS:
            if(StepScan_Level1_IsScanComplete() == TRUE)
            {
                step_scan_obj.state = SCAN_SEARCH_COMPLETED;
            }
        break;

        case SCAN_PLP_SEARCH_IN_PROGRESS:
            if(StepScan_PLP_IsScanComplete() == TRUE)
            {
                if(StepScan_Level1_IsScanComplete() != TRUE)
                {
                    /* PLP scan is complete but L1 is not yet complete,resume L1 scan */
                    step_scan_obj.state = SCAN_PLP_SEARCH_COMPLETED;
                }
                else
                {
                    /* Both L1 and PLP are complete */
                    step_scan_obj.state = SCAN_SEARCH_COMPLETED;
                }
            }
        break;

     /* In case of DVBT2 MFN and DVBT2 FTA control comes here*/
        case SCAN_REGULAR_SEARCH_IN_PROGRESS:
            if ((step_scan_obj.currentTableIndex >= step_scan_obj.numEntries)
#ifndef HOME_NETWORK_SCAN
              ||((step_scan_obj.totalTSfromNIT > 0) && (step_scan_obj.numTSFound >= step_scan_obj.totalTSfromNIT))
#endif
            )
            {
                step_scan_obj.state = SCAN_SEARCH_COMPLETED;
            }
        break;

        default:
        break;

    }
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_UpdateT2ScanState",
                                        "step_scan_obj.state=%d",step_scan_obj.state));

    return (step_scan_obj.state);
}

/*******************************************************************************
 *
 *  Function Name : StepScan_GetProgressType
 *  Description   :
 *
 *  Parameters    : void
 *
 *  Returns       : none
 *
 ******************************************************************************/
static SCAN_PROGRESS_EVENT_TYPE StepScan_GetProgressType(void)
{
    SCAN_PROGRESS_EVENT_TYPE progress_type = PROGRESS_TYPE_NONE;

    switch(step_scan_obj.state)
    {
        case SCAN_L1_SEARCH_IN_PROGRESS:
        progress_type = PROGRESS_TYPE_LEVEL1;
        break;

        case SCAN_PLP_SEARCH_IN_PROGRESS:
        progress_type = PROGRESS_TYPE_PLP;
        break;

        case SCAN_REGULAR_SEARCH_IN_PROGRESS:
        progress_type = PROGRESS_TYPE_NONE;
        break;

        default:
        break;
    }
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StepScan_GetProgressType","progress_type=%d", progress_type));
    return(progress_type);
}

#else /*CORE_DVBT2_SUPPORT*/

static STATUS StepScan_Level1_StartScan(void *pld)
{
    return NOT_OK;
}

static STATUS StepScan_Level1_FrontEndLocked(void *payload)
{
    return NOT_OK;
}

static STATUS StepScan_Level1_FrontEndNotLocked(void *payload)
{
    return NOT_OK;
}

static SCAN_PROGRESS_EVENT_TYPE StepScan_GetProgressType(void)
{
    return(PROGRESS_TYPE_NONE);
}

static STEP_SCAN_STATE StepScan_UpdateT2ScanState(void)
{
    return (SCAN_IDLE);
}

static void StepScan_Level1_ResumeScan(void)
{

}

#endif /*CORE_DVBT2_SUPPORT*/

