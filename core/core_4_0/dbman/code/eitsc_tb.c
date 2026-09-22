/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: Event Information Schedule Table
*  File Name           :  eitsc_tb.c
*  Author              :  Chris  Power
*  Originated          :  26/7/01
*
*  Description         :  Initialisation and internal methods of EIT-SCH.
*                         This is a common table, acquired only in one
*                         xconnection (normally live_viewing).
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.23  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:54:44  $
*
******************************************************************************/
/* Standard includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "device.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apidbm.h"
#include "apiinit.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apievent.h"
#include "apicdb.h"
#include "apisvm.h"
#include "apitype.h"

/* Intermodule includes */
#include "coretask.h"
#include "hufevent.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "xt_t048.h"
#include "sienq.h"
#include "dbconfig.h"
#include "huffman.h"
#include "ca_core.h"
#include "enqutils.h"
#include "cmi_cmm.h"
#include "crcommon.h"
#ifdef ENABLE_EITDB_SUPPORT
#include "eitdb_norm.h"
#endif
#include "si_nq.h"
#include "eitscan.h"
#ifdef CDB_USED
#include "cdb.h"
#include "cdbevent.h"
#endif


#ifdef EITSC_FAST_LOAD
#include "eitscfl.h"
#endif

#include "xconn.h"
#include "coredbg.h"
#include "core_cfg.h"


/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "freelist.h"
#include "eitsc_st.h"
#if (defined (ENABLE_EITPF_OTHERS_SUPPORT) || defined (EITSC_OPEN_FILTER_MONITORING))
#include "ts_db.h"
#include "svc_db.h"
#include "eit_db.h"
#endif /* ENABLE_EITPF_OTHERS_SUPPORT/EITSC_OPEN_FILTER_MONITORING */
#include "eitsc_tb.h"

#include "eitdata.h"
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
#include "eitpfo_tb.h"
#endif /* ENABLE_EITPF_OTHERS_SUPPORT*/
#include "allocwdg.h"

#ifndef CORE_DISABLE_DVBSI
/* Changed so as to link to number of Schedule Sub tables  */
#define MAX_NUM_EIT_SCHED_SERVICES  NUM_OF_EIT_SC_SUB_TABLES

/* used calculate the number of events we can store given the current memory setup */
#define EIT_AVERAGE_EVENT_SIZE ((EIT_EVT_NVOD_SIZE + EIT_EVT_NORM_SIZE + \
                                (EIT_100_AV_NAME_LEN_SEED / 100)) / 3)


static void NewTransportStreamEITSC(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteEITSC(TABLE *self, SUB_TABLE *sub_table);
static UBYTE GetEitScTableId(TABLE *self, SUB_TABLE *sub_table);
static USHORT GetEitScTimeout(TABLE *self, SUB_TABLE *sub_table);
static EIT_SCHED_DAYS GetMax4Days(TABLE *self);
static void ReacquireAllEITSC(TABLE *self);
static BOOLEAN AddSubTableEITSC(TABLE *self, SUB_TABLE *sub_table, EIT_SCHED_DAYS days);
static SUB_TABLE * RemoveEitScSubTable(TABLE *self, TID_EXTENSIONS *tid_extensions, EIT_SCHED_DAYS days);
static STATUS DisableServiceEITSC(TABLE *self, SERVICE_REF *service_ref);
static STATUS DisableAllServicesEITSC(TABLE *self);
static void CalculateEventSegments(TABLE *self);
static BOOLEAN CalculateSubTableSegment(EIT_SCHED_DAYS days, unsigned int suggested_max_stored_events, UBYTE *end_sub_table_segment);
static void ScheduleTableEITSC(TABLE *self, XCONNECTION xconnection);
static void DescheduleTableEITSC(TABLE *self, XCONNECTION xconnection);
EITSC_FLASH_ACCESS EitScGetFlashState(void);
static STATUS EitscAddServiceSubtable(TABLE *self, SERVICE_REF *service_ref, EIT_SCHED_DAYS days);
static TABLE *EitScMatchTableId(USHORT table_id);
static STATUS EnableServiceEITSC(TABLE *self, SERVICE_REF *service_ref);
static BOOLEAN CheckIfSubtableCanBeScheduled(SUB_TABLE *sub_table,EIT_SCHED_DAYS days);
static void EitscSubtableDecideInitialPriority(TABLE_EIT_SC *self, SUB_TABLE *sub_table);
static void EitscScheduleTable(TABLE *self, XCONNECTION commn_xconn);
static void EitscScheduleSubtablesOthers(TABLE_EIT_SC *self, TRANSPORT_REF *current_ts_ref);
static void EitscScheduleSubtablesActual(TABLE_EIT_SC *self, TRANSPORT_REF *current_ts_ref);
static UBYTE GetEitScOthersTableID(EIT_SCHED_DAYS days);

extern STATUS SvmGetManualTuneDeliveryDesc(DELIVERY_DESC *delivery_desc);
extern BOOLEAN XCIsIPFrontEndProducer(XCONNECTION xconn);
extern BOOLEAN XCIsIPMEProducer(XCONNECTION xconn);

#ifdef CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS
extern SERVICE_REF registered_home_ts[MAX_NUM_OF_HOME_TS_REGISTERED];
extern UBYTE num_of_ts_id_registered;
#endif /* CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS */

#ifdef CORE_EIT_DBG
extern ULONG f_EIT_memory_usage;
extern ULONG f_EIT_current_allowed_mem_usage;
#endif

#ifdef HOME_TS_FROM_DEFAULT_ENTRY_POINT
extern USHORT default_home_network_id ;
extern USHORT default_home_transport_id;
#endif

#ifdef EITSC_FLASH_STORAGE
static EITSC_FLASH_ACCESS flash_state = FLASH_NOT_ACCESSING;
#endif

extern ULONG g_number_eit_sched_sub_tables;

#ifdef EITSC_FAST_LOAD
static void UpdateSubTableStatus(EIT_SCHED_DAYS days);
static void GlobalSubTableCompleteEITSC(TABLE *self, SUB_TABLE *sub_table);
void ScheduleSubTables(void);
static void EitscStartMonitoring(void);
extern BOOLEAN CLIENT_IsWaitForFastLoadCompleteOnBootUp(void);
extern BOOLEAN CLIENT_IsNotifyFastLoadCompleteOnBootUp(void);
extern STATUS CLIENT_FastLoadCompleteDays(EIT_SCHED_DAYS *fast_load_days);
BOOLEAN CheckAndNotifyFastLoadComplete(EIT_SCHED_DAYS days);
#ifdef EIT_PERIODIC_FAST_LOAD
extern void SetPeriodicEITFastLoadScheduleTimer(void);
#endif
#else /* #ifdef EITSC_FAST_LOAD */
static BOOLEAN CalculateIfDayInSubTable(SUB_TABLE *sub_table, EIT_SCHED_DAYS days);
#endif /* #ifdef EITSC_FAST_LOAD */

#ifdef EITSC_OPEN_FILTER_MONITORING
static void FlushSvcDataEitsc(void);
static void FlushEitscDbData(void);
static SVC_DATA_EITSC* PopSvcDataEitsc(void);
static void PushSvcDataEitsc(SVC_DATA_EITSC *svc_data_eitsc);
static EITSC_DB_DATA* PopEitscDbData(void);
static void PushEitscDbData(EITSC_DB_DATA *svc_data_eitsc);
static void EitscDbAddServiceSubtable(SUB_TABLE_EIT_SC *sub_table);
static void EitscDbRemoveServiceSubtable(SUB_TABLE_EIT_SC *sub_table);
static void EitscDbRemoveAllServiceSubtable(void);
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */

#if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING)
static SUB_TABLE *EitscAddOpenFilterSubtable(TABLE *self, UBYTE table_id, EIT_SCHED_DAYS days);
static void EitscRemoveOpenFilterSubtable(TABLE *self, UBYTE table_id);
static void EitscDisableOpenFilterSubtable(TABLE *self, UBYTE table_id);
SUB_TABLE *EitscGetOpenFilterSubTable(TABLE *self, UBYTE table_id);
#endif /* #if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING) */

#if defined (CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS) || defined (SCHEDULE_EITSC_OTHERS_ON_HOME_TS_ONLY)
static BOOLEAN IsRegisteredHomeTS(TRANSPORT_REF *transport_ref);
#endif /* if defined (CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS) || defined (SCHEDULE_EITSC_OTHERS_ON_HOME_TS_ONLY) */

#ifdef CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS
static BOOLEAN IsCommonXconnOnRegisteredHomeTS(void);
static BOOLEAN CheckAndResetSubtableVersion(SUB_TABLE *sub_table);
static void CheckAndResetAllSubtableVersions(TABLE_EIT_SC *table, TRANSPORT_REF *transport_ref);
static void UpdateFullScheduleCollectionStatus(BOOLEAN is_home_ts, SUB_TABLE_EIT_SC *sub_table);
#endif /* CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS */

static void BumpUpEITSC(TABLE *self);


#ifdef EITSC_OPEN_FILTER_MONITORING
/* This +1 is to avoid locating a service db before adding it. Rather we
    shall do check and add, if already existing we shall push this poped node */
SVC_DATA_EITSC          f_eitsc_svc_data_list[MAX_NUM_EIT_SCHED_SERVICES + 1];
SVC_DATA_EITSC_P        f_eitsc_svc_data_p_list[NUM_OF_SDT_SUB_TABLES * 2];
SVC_DATA_EITSC          *f_svc_data_eitsc_free_list_head = NULL;
SVC_DATA_EITSC          *f_svc_data_eitsc_free_list_tail = NULL;
USHORT                  f_svc_data_eitsc_list_used_cnt = 0;
EITSC_DB_DATA           f_eitsc_db_data_list[MAX_NUM_EIT_SCHED_SERVICES];
EITSC_DB_DATA           *f_eitsc_db_data_free_list_head = NULL;
EITSC_DB_DATA           *f_eitsc_db_data_free_list_tail = NULL;
USHORT                  f_eitsc_db_data_list_used_cnt = 0;

SVC_DB f_eitsc_svc_db =
{
    &f_eit_ts_db,
    (SVC_DATA_P *)f_eitsc_svc_data_p_list,
    (NUM_OF_SDT_SUB_TABLES * 2),

    SvcDbInit,
    SvcDbAddItem,
    SvcDbCheckAndAddItem,
    SvcDbRemoveItem,
    SvcDbLocateItem
};
#endif /* EITSC_OPEN_FILTER_MONITORING */

/* event information schedule table class object instantiation */
const TABLE_CLASS_EIT_SC class_eit_sc =
{
    InitialiseTable,
    ScheduleTableEITSC,
    DescheduleTableEITSC,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamEITSC,
    SubTableCompleteEITSC,
    GetFirstSubTable,
    GetEitScTableId,
    GetEitScTimeout,
    GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    EitScMatchTableId,
    EnableServiceEITSC,
    DisableServiceEITSC,
    DisableAllServicesEITSC,
    GetMax4Days,
    ReacquireAllEITSC,
    BumpUpEITSC
};

/* event information schedule table object instantiation */

TABLE_EIT_SC table_eit_sc =
{
    &class_eit_sc
    ,EIT_SCHED
    ,0
    ,0
    ,NULL
    ,(ACQUISITION_CONTROLLER *)&scheduler
    ,{NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}
    ,FALSE    /* negative filtering */
    ,DAYS_4_7 /* could be larger */
    ,MAX_NUM_EIT_SCHED_SERVICES
    ,0
    ,EIGHT_DAY_SECONDS
    ,EIGHT_DAY_SECONDS
    ,XCONNECTION_INVALID
    ,NULL
    ,EITSC_TABLE_STATE_ACQUISITION
#ifdef EITSC_OPEN_FILTER_MONITORING
    ,0
    ,&f_eitsc_svc_db
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */
    ,DB_MAX_NUMBER_EVENT_SEGMENTS
};

/* actual table identity LUT */
const UBYTE eit_sc_actual_tids[MAX_NUM_OF_4_DAYS] =
{
  TID_EIT_SC_DAYS_0_3_ACTUAL,
  TID_EIT_SC_DAYS_4_7_ACTUAL,
  TID_EIT_SC_DAYS_8_11_ACTUAL,
  TID_EIT_SC_DAYS_12_15_ACTUAL,
  TID_EIT_SC_DAYS_16_19_ACTUAL,
  TID_EIT_SC_DAYS_20_23_ACTUAL,
  TID_EIT_SC_DAYS_24_27_ACTUAL,
  TID_EIT_SC_DAYS_28_31_ACTUAL
};

/* other table identity LUT */

const UBYTE eit_sc_other_tids[MAX_NUM_OF_4_DAYS] =
{
  TID_EIT_SC_DAYS_0_3_OTHER,
  TID_EIT_SC_DAYS_4_7_OTHER,
  TID_EIT_SC_DAYS_8_11_OTHER,
  TID_EIT_SC_DAYS_12_15_OTHER,
  TID_EIT_SC_DAYS_16_19_OTHER,
  TID_EIT_SC_DAYS_20_23_OTHER,
  TID_EIT_SC_DAYS_24_27_OTHER,
  TID_EIT_SC_DAYS_28_31_OTHER
};

static USHORT f_num_of_eit_actuals_scheduled= 0;
#ifdef EITSC_FAST_LOAD
int  g_eit_sc_tbl_complete_cnt = 0;
#endif
#ifdef HUFF_MAN_NO_QUEUE
extern HUFF_PL_COMPRESS_SUBTABLE huff_man_subtable[MAX_NUM_SERVICES];
extern int huff_man_subtable_index;
extern OS_EVENT* huff_sync_sem;
#endif
#ifdef CORE_SCH_EITSC_ALWAYS_ON_HOME_TS
USHORT g_home_ts_transport_stream_id = 0;
USHORT g_home_ts_network_id = 0;
BOOLEAN g_home_ts_parameters_valid = FALSE;
#endif /* CORE_SCH_EITSC_ALWAYS_ON_HOME_TS */

#ifdef EITSC_OPEN_FILTER_MONITORING
/*******************************************************************************
 *
 *  Function Name : FlushSvcDataEitsc
 *  Description   : Reset the Svc data in SVC Db.
 *
 *  Parameters    : none
 *  Changes       : svc db
 *  Returns       : none
 *
 ******************************************************************************/
static void FlushSvcDataEitsc(void)
{
    EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FlushSvcDataEitsc",
        "Flushing SvcDataEitsc"));
    f_svc_data_eitsc_list_used_cnt = 0;
    f_svc_data_eitsc_free_list_head = NULL;
    f_svc_data_eitsc_free_list_tail = NULL;
    memset (f_eitsc_svc_data_list, 0x00, (sizeof(f_eitsc_svc_data_list[0]) * (MAX_NUM_EIT_SCHED_SERVICES + 1)));
    memset (f_eitsc_svc_data_p_list, 0x00, (sizeof(f_eitsc_svc_data_p_list[0]) * (NUM_OF_SDT_SUB_TABLES)));
    f_eitsc_svc_db.Init(&f_eitsc_svc_db);
}

/*******************************************************************************
 *
 *  Function Name : FlushEitscDbData
 *  Description   : Reset the Eitsc Db data in Eitsc Db.
 *
 *  Parameters    : none
 *  Changes       : Eitsc db
 *  Returns       : none
 *
 ******************************************************************************/
static void FlushEitscDbData(void)
{
    EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FlushEitscDbData",
        "Flushing EitscDbData"));
    f_eitsc_db_data_list_used_cnt = 0;
    f_eitsc_db_data_free_list_head = NULL;
    f_eitsc_db_data_free_list_tail = NULL;
    memset (f_eitsc_db_data_list, 0x00, (sizeof (f_eitsc_db_data_list[0]) * MAX_NUM_EIT_SCHED_SERVICES));
    /* CQ 1477442: MiniGuide feature */
    f_eit_ts_db.Init(&f_eit_ts_db);
}

/*******************************************************************************
 *
 *  Function Name : PopSvcDataEitsc
 *  Description   : Pop Svc data node from svc data link list.
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : pointer to svc data node.
 *
 ******************************************************************************/
static SVC_DATA_EITSC* PopSvcDataEitsc(void)
{
    SVC_DATA_EITSC *svc_data_eitsc = NULL;

    if (f_svc_data_eitsc_list_used_cnt == (MAX_NUM_EIT_SCHED_SERVICES + 1))
    {
        if(f_svc_data_eitsc_free_list_head)
        {
            svc_data_eitsc = f_svc_data_eitsc_free_list_head;
            f_svc_data_eitsc_free_list_head = svc_data_eitsc->next;
            /* While popping the last node from free list, tail pointer have to be
            updated to null, so that again upon adding very first node to free
            list both tail & head pointer points to it.*/
            if(!f_svc_data_eitsc_free_list_head)
            {
                f_svc_data_eitsc_free_list_tail = NULL;
            }
            svc_data_eitsc->next = NULL;
        }
    }
    else
    {
        svc_data_eitsc = &f_eitsc_svc_data_list[f_svc_data_eitsc_list_used_cnt++];
    }

    EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PopSvcDataEitsc",
        "Popped SvcDataEitsc node addr 0x%x, max cnt %d, used cnt %d ",
        svc_data_eitsc, (MAX_NUM_EIT_SCHED_SERVICES + 1),
        f_svc_data_eitsc_list_used_cnt));
    return svc_data_eitsc;
}

/*******************************************************************************
 *
 *  Function Name : PushSvcDataEitsc
 *  Description   : Push the svc data node to free list.
 *
 *  Parameters    : pointer to svc data node
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void PushSvcDataEitsc(SVC_DATA_EITSC *svc_data_eitsc)
{
    EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PushSvcDataEitsc",
        "Pushed SvcDataEitsc node addr 0x%x",
        svc_data_eitsc));
    memset (svc_data_eitsc, 0x00, sizeof (SVC_DATA_EITSC));
    if (NULL != f_svc_data_eitsc_free_list_tail)
    {
        f_svc_data_eitsc_free_list_tail->next = svc_data_eitsc;
        f_svc_data_eitsc_free_list_tail = svc_data_eitsc;
    }
    else
    {
        f_svc_data_eitsc_free_list_head = f_svc_data_eitsc_free_list_tail = svc_data_eitsc;
    }
}

/*******************************************************************************
 *
 *  Function Name : PopEitscDbData
 *  Description   : Pop Eitsc Db data node from EITSC Db data link list.
 *
 *  Parameters    : pointer to Eitsc Db data node
 *  Changes       : none
 *  Returns       : pointer to Eitsc Db data node.
 *
 ******************************************************************************/
static EITSC_DB_DATA* PopEitscDbData(void)
{
    EITSC_DB_DATA *eitsc_db_data = NULL;

    if (f_eitsc_db_data_list_used_cnt == MAX_NUM_EIT_SCHED_SERVICES)
    {
        if(f_eitsc_db_data_free_list_head)
        {
            eitsc_db_data = f_eitsc_db_data_free_list_head;
            f_eitsc_db_data_free_list_head = eitsc_db_data->next;
            /* While popping the last node from free list, tail pointer have to be
            updated to null, so that again upon adding very first node to free
            list both tail & head pointer points to it.*/
            if(!f_eitsc_db_data_free_list_head)
            {
                f_eitsc_db_data_free_list_tail = NULL;
            }
            eitsc_db_data->next = NULL;
        }
    }
    else
    {
        eitsc_db_data = &f_eitsc_db_data_list[f_eitsc_db_data_list_used_cnt++];
    }

    EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PopEitscDbData",
        "Popped EitscDbData node addr 0x%x, max cnt %d, used cnt %d ",
        eitsc_db_data, MAX_NUM_EIT_SCHED_SERVICES,
        f_eitsc_db_data_list_used_cnt));
    return eitsc_db_data;
}

/*******************************************************************************
 *
 *  Function Name : PushEitscDbData
 *  Description   : Push the Eitsc Db data node to free list.
 *
 *  Parameters    : pointer to Eitsc Db data node
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void PushEitscDbData(EITSC_DB_DATA *eitsc_db_data)
{
    EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PushEitscDbData",
        "Pushed EitscDbData node addr 0x%x",
        eitsc_db_data));
    memset (eitsc_db_data, 0x00, sizeof (EITSC_DB_DATA));
    if (NULL != f_eitsc_db_data_free_list_tail)
    {
        f_eitsc_db_data_free_list_tail->next = eitsc_db_data;
        f_eitsc_db_data_free_list_tail = eitsc_db_data;
    }
    else
    {
        f_eitsc_db_data_free_list_head = f_eitsc_db_data_free_list_tail = eitsc_db_data;
    }
}

/*******************************************************************************
 *
 *  Function Name : EitscDbAddServiceSubtable
 *  Description   : Add the service subtable entry to database.
 *
 *  Parameters    : SUB_TABLE_EIT_SC *sub_table
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void EitscDbAddServiceSubtable(SUB_TABLE_EIT_SC *sub_table)
{
    STATUS              status = NOT_OK;
    SVC_DATA_EITSC      *svc_data_eitsc = NULL;
    SVC_DATA_EITSC      *svc_data_eitsc_avail = NULL;
    EITSC_DB_DATA       *eitsc_db_data = NULL;
    SERVICE_REF         service_ref;

    service_ref.service_id = sub_table->table_id_extension_1;
    service_ref.transport_stream_id = sub_table->table_id_extension_2;
    service_ref.original_network_id = sub_table->table_id_extension_3;

    svc_data_eitsc = PopSvcDataEitsc();
    if ( svc_data_eitsc != NULL)
    {
            svc_data_eitsc->eitsc_db_data = PopEitscDbData();

        if ( svc_data_eitsc->eitsc_db_data != NULL)
        {
            svc_data_eitsc->eitsc_db_data->sub_table = sub_table;
            svc_data_eitsc->eitsc_db_data->next = NULL;
            svc_data_eitsc->service_id = service_ref.service_id;
            svc_data_eitsc->next = NULL;

            status = (*(table_eit_sc.svc_db->CheckAndAddItem))(table_eit_sc.svc_db,
                                                        (const SERVICE_REF *)&service_ref,
                                                        (SVC_DATA *)svc_data_eitsc,
                                                        (SVC_DATA **)&svc_data_eitsc_avail);
            if (SVC_DB_STATUS_ALRDY_AVAIL == status)
            {
                eitsc_db_data = svc_data_eitsc_avail->eitsc_db_data;
                while(NULL != eitsc_db_data->next)
                {
                    eitsc_db_data = eitsc_db_data->next;
                }

                eitsc_db_data->next = svc_data_eitsc->eitsc_db_data;
                PushSvcDataEitsc(svc_data_eitsc);
                EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscDbAddSvcSubtable",
                    "Service already existing; subtable newly added svc <%d %d %d> days %d",
                    service_ref.service_id, service_ref.transport_stream_id,
                    service_ref.original_network_id, sub_table->days));
            }
            else
            {
                EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscDbAddSvcSubtable",
                    "Service and subtable are newly added svc <%d %d %d> days %d",
                    service_ref.service_id, service_ref.transport_stream_id,
                    service_ref.original_network_id, sub_table->days));
            }
        }
           else
        {
                EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscDbAddSvcSubtable",
                        "PopEitscDbData() returned NULL"));

            /* Since svc_data_eitsc is not NULL and unused, pushing it back */
            PushSvcDataEitsc(svc_data_eitsc);
        }
    }
    else
    {
        EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscDbAddSvcSubtable",
            "PopSvcDataEitsc() returned NULL"));
    }
}

/*******************************************************************************
 *
 *  Function Name : EitscDbRemoveServiceSubtable
 *  Description   : Remove service subtable entry from database.
 *
 *  Parameters    : SUB_TABLE_EIT_SC *sub_table
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void EitscDbRemoveServiceSubtable(SUB_TABLE_EIT_SC *sub_table)
{
    STATUS              status = NOT_OK;
    SVC_DATA_EITSC      *svc_data_eitsc = NULL;
    EITSC_DB_DATA       *eitsc_db_data = NULL;
    EITSC_DB_DATA       *eitsc_db_data_prev = NULL;
    SERVICE_REF         service_ref;

    service_ref.service_id = sub_table->table_id_extension_1;
    service_ref.transport_stream_id = sub_table->table_id_extension_2;
    service_ref.original_network_id = sub_table->table_id_extension_3;
    status = (*(table_eit_sc.svc_db->LocateItem))(table_eit_sc.svc_db,
                                                (const SERVICE_REF *)&service_ref,
                                                (SVC_DATA **)&svc_data_eitsc);
    if (SVC_DB_STATUS_OK == status)
    {
        eitsc_db_data = svc_data_eitsc->eitsc_db_data;
        while(NULL != eitsc_db_data)
        {
            if (eitsc_db_data->sub_table->days != sub_table->days)
            {
                eitsc_db_data_prev = eitsc_db_data;
                eitsc_db_data = eitsc_db_data->next;
            }
            else
            {
                break;
            }
        }

        EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscDbRemoveSvcSubtable",
            "Service entry found svc <%d %d %d> days %d",
            service_ref.service_id, service_ref.transport_stream_id,
            service_ref.original_network_id, sub_table->days));
        if (NULL != eitsc_db_data_prev)
        {
            eitsc_db_data_prev->next = eitsc_db_data->next;
            PushEitscDbData(eitsc_db_data);
        }
        else if (NULL != eitsc_db_data->next)
        {
            svc_data_eitsc->eitsc_db_data = eitsc_db_data->next;
            PushEitscDbData(eitsc_db_data);
        }
        else
        {
            status = (*(table_eit_sc.svc_db->RemoveItem))(table_eit_sc.svc_db,
                                                        (const SERVICE_REF *)&service_ref,
                                                        (SVC_DATA **)&svc_data_eitsc);
            PushEitscDbData(svc_data_eitsc->eitsc_db_data);
            PushSvcDataEitsc(svc_data_eitsc);
        }
    }
    else
    {
        EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscDbRemoveSvcSubtable",
            "SUSPICIOUS !!! Service entry not found svc <%d %d %d> days %d",
            service_ref.service_id, service_ref.transport_stream_id,
            service_ref.original_network_id, sub_table->days));
    }
}

/*******************************************************************************
 *
 *  Function Name : EitscDbRemoveAllServiceSubtable
 *  Description   : Remove All service subtable entries from database.
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void EitscDbRemoveAllServiceSubtable(void)
{
    EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscDbRemoveAllServiceSubtable", "Entered"));
    FlushSvcDataEitsc();
    FlushEitscDbData();
}
#endif /* EITSC_OPEN_FILTER_MONITORING */

/*******************************************************************************
 *
 *  Function Name : InitEitServices
 *  Description   : Initialise number of days depending on given num_services.
 *
 *  Parameters    : UBYTE num_services, UBYTE *num_days
 *  Changes       : table_eit_sc
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS InitEitServices(ULONG num_services, UBYTE *num_days)
{
  STATUS status = ERROR;

  CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "InitEitServices",
    "Enter: num_services=%d MAX_NUM_EIT_SCHED_SERVICES=%d num_days=%d",
    num_services, MAX_NUM_EIT_SCHED_SERVICES, *num_days));
/* should be capable of 64 day by other means    */
    if (num_services <= (MAX_NUM_EIT_SCHED_SERVICES / 2))
    {
        table_eit_sc.max_number_services = (MAX_NUM_EIT_SCHED_SERVICES / 2);
        table_eit_sc.max_4_days = DAYS_4_7;
        table_eit_sc.synopsis_cutoff =  EIGHT_DAY_SECONDS;
        table_eit_sc.shrink_events_cutoff =  EIGHT_DAY_SECONDS;
        *num_days = NUM_OF_DAYS * 2;
        status = OK;
    }
    else if (num_services <= MAX_NUM_EIT_SCHED_SERVICES)
    {
        table_eit_sc.max_4_days = DAYS_0_3;
        table_eit_sc.synopsis_cutoff = FOUR_DAY_SECONDS;
        table_eit_sc.shrink_events_cutoff = FOUR_DAY_SECONDS;
        *num_days = NUM_OF_DAYS;
        status = OK;
    }

#ifdef ENABLE_EITDB_SUPPORT
/*This is added for EITDB to maintain service list for creating default filter*/
    if(status == OK)
    {
        InitEITDBSvcList(num_services);
    }
#endif

  CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "InitEitServices",
    "Exit: num_services=%d MAX_NUM_EIT_SCHED_SERVICES=%d num_days=%d",
    num_services, MAX_NUM_EIT_SCHED_SERVICES, *num_days));
/*table_eit_sc.state made EITSC_TABLE_STATE_ACQUISITION here instead of Process schedule order with COMMENCE flag so that each BAT update should not
go through the eit fast load code flow*/
#if defined (EITSC_OPEN_FILTER_MONITORING) || defined (EITSC_FAST_LOAD)
    table_eit_sc.acquisition_state = EITSC_TABLE_STATE_ACQUISITION;
    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitEitServices","table_eit_sc.acquisition_state = EITSC_TABLE_STATE_ACQUISITION"));
#endif

#ifdef EITSC_OPEN_FILTER_MONITORING
    FlushSvcDataEitsc();
    FlushEitscDbData();
#endif /* EITSC_OPEN_FILTER_MONITORING */
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : GetMax4Days
 *  Description   : Get days used to acquire EIT-SCH
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_eit_sc
 *  Returns       : EIT_SCHED_DAYS
 *
 ******************************************************************************/
static EIT_SCHED_DAYS GetMax4Days(TABLE *self)
{
  return(((TABLE_EIT_SC*)self)->max_4_days);
}

#if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING)
/*******************************************************************************
 *
 *  Function Name : EitscAddOpenFilterSubtable
 *  Description   : Add open filter subtable(s)
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_eit_sc
 *  Returns       : EIT_SCHED_DAYS
 *
 ******************************************************************************/
static SUB_TABLE *EitscAddOpenFilterSubtable(TABLE *self, UBYTE table_id, EIT_SCHED_DAYS days)
{
    SUB_TABLE *sub_table = NULL;
    SUB_TABLE *this_sub_table;
    SUB_TABLE *prev_sub_table = NULL;
    TID_EXTENSIONS st_extensions;

    sub_table = ((TABLE_EIT_SC*)self)->sub_table_global;
    while((NULL != sub_table) && (((SUB_TABLE_EIT_SC *)sub_table)->table_id != table_id))
    {
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }

    if (NULL != sub_table)
    {
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscAddOpenFilterSubtable",
            "open filter subtable already existing 0x%x, table_id 0x%x", sub_table, table_id));
    }
    else if(NULL != (sub_table = (*free_eit_global_sub_tables.Pop)(&free_eit_global_sub_tables)))
    {
        (*sub_table->class->SetNextSubTable)(sub_table, NULL);
        this_sub_table = ((TABLE_EIT_SC*)self)->sub_table_global;
        while(this_sub_table != NULL)
        {
            prev_sub_table = this_sub_table;
            this_sub_table = (*this_sub_table->class->GetNextSubTable)(this_sub_table);
        }

        /* Initilaise sub table */
        sub_table->status = ST_EMPTY;
        sub_table->section = NULL;
        sub_table->section_count = 0;
        sub_table->version_number = 0;
        ((SUB_TABLE_EIT_SC *)sub_table)->table_id = table_id;
        ((SUB_TABLE_EIT_SC *)sub_table)->days = days;
        ((SUB_TABLE_EIT_SC *)sub_table)->last_table_id = 0;
        ((SUB_TABLE_EIT_SC *)sub_table)->max_segment_number = MAX_SEGMENT_NUMBER;
        st_extensions.table_id_extension_1 = 0;
        st_extensions.table_id_extension_2 = 0;
        st_extensions.table_id_extension_3 = 0;
        st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
        (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
        if (EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
        {
            (*sub_table->class->SetPriority)(sub_table, HIGH_PRIORITY);
        }
        else
        {
            (*sub_table->class->SetPriority)(sub_table, SYSTEM_PRIORITY);
        }

        LockTable(self, 0);
        if(prev_sub_table == NULL)
        {
            ((TABLE_EIT_SC*)self)->sub_table_global = sub_table;
        }
        else
        {
            (*prev_sub_table->class->SetNextSubTable)(prev_sub_table, sub_table);
        }

        UnlockTable(self);
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscAddOpenFilterSubtable",
            "open filter subtable added 0x%x, table_id 0x%x", sub_table, table_id));
    }

    return sub_table;
}

/*******************************************************************************
 *
 *  Function Name : EitscRemoveOpenFilterSubtable
 *  Description   : Remove open filter subtable(s)
 *
 *  Parameters    : TABLE *self, table_id
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void EitscRemoveOpenFilterSubtable(TABLE *self, UBYTE table_id)
{
    SUB_TABLE *this_sub_table = NULL;
    SUB_TABLE *prev_sub_table = NULL;

    this_sub_table = table_eit_sc.sub_table_global;
    while((NULL != this_sub_table) && (((SUB_TABLE_EIT_SC *)this_sub_table)->table_id != table_id))
    {
        prev_sub_table = this_sub_table;
        this_sub_table = (*this_sub_table->class->GetNextSubTable)(this_sub_table);
    }

    if (NULL != this_sub_table)
    {
        LockTable(self, 0);
        if(NULL == prev_sub_table)
        {
            table_eit_sc.sub_table_global = (*this_sub_table->class->GetNextSubTable)(this_sub_table);
        }
        else
        {
            (*prev_sub_table->class->SetNextSubTable)(prev_sub_table,
                        (*this_sub_table->class->GetNextSubTable)(this_sub_table));
        }

        (*free_eit_global_sub_tables.Push)(&free_eit_global_sub_tables, this_sub_table);
        UnlockTable(self);
    }
}

/*******************************************************************************
 *
 *  Function Name : EitscDisableOpenFilterSubtable
 *  Description   : Disable open filter subtable(s)
 *
 *  Parameters    : TABLE *self, table_id
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void EitscDisableOpenFilterSubtable(TABLE *self, UBYTE table_id)
{
    SUB_TABLE *sub_table = NULL;

    sub_table = EitscGetOpenFilterSubTable(self, table_id);
    if (NULL != sub_table)
    {
        (void)(*sub_table->parent->acquisition_control->class->DescheduleSubTable)(sub_table);
        (*sub_table->class->FreeSections)(sub_table);
        EitscRemoveOpenFilterSubtable(self, ((SUB_TABLE_EIT_SC *)sub_table)->table_id);
    }
}

/*******************************************************************************
 *
 *  Function Name : EitscGetOpenFilterSubTable
 *  Description   : Locate open filter subtable(s)
 *
 *  Parameters    : TABLE *self, table_id
 *  Changes       : None
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
SUB_TABLE *EitscGetOpenFilterSubTable(TABLE *self, UBYTE table_id)
{
    SUB_TABLE *sub_table = NULL;

    sub_table = ((TABLE_EIT_SC*)self)->sub_table_global;
    while((NULL != sub_table) && (((SUB_TABLE_EIT_SC *)sub_table)->table_id != table_id))
    {
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }

    if (NULL == sub_table)
    {
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscAddOFSubtable",
            "open filter subtable not available table_id 0x%x", table_id));
    }

    return sub_table;
}
#endif /* defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING) */

#ifdef EITSC_FAST_LOAD
/*******************************************************************************
 *
 *  Function Name : EitscEnableOpenFilterAcquisition
 *  Description   : Enable open filter subtable(s) for Acquisition
 *
 *  Parameters    : TABLE *self
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EitscEnableOpenFilterAcquisition(TABLE *self)
{
    STATUS status = OK;
    UBYTE   table_id = 0;
    EIT_SCHED_DAYS days = DAYS_0_3;

    table_eit_sc.acquisition_state = EITSC_TABLE_STATE_ACQUISITION;
/* Only for Eight days wise collection all subtables has to be added.
    For daywise, two dayswise, 4 dayswise, first set of subtables alone will be added.
    Later on completion of that, next subtables will be added, and it is done on global subtable complete
*/
#if (EITSC_FAST_LOAD == EIGHT_DAY)
    for (days = DAYS_0_3; days <= ((TABLE_EIT_SC*)self)->max_4_days; days++)
#endif
    {
        table_id = eit_sc_actual_tids[days];
        EitscAddOpenFilterSubtable(self, table_id, days);
        /* CQ 1477442: MiniGuide feature */
        table_id = GetEitScOthersTableID(days);
        EitscAddOpenFilterSubtable(self, table_id, days);
    }

    SetEITFastLoadTimer();
    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscEnableOpenFilterAcquisition", "DONE"));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitscDisableOpenFilterAcquisition
 *  Description   : Disable open filter subtable(s) for Acquisition
 *
 *  Parameters    : TABLE *self
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EitscDisableOpenFilterAcquisition(TABLE *self)
{
    STATUS          status = OK;
    SUB_TABLE       *sub_table = NULL;
    SUB_TABLE       *next_sub_table = NULL;
    TID_EXTENSIONS  st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    EIT_SCHED_DAYS  days = DAYS_0_3;
    BOOLEAN         eit_scheduled = TRUE;
    TRANSPORT_REF   transport_ref;

    eit_scheduled = CurrentTransportReference(&transport_ref, GetCommonXconnectionNumber());
    sub_table = ((TABLE_EIT_SC *)self)->sub_table_global;
    LockTable(self, 0);
    while (NULL != sub_table)
    {
        (*sub_table->class->FreeSections)(sub_table);
        next_sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        if (TRUE == eit_scheduled)
        {
            (void)(*sub_table->parent->acquisition_control->class->DescheduleSubTable)(sub_table);
        }

        EitscRemoveOpenFilterSubtable(self, ((SUB_TABLE_EIT_SC *)sub_table)->table_id);
        sub_table = next_sub_table;
    }

    for(days = DAYS_0_3; days <= ((TABLE_EIT_SC*)self)->max_4_days; days++)
    {
        while((sub_table = RemoveEitScSubTable(self, &st_extensions, days)) != NULL)
        {
            (*sub_table->class->FreeSections)(sub_table);
#ifdef EITSC_OPEN_FILTER_MONITORING
            EitscDbRemoveServiceSubtable((SUB_TABLE_EIT_SC *)sub_table);
            if ((((TABLE_EIT_SC*)self)->acquisition_state == EITSC_TABLE_STATE_ACQUISITION) &&
            (STATUS_SET(sub_table->status, ST_COMPLETE) || STATUS_SET(sub_table->status, ST_UNAVAILABLE)))
            {
                ((TABLE_EIT_SC*)self)->num_subtables_attempted--;
                EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscDisableOpenFilterAcquisition",
                            "sub table removed svc <%d %d %d> days %d",
                            sub_table->table_id_extension_1, sub_table->table_id_extension_2,
                            sub_table->table_id_extension_3, ((SUB_TABLE_EIT_SC *)sub_table)->days));
            }
#endif /* EITSC_OPEN_FILTER_MONITORING */
            (*free_eit_sc_sub_tables.Push)(&free_eit_sc_sub_tables, sub_table);
        }
    }

    ((TABLE_EIT_SC *)self)->sub_table_global = NULL;
    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscDisableOpenFilterAcquisition", "DONE"));
    UnlockTable(self);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitscScheduleOpenFilterAcquisition
 *  Description   : Schedule open filter subtable(s) for Acquisition
 *
 *  Parameters    : TABLE *self
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EitscScheduleOpenFilterAcquisition(TABLE *self)
{
    STATUS status = OK;
    SUB_TABLE *sub_table = NULL;

    sub_table = ((TABLE_EIT_SC *)self)->sub_table_global;

    /* CQ1488278-[Found by Droid CI] - No Events found in the available set of services */
    if(NULL != sub_table)
    {
        table_eit_sc.eitsc_xconn = GetCommonXconnectionNumber();
    }

    while (NULL != sub_table)
    {
        (*self->acquisition_control->class->ScheduleSubTable)(sub_table,
                                            (*sub_table->class->GetPriority)(sub_table));
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscScheduleOpenFilterAcquisition",
            "open filter subtable scheduled 0x%x, table_id 0x%x", sub_table,
            ((SUB_TABLE_EIT_SC *)sub_table)->table_id));
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitscScheduleOpenFilterAcquisition
 *  Description   : DeSchedule open filter subtable(s) for Acquisition
 *
 *  Parameters    : TABLE *self
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EitscDescheduleOpenFilterAcquisition(TABLE *self)
{
    STATUS status = OK;
    SUB_TABLE *sub_table;

    table_eit_sc.eitsc_xconn = XCONNECTION_INVALID;
    sub_table = ((TABLE_EIT_SC *)self)->sub_table_global;
    while (NULL != sub_table)
    {
        (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscDescheduleOpenFilterAcquisition",
            "open filter acquisition subtable Descheduled 0x%x, table_id 0x%x", sub_table,
            ((SUB_TABLE_EIT_SC *)sub_table)->table_id));
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }

    return status;
}

#endif /* #if defined (EITSC_FAST_LOAD)*/

/*******************************************************************************
 *
 *  Function Name : EitscIsStateProperToScheduleSubTable
 *  Description   :
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN EitscIsStateProperToScheduleSubTable(void)
{
    BOOLEAN is_proper_state = FALSE;

/*
 * Sub table shall be scheduled directly here only when there is no open filter
 * currently scheduled
 *
 * - In fast load projects open filter is scheduled for fresh acquisition
 * - In open filter monitoring projects, open filter is scheduled for monitoring alone
 */
 /* CQ 1477442: MiniGuide feature */
 /*If ENABLE_EITPF_OTHERS_SUPPORT is enabled EITSC will be scheduled only after the initial
 * acquisition of EITPFO completes*/
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
    if(EITPFOGetGlobalSubtableState() == EITPF_GLOBAL_SUBTABLE_STATE_VERSION_MONITORING)
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
    {
#ifdef EITSC_FAST_LOAD
#ifndef EITSC_OPEN_FILTER_MONITORING
        if (EITSC_TABLE_STATE_MONITORING == table_eit_sc.acquisition_state)
        {
            is_proper_state = TRUE;
        }
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */

#else /* #ifdef EITSC_FAST_LOAD */

#ifdef EITSC_OPEN_FILTER_MONITORING
        if (EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */
        {
            is_proper_state = TRUE;
        }
#endif /* #ifdef EITSC_FAST_LOAD */
    }
    return is_proper_state;
}
#ifdef EITSC_OPEN_FILTER_MONITORING
/*******************************************************************************
 *
 *  Function Name : EitscEnableOpenFilterMonitoring
 *  Description   : Enable open filter subtable(s) for Monitoring
 *
 *  Parameters    : TABLE *self
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EitscEnableOpenFilterMonitoring(TABLE *self)
{
    STATUS status = OK;
    /* Create Open Filter subtable */
    EIT_SCHED_DAYS days = DAYS_0_3;
    UBYTE table_id = 0;
    SUB_TABLE *sub_table = NULL;

    table_eit_sc.acquisition_state = EITSC_TABLE_STATE_MONITORING;
    table_eit_sc.num_subtables_attempted = 0;
    /* by scheduling 0x50 and 0x60 itself open filters will be set to 0x50 and 0x51, 0x60 and 0x61
        Refer COREEitscFillSectionNumberMask()
    */
    table_id = eit_sc_actual_tids[days];
    EitscAddOpenFilterSubtable(self, table_id, days);
    /* CQ 1477442: MiniGuide feature */
    table_id = GetEitScOthersTableID(days);
    EitscAddOpenFilterSubtable(self, table_id, days);

    sub_table = ((TABLE_EIT_SC *)self)->sub_table_global;
    while (NULL != sub_table)
    {
        (*self->acquisition_control->class->ScheduleSubTable)(sub_table,
            (*sub_table->class->GetPriority)(sub_table));
        EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscEnableOpenFilterMonitoring",
            "open filter subtable scheduled 0x%x, table_id 0x%x", sub_table, ((SUB_TABLE_EIT_SC *)sub_table)->table_id));
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitscDisableOpenFilterMonitoring
 *  Description   : Disable open filter subtable(s) for Monitoring
 *
 *  Parameters    : TABLE *self
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EitscDisableOpenFilterMonitoring(TABLE *self)
{
    TID_EXTENSIONS  st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    STATUS status = OK;
    SUB_TABLE *sub_table = NULL;
    EIT_SCHED_DAYS  days = DAYS_0_3;
    BOOLEAN         eit_scheduled = TRUE;
    TRANSPORT_REF   transport_ref;

    eit_scheduled = CurrentTransportReference(&transport_ref, GetCommonXconnectionNumber());
    if (TRUE == eit_scheduled)
    {
        EitscDescheduleOpenFilterMonitoring(self, GetCommonXconnectionNumber());
    }

    sub_table = ((TABLE_EIT_SC *)self)->sub_table_global;
    LockTable(self, 0);
    while (NULL != sub_table)
    {
        EitscRemoveOpenFilterSubtable(self, ((SUB_TABLE_EIT_SC *)sub_table)->table_id);
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }

    for(days = DAYS_0_3; days <= ((TABLE_EIT_SC*)self)->max_4_days; days++)
    {
        while((sub_table = RemoveEitScSubTable(self, &st_extensions, days)) != NULL)
        {
            (*sub_table->class->FreeSections)(sub_table);

            EitscDbRemoveServiceSubtable((SUB_TABLE_EIT_SC *)sub_table);
            if ((((TABLE_EIT_SC*)self)->acquisition_state == EITSC_TABLE_STATE_ACQUISITION) &&
            (STATUS_SET(sub_table->status, ST_COMPLETE) || STATUS_SET(sub_table->status, ST_UNAVAILABLE)))
            {
                ((TABLE_EIT_SC*)self)->num_subtables_attempted--;
                EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscDisableOpenFilterMonitoring",
                            "sub table removed svc <%d %d %d> days %d",
                            sub_table->table_id_extension_1, sub_table->table_id_extension_2,
                            sub_table->table_id_extension_3, ((SUB_TABLE_EIT_SC *)sub_table)->days));
            }

            (*free_eit_sc_sub_tables.Push)(&free_eit_sc_sub_tables, sub_table);
        }
    }

    UnlockTable(self);

    EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscDisableOpenFilterMonitoring", "DONE"));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitscScheduleOpenFilterMonitoring
 *  Description   : Schedules an open filter for collecting updates of subtable(s)
 *                  during monitoring based on incoming section & subtable version
 *                  mismatch.
 *  Parameters    : TABLE *self
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EitscScheduleOpenFilterMonitoring(TABLE *self)
{
    STATUS status = OK;
    SUB_TABLE *sub_table;
    EIT_SCHED_DAYS days;

    sub_table = ((TABLE_EIT_SC *)self)->sub_table_global;

    /* CQ1488278-[Found by Droid CI] - No Events found in the available set of services */
    if(NULL != sub_table)
    {
        table_eit_sc.eitsc_xconn = GetCommonXconnectionNumber();
    }

    while (NULL != sub_table)
    {
        (*self->acquisition_control->class->ScheduleSubTable)(sub_table,
                                            (*sub_table->class->GetPriority)(sub_table));
        EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscScheduleOpenFilterMonitoring",
            "open filter monitoring subtable scheduled 0x%x, table_id 0x%x", sub_table,
            ((SUB_TABLE_EIT_SC *)sub_table)->table_id));
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }

    for (days = DAYS_0_3; days <= ((TABLE_EIT_SC*)self)->max_4_days; days++)
    {
        sub_table = ((TABLE_EIT_SC*)self)->sub_table[days];

        while(sub_table != NULL)
        {
            if (STATUS_SET(sub_table->status, ST_SCHEDULED_FOR_ACQ))
            {
                (void)EitscScheduleSubTable((SUB_TABLE_EIT_SC *)sub_table);
                EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscScheduleOpenFilterMonitoring",
                    "service subtable scheduled svc <%d %d %d> days %d",
                    sub_table->table_id_extension_1, sub_table->table_id_extension_2,
                    sub_table->table_id_extension_3, ((SUB_TABLE_EIT_SC *)sub_table)->days));
            }

            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitscDescheduleOpenFilterMonitoring
 *  Description   : DeSchedule open filter subtable(s) for Monitoring
 *
 *  Parameters    : TABLE *self
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EitscDescheduleOpenFilterMonitoring(TABLE *self, XCONNECTION xconnection)
{
    STATUS status = OK;
    SUB_TABLE *sub_table;
    EIT_SCHED_DAYS days;

    table_eit_sc.eitsc_xconn = XCONNECTION_INVALID;
    sub_table = ((TABLE_EIT_SC *)self)->sub_table_global;
    while (NULL != sub_table)
    {
        (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
        EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscDescheduleOpenFilterMonitoring",
            "open filter monitoring subtable Descheduled 0x%x, table_id 0x%x", sub_table,
            ((SUB_TABLE_EIT_SC *)sub_table)->table_id));
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }

    for (days = DAYS_0_3; days <= ((TABLE_EIT_SC*)self)->max_4_days; days++)
    {
        sub_table = ((TABLE_EIT_SC*)self)->sub_table[days];

        while(sub_table != NULL)
        {
            if (((*sub_table->class->GetXconnection)(sub_table) == xconnection)
                && (STATUS_SET(sub_table->status, ST_SCHEDULED_FOR_ACQ)))
            {
                (void)EitscDescheduleSubTable((SUB_TABLE_EIT_SC *)sub_table);
                EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscDescheduleOpenFilterMonitoring",
                    "service subtable Descheduled svc <%d %d %d> days %d",
                    sub_table->table_id_extension_1, sub_table->table_id_extension_2,
                    sub_table->table_id_extension_3, ((SUB_TABLE_EIT_SC *)sub_table)->days));
            }

            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }

    return status;
}
#endif /* EITSC_OPEN_FILTER_MONITORING */

/*******************************************************************************
 *
 *  Function Name : CheckIfSubtableCanBeScheduled
 *  Description   : checks if subtable of given day can be scheduled
 *
 *  Parameters    : days, sub_table
 *
 *  Changes       : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN CheckIfSubtableCanBeScheduled(SUB_TABLE *sub_table,EIT_SCHED_DAYS days)
{
    BOOLEAN schedule = FALSE;

#if ((!defined(EITSC_SCAN_SUPPORT)) && (!defined(HOME_TS_MON_ENHANCEMENT)))
    if (((days == DAYS_0_3) || STATUS_SET(sub_table->status, ST_FULL_DEPTH_SCHEDULE))
#ifdef EITSC_OPEN_FILTER_MONITORING
    && !(STATUS_SET(sub_table->status, ST_COMPLETE) || STATUS_SET(sub_table->status, ST_UNAVAILABLE))
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */
    )
    {
        schedule = TRUE;
    }
#else /* #if ((!defined(EITSC_SCAN_SUPPORT)) && (!defined(HOME_TS_MON_ENHANCEMENT))) */

    /*If EITSC_SCAN_SUPPORT is used
    1.During eitsc scan only first "n" number of subtables will be scheduled,
    "n" will be defined by core configuration define "NUM_OF_EITSC_SCAN_SUBTABLES"
    2. During normal operation of STB all the subtables would be scheduled
    */
#ifdef EITSC_SCAN_SUPPORT
    if((EitscScan_IsRunning( ) == TRUE) && (days < (EIT_SCHED_DAYS)NUM_OF_EITSC_SCAN_SUBTABLES))
    {
        schedule = TRUE;
    }
#endif /*EITSC_SCAN_SUPPORT*/

    if(EitscScan_IsRunning( ) == FALSE)
    {
        schedule = TRUE;
    }
#endif /*((!defined(EITSC_SCAN_SUPPORT)) && (!defined(HOME_TS_MON_ENHANCEMENT)))*/

    return (schedule);
}

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamEITSC
 *  Description   : The EIT_SC (schedule) is shared between all services and
 *                : so is not relative to any X-Connection. The data must
 *                : however be retrieved from an X-Connection. Each time and
 *                : X-Connection is destroyed the service monitor passes an
 *                : eitsc_xconnection paramter in the payload. This is the
 *                : X-Connection which is to be used to gather EIT-SC data.
 *
 *  Parameters    : TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection
 *  Changes       : table_eit_sc, scheduler...
 *  Returns       : None.
 *
 ******************************************************************************/
static void NewTransportStreamEITSC(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    static BOOLEAN previous_ts_ref_valid = FALSE;
    SUB_TABLE *sub_table;
    EIT_SCHED_DAYS days;
    XCONNECTION common_xconnection_number = GetCommonXconnectionNumber();
#ifdef STORE_EITSC_ONLY_IN_CDB
    UBYTE           segment_number = 0;
#endif

    if((common_xconnection_number == xconnection) && (self->sub_table != NULL))
    {
        /*For NewTransportStream, make it invalid*/
        table_eit_sc.eitsc_xconn = XCONNECTION_INVALID;
        if(ActionStopSIAcquire(self,transport_ref) != OK)
        {
            for (days = DAYS_0_3; days <= ((TABLE_EIT_SC*)self)->max_4_days; days++)
            {
                sub_table = ((TABLE_EIT_SC*)self)->sub_table[days];
                while (sub_table != NULL)
                {
                    SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                    sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
                }
            }

#if defined(EITSC_FAST_LOAD) || defined(EITSC_OPEN_FILTER_MONITORING)
            sub_table = ((TABLE_EIT_SC*)self)->sub_table_global;

            while(sub_table != NULL)
            {
                SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            }
#else
            return;
#endif /* EITSC_FAST_LOAD || EITSC_OPEN_FILTER_MONITORING */
        }
        else
        {
            for (days = DAYS_0_3; days <= ((TABLE_EIT_SC*)self)->max_4_days; days++)
            {
                sub_table = ((TABLE_EIT_SC*)self)->sub_table[days];
                while (sub_table != NULL)
                {
                    RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                    sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
                }
            }

#if defined(EITSC_FAST_LOAD) || defined(EITSC_OPEN_FILTER_MONITORING)
            sub_table = ((TABLE_EIT_SC*)self)->sub_table_global;

            while(sub_table != NULL)
            {
                RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            }
#endif /* EITSC_FAST_LOAD || EITSC_OPEN_FILTER_MONITORING */
        }
    }

    if(self->acquisition_control == (ACQUISITION_CONTROLLER *)&scheduler)
    {
        /* Check if the xconnection with new TS is being used to keep this table */
        if (GetCommonXconnectionNumber() == xconnection)
        {
    /*
        If transport_ref is valid, that means the xconnection is a result of non-APIManualTune (Can be LIVE, REC or NULL also)
        If previous_ts_ref is invalid we are moving from a APIManualTune based xconn to a non-APIManualTune xconn.
        If previous_ts_ref is valid we are moving from a non-APIManualTune xconn based xconn to a non-APIManualTune xconn.
    */
        if(transport_ref->valid)
        {
            if(previous_ts_ref_valid) /* schedule all days 0-> 3 eit schedule sub-tables */
                {
                    (*self->class->DescheduleTable)(self, xconnection);
            }

#ifdef EITSC_FAST_LOAD
            if (EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
            {
                EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewTransportStreamEITSC","SetEITFastLoadTimer\n"));
                SetEITFastLoadTimer();
            }
            else
#endif /* #ifdef EITSC_FAST_LOAD */
            {
                EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewTransportStreamEITSC","ScheduleTableEITSC\n"));
                EitscScheduleTable(self, common_xconnection_number);
            }

/* This fix is added here since it was missing earlier. It is properly handled in ScheduleTableEitsc */
#ifdef HOME_TS_MON_ENHANCEMENT
            if((f_num_of_eit_actuals_scheduled == 0) && ( EitscScan_IsRunning() == FALSE ))
            {
                StartSIMonitoringOnHomeTS();
            }
#endif /* HOME_TS_MON_ENHANCEMENT */
            }
            else if(previous_ts_ref_valid) /* discard all eit schedule sub-tables */
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewTransportStreamEITSC","Discard All Eitsc Tables"));
                LockTable(self, 0);
                for(days = DAYS_0_3; days <= ((TABLE_EIT_SC*)self)->max_4_days; days++)
                {
                    sub_table = ((TABLE_EIT_SC*)self)->sub_table[days];
                    while(sub_table != NULL)
                    {
#ifdef STORE_EITSC_ONLY_IN_CDB
                    EMPTY_SEGMENT_RANGE(((SUB_TABLE_EIT_SC*)sub_table)->sections_acquired, segment_number, NUM_OF_SEGMENTS);
#endif  /* STORE_EITSC_ONLY_IN_CDB */
                        (*sub_table->class->FreeSections)(sub_table);   /* free section memory */
                        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
                    }
                }

                UnlockTable(self);
            }

            previous_ts_ref_valid = transport_ref->valid;
        }
    }
}

#ifdef EITSC_FAST_LOAD
/* CQ 881507 */
/*******************************************************************************
 *
 *  Function Name : ResetServiceAcquistionStatus
 *  Description   : Reset the status(PULLED OUT) of the services which are all
 *                  pulled out from the fast load. These services
 *                  are pulled out because version update happened on these
 *                  services while fast load is going on.
 *
 *  Parameters    : None
 *  Returns       : None.
 *
 ******************************************************************************/

static void ResetServiceAcquistionStatus(void)
{
    SVC_LIST *curr;
    curr = svc_list_head_ptr;

    /*Search for the service*/
    while (curr != NULL)
    {
        RESET_STATUS(curr->service_acq_status, SVC_LIST_STATE_ACQUISITION_STOPPED);
        curr = curr->next;
    }

}

/*******************************************************************************
 *
 *  Function Name : ScheduleSubTables
 *  Description   : Schedules the subtables either service based or table
 *
 *  Parameters    : int table_type and EIT_SCHED_DAYS days
 *  Changes       : table_eit_sc
 *  Returns       : None.
 *
 ******************************************************************************/
void ScheduleSubTables(void)
{
    SUB_TABLE *sub_table;
    EIT_SCHED_DAYS day;

    for(day = DAYS_0_3; day <= table_eit_sc.max_4_days; day++)
    {
        sub_table = table_eit_sc.sub_table[day];
        while(sub_table != NULL)
        {
            if (STATUS_SET(sub_table->status, ST_ACQUISITION_STOPPED))
            {
                (*sub_table->class->SetPriority)(sub_table, HIGH_PRIORITY);
            }

            if (OK == EitscScheduleSubTable((SUB_TABLE_EIT_SC *)sub_table))
            {
                RESET_STATUS(sub_table->status, ST_ACQUISITION_STOPPED);
            }

            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : UpdateSubTableStatus
 *  Description   :
 *
 *  Parameters    : EIT_SCHED_DAYS days
 *  Changes       : None
 *  Returns       : None.
 *
 ******************************************************************************/
static void UpdateSubTableStatus(EIT_SCHED_DAYS days)
{
    SUB_TABLE *sub_table;

    sub_table = table_eit_sc.sub_table[days];

    while(sub_table != NULL)
    {
            RESET_STATUS(sub_table->status, ST_UPDATING);
            SET_STATUS(sub_table->status, ST_NEW_VERSION);
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}

/*******************************************************************************
 *
 *  Function Name : EitscStartMonitoring
 *  Description   :
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None.
 *
 ******************************************************************************/
static void EitscStartMonitoring(void)
{
#ifdef EITSC_OPEN_FILTER_MONITORING
    EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscStartMonitoring",
        "EitscEnableOpenFilterMonitoring"));
    EitscEnableOpenFilterMonitoring((TABLE *)&table_eit_sc);
#else
    ScheduleSubTables();
#endif /* EITSC_OPEN_FILTER_MONITORING */
}

/*******************************************************************************
 *
 *  Function Name : CheckAndNotifyFastLoadComplete
 *  Description   : Check and Notify Engine EIT Fast Load completion event
 *
 *  Parameters    : i/p EIT_SCHED_DAYS days
 *  Returns       : BOOLEAN : TRUE or FALSE.
 *
 ******************************************************************************/
BOOLEAN CheckAndNotifyFastLoadComplete(EIT_SCHED_DAYS days)
{
    PL_EIT_FAST_LOAD_COMPLETE fast_load_complete;
    EIT_SCHED_DAYS client_config_days;
    BOOLEAN is_notification_required = FALSE;
    BOOLEAN return_status = FALSE;
    STATUS fast_load_config_status = NOT_OK;

    is_notification_required = (CLIENT_IsWaitForFastLoadCompleteOnBootUp() ||
                                    CLIENT_IsNotifyFastLoadCompleteOnBootUp());
    fast_load_config_status = CLIENT_FastLoadCompleteDays(&client_config_days);

    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckAndNotifyFastLoadComplete","client_config_days=%d days=%d isNotificationRequired=%d fast_load_config_status",
                client_config_days, days, is_notification_required));

    if((is_notification_required == TRUE) && (fast_load_config_status == OK) && (days == client_config_days))
    {
        fast_load_complete.days = days;

        OSQEasyPostDlyLoop(&fast_load_complete,
                sizeof(PL_EIT_FAST_LOAD_COMPLETE),
                APP_EV_QUEUE,
                DBM_TASK,
                APP_TASK,
                EV_EIT_FAST_LOAD_COMPLETED,
                DBM_API_WAIT_TICKS,
                DBM_API_TRY_TIMES);
        return_status = TRUE;
    }
    return return_status;
}

/*******************************************************************************
 *
 *  Function Name : GlobalSubTableCompleteEITSC
 *  Description   : Notify application if new version and update EITSC
 *                  structures for the table
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_eit_sc
 *  Returns       : None.
 *
 ******************************************************************************/
static void GlobalSubTableCompleteEITSC(TABLE *self, SUB_TABLE *sub_table)
{
#if (EITSC_FAST_LOAD == EIGHT_DAY)
    SERVICE_REF serviceref = {0};
#endif
    SVC_LIST *curr;
    int indx;
    curr = svc_list_head_ptr;

#if  (EITSC_FAST_LOAD < EIGHT_DAY)
    (*self->acquisition_control->class->DescheduleSubTable)(sub_table);
     g_eit_sc_tbl_complete_cnt++;
    g_svc_count_tbl[g_eitsc_days_acquired] =0;
    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GlobalSubTableCompleteEITSC","Global Subtable Complete for Table Id 0x%x\n",  ((SUB_TABLE_EIT_SC*)sub_table)->table_id));

    if (g_eit_sc_tbl_complete_cnt == DAYS_0_3_TBL_COUNT)
    {
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GlobalSubTableCompleteEITSC", "%d day acquisition complete", g_eitsc_days_acquired));
        g_eitsc_days_acquired+=EITSC_SPLIT_DAY;
        if (g_eitsc_days_acquired < NUM_OF_DAYS )
        {
            g_eit_sc_tbl_complete_cnt = 0;
            UpdateSubTableStatus(DAYS_0_3);
            EitscScheduleOpenFilterAcquisition((TABLE *)&table_eit_sc);
#if defined(EITSC_FAST_LOAD_DEBUG)
            EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GlobalSubTableCompleteEITSC","%d days acquired Time Taken: %u\n",g_eitsc_days_acquired, (OSTimeGet() - eitsc_start_time)*10));
#endif
        }
        else
        {
#if defined(EITSC_FAST_LOAD_DEBUG)
            EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GlobalSubTableCompleteEITSC","%d days acquired Time Taken: %u\n",g_eitsc_days_acquired, (OSTimeGet() - eitsc_start_time)*10));
#endif
            g_eitsc_days_acquired = 0;
            g_eit_sc_tbl_complete_cnt = DAYS_0_3_TBL_COUNT;
            curr = svc_list_head_ptr;
            while (curr != NULL)
            {
                for(indx=0;indx<NUM_OF_DAYS;indx++)
                {
/*CQ 897288*/
                    curr->state[indx]  = (SERVICE_STATE)SVC_EMPTY;
                    g_svc_count_tbl[indx]=0;
                }
                curr = curr->next;
            }

            EitscDisableOpenFilterSubtable(self, TID_EIT_SC_DAYS_0_3_ACTUAL);
            EitscDisableOpenFilterSubtable(self, TID_EIT_SC_DAYS_0_3_OTHER);
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GlobalSubTableCompleteEITSC","Disable Global Subtable 50 and 60\n"));
            if ((((TABLE_EIT_SC*)self)->max_4_days == DAYS_0_3) || (CheckAndNotifyFastLoadComplete(DAYS_0_3) == TRUE))
            {
                table_eit_sc.acquisition_state = EITSC_TABLE_STATE_MONITORING;
                EitscStartMonitoring();
                /* CQ 881507 */
                ResetServiceAcquistionStatus();
            }
            else
            {
                EitscAddOpenFilterSubtable(self, TID_EIT_SC_DAYS_4_7_ACTUAL, DAYS_4_7);
                EitscAddOpenFilterSubtable(self, TID_EIT_SC_DAYS_4_7_OTHER, DAYS_4_7);
                EitscScheduleOpenFilterAcquisition((TABLE *)&table_eit_sc);
            }
        }
    }
    else if (g_eit_sc_tbl_complete_cnt == DAYS_4_7_TBL_COUNT)
    {
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GlobalSubTableCompleteEITSC", "%d day acquisition complete", g_eitsc_days_acquired));

        g_eitsc_days_acquired+=EITSC_SPLIT_DAY;
        if (g_eitsc_days_acquired < NUM_OF_DAYS )
        {
            g_eit_sc_tbl_complete_cnt = DAYS_0_3_TBL_COUNT;
            UpdateSubTableStatus(DAYS_4_7);
            EitscScheduleOpenFilterAcquisition((TABLE *)&table_eit_sc);
#if defined(EITSC_FAST_LOAD_DEBUG)
            EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GlobalSubTableCompleteEITSC"," %d days acquired Time Taken: %u\n",g_eitsc_days_acquired, (OSTimeGet() - eitsc_start_time)*10));
#endif
        }
        else
        {
#if defined(EITSC_FAST_LOAD_DEBUG)
            EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GlobalSubTableCompleteEITSC"," %d days acquired Time Taken: %u\n",g_eitsc_days_acquired, (OSTimeGet() - eitsc_start_time)*10));
#endif
            g_eitsc_days_acquired = 0;
            g_eit_sc_tbl_complete_cnt = 0;
            table_eit_sc.acquisition_state = EITSC_TABLE_STATE_MONITORING;
                EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GlobalSubTableCompleteEITSC","Fast load Complete\n"));
            EitscDisableOpenFilterSubtable(self, TID_EIT_SC_DAYS_4_7_ACTUAL);
            EitscDisableOpenFilterSubtable(self, TID_EIT_SC_DAYS_4_7_OTHER);
            EIT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GlobalSubTableCompleteEITSC"," Scheduling Normal Subtables \n"));

            /* Notify to Application */
            CheckAndNotifyFastLoadComplete(DAYS_4_7);
            EitscStartMonitoring();
            ResetServiceAcquistionStatus();
        }
    }

#elif (EITSC_FAST_LOAD == EIGHT_DAY)
    (*self->acquisition_control->class->DescheduleSubTable)(sub_table);
    /*Remove the subtable permanently as the Version update is done using normal Service Subtables*/
    EitscDisableOpenFilterSubtable(self, ((SUB_TABLE_EIT_SC*)sub_table)->table_id);
     g_eit_sc_tbl_complete_cnt++;
    EIT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GlobalSubTableCompleteEITSC","Global Subtable Complete for Table Id 0x%x\n",  ((SUB_TABLE_EIT_SC*)sub_table)->table_id));
    if (g_eit_sc_tbl_complete_cnt == (((TABLE_EIT_SC*)self)->max_4_days * 2 + 2))
    {
        table_eit_sc.acquisition_state = EITSC_TABLE_STATE_MONITORING;
        g_eit_sc_tbl_complete_cnt = 0;
#if defined(EITSC_FAST_LOAD_DEBUG)
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GlobalSubTableCompleteEITSC","8 days acquired Time Taken: %u\n",(OSTimeGet() - eitsc_start_time)*10));
#endif
        /* Notify to Application */
        CheckAndNotifyFastLoadComplete(DAYS_4_7);
        EitscStartMonitoring();
    }
#endif
}

#else
/*******************************************************************************
 *
 *  Function Name : CalculateIfDayInSubTable
 *  Description   : Check if day given is in subtable.
 *
 *  Parameters    : SUB_TABLE *sub_table, EIT_SCHED_DAYS days
 *  Changes       : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN CalculateIfDayInSubTable(SUB_TABLE *sub_table, EIT_SCHED_DAYS days)
{
  BOOLEAN in_subtable = FALSE;

  switch(days)
  {
    case DAYS_0_3:
      if((((((SUB_TABLE_EIT_SC *)sub_table)->last_table_id) >= TID_EIT_SC_DAYS_0_3_ACTUAL) &&
        ((((SUB_TABLE_EIT_SC *)sub_table)->last_table_id) <= TID_EIT_SC_DAYS_28_31_ACTUAL)) ||
         (((((SUB_TABLE_EIT_SC *)sub_table)->last_table_id) >= TID_EIT_SC_DAYS_0_3_OTHER) &&
         ((((SUB_TABLE_EIT_SC *)sub_table)->last_table_id) <= TID_EIT_SC_DAYS_28_31_OTHER)))
      {
        in_subtable = TRUE;
      }
      break;
    case DAYS_4_7:
      if((((((SUB_TABLE_EIT_SC *)sub_table)->last_table_id) >= TID_EIT_SC_DAYS_4_7_ACTUAL) &&
        ((((SUB_TABLE_EIT_SC *)sub_table)->last_table_id) <= TID_EIT_SC_DAYS_28_31_ACTUAL)) ||
         (((((SUB_TABLE_EIT_SC *)sub_table)->last_table_id) >= TID_EIT_SC_DAYS_4_7_OTHER) &&
         ((((SUB_TABLE_EIT_SC *)sub_table)->last_table_id) <= TID_EIT_SC_DAYS_28_31_OTHER)))
      {
        in_subtable = TRUE;
      }
      break;
    default:
      break;
  }
  return(in_subtable);
}
#endif

/*******************************************************************************
 *
 *  Function Name : SubTableCompleteEITSC
 *  Description   : Notify application if new version and update EITSC
 *                  structures.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : table_eit_sc
 *  Returns       : None.
 *
 ******************************************************************************/
static void SubTableCompleteEITSC(TABLE *self, SUB_TABLE *sub_table)
{
    TID_EXTENSIONS eit_sc_extensions;
#if (defined(CDB_USED) && !defined(STORE_EITSC_ONLY_IN_CDB))
    CDB_PL_SUBTABLE_COMPLETE cdb_st_complete_payload;
#endif

#if (defined(HOME_TS_MON_ENHANCEMENT) || defined(EITSC_SCAN_SUPPORT))
    XCONNECTION common_xconnection_number;
    TRANSPORT_REF current_ts_ref;
    BOOLEAN is_eit_actual = FALSE;
#endif /* HOME_TS_MON_ENHANCEMENT */

#ifdef STORE_EITSC_ONLY_IN_CDB
    SERVICE_REF serv_ref;
    UBYTE segment_number;
#else
    HUFF_PL_COMPRESS_SUBTABLE comp_payload;
    BOOLEAN compress;
#endif

#ifdef EIT_PERIODIC_FAST_LOAD
XCONNECTION xconn;
#endif

#ifndef EIT_PERIODIC_FAST_LOAD
    /* Even collected or timed out, next try is with NORMAL_PRIORITY only */
    (*sub_table->class->SetPriority)(sub_table, NORMAL_PRIORITY);
#endif

#ifdef EITSC_FAST_LOAD
    if((EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state) && (sub_table->table_id_extension_1 == 0))
    {
#ifdef EIT_PERIODIC_FAST_LOAD
        xconn = GetCommonXconnectionNumber();
        (*table_eit_sc.class->DescheduleTable)((TABLE *)(void *)&table_eit_sc, xconn);

        SetPeriodicEITFastLoadScheduleTimer();
#else
        GlobalSubTableCompleteEITSC(self, sub_table);
#endif
        return;
    }
#endif

#ifdef TRUST_EITSC_FLAG_FROM_SDT
    /* The flag has to be reset, because whenever this function is called,
    it means that the subtable has been removed from the scheduler and hece
    the staus of the flag should reflect the same.*/
    RESET_FLAG(((SUB_TABLE_EIT_SC *)sub_table)->eitsc_flag_in_sdt, EITSC_ST_SCHEDULED);
#endif /* TRUST_EITSC_FLAG_FROM_SDT */

#if (defined(HOME_TS_MON_ENHANCEMENT) || defined(EITSC_SCAN_SUPPORT))
    common_xconnection_number = GetCommonXconnectionNumber();
    XCGetCurrentTransportRef(common_xconnection_number,&current_ts_ref);
    if((f_num_of_eit_actuals_scheduled > 0) &&
       (current_ts_ref.transport_stream_id == sub_table->table_id_extension_2) &&
       (current_ts_ref.original_network_id == sub_table->table_id_extension_3))
    {
        is_eit_actual = TRUE;
        f_num_of_eit_actuals_scheduled--;
        if(f_num_of_eit_actuals_scheduled == 0)
        {
            if( EitscScan_IsRunning() == TRUE )
            {
                (void)EitscScan_TuneToNextTS();
            }
            else
            {
                StartSIMonitoringOnHomeTS();
            }
        }
    }
#endif /* HOME_TS_MON_ENHANCEMENT */

/*CQ783160*/
/*transfering intermediate data to compacted data for each day EIT acquisition is avoided and
it is done on only subtable complete i.e completion of 4days EIT schedule*/
    if ((*sub_table->class->Status)(sub_table, ST_NEW_VERSION) &&
            (*sub_table->class->Status)(sub_table, ST_COMPLETE))
    {
#ifdef EITSC_OPEN_FILTER_MONITORING
        RESET_STATUS(sub_table->status, ST_SCHEDULED_FOR_ACQ);
        if (EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
        {
            table_eit_sc.num_subtables_attempted++;
            EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompleteEITSC",
                "num_subtables_attempted %d, num of tot subtables %d",
                table_eit_sc.num_subtables_attempted,
                (table_eit_sc.number_of_services * (table_eit_sc.max_4_days + 1))));
        }
#endif /* EITSC_OPEN_FILTER_MONITORING */

#if !defined(STORE_EITSC_ONLY_IN_CDB)
        /* transfer intermediate data to compacted data */
        /* subtable must be complete and inter should != NULL */
        if (((SUB_TABLE_EIT_SC*)sub_table)->inter != NULL)
        {
            compress = (((SUB_TABLE_EIT_SC*)sub_table)->inter->events_stored & EIT_DATA_FLAG_NVOD) ? FALSE:TRUE;
            if (EitInter2Comp(sub_table) == OK)
            {
                /*CQ783160*/
                if ((compress == TRUE) &&
                    ((GetHuffmanState() == HUFF_BUILD_TREE) || (GetHuffmanState() == HUFF_READY)))
                {
                    /* Notify huffman task */
                    comp_payload.service_ref.service_id = sub_table->table_id_extension_1;
                    comp_payload.service_ref.transport_stream_id = sub_table->table_id_extension_2;
                    comp_payload.service_ref.original_network_id = sub_table->table_id_extension_3;
                    comp_payload.start_date = ((SUB_TABLE_EIT_SC*)(void *)sub_table)->norm_start_date;
#ifdef HUFF_MAN_NO_QUEUE
                    if (huff_man_subtable_index >= (NUM_OF_EIT_SC_SUB_TABLES/NUM_OF_4_DAYS))
                    {
                        huff_man_subtable_index = 0;
                    }
                    if (huff_man_subtable[huff_man_subtable_index].service_ref.service_id == 0)
                    {
                        huff_man_subtable[huff_man_subtable_index] = comp_payload;
                        huff_man_subtable_index++;
                    }
                    OSSemPost(huff_sync_sem);
#else /* #ifdef HUFF_MAN_NO_QUEUE */
                    OSQEasyPost(&comp_payload, sizeof(comp_payload), HUFF_EV_QUEUE, DBM_TASK,
                                HUFF_TASK, HUFF_EV_COMPRESS_SUBTABLE);
#endif /* #ifdef HUFF_MAN_NO_QUEUE */
                }
            }
        }
#endif /* #if !defined(STORE_EITSC_ONLY_IN_CDB)*/

        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteEITSC", "EIT Completed S:%u\tD:%i  (%d of %d)", sub_table->table_id_extension_1,
                                                        ((SUB_TABLE_EIT_SC *)sub_table)->days,
                                                        f_EIT_memory_usage, f_EIT_current_allowed_mem_usage));
        (*sub_table->class->GetExtensions)(sub_table, &eit_sc_extensions);

#if (defined(CDB_USED) && !defined(STORE_EITSC_ONLY_IN_CDB))

        CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompleteEITSC",
            "SubtableComplete for S_ID=%d, Days=%d LastTableId=%d\n", eit_sc_extensions.table_id_extension_1,
            (((SUB_TABLE_EIT_SC *)sub_table)->class->GetDays)(sub_table),
            ((SUB_TABLE_EIT_SC *)sub_table)->last_table_id));

        CDBTaskSemPost();
        cdb_st_complete_payload.s_ref.service_id = eit_sc_extensions.table_id_extension_1;
        cdb_st_complete_payload.s_ref.transport_stream_id = eit_sc_extensions.table_id_extension_2;
        cdb_st_complete_payload.s_ref.original_network_id = eit_sc_extensions.table_id_extension_3;
/*CQ 897288*/
        cdb_st_complete_payload.last_4_day_set = (EIT_SCHED_DAYS)(((SUB_TABLE_EIT_SC *)sub_table)->last_table_id & SI_LOWER_NIBBLE_MASK);
        cdb_st_complete_payload.current_4_day_set = (((SUB_TABLE_EIT_SC *)sub_table)->class->GetDays)(sub_table);

        OSQEasyPost(&cdb_st_complete_payload, sizeof(CDB_PL_SUBTABLE_COMPLETE), CDB_EV_QUEUE,
            OSGetTaskID(), CDB_TASK, CDB_EV_SUB_TABLE_COMPLETE);
#endif /* #if (defined(CDB_USED) && !defined(STORE_EITSC_ONLY_IN_CDB)) */
/*New eitsc notification is sent for eit fast load case also*/
#ifdef EITSC_FAST_LOAD
        if((*sub_table->class->Status)(sub_table, ST_COMPLETE))
        {
            NewEitSc(&eit_sc_extensions, (((SUB_TABLE_EIT_SC *)sub_table)->class->GetDays)(sub_table));   /* notify app */
        }
#else /* #ifdef EITSC_FAST_LOAD */
        NewEitSc(&eit_sc_extensions, (((SUB_TABLE_EIT_SC *)sub_table)->class->GetDays)(sub_table));   /* notify app */

#ifdef CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS
        UpdateFullScheduleCollectionStatus(IsCommonXconnOnRegisteredHomeTS(),(SUB_TABLE_EIT_SC *)sub_table);
#endif /* CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS */

        if (!(*sub_table->class->Status)(sub_table, ST_FULL_DEPTH_SCHEDULE))
        {
            /*
             * This bit of code should generally get executed once, the first time a 0-3 subtable completes
             * At that point all other days subtables should be scheduled for that service - if it exists in the stream
             * They will then all be in the queue for the filters and get updated as required and
             * will not be removed unless that service is deleted.
             * If the other days are not in the stream then we don't set this subtables ST_FULL_DEPTH_SCHEDULE status and
             * we'll try again next time it completes
             */
            SUB_TABLE *other_days_sub_table;
            EIT_SCHED_DAYS days;

            for (days = DAYS_4_7; days <= table_eit_sc.max_4_days; days++)
            {
                /* check for other days schdule */
                other_days_sub_table = GetEitScSubTable(self, &eit_sc_extensions, days);
                if(other_days_sub_table != NULL)
                {
                    /*
                    * Check avaiablity - i.e. does this subtable indicate
                    * that there are more days available on the stream?
                    */
                    if(CalculateIfDayInSubTable(sub_table, days) != FALSE)
                    {
#if (defined(HOME_TS_MON_ENHANCEMENT) || defined(EITSC_SCAN_SUPPORT))
                        if(is_eit_actual != TRUE) /*For EIT Actuals, all subtables for all days are scheduled in ScheduleTableEITSC*/
#endif /* HOME_TS_MON_ENHANCEMENT */
                        {
                            /* deschedule and free sections just in case! */
                            (void)EitscDescheduleSubTable((SUB_TABLE_EIT_SC *)other_days_sub_table);
                            (*other_days_sub_table->class->FreeSections)(other_days_sub_table);
                            (void)EitscScheduleSubTable((SUB_TABLE_EIT_SC *)other_days_sub_table);
                        }

                        /*
                        * Set ST_FULL_DEPTH_SCHEDULE so we don't re-sched other days
                        * when this subtable next completes
                        */
                        SET_STATUS(sub_table->status, ST_FULL_DEPTH_SCHEDULE);
                        /* set status for other days */
                        SET_STATUS(other_days_sub_table->status, ST_FULL_DEPTH_SCHEDULE);
                    }
                }
            }
        }
#endif
    }
    else if ((*sub_table->class->Status)(sub_table, ST_UNAVAILABLE))
    {
#ifdef EITSC_OPEN_FILTER_MONITORING
        if (EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
        {
            table_eit_sc.num_subtables_attempted++;
            EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompleteEITSC",
                "Timed out num_subtables_attempted %d, num of tot subtables %d",
                table_eit_sc.num_subtables_attempted,
                (table_eit_sc.number_of_services * (table_eit_sc.max_4_days + 1))));
        }
#endif /* EITSC_OPEN_FILTER_MONITORING */

        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteEITSC", "EIT Timed out on service S:%d \t D:%i", sub_table->table_id_extension_1,
                                                        ((SUB_TABLE_EIT_SC *)sub_table)->days));
#ifdef STORE_EITSC_ONLY_IN_CDB
        /*CQ 666245*/
        serv_ref.service_id = sub_table->table_id_extension_1;
        serv_ref.transport_stream_id = sub_table->table_id_extension_2;
        serv_ref.original_network_id = sub_table->table_id_extension_3;
        if(((SUB_TABLE_EIT_SC *)sub_table)->inter_start_date != 0)
        {
            (void)CDB_CCI_SubtableTimeout(&serv_ref, ((SUB_TABLE_EIT_SC *)sub_table)->days, ((SUB_TABLE_EIT_SC *)sub_table)->inter_start_date);
        }

        for (segment_number = 0; segment_number < NUM_OF_SEGMENTS; segment_number++)
        {
            EMPTY_SEGMENT(((SUB_TABLE_EIT_SC*)sub_table)->sections_acquired, segment_number);
        }
        (((SUB_TABLE_EIT_SC*)sub_table)->class->FreeSections)((SUB_TABLE*)sub_table);
#endif
    }

    if(EitscScan_IsRunning() == FALSE)
    {
        /* During first time collection, for projects which are having open filter collection and/or monitoring,
                subtables needn't to be rescheduled for monitoring, as they will be taken care during monitoring phase
           During monitoring phase, if subtables were scheduled for collecting updated data, and if they got timedout
                then those subtables are rescheduled here
   */
#if defined (EITSC_OPEN_FILTER_MONITORING) || defined (EITSC_FAST_LOAD)
        if (EITSC_TABLE_STATE_MONITORING == table_eit_sc.acquisition_state)
#endif
        {
#ifdef EITSC_OPEN_FILTER_MONITORING
            if ((*sub_table->class->Status)(sub_table, ST_UNAVAILABLE))
#endif
            {
                (void)EitscScheduleSubTable((SUB_TABLE_EIT_SC *)sub_table);
            }
        }


/* For fast load projects, open filter monitoring will be started after Global subtable complete, so it is not handled here */
#if defined (EITSC_OPEN_FILTER_MONITORING) && !defined(EITSC_FAST_LOAD)
    if ((table_eit_sc.acquisition_state == EITSC_TABLE_STATE_ACQUISITION) &&
        (table_eit_sc.num_subtables_attempted >= (table_eit_sc.number_of_services * (table_eit_sc.max_4_days + 1))))
        {
            EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompleteEITSC",
                "calling EitscEnableOpenFilterMonitoring num_subtables_attempted %d, num of tot subtables %d", table_eit_sc.num_subtables_attempted,
                (table_eit_sc.number_of_services * (table_eit_sc.max_4_days + 1))));
            EitscEnableOpenFilterMonitoring(self);
        }
#endif
    }
}

/*******************************************************************************
 *
 *  Function Name : GetEitScTableId
 *  Description   : Get table_id of given subtable based on TS reference of
 *                  current Transport Stream, not the values inside the tables.
 *                  (subtable could be acquired in other transpor stream).
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : None.
 *  Returns       : UBYTE
 *
 ******************************************************************************/
static UBYTE GetEitScTableId(TABLE *self, SUB_TABLE *sub_table)
{
  /* The parameter self is unused, but it is passed in to maintain
     a common signature for the GetTableId functions. */
  UBYTE table_id;
  TRANSPORT_REF transport_ref;
  TID_EXTENSIONS st_extensions;
  EIT_SCHED_DAYS days = (*((SUB_TABLE_EIT_SC *)sub_table)->class->GetDays)(sub_table);
#ifdef CORE_SCH_EITSC_ALWAYS_ON_HOME_TS
  DELIVERY_DESC delivery_desc;
  STATUS status = NOT_OK;
#endif

    if(self->acquisition_control == (ACQUISITION_CONTROLLER *)&scheduler)
    {
         CurrentTransportReference(&transport_ref, (*sub_table->class->GetXconnection)(sub_table));

         (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

#ifdef EITSC_FAST_LOAD
         if(st_extensions.table_id_extension_1 == 0)
         {
             table_id = ((SUB_TABLE_EIT_SC *)sub_table)->table_id;
             return table_id;
         }
#endif

/* The below define is used for Astro IP MDU in which SI is always collected from home TS as a result of which in SI multicast always
     has EIT-SC actual for all services in home TS and EIT SC others for services which are not in home TS
     Hence we schedule as actual if the TS id of the requested service is equal to that of Home TS else we schedule it as others.
     i.e we schedule for EIT-SC as if we are on home TS even though we are not in home TS */
#ifdef CORE_SCH_EITSC_ALWAYS_ON_HOME_TS
         /* CQ784902: The above flag wil be defined in the Hybrid image but it shud
            come into picture only when the box is in IPMDU mode hence the below condition */
         memset((void *)&delivery_desc , 0 , sizeof(DELIVERY_DESC));

         status = SvmGetManualTuneDeliveryDesc(&delivery_desc);

         if((OK == status) &&
            (IP_DELIVERY_TAG == delivery_desc.tag) &&
            (TRUE == g_home_ts_parameters_valid))
         {
             if((st_extensions.table_id_extension_2 == g_home_ts_transport_stream_id) &&
                 (st_extensions.table_id_extension_3 == g_home_ts_network_id))
             {
                 table_id = eit_sc_actual_tids[days];
             }
             else
             {
             /* CQ 1477442: MiniGuide feature */
                 table_id = GetEitScOthersTableID(days);
             }
         }
         else
         {
              if((transport_ref.transport_stream_id == st_extensions.table_id_extension_2) &&
                  (transport_ref.original_network_id == st_extensions.table_id_extension_3))
              {
                 table_id = eit_sc_actual_tids[days];
              }
              else
              {
              /* CQ 1477442: MiniGuide feature */
                 table_id = GetEitScOthersTableID(days);
              }
         }
#else
         /*** CQ679078 ***/
         /* EITSC tables of all services will be transmitted as others in IPTV. If user is
            watching a service and updates are transmitted for that service then updates
            will not be acquired as it is scheduled as EITSC actual table */
         if((transport_ref.transport_stream_id == st_extensions.table_id_extension_2) &&
            (transport_ref.original_network_id == st_extensions.table_id_extension_3) &&
            /* GET - IP  CQ1134276 */
            /* Checks IP/Memory Frontend producer */
            (FALSE == XCIsIPMEProducer((*sub_table->class->GetXconnection)(sub_table))))
         {
             table_id = eit_sc_actual_tids[days];
         }
         else
         {
         /* CQ 1477442: MiniGuide feature */
             table_id = GetEitScOthersTableID(days);
         }
#endif /* CORE_SCH_EITSC_ALWAYS_ON_HOME_TS */
    }
    else
    {
        /*This IP case is not handled for Mini Guide feature*/
        /* this is OOB so must be eit-sc(o) */
        table_id = eit_sc_other_tids[days];
    }

  return(table_id);
}

/* CQ 1477442: MiniGuide feature */
/*******************************************************************************
 *
 *  Function Name : GetEitScOthersTableID
 *  Description   : Gives the table ID for EIT SC Others
 *
 *  Parameters    : EIT_SCHED_DAYS days
 *  Changes       : None
 *  Returns       : Table ID of EITSC Others
 *
 ******************************************************************************/
static UBYTE GetEitScOthersTableID(EIT_SCHED_DAYS days)
{
    UBYTE table_id = 0;
#ifdef CORE_CONFIG_EITSCHO_IN_ACTUAL_TID
    /*This is to handle the case when EITSC others is transmitted with the actual table ID*/
        table_id = eit_sc_actual_tids[days];
#else
        table_id = eit_sc_other_tids[days];
#endif
    return table_id;
}
/*******************************************************************************
 *
 *  Function Name : GetEitScTableId
 *  Description   : Adding EITSC service subtable
 *
 *  Parameters    : TABLE *self, SERVICE_REF *service_ref, EIT_SCHED_DAYS days
 *  Changes       : None.
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS EitscAddServiceSubtable(TABLE *self, SERVICE_REF *service_ref, EIT_SCHED_DAYS days)
{
    STATUS status = EIT_SERVICE_ENABLED;
    SUB_TABLE *sub_table = NULL;
    TID_EXTENSIONS st_extensions;
    TRANSPORT_REF transport_ref;
    BOOLEAN schedule_eit = FALSE;
#ifdef TRUST_EITSC_FLAG_FROM_SDT
    SERV_INFO serv_info = {0};
    STATUS sdt_status = APIServiceInfo(service_ref, &serv_info);
#endif /* TRUST_EITSC_FLAG_FROM_SDT */

    st_extensions.table_id_extension_1 = service_ref->service_id;
    st_extensions.table_id_extension_2 = service_ref->transport_stream_id;
    st_extensions.table_id_extension_3 = service_ref->original_network_id;
    st_extensions.sub_table_id_mask = EXTENSIONS_123;
    schedule_eit = CurrentTransportReference(&transport_ref, GetCommonXconnectionNumber());

    if((sub_table = (*free_eit_sc_sub_tables.Pop)(&free_eit_sc_sub_tables)) != NULL)
    {
        (*sub_table->class->SetExtensions)(sub_table, &st_extensions);
        if(AddSubTableEITSC(self, sub_table, days) != FALSE)
        {
            if(ActionStopSIAcquire(self,&transport_ref) != OK)
            {
                SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
            }

            if((schedule_eit != FALSE) && (EitScGetFlashState() != FLASH_ACCESSING))
            {
#ifdef TRUST_EITSC_FLAG_FROM_SDT
                /* Set the eitsc_flag_in_sdt provided the SDT is acquired */
                if(sdt_status == OK)
                {
                    if(serv_info.eitsc_flag == TRUE)
                    {
                        SET_FLAG(((SUB_TABLE_EIT_SC *)sub_table)->eitsc_flag_in_sdt, EITSC_AVAILABLE);
                        SET_FLAG(((SUB_TABLE_EIT_SC *)sub_table)->eitsc_flag_in_sdt, SDT_ACQUIRED);
                        EITSCFLG_SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscAddServiceSubtable",
                                        "EITSC scheduled flag is TRUE for Svc <%d %d %d>",
                                        service_ref->service_id, service_ref->transport_stream_id,
                                        service_ref->original_network_id));
                    }
                    else
                    {
                        RESET_FLAG(((SUB_TABLE_EIT_SC *)sub_table)->eitsc_flag_in_sdt, EITSC_AVAILABLE);
                        SET_FLAG(((SUB_TABLE_EIT_SC *)sub_table)->eitsc_flag_in_sdt, SDT_ACQUIRED);

                        EITSCFLG_SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscAddServiceSubtable",
                                        "EITSC scheduled flag is FALSE for Svc <%d %d %d>",
                                        service_ref->service_id, service_ref->transport_stream_id,
                                        service_ref->original_network_id));
                    }
                }
                else
                {
                    RESET_FLAG(((SUB_TABLE_EIT_SC *)sub_table)->eitsc_flag_in_sdt, EITSC_AVAILABLE);
                    RESET_FLAG(((SUB_TABLE_EIT_SC *)sub_table)->eitsc_flag_in_sdt, SDT_ACQUIRED);
                    EITSCFLG_SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscAddServiceSubtable",
                                    "SDT is not acquired yet for Svc <%d %d %d>",
                                    service_ref->service_id, service_ref->transport_stream_id,
                                    service_ref->original_network_id));
                }
#endif /* TRUST_EITSC_FLAG_FROM_SDT */

                if(TRUE == EitscIsStateProperToScheduleSubTable())
                {
                    if(days == DAYS_0_3)
                    {
                       (void)EitscScheduleSubTable((SUB_TABLE_EIT_SC *)sub_table);
                    }
                }
                else
                {
                    EITSCFLG_SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscAddServiceSubtable",
                            "Resetting the EITSC_ST_SCHEDULED bit for the svc <%d %d %d>, days: %d",
                            service_ref->service_id, service_ref->transport_stream_id,
                            service_ref->original_network_id, days));
                }
            }
        }
        else
        {
            (*free_eit_sc_sub_tables.Push)(&free_eit_sc_sub_tables, sub_table);
            status = EIT_MAX_SERVICES_ENABLED;
        }
    }
    else
    {
        status = EIT_MAX_SERVICES_ENABLED;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EnableServiceEITSC
 *  Description   : Request the acquisition of the EIT-SCH of given service
 *
 *  Parameters    : TABLE *self, SERVICE_REF *service_ref
 *  Changes       : table_eit_sc, scheduler
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS EnableServiceEITSC(TABLE *self, SERVICE_REF *service_ref)
{
    STATUS status = EIT_SERVICE_ENABLED;
    EIT_SCHED_DAYS days;
    TID_EXTENSIONS st_extensions;

    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServiceEITSC",
        "Service %u,  %dK allocated for EITSC",
        service_ref->service_id, EIT_MAX_CMM_MEM_USAGE));
    st_extensions.table_id_extension_1 = service_ref->service_id;
    st_extensions.table_id_extension_2 = service_ref->transport_stream_id;
    st_extensions.table_id_extension_3 = service_ref->original_network_id;
    st_extensions.sub_table_id_mask = EXTENSIONS_123;

    if(GetEitScSubTable(self, &st_extensions, DAYS_0_3) == NULL)
    {
        if(((TABLE_EIT_SC*)self)->number_of_services < ((TABLE_EIT_SC*)self)->max_number_services)
        {
            for(days = DAYS_0_3; days <= ((TABLE_EIT_SC*)self)->max_4_days; days++)
            {
                status = EitscAddServiceSubtable(self, service_ref, days);
                if (EIT_SERVICE_ENABLED != status)
                {
                    break;
                }
            }

            if (EIT_SERVICE_ENABLED == status)
            {
                ((TABLE_EIT_SC*)self)->number_of_services++;
                CalculateEventSegments(self);
            }
        }
        else
        {
            status = EIT_MAX_SERVICES_ENABLED;
        }
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : DisableServiceEITSC
 *  Description   : Disable acquisition of EIT-SCH of given service.
 *
 *  Parameters    : TABLE *self, SERVICE_REF *service_ref
 *  Changes       : table_eit_sc, scheduler...
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableServiceEITSC(TABLE *self, SERVICE_REF *service_ref)
{
    STATUS status = EIT_SERVICE_NOT_ENABLED;
    TID_EXTENSIONS st_extensions;
    TRANSPORT_REF transport_ref;
    BOOLEAN         eit_scheduled = TRUE;
    SUB_TABLE       *sub_table = NULL;
    EIT_SCHED_DAYS  days = DAYS_0_3;

    st_extensions.table_id_extension_1 = service_ref->service_id;
    st_extensions.table_id_extension_2 = service_ref->transport_stream_id;
    st_extensions.table_id_extension_3 = service_ref->original_network_id;
    st_extensions.sub_table_id_mask = EXTENSIONS_123;
    eit_scheduled = CurrentTransportReference(&transport_ref,GetCommonXconnectionNumber());

    for(days = DAYS_0_3; days <= ((TABLE_EIT_SC*)self)->max_4_days; days++)
    {
        if((sub_table = RemoveEitScSubTable(self, &st_extensions, days)) != NULL)
        {
            status = EIT_SERVICE_DISABLED;
            /* deschedule if currently scheduled */
            if(eit_scheduled == TRUE)
            {
#ifdef EITSC_OPEN_FILTER_MONITORING
                if (((TABLE_EIT_SC*)self)->acquisition_state == EITSC_TABLE_STATE_MONITORING)
                {
                    if (STATUS_SET(sub_table->status, ST_SCHEDULED_FOR_ACQ))
                    {
                        (void)EitscDescheduleSubTable((SUB_TABLE_EIT_SC *)sub_table);
                        RESET_STATUS(sub_table->status, ST_SCHEDULED_FOR_ACQ);
                    }
                }
                else
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */
                {
#ifdef EITSC_FAST_LOAD
                    if (((TABLE_EIT_SC*)self)->acquisition_state == EITSC_TABLE_STATE_MONITORING)
                    {
                        (void)EitscDescheduleSubTable((SUB_TABLE_EIT_SC *)sub_table);
                        RESET_STATUS(sub_table->status, ST_SCHEDULED_FOR_ACQ);
                    }
#else /* #ifdef EITSC_FAST_LOAD */
                    {
                        (void)EitscDescheduleSubTable((SUB_TABLE_EIT_SC *)sub_table);
                        RESET_STATUS(sub_table->status, ST_SCHEDULED_FOR_ACQ);
                    }
#endif /* #ifdef EITSC_FAST_LOAD */
                }
            }

            (*sub_table->class->FreeSections)(sub_table);
#ifdef EITSC_OPEN_FILTER_MONITORING
            EitscDbRemoveServiceSubtable((SUB_TABLE_EIT_SC *)sub_table);
            if ((((TABLE_EIT_SC*)self)->acquisition_state == EITSC_TABLE_STATE_ACQUISITION) &&
            (STATUS_SET(sub_table->status, ST_COMPLETE) || STATUS_SET(sub_table->status, ST_UNAVAILABLE)))
            {
                ((TABLE_EIT_SC*)self)->num_subtables_attempted--;
                EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DisableServiceEITSC",
                            "sub table removed svc <%d %d %d> days %d",
                            sub_table->table_id_extension_1, sub_table->table_id_extension_2,
                            sub_table->table_id_extension_3, ((SUB_TABLE_EIT_SC *)sub_table)->days));
            }
#endif /* EITSC_OPEN_FILTER_MONITORING */
            (*free_eit_sc_sub_tables.Push)(&free_eit_sc_sub_tables, sub_table);
        }
        else
        {
            EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DisableServiceEITSC",
                "SUSPICIOUS!!! Removing subtable failed <%u %u %u>",
                st_extensions.table_id_extension_1, st_extensions.table_id_extension_2, st_extensions.table_id_extension_3));
            break;
        }
    }

    if( status == EIT_SERVICE_DISABLED)
    {
        g_number_eit_sched_sub_tables--;
        ((TABLE_EIT_SC*)self)->number_of_services--;
        CalculateEventSegments(self);

        /* For fast load projects, open filter monitoring will be started after Global subtable complete, so it is not handled here */
#if defined (EITSC_OPEN_FILTER_MONITORING) && !defined(EITSC_FAST_LOAD)
        if ((table_eit_sc.acquisition_state == EITSC_TABLE_STATE_ACQUISITION) &&
        (table_eit_sc.num_subtables_attempted >= (table_eit_sc.number_of_services * (table_eit_sc.max_4_days + 1))))
        {
            EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompleteEITSC",
                 "calling EitscEnableOpenFilterMonitoring num_subtables_attempted %d num of tot subtables %d",
                 table_eit_sc.num_subtables_attempted,
                 (table_eit_sc.number_of_services * (table_eit_sc.max_4_days + 1))));
            EitscEnableOpenFilterMonitoring(self);
        }
#endif
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : EitscDisableAllSubtables
 *  Description   :
 *
 *  Parameters    : TABLE *self
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void EitscDisableAllSubtables(TABLE *self)
{
    TID_EXTENSIONS  st_extensions = {0, 0, 0, EXTENSIONS_NONE};
    TRANSPORT_REF   transport_ref;
    SUB_TABLE       *sub_table = NULL;
    BOOLEAN         eit_scheduled = TRUE;
    EIT_SCHED_DAYS  days = DAYS_0_3;

    eit_scheduled = CurrentTransportReference(&transport_ref, GetCommonXconnectionNumber());
    for(days = DAYS_0_3; days <= ((TABLE_EIT_SC*)self)->max_4_days; days++)
    {
        /*Service subtables were scheduled so do the #else part*/
        while((sub_table = RemoveEitScSubTable(self, &st_extensions, days)) != NULL)
        {
            if(eit_scheduled == TRUE)
            {
                (void)EitscDescheduleSubTable((SUB_TABLE_EIT_SC *)sub_table);
                RESET_STATUS(sub_table->status, ST_SCHEDULED_FOR_ACQ);
            }

            (*sub_table->class->FreeSections)(sub_table);
            (*free_eit_sc_sub_tables.Push)(&free_eit_sc_sub_tables, sub_table);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : DisableAllServicesEITSC
 *  Description   : Disable the acquisition of all EIT-SCH subtables.
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_eit_sc, scheduler...
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableAllServicesEITSC(TABLE *self)
{
#ifdef EITSC_FAST_LOAD
    UBYTE indx = 0;
#endif

    /* invalidate huffman compression tables */
    InvalidateHuffman();

#ifdef EITSC_FAST_LOAD
    g_eitsc_days_acquired = 0;
    g_eit_sc_tbl_complete_cnt = 0;

    for(indx=0;indx<NUM_OF_DAYS;indx++)
    {
        g_svc_count_tbl[indx] =0;
    }

    if (table_eit_sc.acquisition_state == EITSC_TABLE_STATE_ACQUISITION)
    {
        EitscDisableOpenFilterAcquisition(self);
    }
    else
#endif /* #ifdef EITSC_FAST_LOAD */
    {

#ifdef EITSC_OPEN_FILTER_MONITORING
        if (table_eit_sc.acquisition_state == EITSC_TABLE_STATE_MONITORING)
        {
            EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DisableAllServicesEITSC",
                            "Calling EitscDisableOpenFilterMonitoring"));
            EitscDisableOpenFilterMonitoring(self);
        }
        else
#endif
        {
            EitscDisableAllSubtables(self);
        }

    }

    /* ULive01726992: we need to reset table_eit_sc.eitsc_xconn to XCONNECTION_INVALID
    on disabling all services */
    table_eit_sc.eitsc_xconn = XCONNECTION_INVALID;

    table_eit_sc.acquisition_state = EITSC_TABLE_STATE_ACQUISITION;
#ifdef EITSC_OPEN_FILTER_MONITORING
    table_eit_sc.num_subtables_attempted = 0;
    EitscDbRemoveAllServiceSubtable();
#endif

    g_number_eit_sched_sub_tables = 0;
    ((TABLE_EIT_SC*)self)->number_of_services = 0;
    CalculateEventSegments(self);

    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : GetEitScSubTable
 *  Description   : Get subtable of EIT-SCH that matches table extensions and
 *                  days given.
 *
 *  Parameters    : TABLE *self, TID_EXTENSIONS *tid_extensions, EIT_SCHED_DAYS days
 *  Changes       : None.
 *  Returns       : SUB_TABLE*
 *
 ******************************************************************************/
SUB_TABLE * GetEitScSubTable(TABLE *self, TID_EXTENSIONS *tid_extensions, EIT_SCHED_DAYS days)
{
  TID_EXTENSIONS st_extensions;
  SUB_TABLE *sub_table;
  BOOLEAN sub_table_found = FALSE;

  if(days <= ((TABLE_EIT_SC*)self)->max_4_days)
  {
    sub_table = ((TABLE_EIT_SC*)self)->sub_table[days];
    while(sub_table != NULL)
    {
        (*sub_table->class->GetExtensions)(sub_table, &st_extensions);
        /* The follow through in the switch statement below is intentional;
           the usage of any particular table id extension necessarily entails
           the usage of those which follow in the switch. */
/*CQ 897288*/
/*Since fallthrough intentional in the switch , we can supress PCLint with -e616*/

/*lint -e616*/
        switch (tid_extensions->sub_table_id_mask)
        {
            case EXTENSIONS_123:
              if(st_extensions.table_id_extension_3 != tid_extensions->table_id_extension_3)
                break;
            case EXTENSIONS_12:
              if(st_extensions.table_id_extension_2 != tid_extensions->table_id_extension_2)
                break;
            case EXTENSIONS_1:
              if(st_extensions.table_id_extension_1 != tid_extensions->table_id_extension_1)
                break;
            case EXTENSIONS_NONE:
              sub_table_found = TRUE;
              break;
        }
/*lint +e616*/

        if(!sub_table_found)
        {
            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
        else
        {
            break;
        }
    }
  }
  else
  {
    sub_table = NULL;
  }

  return(sub_table);
}

/*******************************************************************************
 *
 *  Function Name : RemoveEitScSubTable
 *  Description   : Remove EIT-SCH subtable that matches with table extensions
 *                  and days provided. The pointer to the subtable is returned.
 *
 *  Parameters    : TABLE *self, TID_EXTENSIONS *tid_extensions, EIT_SCHED_DAYS days
 *  Changes       : table_eit_sc,
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
static SUB_TABLE * RemoveEitScSubTable(TABLE *self, TID_EXTENSIONS *tid_extensions, EIT_SCHED_DAYS days)
{
  SUB_TABLE *sub_table;
  SUB_TABLE *prev_sub_table = NULL;
  TID_EXTENSIONS st_extensions;
  BOOLEAN sub_table_found = FALSE;

  sub_table = ((TABLE_EIT_SC*)self)->sub_table[days];
  while((sub_table != NULL) && (sub_table_found == FALSE))
  {
    (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

    /* The follow through in the switch statement below is intentional;
       the usage of any particular table id extension necessarily entails
       the usage of those which follow in the switch. */
/*CQ 897288*/
/*Since fallthrough intentional in the switch , we can supress PCLint with -e616*/

/*lint -e616*/
    switch (tid_extensions->sub_table_id_mask)
    {
      case EXTENSIONS_123:
        if(st_extensions.table_id_extension_3 != tid_extensions->table_id_extension_3)
          break;
      case EXTENSIONS_12:
        if(st_extensions.table_id_extension_2 != tid_extensions->table_id_extension_2)
          break;
      case EXTENSIONS_1:
        if(st_extensions.table_id_extension_1 != tid_extensions->table_id_extension_1)
          break;
      case EXTENSIONS_NONE:
        sub_table_found = TRUE;
        break;
    }
/*lint +e616*/

    if(!sub_table_found)
    {
      prev_sub_table = sub_table;
      sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
  }

  if(sub_table_found)    /* remove from sub-table list */
  {
    LockTable(self, 0);

#if !defined(STORE_EITSC_ONLY_IN_CDB)
    /* release subtable event data */
    EitReleaseData(sub_table);
    /* if we are removing a table during an update */
    EitReleaseInter(sub_table);
#endif
    if(sub_table != NULL)
    {
        if(prev_sub_table == NULL)
        {
          ((TABLE_EIT_SC*)self)->sub_table[days] = (*sub_table->class->GetNextSubTable)(sub_table);
        }
        else
        {
          (*prev_sub_table->class->SetNextSubTable)(prev_sub_table, (*sub_table->class->GetNextSubTable)(sub_table));
        }
    }

    UnlockTable(self);
  }

  return(sub_table);
}


/*******************************************************************************
 *
 *  Function Name : AddSubTableEITSC
 *  Description   : Add subtable to EIT-SCH with days provided.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table, EIT_SCHED_DAYS days
 *  Changes       : table_eit_sc
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN AddSubTableEITSC(TABLE *self, SUB_TABLE *sub_table, EIT_SCHED_DAYS days)
{
    SUB_TABLE *this_sub_table;
    SUB_TABLE *prev_sub_table = NULL;
    UBYTE max_segment_number;
    BOOLEAN added = FALSE;
    unsigned int segment_number;

    /* needs more work to put in service order */
    if(CalculateSubTableSegment(days, ((TABLE_EIT_SC*)self)->service_max_segment_number_events, &max_segment_number) != FALSE)
    {
        /* EIT-SC so no x_link */
        (*sub_table->class->SetNextSubTable)(sub_table, NULL);

        this_sub_table = ((TABLE_EIT_SC*)self)->sub_table[days];
        while(this_sub_table != NULL)  /* locate end of list */
        {
            prev_sub_table = this_sub_table;
            this_sub_table = (*this_sub_table->class->GetNextSubTable)(this_sub_table);
        }

        LockTable(self, 0);
        if(prev_sub_table == NULL)
        {
            ((TABLE_EIT_SC*)self)->sub_table[days] = sub_table;
        }
        else
        {
            (*prev_sub_table->class->SetNextSubTable)(prev_sub_table, sub_table);
        }

        /* Initilaise sub table */
        sub_table->status = ST_EMPTY;
        sub_table->section = NULL;
        sub_table->section_count = 0;
        sub_table->version_number = INVALID_SEC_VERSION;
        ((SUB_TABLE_EIT_SC *)sub_table)->days = days;
        ((SUB_TABLE_EIT_SC *)sub_table)->last_table_id = 0;
        ((SUB_TABLE_EIT_SC *)sub_table)->max_segment_number = max_segment_number;
#ifdef CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS
        ((SUB_TABLE_EIT_SC *)sub_table)->full_schedule_collection_status = 0;
#endif /* CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS */
        for(segment_number = 0; segment_number < NUM_OF_SEGMENTS; segment_number++)
        {
            if(segment_number > ((SUB_TABLE_EIT_SC *)(sub_table))->max_segment_number)
            {
                SEGMENT_OUT_OF_RANGE(((SUB_TABLE_EIT_SC *)(sub_table))->sections_acquired, segment_number);
            }
            else
            {
                EMPTY_SEGMENT(((SUB_TABLE_EIT_SC *)(sub_table))->sections_acquired, segment_number);
            }
        }

         /*** CQ882336 ***/
         /* Intialising subtable inter and norm start dates to zero. */
        ((SUB_TABLE_EIT_SC *)(void *)sub_table)->inter_start_date = 0;
        ((SUB_TABLE_EIT_SC *)(void *)sub_table)->norm_start_date = 0;
        ((SUB_TABLE_EIT_SC *)sub_table)->data = NULL;
        ((SUB_TABLE_EIT_SC *)sub_table)->inter = NULL;
        ((SUB_TABLE_EIT_SC *)sub_table)->comp_status = EIT_UNCOMPRESSED;
        added = TRUE;

        /* ULive01918847 */
        /* Incase of rescheduling for monitoring on Fastload enabled projects, we will not monitor
           Day_4_7 until we set the status as ST_FULL_DEPTH_SCHEDULE */
#ifdef EITSC_FAST_LOAD
        SET_STATUS(sub_table->status, ST_FULL_DEPTH_SCHEDULE);
#endif /* #ifdef EITSC_FAST_LOAD */

/* ULive01128770 */
/* Whenever we schedule EITSC service subtables, we are updating the eitsc_flag_in_sdt as SCHEDULED
   As per latest code ( After ULive00887818 ), we will reschedule SDTA for every xconnection change.
   So whenever new event starts recording on another service (not live) , in function ConfigureEitscSubtable() we will lose bunch of
   sub table associations because of TRUST SDT and EIT_SCHEDULED flags.
   */

#ifdef TRUST_EITSC_FLAG_FROM_SDT
        ((SUB_TABLE_EIT_SC *)sub_table)->eitsc_flag_in_sdt = 0;
#endif /* TRUST_EITSC_FLAG_FROM_SDT */

        EitscSubtableDecideInitialPriority((TABLE_EIT_SC *)self, sub_table);
#ifdef EITSC_OPEN_FILTER_MONITORING
        EitscDbAddServiceSubtable((SUB_TABLE_EIT_SC *)sub_table);
#endif
        UnlockTable(self);
    }

    return(added);
}

/*******************************************************************************
 *
 *  Function Name : EitscSubtableDecideInitialPriority
 *  Description   : setting initial sub table priority
 *
 *  Parameters    : TABLE_EIT_SC *self, SUB_TABLE *sub_table
 *  Changes       : table_eit_sc
 *  Returns       : None.
 *
 ******************************************************************************/
static  void EitscSubtableDecideInitialPriority(TABLE_EIT_SC *self, SUB_TABLE *sub_table)
{
    /*
    1. Non EITSC_OPEN_FILTER_MONITORING case should be having HIGH priority only whenever a subtable is added
    2. For EITSC_OPEN_FILTER_MONITORING case, during monitoring phase priority should be NORMAL only
    */
#ifdef EITSC_OPEN_FILTER_MONITORING
    if (self->acquisition_state == EITSC_TABLE_STATE_ACQUISITION)
    {
        (*sub_table->class->SetPriority)(sub_table, HIGH_PRIORITY);
    }
    else
    {
        (*sub_table->class->SetPriority)(sub_table, NORMAL_PRIORITY);
    }
#else /* #ifdef EITSC_OPEN_FILTER_MONITORING */
    (*sub_table->class->SetPriority)(sub_table, HIGH_PRIORITY);
#endif /* EITSC_OPEN_FILTER_MONITORING */
}

/*******************************************************************************
 *
 *  Function Name : CalculateEventSegments
 *  Description   :
 *
 *  Parameters    : TABLE *self
 *  Changes       : table_eit_sc, scheduler...
 *  Returns       : None.
 *
 ******************************************************************************/
static void CalculateEventSegments(TABLE *self)
{
    TABLE_EIT_SC *eitsc_self;
    UBYTE end_sub_table_segment;
    USHORT suggested_max_stored_event_segments; /* actually max number of segments to store per service */
    EIT_SCHED_DAYS days;
    SUB_TABLE *sub_table, *next_sub;
    TID_EXTENSIONS tid_extensions = {0,0,0,EXTENSIONS_NONE};
#ifndef STORE_EITSC_ONLY_IN_CDB
    ULONG total_max_number_of_events;
#endif

    eitsc_self = (TABLE_EIT_SC*)self;

#if defined(STORE_EITSC_ONLY_IN_CDB)
    suggested_max_stored_event_segments = DB_MAX_NUMBER_EVENT_SEGMENTS;
#else
    if(eitsc_self->number_of_services > 0)
    {
        total_max_number_of_events = (ULONG)(APPROX_EVENT_STORAGE_BYTES / EIT_AVERAGE_EVENT_SIZE);
        suggested_max_stored_event_segments = (USHORT)((total_max_number_of_events * DAY_SEGMENT_SIZE) /
                                              (eitsc_self->number_of_services  * (ULONG)DIS_AVE_EVENTS_PER_DAY));

        if(suggested_max_stored_event_segments > DB_MAX_NUMBER_EVENT_SEGMENTS)
        {
            suggested_max_stored_event_segments = DB_MAX_NUMBER_EVENT_SEGMENTS;
        }
    }
    else
    {
        suggested_max_stored_event_segments = DB_MAX_NUMBER_EVENT_SEGMENTS;
    }
#endif

    if(suggested_max_stored_event_segments != eitsc_self->service_max_segment_number_events)
    {
        eitsc_self->service_max_segment_number_events = (UBYTE)suggested_max_stored_event_segments;
        for (days = DAYS_0_3; days <= eitsc_self->max_4_days; days++)
        {
            sub_table = GetEitScSubTable(self, &tid_extensions, days);
            if(CalculateSubTableSegment(days, suggested_max_stored_event_segments, &end_sub_table_segment) == FALSE)
            {
                while (sub_table != NULL)
                {
                    /* remove all subtables for the current day group */
                    next_sub = (*sub_table->class->GetNextSubTable)(sub_table);
                    (void)EitscDescheduleSubTable((SUB_TABLE_EIT_SC *)sub_table);
                    RESET_STATUS(sub_table->status, ST_SCHEDULED_FOR_ACQ);

#if !defined(STORE_EITSC_ONLY_IN_CDB)
                    /* release ALL EIT schedule data */
                    EitReleaseInter(sub_table);
                    EitReleaseData(sub_table);
#endif

#ifdef EITSC_OPEN_FILTER_MONITORING
                    EitscDbRemoveServiceSubtable((SUB_TABLE_EIT_SC *)sub_table);
                    if ((((TABLE_EIT_SC*)self)->acquisition_state == EITSC_TABLE_STATE_ACQUISITION) &&
                    (STATUS_SET(sub_table->status, ST_COMPLETE) || STATUS_SET(sub_table->status, ST_UNAVAILABLE)))
                    {
                        ((TABLE_EIT_SC*)self)->num_subtables_attempted--;
                        EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalculateEventSegments",
                                    "((TABLE_EIT_SC*)self)->num_subtables_attempted %d",
                                     ((TABLE_EIT_SC*)self)->num_subtables_attempted));
                    }
#endif /* EITSC_OPEN_FILTER_MONITORING */

                    (*free_eit_sc_sub_tables.Push)(&free_eit_sc_sub_tables, sub_table);
                    sub_table = next_sub;
                }

                LockTable(self, 0);
                CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalculateEventSegments 1", "SID:%d days:%d\n",
                    tid_extensions.table_id_extension_1, days));

                ((TABLE_EIT_SC*)self)->sub_table[days] = NULL;
                UnlockTable(self);
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : CalculateSubTableSegment
 *  Description   :
 *
 *  Parameters    : EIT_SCHED_DAYS days,
 *                  unsigned int suggested_max_stored_events,
 *                  UBYTE *end_sub_table_segment
 *  Changes       : None.
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN CalculateSubTableSegment(EIT_SCHED_DAYS days, unsigned int suggested_max_stored_events, UBYTE *end_sub_table_segment)
{
  BOOLEAN keep_subtable = TRUE;
  ULONG subtable_day_segments;

/*CQ 897288*/
  subtable_day_segments = ((ULONG)days * NUM_OF_SEGMENTS);
  if(subtable_day_segments >  suggested_max_stored_events)
  {
    keep_subtable = FALSE;
  }
  else if((subtable_day_segments + MAX_SEGMENT_NUMBER) < suggested_max_stored_events)
  {
    *end_sub_table_segment = MAX_SEGMENT_NUMBER;
  }
  else
  {
    *end_sub_table_segment = (suggested_max_stored_events - subtable_day_segments);
  }

  return(keep_subtable);
}

/*******************************************************************************
 *
 *  Function Name : EitscScheduleSubtablesActual
 *  Description   : Schedule EIT Actual sub table
 *
 *  Parameters    : TABLE *self
 *                : TRANSPORT_REF *current_ts_ref
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void EitscScheduleSubtablesActual(TABLE_EIT_SC *self, TRANSPORT_REF *current_ts_ref)
{
    EIT_SCHED_DAYS days;
    SUB_TABLE *sub_table = NULL;
#ifdef CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS
    BOOLEAN is_home_ts = FALSE;
#endif /* CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS */

#ifdef CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS
    is_home_ts = IsRegisteredHomeTS(current_ts_ref);
#endif /* CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS */

    for (days = DAYS_0_3; days <= self->max_4_days; days++)
    {
        sub_table = self->sub_table[days];

        /* CQ1488278-[Found by Droid CI] - No Events found in the available set of services */
        if(NULL != sub_table)
        {
            table_eit_sc.eitsc_xconn = GetCommonXconnectionNumber();
        }

        while(sub_table != NULL)
        {
            if(CheckIfSubtableCanBeScheduled(sub_table, days) == TRUE)
            {
                if((current_ts_ref->original_network_id == sub_table->table_id_extension_3)
                    && (current_ts_ref->transport_stream_id == sub_table->table_id_extension_2))
                {
#ifdef CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS
                    if(is_home_ts)
                    {
                        CheckAndResetSubtableVersion(sub_table);
                    }
#endif /* CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS */
                    if (OK == EitscScheduleSubTable((SUB_TABLE_EIT_SC *)sub_table))
                    {
                        f_num_of_eit_actuals_scheduled++;
                    }
                }
            }

            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : EitscScheduleSubtablesOthers
 *  Description   : Schedule EIT Others sub table
 *
 *  Parameters    : TABLE *self
 *                : TRANSPORT_REF *current_ts_ref
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void EitscScheduleSubtablesOthers(TABLE_EIT_SC *self, TRANSPORT_REF *current_ts_ref)
{
    EIT_SCHED_DAYS days;
    SUB_TABLE *sub_table = NULL;
#if defined (CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS) || defined (SCHEDULE_EITSC_OTHERS_ON_HOME_TS_ONLY)
    BOOLEAN is_home_ts = FALSE;
#endif /* CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS */

#if defined (CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS) || defined (SCHEDULE_EITSC_OTHERS_ON_HOME_TS_ONLY)
    is_home_ts = IsRegisteredHomeTS(current_ts_ref);
#endif /* CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS */

    for (days = DAYS_0_3; days <= self->max_4_days; days++)
    {
        sub_table = self->sub_table[days];

        /* CQ1488278-[Found by Droid CI] - No Events found in the available set of services */
        if(NULL != sub_table)
        {
            table_eit_sc.eitsc_xconn = GetCommonXconnectionNumber();
        }

        while (sub_table != NULL)
        {
            if(CheckIfSubtableCanBeScheduled(sub_table, days) == TRUE)
            {
                if(!((current_ts_ref->original_network_id == sub_table->table_id_extension_3)
                    && (current_ts_ref->transport_stream_id == sub_table->table_id_extension_2))
#ifdef CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS
                    && ((is_home_ts) || (DAYS_0_3 == days))
#elif SCHEDULE_EITSC_OTHERS_ON_HOME_TS_ONLY
                    && (is_home_ts)
#endif
                  )
                {
#ifdef CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS
                    if(is_home_ts)
                    {
                        CheckAndResetSubtableVersion(sub_table);
                    }
#endif /* CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS */
                    EitscScheduleSubTable((SUB_TABLE_EIT_SC *)sub_table);
                }
            }

            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : EitscScheduleTable
 *  Description   : Schedule the subtables of given table which have as
 *                  xconnection the provided value.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void EitscScheduleTable(TABLE *self, XCONNECTION commn_xconn)
{
    TRANSPORT_REF current_ts_ref;
/* CQ 1477442: MiniGuide feature */
/*If ENABLE_EITPF_OTHERS_SUPPORT is enabled EITSC will be scheduled only after the initial
 * acquisition of EITPFO completes*/
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
    if(EITPFOGetGlobalSubtableState() == EITPF_GLOBAL_SUBTABLE_STATE_VERSION_MONITORING)
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
    {
        XCGetCurrentTransportRef(commn_xconn, &current_ts_ref);

#ifdef EITSC_OPEN_FILTER_MONITORING
        if (EITSC_TABLE_STATE_MONITORING == table_eit_sc.acquisition_state)
        {
            EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EitscScheduleTable",
                            "Schedule open filter monitoring"));
            EitscScheduleOpenFilterMonitoring(self);
        }
        else
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */
        {
            f_num_of_eit_actuals_scheduled = 0;
#ifdef EITSC_FAST_LOAD
            if(EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
            {
#ifdef CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS
                CheckAndResetAllSubtableVersions((TABLE_EIT_SC *) self, &current_ts_ref);
#endif /* CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS */
                EitscScheduleOpenFilterAcquisition(self);
            }
            else
#endif /* #ifdef EITSC_FAST_LOAD */
            {
                EitscScheduleSubtablesActual((TABLE_EIT_SC *)self, &current_ts_ref);
#ifndef DISABLE_EITSC_OTHERS_SUPPORT
                if(EitscScan_IsRunning() == FALSE)
                {
                    EitscScheduleSubtablesOthers((TABLE_EIT_SC *)self, &current_ts_ref);
                }
#endif
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : ScheduleTableEITSC
 *  Description   : Schedule the subtables of given table which have as
 *                  xconnection the provided value.
 *                  EIT must run through all subtables for all day groups
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void ScheduleTableEITSC(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    EIT_SCHED_DAYS days;
    TRANSPORT_REF transport_ref;
    STATUS status = OK;
    XCONNECTION common_xconnection_number;

    (void)CurrentTransportReference(&transport_ref, xconnection);
    status = ActionStopSIAcquire(self,&transport_ref);
    for (days = DAYS_0_3; days <= ((TABLE_EIT_SC*)self)->max_4_days; days++)
    {
        sub_table = ((TABLE_EIT_SC*)self)->sub_table[days];
        while (sub_table != NULL)
        {
            if(status != OK)
            {
                SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
            }
            else
            {
                RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
            }
            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }

#if defined(EITSC_FAST_LOAD) || defined(EITSC_OPEN_FILTER_MONITORING)
    sub_table = ((TABLE_EIT_SC*)self)->sub_table_global;

    while(sub_table != NULL)
    {
        if(status != OK)
        {
            SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        }
        else
        {
            RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        }

        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
#endif /* EITSC_FAST_LOAD || EITSC_OPEN_FILTER_MONITORING */

    common_xconnection_number = GetCommonXconnectionNumber();

    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScheduleTableEITSC",
        "xconnection %d, common_xconnection_number %d, table_eit_sc.eitsc_xconn %d, flashState %d",
        xconnection, common_xconnection_number, table_eit_sc.eitsc_xconn, EitScGetFlashState()));
    /*If dbm common xconn is updated to new xconn, update & schedule here*/
    if((xconnection != XCONNECTION_INVALID)
        && (common_xconnection_number != table_eit_sc.eitsc_xconn)
        && (EitScGetFlashState() != FLASH_ACCESSING))
    {
        EitscScheduleTable(self, common_xconnection_number);
    }

#ifdef HOME_TS_MON_ENHANCEMENT
    /*CQ 766142 - [India] Message - 381 (OTA download trigger) not seen
         while in VOD asset playback is in progress */
    if((f_num_of_eit_actuals_scheduled == 0) && ( EitscScan_IsRunning() == FALSE ))
    {
        StartSIMonitoringOnHomeTS();
    }
#endif /* HOME_TS_MON_ENHANCEMENT */
}

/*******************************************************************************
 *
 *  Function Name : DescheduleTableEITSC
 *  Description   : Dechedule the subtables of given table which have
 *                  been acquired in "xconnection".
 *                  To be used when the xconnection to acquire global tables
 *                  changes. The subtable structures remain in TABLE.
 *                  EIT must run thorugh all day groups
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
static void DescheduleTableEITSC(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    EIT_SCHED_DAYS days;

#ifdef EITSC_OPEN_FILTER_MONITORING
    if (((TABLE_EIT_SC *)self)->acquisition_state == EITSC_TABLE_STATE_MONITORING)
    {
        EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeScheduleTableEITSC",
                        "Deschedule open filter monitoring"));
        EitscDescheduleOpenFilterMonitoring(self, xconnection);
    }
    else
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */
    {
#ifdef EITSC_FAST_LOAD
        if(EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
        {
            EITSC_OFM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeScheduleTableEITSC",
                            "Deschedule open filter acquisition"));
            EitscDescheduleOpenFilterAcquisition(self);
        }
        else
#endif /* #ifdef EITSC_FAST_LOAD */
        {
            for (days = DAYS_0_3; days <= ((TABLE_EIT_SC*)self)->max_4_days; days++)
            {
                sub_table = ((TABLE_EIT_SC*)self)->sub_table[days];
                while (sub_table != NULL)
                {
                    if ((*sub_table->class->GetXconnection)(sub_table) == xconnection)
                    {
#if (!defined(HOME_TS_MON_ENHANCEMENT) && !defined(EITSC_SCAN_SUPPORT))
/*The below if condition should be removed. Because when we do "Live pause and catch up to Live"
or move from a "Recording to Live", the 4_7 days subtables that were scheduled on the recording
xconnection were not removed. These were hogging the actual filters in the hardware*/
                if((days == DAYS_0_3) || STATUS_SET(sub_table->status, ST_FULL_DEPTH_SCHEDULE))
#endif /*(!defined(HOME_TS_MON_ENHANCEMENT) && !defined(EITSC_SCAN_SUPPORT))*/
                {
                    /*Update xconn as Invalid for Deschedule()*/
                    table_eit_sc.eitsc_xconn = XCONNECTION_INVALID;
                            (void)EitscDescheduleSubTable((SUB_TABLE_EIT_SC *)sub_table);
                            /* Even though subtable Deschedule happen then also ST_SCHEDULED_FOR_ACQ flag
                             * is not resetted, this is because on channel change which ever table were
                             * in scheduling mode should not be reschedule again.
                             */

                        }
                    }

                    sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
                }
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : EitScMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *EitScMatchTableId(USHORT table_id)
{
    if(((table_id >= TID_EIT_SC_DAYS_0_3_ACTUAL) &&
        (table_id <= TID_EIT_SC_DAYS_28_31_ACTUAL)) ||
       ((table_id >= TID_EIT_SC_DAYS_0_3_OTHER) &&
        (table_id <= TID_EIT_SC_DAYS_28_31_OTHER)))
    {
        return((TABLE *)&table_eit_sc);
    }

    return(NULL);
}

/*******************************************************************************
 *
 *  Function Name : GetFirstEitScSubtable
 *  Description   : This function returns the first subtable based on table id
 *                  Days currently supported = DAYS_0_3 and DAYS_4_7 (apidbm.h)
 *
 *  Parameters    : TABLE *table
 *                : UBYTE table_id
 *
 *  Changes       :
 *  Returns       : pointer to subtable or NULL
 *
 ******************************************************************************/
SUB_TABLE* GetFirstEitScSubtable(TABLE *table, UBYTE table_id)
{
    SUB_TABLE *subtable = NULL;

    /* check table_id is EIT SC Actual or Other */
    if (((table_id & 0xF0) == 0x50) || ((table_id & 0xF0) == 0x60))
    {
        /* mask 'days' nibble */
        switch(table_id & 0x0F)
        {
            case (0x00):
                subtable = ((TABLE_EIT_SC*)table)->sub_table[DAYS_0_3];
                break;
            case (0x01):
                subtable = ((TABLE_EIT_SC*)table)->sub_table[DAYS_4_7];
                break;
            default:
                break; /* subtable is already NULL */
        }
    }
    return (subtable);
}

/*******************************************************************************
 *
 *  Function Name : ForceEITUpdate
 *  Description   :
 *  Parameters    : None
 *  Changes       : None.
 *  Returns       : none
 *
 ******************************************************************************/
void ForceEITUpdate()
{
    SUB_TABLE *subtable = table_eit_sc.sub_table[0];

    while (subtable != NULL)
    {
        subtable->version_number--;
        subtable = subtable->class->GetNextSubTable(subtable);
    }
}

#ifdef EITSC_FLASH_STORAGE
/*******************************************************************************
 *
 *  Function Name : EitScSetFlashState
 *  Description   : sets the flash state
 *
 *  Parameters    : state of flash access
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void EitScSetFlashState(EITSC_FLASH_ACCESS state)
{
    flash_state = state;
}
#endif

/*******************************************************************************
 *
 *  Function Name : EitScGetFlashState
 *  Description   : gets the flash state
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
EITSC_FLASH_ACCESS EitScGetFlashState( void )
{
    EITSC_FLASH_ACCESS state;
#ifdef EITSC_FLASH_STORAGE
    state = flash_state;
#else
    state = FLASH_NOT_ACCESSING;
#endif

    return state;
}

#ifdef EITSC_SCAN_SUPPORT
/*******************************************************************************
 *
 *  Function Name : GetEitscTSRefs
 *  Description   : get the TSes for which eitsc is enabled
 *                  loops through the eitsc subtables and collects ts_id and nw_id
 *  Parameters    : eitscScanTable, numofEntries
 *  Changes       : eitscScanTable, numofEntries
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetEitscTSRefs(EITSC_SCAN_TABLE_ENTRY *eitscScanTable, USHORT *numofEntries)
{
    STATUS status = NOT_OK;
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions = {0};
    SUB_TABLE *sub_table;
    USHORT indx = 0;
    USHORT duplicate_index = 0;

    EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetEitscTSRefs","Entered"));
    status = OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID);
    if( status == OK )
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
        if(LocateFirstEitScSubTable(&access,  &tid_extensions) == OK)
        {
            sub_table = access.sub_table;
            while(sub_table != NULL)
            {
                for(duplicate_index=0; duplicate_index < indx ; duplicate_index++)
                {
                    if((eitscScanTable[duplicate_index].ts_ref.transport_stream_id == sub_table->table_id_extension_2)&&
                    (eitscScanTable[duplicate_index].ts_ref.original_network_id == sub_table->table_id_extension_3))
                    {
                        break;
                    }
                }

                if(duplicate_index >= indx)
                {
                    if(indx < EITSCAN_NUM_OF_SLOTS)
                    {
                        /*check for duplicates*/
                        eitscScanTable[indx].ts_ref.transport_stream_id = sub_table->table_id_extension_2;
                        eitscScanTable[indx].ts_ref.original_network_id = sub_table->table_id_extension_3;
                        eitscScanTable[indx].ts_ref.valid = TRUE;
                        indx++;
                        EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetEitscTSRefs",
                                                        "ser_id=%d,ts_id=0x%X, on_id=0x%X, numofTS=%d",
                                                        sub_table->table_id_extension_1,
                                                        sub_table->table_id_extension_2,
                                                        sub_table->table_id_extension_3,
                                                        indx));
                    }
                    else
                    {
                        EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetEitscTSRefs","scan slots exhausted"));
                        break;
                    }
                }
                sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            }
            *numofEntries = indx;
        }
        status = CloseTable(&access);
    }
    else
    {
        EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetEitscTSRefs", "OpenTable failed"));
    }

    EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetEitscTSRefs", "status=%d", status));
    return status;
}
#endif /*EITSC_SCAN_SUPPORT*/


/*******************************************************************************
 *
 *  Function Name : GetEitScTimeout
 *  Description   : Table timeout value to be used for EIT SC is defined here.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : none
 *  Returns       : USHORT (timeout)
 *
 ******************************************************************************/
static USHORT GetEitScTimeout(TABLE *self, SUB_TABLE *sub_table)
{
    USHORT timeout;

    if((self->type < (TABLE_TYPE)0) || (self->type >= TOTAL_NUMBER_OF_TABLE_TYPES))
    {
        timeout = AWD_INVALID_TIMEOUT;
    }
    else
    {
        if (EXTENSIONS_NONE == sub_table->type)
        {
            if(EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
            {
               /*In case of EITSC fast load the global subtables are scheduled first
                 with twice the time out value. After this the version monitoring
                 happens normally*/
                timeout = ( 2 * AWD_EIT_SC_DAYS_0_7_TIMEOUT ) + AWD_LARGE_OVERRUN;
            }
            else
            {
                timeout = 0;
            }
        }
        else
        {
            timeout = AWD_EIT_SC_DAYS_0_7_TIMEOUT + AWD_LARGE_OVERRUN;
        }
    }

    return(timeout);
}

#ifdef EITPFO_TEST_ROUTINE
/*******************************************************************************
 *
 *  Function Name : dump_eitsc_data
 *  Description   : EITSC Test Routine. Dumps eitsc subtable informaiton.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void dump_eitsc_data()
{
    SUB_TABLE *eitsc_subtable;
    USHORT complete_count = 0;
    eitsc_subtable = table_eit_sc.sub_table[0];

    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "dump_eitsc_data","----------------------START"));
    while(eitsc_subtable != NULL)
    {
        EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "dump_eitsc_data","Service[%d, %d, %d] Version[%d] Status[%02x] Xconn[%d]", eitsc_subtable->table_id_extension_1, eitsc_subtable->table_id_extension_2,
            eitsc_subtable->table_id_extension_3, eitsc_subtable->version_number, eitsc_subtable->status, (*eitsc_subtable->class->GetXconnection)(eitsc_subtable)));
        eitsc_subtable = eitsc_subtable->next;
        if (STATUS_SET(eitsc_subtable->status, ST_COMPLETE))
        {
            complete_count++;
        }
    }

    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "dump_eitsc_data","EITSC Data. Subtables[%d] Completed[%d]", table_eit_sc.number_of_services, complete_count));
    EIT_PFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "dump_eitsc_data","----------------------END"));
}
#endif /* EITPFO_TEST_ROUTINE */

#ifdef TRUST_EITSC_FLAG_FROM_SDT
/*******************************************************************************
 *
 *  Function Name : UpdateEitSCFlagOnSDTComplete
 *  Description   : Update the Eitsc flag upon the SDT complete.
 *  Parameters    : TRANSPORT_REF *transport_ref, TABLE_TYPE table_type
 *  Changes       : None.
 *  Returns       : none
 *
 ******************************************************************************/
void UpdateEitSCFlagOnSDTComplete(TRANSPORT_REF *transport_ref, TABLE_TYPE table_type)
{
    STATUS status = NOT_OK;
    DB_ACCESS_CONTROL access_eit;
    SUB_TABLE * sub_table = NULL;
    EIT_SCHED_DAYS days = DAYS_0_3;
    BOOLEAN eitsc_flag_in_sdt = FALSE;

    /* open the EITSC table.*/
    status = OpenTable(&access_eit, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID);

    if(status == OK)
    {
        for(days = DAYS_0_3; days <= table_eit_sc.max_4_days; days++)
        {
            /* get the first subtable of the 'days' type. */
            sub_table = table_eit_sc.sub_table[days];

            /* Iterate over the list */
            while(sub_table != NULL)
            {
                if((transport_ref->transport_stream_id == sub_table->table_id_extension_2) &&
                    (transport_ref->original_network_id == sub_table->table_id_extension_3))
                {
                    eitsc_flag_in_sdt = GetEitscStatusFromSDT(transport_ref, table_type, sub_table->table_id_extension_1);
                    ConfigureEitscSubtable(sub_table, eitsc_flag_in_sdt);
                }
                /* Go to the next subtable */
                sub_table =  sub_table->class->GetNextSubTable(sub_table);
            }
        }
        CloseTable(&access_eit);
    }
}
#endif /* TRUST_EITSC_FLAG_FROM_SDT */

/*******************************************************************************
 *
 *  Function Name : ReacquireAllEITSC
 *  Description   : Reacquire complete 4/7 days SI as configured.
 *  Parameters    : TABLE *self
 *  Changes       : None.
 *  Returns       : none
 *
 ******************************************************************************/
static void ReacquireAllEITSC(TABLE *self)
{
    SUB_TABLE *sub_table;
    EIT_SCHED_DAYS days;
/*CQ 897288*/
#ifdef STORE_EITSC_ONLY_IN_CDB
    UBYTE segment_number;
#endif /* STORE_EITSC_ONLY_IN_CDB */
    for (days = DAYS_0_3; days <= ((TABLE_EIT_SC*)self)->max_4_days; days++)
    {
        sub_table = ((TABLE_EIT_SC*)self)->sub_table[days];
        while (sub_table != NULL)
        {
#ifdef STORE_EITSC_ONLY_IN_CDB
            for (segment_number = 0; segment_number < NUM_OF_SEGMENTS; segment_number++)
            {
                EMPTY_SEGMENT(((SUB_TABLE_EIT_SC*)sub_table)->sections_acquired, segment_number);
            }
#endif  /* STORE_EITSC_ONLY_IN_CDB */
            (*sub_table->class->FreeSections)(sub_table);
            sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
    }
}

#if defined (CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS) || defined (SCHEDULE_EITSC_OTHERS_ON_HOME_TS_ONLY)
/*******************************************************************************
 *
 *  Function Name : IsRegisteredHomeTS
 *  Description   : Checks the transport reference is that of Registered Home TS
 *
 *  Parameters    : transport_ref
 *  Changes       : None
 *  Returns       : TRUE/FALSE.
 *
 ******************************************************************************/
static BOOLEAN IsRegisteredHomeTS(TRANSPORT_REF *transport_ref)
{
    BOOLEAN is_registered_home_ts = FALSE;
#ifdef CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS
    UBYTE j = 0;
#endif

#ifdef SCHEDULE_EITSC_OTHERS_ON_HOME_TS_ONLY
    if((default_home_transport_id != INVALID_TS_ID) && (default_home_network_id != INVALID_NETWORK_ID))
    {
        if((transport_ref->original_network_id == default_home_network_id )&&
          (transport_ref->transport_stream_id == default_home_transport_id))
        {
            is_registered_home_ts = TRUE;
        }
    }
#else
    if (num_of_ts_id_registered > 0)
    {
        for (j = 0; j < num_of_ts_id_registered; j++)
        {
            if (( transport_ref->original_network_id == registered_home_ts[j].original_network_id ) &&
                ( transport_ref->transport_stream_id == registered_home_ts[j].transport_stream_id ))
            {
                is_registered_home_ts = TRUE;
                break;
            }
        }
    }
#endif
    return(is_registered_home_ts);
}
#endif

#ifdef CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS
/*******************************************************************************
 *
 *  Function Name : IsCommonXconnOnRegisteredHomeTS
 *  Description   : Checks the common xconnection is on Registered Home TS
 *
 *  Parameters    : void
 *  Changes       : None
 *  Returns       : TRUE/FALSE.
 *
 ******************************************************************************/
static BOOLEAN IsCommonXconnOnRegisteredHomeTS(void)
{
    XCONNECTION common_xconnection_number;
    TRANSPORT_REF current_ts_ref;

    common_xconnection_number = GetCommonXconnectionNumber();
    XCGetCurrentTransportRef(common_xconnection_number,&current_ts_ref);
    return(IsRegisteredHomeTS(&current_ts_ref));

}

/*******************************************************************************
 *
 *  Function Name : CheckAndResetSubtableVersion
 *  Description   : If the subtable, full_schedule_collection_status is
 *                  not set to ST_COMPLETE, reset the version number to 0xFF.
 *                  This will trigger the subtable to be collected again.
 *                  The ST_ALLOCATED is used to prevent from resetting the
 *                  subtable version more than once.
 *
 *  Parameters    : sub_table
 *  Changes       : sub_table->version_number
 *  Returns       : eitsc_version_reset.
 *
 ******************************************************************************/
static void CheckAndResetAllSubtableVersions(TABLE_EIT_SC *table, TRANSPORT_REF *transport_ref)
{
    SUB_TABLE *sub_table;
    EIT_SCHED_DAYS day;

    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckAndResetAllSubtableVersions","ENTRY"));

    if(IsRegisteredHomeTS(transport_ref))
    {
        for(day = DAYS_0_3; day <= table_eit_sc.max_4_days; day++)
        {
            sub_table = table_eit_sc.sub_table[day];
            while(sub_table != NULL)
            {
                CheckAndResetSubtableVersion(sub_table);
                sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : CheckAndResetSubtableVersion
 *  Description   : If the subtable, full_schedule_collection_status is
 *                  not set to ST_COMPLETE, reset the version number to 0xFF.
 *                  This will trigger the subtable to be collected again.
 *                  The ST_ALLOCATED is used to prevent from resetting the
 *                  subtable version more than once.
 *
 *  Parameters    : sub_table
 *  Changes       : sub_table->version_number
 *  Returns       : eitsc_version_reset.
 *
 ******************************************************************************/
static BOOLEAN CheckAndResetSubtableVersion(SUB_TABLE *sub_table)
{
    BOOLEAN eitsc_version_reset = FALSE;
    if((((SUB_TABLE_EIT_SC *)sub_table)->version_number != INVALID_SEC_VERSION) &&
        (!STATUS_SET(((SUB_TABLE_EIT_SC *)sub_table)->full_schedule_collection_status,ST_COMPLETE)) &&
        (!STATUS_SET(((SUB_TABLE_EIT_SC *)sub_table)->full_schedule_collection_status,ST_ALLOCATED)))
        /* need to check for sub_table sttus as UPDATING ?*/
    {
        ((SUB_TABLE_EIT_SC *)sub_table)->version_number = INVALID_SEC_VERSION;
        SET_STATUS(((SUB_TABLE_EIT_SC *)sub_table)->full_schedule_collection_status,ST_ALLOCATED);
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckAndResetSubtableVersion","[%d][%d][%d] VERSION RESET !!!",((SUB_TABLE_EIT_SC *)sub_table)->table_id_extension_1, ((SUB_TABLE_EIT_SC *)sub_table)->table_id_extension_2, ((SUB_TABLE_EIT_SC *)sub_table)->table_id_extension_3));
        eitsc_version_reset = TRUE;
    }
    return(eitsc_version_reset);
}

/*******************************************************************************
 *
 *  Function Name : CheckAndResetSubtableVersion
 *  Description   : If the subtable, full_schedule_collection_status is
 *                  not set to ST_COMPLETE, reset the version number to 0xFF.
 *                  This will trigger the subtable to be collected again.
 *                  The ST_ALLOCATED is used to prevent from resetting the
 *                  subtable version more than once.
 *
 *  Parameters    : sub_table
 *  Changes       : sub_table->version_number
 *  Returns       : eitsc_version_reset.
 *
 ******************************************************************************/
static void UpdateFullScheduleCollectionStatus(BOOLEAN is_home_ts, SUB_TABLE_EIT_SC *sub_table)
{
    if(is_home_ts)
    {
        /*
         * Got subtable complete while on Home ts,
         * We have got all the four day eitsc
         * set the full_schedule_collection_status as ST_COMPLETE
         */
        SET_STATUS(sub_table->full_schedule_collection_status,ST_COMPLETE);
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateFullScheduleCollectionStatus","[%d][%d][%d]SET ST_COMPLETE",sub_table->table_id_extension_1, sub_table->table_id_extension_2, sub_table->table_id_extension_3));

    }
    else
    {
        /*
         * Got subtable complete while on a Non Home ts,
         * This can be because of a version change or first time collection
         * Since we have got only one day data, reset the ST_COMPLETE flag of full_schedule_collection_status
         */
        RESET_STATUS(sub_table->full_schedule_collection_status,ST_COMPLETE);
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateFullScheduleCollectionStatus","[%d][%d][%d]RESET ST_COMPLETE", sub_table->table_id_extension_1, sub_table->table_id_extension_2, sub_table->table_id_extension_3));
    }
    RESET_STATUS(sub_table->full_schedule_collection_status,ST_ALLOCATED);
}
#endif /* CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS */
#else /* !CORE_DISABLE_DVBSI */
STATUS InitEitServices(ULONG num_services, UBYTE *num_days)
{
    return (OK);
}
#endif /* !CORE_DISABLE_DVBSI */

/*******************************************************************************
*
*  Function Name :  BumpUpEITSC
*  Description   :  This function Bumps Up the EITSC Subtables scheduling
*                   priority
*
*  Parameters    : None
*
*
*  Changes       :
*  Returns       :
*
******************************************************************************/
static void BumpUpEITSC(TABLE *self)
{
    SUB_TABLE *sub_table;

    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        (*sub_table->class->SetPriority)(sub_table, HIGH_PRIORITY);
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}

