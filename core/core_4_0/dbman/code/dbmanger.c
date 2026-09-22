/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: DBManager task.
*  File Name           :  dbman.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  This module has the DBM Task, functions to process
*                         the messages received by this task and functions to notify
*                         other modules about the arrival of some tables.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.62  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:51:24  $
*
******************************************************************************/

/* ANSI includes */

/*lint -e652 -e601 -e10 -e101 -e830 -e132 -e49 */


#include <stdio.h>
#include <string.h>
#ifdef ENABLE_SARFT_SUPPORT
#include <sys/time.h>
#endif /* ENABLE_SARFT_SUPPORT */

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
#include "hdievent.h"
#include "device.h"
#include "hdifront.h"
#include "hdidemux.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif
#ifdef ENABLE_MHSI_SUPPORT
/* CMCF Inc */
#include "system_common.h"
#include "stdbool.h"
#endif /* ENABLE_MHSI_SUPPORT */

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apievent.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apisienq.h"
#ifdef ENABLE_MHSI_SUPPORT
#include "apimhsi.h"
#endif /* ENABLE_MHSI_SUPPORT */
#include "apicdb.h"
#ifdef ENABLE_CONFIG_DOC_SUPPORT
#include "api_cmm.h"
#endif

#ifdef HBBTV_AIT_SUPPORT
#include "api_ait.h"
#endif /* HBBTV_AIT_SUPPORT */

#include "apirtc.h"

/* Intermodule includes */
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "dldevent.h"
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "cmi_cmm.h"
#include "sienq.h"
#include "rtc.h"
#include "crcommon.h"
#include "crsmain.h"
#include "crsevent.h"
#include "core_cfg.h"
#include "eitscan.h"
#include "eitsc.h"
#include "coredbg.h"
#include "enqutils.h"
#include "dvb.h"
#ifdef ENABLE_CONFIG_DOC_SUPPORT
#include "dbcnfdoc.h"
#endif
#include "eitscan.h"
#include "si_nq.h"
#include "private_data.h"
#include "oob.h"
#include "cal_sienq.h"
#include "mem_obj.h"
#include "cal_common.h"
#include "content_list.h"

/* Intramodule includes */
#include "svmdiags.h"
#include "amsmgr.h"
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "pmt_tb.h"
#if (defined (ENABLE_EITPF_OTHERS_SUPPORT) || defined (EITSC_OPEN_FILTER_MONITORING))
#include "ts_db.h"
#include "svc_db.h"
#include "ts_clnt_db.h"
#endif /* ENABLE_EITPF_OTHERS_SUPPORT/EITSC_OPEN_FILTER_MONITORING */
#include "sdt_tb.h"
#include "sdta_tb.h"
#include "eitpf_tb.h"
#include "eitrf_tb.h"
#include "eitsc_tb.h"
#include "cdt_tb.h"
#include "bat_tb.h"
#include "pdt_tb.h"
#include "tdt_tb.h"
#include "tot_tb.h"
#include "nit_tb.h"
#include "nit_st.h"
#include "bat_st.h"
#include "schduler.h"
#include "filtctl.h"
#include "freelist.h"
#include "eitdata.h"
#ifdef ENABLE_ATSC_SUPPORT
#include "tvct_tb.h"
#endif

#ifdef SKEVT_B_SCHEDULE
#include "skevtb_tb.h"
#include "asp_init.h"
#include "asp_cfg.h"
#endif

/* CQ 897288*/
#include "nwplbsi.h"
#include "dbm_svm.h"

#ifdef HBBTV_AIT_SUPPORT
#include "ait_tb.h"
#endif /* HBBTV_AIT_SUPPORT */

#ifdef DSMCC_USED
#include "apiofs.h"

#ifdef CORE_DSMCC_OPEN_FILTER
#include "dsmcc_tb_of.h"
#else
#include "dsmcc_tb.h"
#endif /* CORE_DSMCC_OPEN_FILTER */

#include "dsmevent.h"
#endif /*(DSMCC_USED)*/

#ifdef OCT_USED
#include "dbm_if.h"
#include "oct_tb.h"
#include "httpcevt.h"
#include "netutils.h"
#include "utilevent.h"
#include "provmgr.h"
#include "oct_nq.h"
#endif

#ifdef AZ_MODULE
#include "lmt_tb.h"
#include "smt_tb.h"
#include "emt_tb.h"
#endif  /*AZ_MODULE*/

#ifdef CDB_USED
#include "cdb.h"
#include "cdbevent.h"
#endif

#ifdef PPV_MULTIOFFER_SUPPORT
#include "moe_tb.h"
#include "moo_tb.h"
#include "mox_tb.h"
#include "moc_tb.h"
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
#include "eitpfo_tb.h"
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */

#include "dbconfig.h"

#ifdef EITSC_FAST_LOAD
#include "eitscfl.h"
#endif

#ifdef ENABLE_MHC_SUPPORT
#include "mhcmwif.h"
#include "mhc_tb.h"
#endif /* ENABLE_MHC_SUPPORT */

#ifdef SW_WATCHDOG_SUPPORT
#include "sw_wdt.h"
#endif

#ifdef ENABLE_NWFILE_PLAYBACK
#include "ndstypes.h"
#include "casmott.h"
#endif /* ENABLE_NWFILE_PLAYBACK */

#ifdef ENABLE_SCTE_SUBTITLES
#include "sctesub_tb.h"
#endif

#ifdef CORE_CONFIG_TABLE_ARRAY
#include "config_table.h"
#endif

#ifdef ENABLE_CMDC_SUPPORT
#include "cmdc_api_pb.h"
#endif

#ifdef ENABLE_ONDB_SUPPORT
#include "ondb_fs.h"
#endif

#ifdef ENABLE_SECTION_FILTER_SUPPORT
#include "apitb_tb.h"
#endif

#ifdef ENABLE_EMD_SUPPORT
#include "system_common.h"
#include "dp_api.h"
#include "db_init.h"
#endif /* ENABLE_EMD_SUPPORT */

#ifdef FEATURE_REMOTEDIAG_PANORAMA
#include "evo_pan_external.h"
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
#include "rnc_cfg.h"
#endif
#endif

#if defined (ENABLE_IBSI_SUPPORT) && defined (ENABLE_EMD_SUPPORT)
#include "system_common.h"
#include "stdbool.h"
#include "apimhsi.h"
#include "apimhsi_search.h"
#endif

#ifdef ENABLE_VOICE_COMMAND
#include "vcpwsc_api.h"
#endif

#ifdef ENABLE_SECURE_DATA
#include "ap_mw_client_event.h"
#endif

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
#include "sdt_st.h"
/* END_IRIS_DATA_SER_DISCOVERY */

/*lint +e652 +e601 +e10 +e101 +e830 +e132 +e49 */

OS_EVENT *DBM_EV_QUEUE;

typedef enum
{
    TIME_BOOT = 0,
    TIME_TICKS,
    TIME_NDS
} TABLE_TIME;

typedef struct table_updated_time
{
    TABLE_TIME time_type;
    union
    {
        ULONG ticks;
        NDS_TIME nds_time;
    } time_updated;
} TABLE_UPDATED_TIME;

/* CQ 1280608 TS detection states in SATCR tuning */
#ifdef ENABLE_SATCR_SUPPORT
typedef enum tagDbmTsDetectionState
{
    DBM_TSDS_IDLE,
    DBM_TSDS_WAITING_FOR_TS_INFO,
    DBM_TSDS_WRONG_TS_FOUND,
    DBM_TSDS_PROPER_TS_FOUND
}DBM_TS_DETECTION_STATE;

#endif /* ENABLE_SATCR_SUPPORT */

/* Structures to store xconnections and ts references */
/* CQ1291112 */
typedef struct
{
    TRANSPORT_REF tsref;
    XCONNECTION xconnection;
    DEVICE_NO demux_no;
    BOOLEAN is_xconn_in_satcr_mode;
    BOOLEAN eit_pf_available;
    /*ULive02400292 - never update the service id in the xconn_info before pf generation
    as service id is linked with pseud_pf creation which overrides the real pf table            */
    USHORT service_id;
    ULONG eitpf_timer_id;
#ifdef ENABLE_SATCR_SUPPORT
    DBM_TS_DETECTION_STATE      ts_detection_state;  /* CQ 1280608 TS detection states in SATCR tuning */
#endif /* ENABLE_SATCR_SUPPORT */

    TABLE_PARAM table_param;
    STATUS stream_status;
}XCONN_INFO;

typedef struct
{
    XCONN_INFO xconn_info[MAX_OPEN_XCONNECTIONS];

    XCONNECTION common_si_tables_xconn; /* xconn used to acquire global tables */
}DBM_XCONNECTIONS;

DBM_XCONNECTIONS dbm_xconnections;

#define INVALID_DEMUX 0xFF

#ifdef CORE_CONFIG_TABLE_ARRAY
extern NewTransportStreamCB TransportStream[];
extern ScheduleDescheduleTableCB DescheduleTableFromConfigTable[];
extern ScheduleDescheduleTableCB ScheduleTableFromConfigTable[];
extern ScheduleDescheduleTableCB DescheduleTableForThirdParty[];
extern ScheduleDescheduleTableCB ScheduleTableForThirdParty[];
#endif

static DEVICE_NO demux_no=INVALID_DEMUX;

static TABLE_UPDATED_TIME tdt_updated_time={TIME_BOOT};
static TABLE_UPDATED_TIME nit_updated_time={TIME_BOOT};
static TABLE_UPDATED_TIME bat_updated_time={TIME_BOOT};

/* Function Prototypes */
#ifdef ENABLE_NWFILE_PLAYBACK
static STATUS ProcessHandlePrivateSectionData(void *payload);
static STATUS NewNwfPbkPmt(XCONNECTION xconnection);
static STATUS ProcessEnableNtwPlbkSubtable(void *payload);

#endif /* ENABLE_NWFILE_PLAYBACK */

#ifdef EITSC_FAST_LOAD
static STATUS ProcessEitscTimerExpiry(void *payload);
#endif
/* XTV event handlers */
static STATUS ProcessSectionAcquired(void *payload);
static STATUS ProcessSectionVersionUnchanged(void *payload);
static STATUS ProcessMemoryUnavailable(void *payload);
static STATUS ProcessAllocationTimeout(void *payload);
static STATUS ProcessNewTransportStream(void *payload);
#ifdef ENABLE_NWFILE_PLAYBACK
/*ULive00994953 CLONE of 994914: Parental PIN is not requested on tuning to parental rated ABR service - No AV is also seen*/
static STATUS ProcessNwfPlbkNewTransportStream(void *payload);
#endif /*ENABLE_NWFILE_PLAYBACK*/
static STATUS ProcessNewTsStatus(void *payload);
#ifdef EITSC_FAST_LOAD
static STATUS ProcessEnableEitOpenFilter(void *payload);
#endif /* EITSC_FAST_LOAD */
static STATUS ProcessEnableEitService(void *payload);
static STATUS ProcessDisableEitService(void *payload);
static STATUS ProcessDisableAllEitServices(void *payload);
static STATUS ProcessEnableCdtSection(void *payload);
static STATUS ProcessDisableCdtSection(void *payload);
static STATUS ProcessEnableBouquet(void *payload);
static STATUS ProcessDisableBouquet(void *payload);
static STATUS ProcessEnablePdtSubTable(void *payload);
static STATUS ProcessDisablePdtSubTable(void *payload);
static STATUS ProcessFreePdtSubTableSections(void *payload);
static STATUS ProcessEnableTimeOffsetTable(void *payload);
static STATUS ProcessEnableSdtOther(void *payload);
static STATUS ProcessXconnectionCreated(void *payload);
static STATUS ProcessXconnectionDestroyed(void *payload);

#ifndef CORE_DISABLE_DVBSI
static STATUS ProcessSemsNewEitScSubTable(void * payload);
static void   ProcessCridNewEitScSubTable(void);
static STATUS ProcessNewEitScMemoryTag(DBM_PL_EIT_COMP_DATA *payload);
#endif /* CORE_DISABLE_DVBSI */

static STATUS ProcessSetNetworkId(DBM_PL_SET_NETWORK_ID *payload);
static STATUS ProcessIsNetworkIdSet(void* payload);

/*
        ULive01124563 :- Reminder overlap OSD does not show the
                         IP event when booked w/o RF feed
*/

#ifdef HBBTV_AIT_SUPPORT
static STATUS ProcessEnableAitService(void *pld);
static STATUS ProcessDisableAitService(void * pld);
static STATUS ProcessEnableAitSubTable(void *pld);
static STATUS ProcessDisableAitSubTable(void *pld);
#endif /* HBBTV_AIT_SUPPORT */

#ifdef PPV_MULTIOFFER_SUPPORT
static STATUS ProcessMOXEnableAcquisition(void *payload);
static STATUS ProcessMOXDisableAcquisition(void *payload);
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_SECTION_FILTER_SUPPORT
static STATUS ProcessStartSectionFiltering(DBM_PL_START_SECTION_ACQUISITION *pl);
static STATUS ProcessStopSectionFiltering(DBM_PL_STOP_SECTION_ACQUISITION *pl);
static STATUS ProcessDeleteSection(void *payload);
#endif

static void ProcessUpdateCommonTableXconnection(void *payload);
static STATUS ProcessPlaybackXconnInformation (DBM_PL_PLAYBACK_INFORMATION *pld);


extern BOOLEAN signed_nit_feature_support;

#ifdef CORE_SCH_EITSC_ALWAYS_ON_HOME_TS
extern USHORT g_home_ts_transport_stream_id;
extern USHORT g_home_ts_network_id;
extern BOOLEAN g_home_ts_parameters_valid;
#endif /* CORE_SCH_EITSC_ALWAYS_ON_HOME_TS */
extern ENQ_PREFERRED_STORAGE g_preferred_storage;
#ifndef EITSC_FAST_LOAD
extern EITSC_FLASH_ACCESS EitScGetFlashState(void);
#endif

#ifdef EIT_PERIODIC_FAST_LOAD
void SetPeriodicEITFastLoadScheduleTimer(void);
static STATUS ProcessPeriodicEITFastLoadScheduleTimerExpiry(void *payload);
ULONG periodic_eit_fast_load_schedule_timer_id = INVALID_TIMER_ID;
#define RESTART_EIT_PERIODIC_FAST_LOAD_TIME           1800   /*Fast load restart time in sec */
#endif

#ifdef DSMCC_USED
static STATUS ProcessEnableDsmcc(void *payload);
static STATUS ProcessDisableDsmcc(void *payload);
#endif /*(DSMCC_USED)*/

#ifdef ENABLE_SATCR_SUPPORT
static void ProcessRetryTSDetection(DBM_PL_RETRY_TS_DETECTION *pl_retry);
#endif /* ENABLE_SATCR_SUPPORT */

#ifdef ENABLE_MHC_SUPPORT
static STATUS ProcessEnableMhc(void *payload,ULONG * request_handle);
static STATUS ProcessDisableMhc(void *payload);
#endif /* ENABLE_MHC_SUPPORT */

#ifdef OCT_USED

#ifndef ENABLE_IP_MPF_SUPPORT
static STATUS DBMAN_IpStatusHandlerNotifyCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS ip_status);
static ULONG f_dbman_cb_handle = NU_INVALID_CB_HANDLE; /*Handle for registering and unregistering callback with
                            Netutils. We may required this to unregister the cb latter with netutils*/
#endif /* ENABLE_IP_MPF_SUPPORT */

/* CQ1278957 */
#ifdef PSEUDO_PF
static void ProcessNewSDTForEITPF(TID_EXTENSIONS *sdt_tid_extn);
#endif/* PSEUDO_PF */
extern void OCT_NewVersion(void);
#endif /*(OCT_USED)*/

#ifdef SERVICE_GRP_DISCOVERY
extern STATUS UpdateServiceGroupServiceReference(SERVICE_REF *serv_ref);
#endif /*SERVICE_GRP_DISCOVERY*/

#ifdef SHIM_CONFIG_EIT_CANNING_SUPPORT
extern STATUS GetSavedTimeForEITCanning(ULONG *time_info, USHORT *date);
#endif

#define INVALID_SERVICE_ID         (0)
#define DBMAN_QUEUE_TIMEOUT        (90)/* 90 ticks */

#ifdef PSEUDO_PF
/* macro's */

#define MAX_EVENT_NAME_SIZE             (255)
#define SYNOPSIS_MAX_SIZE               (255)
#define EIT_PF_BASIC_SEC_LENGTH         (27)
#define SHORT_EVENT_BASIC_DESC_LEN      (7)
#define PARENTAL_RATING_LEN             (6) /* including desc. tag + length */
#define CONTENT_LEN                     (4) /* including desc. tag + length */
#define PRIVATE_DATA_LEN                (6) /* including desc. tag + length */
#define DUMMY_EVENT_ID                  (0xFFFF)
#define PARENTAL_RATING_DESC_LEN        (4) /* excluding desc. tag + length */
#define CONTENT_DESC_LEN                (2) /* excluding desc. tag + length */
#define PRIVATE_DATA_DESC_LEN           (4) /* excluding desc. tag + length */
#define PSEUDO_PF_CREATION_GRACE_TIME   (1)

extern STATUS DVBSI_SchEventServiceGroup(SERVICE_REF * service_reference,
                                         UBYTE present_following,
                                         UBYTE max_size,
                                         GENRE_SCH_GRID_EVENT * grid_event,
                                         UBYTE * num_events,
                                         BOOLEAN use_on_demand_requests);

static STATUS ProcessGenerateEitPf(void* payload);
static void   CheckSDTForEITPf(XCONN_INFO *xconn_info);
static STATUS CreatePseudoEitPf(SERVICE_REF service, const GENRE_SCH_GRID_EVENT *grid_event, const UBYTE *event_description, XCONNECTION xconnection,UBYTE section_number, UBYTE last_section_number);
static void   CreatePseudoEitPfFromSchedule(XCONN_INFO *p_xconn_info);
#if defined (ENABLE_IBSI_SUPPORT) && defined (ENABLE_EMD_SUPPORT)
static STATUS ExtractMHSIEventInformation(SERVICE_REF *service_reference,UBYTE max_size,GENRE_SCH_GRID_EVENT *grid_event,UBYTE *num_events);
#endif /* ENABLE_IBSI_SUPPORT */
static XCONN_INFO *GetDbmConnByTsRef(USHORT original_network_id, USHORT transport_stream_id, USHORT *indx);

static BOOLEAN IsEventChanged(GENRE_SCH_GRID_EVENT grid_event, GENRE_SCH_GRID_EVENT pseudo_pf_event);
static BOOLEAN CheckForChangeInPFEvent(GENRE_SCH_GRID_EVENT *grid_event, GENRE_SCH_GRID_EVENT *pseudo_pf_event,
          UBYTE *curr_grd_synp, UBYTE *following_grd_synp, UBYTE *pseudo_curr_synp, UBYTE *pseudo_following_synp);
static void FillPFInfoWithDummy(GENRE_SCH_GRID_EVENT *grid_event_info,
                                      UBYTE                *dummy_event_name);
static void PostNewSdtEvToApp(TID_EXTENSIONS *tid_extn, BOOLEAN is_sdta);

#ifdef ENABLE_MHSI_SUPPORT
static STATUS ProcessGeneratePseudoPfOnScheduleUpdate(void);
void PSEUDOPF_CB_ScheduleListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification, MHSI_API_SCHEDULE_INFO *schedule_info);
#endif /* ENABLE_MHSI_SUPPORT */

#endif /* (defined(PSEUDO_PF)) */

#ifdef ENABLE_SCTE_SUBTITLES
static ULONG ProcessSCTESubEnable( void *payload );
static STATUS ProcessSCTESubDisable( void *payload );
#endif

static STATUS ProcessAddSupplementarySection(DBM_PL_ADD_SUPPLEMENTARY_SECTION *payload);

#ifdef AZ_MODULE
static STATUS ProcessEnableAzSection(DBM_PL_ENABLE_AZ_TABLE *payload);
static STATUS ProcessDisableAzSection(DBM_PL_DISABLE_AZ_TABLE *payload);
#endif  /*AZ_MODULE*/

#ifdef OCT_USED
static void ProcessEnableOctRegion(void *payload);
static void ProcessNewOctSubTable(void);
#endif  /*OCT_USED*/

#ifdef CDB_USED
STATUS ProcessStopEitscAcquisition(CDB_PL_EITSC_AQUISITION_STOPPED *payload);
STATUS ProcessStartEitscAcquisition(DBM_PL_EITSC_START_ACQUIRE *payload);
#endif
#ifdef PPV_MULTIOFFER_SUPPORT
extern STATUS InitialiseMultiOffer(void);
#endif /* PPV_MULTIOFFER_SUPPORT */

/* other utility functions */
static TRANSPORT_REF *GetTsRef(XCONNECTION xconnection);
static void InitialiseXcTransportRef(void);
/*CQ902622: Force update parameter is used to update the common xconn irrespective
 of the common xconn set*/
static void UpdateCommonTableXconnection(XCONNECTION xconnection,BOOLEAN force_update);
static void DescheduleAllTables(XCONNECTION xconnection);
static STATUS TableUpdatedTime(const TABLE_TYPE table_type);

#ifdef ENABLE_CAL_SUPPORT
static STATUS ProcessEnableBouquetEx(void *payload);
static void ProcessDisableEitServiceCal(void *payload);
static BOOLEAN CheckIsChangeServerAddress(UBYTE *server_url);
static UBYTE cmdc_server_url[CMDC_MAX_SERVER_URL_LEN] = {0};
static UBYTE *GetServerURL(void);
static void UpdateServerURL(UBYTE *server_url);
#endif /* ENABLE_CAL_SUPPORT */

#ifdef ENABLE_CMDC_SUPPORT
static void ProcessCmdcServerURL(void *payload);
static void CoreSetCMDCServerLocation(const UBYTE *cmdc_url);
static STATUS Dbman_create_systemstring(const UBYTE*cmdc_url, SYSTEMSTRING_Handle *handle);
#endif

#ifdef ENABLE_CONTENT_LIST_SUPPORT
static void ProcessDvbContentListRequest(void *payload);
#endif /* ENABLE_CONTENT_LIST_SUPPORT */

#ifdef EITSC_FAST_LOAD
/*ULive00859510-CLONE of 793145: [IP HDPVR] - "No information is available" is displayed on all channels. */
ULONG fast_load_timer_id = INVALID_TIMER_ID;
#endif

#ifdef ENABLE_SDT_FAST_LOAD
extern void SDTFL_HandleBasedOnStepScanState(BOOLEAN step_scan_state);
#endif /* ENABLE_SDT_FAST_LOAD */

BOOLEAN     dbm_step_scan_running       = FALSE;
BOOLEAN     dbm_step_scan_is_home_nw    = FALSE;

/* CQ 897288*/
#ifdef HOME_NETWORK_SCAN
static void ProcessRemoveNit(DBM_PL_STEP_SCAN_REMOVE_NIT *payload);
#endif /* HOME_NETWORK_SCAN */

#ifdef CORE_CONFIG_TABLE_ARRAY
static void SetTsRef(XCONNECTION xconnection, TRANSPORT_REF *transport_ref);
static void DescheduleTables(BOOLEAN deschedule_table_flag, XCONNECTION xconn);
#ifdef ENABLE_SATCR_SUPPORT
static void SetTsDetectionState(XCONNECTION xconnection, DBM_TS_DETECTION_STATE state);
#endif /* ENABLE_SATCR_SUPPORT */
#endif /* CORE_CONFIG_TABLE_ARRAY */

static XCONN_INFO *GetDbmConnInfoByXconnection(XCONNECTION xconn);

/*During home network scan tables to schedule are dynamically changed,
  so a global wariable "g_step_scan_tables_to_schedule" is used */
ULONG g_step_scan_tables_to_schedule = SELECT_HOME_NETWORK_SCAN_TABLES;

#ifdef POWER_MGR_SUPPORT
static BOOLEAN f_resend_time_update = FALSE;
#endif /* POWER_MGR_SUPPORT */


#ifdef ENABLE_EVENT_PROFILING

static EVENT_INFO_NODE db_events[DB_MAX_EVENT+1];
EVENT_PROFILING db_event_profile = {
                                        "DBMAN",
                                        DB_MAX_EVENT,
                                        0,
                                        db_events
                                     };
#endif /* ENABLE_EVENT_PROFILING */


/* DBM_DiagnosticHandler declaration */
DIAG_HANDLER_STATUS DBM_DiagnosticHandler(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter);

extern STATUS GetNITLinkageDescriptor(USHORT       network_id,
                               UBYTE        linkage_type,
                               UBYTE*       private_data_buffer,
                               USHORT*      private_data_len,
                               SERVICE_REF* linkage_service);

#define NULL_CONSUMER_XCONNECTION    STARTUP_XCONNECTION

extern STATUS EnableNwfPbkSISubTable(void *payload);
extern void DisableNwfPbkSISubTable(HANDLE handle);
/* CQ 1268598 */
extern OS_EVENT* GetDestinationAppQueue(void);

/* Number of system ticks delay to reject multiple TDTs . */
#define MINIMUM_TDT_UPDATE_THRESHOLD_PERIOD     100

/* ULive01481504 */
#ifdef ENABLE_CONFIG_DOC_SUPPORT
static void ProcessOIGSiServiceListAcqTimedout(void);
extern void ServiceListOIGSiAcqTimedOut(void);
extern void RemoveOIGSiServiceListTimer(void);
#endif

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
extern UBYTE CLIENT_GetStreamAuxPrivateDataTableId(void);
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

static void OpenSITableDB(void);
static void updateBATtable(USHORT bouquet_id);
static void updateNITtable(USHORT network_id);
#ifdef POWER_MGR_SUPPORT
static void ProcessBumpUpCommonTables(void *payload);
#endif /*POWER_MGR_SUPPORT*/
#ifdef ENABLE_DATA_SERVICE
#define PMT_BASIC_SEC_LENGTH            (9) /* program len = 2, ver = 1, sec/last 2, pcr pid 2, program info 2 Total = 9 */

static DATA_SERVCE_PMT_REQUEST f_data_service_request[MAX_DATA_SERVICE_REQUEST];

static void InitDataServiceRequest(void);
static BOOLEAN IsDataServiceEnabled(void);
static void ProcessDataServiceEnable(void *payload);
STATUS DataServicePmtReceived(XCONNECTION xconnection, USHORT service_id);
static STATUS GetFreeDataServiceReqSlot(DATA_SERVCE_PMT_REQUEST **data_service_pmt_request);
static STATUS GetMatchedDataServiceRequest(UBYTE service_type, DATA_SERVCE_PMT_REQUEST **data_service_pmt_request);
static STATUS ScheduleAllDataServiceTables(XCONNECTION xconnection);
static STATUS DeScheduleDataServiceTables(DATA_SERVCE_PMT_REQUEST *data_service_request);
static STATUS ScheduleDataServiceTables(XCONNECTION xconnection, DATA_SERVCE_PMT_REQUEST *data_service_request);
static STATUS CreateDummyPmt(XCONNECTION xconnection, USHORT service_id);

#endif /* ENABLE_DATA_SERVICE */

#ifdef FEATURE_REMOTEDIAG_PANORAMA
static void CoreSetACSServerLocation(const UBYTE* acs_url);
static void ProcessACSServerURL(void *payload);

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
static void CoreSetTMSServerLocation(const UBYTE* tms_url);
static void ProcessTMSServerURL(void *payload);

static void CoreSetConnectionManagerLocation(const UBYTE* xmpp_url, uint8_t timeout, uint8_t retries);
static void ProcessConnectionManagerURL(void *payload);
#endif
#endif

#ifdef ENABLE_VOICE_COMMAND
static void CoreSetVCPWSServerLocation(const UBYTE* vcpws_url);
static void ProcessVCPWSServerURL(void *payload);
#endif /* ENABLE_VOICE_COMMAND */

#ifdef SKEVT_B_SCHEDULE
static STATUS ProcessEnableSkevtbTableAcquistion(void *payload);
static STATUS ProcessDisableSkevtbTableAcquistion(void *payload);
static STATUS ProcessBDLServiceReferencesAcquistion(void *payload);
#endif

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
static NotifySIAvailableCallback f_notifyNewNITAvailableCallback;
static NotifySIAvailableCallback f_notifyNewPMTAvailableCallback;
static NotifySIAvailableCallback f_notifyNewSDTAAvailableCallback;
static NotifySIAvailableCallback f_notifyNewSDTOAvailableCallback;

static STATUS ProcessSIUpdateRegistration(void *payload);
static STATUS ProcessSIUpdateUnRegistration(void *payload);
static BOOLEAN IsSubTableComplete(TABLE_TYPE table_type,
                       USHORT extension, XCONNECTION xconnection);
/* END_IRIS_DATA_SER_DISCOVERY */

/*******************************************************************************
*
*  Function Name : DataBaseManager
*  Description   : DBM Task.
*
*  Parameters    : void *pdata
*  Changes       :
*  Returns       : None.
*
******************************************************************************/
void DatabaseManagerTask(void *pdata)
{
    OSMsg *msg;
    UBYTE err;
    ULONG task_event;
    void *payload;
    DBM_PL_SYNC_RETURN sync_return;
#ifdef SW_WATCHDOG_SUPPORT
    UBYTE sui8SW_WDT_TaskBitPosition;
    ULONG event;
#endif  /* SW_WATCHDOG_SUPPORT */

    pdata = pdata; /*to remove Lint warning 715*/

    OSSemPend(task_sync_sem, 0, &err);

    InitialiseSectionPool();
    InitialiseSupplementarySectionPool();
    InitialiseFreeLists();
    InitialiseTables();

#ifdef OCT_USED
    InitialiseOCTServerInfo();
#endif /*OCT_USED*/

    InitialiseAllocations();
    InitialiseXcTransportRef();

#ifdef ENABLE_CONTENT_LIST_SUPPORT
    /* Initialise content list handlers */
    InitialiseContentListHandlers();
#endif /* ENABLE_CONTENT_LIST_SUPPORT */


#ifdef ENABLE_ONDB_SUPPORT
    InitializeONDB();
#endif

    OpenSITableDB();

#if defined (ENABLE_EMD_SUPPORT) || defined (ENABLE_FEATURE_VOD_PHASE3) || defined(ENABLE_VWS_SUPPORT)
    DP_API_Init();
#endif /* ENABLE_EMD_SUPPORT || ENABLE_FEATURE_VOD_PHASE3*/

#ifdef SKEVT_B_SCHEDULE
    ASP_Init();
#endif /*SKEVT_B_SCHEDULE*/
#ifdef ENABLE_CONFIG_DOC_SUPPORT
    DBMANConfigDocInit();
#endif /*ENABLE_CONFIG_DOC_SUPPORT*/
#ifdef PPV_MULTIOFFER_SUPPORT
    InitialiseMultiOffer();
#endif /* PPV_MULTIOFFER_SUPPORT */

    SVM_RegisterDiagnosticHandler(DBM_DiagnosticHandler);

#if (defined(PSEUDO_PF) && defined(ENABLE_MHSI_SUPPORT))
    /* Register for Schedule update */
    MHSI_API_RegisterScheduleInfoListener(PSEUDOPF_CB_ScheduleListener, (MHSI_API_SCHEDULE_INFO_TYPE_EVENT ));

#endif /* PSEUDO_PF &&  ENABLE_MHSI_SUPPORT */

    /* Initialize bouquet information table */
    InitBouquetInfo();

#if (defined(ENABLE_NWFILE_PLAYBACK) || defined(CABLE_VOD_PLAYER_USED) || defined(IP_VOD_PLAYER_USED) || defined(ENABLE_IP_MULTICAST_STREAMING))
    IPServicesInit();
#endif /* ENABLE_HTTP_PLAYER */

    /* ULive00854217 */
#ifdef SW_WATCHDOG_SUPPORT
    sui8SW_WDT_TaskBitPosition = SW_WDT_GetTaskBitIdPosition ();
#endif  /* SW_WATCHDOG_SUPPORT */

#ifdef ENABLE_DATA_SERVICE
    InitDataServiceRequest();
#endif /* ENABLE_DATA_SERVICE */

    OSSemPost(task_sync_sem);

    for(;;)
    {
        /* ULive00854217 */
#ifdef SW_WATCHDOG_SUPPORT
        msg = OSQPend(DBM_EV_QUEUE, DBMAN_QUEUE_TIMEOUT, &err);
        {
            event = (msg == NULL) ? 0 : msg->msg_ev;
            SW_WDT_SetAlive(sui8SW_WDT_TaskBitPosition, event);
        }
#else
        msg = OSQPend(DBM_EV_QUEUE, 0, &err);

#endif  /* SW_WATCHDOG_SUPPORT */

        if(msg != NULL)
        {
            task_event = msg->msg_ev;
            payload = msg->msg_pl;


            /* Used for event profiling */
            EVENT_TRACE_SET_IN_TIME(db_event_profile, task_event);


            switch (task_event)
            {
#ifdef EITSC_FAST_LOAD
                case DBM_EV_TIMER_EIT:
                    sync_return.status = ProcessEitscTimerExpiry(payload);
                break;
#endif
#ifdef EIT_PERIODIC_FAST_LOAD
                case DBM_EV_TIMER_EIT_FAST_LOAD_SCHEDULE:
                    sync_return.status = ProcessPeriodicEITFastLoadScheduleTimerExpiry(payload);
                break;
#endif
                case HDI_EV_SECTION_ACQUIRED_XT:
                    sync_return.status = ProcessSectionAcquired(payload);
                break;

                case HDI_EV_SECTION_VERSION_UNCHANGED_XT:
                    sync_return.status = ProcessSectionVersionUnchanged(payload);
                break;

                case HDI_EV_NO_SECTION_BUFFER_XT:
                    sync_return.status = ProcessMemoryUnavailable(payload);
                break;
                /* NOTE: we are ignoring the event HDI_EV_SECTION_CORRUPTED
                as we can do nothing about it so it is a waste of time
                putting a handler in */

                case DBM_EV_ALLOCATION_TIMEOUT:
                    sync_return.status = ProcessAllocationTimeout(payload);
                break;

                case DBM_EV_NEW_TRANSPORT_STREAM:
                    sync_return.status = ProcessNewTransportStream(payload);
                break;

#ifdef ENABLE_NWFILE_PLAYBACK
                /*ULive00994953 CLONE of 994914: Parental PIN is not requested on tuning to parental rated ABR service - No AV is also seen*/
                case DBM_EV_NWF_PLBK_NEW_TRANSPORT_STREAM:
                    sync_return.status = ProcessNwfPlbkNewTransportStream(payload);
                break;
#endif /*ENABLE_NWFILE_PLAYBACK*/

                case DBM_EV_NEW_TS_STATUS:
                    sync_return.status = ProcessNewTsStatus(payload);
                break;

                case DBM_EV_ENABLE_EIT_SERVICE:
                    sync_return.status = ProcessEnableEitService(payload);
                break;
#ifdef SKEVT_B_SCHEDULE
                case DBM_EV_ENABLE_SKEVTB_TABLE_ACQUISITION:
                    sync_return.status = ProcessEnableSkevtbTableAcquistion(payload);
                break;
                case DBM_EV_DISABLE_SKEVTB_TABLE_ACQUISITION:
                    sync_return.status = ProcessDisableSkevtbTableAcquistion(payload);
                break;
                case DBM_EV_SET_BDL_SERVICES_FOR_SKEVTB_ACQUISITION:
                    sync_return.status =
                           ProcessBDLServiceReferencesAcquistion(payload);
                break;
#endif /*SKEVT_B_SCHEDULE*/

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
                case DBM_EV_SI_UPDATE_REGISTRATION:
                    sync_return.status = ProcessSIUpdateRegistration(payload);
                break;
                case DBM_EV_SI_UPDATE_UNREGISTRATION:
                    sync_return.status = ProcessSIUpdateUnRegistration(payload);
                break;
/* END_IRIS_DATA_SER_DISCOVERY */

                /* CQ 1477442: MiniGuide feature */
#if(defined(EITSC_FAST_LOAD) || defined(ENABLE_EITPF_OTHERS_SUPPORT))
                case DBM_EV_ENABLE_EIT_OPEN_FILTER:
                    sync_return.status = ProcessEnableEitOpenFilter(payload);
                break;
#endif /* EITSC_FAST_LOAD/ENABLE_EITPF_OTHERS_SUPPORT */

                case DBM_EV_DISABLE_EIT_SERVICE:
                    sync_return.status = ProcessDisableEitService(payload);
                break;
                case DBM_EV_DISABLE_ALL_EIT_SERVICES:
                    sync_return.status = ProcessDisableAllEitServices(payload);
                break;
                case DBM_EV_ENABLE_CDT_SECTION:
                    sync_return.status = ProcessEnableCdtSection(payload);
                break;

                case DBM_EV_DISABLE_CDT_SECTION:
                    sync_return.status = ProcessDisableCdtSection(payload);
                break;

                case DBM_EV_ENABLE_BOUQUET:
                    sync_return.status = ProcessEnableBouquet(payload);
                break;

#ifdef ENABLE_CAL_SUPPORT
                case DBM_EV_ENABLE_BOUQUET_EX:
                {
                    (void)ProcessEnableBouquetEx(payload);
                }
                break;
#endif
#ifdef IP_CMDC_SI_CLIENT
                case DBM_EV_DISABLE_CAL_EIT_SERVICE:
                {
                    ProcessDisableEitServiceCal(payload);
                }
                break;
#endif /* IP_CMDC_SI_CLIENT */
/* ULive01481504 */
#ifdef ENABLE_CONFIG_DOC_SUPPORT
                case DBM_EV_OIG_SI_SERVICELIST_ACQUISTION_TIMEDOUT:
                {
                    ProcessOIGSiServiceListAcqTimedout();
                }
                break;
#endif
#ifdef ENABLE_CMDC_SUPPORT
                case DBM_EV_CMDC_SERVER_URL:
                {
                    ProcessCmdcServerURL(payload);
                }
                break;
#endif
#ifdef ENABLE_NWFILE_PLAYBACK
              case DBM_EV_HANDLE_PRV_SECTION_DATA:
                    (void)ProcessHandlePrivateSectionData(payload);
                break;

                case DBM_EV_ENABLE_NTW_PLBK_SUB_TABLE:

                    sync_return.status = ProcessEnableNtwPlbkSubtable(payload);
                break;

                case DBM_EV_DISABLE_NTW_PLBK_SUB_TABLE:
                {
                    DBM_PL_DISABLE_PDT_SUB_TABLE* disable_pdt_payload = (DBM_PL_DISABLE_PDT_SUB_TABLE*) payload;

                    DisableNwfPbkSISubTable(disable_pdt_payload->handle);

                    sync_return.status = OK;
                }
                break;

#endif /* ENABLE_NWFILE_PLAYBACK */

                case DBM_EV_DISABLE_BOUQUET:
                    sync_return.status = ProcessDisableBouquet(payload);
                break;

                case DBM_EV_ENABLE_PDT_SUB_TABLE:
                    sync_return.status = ProcessEnablePdtSubTable(payload);
                break;

                case DBM_EV_DISABLE_PDT_SUB_TABLE:
                    sync_return.status = ProcessDisablePdtSubTable(payload);
                break;

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined(ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
                case DBM_EV_FREE_PDT_SUB_TABLE_SECTIONS:
                    sync_return.status = ProcessFreePdtSubTableSections(payload);
                break;
#endif
/* END_IRIS_DATA_PDT */

                case DBM_EV_ENABLE_TOT_SUB_TABLE:
                    sync_return.status = ProcessEnableTimeOffsetTable(payload);
                break;

                case DBM_EV_ENABLE_SDT_OTHER:
                    sync_return.status = ProcessEnableSdtOther(payload);
                break;

                case DBM_EV_SET_NETWORK_ID:
                    sync_return.status = ProcessSetNetworkId(payload);
                    break;

                case DBM_EV_IS_NETWORK_ID_SET:
                    sync_return.status = ProcessIsNetworkIdSet(payload);
                break;

#ifdef DSMCC_USED
                case DBM_EV_ENABLE_DSMCC:
                    sync_return.status = ProcessEnableDsmcc(payload);
                break;

                case DBM_EV_DISABLE_DSMCC:
                    sync_return.status = ProcessDisableDsmcc(payload);
                break;
#endif  /*(DSMCC_USED)*/

#ifdef ENABLE_MHC_SUPPORT
                case DBM_EV_ENABLE_MHC:
                    sync_return.status = ProcessEnableMhc(payload,(ULONG *)&sync_return.handle);
                break;

                case DBM_EV_DISABLE_MHC:
                    sync_return.status = ProcessDisableMhc(payload);
                break;
#endif /* ENABLE_MHC_SUPPORT */

                case DBM_EV_XCONNECTION_CREATED:
                    sync_return.status = ProcessXconnectionCreated(payload);
                break;

                case DBM_EV_XCONNECTION_DESTROYED:
                    sync_return.status = ProcessXconnectionDestroyed(payload);
                break;

                /*CQ 766142 - [India] Message - 381 (OTA download trigger) not seen
                     while in VOD asset playback is in progress and 1SR is active in background */
                case DBM_EV_UPDATE_COMMON_XCONN:
                    ProcessUpdateCommonTableXconnection(payload);
                break;

#ifndef CORE_DISABLE_DVBSI
                case DBM_EV_SEMS_NEW_EITSC_SUBTABLE:
                    sync_return.status = ProcessSemsNewEitScSubTable(payload);
                    ProcessCridNewEitScSubTable();
                break;
#endif /* !CORE_DISABLE_DVBSI */
                /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
                case DBM_EV_PLAYBACK_INFORMATION:
                    (void)ProcessPlaybackXconnInformation((DBM_PL_PLAYBACK_INFORMATION *)payload);
                break;

                case DBM_EV_NEW_PLAYBACK_PMT:
                    sync_return.status = ProcessNewPMTPlaybackAvailable(payload);
                break;

#ifndef CORE_DISABLE_DVBSI
                case DBM_EV_EIT_COMP_DATA:
                    sync_return.status = ProcessNewEitScMemoryTag(payload);
                break;
#endif /* CORE_DISABLE_DVBSI */

#ifdef PSEUDO_PF
                case DBM_EV_GENERATE_EIT_PF:
                    ProcessGenerateEitPf(payload);
                break;

#ifdef ENABLE_MHSI_SUPPORT
                case DBM_EV_UPDATE_PSEUDO_PF_INFO:
                    ProcessGeneratePseudoPfOnScheduleUpdate();
                break;
#endif /* ENABLE_MHSI_SUPPORT */

#endif  /*(defined(PSEUDO_PF))*/

                case DBM_EV_ADD_SUPPLEMENTARY_SECTION:
                    sync_return.status = ProcessAddSupplementarySection(payload);
                break;

#ifdef AZ_MODULE
                case DBM_EV_ENABLE_AZ_TABLE:
                    sync_return.status = ProcessEnableAzSection((DBM_PL_ENABLE_AZ_TABLE *)payload);
                break;

                case DBM_EV_DISABLE_AZ_TABLE:
                    sync_return.status = ProcessDisableAzSection((DBM_PL_DISABLE_AZ_TABLE *)payload);
                break;
#endif  /*AZ_MODULE*/

#ifdef OCT_USED
                case DBM_EV_ENABLE_OCT_SUB_TABLE:
                    ProcessEnableOctRegion(payload);
                break;
                case DBM_EV_NEW_OCT_SUB_TABLE:
                    ProcessNewOctSubTable();
                break;
#endif /* OCT_USED */
#ifdef ENABLE_CONFIG_DOC_SUPPORT
                case DBM_EV_NEW_CONFIG_DOC:
                    ProcessNewConfigDoc(payload);
                break;
                case DBM_EV_SEND_OOB_CONFDOC_REQ:
                    ProcessSendConfigDocReq();
                break;
                case DBM_EV_ACQUIRE_CONFDOC:
                    AcquireNewConfigDOC();
                break;
#endif

#ifdef PPV_MULTIOFFER_SUPPORT
                case  DBM_EV_MOFFER_EXT_ENABLE_ACQ:
                    ProcessMOXEnableAcquisition( payload );
                break;

                case DBM_EV_MOFFER_EXT_DISABLE_ACQ:
                    ProcessMOXDisableAcquisition( payload );
                break;
#endif /* PPV_MULTIOFFER_SUPPORT */

                case DBM_EV_STEP_SCAN_UPDATE_NW_TYPE:
                     dbm_step_scan_is_home_nw = ((DBM_PL_STEP_SCAN_UPDATE_NW_TYPE *)payload)->is_home_nw_scan;
                break;

                case DBM_EV_STEP_SCAN_STATE_CHANGED:
                     dbm_step_scan_running   = ((DBM_PL_STEP_SCAN_STATE_CHANGED *)payload)->step_scan_running;

#ifdef ENABLE_SDT_FAST_LOAD

                    /* Enable/Disable the SDT Fast Load Acquisition depending
                     * on the step scan state */
                    SDTFL_HandleBasedOnStepScanState(dbm_step_scan_running);
#endif /* ENABLE_SDT_FAST_LOAD */
                break;
#ifdef CDB_USED
                case DBM_EV_EITSC_STOP_ACQUIRE:
                    ProcessStopEitscAcquisition(payload);
                break;

                case DBM_EV_EITSC_START_ACQUIRE:
                    ProcessStartEitscAcquisition(payload);
                break;
#endif

             /* CQ768978: During stepscan we should schedule & collect only sdta.
              * Suppose if we have requirement to collect other table also,
              * then g_step_scan_tables_to_schedule should be configured from
              * outside, for which ever project requires.
              */
                case DBM_EV_STEP_SCAN_TABLES_TO_SCHEDULE:
                    g_step_scan_tables_to_schedule = ((DBM_PL_STEP_SCAN_TABLES_TO_SCHEDULE*)payload)->tables_to_schedule;
                    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DatabaseManagerTask","g_step_scan_tables_to_schedule: 0x%X",
                                  g_step_scan_tables_to_schedule));
                break;

#ifdef HOME_NETWORK_SCAN
                case DBM_EV_STEP_SCAN_REMOVE_NIT:
                    ProcessRemoveNit(payload);
                break;
#endif

#ifdef HBBTV_AIT_SUPPORT
                case DBM_EV_ENABLE_AIT_SERVICE:
                    sync_return.status = ProcessEnableAitService(payload);
                break;
                case DBM_EV_DISABLE_AIT_SERVICE:
                    sync_return.status = ProcessDisableAitService(payload);
                break;
                case DBM_EV_ENABLE_AIT_SUB_TABLE:
                    sync_return.status = ProcessEnableAitSubTable(payload);
                break;
                case DBM_EV_DISABLE_AIT_SUB_TABLE:
                    sync_return.status = ProcessDisableAitSubTable(payload);
                break;

#endif /* HBBTV_AIT_SUPPORT */

#ifdef ENABLE_SCTE_SUBTITLES
                case DBM_EV_SCTE_SUB_ENABLE:
                    sync_return.handle = (TAG)ProcessSCTESubEnable( payload );
                    break;

                case DBM_EV_SCTE_SUB_DISABLE:
                    sync_return.status = ProcessSCTESubDisable( payload );
                    break;
#endif

#ifdef ENABLE_SATCR_SUPPORT
                case DBM_EV_RETRY_TS_DETECTION:
                    ProcessRetryTSDetection((DBM_PL_RETRY_TS_DETECTION*)payload);
                break;
#endif /* ENABLE_SATCR_SUPPORT */

#ifndef CORE_DISABLE_DVBSI
#ifdef ENABLE_CONTENT_LIST_SUPPORT
                case DBM_EV_DVB_CONTENT_LIST_REQUEST:
                    ProcessDvbContentListRequest(payload);
                break;
#endif /* ENABLE_CONTENT_LIST_SUPPORT */
#endif /* CORE_DISABLE_DVBSI */

#ifdef ENABLE_SECTION_FILTER_SUPPORT
                case DBM_EV_START_SECTION_ACQUISITION:
                    sync_return.status = ProcessStartSectionFiltering(payload);
                break;
                case DBM_EV_STOP_SECTION_ACQUISITION:
                    ProcessStopSectionFiltering(payload);
                break;
                case DBM_EV_DELETE_SECTION:
                    ProcessDeleteSection(payload);
                break;
#endif
#ifdef ENABLE_DATA_SERVICE
                case DBM_EV_DATA_SERVICE_ENABLE:
                    ProcessDataServiceEnable(payload);
                break;
#endif /* ENABLE_DATA_SERVICE */
#ifdef POWER_MGR_SUPPORT
                case DBM_EV_BUMP_UP_COMMON_TABLES_PRIORITIES:
                    ProcessBumpUpCommonTables(payload);
                break;
#endif /* POWER_MGR_SUPPORT */
#ifdef FEATURE_REMOTEDIAG_PANORAMA
                case DBM_EV_ACS_SERVER_URL:
                    ProcessACSServerURL(payload);
                break;

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
                case DBM_EV_TMS_SERVER_URL:
                    ProcessTMSServerURL(payload);
                break;
                case DBM_EV_CONNECTION_MANAGER_URL:
                    ProcessConnectionManagerURL(payload);
                break;
#endif /* ENABLE_NOTIFICATION_SERVICES_SUPPORT */
#endif /* FEATURE_REMOTEDIAG_PANORAMA */
#ifdef ENABLE_VOICE_COMMAND
                case DBM_EV_VCPWS_SERVER_URL:
                    ProcessVCPWSServerURL(payload);
                break;
#endif /* ENABLE_VOICE_COMMAND */
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
                case DBM_EV_IPC_TOT_UPDATE:
                    NewTotReceivedForClient(payload);
                    break;
#endif

/* BEGIN_IRIS_LIVE_PMT_CACHE */
/* PURPOSE: IRIS specific fixes to ENABLE_PMT_CACHING_SUPPORT feature */
#ifdef ENABLE_PMT_CACHING_SUPPORT
                case DBM_EV_SIGNAL_LOCK_STATUS:
                    ProcessSignalLockStatus(payload);
                break;
#endif
/* END_IRIS_LIVE_PMT_CACHE */

                default:
                    sync_return.status = ERROR;
                break;
            }

            if (msg->mailbox)
            {
                OSSyncResponse(&sync_return, sizeof(sync_return), msg->mailbox, DBM_TASK, 0, DBM_EV_SYNC_RETURN, msg->mb_count);
            }

            OSFreeMsgBuffer(msg);

            /* Used for event profiling */
            EVENT_TRACE_SET_OUT_TIME(db_event_profile);
        }
    }
}

#ifdef POWER_MGR_SUPPORT

/*******************************************************************************
*
*  Function Name :  GetResendTimeNotification
*  Description   :  This function returns the time notification.
*                   scheduled using Common xconnection
*  Parameters    : None
*
*
*  Changes       :
*  Returns       :
*
******************************************************************************/
BOOLEAN GetResendTimeNotification(void)
{
    return (f_resend_time_update);
}

/*******************************************************************************
*
*  Function Name :  SetResendTimeNotification
*  Description   :  This function sets dbman to resend the time notification
*                   when time is update
*  Parameters    : None
*
*
*  Changes       :
*  Returns       :
*
******************************************************************************/
void SetResendTimeNotification(BOOLEAN resend)
{
    f_resend_time_update = resend;
}

/*******************************************************************************
*
*  Function Name :  ProcessBumpUpCommonTables
*  Description   :  This function Bumps Up the scheduling priorities of tables
*                   scheduled using Common xconnection
*  Parameters    : None
*
*
*  Changes       :
*  Returns       :
*
******************************************************************************/
static void ProcessBumpUpCommonTables(void *payload)
{

    extern BOOLEAN resend_nit_notification;

    SetResendTimeNotification(TRUE);
    resend_nit_notification = TRUE;

    (*table_sdt.class->BumpUp)((TABLE *)(void *)&table_sdt);
    (*table_nit.class->BumpUp)((TABLE *)(void *)&table_nit);
    (*table_bat.class->BumpUp)((TABLE *)(void *)&table_bat);
#ifndef ENABLE_MHSI_SUPPORT
    (*table_eit_sc.class->BumpUp)((TABLE *)(void *)&table_eit_sc);
#endif
#ifdef SKEVT_B_SCHEDULE
    (*table_skevtb_sc.class->BumpUp)((TABLE *)(void *)&table_skevtb_sc);
#endif
    (*table_tot.class->BumpUp)((TABLE *)(void *)&table_tot);
    (*table_tdt.class->BumpUp)((TABLE *)(void *)&table_tdt);
}
#endif /* POWER_MGR_SUPPORT */

/*******************************************************************************
*
*  Function Name :  CodeDldSectionStatus
*  Description   :  Notify download task about the arrival of a new CDT.
*
*  Parameters    :  USHORT code_id,
*                   UBYTE section_number,
*                   STATUS status,
*  Changes       :
*  Returns       :
*
******************************************************************************/
void CodeDldSectionStatus(USHORT code_id, UBYTE section_number, STATUS status)
{
  DLD_PL_CDT_SECTION_STATUS cdt_status;

  cdt_status.code_id = code_id;
  cdt_status.section_number = section_number;

  if(status == ST_NEW_VERSION)
  {
    cdt_status.cds_status = CDS_NEW_VERSION;
  }
  else
  {
    cdt_status.cds_status = CDS_UNAVAILABLE;
  }

  OSQEasyPostDlyLoop(&cdt_status,
                     sizeof(DLD_PL_CDT_SECTION_STATUS),
                     DLD_EV_QUEUE,
                     DBM_TASK,
                     DLD_TASK,
                     DLD_EV_CDT_SECTION_STATUS,
                     DBM_WAIT_TICKS,
                     DBM_FOREVER);
}


/*******************************************************************************
*
*  Function Name :  NotifyRecordPermitted
*  Description   :  Notify the application that recording and booking is
*                   permitted
*
*  Parameters    :  void
*  Changes       :  None.
*  Returns       :  None.
*
******************************************************************************/
/*ULive01124563:-CLONE of 1118799: [PTM] Reminder alert is not displayed
and STB does not tunes to the service on which event was booked ...*/
void NotifyRecordPermitted(void)
{
    static BOOLEAN notify_record_permitted = TRUE;

    if(notify_record_permitted == TRUE)
    {
        X48_Notify_Record_Permitted();
        notify_record_permitted = FALSE;
    }
}

/*******************************************************************************
*
*  Function Name :  NewNit
*  Description   :  Notify the application and service monitor the arrival of
*                   a new NIT.
*
*  Parameters    :  Void.
*  Changes       :  None.
*  Returns       :  None.
*
******************************************************************************/
void NewNit(USHORT network_id, USHORT table_id)
{
    PL_NEW_NIT_SUB_TABLE new_nit;
    DLD_PL_NEW_NIT          dld_new_nit;
    XCONNECTION             common_xconn;
    static BOOLEAN first_new_nit = TRUE;
    BOOLEAN valid_nit_signature = TRUE;
    SUB_TABLE *sub_table;
    TID_EXTENSIONS st_extensions;
    SVM_PL_NEW_NIT pl_new_nit;

    /* Failure event has to be posted only once when
     * 1. The firstever NIT acquired fails NIT signature validity
     * 2. Whenever invalid NIT is acquired after having acquired valid NIT (Upon change from valid to invalid)*/
    static BOOLEAN is_ok_to_post_signed_nit_failure_event = TRUE;
#ifdef SERVICE_GRP_DISCOVERY
    SERVICE_REF  vod_barker_service = {0};
#endif

#ifdef CORE_SCH_EITSC_ALWAYS_ON_HOME_TS
    SERVICE_REF home_ts_service_ref = {0};
#endif /* CORE_SCH_EITSC_ALWAYS_ON_HOME_TS */

/* ULive01481504 */
#ifdef ENABLE_CONFIG_DOC_SUPPORT
    RemoveOIGSiServiceListTimer();
#endif
    /* Notify the PSC only for the first time
     * This is moved from SVM Init in order to prevent the
     * start of the record before NIT is collected.
     * This notification should be sent only if the new NIT is Actual and
     * the Step scan is not in SEARCH mode.
     */
     /*CQ887312*/
    if((dbm_step_scan_running == FALSE)
#ifndef CORE_RECORD_PERMITTED_ON_ANY_NIT
        &&(table_id == TID_NIT_ACTUAL)
#endif
      )
    {
        if (first_new_nit == TRUE)
        {
            first_new_nit = FALSE;

            /* Notify PSC that MW is ready for recording */
            /* Service Group Discovery */

            /*
                ULive01124563 :- Reminder overlap OSD does not show the
                                 IP event when booked w/o RF feed
            */
            NotifyRecordPermitted();
        }
    }

    /* Get the validity of NIT signature. If signed NIT feature is not used, then
     * the current NIT is always valid. We have to check the validity of signed NIT to
     * conditionally post event to Application and service monotor */
    if (signed_nit_feature_support == TRUE)
    {
       /* IF signed NIT feature is used, valid_nit_signature should be set to false by default */
       valid_nit_signature = FALSE;
       sub_table = table_nit.sub_table;
       if(sub_table != NULL )
       {
           /*
            * we are already acquiring at least one nit, lets run
            * through them and see if we can find this network id.
            */
           while(sub_table != NULL)
           {
               (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

               if((st_extensions.sub_table_id_mask == EXTENSIONS_1) &&
                  (st_extensions.table_id_extension_1 == network_id))
               {
                   /* got it! */
                   valid_nit_signature = ((SUB_TABLE_NIT*)(void*)sub_table)->valid_nit_signature;
                   break;
               }
               sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
           }
       }
    }
    PERF_DBG(("\n>%ld:PERF_DBG> NewNit valid_nit_signature[%d] network_id:%d table_id:%d",OSTimeGet(), valid_nit_signature, network_id, table_id));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewNit","valid_nit_signature[%d] network_id:%d table_id:%d", valid_nit_signature, network_id, table_id));
#ifdef BOOTUP_PROFILING_ENABLED
    Debug_UpdateBootupTime("NewNit","CORE");
    BOOTUP_DBG((INS_FILE_LINE,"NewNit","NewNit Update\n"));
#endif

    new_nit.network_id = network_id;

    pl_new_nit.valid_nit_signature = valid_nit_signature;
    pl_new_nit.update_null_ids = TRUE;

#ifndef CORE_RECORD_PERMITTED_ON_ANY_NIT
    if(table_id != TID_NIT_ACTUAL)
    {
        pl_new_nit.update_null_ids = FALSE;
    }
#endif

    if(valid_nit_signature == TRUE)
    {
         updateNITtable(network_id);

         /* Notify the application */
         OSQEasyPostDlyLoop(&new_nit,
                          sizeof(PL_NEW_NIT_SUB_TABLE),
                          GetDestinationAppQueue(),
                          DBM_TASK,
                          DESTINATION_TASK,            /* CQ 1268598 */
                          EV_NEW_NIT_SUB_TABLE,
                          DBM_API_WAIT_TICKS,
                          DBM_API_TRY_TIMES);
#ifdef ENABLE_EMD_SUPPORT
        DB_PostEvent(DP_API_DATA_TYPE_SERVICE, EV_NEW_NIT_SUB_TABLE,
                (void *)&new_nit, sizeof(PL_NEW_NIT_SUB_TABLE));
#endif /* ENABLE_EMD_SUPPORT */
    }

    if((valid_nit_signature == TRUE) || (pl_new_nit.update_null_ids == TRUE))
    {
    /* Notifying the Service Monitor about receipt of new NIT.
       This will also update the null ts id and null network if the delivery
       desscriptor of this matches with the NULL delivery descriptor*/
        OSQEasyPostDlyLoop(&pl_new_nit,
                          sizeof(SVM_PL_NEW_NIT),
                          SVM_EV_QUEUE,
                          DBM_TASK,
                          SVM_TASK,
                          SVM_EV_NEW_NIT,
                          DBM_WAIT_TICKS,
                          DBM_FOREVER);
    }

    if (valid_nit_signature == TRUE)
    {
        if (table_id == TID_NIT_ACTUAL)
        {
            TableUpdatedTime(NIT);
        }

        /* Once SVM_EV_NEW_NIT is posted for valid NIT, we should be able to post
         * failur event in case of signed NIT failure */
        is_ok_to_post_signed_nit_failure_event = TRUE;

#ifdef SERVICE_GRP_DISCOVERY

        if(table_id == TID_NIT_ACTUAL)
        {
            if(OK == GetNITLinkageDescriptor( network_id,
                                              LT_VOD_BARKER,
                                              NULL,
                                              NULL,
                                              &vod_barker_service))
            {
                UpdateServiceGroupServiceReference(&vod_barker_service);
            }
        }
#endif

#ifdef CORE_SCH_EITSC_ALWAYS_ON_HOME_TS
        if(table_id == TID_NIT_ACTUAL)
        {
            /*Get the TS id and NW id of home ts by fetching the service ref with linkage type-4 in NIT*/
            if(OK == GetNITLinkageDescriptor( network_id,
                                              LT_TS_FOR_COMPLETE_NIT_BAT_SI,
                                              NULL,
                                              NULL,
                                              &home_ts_service_ref))
            {
                g_home_ts_transport_stream_id = home_ts_service_ref.transport_stream_id;
                g_home_ts_network_id = home_ts_service_ref.original_network_id;
                g_home_ts_parameters_valid = TRUE;
            }
            else
            {
                g_home_ts_parameters_valid = FALSE;
            }
        }
#endif /* CORE_SCH_EITSC_ALWAYS_ON_HOME_TS */
    }
    else
    {
       /* NIT signature is used but verification failed. Also don't post the event if step scan is in progress */
       if ((is_ok_to_post_signed_nit_failure_event == TRUE) && (dbm_step_scan_running == FALSE))
       {
           /* CQ 1268598 */
           OSQEasyPostDlyLoop(&new_nit,
                       sizeof(PL_NEW_NIT_SUB_TABLE),
                       GetDestinationAppQueue(),
                       DBM_TASK,
                       DESTINATION_TASK,
                       EV_NIT_SUB_TABLE_SIGN_FAILED,
                       DBM_API_WAIT_TICKS,
                       DBM_API_TRY_TIMES);

#ifdef ENABLE_EMD_SUPPORT
                    DB_PostEvent(DP_API_DATA_TYPE_SERVICE, EV_NIT_SUB_TABLE_SIGN_FAILED,
                        (void *)&new_nit, sizeof(PL_NEW_NIT_SUB_TABLE));
#endif /* ENABLE_EMD_SUPPORT */

          /* Once failure event is posted, we need not have to post the event multiple times
           * as long as there is continuous failure of NIT */
          is_ok_to_post_signed_nit_failure_event = FALSE;
       }
    }

    if(dbm_step_scan_running == FALSE)
    {
        dld_new_nit.network_id  = network_id;
        common_xconn = GetCommonXconnectionNumber();
        if (XCGetDeliveryDesc(common_xconn, &dld_new_nit.delivery) == OK)
        {
            OSQEasyPostDlyLoop(&dld_new_nit,
                                sizeof(DLD_PL_NEW_NIT),
                                DLD_EV_QUEUE,
                                DBM_TASK,
                                DLD_TASK,
                                DLD_EV_NEW_NIT,
                                DBM_WAIT_TICKS,
                                DBM_FOREVER);
        }
        else
        {
            FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NewNit", "Common Xconnection is invalid cant update DLD about New NIT, common xconn number:%d", common_xconn));
        }
    }

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
    if (f_notifyNewNITAvailableCallback != NULL)
    {
        (*f_notifyNewNITAvailableCallback)(NIT, INVALID_XCONNECTION);
    }
/*END_IRIS_DATA_SER_DISCOVERY*/

}

#ifdef PSEUDO_PF
/* CQ1278957 */
/*******************************************************************************
*
*  Function Name :  ProcessNewSDTForEITPF
*  Description   :  It processes the SDT for EITPF.
*
*  Parameters    :  TID_EXTENSIONS *sdt_tid_extn
*  Changes       :  None.
*  Returns       :  None.
*
******************************************************************************/
static void ProcessNewSDTForEITPF(TID_EXTENSIONS *sdt_tid_extn)
{
    XCONN_INFO    *p_xconn_info = NULL;
    USHORT indx = 0;

    /* EIT PF may or may not be available so check for this.
     * This is the case where we have tuned to a service, CASM has requested
     * EIT PF but the SDT was not available at that time.
     */

    do
    {
        p_xconn_info = GetDbmConnByTsRef(
                                 sdt_tid_extn->table_id_extension_2,
                                 sdt_tid_extn->table_id_extension_1,
                                 &indx);

        if (p_xconn_info != NULL)
        {
            /* has the current service been set? */
            if (p_xconn_info->service_id != INVALID_SERVICE_ID)
            {
                /* yes, so this means that SDT arrived after we tuned to the service.
                 * Check for EIT PF.
                 */
                CheckSDTForEITPf(p_xconn_info);
            }
        }
    }while ( p_xconn_info != NULL);

    return;
}
#endif  /*PSEUDO_PF*/

/* CQ1278957 */
/*******************************************************************************
*
*  Function Name :  PostNewSdtEvToApp
*  Description   :  It posts the new SDT/A notification to application.
*
*  Parameters    :  TID_EXTENSIONS *tid_extn
*                :  BOOLEAN is_sdta
*  Returns       :  None.
*
******************************************************************************/
static void PostNewSdtEvToApp(TID_EXTENSIONS *tid_extn, BOOLEAN is_sdta)
{
    PL_NEW_SDT_SUB_TABLE new_sdt;

    new_sdt.transport_stream_id = tid_extn->table_id_extension_1;
    new_sdt.original_network_id = tid_extn->table_id_extension_2;
    new_sdt.is_sdta = is_sdta;

    (void)OSQEasyPostDlyLoop(&new_sdt,
                     sizeof(PL_NEW_SDT_SUB_TABLE),
                     GetDestinationAppQueue(),
                     DBM_TASK,
                     DESTINATION_TASK,
                     EV_NEW_SDT_SUB_TABLE,
                     DBM_API_WAIT_TICKS,
                     DBM_API_TRY_TIMES);
#ifdef ENABLE_EMD_SUPPORT
    DB_PostEvent(DP_API_DATA_TYPE_SERVICE, EV_NEW_SDT_SUB_TABLE,
                        (void *)&new_sdt, sizeof(PL_NEW_SDT_SUB_TABLE));
#endif /* ENABLE_EMD_SUPPORT */
}

#ifdef ENABLE_EMD_SUPPORT
/*******************************************************************************
*
*  Function Name :  PostNewSdtEvToEMD
*  Description   :  It posts the new SDT/A notification to application.
*
*  Parameters    :  TID_EXTENSIONS *tid_extn
*  Returns       :  None.
*
******************************************************************************/

void PostNewSdtEvToEMD(TID_EXTENSIONS *tid_extn)
{

    PL_NEW_SDT_SUB_TABLE new_sdt;

    new_sdt.transport_stream_id = tid_extn->table_id_extension_1;
    new_sdt.original_network_id = tid_extn->table_id_extension_2;

#if 0
   (void)OSQEasyPostDlyLoop(&new_sdt,
                     sizeof(PL_NEW_SDT_SUB_TABLE),
                    EMDS_EV_QUEUE,
                     DBM_TASK,
                     EMD_SERVICE_TASK,
                     EV_NEW_SDT_SUB_TABLE,
                     DBM_API_WAIT_TICKS,
                     DBM_API_TRY_TIMES);
#else
    DB_PostEvent(DP_API_DATA_TYPE_SERVICE, EV_NEW_SDT_SUB_TABLE,
                        (void *)&new_sdt, sizeof(PL_NEW_SDT_SUB_TABLE));
#endif
}
#endif /* ENABLE_EMD_SUPPORT */

/*******************************************************************************
*
*  Function Name :  NewSdt
*  Description   :  Notify the application the arrival of an SDT.
*
*  Parameters    :  TID_EXTENSIONS *sdt_tid_extn
*  Changes       :  None.
*  Returns       :  None.
*
******************************************************************************/
void NewSdt(TID_EXTENSIONS *sdt_tid_extn)
{
#ifdef ENABLE_EMD_SUPPORT
    updateSDTtable(sdt_tid_extn);
#endif /* ENABLE_EMD_SUPPORT */
#ifdef PSEUDO_PF
    EITPF_SCHEDULING_MODE    pf_scheduling_mode = ENABLE_EITPF_BASED_ON_SDT_FLAG;
#endif /* PSEUDO_PF */

    if((UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_NONE) ==
         (core_config_params.unsubscribe_table_acq_notification_mask &
            UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_SDT))
    {
        PostNewSdtEvToApp(sdt_tid_extn, FALSE);
    }
/* CQ1278957 */
#ifdef PSEUDO_PF
    pf_scheduling_mode = GetEitPFSchedulingMode();
    if(ENABLE_EITPF_SCHEDULING_ALWAYS != pf_scheduling_mode)
    {
        /* If PSEUDO_PF is enabled then process the SDT for EITPF */
        ProcessNewSDTForEITPF(sdt_tid_extn);
    }
#endif  /*PSEUDO_PF*/

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
    if (f_notifyNewSDTOAvailableCallback != NULL)
    {
        (*f_notifyNewSDTOAvailableCallback)(SDT, INVALID_XCONNECTION);
    }
/*END_IRIS_DATA_SER_DISCOVERY */

}

#ifdef ENABLE_DATA_SERVICE
/*******************************************************************************
*
*  Function Name :  InitDataServiceRequest
*  Description   :  Initialises data service request related data structure
*
*  Parameters    :  None
*  Changes       :  None.
*  Returns       :  None.
*
******************************************************************************/
static void InitDataServiceRequest(void)
{
    UBYTE indx = 0;

    for(indx = 0; indx<MAX_DATA_SERVICE_REQUEST; indx++)
    {
        f_data_service_request[indx].service_id   = INVALID_SERVICE_ID;
        f_data_service_request[indx].enable_status = FALSE;
        f_data_service_request[indx].service_type = INVALID_SERVICE_TYPE;
        f_data_service_request[indx].subtable_handle.id = 0;
        f_data_service_request[indx].subtable_handle.sub_table     = NULL;
        f_data_service_request[indx].subtable_handle.FnSTAvailable = NULL;
        f_data_service_request[indx].valid_pmt_received = FALSE;
        f_data_service_request[indx].xconnection        = XCONNECTION_INVALID;
    }
}

/*******************************************************************************
*
*  Function Name :  GetFreeDataServiceReqSlot
*  Description   :  Get free data service request
*
*  Parameters    :  OUT : data_service_pmt_request : pointer to data service req struct
*  Changes       :  None.
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS GetFreeDataServiceReqSlot(DATA_SERVCE_PMT_REQUEST **data_service_pmt_request)
{
    UBYTE indx = 0;
    STATUS status = NOT_OK;

    *data_service_pmt_request = NULL;
    for(indx = 0; indx<MAX_DATA_SERVICE_REQUEST; indx++)
    {
        if(INVALID_SERVICE_TYPE == f_data_service_request[indx].service_type)
        {
            *data_service_pmt_request = &f_data_service_request[indx];
            status = OK;
        }
    }
    return status;
}

/*******************************************************************************
*
*  Function Name :  GetMatchedDataServiceRequest
*  Description   :  Get matched data service request
*
*  Parameters    :  IN  : service_type : service type
*                   OUT : data_service_pmt_request : pointer to data service req struct
*  Changes       :  None.
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS GetMatchedDataServiceRequest(UBYTE service_type, DATA_SERVCE_PMT_REQUEST **data_service_pmt_request)
{
    UBYTE indx = 0;
    STATUS status = NOT_OK;

    *data_service_pmt_request = NULL;
    for(indx = 0; indx<MAX_DATA_SERVICE_REQUEST; indx++)
    {
        if((service_type == f_data_service_request[indx].service_type) &&
           (TRUE == f_data_service_request[indx].enable_status))
        {
            *data_service_pmt_request = &f_data_service_request[indx];
            status = OK;
        }
    }
    return status;
}

/*******************************************************************************
*
*  Function Name :  IsDataServiceEnabled
*  Description   :  Check whether data service pmt is requested
*
*  Parameters    :  None
*  Changes       :  None.
*  Returns       :  BOOLEAN Enable flag
*
******************************************************************************/
static BOOLEAN IsDataServiceEnabled(void)
{
    UBYTE indx = 0;
    BOOLEAN enable_flag = FALSE;

    for(indx = 0; indx<MAX_DATA_SERVICE_REQUEST; indx++)
    {
        if(TRUE == f_data_service_request[indx].enable_status)
        {
            enable_flag = TRUE;
            break;
        }
    }
    return enable_flag;
}

/*******************************************************************************
*
*  Function Name :  IsThisDataServiceId
*  Description   :  Check whether given service id is data service id requested
*
*  Parameters    :  [IN] service_id
*  Changes       :  None.
*  Returns       :  BOOLEAN flag
*
******************************************************************************/
BOOLEAN IsThisDataServiceId(USHORT service_id)
{
    UBYTE indx = 0;
    BOOLEAN is_data_service_id = FALSE;

    for(indx = 0; indx<MAX_DATA_SERVICE_REQUEST; indx++)
    {
        if((TRUE == f_data_service_request[indx].enable_status) &&
           (service_id == f_data_service_request[indx].service_id))
        {
            is_data_service_id = TRUE;
            break;
        }
    }
    return is_data_service_id;
}

/*******************************************************************************
*
*  Function Name :  ProcessDataServiceEnable
*  Description   :  Data service enable/diable
*
*  Parameters    :  Enable Flag & Service type
*  Changes       :  None.
*  Returns       :  None.
*
******************************************************************************/
void ProcessDataServiceEnable(void *payload)
{
    DBM_PL_DATA_SERVICE_ENABLE *pld = (DBM_PL_DATA_SERVICE_ENABLE*)payload;
    XCONNECTION common_xconn = GetCommonXconnectionNumber(); /* Tables needs to be scheduled in common xconn */
    DATA_SERVCE_PMT_REQUEST *data_service_pmt_request = NULL;
    XCONN_INFO *xconn_info = NULL;
    STATUS status = NOT_OK;
    XCONNTYPE conn_type = XCONNTYPE_INVALID;

    if (NULL != pld)
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "ProcessDataServiceEnable",
            "enable_flag = %d, service_type = %d",
            pld->enable_flag,
            pld->service_type));

        status = XCGetXconnType(common_xconn, &conn_type);

        if((OK == status) && (TRUE == pld->enable_flag))
        {
            /* Enable case */
            if((OK != GetMatchedDataServiceRequest(pld->service_type, &data_service_pmt_request)) && /* There is no duplicate request */
               (OK == GetFreeDataServiceReqSlot(&data_service_pmt_request))) /* Free slot is available */
            {
                data_service_pmt_request->enable_status = TRUE;
                data_service_pmt_request->service_type  = pld->service_type;

                /* Schedule tables only if common xconn is valid.
                 * If it invalid now, scheduling shall be taken cared from update common xconn
                 */
                if(XCONNECTION_INVALID != common_xconn)
                {
                    if(conn_type == XCONNTYPE_NULL_CONSUMER)
                    {
                        /* For null xconn, PAT and SDTA/SDT scheduling is done only for data service PMT request,
                         * hence data service Scheduling PAT & SDTA descheduling needs to done here
                         */
                        xconn_info = GetDbmConnInfoByXconnection(common_xconn);
                        if(NULL != xconn_info)
                        {
                            /* For live/record xconn, PAT and SDTA/SDT scheduling is taken care by common xconn flow,
                             * hence for null consumer scheduling needs to done here
                             */
                            (*table_pat.class->NewTransportStream)(&table_pat, &xconn_info->tsref, common_xconn);
                            (*table_pmt.class->NewTransportStream)((TABLE *)(void *)&table_pmt, &xconn_info->tsref, common_xconn);
                        }
                    }

                    /* Schedule the Tables required for Data service PMT collection */
                    status = ScheduleDataServiceTables(common_xconn, data_service_pmt_request);
                    if(OK != status)
                    {
                        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "ProcessDataServiceEnable",
                            "ScheduleDataServiceTables is failed"));
                    }

                }
            }
            else
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ProcessDataServiceEnable",
                    "No free data service request slot/this is duplicate request, hence request failed"));
            }
        }
        else if(OK == status)
        {
            /* Disable case */
            if(OK == GetMatchedDataServiceRequest(pld->service_type, &data_service_pmt_request))
            {
                /* It is expected to get the service type used
                 * to enable data service PMT collection while disabling the same
                 */

                /* Dechedule tables only if common xconn is valid.
                 * If it invalid now, descheduling might have happened already
                 */
                if(XCONNECTION_INVALID != common_xconn)
                {
                    if(conn_type == XCONNTYPE_NULL_CONSUMER)
                    {
                        /* Since PAT is already scheduled for NULL consumer for data service purpose,
                         * this needs to be descheduled
                         */
                        (*table_pat.class->DescheduleTable)((TABLE *)(void *)&table_pat, common_xconn);
                    }

                    /* Dechedule the Tables scheduled for Data service PMT collection */
                    DeScheduleDataServiceTables(data_service_pmt_request);
                    data_service_pmt_request->xconnection = XCONNECTION_INVALID;
                }

                data_service_pmt_request->enable_status = FALSE;
                data_service_pmt_request->service_type  = INVALID_SERVICE_TYPE;
            }
            else
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ProcessDataServiceEnable",
                    "No matched request, hence diable request is failed"));
            }
        }
        else
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ProcessDataServiceEnable",
                "XCGetXconnType failed"));
        }
    }
}

/*******************************************************************************
*
*  Function Name :  CreateDummyPmt
*  Description   :  create dummy PMT
*
*  Parameters    :  xconn, service id
*  Changes       :  None.
*  Returns       :  None.
*
******************************************************************************/
static STATUS CreateDummyPmt(XCONNECTION xconnection, USHORT service_id)
{
    UBYTE pmt_version_number = 0x1F;
    USHORT pcr_pid = 0x1FFF;
    USHORT program_info_length = 0x0;
    USHORT indx = 0;

    DBM_PL_ADD_SUPPLEMENTARY_SECTION pld = {0};
    UBYTE *section_data = NULL;
    USHORT section_length = 0;
    STATUS status = NOT_OK;

    section_length = LEN_SEC_START + PMT_BASIC_SEC_LENGTH + LEN_CRC;

    if(GetSupplementarySectionBuffer(section_length,
                            &section_data,
                            &pld.section) == OK)
    {
        /* table id & section length */
        section_data[indx++] = TID_PMT;
        section_data[indx++] = SI_UPPER_NIBBLE_MASK |
                            (MSB_ONLY(section_length) &
                             SI_LOWER_NIBBLE_MASK);
        section_data[indx++] = LSB_ONLY(section_length);
        /* service id */
        section_data[indx++] = MSB_ONLY(service_id);
        section_data[indx++] = LSB_ONLY(service_id);
        /* reserved & version number & current_next indicator */
        section_data[indx++] = (UBYTE)(0xC0 | pmt_version_number << 1 | 0x01);
        /* section number */
        section_data[indx++] = 0;
        /* last section number */
        section_data[indx++] = 0;
        /* reserved bits & pcr pid */
        section_data[indx++] = MSB_ONLY(pcr_pid);
        section_data[indx++] = LSB_ONLY(pcr_pid);
        /* reserved bits & program_info_length */
        section_data[indx++] = MSB_ONLY(program_info_length);
        section_data[indx++] = LSB_ONLY(program_info_length);

        /* CRC - this is not checked */
        section_data[indx++] = 0;
        section_data[indx++] = 0;
        section_data[indx++] = 0;
        section_data[indx++] = 0;

        pld.xconnection = xconnection;

        OSQEasyPost(&pld,
                    sizeof(pld),
                    DBM_EV_QUEUE,
                    OSGetTaskID(),
                    DBM_TASK,
                    DBM_EV_ADD_SUPPLEMENTARY_SECTION);

        status = OK;
    }

    return (status);
}


/*******************************************************************************
*
*  Function Name :  ProcessDataServicePmt
*  Description   :  Call back function for Data service PMT request
*                   After checking validity of the request, notify to MHC
*
*  Parameters    :  [IN] : service_pmt_handle
*  Changes       :  None.
*  Returns       :  None.
*
******************************************************************************/
static void ProcessDataServicePmt(HANDLE service_pmt_handle)
{
    STATUS status = NOT_OK;
    UBYTE indx = 0;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "ProcessDataServicePmt",
        "enter"));

    for(indx = 0; indx<MAX_DATA_SERVICE_REQUEST; indx++)
    {
        if((TRUE == f_data_service_request[indx].enable_status) &&
           ((unsigned int)service_pmt_handle == f_data_service_request[indx].subtable_handle.id))
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ProcessDataServicePmt",
                "invoked for right request for service id %d",f_data_service_request[indx].service_id));

            if(SUB_TABLE_AVAILABLE == ((unsigned int)service_pmt_handle & SUB_TABLE_AVAILABLE))
            {
                status = DataServicePmtReceived(GetCommonXconnectionNumber(), f_data_service_request[indx].service_id);
                if(OK != status)
                {
                    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "ProcessDataServicePmt",
                        "DataServicePmtReceived is failed"));
                }
                else if(!(STATUS_SET((f_data_service_request[indx].subtable_handle.sub_table)->status, ST_SUPPLEMENTARY)))
                {
                    f_data_service_request[indx].valid_pmt_received = TRUE;
                }
            }
            else
            {
                if(TRUE == f_data_service_request[indx].valid_pmt_received)
                {
                    status = CreateDummyPmt(GetCommonXconnectionNumber(), f_data_service_request[indx].service_id);
                    if(OK != status)
                    {
                        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "ProcessDataServicePmt",
                            "CreateDummyPmt is failed"));
                    }
                    f_data_service_request[indx].valid_pmt_received = FALSE;
                }

                /* Rescheduling is taken care in SubTableCompletePMT */
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ProcessDataServicePmt",
                    "PMT subtable not available"));
            }
        }
    }
}

/*******************************************************************************
*
*  Function Name :  ScheduleDataServiceTables
*  Description   :  For live/record xconn, schedule PMT.
*                   For null xcon, schedule PAT, PMT and SDT
*
*  Parameters    :  [IN] : xconn
*                :  [IN] : data_service_request : data service req
*  Changes       :  None.
*  Returns       :  STATUS.
*
******************************************************************************/
static STATUS ScheduleDataServiceTables(XCONNECTION xconnection, DATA_SERVCE_PMT_REQUEST *data_service_request)
{
    STATUS status = NOT_OK;
    SERVICE_REF service_ref;
    XCONN_INFO *xconn_info;

    /* Though it is expected that this will not be null, null check is added,
     * It is assumed that other validations are done from the caller
     */
    if(NULL != data_service_request)
    {
        xconn_info = GetDbmConnInfoByXconnection(xconnection);
        if (NULL != xconn_info)
        {
            memset(&service_ref,0,sizeof(service_ref));
            status = GetServiceRefFromSdtWithServiceType(
                xconnection,
                data_service_request->service_type,
                xconn_info->tsref.transport_stream_id,
                &service_ref);
            if(OK == status)
            {
                /* PMT scheduling needs to happen onlyif SDTA/SDT has service */
                data_service_request->service_id  = service_ref.service_id;

                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ScheduleDataServiceTables",
                    "service id %d is found",service_ref.service_id));

                data_service_request->subtable_handle.id               = 0x0;
                data_service_request->subtable_handle.sub_table        = NULL;
                data_service_request->subtable_handle.FnSTAvailable    = ProcessDataServicePmt;
                data_service_request->valid_pmt_received               = FALSE;
                /* Update the xconn */
                data_service_request->xconnection                      = xconnection;

                status = (*table_pmt.class->EnableService)((TABLE *)(void *)&table_pmt,
                    service_ref.service_id,
                    &data_service_request->subtable_handle,
                    xconnection);
                if(OK != status)
                {
                    data_service_request->subtable_handle.sub_table = NULL;
                    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "ScheduleDataServiceTables",
                        "Scheduling PMT is failed"));
                }
            }
            else
            {
                data_service_request->service_id = INVALID_SERVICE_ID;
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ScheduleDataServiceTables",
                    "Getting service id from SDTA/SDT is failed"));
            }
        }
        else
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ScheduleDataServiceTables",
                "GetDbmConnInfoByXconnection is returned null"));
        }
    }
    return status;
}


/*******************************************************************************
*
*  Function Name :  ScheduleAllDataServiceTables
*  Description   :  For live/record xconn, schedule PMT.
*                   For null xcon, schedule PAT, PMT and SDT
*
*  Parameters    :  [IN] : xconn
*                :  [IN] : service_type : If it is INVALID_SERVER_TYPE,
*                          request shall be considered for all enabled data service
*  Changes       :  None.
*  Returns       :  STATUS.
*
******************************************************************************/
static STATUS ScheduleAllDataServiceTables(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    UBYTE indx = 0;

    if(TRUE == IsDataServiceEnabled())
    {
        for(indx = 0; indx<MAX_DATA_SERVICE_REQUEST; indx++)
        {
            if((TRUE == f_data_service_request[indx].enable_status) && /* data service is enabled */
               (NULL == f_data_service_request[indx].subtable_handle.sub_table)) /* PMT is not yet scheduled */
            {
                status = ScheduleDataServiceTables(xconnection, &f_data_service_request[indx]);
                if(OK != status)
                {
                    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "ScheduleAllDataServiceTables",
                        "ScheduleDataServiceTables is failed"));
                }
            }
        }
    }
    else
    {
        /* Need not fail the request if data service is not enabled */
        status = OK;
    }
    return status;
}

/*******************************************************************************
*
*  Function Name :  DeScheduleDataServiceTables
*  Description   :  Schedule a data service table
*
*  Parameters    :  [IN] : data_service_request : details of data service req
*  Changes       :  None.
*  Returns       :  STATUS.
*
******************************************************************************/
static STATUS DeScheduleDataServiceTables(DATA_SERVCE_PMT_REQUEST *data_service_request)
{
    STATUS status = NOT_OK;

    /* Though it is expected that this will not be null, null check is added,
     * It is assumed that other validations are done from the caller
     */

    /* If pmt request is already done, subtable shall be non null */
    if(NULL != data_service_request)
    {
        status = (*table_pmt.class->DisableService)((TABLE *)(void *)&table_pmt,
            &data_service_request->subtable_handle);
        if(OK == status)
        {
            /* Only sub_table is reset here, other variable reset should be taken care by caller */
            data_service_request->subtable_handle.sub_table = NULL;
        }
        else
        {
            /* resetting subtable is done even if deschedule is failed */
            data_service_request->subtable_handle.sub_table = NULL;
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DeScheduleDataServiceTables",
                "Descheduling PMT is failed"));
        }
    }
    return status;
}

/*******************************************************************************
*
*  Function Name :  DeScheduleAllDataServiceTables
*  Description   :  For live/record xconn, deschedule PMT.
*                   For null xcon, deschedule PAT, PMT and SDT
*
*  Parameters    :  [IN] : xconn
*  Changes       :  None.
*  Returns       :  STATUS.
*
******************************************************************************/
STATUS DeScheduleAllDataServiceTables(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    XCONNTYPE conn_type = XCONNTYPE_INVALID;
    UBYTE indx = 0;

    if(TRUE == IsDataServiceEnabled())
    {
        status = XCGetXconnType(xconnection, &conn_type);
        if(NOT_OK != status)
        {
            if((conn_type == XCONNTYPE_LIVE_VIEWING) ||
               (conn_type == XCONNTYPE_SCHEDULED_RECORD) ||
               (conn_type == XCONNTYPE_NULL_CONSUMER))
            {
                /* Data service enable status is already checked */
                for(indx = 0; indx<MAX_DATA_SERVICE_REQUEST; indx++)
                {
                    /* If pmt request is already done, subtable shall be non null */
                    if((NULL != f_data_service_request[indx].subtable_handle.sub_table) &&
                       (xconnection == f_data_service_request[indx].xconnection))
                    {
                        /* SDTA/SDT scheduling is taken care by common xconn flow,
                         * hence data service PMT descheduling needs to done here
                         */
                        status = DeScheduleDataServiceTables(&f_data_service_request[indx]);
                        if(OK != status)
                        {
                            /* resetting subtable is done even if deschedule is failed */
                            f_data_service_request[indx].subtable_handle.sub_table = NULL;
                            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "DeScheduleAllDataServiceTables",
                                "DeScheduleDataServiceTables is failed"));
                        }
                        f_data_service_request[indx].xconnection = XCONNECTION_INVALID;
                    }
                }
            }
            else
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "DeScheduleAllDataServiceTables",
                    "common xconn %d is other than live/record/null",
                    xconnection));
            }
        }
    }
    else
    {
        /* Need not fail the request if data service is not enabled */
        status = OK;
    }
    return status;
}

#endif /* ENABLE_DATA_SERVICE */
/* CQ 877839 */
/*******************************************************************************
*
*  Function Name :  NewSdta
*  Description   :  Notify SVM arrival of SDTA
*
*
*  Parameters    :  TID_EXTENSIONS sdta_tid_extn
*
*  Changes       :  none
*  Returns       :  None.
*
******************************************************************************/

void NewSdta (TID_EXTENSIONS *sdta_tid_extn,XCONNECTION xconn)
{
/*CQ902622: This function is now modified to update the null ts id
 and network id and also to handle the volume compensation.
 The handling specific for volume composition is now moved to the handler*/
    SVM_PL_NEW_SDTA svm_pl_new_sdta;

#ifdef PSEUDO_PF
    EITPF_SCHEDULING_MODE  pf_scheduling_mode = ENABLE_EITPF_BASED_ON_SDT_FLAG;
#endif /* PSEUDO_PF */
    updateSDTtable(sdta_tid_extn);

    PostNewSdtEvToApp(sdta_tid_extn, TRUE);
/* CQ1278957 */
#ifdef PSEUDO_PF
    pf_scheduling_mode = GetEitPFSchedulingMode();
    if(ENABLE_EITPF_SCHEDULING_ALWAYS != pf_scheduling_mode)
    {
        /* If PSEUDO_PF is enabled then process the SDT for EITPF */
        ProcessNewSDTForEITPF(sdta_tid_extn);
    }
#endif /* PSEUDO_PF */

    svm_pl_new_sdta.transport.transport_stream_id = sdta_tid_extn->table_id_extension_1;
    svm_pl_new_sdta.transport.original_network_id =  sdta_tid_extn->table_id_extension_2;
    svm_pl_new_sdta.xconn = xconn;

    (void)OSQEasyPostDlyLoop(&svm_pl_new_sdta,
                    sizeof(SVM_PL_NEW_SDTA),
                    SVM_EV_QUEUE,
                    DBM_TASK,
                    SVM_TASK,
                    SVM_EV_NEW_SDTA,
                    DBM_WAIT_TICKS,
                    DBM_FOREVER);
#ifdef ENABLE_DATA_SERVICE
    /* Data service PMT needs to be collected in common xconn only. */
    if(xconn == GetCommonXconnectionNumber())
    {
        (void)ScheduleAllDataServiceTables(xconn);
    }
#endif /* ENABLE_DATA_SERVICE */

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
    if (f_notifyNewSDTAAvailableCallback != NULL)
    {
        (*f_notifyNewSDTAAvailableCallback)(SDTA, INVALID_XCONNECTION);
    }
/*END_IRIS_DATA_SER_DISCOVERY*/

}

/*******************************************************************************
*
*  Function Name :  NewEitPf
*  Description   :  Notify application the arrival of a new
*                   EIT-PF table.
*
*  Parameters    :  TID_EXTENSIONS *eit_pf
*                   XCONNECTION xconnection
*  Changes       :  None.
*  Returns       :  None.
*
******************************************************************************/
void NewEitPf(TID_EXTENSIONS *eit_pf, XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    XCONNTYPE xconn_type;

    status = XCGetXconnType(xconnection, &xconn_type);

    /* Notify application if the current xconnection is live - either Home TP Live/ Thirdparty Live */
    if ((status == OK) && ((XCONNTYPE_LIVE_VIEWING == xconn_type) || (XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE == xconn_type)))
    {
        PL_NEW_EIT_PF_SUB_TABLE new_eit_pf;

        new_eit_pf.service.service_id = eit_pf->table_id_extension_1;
        new_eit_pf.service.transport_stream_id = eit_pf->table_id_extension_2;
        new_eit_pf.service.original_network_id = eit_pf->table_id_extension_3;

        OSQEasyPostDlyLoop(&new_eit_pf,
            sizeof(PL_NEW_EIT_PF_SUB_TABLE),
            APP_EV_QUEUE,
            DBM_TASK,
            APP_TASK,
            EV_NEW_EIT_PF_SUB_TABLE,
            DBM_API_WAIT_TICKS,
            DBM_API_TRY_TIMES);
#ifdef ENABLE_EMD_SUPPORT
        DB_PostEvent(DP_API_DATA_TYPE_SERVICE, EV_NEW_EIT_PF_SUB_TABLE,
                   (void *)&new_eit_pf, sizeof(PL_NEW_EIT_PF_SUB_TABLE));
#endif
    }
}


/*******************************************************************************
*
*  Function Name :  NewEitRef
*  Description   :  Notify the application the arrival of a new EIT-REF.
*
*  Parameters    :  TID_EXTENSIONS *eit_ref
*  Changes       :  None.
*  Returns       :  None.
*
******************************************************************************/
void NewEitRef(TID_EXTENSIONS *eit_ref)
{
  PL_NEW_EIT_REF_SUB_TABLE new_eit_ref;

  new_eit_ref.service.service_id = eit_ref->table_id_extension_1;
  new_eit_ref.service.transport_stream_id = eit_ref->table_id_extension_2;
  new_eit_ref.service.original_network_id = eit_ref->table_id_extension_3;

  /* CQ 1268598 */
  OSQEasyPostDlyLoop(&new_eit_ref,
                     sizeof(PL_NEW_EIT_REF_SUB_TABLE),
                     GetDestinationAppQueue(),
                     DBM_TASK,
                     DESTINATION_TASK,
                     EV_NEW_EIT_REF_SUB_TABLE,
                     DBM_API_WAIT_TICKS,
                     DBM_API_TRY_TIMES);
#ifdef ENABLE_EMD_SUPPORT
  DB_PostEvent(DP_API_DATA_TYPE_SERVICE, EV_NEW_EIT_REF_SUB_TABLE,
               (void *)&new_eit_ref, sizeof(PL_NEW_EIT_REF_SUB_TABLE));
#endif
}


#ifndef CORE_DISABLE_DVBSI
/*******************************************************************************
*
*  Function Name :  NewEitSc
*  Description   :  Notify the application the arrival of a new EIT-SCH
*
*  Parameters    :  TID_EXTENSIONS *eit_sc, EIT_SCHED_DAYS days
*  Changes       :  None.
*  Returns       :  None.
*
******************************************************************************/
void NewEitSc(TID_EXTENSIONS *eit_sc, EIT_SCHED_DAYS days)
{
    PL_NEW_EIT_SCH_SUB_TABLE new_eit_sch;
#ifndef CORE_DISABLE_EITSC_NOTIFICATION_TO_SEMS
    DBM_PL_SEMS_NEW_EITSC_SUBTABLE sems_pld;
#endif
#ifdef PSEUDO_PF
    XCONN_INFO *p_xconn_info = NULL;
    USHORT i = 0;
#endif  /*PSEUDO_PF*/

    new_eit_sch.service.service_id = eit_sc->table_id_extension_1;

    /* EV_NEW_EIT_SCH_SUB_TABLE is posted by default. If a project does not need the
     * event to be posted to application, then unsubscribe_eit_sched_notifications
     * of core config param has be set to TRUE */
    if ((UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_NONE) ==
        (core_config_params.unsubscribe_table_acq_notification_mask &
         UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_EITSC))
    {

        new_eit_sch.service.transport_stream_id = eit_sc->table_id_extension_2;
        new_eit_sch.service.original_network_id = eit_sc->table_id_extension_3;
        new_eit_sch.days = days;

        /* CQ 1268598 */
        /* send subtable complete event to the APP */
        OSQEasyPostDlyLoop(&new_eit_sch,
                         sizeof(PL_NEW_EIT_SCH_SUB_TABLE),
                         GetDestinationAppQueue(),
                         DBM_TASK,
                         DESTINATION_TASK,
                         EV_NEW_EIT_SCH_SUB_TABLE,
                         DBM_API_WAIT_TICKS,
                         DBM_API_TRY_TIMES);
#ifdef ENABLE_EMD_SUPPORT
        DB_PostEvent(DP_API_DATA_TYPE_SERVICE, EV_NEW_EIT_SCH_SUB_TABLE,
                   (void *)&new_eit_sch, sizeof(PL_NEW_EIT_SCH_SUB_TABLE));
#endif
    }

#ifndef CORE_DISABLE_EITSC_NOTIFICATION_TO_SEMS
    /* send subtable comnplete event to SEMS */
    sems_pld.tid_extensions.table_id_extension_1 = eit_sc->table_id_extension_1;
    sems_pld.tid_extensions.table_id_extension_2 = eit_sc->table_id_extension_2;
    sems_pld.tid_extensions.table_id_extension_3 = eit_sc->table_id_extension_3;

    OSQEasyPostDlyLoop(&sems_pld,
                     sizeof(DBM_PL_SEMS_NEW_EITSC_SUBTABLE),
                     DBM_EV_QUEUE,
                     DBM_TASK,
                     DBM_TASK,
                     DBM_EV_SEMS_NEW_EITSC_SUBTABLE,
                     DBM_WAIT_TICKS,
                     DBM_TRY_TIMES);
#endif

#ifdef PSEUDO_PF
/* this check is done so that Pseudo PF needs to be created once only onstead of twice for
the service as it pop up the PF banner twice at regular intervals */
    if(days == DAYS_0_3)
    {
        do
        {
            p_xconn_info = GetDbmConnByTsRef(eit_sc->table_id_extension_3, eit_sc->table_id_extension_2, &i);

            if (p_xconn_info != NULL)
            {
                /* are we generating a pseudo EIT PF from EIT SC ? */
                if ((p_xconn_info->service_id == new_eit_sch.service.service_id) &&
                    (p_xconn_info->eit_pf_available == FALSE))
                {
                    EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewEitSc", "update EIT PF %u", new_eit_sch.service.service_id));
                    CreatePseudoEitPfFromSchedule(p_xconn_info);
                }
            }
        }while (p_xconn_info != NULL);
    }
#endif  /*PSEUDO_PF*/
}
#endif /* CORE_DISABLE_DVBSI */

/*******************************************************************************
*
*  Function Name :  NewBat
*  Description   :  Notify the application the arrival of a new BAT.
*
*  Parameters    :  USHORT bouquet_id
*  Changes       :  None.
*  Returns       :  None.
*
******************************************************************************/
void NewBat(USHORT bouquet_id, UBYTE version_number)
{
    PL_NEW_BAT_SUB_TABLE new_bat;
    SVM_PL_NEW_BAT pl_new_bat;
    DLD_PL_NEW_BAT dld_pl_new_bat;

    CORE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NewBat", "Called bouquet_id[%d]", bouquet_id));
    updateBATtable(bouquet_id);
/* ULive01481504 */
#ifdef ENABLE_CONFIG_DOC_SUPPORT
    RemoveOIGSiServiceListTimer();
#endif

    new_bat.bouquet_id = bouquet_id;
    new_bat.version_number = version_number;
    PERF_DBG(("\n>%ld:PERF_DBG>  NewBat bouquet_id=0X%x version_number=%d\n",OSTimeGet(),bouquet_id, version_number));
#ifdef BOOTUP_PROFILING_ENABLED
    Debug_UpdateBootupTime("NewBat","CORE");
    BOOTUP_DBG((INS_FILE_LINE,"NewBat","NewBat Update\n"));
#endif

    (void)TableUpdatedTime(BAT);
    (void)OSQEasyPostDlyLoop(&new_bat,
                    sizeof(PL_NEW_BAT_SUB_TABLE),
                    GetDestinationAppQueue(),  /* CQ 1268598 */
                    DBM_TASK,
                    DESTINATION_TASK,
                    EV_NEW_BAT_SUB_TABLE,
                    DBM_API_WAIT_TICKS,
                    DBM_API_TRY_TIMES);
#ifdef ENABLE_EMD_SUPPORT
    DB_PostEvent(DP_API_DATA_TYPE_SERVICE, EV_NEW_BAT_SUB_TABLE,
                    (void *)&new_bat, sizeof(PL_NEW_BAT_SUB_TABLE));
#endif /* ENABLE_EMD_SUPPORT */

    pl_new_bat.bouquet_id = bouquet_id;
    /*post event to svm*/
    (void)OSQEasyPostDlyLoop(&pl_new_bat,
                    sizeof(SVM_PL_NEW_BAT),
                    SVM_EV_QUEUE,
                    DBM_TASK,
                    SVM_TASK,
                    SVM_EV_NEW_BAT,
                    DBM_WAIT_TICKS,
                    DBM_FOREVER);
    if(dbm_step_scan_running == FALSE)
    {
            dld_pl_new_bat.bouquet_id = bouquet_id;
            (void)OSQEasyPostDlyLoop(&dld_pl_new_bat,
                            sizeof(DLD_PL_NEW_BAT),
                            DLD_EV_QUEUE,
                            DBM_TASK,
                            DLD_TASK,
                            DLD_EV_NEW_BAT,
                            DBM_WAIT_TICKS,
                            DBM_FOREVER);
    }
}
#ifdef TIME_DATE_FROM_TOT
void NewTdtFromTot(ULONG current_time,USHORT date)
{
    NDS_TIME                nds_time;
    PL_NEW_TDT_SUB_TABLE    new_tdt;
    nds_time.mutc = current_time;
    nds_time.mjd = date;
    new_tdt.nds_time = nds_time;
#if ENABLE_TEVEL_SENSOR
    static BOOLEAN post_tdt_to_mwc = FALSE;
#endif /* ENABLE_TEVEL_SENSOR */
#ifdef SKEVT_B_SCHEDULE
    static BOOLEAN post_tdt_to_asp = FALSE;
#endif
    TableUpdatedTime(TDT);

    OSQEasyPostDlyLoop(&new_tdt,
                     sizeof(PL_NEW_TDT_SUB_TABLE),
                     APP_EV_QUEUE,
                     DBM_TASK,
                     APP_TASK,
                     EV_NEW_TDT_SUB_TABLE,
                     DBM_API_WAIT_TICKS,
                     DBM_API_TRY_TIMES);
#ifdef SKEVT_B_SCHEDULE
        if (post_tdt_to_asp == FALSE)
        {
            ASP_PostEvent(ASP_EV_TDT_ACQ_COMPLETE, (void *)&new_tdt,
                                       sizeof(PL_NEW_TDT_SUB_TABLE));
            post_tdt_to_asp = TRUE;
        }
#endif /*SKEVT_B_SCHEDULE*/
#ifdef ENABLE_TEVEL_SENSOR
        if (post_tdt_to_mwc == FALSE)
        {
            (void)OSQEasyPost(NULL,
                        0,
                        MW_CLIENT_EV_QUEUE,
                        OSGetTaskID(),
                        MW_CLIENT_TASK,
                        MW_CLIENT_EV_TDT_ARRIVED);

            post_tdt_to_mwc = TRUE;
        }
#endif /* ENABLE_TEVEL_SENSOR */
}
#endif

/*******************************************************************************
*
*  Function Name :  NewTdt
*  Description   :  Notify RTC and the APP task the arrival of a new TDT. It also notifies
*                   PSC the arrival of the first TDT.
*
*  Parameters    :  void
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
void NewTdt(void)
{
    ULONG                   current_time;
    ULONG                   sys_ticks;
    USHORT                  date;
    NDS_TIME                nds_time;
    PL_NEW_TDT_SUB_TABLE    new_tdt;
    static ULONG            tdt_time = 0;
    static ULONG            tdt_ticks = 0;
    STATUS status = OK;
#if ENABLE_TEVEL_SENSOR
    static BOOLEAN post_tdt_to_mwc = FALSE;
#endif /* ENABLE_TEVEL_SENSOR */

#ifdef SKEVT_B_SCHEDULE
    static BOOLEAN post_tdt_to_asp = FALSE;
#endif
#ifndef TIME_DATE_FROM_TOT
#ifdef SHIM_CONFIG_EIT_CANNING_SUPPORT
    status = GetSavedTimeForEITCanning(&current_time, &date);
    if(status != OK)
#endif
    {
        status = GetTimeDate(&current_time, &date);
    }

    if(status == OK)
    {

        /* ULive01290858 - To Reject Multiple TDTs received within one cycle time */
        sys_ticks = OSTimeGet();

        if( (current_time != tdt_time) || ((sys_ticks - tdt_ticks) > MINIMUM_TDT_UPDATE_THRESHOLD_PERIOD) )
        {
            SetNewRTCTime(date, current_time, RTC_SOURCE_TDT);

            tdt_time  = current_time;
            tdt_ticks = sys_ticks;
        }

        nds_time.mutc = current_time;
        nds_time.mjd = date;
        new_tdt.nds_time = nds_time;
        TableUpdatedTime(TDT);

        OSQEasyPostDlyLoop(&new_tdt,
                     sizeof(PL_NEW_TDT_SUB_TABLE),
                     APP_EV_QUEUE,
                     DBM_TASK,
                     APP_TASK,
                     EV_NEW_TDT_SUB_TABLE,
                     DBM_API_WAIT_TICKS,
                     DBM_API_TRY_TIMES);

#ifdef SKEVT_B_SCHEDULE
        if (post_tdt_to_asp == FALSE)
        {
            ASP_PostEvent(ASP_EV_TDT_ACQ_COMPLETE, (void *)&new_tdt,
                                       sizeof(PL_NEW_TDT_SUB_TABLE));
            post_tdt_to_asp = TRUE;
        }
#endif /*SKEVT_B_SCHEDULE*/

#ifdef ENABLE_TEVEL_SENSOR
        if (post_tdt_to_mwc == FALSE)
        {
            (void)OSQEasyPost(NULL,
                        0,
                        MW_CLIENT_EV_QUEUE,
                        OSGetTaskID(),
                        MW_CLIENT_TASK,
                        MW_CLIENT_EV_TDT_ARRIVED);

            post_tdt_to_mwc = TRUE;
        }
#endif /* ENABLE_TEVEL_SENSOR */
    }
#endif
}

/*******************************************************************************
*
*  Function Name    :   NewTot
*  Description      :   Notify APP task the arrival of a new TOT.
*  Parameters       :   country code, region, offset
*  Returns          :   None
*
******************************************************************************/
void NewTot(COUNTRY_CODE country, UBYTE region, LONG seconds_offset)
{
    PL_NEW_TOT_SUB_TABLE new_tot;
#if ENABLE_TEVEL_SENSOR
    static BOOLEAN post_tot_to_mwc = FALSE;
#endif

    new_tot.country = country;
    new_tot.region = region;
    new_tot.offset = seconds_offset;

    OSQEasyPostDlyLoop(&new_tot,
                     sizeof(PL_NEW_TOT_SUB_TABLE),
                     APP_EV_QUEUE,
                     DBM_TASK,
                     APP_TASK,
                     EV_NEW_TOT_SUB_TABLE,
                     DBM_API_WAIT_TICKS,
                     DBM_API_TRY_TIMES);

#if defined (FEATURE_OPEN_APP_SUPPORT) && defined (ENABLE_EMD_SUPPORT)
    DB_PostEvent(DP_API_DATA_TYPE_SERVICE, EV_NEW_TOT_SUB_TABLE,
                    (void *)&new_tot, sizeof(PL_NEW_TOT_SUB_TABLE));
#endif /* FEATURE_OPEN_APP_SUPPORT && ENABLE_EMD_SUPPORT */

#ifdef ENABLE_TEVEL_SENSOR
    if (post_tot_to_mwc == FALSE)
    {
        (void)OSQEasyPost(NULL,
                    0,
                    MW_CLIENT_EV_QUEUE,
                    OSGetTaskID(),
                    MW_CLIENT_TASK,
                    MW_CLIENT_EV_TOT_ARRIVED);

        post_tot_to_mwc = TRUE;
    }
#endif
}
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
/*******************************************************************************
*
*  Function Name    :   NewTotReceivedForClient
*  Description      :   Notify APP task the arrival of a new TOT from Gateway.
*  Parameters       :   country code, region, offset
*  Returns          :   None
*
******************************************************************************/
void NewTotReceivedForClient(void *payload)
{
    PL_NEW_TOT_SUB_TABLE new_tot;
    DBM_PL_IPC_TOT_UPDATE *pld = (DBM_PL_IPC_TOT_UPDATE*)payload;
    new_tot.country = pld->country;
    new_tot.region = pld->region;
    new_tot.offset = pld->tot_offset;

    OSQEasyPostDlyLoop(&new_tot,
                     sizeof(PL_NEW_TOT_SUB_TABLE),
                     APP_EV_QUEUE,
                     DBM_TASK,
                     APP_TASK,
                     EV_NEW_TOT_SUB_TABLE,
                     DBM_API_WAIT_TICKS,
                     DBM_API_TRY_TIMES);

#if defined (FEATURE_OPEN_APP_SUPPORT) && defined (ENABLE_EMD_SUPPORT)
    DB_PostEvent(DP_API_DATA_TYPE_SERVICE, EV_NEW_TOT_SUB_TABLE,
                    (void *)&new_tot, sizeof(PL_NEW_TOT_SUB_TABLE));
#endif /* FEATURE_OPEN_APP_SUPPORT && ENABLE_EMD_SUPPORT */

}
#endif
#ifdef DSMCC_USED
/*******************************************************************************
*
*  Function Name :  NewDsmcc
*  Description   :  Notify DSMCC the arrival of a new DSMCC subtable.
*
*  Parameters    :  USHORT es_pid
*                   UBYTE dsmcc_msg_type
*                   USHORT identity
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
void NewDsmcc(USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity)
{
  DSM_PL_NEW_DSMCC_MSG new_dsmcc;

  new_dsmcc.es_pid = es_pid;
  new_dsmcc.dsmcc_msg_type = dsmcc_msg_type;
  new_dsmcc.identity = identity;

  OSQEasyPostDlyLoop(&new_dsmcc,
                     sizeof(DSM_PL_NEW_DSMCC_MSG),
                     DSM_EV_QUEUE,
                     DBM_TASK,
                     APP_TASK,
                     DSM_EV_NEW_DSMCC_MSG,
                     DBM_WAIT_TICKS,
                     DBM_TRY_TIMES);
}


/*******************************************************************************
*
*  Function Name :  DsmccTimeout
*  Description   :  Info Dsmcc that time out expired on an acquisition
*
*  Parameters    :  USHORT es_pid
*                   UBYTE dsmcc_msg_type
*                   USHORT identity
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
void DsmccTimeout(USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity)
{
  DSM_PL_DSMCC_TIMEOUT_MSG dsmcc_timeout;

  dsmcc_timeout.es_pid = es_pid;
  dsmcc_timeout.dsmcc_msg_type = dsmcc_msg_type;
  dsmcc_timeout.identity = identity;

  OSQEasyPostDlyLoop(&dsmcc_timeout,
                     sizeof(DSM_PL_DSMCC_TIMEOUT_MSG),
                     DSM_EV_QUEUE,
                     DBM_TASK,
                     APP_TASK,
                     DSM_EV_DSMCC_TIMEOUT_MSG,
                     DBM_WAIT_TICKS,
                     DBM_TRY_TIMES);
}
#endif/*(DSMCC_USED)*/

#ifdef ENABLE_ATSC_SUPPORT
/*******************************************************************************
*
*  Function Name :  ActualTVCTTransportReference
*  Description   :  Update the TS reference of the xconnection given as
*                   parameter and notify the change to the Service Monitor.
*
*  Parameters    :  TRANSPORT_REF *transport_ref
*                   XCONNECTION xconnection
*  Changes       :  dbm_xconnections
*  Returns       :  None.
*
******************************************************************************/
void ActualTVCTTransportReference(TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
  SVM_PL_ACTUAL_TRANSPORT_REF_XT actual_ts_ref;
  TRANSPORT_REF *tsref = GetTsRef(xconnection);

  if(tsref != NULL)
  {
    actual_ts_ref.transport.original_network_id = transport_ref->original_network_id;
    actual_ts_ref.transport.transport_stream_id = transport_ref->transport_stream_id;
    actual_ts_ref.transport.valid = transport_ref->valid;
    actual_ts_ref.xconnection = xconnection;

    OSQEasyPostDlyLoop(&actual_ts_ref,
                       sizeof(SVM_PL_ACTUAL_TRANSPORT_REF_XT),
                       SVM_EV_QUEUE,
                       DBM_TASK,
                       SVM_TASK,
                       SVM_EV_NOTIFY_TVCT_RECEIVED,
                       DBM_WAIT_TICKS,
                       DBM_FOREVER);

    tsref->transport_stream_id = transport_ref->transport_stream_id;
    tsref->original_network_id = transport_ref->original_network_id;
    tsref->valid = transport_ref->valid;
  }
}
#endif

/*******************************************************************************
*
*  Function Name :  ActualTransportReference
*  Description   :  Update the TS reference of the xconnection given as
*                   parameter and notify the change to the Service Monitor.
*
*  Parameters    :  TRANSPORT_REF *transport_ref
*                   XCONNECTION xconnection
*  Changes       :  dbm_xconnections
*  Returns       :  None.
*
******************************************************************************/
void ActualTransportReference(TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
  SVM_PL_ACTUAL_TRANSPORT_REF_XT actual_ts_ref;
  TRANSPORT_REF *tsref = GetTsRef(xconnection);

  if(tsref != NULL)
  {
    actual_ts_ref.transport.original_network_id = transport_ref->original_network_id;
    actual_ts_ref.transport.transport_stream_id = transport_ref->transport_stream_id;
    actual_ts_ref.transport.valid = transport_ref->valid;
    actual_ts_ref.xconnection = xconnection;

    OSQEasyPostDlyLoop(&actual_ts_ref,
                       sizeof(SVM_PL_ACTUAL_TRANSPORT_REF_XT),
                       SVM_EV_QUEUE,
                       DBM_TASK,
                       SVM_TASK,
                       SVM_EV_ACTUAL_TRANSPORT_REF,
                       DBM_WAIT_TICKS,
                       DBM_FOREVER);

    tsref->transport_stream_id = transport_ref->transport_stream_id;
    tsref->original_network_id = transport_ref->original_network_id;
    tsref->valid = transport_ref->valid;
  }
}


/*******************************************************************************
*
*  Function Name :  CurrentTransportReference
*  Description   :  Provide the Transporf Stream Reference of the xconnection
*                   given as parameter.
*                   Returns a boolean indicating if TS is valid.
*
*  Parameters    :  TRANSPORT_REF *transport_reference
*                   XCONNECTION xconnection
*  Changes       :  None.
*  Returns       :  BOOLEAN
*
******************************************************************************/
BOOLEAN CurrentTransportReference(TRANSPORT_REF *transport_reference, XCONNECTION xconnection)
{
  TRANSPORT_REF *tsref = GetTsRef(xconnection);

  if(tsref != NULL)
  {
    transport_reference->transport_stream_id = tsref->transport_stream_id;
    transport_reference->original_network_id = tsref->original_network_id;
    transport_reference->valid = tsref->valid;

    return(tsref->valid);
  }
  return(FALSE);
}


/*******************************************************************************
*
*  Function Name :  InitialiseSdtOthers
*  Description   :  Function called from SDT internal methods to send a
*                   message to the DBM to Enable SDT others.
*
*  Parameters    :  None.
*  Changes       :  None.
*  Returns       :  None.
*
******************************************************************************/
void InitialiseSdtOthers(void)
{
  OSQEasyPostDlyLoop(NULL,
                     0,
                     DBM_EV_QUEUE,
                     DBM_TASK,
                     DBM_TASK,
                     DBM_EV_ENABLE_SDT_OTHER,
                     DBM_WAIT_TICKS,
                     DBM_TRY_TIMES);
}

#ifdef EITSC_FAST_LOAD
/*******************************************************************************
*
*  Function Name :  ProcessEitscTimerExpiry
*  Description   :  Function to process the scheduling of eit sc table when the timer expires
*                   on channel change.
*
*  Parameters    :  XCONNECTION *payload
*  Changes       :  filter
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessEitscTimerExpiry(void *payload)
{
    STATUS status = ERROR;
    XCONNECTION xconn = GetCommonXconnectionNumber();
    EV_PL_TIMER_TIMEOUT *ptimer_pld = (EV_PL_TIMER_TIMEOUT *)payload;

    EIT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,
        "ProcessEITTimer","ptimer_pld->TimerId %d\n", ptimer_pld->TimerId));
    /* ULive01128770 */
    /* Make sure that fast_load_timer_id and the timer id from the payload should be same */
    if((ptimer_pld != NULL) && (INVALID_TIMER_ID != fast_load_timer_id) && (ptimer_pld->TimerId == fast_load_timer_id))
    {
        EIT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "ProcessEITTimer","Scheduling ETISC Tables\n"));
        (*table_eit_sc.class->ScheduleTable)((TABLE *)(void *)&table_eit_sc, xconn);
        status = OK;
        fast_load_timer_id = INVALID_TIMER_ID;/*ULive00859510*/
    }

    return status;

}

/* CQ877996 */
/* CQ 866998 */
/*******************************************************************************
*
*  Function Name : SetEITFastLoadTimer
*  Description   : This function clear the EIT timer if it is already created
*                  and set the EIT timer
*
*  Parameters    : void
*  Returns       : None.
*
******************************************************************************/
void SetEITFastLoadTimer(void)
{
    UBYTE taskId = OSGetTaskID();

    /* If the timer is set, clear the timer */
    if (fast_load_timer_id != INVALID_TIMER_ID)
    {
        (void)TimerClearTimerEx(taskId, fast_load_timer_id);
        EIT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "SetEITFastLoadTimer","Clearing timer %d\n",
            fast_load_timer_id));
        fast_load_timer_id = INVALID_TIMER_ID;
    }

    /*starting timer so as not to schedule Global tables too many times during fast channel zapping*/
    (void)TimerSetTimerEx(&fast_load_timer_id, EITSC_RESCHEDULE_TIME_DLY, DBM_EV_QUEUE, taskId, taskId, DBM_EV_TIMER_EIT);
    EIT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "SetEITFastLoadTimer","Setting timer %d\n",
        fast_load_timer_id));
}

/*******************************************************************************
*
*  Function Name : ResetEITFastLoadTimer
*  Description   : This function clear the EIT timer if it is already created
*
*  Parameters    : void
*  Returns       : None.
*
******************************************************************************/
void ResetEITFastLoadTimer(void)
{
    UBYTE taskId;

    EIT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "ResetEITFastLoadTimer","Resetting timer %d\n",
        fast_load_timer_id));
    /* If the timer is set, clear the timer */
    if (fast_load_timer_id != INVALID_TIMER_ID)
    {
        taskId = OSGetTaskID();
        (void)TimerClearTimerEx(taskId, fast_load_timer_id);
        fast_load_timer_id = INVALID_TIMER_ID;
    }

#ifdef EIT_PERIODIC_FAST_LOAD
    if (periodic_eit_fast_load_schedule_timer_id != INVALID_TIMER_ID)
    {
        (void)TimerClearTimerEx(taskId, periodic_eit_fast_load_schedule_timer_id);
        EIT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "ResetEITFastLoadTimer","Clearing timer %d\n", periodic_eit_fast_load_schedule_timer_id));
        periodic_eit_fast_load_schedule_timer_id = INVALID_TIMER_ID;
    }
#endif
}
#endif

/*******************************************************************************
*
*  Function Name :  ProcessSectionAcquired
*  Description   :  Function to process the arrival of a section from the
*                   drivers, notified by the message HDI_EV_SECTION_ACQUIRED_XT.
*
*  Parameters    :  HDI_PL_SECTION_ACQUIRED_XT *payload
*  Changes       :  filter
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessSectionAcquired(void *payload)
{
    STATUS status = ERROR;
    HDI_PL_SECTION_ACQUIRED_XT *pld = (HDI_PL_SECTION_ACQUIRED_XT *)payload;

    if(pld != NULL)
    {
        (*filter_control.method->SectionAcquired)(pld->request_tag,
                                      pld->event_qualifier,
                                      pld->section_buffer_id,
                                      pld->xconnection);
        status = OK;
    }

    return(status);
}


/*******************************************************************************
*
*  Function Name :  ProcessSectionVersionUnchanged
*  Description   :  Function to process the arrival of an unchanged section
*                   from the drivers, notified by the message
*                   HDI_EV_SECTION_VERSION_UNCHANGED_XT.
*
*  Parameters    :  HDI_PL_SECTION_VERSION_UNCHANGED_XT *payload
*  Changes       :  filter
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessSectionVersionUnchanged(void *payload)
{
    STATUS status = ERROR;
    HDI_PL_SECTION_VERSION_UNCHANGED_XT *pld = (HDI_PL_SECTION_VERSION_UNCHANGED_XT *)payload;

    if(pld != NULL)
    {
        (*filter_control.method->SectionVersionUnchanged)(pld->request_tag,
                                              pld->event_qualifier,
                                              pld->xconnection);
        status = OK;
    }

    return(status);
}


/*******************************************************************************
*
*  Function Name :  ProcessMemoryUnavailable
*  Description   :  Function called when the message HDI_PL_NO_SECTION_BUFFER_XT
*                   comes from the drivers. It notifies the DSMCC engine that
*                   section memory is full. It might be able to free some.
*                   It also calls the intenal method of filter_control to
*                   solve this situation.
*
*  Parameters    :  HDI_PL_NO_SECTION_BUFFER_XT *payload
*  Changes       :  filter
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessMemoryUnavailable(void *payload)
{
    STATUS status = ERROR;
    HDI_PL_NO_SECTION_BUFFER_XT *pld = (HDI_PL_NO_SECTION_BUFFER_XT *)payload;


#ifdef DSMCC_USED
    OSQEasyPost(NULL,
              0,
              DSM_EV_QUEUE,
              DBM_TASK,
              DSM_TASK,
              DSM_EV_LOW_SECTION_MEMORY);
#endif /* DSMCC_USED */

    if(pld != NULL)
    {
        (*filter_control.method->SectionMemoryUnavailable)(pld->request_tag,
                                               pld->event_qualifier,
                                               pld->xconnection);
        status = OK;
    }

    return(status);
}


/*******************************************************************************
*
*  Function Name :  ProcessAllocationTimeout
*  Description   :  Function to process the message DBM_PL_ALLOCATION_TIMEOUT
*                   sent by the WDT task if a table doesn't arrive on time.
*
*  Parameters    :  DBM_PL_ALLOCATION_TIMEOUT *payload
*  Changes       :  filter
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessAllocationTimeout(void *payload)
{
    STATUS status = ERROR;
    DBM_PL_ALLOCATION_TIMEOUT *pld = (DBM_PL_ALLOCATION_TIMEOUT *)payload;

    if(pld != NULL)
    {
        (*filter_control.method->AllocationTimeout)(pld->allocation_tag,
                                        pld->event_qualifier);
        status = OK;
    }

    return(status);
}

/*******************************************************************************
*
*  Function Name : GetDbmConnInfoByXconnection
*  Description      : Function to obtain the DBM xconn info of the given xconnection
*
*  Parameters    : XCONNECTION
*  Changes       : None.
*  Returns       : XCONN_INFO
*
******************************************************************************/
static XCONN_INFO *GetDbmConnInfoByXconnection(XCONNECTION xconn)
{
    ULONG indx = 0;
    XCONN_INFO *xconn_info = &dbm_xconnections.xconn_info[0];

    for (indx = 0; indx < MAX_OPEN_XCONNECTIONS; indx++)
    {
        if (xconn_info->xconnection == xconn)
        {
            break;
        }
        xconn_info++;
    }

    if (MAX_OPEN_XCONNECTIONS == indx)
    {
        xconn_info = NULL;
    }

    return xconn_info;
}


#ifdef CORE_CONFIG_TABLE_ARRAY
/*******************************************************************************
*
*  Function Name :  ProcessNewTransportStream
*  Description   :  Process the message DBM_EV_NEW_TRANSPORT_STREAM sent by
*                   the Service Monitor when a new Transpor stream is selected.
*                   It notifies to the filter module and to the tables this
*                   change.
*
*  Parameters    :  DBM_PL_NEW_TRANSPORT_STREAM *payload
*  Changes       :  dbm_xconnections, filter and tables
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessNewTransportStream(void *payload)
{
    STATUS status = ERROR;
    DBM_PL_NEW_TRANSPORT_STREAM *pld = (DBM_PL_NEW_TRANSPORT_STREAM *)payload;
    USHORT *table_required = NULL;
    USHORT table_size = 0;
    USHORT i = 0;

    if (NULL != pld)
    {
        /* Find the TRANSPORT_REF created when the X-Connection was created */
        SetTsRef(pld->xconnection, &(pld->transport));
#ifdef ENABLE_SATCR_SUPPORT
        SetTsDetectionState(pld->xconnection, DBM_TSDS_WAITING_FOR_TS_INFO);
#endif /* ENABLE_SATCR_SUPPORT */
            DescheduleTables(pld->deschedule_required, pld->xconnection);

        (*filter_control.method->NewTransportStreamStatus)(TS_TUNING, pld->xconnection);

        if (NULL != pld->table_param.table_array_ptr)
            {
                /* table_required will contain the list of tables used in tuning */
                table_required = pld->table_param.table_array_ptr;
                table_size = pld->table_param.table_array_size;

                for(i=0; i < table_size; i++ )
                {
                    /* call table.class->NewTransportStream for required tables only */
                (TransportStream[table_required[i]])(&(pld->transport), pld->xconnection);
                }

            status = OK;
        }
    }
    return status;
}

/*******************************************************************************
*
*  Function Name :  SetTsRef
*  Description   :  Sets the Transport Stream reference
*
*  Parameters     :  XCONNECTION xconnection, TRANSPORT_REF *transport_ref
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
static void SetTsRef(XCONNECTION xconnection, TRANSPORT_REF *transport_ref)
{
    TRANSPORT_REF *tsref = NULL;

    if((tsref = GetTsRef(xconnection)) != NULL)
    {
        *tsref = *transport_ref;
    }
}

#ifdef ENABLE_SATCR_SUPPORT
/*******************************************************************************
*
*  Function Name :  SetTsDetectionState
*  Description   :  This function will set the ts_detection_state in the dbm xconn
*                :  for use by the xconnection specified.
*
*  Parameters    :  XCONNECTION xconn
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
static void SetTsDetectionState(XCONNECTION xconnection, DBM_TS_DETECTION_STATE state)
{
    XCONN_INFO *xconn_info = NULL;

    if (TRUE == IsSwitchModeSATCR())
    {
        xconn_info = GetDbmConnInfoByXconnection(xconnection);
        if (NULL != xconn_info)
        {
            xconn_info->ts_detection_state = state;
        }
    }
}
#endif /* ENABLE_SATCR_SUPPORT */

/*******************************************************************************
*
*  Function Name :  DescheduleTables
*  Description   :  Deschedule Tables
*
*  Parameters    :  deschedule_table_flag, xconn
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
static void DescheduleTables(BOOLEAN deschedule_table_flag, XCONNECTION xconn)
{
    if(deschedule_table_flag)
    {
        DescheduleAllTables(xconn);
    }
}

#else /* CORE_CONFIG_TABLE_ARRAY */
/*******************************************************************************
*
*  Function Name :  ProcessNewTransportStream
*  Description   :  Process the message DBM_EV_NEW_TRANSPORT_STREAM sent by
*                   the Service Monitor when a new Transpor stream is selected.
*                   It notifies to the filter module and to the tables this
*                   change.
*
*  Parameters    :  DBM_PL_NEW_TRANSPORT_STREAM *payload
*  Changes       :  dbm_xconnections, filter and tables
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessNewTransportStream(void *payload)
{
    STATUS status = ERROR;
    DBM_PL_NEW_TRANSPORT_STREAM *pld = (DBM_PL_NEW_TRANSPORT_STREAM *)payload;
    XCONNTYPE xconn_type; /* CQ687065 */
    XCONN_INFO *xconn_info = NULL;

    if (NULL != pld)
    {
        xconn_info = GetDbmConnInfoByXconnection(pld->xconnection);

        if(NULL != xconn_info)
        {
            status = OK;
            /* SET CURRENT TRANSPORT REFERENCE */
            xconn_info->tsref.transport_stream_id = pld->transport.transport_stream_id;
            xconn_info->tsref.original_network_id = pld->transport.original_network_id;
            xconn_info->tsref.valid = pld->transport.valid;

            if(!(xconn_info->tsref.valid))
            {
                /* CQ775396: A/V Loss in Home TS observed on Step Scan  */
                /* Deschedule all subtables before moving to the new trasport stream */
                DescheduleAllTables(pld->xconnection);
            }
            else if(TRUE == EitscScan_IsRunning())
            {
                DescheduleAllTables(pld->xconnection);
            }

/* CQ 1280608 Update TS detection state as waiting for info since we are tuning to new TS in SATCR */
#ifdef ENABLE_SATCR_SUPPORT
            if (TRUE == IsSwitchModeSATCR())
            {
                xconn_info->ts_detection_state = DBM_TSDS_WAITING_FOR_TS_INFO;
            }
            else
            {
                xconn_info->ts_detection_state = DBM_TSDS_IDLE;
            }
#endif /* ENABLE_SATCR_SUPPORT */

            (*filter_control.method->NewTransportStreamStatus)(TS_TUNING, pld->xconnection);

            status = XCGetXconnType(pld->xconnection, &xconn_type);

            /* CQ687065: Do not schedule PAT,PMT tables for null consumer and tuning monitoring xconnection;
               as it is not required. If scheduled, PAT timeout would happen. This notification to
               application shows an error OSD for a moment on the screen before AV comes up on FTI.*/
            if ((status == OK) && (!((XCONNTYPE_NULL_CONSUMER == xconn_type) || (XCONNTYPE_TUNING_MONITORING == xconn_type))))
            {
                /* SEND EVENT TO TABLES */
                (*table_pat.class->NewTransportStream)(&table_pat, &pld->transport, pld->xconnection);
                (*table_pmt.class->NewTransportStream)((TABLE *)(void *)&table_pmt, &pld->transport, pld->xconnection);

#ifdef HBBTV_AIT_SUPPORT
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD no need to add AIT table */
                /* No need AIT table for SCD xconnection */
                if(XCONNTYPE_LDAI_SCD != xconn_type)
                {
                    (*table_ait.class->NewTransportStream)((TABLE *)(void *)&table_ait, &pld->transport, pld->xconnection);
                }
/*END_IRIS_DATA_FILTER_ON_SCD_XCONN*/
#endif /* HBBTV_AIT_SUPPORT */
            }

#ifdef ENABLE_DATA_SERVICE

            else if ((status == OK) &&
                    ((XCONNTYPE_NULL_CONSUMER == xconn_type) && (TRUE == IsDataServiceEnabled())))
            {
                /* If data service is enabled, we need to schedule PAT & PMT in null cons xconn */
                (*table_pat.class->NewTransportStream)(&table_pat, &pld->transport, pld->xconnection);
                (*table_pmt.class->NewTransportStream)((TABLE *)(void *)&table_pmt, &pld->transport, pld->xconnection);
            }
#endif /* ENABLE_DATA_SERVICE */

/* BEGIN_IRIS_DATA */
/* PURPOSE: For SCD riding on NULL xconn, need to enable PAT/PMT table collection */
#ifdef IRIS_DATA
            else if ((status == OK) &&
                    ((XCONNTYPE_NULL_CONSUMER == xconn_type) ))
            {
                /* If data service is enabled, we need to schedule PAT & PMT in null cons xconn */
                (*table_pat.class->NewTransportStream)(&table_pat, &pld->transport, pld->xconnection);
                (*table_pmt.class->NewTransportStream)((TABLE *)(void *)&table_pmt, &pld->transport, pld->xconnection);
            }
#endif
/*END_IRIS_DATA*/
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD apart from PAT/PMT table collection ignore other tables */
            if (XCONNTYPE_LDAI_SCD == xconn_type)
            {
                /* PAT and PMT is only needed for SCD xconnection, Ignore schedule any other tables */
            }
/*END_IRIS_DATA_FILTER_ON_SCD_XCONN*/
            else if ((TRUE == EitscScan_IsRunning()) &&
                (TRUE == pld->transport.valid))
            {
#ifndef CORE_DISABLE_DVBSI
                (*table_eit_sc.class->NewTransportStream)((TABLE *)(void *)&table_eit_sc, &pld->transport, pld->xconnection);
#endif /* CORE_DISABLE_DVBSI */
            }
            else
            {
                /* CQ768978: During stepscan we should schedule & collect only sdta.
                 * Suppose if we have requirement to collect other table also,
                 * then g_step_scan_tables_to_schedule should be configured from
                 * outside, for which ever project requires.
                 */
                if(TRUE == DBMAN_IsStepScanSearching())
                {
                    if(FALSE == pld->transport.valid)
                    {
                        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessNewTransportStream","g_step_scan_tables_to_schedule: 0x%X", g_step_scan_tables_to_schedule));
                        /* Schedule only the required tables */
                        /* CQ902200 - Do not schedule any table if the mask is none.*/
                        if(g_step_scan_tables_to_schedule & HOME_NETWORK_SCAN_SDTA)
                        {
                            (*table_sdta.class->NewTransportStream)((TABLE *)(void *)&table_sdta, &pld->transport, pld->xconnection);
                                    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessNewTransportStream","NewTransportStreamSDTA called X:%d", pld->xconnection));
                        }
                        if(g_step_scan_tables_to_schedule & HOME_NETWORK_SCAN_NIT)
                        {
                            (*table_nit.class->NewTransportStream)((TABLE *)(void *)&table_nit, &pld->transport, pld->xconnection);
                                    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessNewTransportStream","NewTransportStreamNIT called X:%d", pld->xconnection));
                        }
                        if(g_step_scan_tables_to_schedule & HOME_NETWORK_SCAN_BAT)
                        {
                            (*table_bat.class->NewTransportStream)((TABLE *)(void *)&table_bat, &pld->transport, pld->xconnection);
                                    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessNewTransportStream","NewTransportStreamBAT called X:%d", pld->xconnection));
                        }
#ifdef ENABLE_ATSC_SUPPORT
                        if(g_step_scan_tables_to_schedule & HOME_NETWORK_SCAN_TVCT)
                        {
                            (*table_tvct.class->NewTransportStream)((TABLE *)(void *)&table_tvct, &pld->transport, pld->xconnection);
                                    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessNewTransportStream","NewTransportStreamTVCT called X:%d", pld->xconnection));
                        }
#endif /* ENABLE_ATSC_SUPPORT */
                    }
                    else
                    {
                        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessNewTransportStream","SUSPICIOUS!!!STEPSCAN"));
                    }

                }
                else
                {
                    (*table_nit.class->NewTransportStream)((TABLE *)(void *)&table_nit, &pld->transport, pld->xconnection);
                    (*table_bat.class->NewTransportStream)((TABLE *)(void *)&table_bat, &pld->transport, pld->xconnection);
                    (*table_tdt.class->NewTransportStream)(&table_tdt, &pld->transport, pld->xconnection);
                    (*table_sdta.class->NewTransportStream)((TABLE *)(void *)&table_sdta, &pld->transport, pld->xconnection);
                    (*table_sdt.class->NewTransportStream)((TABLE *)(void *)&table_sdt, &pld->transport, pld->xconnection);
                    (*table_eit_pf.class->NewTransportStream)((TABLE *)(void *)&table_eit_pf, &pld->transport, pld->xconnection);
                    (*table_eit_ref.class->NewTransportStream)((TABLE *)(void *)&table_eit_ref, &pld->transport, pld->xconnection);
#ifdef VG_SESSION_SUPPORT
                    (*table_cat.class->NewTransportStream)((TABLE *)(void *)&table_cat, &pld->transport, pld->xconnection);
#endif

#ifdef OCT_USED
                    /* CQ764227 (CLONE of CQ665640)
                        OCT table need to be sheduled before EIT_SC table for each channel change.As EIT_SC table
                        is bigger in size compared to OCT table , aquisition of OCT will be blocked untill EIT_SC is
                    fully aquired.hence we are shceduling OCT table prior to EIT_SC table. */

                    (*oob_configuration_table.class->NewTransportStream)((TABLE *)(void *)&oob_configuration_table, &pld->transport, pld->xconnection);
#endif /* OCT_USED */
#ifndef CORE_DISABLE_DVBSI
                    (*table_eit_sc.class->NewTransportStream)((TABLE *)(void *)&table_eit_sc, &pld->transport, pld->xconnection);
#endif /* CORE_DISABLE_DVBSI */
                    (*table_tot.class->NewTransportStream)((TABLE *)(void *)&table_tot, &pld->transport, pld->xconnection);
                    (*table_pdt.class->NewTransportStream)((TABLE *)(void *)&table_pdt, &pld->transport, pld->xconnection);
                    (*table_cdt.class->NewTransportStream)((TABLE *)(void *)&table_cdt, &pld->transport, pld->xconnection);

#ifdef DSMCC_USED
                    (*table_dsmcc.class->NewTransportStream)((TABLE *)(void *)&table_dsmcc, &pld->transport, pld->xconnection);
#endif /* DSMCC_USED */

#ifdef NORTH_AMERICAN_CABLE
                    (*table_dea.class->NewTransportStream)(&table_dea, &pld->transport, pld->xconnection);
#endif /* NORTH_AMERICAN_CABLE */

#ifdef AZ_MODULE
                    (*language_module_table.class->NewTransportStream)((TABLE *)(void *)&language_module_table, &pld->transport, pld->xconnection);
                    (*service_module_table.class->NewTransportStream)((TABLE *)(void *)&service_module_table, &pld->transport, pld->xconnection);
                    (*event_module_table.class->NewTransportStream)((TABLE *)(void *)&event_module_table, &pld->transport, pld->xconnection);
#endif  /*AZ_MODULE*/

#ifdef PPV_MULTIOFFER_SUPPORT
                    (*table_moe.class->NewTransportStream)((TABLE *)(void *)&table_moe, &pld->transport, pld->xconnection);
                    (*table_moo.class->NewTransportStream)((TABLE *)(void *)&table_moo, &pld->transport, pld->xconnection);
                    (*table_moc.class->NewTransportStream)((TABLE *)(void *)&table_moc, &pld->transport, pld->xconnection);
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
                    (*table_eit_pfo.class->NewTransportStream)((TABLE *)(void *)&table_eit_pfo, &pld->transport, pld->xconnection);
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
#ifdef ENABLE_SECTION_FILTER_SUPPORT
                    (*table_apit.class->NewTransportStream)((TABLE *)&table_apit, &pld->transport, pld->xconnection);
#endif
                }
            }
            status = OK;
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessNewTransportStream","PAT_FATAL DBM_EV_NEW_TRANSPORT_STREAM X:%d NULL tsref", pld->xconnection));
        }
    }

    return(status);
}
#endif /* CORE_CONFIG_TABLE_ARRAY */

#ifdef ENABLE_NWFILE_PLAYBACK
/*ULive00994953 CLONE of 994914: Parental PIN is not requested on tuning to parental rated ABR service - No AV is also seen*/

/*******************************************************************************
*
*  Function Name :  ProcessNwfPlbkNewTransportStream
*  Description   :  Process the message DBM_EV_NWF_PLBK_NEW_TRANSPORT_STREAM sent by
*                   the Service Monitor when a new Transpor stream is selected.
*
*  Parameters    :  DBM_PL_NEW_TRANSPORT_STREAM *payload
*  Changes       :  dbm_xconnections
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessNwfPlbkNewTransportStream(void *payload)
{
    STATUS status = ERROR;
    DBM_PL_NEW_TRANSPORT_STREAM *pld = (DBM_PL_NEW_TRANSPORT_STREAM *)payload;
    TRANSPORT_REF *tsref = NULL;

    if (NULL != pld)
    {
        /* find the TRANSPORT_REF created when
        the X-Connection was reated */
        if (NULL != (tsref = GetTsRef(pld->xconnection)))
        {
            /* SET CURRENT TRANSPORT REFERENCE */
            tsref->transport_stream_id = pld->transport.transport_stream_id;
            tsref->original_network_id = pld->transport.original_network_id;
            tsref->valid = pld->transport.valid;
            status = OK;
        }
    }

    return(status);
}
#endif /*ENABLE_NWFILE_PLAYBACK*/

/*******************************************************************************
*
*  Function Name :    ProcessNewTsStatus
*  Description   :    Process the arrival of the message DBM_EV_NEW_TS_STATUS
*                    from the Service Monitor indicating a new status in
*                    a Transport Stream being received.
*
*  Parameters    :    DBM_PL_NEW_TS_STATUS *payload
*  Changes       :    filter
*  Returns       :    STATUS.
*
******************************************************************************/
static STATUS ProcessNewTsStatus(void *payload)
{
    STATUS status = ERROR;
    DBM_PL_NEW_TS_STATUS *pld = (DBM_PL_NEW_TS_STATUS *)payload;

    if(pld != NULL)
    {
        switch (pld->ts_status)
        {
            case TRANSPORT_STREAM_ACTIVE:

                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessNewTsStatus","CCA ProcessNewTsStatus_Active xcon %d", pld->xconnection));

                (*filter_control.method->NewTransportStreamStatus)(TS_ACTIVE, pld->xconnection);
                status = OK;
                break;

            case TRANSPORT_STREAM_INACTIVE:
                (*filter_control.method->NewTransportStreamStatus)(TS_INACTIVE, pld->xconnection);
                status = OK;
                break;

            case TRANSPORT_STREAM_TUNER_LOST:
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessNewTsStatus","CCA ProcessNewTsStatus_Tuner lost xcon %d", pld->xconnection));

                (*filter_control.method->NewTransportStreamStatus)(TS_TUNING, pld->xconnection);
                status = OK;
                break;

            default:
                break;
        }
    }

    return(status);
}


/*******************************************************************************
*
*  Function Name :  ProcessEnableEitService
*  Description   :  Process the message DBM_EV_ENABLE_EIT_SERVICE requesting
*                   the acquisition of a EIT-PF. This message can came from
*                   application (through apidbm) or PSC (through XTV triggers).
*                   From the PSC only can be requested the EIT-PF which can
*                   be extracted from every xconnection. The other EITs don't
*                   need xconnection number.
*
*  Parameters    :  DBM_PL_ENABLE_EIT_SERVICE *payload
*  Changes       :  table_eit_sch, table_eit_pf, table_eit_ref, scheduler...
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessEnableEitService(void *payload)
{
    STATUS status = ERROR;
    DBM_PL_ENABLE_EIT_SERVICE *pld = (DBM_PL_ENABLE_EIT_SERVICE *)payload;
    /* xconnection is given only to EIT-PF, the others are xconn independant */

    if(NULL != pld)
    {
        switch (pld->table)
        {
            case EIT_PF:
 /*NOTE: 1. If ENABLE_EITPF_OTHERS_SUPPORT is defined then EITPF will not be scheduled separately and
 *          will be collected via EITPFO table itself.
 *       2. If EITPFO_OPEN_FILTER_MONITORING is not defined PF updates will be slower as monitoring will
 *          be on normal priority */
                status = (*table_eit_pf.class->EnableService)((TABLE *)(void *)&table_eit_pf,
                                                    &pld->service_reference, pld->xconnection);
                break;
#ifndef CORE_DISABLE_DVBSI
            case EIT_SCHED:
                    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessEnableEitService",
                                    "SID:%d TSID:%d NID:%d\n",
                                    pld->service_reference.service_id,
                                    pld->service_reference.transport_stream_id,
                                    pld->service_reference.original_network_id));
/* CQ 1477442: MiniGuide feature */
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
                status = ((*table_eit_pfo.class->EnableService)((TABLE *)(void *)&table_eit_pfo,
                                        &pld->service_reference));
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
                    status = (*table_eit_sc.class->EnableService)((TABLE *)(void *)&table_eit_sc,
                                            &pld->service_reference);
                break;
#endif /* !CORE_DISABLE_DVBSI */
            case EIT_REF:
                status = (*table_eit_ref.class->EnableService)((TABLE *)(void *)&table_eit_ref,
                                                                    &pld->service_reference);
                break;
            default:
                break;
        }
    }
    return(status);
}
/*******************************************************************************
*
*  Function Name :  ProcessDisableEitService
*  Description   :  Process the message DBM_EV_DISABLE_EIT_SERVICE received from
*                   application (through apidbm) or PSC (through XTV triggers).
*                   Xconnection number used only if EIT-PF (the others are
*                   common tables).
*
*  Parameters    :  DBM_PL_DISABLE_EIT_SERVICE *payload
*  Changes       :  table_eit_sch, table_eit_pf, table_eit_ref, scheduler...
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessDisableEitService(void *payload)
{
  STATUS status = ERROR;
  DBM_PL_DISABLE_EIT_SERVICE *pld = (DBM_PL_DISABLE_EIT_SERVICE *)payload;
#ifndef ENABLE_MHSI_SUPPORT
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
  STATUS pfo_disable_status = ERROR;
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
#endif /* !ENABLE_MHSI_SUPPORT */

  /* xconnection is given only to EIT-PF, the others are xconn independant */

    if(NULL != pld)
  {
    switch (pld->table)
    {
      case EIT_PF:
        status = (*table_eit_pf.class->DisableService)((TABLE *)(void *)&table_eit_pf,
            &pld->service_reference, pld->xconnection);
        break;

      case EIT_SCHED:
#ifndef ENABLE_MHSI_SUPPORT
#ifdef CDB_USED
        /*CQ 666245*/
        status = CDB_CCI_DisableService(&pld->service_reference, CDB_INVALID_ID);
#endif /* CDB_USED */

        status = (*table_eit_sc.class->DisableService)((TABLE *)(void *)&table_eit_sc,
            &pld->service_reference);

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
        /* The status should be overwritten only if previous status is OK */
        pfo_disable_status = (*table_eit_pfo.class->DisableService)((TABLE *)(void *)&table_eit_pfo, &pld->service_reference);
        if (status == OK)
        {
            status = pfo_disable_status;
        }
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
#endif /* !ENABLE_MHSI_SUPPORT */
        /* CQ875812:Notify to XTV about the disabled service events */
        SEMS_ProcessDisableEitService(&pld->service_reference);

        break;

      case EIT_REF:
        status = (*table_eit_ref.class->DisableService)((TABLE *)(void *)&table_eit_ref,
            &pld->service_reference);
        break;
      default:
        break;
    }
  }
  return(status);
}


/*******************************************************************************
*
*  Function Name :  ProcessDisableAllEitServices
*  Description   :  Process the message DBM_EV_DISABLE_ALL_EIT_SERVICES received from
*                   application (through apidbm) or PSC (through XTV triggers).
*                   Xconnection number used only if EIT-PF (the others are
*                   common tables).
*
*  Parameters    :  DBM_PL_DISABLE_ALL_EIT_SERVICES *payload
*  Changes       :  table_eit_sch, table_eit_pf, table_eit_ref, scheduler...
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessDisableAllEitServices(void *payload)
{
  STATUS status = ERROR;
  DBM_PL_DISABLE_ALL_EIT_SERVICES *pld = (DBM_PL_DISABLE_ALL_EIT_SERVICES *)payload;
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
  STATUS disable_all_eit_pfo_status = ERROR;
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
  /* xconnection is given only to EIT-PF, the others are xconn independant */

  if(pld != NULL)
  {
    switch (pld->table)
    {
      case EIT_PF:
        status = (*table_eit_pf.class->DisableAllServices)((TABLE *)(void *)&table_eit_pf,
            pld->xconnection);
        break;
#ifndef ENABLE_MHSI_SUPPORT
      case EIT_SCHED:
#ifdef EITSC_FAST_LOAD /* CQ 881507 */
        /* CQ 866998 : Clear the EIT timer */
        ResetEITFastLoadTimer();
#endif /*EITSC_FAST_LOAD*/
#ifdef CDB_USED
        /*CQ 666245*/  /*CQ 2059820*/
#ifdef ENABLE_EMD_SUPPORT
        status = CDB_CCI_DiscardAllServicesFromDB(pld->eit_list_types);
#else
        status = CDB_CCI_DiscardAllServicesFromDB();
#endif

#endif /* CDB_USED */
        status = (*table_eit_sc.class->DisableAllServices)((TABLE *)(void *)&table_eit_sc);
/*This statement moved down to ensure that EIT fast load should start after disabling all the services*/
/*table_eit_sc.state is made EITSC_TABLE_STATE_ACQUISITION here so that for box language change also eitsc should be acquired in fast load mode*/
#ifdef EITSC_FAST_LOAD
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,  "ProcessDisableAllEitServicesv", "table_eit_sc.acquisition_state = EITSC_TABLE_STATE_ACQUISITION"));
        table_eit_sc.acquisition_state = EITSC_TABLE_STATE_ACQUISITION;
#endif
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
            disable_all_eit_pfo_status = (*table_eit_pfo.class->DisableAllServices)((TABLE *)(void *)&table_eit_pfo);
        /* Overwrite the previous status only if it is OK */
        if (status == OK)
        {
            status = disable_all_eit_pfo_status;
        }
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
        break;
#endif /* !ENABLE_MHSI_SUPPORT */

      case EIT_REF:
        status = (*table_eit_ref.class->DisableAllServices)((TABLE *)(void *)&table_eit_ref);
        break;

      default:
        break;
    }
  }
  return(status);
}

/*******************************************************************************
*
*  Function Name :  ProcessEnableCdtSection
*  Description   :  Process the message DBM_EV_ENABLE_CDT_SECTION received from
*                   the donwload-background task.
*
*  Parameters    :  DBM_PL_ENABLE_CDT_SECTION *payload
*  Changes       :  table_cdt, scheduler...
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessEnableCdtSection(void *payload)
{
  STATUS status = ERROR;
  SCH_PRIORITY priority;
  DBM_PL_ENABLE_CDT_SECTION *pld = (DBM_PL_ENABLE_CDT_SECTION *)payload;

    if(NULL != pld)
  {
    if(pld->priority == DLD_HIGH_PRIORITY)
    {
      priority = SYSTEM_PRIORITY;
    }
    else
    {
      priority = HIGH_PRIORITY;
    }
    status = (*table_cdt.class->EnableSection)((TABLE *)(void *)&table_cdt,
                                                         pld->code_id,
                                                         pld->pid,
                                                         pld->section_number,
                                                         pld->cds_time_period,
                                                         priority);
  }
  return(status);
}


/*******************************************************************************
*
*  Function Name :  ProcessDisableCdtSection
*  Description   :  Process the message DBM_EV_DISABLE_CDT_SECTION received from
*                   the donwload-background task.
*
*  Parameters    :  DBM_PL_DISABLE_CDT_SECTION *payload
*  Changes       :  table_cdt, scheduler...
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessDisableCdtSection(void *payload)
{
  STATUS status = ERROR;
  DBM_PL_DISABLE_CDT_SECTION *pld = (DBM_PL_DISABLE_CDT_SECTION *)payload;

    if (NULL != pld)
  {
    status = (*table_cdt.class->DisableSection)((TABLE *)(void *)&table_cdt, pld->code_id);
  }
  return(status);
}


/*******************************************************************************
*
*  Function Name :  ProcessEnableBouquet
*  Description   :  Process the message DBM_EV_ENABLE_BOUQUET received from
*                   application to request the acquisition of the BAT.
*
*  Parameters    :  DBM_PL_ENABLE_BOUQUET *payload
*  Changes       :  table_bat, scheduler...
*  Returns       :  None.
*
******************************************************************************/
static STATUS ProcessEnableBouquet(void *payload)
{
  STATUS status = ERROR;
  DBM_PL_ENABLE_BOUQUET *pld = (DBM_PL_ENABLE_BOUQUET *)payload;

    if (NULL != pld)
  {
      status = (*table_bat.class->EnableService)((TABLE *)(void*)&table_bat, pld->bouquet_id, INVALID_FRONTEND);
  }
  return(status);
}

/* ULive01481504 */
#ifdef ENABLE_CONFIG_DOC_SUPPORT
/*******************************************************************************
*  Function Name :  ProcessOIGSiServiceListAcqTimedout
*  Description   :  Call the service list time out function specific to OIG.
*  Parameters    :  None
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
static void ProcessOIGSiServiceListAcqTimedout(void)
{
    ServiceListOIGSiAcqTimedOut();
}
#endif

#ifdef ENABLE_CAL_SUPPORT
/*******************************************************************************
*
*  Function Name :  CheckIsChangeServerAddress
*  Description   : Compares the url that is passed and cached to decide Triggering service List Request
*
*  Parameters    :  UBYTE *server_url
*  Changes       :  None
*  Returns       :  None.
*
******************************************************************************/
/* ULive01710815 */
static BOOLEAN CheckIsChangeServerAddress(UBYTE *server_url)
{
    UBYTE *cache_server_addr = NULL;
    BOOLEAN addr_update = FALSE;

    cache_server_addr = GetServerURL();

    if (NULL != server_url && NULL != cache_server_addr)
    {
         /*If server address has changed then update in the cache*/
         if ((strcmp((char *)server_url, (char *)cache_server_addr)) != 0)
         {
            UpdateServerURL(server_url);

            addr_update = TRUE ;
         }
    }

    return addr_update;
}

/*******************************************************************************
*
*  Function Name :  GetServerURL
*  Description   : Gets the pointer of server URL that is cached
*
*  Parameters    :  void
*  Changes       :  None
*  Returns       :  UBYTE *
*
******************************************************************************/
/* ULive01710815 */
static UBYTE *GetServerURL(void)
{
    return cmdc_server_url;
}

/*******************************************************************************
*
*  Function Name :  UpdateServerURL
*  Description   : Updates the server URL in the cache
*
*  Parameters    :  UBYTE *
*  Changes       :  None
*  Returns       :  none
*
******************************************************************************/
/* ULive01710815 */

static void UpdateServerURL(UBYTE *server_url)
{
    memset((void *)cmdc_server_url, 0, CMDC_MAX_SERVER_URL_LEN);

    (void)strncpy((char *)cmdc_server_url, (char *)server_url, strlen((char *)server_url)+1);
    /*Copying the NULL Character as well*/
}
/*******************************************************************************
*
*  Function Name :  ProcessEnableBouquetEx
*  Description   :  Process the message DBM_EV_ENABLE_BOUQUETEX received from
*                   application to request the acquisition of the BAT.
*
*  Parameters    :  DBM_PL_ENABLE_BOUQUET *payload
*  Changes       :  table_bat, scheduler...
*  Returns       :  None.
*
******************************************************************************/
static STATUS ProcessEnableBouquetEx(void *payload)
{
    STATUS status = ERROR;
    DBM_PL_ENABLE_BOUQUET_EX *pld = (DBM_PL_ENABLE_BOUQUET_EX*)payload;

    if(pld != NULL)
    {
        status = (*table_bat.class->EnableService)((TABLE *)(void *)&table_bat, pld->bouquet_id, pld->source);
    }

    return status;
}


/*******************************************************************************
*
*  Function Name :  ProcessDisableEitServiceCal
*  Description   :     This fucntion call SEMS fucntion to give the callback to XTV for the specified service
*  Parameters    :  void
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
/*ULive01730203*/
static void ProcessDisableEitServiceCal(void *payload)
{

    DBM_PL_DISABLE_EIT_SERVICE *pld = (DBM_PL_DISABLE_EIT_SERVICE *)payload;

    SEMS_ProcessDisableEitService(&pld->service_reference);
}

#endif /*ENABLE_CAL_SUPPORT*/

#ifdef ENABLE_CMDC_SUPPORT
/*******************************************************************************
*
*  Function Name :  ProcessCmdcServerURL
*  Description   :     This function sets the cmdc server URL passed from application  to the
*                            CMDC client
*  Parameters    :  void
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
static void ProcessCmdcServerURL(void *payload)
{
    UBYTE *server_loc;
    DBM_PL_CMDC_SERVER_URL *pld = (DBM_PL_CMDC_SERVER_URL *)payload;

    if (OK == CMIMemoryLock(pld->serv_tag, (void **) &server_loc))
    {
        CoreSetCMDCServerLocation((const UBYTE*)server_loc);

        (void)CMIMemoryUnlock(pld->serv_tag);

        (void)CMIMemoryRelease(&pld->serv_tag);
    }
    else
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "ProcessCmdcServerURL",
                 "CMIMemoryLock Failed"));
    }
}

/*******************************************************************************
 *
 *  Function Name : CoreSetCMDCServerLocation
 *  Description   : from the given url, creates the complete
 *                       CMDC server URL int he form of SYSTEMSTRING and passes
 *                       the handle to the CMDC_API_SetServerLocation() call.
 *                       Once the call is complete, it destroys the SYSTEMSTRING.
 *                       Before calling CMDC_API_PB_SetServerLocation(), this call also
 *                       does the CMDC_API_PB_Init() incase some one has not done.
 *
 *  Parameters    : IN : char *cmdc_url
 *  Changes       : NONE
 *  Returns       : status = NOT_OK incase of error
 *                  status = OK incase of success
 *
 ******************************************************************************/

static void CoreSetCMDCServerLocation(const UBYTE*cmdc_url)
{
    SYSTEMSTRING_Handle handle = NULL;
    int tempFalse = 0;

    /* Do the CMDC Init incase some one has not already done the init.  */
    /* Calling this if some one already has inited has no side-effect   */
    do
    {
            if (OK == Dbman_create_systemstring(cmdc_url, &handle))
            {
             /* Set cmdc server location */
                if(CMDC_API_STATUS_OK != CMDC_API_PB_SetServerLocation(handle))
                {
                    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CoreSetCMDCServerLocation", "CMDC_API_SetServerLocation() Failed"));
                    (void)SYSTEMSTRING_Destroy(handle);
                    break;
                }
                #ifdef ENABLE_CAL_SUPPORT
                else
                {
                    /* ULive01710815 */
                    if (TRUE  == CheckIsChangeServerAddress((UBYTE *)cmdc_url))
                    {
                        Cal_HandleNewCMDCServer();
                    }
                }
                #endif

                /* Destroy the the system string as CMDC_API_SetServerLocation would have made a copy */
                (void)SYSTEMSTRING_Destroy(handle);
            }

    }while(tempFalse);
}

static STATUS Dbman_create_systemstring(const UBYTE*cmdc_url, SYSTEMSTRING_Handle *handle)
{
    ISO639 language = {{(UBYTE)'e', (UBYTE)'n', (UBYTE)'g'}};
    SYSTEMLANG_ISO639 def_lang = 0;
    STATUS status = OK;

    /* Create system string */
    def_lang = (SYSTEMLANG_ISO639)SYSTEMLANG_TO_NUMBER(language.lang[0],
                                                    language.lang[1],
                                                    language.lang[2]);

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Dbman_create_systemstring", "CoreSetCMDCServerLocation - url is %s", cmdc_url));

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong(cmdc_url,
                        (USHORT)strlen((char *)cmdc_url),
                        SYSTEMSTRING_ENCODING_UTF8,
                        def_lang,
                        (bool)1,
                        handle))
    {
        status = NOT_OK;
        API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Dbman_create_systemstring", "SYSTEMSTRING_CreateLong() Failed"));
    }
    return status;
}
#endif /* ENABLE_CMDC_SUPPORT */


#ifdef FEATURE_REMOTEDIAG_PANORAMA
/*******************************************************************************
*
*  Function Name :  ProcessACSServerURL
*  Description   :  Handler function for DBM_EV_ACS_SERVER_URL
*
*  Parameters    :  [IN] void *payload
*  Returns       :  status
*
******************************************************************************/
static void ProcessACSServerURL(void *payload)
{
    UBYTE *server_loc = NULL;
    DBM_PL_ACS_SERVER_URL *pld = (DBM_PL_ACS_SERVER_URL *)payload;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessACSServerURL","Entry"));

    if (OK == CMIMemoryLock(pld->serv_tag, (void **) &server_loc))
    {
        CoreSetACSServerLocation((const UBYTE*)server_loc);

        (void)CMIMemoryUnlock(pld->serv_tag);

        (void)CMIMemoryRelease(&pld->serv_tag);
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessACSServerURL", "CMIMemoryLock() Failed"));
    }
}

/*******************************************************************************
*
*  Function Name :  CoreSetACSServerLocation
*  Description   :  Sets the ACS server URL to the Panorama component
*
*  Parameters    :  [IN] const UBYTE* acs_url
*  Returns       :  void
*
******************************************************************************/
static void CoreSetACSServerLocation(const UBYTE* acs_url)
{
    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CoreSetACSServerLocation","Entry acs url: %s", acs_url));

    if(OK != PAN_SetAcsURL(acs_url))
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CoreSetACSServerLocation", "PAN_SetAcsURL() Failed"));
    }

}

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
/*******************************************************************************
*
*  Function Name :  ProcessTMSServerURL
*  Description   :  Handler function for DBM_EV_TMS_SERVER_URL
*
*  Parameters    :  [IN] void *payload
*  Returns       :  void
*
******************************************************************************/

static void ProcessTMSServerURL(void *payload)
{
    UBYTE *server_loc = NULL;
    DBM_PL_TMS_SERVER_URL *pld = (DBM_PL_TMS_SERVER_URL *)payload;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessTMSServerURL","Entry"));

    if (OK == CMIMemoryLock(pld->serv_tag, (void **) &server_loc))
    {
        CoreSetTMSServerLocation((const UBYTE*)server_loc);

        (void)CMIMemoryUnlock(pld->serv_tag);

        (void)CMIMemoryRelease(&pld->serv_tag);
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessTMSServerURL", "CMIMemoryLock() Failed"));
    }
}

/*******************************************************************************
*
*  Function Name :  CoreSetTMSServerLocation
*  Description   :  Sets the TMS server URL to the RNC component
*
*  Parameters    :  [IN] const UBYTE* tms_url
*  Returns       :  void
*
******************************************************************************/
static void CoreSetTMSServerLocation(const UBYTE* tms_url)
{
    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CoreSetTMSServerLocation","Entry tms url: %s", tms_url));

    if(OK != RNC_CFG_SetOnDemandServerURLChar(tms_url))
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CoreSetTMSServerLocation", "RNC_CFG_SetOnDemandServerURLChar() Failed"));
    }
}

/*******************************************************************************
*
*  Function Name :  ProcessConnectionManagerURL
*  Description   :  Handler function for DBM_EV_CONNECTION_MANAGER_URL
*
*  Parameters    :  [IN] void *payload
*  Returns       :  status
*
******************************************************************************/
static void ProcessConnectionManagerURL(void *payload)
{
    UBYTE *server_loc = NULL;
    DBM_PL_CONNECTION_MANAGER_CFG *pld = (DBM_PL_CONNECTION_MANAGER_CFG *)payload;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessConnectionManagerURL","Entry"));

    if (OK == CMIMemoryLock(pld->serv_tag, (void **) &server_loc))
    {
        CoreSetConnectionManagerLocation((const UBYTE*)server_loc, pld->timeout, pld->retries);

        (void)CMIMemoryUnlock(pld->serv_tag);

        (void)CMIMemoryRelease(&pld->serv_tag);
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessConnectionManagerURL", "CMIMemoryLock() Failed"));
    }
}

/*******************************************************************************
*
*  Function Name :  CoreSetConnectionManagerLocation
*  Description   :  Sets the XMPP server URL to the RNC component
*
*  Parameters    :  [IN] const UBYTE* xmpp_url
*  Returns       :  void
*
******************************************************************************/
static void CoreSetConnectionManagerLocation(const UBYTE* xmpp_url, uint8_t timeout, uint8_t retries)
{
    RNC_CFG_XMPP_CONFIGURATION l_xmpp_configuration = {0U};
    l_xmpp_configuration.connectionManagerTimeout = timeout;
    l_xmpp_configuration.connectionManagerRetries = retries;
    l_xmpp_configuration.connectionManagerAddress = (char *)xmpp_url;
    l_xmpp_configuration.broadcaster = " ";

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CoreSetConnectionManagerLocation",
                                  "Entry: xmpp_url: %s, timeout = %u, retries = %u", xmpp_url, timeout, retries));

    if(OK != RNC_CFG_SetXMPPConfiguration(&l_xmpp_configuration))
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CoreSetConnectionManagerLocation", "RNC_CFG_SetXMPPConfiguration() Failed"));
    }
}
#endif /*ENABLE_NOTIFICATION_SERVICES_SUPPORT*/

#endif /*FEATURE_REMOTEDIAG_PANORAMA*/

#ifdef ENABLE_VOICE_COMMAND
/*******************************************************************************
*
*  Function Name :  ProcessVCPWSServerURL
*  Description   :  Handler function for DBM_EV_VCPWS_SERVER_URL
*
*  Parameters    :  [IN] void *payload
*  Returns       :  void
*
******************************************************************************/
static void ProcessVCPWSServerURL(void *payload)
{
    UBYTE *server_loc = NULL;
    DBM_PL_VCPWS_SERVER_URL *pld = (DBM_PL_VCPWS_SERVER_URL *)payload;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessVCPWSServerURL","Entry"));

    if (OK == CMIMemoryLock(pld->serv_tag, (void **) &server_loc))
    {
        CoreSetVCPWSServerLocation((const UBYTE*)server_loc);

        (void)CMIMemoryUnlock(pld->serv_tag);

        (void)CMIMemoryRelease(&pld->serv_tag);
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessVCPWSServerURL", "CMIMemoryLock() Failed"));
    }
}

/*******************************************************************************
*
*  Function Name :  CoreSetVCPWSServerLocation
*  Description   :  Sets the TMS server URL to the RNC component
*
*  Parameters    :  [IN] const UBYTE* tms_url
*  Returns       :  void
*
******************************************************************************/
static void CoreSetVCPWSServerLocation(const UBYTE* vcpws_url)
{
    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CoreSetVCPWSServerLocation","Entry vcpws url: %s", vcpws_url));

    if (VCPWSC_API_STATUS_OK != VCPWSC_API_SetServerLocation(vcpws_url))
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CoreSetVCPWSServerLocation","VCPWSC_API_SetServerLocation() Failed"));
    }
}
#endif /* ENABLE_VOICE_COMMAND */

#ifdef ENABLE_NWFILE_PLAYBACK
/*******************************************************************************
*
*  Function Name :  ProcessHandlePrivateSectionData
*  Description   :  Handler function for DBM_EV_HANDLE_PRV_SECTION_DATA
*
*  Parameters    :  [IN] void *payload
*  Changes       :  None
*  Returns       :  status
*
******************************************************************************/
static STATUS ProcessHandlePrivateSectionData(void *payload)
{
    STATUS status = ERROR;
    DBM_PL_PVT_SECTION_DATA *pld = (DBM_PL_PVT_SECTION_DATA*)payload;
#ifdef ENABLE_IP_ABR_SCRAMBLED
    BOOLEAN request_control_word_status = TRUE;
#endif /*ENABLE_IP_ABR_SCRAMBLED*/

    if(pld != NULL)
    {
        if(pld->private_data_type == PRIVATE_DATA_TYPE_ECM)
        {
#ifdef ENABLE_IP_ABR_SCRAMBLED
            (void)XCNWGetCaProcessingStatus(pld->xconnection, &request_control_word_status);

            status = CA_HandlePrivateECMData((TAG)pld->xconnection,pld->private_data,
                                              pld->private_data_length,
                                              pld->buffer_mask,(ECM_DATA_FREE_CB)pld->free_ecm_data,
                                              request_control_word_status);

            if(status != OK)
            {
                /*Mark the ECM buffer as unused*/
                if(pld->free_ecm_data != NULL)
                {
                    pld->free_ecm_data(pld->buffer_mask);
                }
            }

#endif /*ENABLE_IP_ABR_SCRAMBLED*/
        }
        else if((pld->private_data_type == PRIVATE_DATA_TYPE_PMT) || (pld->private_data_type == PRIVATE_DATA_TYPE_USER_CONTENT))
        {
            status = NewNwfPbkPmt(pld->xconnection);
        }
    }

    return status;
}

/*******************************************************************************
*
*  Function Name :  ProcessEnableNtwPlbkSubtable
*  Description   :  Used to register network playback subtable.
*
*  Parameters    :  Void * payload, pointer to structure
*                   DBM_PL_ENABLE_PDT_SUB_TABLE
*  Changes       :  None
*  Returns       :  STATUS
*
******************************************************************************/

static STATUS ProcessEnableNtwPlbkSubtable(void *payload)
{
    return EnableNwfPbkSISubTable(payload);
}

/*******************************************************************************
*
*  Function Name :  NewNwfPbkPmt
*  Description   :  Called whenever there is a new PMT arrived, does callback,
*                   registered for the PMT
*
*  Parameters    :  [IN] XCONNECTION xconnection
*  Changes       :  None
*  Returns       :  status
*
******************************************************************************/
static STATUS NewNwfPbkPmt(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    PMT_NWF_PLBK_CTRL *pmt_control = NULL;
    USHORT i;

    pmt_control = FindNwfPlbkCtrl(xconnection);
    if(NULL != pmt_control)
    {
        for(i = 0; i < MAX_NUM_NWF_PLBK_ST_CLBCK_FNS; i++)
        {
            /* Do callback for the handles registered */
            if(pmt_control->nwf_sub_table_handle[i] != NULL)
            {
                pmt_control->nwf_sub_table_handle[i]->id |= SUB_TABLE_AVAILABLE;

                pmt_control->nwf_sub_table_handle[i]->FnSTAvailable((TAG)pmt_control->nwf_sub_table_handle[i]->id);
                status = OK;
            }
            else
            {
                NWF_STREAMING_MSG((CORE_SEVERITY_WARNING,
                                   INS_FILE_LINE,
                                   "NewNwfPbkPmt",
                                   "ERROR: Sub table handle NULL"));
            }
        }
    }

    return status;
}

#endif /* ENABLE_NWFILE_PLAYBACK */


/*******************************************************************************
*
*  Function Name :  ProcessDisableBouquet
*  Description   :  Process the message DBM_EV_DISABLE_BOUQUET received from
*                   application to disable the acquisition of the BAT.
*
*  Parameters    :  DBM_PL_DISABLE_BOUQUET *payload
*  Changes       :  table_bat, scheduler...
*  Returns       :  None.
*
******************************************************************************/
static STATUS ProcessDisableBouquet(void *payload)
{
  STATUS status = ERROR;
  DBM_PL_DISABLE_BOUQUET *pld = (DBM_PL_DISABLE_BOUQUET *)payload;

    if(NULL != pld)
  {
    status = (*table_bat.class->DisableService)((TABLE *)(void *)&table_bat, pld->bouquet_id);
  }

  return(status);
}


/*******************************************************************************
*
*  Function Name :  ProcessEnablePdtSubTable
*  Description   :  Process the message DBM_EV_ENABLE_PDT_SUB_TABLE received from
*                   CASM to request the acquisition of a PDT.
*
*  Parameters    :  DBM_PL_ENABLE_PDT_SUB_TABLE *pld
*  Changes       :  table_pdt, scheduler...
*  Returns       :  HANDLE
*
******************************************************************************/
static STATUS ProcessEnablePdtSubTable(void *pld)
{
    DBM_PL_ENABLE_PDT_SUB_TABLE *payload = (DBM_PL_ENABLE_PDT_SUB_TABLE *)pld;
    SUB_TABLE_HANDLE *sub_table_handle;
    TID_EXTENSIONS  st_extensions;
    STATUS status = NOT_OK;
    BOOLEAN ComnXConBased = TRUE;
#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
    UBYTE PrivateTableId = 0xFF;
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

    /*ULive01731121-Kernel Oops seen for NSK EMM filter.*/
    sub_table_handle = (SUB_TABLE_HANDLE*)payload->sub_table_handle;

     switch(payload->sub_table_id.table_id)
     {
         case TID_PMT:
                 status = (*table_pmt.class->EnableService)((TABLE *)(void *)&table_pmt,
                     payload->sub_table_id.table_id_extensions.extension_1,
                     sub_table_handle,
                     payload->xconnection);
             break;

         case TID_EIT_PF_ACTUAL:
#if (defined(NORTH_AMERICAN_CABLE) || defined(PSEUDO_PF))
             /*
              * EIT PF may not be broadcasted, the scheduling mode will be disable Pf scheduling
              * or pf flag in SDT is false.
              * This call will generate EIT PF from EIT SC
              */

              if(ENABLE_EITPF_SCHEDULING_ALWAYS != GetEitPFSchedulingMode())
              {
                  /* Generate PF here as the appln has requested not to schedule always */
                  GeneratePseudoEITPf(payload->xconnection,
                            payload->sub_table_id.table_id_extensions.extension_1);
              }
#endif
         /*lint -fallthrough */
         case TID_EIT_PF_OTHER:
                 st_extensions.table_id_extension_1 = payload->sub_table_id.table_id_extensions.extension_1;
                 st_extensions.table_id_extension_2 = payload->sub_table_id.table_id_extensions.extension_2,
                 st_extensions.table_id_extension_3 = payload->sub_table_id.table_id_extensions.extension_3,
                 st_extensions.sub_table_id_mask = payload->sub_table_id.sub_table_id_mask;
                 status = EnableEitPfSubTable((TABLE *)(void *)&table_eit_pf,
                     payload->sub_table_id.table_id, &st_extensions,
                     sub_table_handle, payload->xconnection);
             break;

         default:

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
            PrivateTableId = CLIENT_GetStreamAuxPrivateDataTableId();

            /* Check if the current Table ID matches with the Auxillary private Data table ID,
               if matches Set the common XConnection based Scheduling variable to false */
            ComnXConBased = (payload->sub_table_id.table_id == PrivateTableId)? FALSE : TRUE;
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

            status = (*table_pdt.class->EnableSubTable)(
                                    (TABLE *)(void *)&table_pdt,
                                     payload->PID,
                                     &(payload->sub_table_id),
                                     sub_table_handle,
                                     payload->xconnection,
                                     ComnXConBased);
            break;
     }

    return status;
}


/*******************************************************************************
*
*  Function Name :  ProcessDisablePdtSubTable
*  Description   :  Process the message DBM_EV_DISABLE_PDT_SUB_TABLE received from
*                   CASM to request the acquisition of a PDT.
*
*  Parameters    :  DBM_PL_DISABLE_PDT_SUB_TABLE *payload
*  Changes       :  table_pdt, scheduler...
*  Returns       :  None.
*
******************************************************************************/
static STATUS ProcessDisablePdtSubTable(void *pld)
{
    SUB_TABLE_HANDLE *sub_table_handle;
    STATUS status = NOT_OK;
    DBM_PL_DISABLE_PDT_SUB_TABLE *payload = (DBM_PL_DISABLE_PDT_SUB_TABLE *) pld;

    sub_table_handle = DerefHandle(((DBM_PL_DISABLE_PDT_SUB_TABLE *)payload)->handle);
    if (sub_table_handle)
    {
        if(sub_table_handle->sub_table)
        {
            switch(sub_table_handle->sub_table->parent->type)
            {
                case PMT:
                        status = (*table_pmt.class->DisableService)((TABLE *)(void *)&table_pmt,
                            sub_table_handle);
                    break;

                case EIT_PF:
                        status = DisableEitPf((TABLE *)(void *)&table_eit_pf,
                            sub_table_handle);
                    break;

                case PDT:
                default:
                        status = (*table_pdt.class->DisableSubTable)((TABLE *)(void *)&table_pdt,
                            sub_table_handle);
                    break;
            }
        }
        else
        {
            FREE_HANDLE(sub_table_handle);
        }
    }
    return status;
}

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined(ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
/*******************************************************************************
*
*  Function Name :  ProcessFreePdtSubTableSections
*  Description   :  Process the message DBM_EV_FREE_PDT_SUB_TABLE_SECTIONS received from
*                   ASM to request the free of a PDT sections.
*
*  Parameters    :  DBM_PL_FREE_PDT_SUB_TABLE_SECTIONS *payload
*  Returns       :  STATUS OK/NOT_OK;.
*
******************************************************************************/
static STATUS ProcessFreePdtSubTableSections(void *pld)
{
    DBM_PL_FREE_PDT_SUB_TABLE_SECTIONS *payload = (DBM_PL_FREE_PDT_SUB_TABLE_SECTIONS *) pld;
    SUB_TABLE_HANDLE *sub_table_handle;
    STATUS status = NOT_OK;

    sub_table_handle = DerefHandle(((DBM_PL_FREE_PDT_SUB_TABLE_SECTIONS *)payload)->handle);
    if (sub_table_handle)
    {
       status = FreePDTSubtableSections(sub_table_handle);
    }
    return status;
}
#endif
/* END_IRIS_DATA_PDT */


#ifdef HBBTV_AIT_SUPPORT
/*******************************************************************************
*
*  Function Name :  ProcessEnableAitSubTable
*  Description   :  Process the message DBM_EV_ENABLE_AIT_SUB_TABLE received.
*
*  Parameters    :  DBM_PL_ENABLE_AIT_SUB_TABLE *pld
*  Changes       :  table_ait
*  Returns       :  HANDLE
*
******************************************************************************/
static STATUS ProcessEnableAitSubTable(void *pld)
{
    DBM_PL_ENABLE_AIT_SUB_TABLE *payload = (DBM_PL_ENABLE_AIT_SUB_TABLE *)pld;
    STATUS status = NOT_OK;

    status = (*table_ait.class->EnableService)((TABLE *)(void *)&table_ait,
                                                payload->app_type,
                                                payload->ait_xconnection);
    return(status);
}

/*******************************************************************************
*
*  Function Name :  ProcessDisableAitSubTable
*  Description   :  Process the message DBM_EV_DISABLE_AIT_SUB_TABLE received.
*
*  Parameters    :  DBM_PL_DISABLE_AIT_SUB_TABLE *payload
*  Changes       :  table_ait
*  Returns       :  None.
*
******************************************************************************/
static STATUS ProcessDisableAitSubTable(void *pld)
{
    DBM_PL_DISABLE_AIT_SUB_TABLE *payload = (DBM_PL_DISABLE_AIT_SUB_TABLE *) pld;
    STATUS status = NOT_OK;

    status = (*table_ait.class->DisableService)((TABLE *)(void *)&table_ait,
                                                    payload->app_type,
                                                    payload->ait_xconnection);
    return(status);
}

/*******************************************************************************
*
*  Function Name :  ProcessEnableAitService
*  Description   :  Process the message DBM_EV_ENABLE_AIT_SERVICE received from
*                   SERVMON to request the acquisition of a AIT.
*
*  Parameters    :  DBM_PL_ENABLE_AIT_SERVICE *pld
*  Changes       :  table_ait
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessEnableAitService(void *pld)
{
    DBM_PL_ENABLE_AIT_SERVICE *payload = (DBM_PL_ENABLE_AIT_SERVICE *)pld;
    STATUS status = NOT_OK;

    /* Set the xconnection in the AIT table */
    (*table_ait.class->SetXconnection)((TABLE *)(void *)&table_ait,
                                        payload->ait_xconnection);
    /* set the Service_id in  the AIT table */
    status = (*table_ait.class->SetServiceId)((TABLE *)(void *)&table_ait,
                                                payload->service_id,
                                                payload->ait_xconnection);
    return(status);
}

/*******************************************************************************
*
*  Function Name :  ProcessDisableAitService
*  Description   :  Process the message DBM_EV_DISABLE_AIT_SERVICE received from
*                   SERVMON to request the release of AIT sections.
*
*  Parameters    :  DBM_PL_DISABLE_AIT_SERVICE *pld
*  Changes       :  table_ait
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessDisableAitService(void * pld)
{
    DBM_PL_DISABLE_AIT_SERVICE *payload = (DBM_PL_DISABLE_AIT_SERVICE *)pld;
    STATUS status = OK;

    (*table_ait.class->XconnectionDestroyed)((TABLE *)(void *)&table_ait,
                                                        payload->ait_xconnection);
    return(status);
}

#endif /* HBBTV_AIT_SUPPORT */
/*******************************************************************************
*
*  Function Name :  ProcessEnableTimeOffsetTable
*  Description   :  Process the message DBM_EV_ENABLE_TOT requesting the
*                   acquisition of the TOT from the application.
*
*  Parameters    :  DBM_PL_ENABLE_TOT *payload
*  Changes       :  table_tot, scheduler
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessEnableTimeOffsetTable(void *payload)
{
  STATUS status = ERROR;
  DBM_PL_ENABLE_TOT  *pld = (DBM_PL_ENABLE_TOT *)payload;

    if(NULL != pld)
    {
    (*table_tot.class->EnableTimeOffsetTable)((TABLE *)(void *)&table_tot,
                                              pld->country,
                                              pld->region);
    status = OK;
  }
  return(status);
}

#ifdef AZ_MODULE
/*******************************************************************************
 *
 *  Function Name : ProcessEnableLmtSection
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static STATUS ProcessEnableAzSection(DBM_PL_ENABLE_AZ_TABLE *payload)
{
    STATUS status = ERROR;

    if (NULL != payload)
    {
        switch (payload->table)
        {
            case LMT:
                status = (*language_module_table.class->EnableLanguageSubTable)((TABLE *)(void *)&language_module_table, payload->code);
                break;

            case SMT:
                status = (*service_module_table.class->EnableServiceSubTable)((TABLE *)(void *)&service_module_table, payload->code);
                break;

            case EMT:
                status = (*event_module_table.class->EnableEventSubTable)((TABLE *)(void *)&event_module_table, payload->code);
                break;

            default:
                break;
        }
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessDisableAzSection
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static STATUS ProcessDisableAzSection(DBM_PL_DISABLE_AZ_TABLE *payload)
{
    STATUS status = ERROR;

    if (NULL != payload)
    {
        switch (payload->table)
        {
            case LMT:
                status = (*language_module_table.class->DisableLanguageSubTable)((TABLE *)(void *)&language_module_table, payload->code);
                break;

            case SMT:
                status = (*service_module_table.class->DisableServiceSubTable)((TABLE *)(void *)&service_module_table, payload->code);
                break;

            case EMT:
                status = (*event_module_table.class->DisableEventSubTable)((TABLE *)(void *)&event_module_table, payload->code);
                break;

            default:
                break;
        }
    }
    return (status);
}
#endif  /*AZ_MODULE*/

/*******************************************************************************
*
*  Function Name :  ProcessEnableSdtOther
*  Description   :  Process the message DBM_EV_ENABLE_SDT_OTHER received when
*                   the acquisition of SDT others is requested from the
*                   application.
*
*  Parameters    :  void * not used.
*  Changes       :  table_sdt, scheduler...
*  Returns       :  STATUS: OK.
*
******************************************************************************/
static STATUS ProcessEnableSdtOther(void *payload)
{
    payload = payload; /*To avoid PCLint warning 715*/
    (*table_sdt.class->EnableSdtOthers)((TABLE *)(void *)&table_sdt);
    return(OK);
}

/****************************************************************************
 *
 *  Function Name : ProcessSetNetworkId
 *  Description   : Called in response to event sent by APISetNetworkId to
 *                  set the table id extension for the NIT.
 *
 *  Arguments In  : network id - broadcaster's network id
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful else ERROR
 *
 ******************************************************************************/

static STATUS ProcessSetNetworkId(DBM_PL_SET_NETWORK_ID* payload)
{
    STATUS status = ERROR;

    if (NULL != payload)
    {
        status = (*table_nit.class->SetNetworkId)((TABLE *)(void *)&table_nit, payload->network_id);
    }
    return (status);
}


/****************************************************************************
 *
 *  Function Name : ProcessIsNetworkIdSet
 *  Description   : Called in response to event sent by the Service Monitor
 *                  to check if network id has been set.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if it has been set else ERROR
 *
 ******************************************************************************/

static STATUS ProcessIsNetworkIdSet(void* payload)
{
    STATUS status = ERROR;

    payload = payload; /*To avoid PCLint warning 715*/
    status = (*table_nit.class->IsNetworkIdSet)((TABLE *)(void *)&table_nit);

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : SubTableAvailable
 *  Description   : Update status of all the handles used in the
 *                  given array and call callback functions if they
 *                  exist. To be called when a new table arrive.
 *  Parameters    : SUB_TABLE_HANDLE* sub_table_handle[]
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
void SubTableAvailable(SUB_TABLE_HANDLE* sub_table_handle[])
{
    int i;

    for (i = 0; i < MAX_NUM_ST_CLBCK_FNS; i++)
    {
        if (sub_table_handle[i])
        {
            if ((sub_table_handle[i]->id & SUB_TABLE_AVAILABLE) &&
                !(sub_table_handle[i]->id & SUB_TABLE_ERROR))
            {
                sub_table_handle[i]->id |= SUB_TABLE_NEW_VERSION;
            }
            else
            {
                sub_table_handle[i]->id |= SUB_TABLE_AVAILABLE;
            }
            /* reset error flag */
            sub_table_handle[i]->id &= ~SUB_TABLE_ERROR;

            if (sub_table_handle[i]->FnSTAvailable)
            {
                sub_table_handle[i]->FnSTAvailable((HANDLE)sub_table_handle[i]->id);
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableUnavailable
 *  Description   : Update status of all the handles used in the
 *                  given array and call callback functions if they
 *                  exist. To be called when a new table is not available.
 *  Parameters    : SUB_TABLE_HANDLE* sub_table_handle[]
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
void SubTableUnavailable(SUB_TABLE_HANDLE* sub_table_handle[])
{
    int i;

    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableUnavailable", " "));

    for (i = 0; i < MAX_NUM_ST_CLBCK_FNS; i++)
    {
        if (sub_table_handle[i])
        {
            /* set error flag */
            sub_table_handle[i]->id |= SUB_TABLE_ERROR;
            sub_table_handle[i]->id &= ~SUB_TABLE_NEW_VERSION;
            if (sub_table_handle[i]->FnSTAvailable)
            {
                sub_table_handle[i]->FnSTAvailable((HANDLE)sub_table_handle[i]->id);
            }
        }
    }
}

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
/*******************************************************************************
 *
 *  Function Name : PDTSubTableUnavailable
 *  Description   : Update status of all the handles used in the
 *                  given array and call callback functions if they
 *                  exist. To be called when a new table arrive.
 *  Parameters    : SUB_TABLE_HANDLE* sub_table_handle[]
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
BOOLEAN PDTSubTableUnavailable(SUB_TABLE_HANDLE* sub_table_handle[], HANDLE PDT_SubTable_Handle)
{
    USHORT Index = 0;
    BOOLEAN SubTableHndlMatched = FALSE;

    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PDTSubTableUnavailable: ", " "));

    for (Index = 0; Index < MAX_NUM_ST_CLBCK_FNS; Index++)
    {
        if ((sub_table_handle != NULL) &&
            (sub_table_handle[Index] != NULL) &&
            (PDT_SubTable_Handle != NULL) &&
            (HANDLE_CMP(sub_table_handle[Index]->id, PDT_SubTable_Handle) == 0))
        {
            /* set error flag */
            sub_table_handle[Index]->id |= SUB_TABLE_ERROR;
            sub_table_handle[Index]->id &= ~SUB_TABLE_NEW_VERSION;
            if (sub_table_handle[Index]->FnSTAvailable)
            {
                sub_table_handle[Index]->FnSTAvailable((HANDLE)sub_table_handle[Index]->id);
            }
            SubTableHndlMatched = TRUE;
        }
    }

    return SubTableHndlMatched;
}
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */


#ifdef DSMCC_USED
/*******************************************************************************
*
*  Function Name :  ProcessEnableDsmcc
*  Description   :  Process the message DBM_EV_ENABLE_DSMCC sent by the DSMCC
*                   machine to request the acquisition of DSMCC tables.
*
*  Parameters    :  DBM_PL_ENABLE_DSMCC *payload
*  Changes       :  table_dsmcc, scheduler...
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessEnableDsmcc(void *payload)
{
    STATUS status = ERROR;
    DBM_PL_ENABLE_DSMCC *pld = (DBM_PL_ENABLE_DSMCC *)payload;

    if(NULL != pld)
    {
        status = (*table_dsmcc.class->EnableService)((TABLE *)(void *)&table_dsmcc,
                                                      pld->es_pid,
                                                      pld->dsmcc_msg_type,
                                                      pld->identity,
                                                      pld->timeout,
                                                      pld->update
#ifdef CORE_DSMCC_OPEN_FILTER
                                                      ,pld->mod_size
                                                      ,pld->block_size
                                                      ,pld->dsmcc_req_type
#endif /* CORE_DSMCC_OPEN_FILTER */
                                                      );
    }

    return(status);
}


/*******************************************************************************
*
*  Function Name :  ProcessDisableDsmcc
*  Description   :  Process the message DBM_EV_DISABLE_DSMCC sent by the DSMCC
*                   machine to disable the acquisition of DSMCC tables.
*
*  Parameters    :  DBM_PL_DISABLE_DSMCC *payload
*  Changes       :  table_dsmcc, scheduler...
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessDisableDsmcc(void *payload)
{
    STATUS status = ERROR;
    DBM_PL_DISABLE_DSMCC *pld = (DBM_PL_DISABLE_DSMCC *)payload;

    if(NULL != pld)
    {
        status = (*table_dsmcc.class->DisableService)((TABLE *)(void *)&table_dsmcc,
                                                       pld->es_pid,
                                                       pld->dsmcc_msg_type,
                                                       pld->identity
#ifdef CORE_DSMCC_OPEN_FILTER
                                                       ,pld->dsmcc_req_type
#endif /* CORE_DSMCC_OPEN_FILTER */
                                                       );
    }

    return(status);
}
#endif /*(DSMCC_USED)*/


#ifdef ENABLE_MHC_SUPPORT
/*******************************************************************************
*
*  Function Name :    ProcessEnableMhc
*  Description   :    Process the message DBM_EV_ENABLE_MHC sent by the MHC
*                    machine to request the acquisition of MHC tables.
*
*  Parameters    :    DBM_PL_ENABLE_MHC *payload
*  Changes       :    table_mhc, scheduler...
*  Returns       :    STATUS
*
******************************************************************************/
static STATUS ProcessEnableMhc(void *payload,ULONG * request_handle)
{
    STATUS status = ERROR;
    DBM_PL_ENABLE_MHC *pld = (DBM_PL_ENABLE_MHC *)payload;

    if (NULL != pld)
    {
        status = (*table_mhc.class->EnableService)((TABLE *)(void *)&table_mhc,
                                                    pld->xconnection,
                                                    pld->pid,
                                                    pld->table_id,
                                                    pld->application_id,
                                                    pld->module_id,
                                                    pld->version_number,
                                                    pld->user_tag,
                                                    request_handle,
                                                    pld->mhc_section_listener,
                                                    pld->open_filter_mode);
    }
    return(status);
}
/*******************************************************************************
*
*  Function Name :    ProcessDisableMhc
*  Description   :    Process the message DBM_EV_DISABLE_MHC sent by the DSMCC
*                    machine to disable the acquisition of DSMCC tables.
*
*  Parameters    :    DBM_PL_DISABLE_DSMCC *payload
*  Changes       :    table_dsmcc, scheduler...
*  Returns       :    STATUS
*
******************************************************************************/
static STATUS ProcessDisableMhc(void *payload)
{
    STATUS status = ERROR;
    DBM_PL_DISABLE_MHC *pld = (DBM_PL_DISABLE_MHC *)payload;

    if (NULL != pld)
    {
        status = (*table_mhc.class->DisableService)((TABLE *)(void *)&table_mhc,
                                                       pld->xconnection,
                                                       pld->request_handle);
    }
    return(status);
}
#endif /* ENABLE_MHC_SUPPORT */


/*******************************************************************************
*
*  Function Name :  ProcessUpdateCommonTableXconnection
*  Description   :  To update common table xconnection even when there is no new
*                :  xconnection or an xconnection is destroyed.
*
*  Parameters    :  DBM_PL_COMMON_XCONN *pld
*  Changes       :  dbm_xconnections, tables, scheduler...
*  Returns       :  None
*
******************************************************************************/
static void ProcessUpdateCommonTableXconnection(void *payload)
{
    DBM_PL_COMMON_XCONN *pld = (DBM_PL_COMMON_XCONN *)payload;
    UpdateCommonTableXconnection(pld->common_xconnection,pld->force_update);
}


/*******************************************************************************
*
*  Function Name :  ProcessXconnectionCreated
*  Description   :  Process the message DBM_EV_XCONNECTION_CREATED sent by
*                   the Service Monitor when an xconnection streaming a
*                   full transport stream (not playback) has been opened.
*                   Checks if the xconnection used to keep the common
*                   tables updated has changed.
*                   Notifies all the tables about this new xconnection.
*
*  Parameters    :  DBM_PL_XCONNECTION_INFORMATION *payload
*  Changes       :  dbm_xconnections, tables, scheduler...
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessXconnectionCreated(void *payload)
{
  DBM_PL_XCONNECTION_INFORMATION *pld = (DBM_PL_XCONNECTION_INFORMATION *)payload;
    STATUS status = NOT_OK;
    XCONN_INFO *xconn_info = NULL;
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    SERVICE_REF service_ref = {0};
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/

  XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessXconnectionCreated",
                                    "CCA Entered xcon %d comm_table_xconn %d demux_no %d",
                                    pld->xconnection,
                                    pld->common_tables_xconnection,
                                    pld->demux_no));

  /* check this X-Connection has not previously been created */
    xconn_info = GetDbmConnInfoByXconnection(pld->xconnection);
    if(NULL == xconn_info)
  {
      /* create a reference for this X-Connection and
         relate it to a transport stream entry */
        xconn_info = GetDbmConnInfoByXconnection(XCONNECTION_INVALID);
        if(NULL != xconn_info)
        {
            status = OK;
            xconn_info->xconnection = pld->xconnection;
            xconn_info->demux_no = pld->demux_no;
            xconn_info->is_xconn_in_satcr_mode = pld->is_xconn_in_satcr_mode;
            /*ULive02400292 - never update the service id in the xconn_info before pf generation
            as service id is linked with pseud_pf creation which overrides the real pf table            */
            /* CQ 1741354 Update TS reference in  DBM as it is required for the scheduling tables with common xconnection */
            xconn_info->tsref.transport_stream_id = pld->tsref.transport_stream_id;
            xconn_info->tsref.original_network_id = pld->tsref.original_network_id;
            xconn_info->tsref.valid = pld->tsref.valid;
            xconn_info->eit_pf_available = TRUE;
            xconn_info->eitpf_timer_id = INVALID_TIMER_ID;
            xconn_info->table_param.table_array_ptr = pld->table_param.table_array_ptr;
            xconn_info->table_param.table_array_size = pld->table_param.table_array_size;
            /* ULive01494568 */
            xconn_info->stream_status = TS_TUNING;

    /* Update xconnection used to update global tables: NIT, BAT, etc */
    UpdateCommonTableXconnection(pld->common_tables_xconnection,FALSE);

    /* SEND EVENT TO TABLES */
    /* Do any prelimanary X-Connection related initialisation */
    (*table_pat.class->XconnectionCreated)(&table_pat, pld->xconnection);
    (*table_pmt.class->XconnectionCreated)((TABLE *)(void *)&table_pmt, pld->xconnection);
    (*table_nit.class->XconnectionCreated)((TABLE *)(void *)&table_nit, pld->xconnection);
    (*table_bat.class->XconnectionCreated)((TABLE *)(void *)&table_bat, pld->xconnection);
    (*table_sdt.class->XconnectionCreated)((TABLE *)(void *)&table_sdt, pld->xconnection);
    (*table_sdta.class->XconnectionCreated)((TABLE *)(void *)&table_sdta, pld->xconnection);
    (*table_eit_pf.class->XconnectionCreated)((TABLE *)(void *)&table_eit_pf, pld->xconnection);
    (*table_eit_ref.class->XconnectionCreated)((TABLE *)(void *)&table_eit_ref, pld->xconnection);
#ifndef CORE_DISABLE_DVBSI
    (*table_eit_sc.class->XconnectionCreated)((TABLE *)(void *)&table_eit_sc, pld->xconnection);
#endif /* !CORE_DISABLE_DVBSI */
#ifdef SKEVT_B_SCHEDULE
    (*table_skevtb_sc.class->XconnectionCreated)((TABLE *)(void *)&table_skevtb_sc, pld->xconnection);
#endif /* SKEVT_B_SCHEDULE */

    (*table_tdt.class->XconnectionCreated)(&table_tdt, pld->xconnection);
    (*table_tot.class->XconnectionCreated)((TABLE *)(void *)&table_tot, pld->xconnection);
    (*table_pdt.class->XconnectionCreated)((TABLE *)(void *)&table_pdt, pld->xconnection);
    (*table_cdt.class->XconnectionCreated)((TABLE *)(void *)&table_cdt, pld->xconnection);

#ifdef VG_SESSION_SUPPORT
        (*table_cat.class->XconnectionCreated)((TABLE *)(void *)&table_cat, pld->xconnection);
#endif
#ifdef DSMCC_USED
    (*table_dsmcc.class->XconnectionCreated)((TABLE *)(void *)&table_dsmcc, pld->xconnection);
#endif /* DSMCC_USED */

#ifdef OCT_USED
    (*oob_configuration_table.class->XconnectionCreated)((TABLE*)(void *)&oob_configuration_table, pld->xconnection);
#endif /* OCT_USED */

#ifdef AZ_MODULE
    (*language_module_table.class->XconnectionCreated)((TABLE *)(void *)&language_module_table, pld->xconnection);
    (*service_module_table.class->XconnectionCreated)((TABLE *)(void *)&service_module_table, pld->xconnection);
    (*event_module_table.class->XconnectionCreated)((TABLE *)(void *)&event_module_table, pld->xconnection);
#endif  /*AZ_MODULE*/

#ifdef PPV_MULTIOFFER_SUPPORT
    (*table_moe.class->XconnectionCreated)((TABLE *)(void *)&table_moe, pld->xconnection);
    (*table_moo.class->XconnectionCreated)((TABLE *)(void *)&table_moo, pld->xconnection);
    (*table_mox.class->XconnectionCreated)((TABLE *)(void *)&table_mox, pld->xconnection);
    (*table_moc.class->XconnectionCreated)((TABLE *)(void *)&table_moc, pld->xconnection);
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
    (*table_eit_pfo.class->XconnectionCreated)((TABLE *)(void *)&table_eit_pfo, pld->xconnection);
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
#ifdef ENABLE_SECTION_FILTER_SUPPORT
    (*table_apit.class->XconnectionCreated)((TABLE *)(void *)&table_apit, pld->xconnection);
#endif
  }
        else
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessXconnectionCreated","create a reference for  X-Conn %d Failed", pld->xconnection));
        }
    }
    else
    {

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
        service_ref.original_network_id = xconn_info->tsref.original_network_id;
        service_ref.transport_stream_id = xconn_info->tsref.transport_stream_id;
        service_ref.service_id = pld->service_id;
        EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessXconnectionCreated",
            "EIT_PF_DEBUG servic_ref[%u %u %u] xconn[%u] serv_id[%u]", service_ref.service_id, service_ref.transport_stream_id,
            service_ref.original_network_id, xconn_info->xconnection, xconn_info->service_id));
        status = (*table_eit_pf.class->DisableService)((TABLE *)(void *)&table_eit_pf,
                    &service_ref, pld->xconnection);
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/

        /*ULive02377112: In case of Hybrid, prod and demux are reconfigured to alternate front end for the same xcon but demux number is not updated since xcon is not destroyed
                    due to which demux route is triggered with old value and hence route fails.*/
        DescheduleAllTables(pld->xconnection);
        xconn_info->demux_no = pld->demux_no;
        xconn_info->is_xconn_in_satcr_mode = pld->is_xconn_in_satcr_mode;
        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessXconnectionCreated"," X-Conn %d has been previously created", pld->xconnection));
    }
  return(status);
}


/*******************************************************************************
*
*  Function Name :  ProcessXconnectionDestroyed
*  Description   :  Process the message DBM_EV_XCONNECTION_DESTROYED sent by
*                   the Service Monitor when an xconnection streaming a
*                   full transport stream (not playback) has been closed.
*                   Checks if the xconnection used to keep the common
*                   tables updated has changed.
*                   Notifies all the tables about it.
*
*  Parameters    :  DBM_PL_XCONNECTION_INFORMATION *payload
*  Changes       :  dbm_xconnections, tables, scheduler...
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessXconnectionDestroyed(void *payload)
{
    DBM_PL_XCONNECTION_INFORMATION *pld = (DBM_PL_XCONNECTION_INFORMATION *)payload;
    STATUS status = NOT_OK;
    XCONN_INFO *xconn_info = NULL;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessXconnectionDestroyed","CCA ProcessXconnectionDestroyed_Entered xcon %d", pld->xconnection));
    /* we cannot destroy the defaut EIT-SC source */
    if(pld->xconnection != pld->common_tables_xconnection)
    {
        xconn_info = GetDbmConnInfoByXconnection(pld->xconnection);
        /* if the X-Connection exists proceed to destroy all references to it */
        if (NULL != xconn_info)
        {
            status = OK;
            /* Deschedule tables which are currently being acquired */
            DescheduleAllTables(pld->xconnection);
            /* Update xconnection used to update global tables: NIT, BAT, etc */
            UpdateCommonTableXconnection(pld->common_tables_xconnection,FALSE);

            /* clear DB tables */
            /* SEND EVENT TO TABLES */
#ifdef VG_SESSION_SUPPORT
            (*table_cat.class->XconnectionDestroyed)(&table_cat, pld->xconnection);
#endif

            (*table_pat.class->XconnectionDestroyed)(&table_pat, pld->xconnection);
            (*table_pmt.class->XconnectionDestroyed)((TABLE *)(void *)&table_pmt, pld->xconnection);
            (*table_nit.class->XconnectionDestroyed)((TABLE *)(void *)&table_nit, pld->xconnection);
            (*table_bat.class->XconnectionDestroyed)((TABLE *)(void *)&table_bat, pld->xconnection);
            (*table_sdt.class->XconnectionDestroyed)((TABLE *)(void *)&table_sdt, pld->xconnection);
            (*table_sdta.class->XconnectionDestroyed)((TABLE *)(void *)&table_sdta, pld->xconnection);
            (*table_eit_pf.class->XconnectionDestroyed)((TABLE *)(void *)&table_eit_pf, pld->xconnection);
            (*table_eit_ref.class->XconnectionDestroyed)((TABLE *)(void *)&table_eit_ref, pld->xconnection);
#ifndef CORE_DISABLE_DVBSI
            (*table_eit_sc.class->XconnectionDestroyed)((TABLE *)(void *)&table_eit_sc, pld->xconnection);
#endif /* !CORE_DISABLE_DVBSI */
#ifdef SKEVT_B_SCHEDULE
            (*table_skevtb_sc.class->XconnectionDestroyed)((TABLE *)(void *)&table_skevtb_sc, pld->xconnection);
#endif /* SKEVT_B_SCHEDULE */

            (*table_tdt.class->XconnectionDestroyed)(&table_tdt, pld->xconnection);
            (*table_tot.class->XconnectionDestroyed)((TABLE *)(void *)&table_tot, pld->xconnection);
            (*table_pdt.class->XconnectionDestroyed)((TABLE *)(void *)&table_pdt, pld->xconnection);
            (*table_cdt.class->XconnectionDestroyed)((TABLE *)(void *)&table_cdt, pld->xconnection);

#ifdef DSMCC_USED
            (*table_dsmcc.class->XconnectionDestroyed)((TABLE *)(void *)&table_dsmcc, pld->xconnection);
#endif /* DSMCC_USED */

#ifdef OCT_USED
            (*oob_configuration_table.class->XconnectionDestroyed)((TABLE*)(void *)&oob_configuration_table, pld->xconnection);
#endif /*OCT_USED*/

#ifdef AZ_MODULE
            (*language_module_table.class->XconnectionDestroyed)((TABLE *)(void *)&language_module_table, pld->xconnection);
            (*service_module_table.class->XconnectionDestroyed)((TABLE *)(void *)&service_module_table, pld->xconnection);
            (*event_module_table.class->XconnectionDestroyed)((TABLE *)(void *)&event_module_table, pld->xconnection);
#endif  /*AZ_MODULE*/

#ifdef PPV_MULTIOFFER_SUPPORT
            (*table_moe.class->XconnectionDestroyed)((TABLE *)(void *)&table_moe, pld->xconnection);
            (*table_moo.class->XconnectionDestroyed)((TABLE *)(void *)&table_moo, pld->xconnection);
            (*table_mox.class->XconnectionDestroyed)((TABLE *)(void *)&table_mox, pld->xconnection);
            (*table_moc.class->XconnectionDestroyed)((TABLE *)(void *)&table_moc, pld->xconnection);
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
            (*table_eit_pfo.class->XconnectionDestroyed)((TABLE *)(void *)&table_eit_pfo, pld->xconnection);
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
#ifdef ENABLE_SECTION_FILTER_SUPPORT
            (*table_apit.class->XconnectionDestroyed)((TABLE *)(void *)&table_apit, pld->xconnection);
#endif

#ifdef HBBTV_AIT_SUPPORT
            (*table_ait.class->XconnectionDestroyed)((TABLE *)(void *)&table_ait, pld->xconnection);
#endif /* HBBTV_AIT_SUPPORT */

            /* Destroy the reference for this X-Connection. This has to be done after
            calling the Destroy methods. Xconnection number is necessary to know the demux number
            to deallocate the filters */
            xconn_info->xconnection = XCONNECTION_INVALID;
            /* ULive01494568 */
            xconn_info->stream_status = TS_TUNING;

/* CQ 1280608 Update TS detection state as idle on xconn destroy */
#ifdef ENABLE_SATCR_SUPPORT
            xconn_info->ts_detection_state = DBM_TSDS_IDLE;
#endif
        }
    }

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessXconnectionDestroyed","CCA ProcessXconnectionDestroyed_Exit xcon %d status 0x%X", pld->xconnection, status));

    return(status);
}

#ifndef CORE_DISABLE_DVBSI
/*******************************************************************************
*
*  Function Name :  ProcessSemsNewEitScSubTable
*  Description   :  Proccess the message DBM_EV_SEMS_NEW_EITSC_SUBTABLE
*                   sent by the DBM when a complete EIT-SC has been
*                   acquired.
*                   This function will signal a new EIT-SC sub table to
*                :  the SEMS module.
*
*  Parameters    :  void* payload
*  Changes       :
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessSemsNewEitScSubTable(void * payload)
{
  DBM_PL_SEMS_NEW_EITSC_SUBTABLE *pld = (DBM_PL_SEMS_NEW_EITSC_SUBTABLE *)payload;

  Notify_EIT_SC_Subtable_Complete(&pld->tid_extensions);

  return(OK);
}

/*******************************************************************************
*
*  Function Name :  ProcessCridNewEitScSubTable
*  Description   :  Proccess the message DBM_EV_SEMS_NEW_EITSC_SUBTABLE
*                   sent by the DBM when a complete EIT-SC has been
*                   acquired.
*                   This function will signal a new EIT-SC sub table to
*                :  the CRID Resolver  module.
*
*  Parameters    :  void* payload
*  Changes       :
*  Returns       :  STATUS
*
******************************************************************************/
static void ProcessCridNewEitScSubTable(void)
{
    CrsNotify_EIT_SC_Subtable_Complete();
}
#endif /* !CORE_DISABLE_DVBSI */

#ifdef OCT_USED
/*******************************************************************************
 *
 *  Function Name : ProcessEnableOctRegion
 *  Description   : This is the event handler function for the
 *                : DBM_EV_SET_REGION_ID event to set a region ID on the OCT
 *
 *  Parameters    : void *payload
 *  Changes       : OCT Sub-tables
 *  Returns       : void
 *
 ******************************************************************************/
static void ProcessEnableOctRegion(void *payload)
{
    if (NULL != payload)
    {
        DBM_PL_ENABLE_OCT_SUB_TABLE *pld = (DBM_PL_ENABLE_OCT_SUB_TABLE *)payload;
        (*oob_configuration_table.class->EnableOct)((TABLE*)(void *)&oob_configuration_table,
                                                    pld->region_id);
    }
}

/*******************************************************************************
 *
 *  Function Name : DBMAN_EnableOctRegion
 *  Description   : This is a DBM interface function to allow the caller to
 *                : request filtering for an OCT of the given region.
 *
 *  Parameters    : USHORT region_id
 *  Changes       : OCT Sub-tables
 *  Returns       : void
 *
 ******************************************************************************/
void DBMAN_EnableOctRegion(USHORT region_id)
{
    DBM_PL_ENABLE_OCT_SUB_TABLE pld;
    pld.region_id = region_id;

    OSQEasyPost(&pld,
                sizeof(pld),
                DBM_EV_QUEUE,
                OSGetTaskID(),
                DBM_TASK,
                DBM_EV_ENABLE_OCT_SUB_TABLE);
}

/*******************************************************************************
 *
 *  Function Name : ProcessNewOctSubTable
 *  Description   : This function is the event handler for the
 *                : DBM_EV_NEW_OCT_SUB_TABLE event.
 *
 *  Parameters    : None
 *  Changes       : OCT Sub-tables
 *  Returns       : void
 *
 ******************************************************************************/
static void ProcessNewOctSubTable(void)
{
#ifndef ENABLE_IP_MPF_SUPPORT
    NU_IP_STATUS ip_status;
#endif /* ENABLE_IP_MPF_SUPPORT */

    OCT_NewVersion();

    /* We post notification of OCT aquisition irrespective of IP aquisition. */
    OSQEasyPost(NULL, 0, APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_NEW_OCT_ACQ_NOTIFY);

    /*
        New Design :- We ask for IP status to netutils and netutils
        informs us when box goes online. Once we get IP we ask UTIL Task to resolve.
    */
#ifndef ENABLE_IP_MPF_SUPPORT
    if(NU_INVALID_CB_HANDLE == f_dbman_cb_handle )
    {
        (void)NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, DBMAN_IpStatusHandlerNotifyCB, &f_dbman_cb_handle );
    }
    else
    {
       if(OK == NUGetCurrentIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, &ip_status))
       {
            DBMAN_IpStatusHandlerNotifyCB(NU_IF_TYPE_ETHERNET_0,ip_status);
       }
    }
#else
    //TODO: Use NCM Interfaces.
#endif /* ENABLE_IP_MPF_SUPPORT */

#ifdef ENABLE_PROV_MANAGER_TEST
    IPProvManagerTest();
#endif /* ENABLE_PROV_MANAGER_TEST */
}

#ifndef ENABLE_IP_MPF_SUPPORT
/*******************************************************************************
 *
 *  Function Name : DBMAN_IpStatusHandlerNotifyCB
 *  Description   : This function is callback handler for IP status from netutils
 *                : This ask UTIL task to resolve server IP names of FQDNs
 *                : present in OCT subtable
 *
 *  Parameters    : interface_type : interface type which had IP event associated
 *                : ip_status:- current IP status of box.
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS DBMAN_IpStatusHandlerNotifyCB(NU_INTERFACE_TYPE interface_type,
                                         NU_IP_STATUS ip_status)
{
    /*We dont really care about the interface. Any interface
        once it goes online we will use the same*/

    interface_type = interface_type; /*To keep the stupid compilers mouth shut*/
    /*
      If we have a valid IP, either renewed or existing or via acquiring,
      Just resolve the OCT FQDNS
    */

    if((NU_IP_EV_IPADDR_OK == ip_status)||
       (NU_IP_EV_IPADDR_ACQUIRED ==ip_status)||
       (NU_IP_EV_IPADDR_NEW_IP == ip_status)||
       (NU_IP_EV_IPADDR_NEW_STATIC_IP == ip_status)||
       (NU_IP_EV_IPADDR_RENEWED == ip_status))
    {
        /* Post an event to Util task, to start resolving FQDNs to IPs */
        OSQEasyPost(NULL, 0, UTIL_EV_QUEUE, OSGetTaskID(), UTIL_TASK, UTIL_EV_RESOLVE_SRV_REQUEST);
    }

    return OK;
}
#endif /* ENABLE_IP_MPF_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : NewOct
 *  Description   : Post DBM_EV_NEW_OCT_SUB_TABLE to Dbman
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/

void NewOct(void)
{
    OSQEasyPost(NULL,
                0,
                DBM_EV_QUEUE,
                OSGetTaskID(),
                DBM_TASK,
                DBM_EV_NEW_OCT_SUB_TABLE);
}

#endif /* OCT_USED */

#ifndef CORE_DISABLE_DVBSI
/*******************************************************************************
 *
 *  Function Name : ProcessNewEitScMemoryTag
 *  Description   : Sets a subtables event data or synopsis
 *                  data tag to new compressed data memory tag
 *
 *  Parameters    : DBM_PL_EIT_COMP_DATA
 *  Changes       :
 *  Returns       : OK if successful, else non-zero
 *
 ******************************************************************************/
static STATUS ProcessNewEitScMemoryTag(DBM_PL_EIT_COMP_DATA *payload)
{
    EIT_NORM_DATA_HEADER *data_header = NULL;
    STATUS status = NOT_OK;
    USHORT day = 0;

    if (NULL != payload)
    {
        /*
         * CQ772137
         * Removed the last argument. No need to check the event posted is
         * for synopsis or names, as at present only name event is alone posted.
         */
        status = EitSetSubtableDataTag(&payload->service_ref,
                                       payload->start_date,
                                       (MEMORY_TAG)payload->new_data);

        if ((OK != status) &&
            (NULL != payload->new_data))
        {
            /* We are releasing the data here because huffman
             * posted this event to dbman using sync post and
             * waiting for the return status, if sync post timed
             * out huffman will not be able to get the status,
             * so handle the error case here in dbman and
             * free the data. Always return status as ok.
             * Also release the data event synopsis for 4 days, as
             * no event is posted for synopsis now.
             */

            /* CQ772137 */
            if (OK == CMIMemoryLock(payload->new_data, (void**)&data_header))
            {
                for (day = 0; day < 4; day++)
                {
                    if (data_header->day_synopsis[day] != NULL)
                    {
                        CMIMemoryRelease(&data_header->day_synopsis[day]);
                        data_header->day_synopsis[day] = NULL;
                    }
                }

                CMIMemoryUnlock(payload->new_data);
            }

            /* CQ619198
             * STB was crashing because of wrong parameter
             * passed to CMIMemoryRelease() function.
             */
            CMIMemoryRelease( &payload->new_data );

            status = OK;
        }
    }
    return (status);
}
#endif /* CORE_DISABLE_DVBSI */

/*******************************************************************************
*
*  Function Name :  GetTsRef
*  Description   :  This function will return a transport stream reference
*                :  for use by the xconnection specified.
*
*  Parameters    :  XCONNECTION xconnection
*  Changes       :  None
*  Returns       :  TRANSPORT_REF
*
******************************************************************************/
static TRANSPORT_REF *GetTsRef(XCONNECTION xconnection)
{
    XCONN_INFO *xconn_info = NULL;
    TRANSPORT_REF *ts_ref = NULL;

    xconn_info = GetDbmConnInfoByXconnection(xconnection);

    if (NULL != xconn_info)
    {
        ts_ref = &xconn_info->tsref;
    }

    return ts_ref;
}

/*******************************************************************************
 *
 *  Function Name : GetNetworkType
 *  Description   : This function tells if the current network is the home network
 *                :   or the third party network.
 *  Parameters    : XCONNECTION xconnection
 *  Changes       : none
 *  Returns       : NETWORK_TYPE
 *
 ******************************************************************************/
NETWORK_TYPE GetNetworkType(XCONNECTION xconnection)
{
#ifdef THIRD_PARTY_SERVICES
    NETWORK_TYPE nw_type = NT_INVALID;
    BOOLEAN is_home_network = FALSE;
    TRANSPORT_REF *ts_ref = GetTsRef(xconnection);

    if (ts_ref != NULL)
        {
        /*CQ01254096*/
        is_home_network = IsHomeNetwork(ts_ref->original_network_id);

        if (((FALSE == is_home_network) && (ts_ref->valid))  /* Tuning to third party service */
           || ((DBMAN_IsStepScanSearching() == TRUE) && (ts_ref->valid == FALSE) && (FALSE == dbm_step_scan_is_home_nw)) /* Scanning in third party service */
         )
        {
                nw_type = NT_OTHER_NETWORK;
        }
        else
        {
            nw_type = NT_HOME_NETWORK;
        }
    }
    return nw_type;

#else
    return NT_HOME_NETWORK;
#endif
}


/*******************************************************************************
*
*  Function Name :  InitialiseXcTransportRef
*  Description   :  This function will initialise the X-Connection transport
*                :  stream relation ships.
*
*  Parameters    :  void
*  Changes       :  dbm_xconnection
*  Returns       :  void
*
******************************************************************************/
static void InitialiseXcTransportRef(void)
{
  USHORT i;

  dbm_xconnections.common_si_tables_xconn = XCONNECTION_INVALID;

  for(i=0;i<MAX_OPEN_XCONNECTIONS;i++)
  {
/* CQ 1280608 Initialise TS detection state */
#ifdef ENABLE_SATCR_SUPPORT
    dbm_xconnections.xconn_info[i].ts_detection_state     = DBM_TSDS_IDLE;
#endif /* ENABLE_SATCR_SUPPORT */
    dbm_xconnections.xconn_info[i].xconnection = XCONNECTION_INVALID;
    dbm_xconnections.xconn_info[i].tsref.transport_stream_id = 0;
    dbm_xconnections.xconn_info[i].tsref.original_network_id = 0;
    dbm_xconnections.xconn_info[i].tsref.valid = FALSE;
    dbm_xconnections.xconn_info[i].eit_pf_available = TRUE;
    dbm_xconnections.xconn_info[i].service_id = INVALID_SERVICE_ID;
    dbm_xconnections.xconn_info[i].eitpf_timer_id = INVALID_TIMER_ID;
    /* ULive01494568 */
    dbm_xconnections.xconn_info[i].stream_status = TS_TUNING;
    memset(&dbm_xconnections.xconn_info[i].table_param, 0, sizeof(TABLE_PARAM));
  }
}


/* ULive01494568 */
/*******************************************************************************
 *
 *  Function Name : GetXconnectionTSStreamingStatus
 *  Description   : Get TS Stream status
 *  Parameters    : XCONNECTION xconnection & STATUS *ts_status
 *  Changes       : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
STATUS GetXconnectionTSStreamingStatus (XCONNECTION xconnection, STATUS *ts_status)
{
    STATUS status = NOT_OK;
    XCONN_INFO *xconn_info = NULL;

    xconn_info = GetDbmConnInfoByXconnection(xconnection);

    if(NULL != xconn_info)
    {
        *ts_status = xconn_info->stream_status;
        status     = OK;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : SetXconnectiontTSStreamingStatus
 *  Description   : Set TS Stream status
 *  Parameters    : XCONNECTION xconnection & STATUS *ts_status
 *  Changes       : Transport Stream Status
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
STATUS SetXconnectiontTSStreamingStatus (XCONNECTION xconnection, STATUS ts_status)
{
    STATUS status = NOT_OK;
    XCONN_INFO *xconn_info = NULL;

    xconn_info = GetDbmConnInfoByXconnection(xconnection);

    if(NULL != xconn_info)
    {
        xconn_info->stream_status = ts_status;
        status = OK;
    }

    return status;
}


/*******************************************************************************
*
*  Function Name :  GetCommonXconnectionNumber
*  Description   :  Returns xconnection number used to keep the si tables which
*                   are shared between all the xconnections.
*
*  Parameters    :  void
*  Changes       :  None.
*  Returns       :  XCONNECTION
*
******************************************************************************/
XCONNECTION GetCommonXconnectionNumber(void)
{
    return(dbm_xconnections.common_si_tables_xconn);
}


/*******************************************************************************
*
*  Function Name :  SetCommonXconnectionNumber
*  Description   :  Changes the xconnection number used to keep the si tables which
*                   are shared between all the xconnections.
*
*  Parameters    :  XCONNECTION xconnection
*  Changes       :  dbm_xconnection
*  Returns       :  None
*
******************************************************************************/
void SetCommonXconnectionNumber(XCONNECTION xconnection)
{
    dbm_xconnections.common_si_tables_xconn = xconnection;
}

#ifdef CORE_CONFIG_TABLE_ARRAY
/*******************************************************************************
*
*  Function Name : UpdateCommonTableXconnection
*  Description   : If the xconnection used to keep global tables updated has
*       changed, deschedule those tables, change the xconnection number,
*       and re-schedule them again with the new xconnection (new demux).
*       We have to deschedule the tables before changing the xconnection
*       number because the scheduler is going to use the xconnection number
*       to know which demux is afected.
*
*  Parameters    : XCONNECTION xconnection
*                : bool force_update: If TRUE deontes that the common table Xconnection will be
*                  updated forcefully, also descheduling and rescheduling all the required tables.
*                  This will only be done when the null ts id and null network id will be updated
*                  from received SDTA of NULL consumer Xconnection.
*
*  Changes       : Scheduler, and table structures.
*  Returns       : None.
*
******************************************************************************/
static void UpdateCommonTableXconnection(XCONNECTION xconnection,BOOLEAN force_update)
{
    XCONNECTION current_xconn = GetCommonXconnectionNumber();
    ScheduleDescheduleTableCB *deschedule_table_array = NULL;
    ScheduleDescheduleTableCB *schedule_table_array = NULL;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateCommonTableXconnection",
                                                        "CCA current_xconn %d xconnection %d force_update %s",
                                                        current_xconn,
                                                        xconnection,
                                                        ((force_update == TRUE)?"True":"False")));

    if( (force_update == TRUE) && (current_xconn != (ULONG)NULL_CONSUMER_XCONNECTION) )
    {
        return;
    }

    if((current_xconn != xconnection) || (force_update == TRUE))
    {
        if(GetThirdPartyPurchaseStatus() == TRUE)
        {
            deschedule_table_array = DescheduleTableForThirdParty;
            schedule_table_array    = ScheduleTableForThirdParty;
        }
        else
        {
            deschedule_table_array  = DescheduleTableFromConfigTable;
            schedule_table_array    = ScheduleTableFromConfigTable;
        }
        /* Deschedule all the common tables */
        ProcessTables(current_xconn, CA_Disable_CAT, deschedule_table_array);

        /* set the new X-Connection used to acquire common tables */
        SetCommonXconnectionNumber(xconnection);

        /* Re-schedule again the common tables, now with new common xconnection */
        ProcessTables(xconnection, CA_Enable_CAT, schedule_table_array);

    }
}

/*******************************************************************************
*
*  Function Name :  ProcessTables
*  Description   :  Deschedules and Schedules tables.
*
*  Parameters    :  XCONNECTION xconn,
*                   CA_DISABLEENABLE_CAT ca_cb_func,
*                   ScheduleDescheduleTableCB update_table
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
void ProcessTables(XCONNECTION xconn,
                             CA_DISABLEENABLE_CAT ca_cb_func,
                             ScheduleDescheduleTableCB update_table[])
{
    USHORT i = 0;
    TABLE_PARAM table_param;

    if (XCONNECTION_INVALID != xconn)
    {
        ca_cb_func(xconn);
        memset(&table_param, 0, sizeof(TABLE_PARAM));

        GetTableParam(xconn,&table_param);

        if( table_param.table_array_ptr != NULL )
        {
            for(i=0; i < table_param.table_array_size; i++ )
            {
                (update_table[table_param.table_array_ptr[i]])(xconn);
            }
        }

    }
}

/*******************************************************************************
*
*  Function Name :  GetTableParam
*  Description   :  Get table array pointer
*
*  Parameters    :  XCONNECTION xconnection, TABLE_PARAM* table_param
*  Changes       :  dbm_xconnection
*  Returns       :  None
*
******************************************************************************/
void GetTableParam(XCONNECTION xconn, TABLE_PARAM *table_param)
{
    XCONN_INFO *xconn_info = NULL;

    xconn_info = GetDbmConnInfoByXconnection(xconn);
    if (NULL != xconn_info)
    {
        table_param->table_array_ptr = xconn_info->table_param.table_array_ptr;
        table_param->table_array_size = xconn_info->table_param.table_array_size;
    }
}
#else /* CORE_CONFIG_TABLE_ARRAY */
/*******************************************************************************
*
*  Function Name : UpdateCommonTableXconnection
*  Description   : If the xconnection used to keep global tables updated has
*       changed, deschedule those tables, change the xconnection number,
*       and re-schedule them again with the new xconnection (new demux).
*       We have to deschedule the tables before changing the xconnection
*       number because the scheduler is going to use the xconnection number
*       to know which demux is afected.
*
*  Parameters    : XCONNECTION xconnection
*                : bool force_update: If TRUE deontes that the common table Xconnection will be
*                  updated forcefully, also descheduling and rescheduling all the required tables.
*                  This will only be done when the null ts id and null network id will be updated
*                  from received SDTA of NULL consumer Xconnection.
*
*  Changes       : Scheduler, and table structures.
*  Returns       : None.
*
******************************************************************************/
/*
    CAUTION :
        With Common Xconnection enhancement, already running recording
        xconnection can be also configured as common xconnection.
        If any handling of tables is required in NewTransportstream table
        class handler wrt to common xconnection then please consider this case also.
*/

static void UpdateCommonTableXconnection(XCONNECTION xconnection,BOOLEAN force_update)
{
    XCONNECTION current_xconn = GetCommonXconnectionNumber();

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateCommonTableXconnection",
                                                        "CCA current_xconn %d xconnection %d force_update %s",
                                                        current_xconn,
                                                        xconnection,
                                                        ((force_update == TRUE)?"True":"False")));

    /*While scheduling tables through the Null consumer xconnection, if the null ts id and null network id
        are not updated to valid values, all the subtables will be descheduled(except SDTA as we need to
        get the actual network and ts id from SDTA) as the 'ST_NO_SI_ACQUIRE' flag would be set. This may
        happen in case these ids are not updated through NIT due to delivery descriptor mismatch.

        So after updating the null ts and network id through SDTA, we need to reschedule all the tables by
        calling this function with force_update as true.*/

    if(TRUE == force_update)
    {
        if((ULONG)NULL_CONSUMER_XCONNECTION != current_xconn)
        {
            return;
        }
    }

    if ((current_xconn != xconnection) || (TRUE == force_update))
    {
        /* Deschedule all the common tables */
        if (XCONNECTION_INVALID != current_xconn)
        {
            CA_Disable_CAT(current_xconn);

#ifdef VG_SESSION_SUPPORT
            (*table_cat.class->DescheduleTable)((TABLE *)&table_cat, current_xconn);
#endif /* VG_SESSION_SUPPORT */

            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateCommonTableXconnection","Deschedule ALL Tables"));
            (*table_sdt.class->DescheduleTable)((TABLE *)(void *)&table_sdt, current_xconn);
            (*table_nit.class->DescheduleTable)((TABLE *)(void *)&table_nit, current_xconn);
            (*table_bat.class->DescheduleTable)((TABLE *)(void *)&table_bat, current_xconn);
            (*table_tdt.class->DescheduleTable)(&table_tdt, current_xconn);
            (*table_tot.class->DescheduleTable)((TABLE *)(void *)&table_tot, current_xconn);
#ifndef CORE_DISABLE_DVBSI
            (*table_eit_sc.class->DescheduleTable)((TABLE *)(void *)&table_eit_sc, current_xconn);
#endif /* !CORE_DISABLE_DVBSI */
            (*table_eit_ref.class->DescheduleTable)((TABLE *)(void *)&table_eit_ref, current_xconn);

            /* ULive00859674: (*table_dsmcc.class->DescheduleTable)((TABLE *)(void *)&table_dsmcc, current_xconn); */

            (*table_cdt.class->DescheduleTable)((TABLE *)(void *)&table_cdt, current_xconn);
            (*table_pdt.class->DescheduleTable)((TABLE *)(void *)&table_pdt, current_xconn);

#ifdef AZ_MODULE
            (*language_module_table.class->DescheduleTable)((TABLE *)(void *)&language_module_table, current_xconn);
            (*service_module_table.class->DescheduleTable)((TABLE *)(void *)&service_module_table, current_xconn);
            (*event_module_table.class->DescheduleTable)((TABLE *)(void *)&event_module_table, current_xconn);
#endif  /*AZ_MODULE*/

#ifdef OCT_USED
            (*oob_configuration_table.class->DescheduleTable)((TABLE*)(void *)&oob_configuration_table, current_xconn);
#endif /* OCT_USED */

#ifdef PPV_MULTIOFFER_SUPPORT
            (*table_moe.class->DescheduleTable)((TABLE *)(void *)&table_moe, current_xconn);
            (*table_moo.class->DescheduleTable)((TABLE *)(void *)&table_moo, current_xconn);
            (*table_moc.class->DescheduleTable)((TABLE *)(void *)&table_moc, current_xconn);
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
            (*table_eit_pfo.class->DescheduleTable)((TABLE *)(void *)&table_eit_pfo, current_xconn);
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
#ifdef ENABLE_DATA_SERVICE
            DeScheduleAllDataServiceTables(current_xconn);
#endif /* ENABLE_DATA_SERVICE */
#ifdef SKEVT_B_SCHEDULE
            (*table_skevtb_sc.class->DescheduleTable)((TABLE *)(void *)&table_skevtb_sc, current_xconn);
#endif

        }

        /* set the new X-Connection used to acquire common tables */
        /* used by NIT, BAT, TDT, TOT, CDT, DSMCC, EIT-SCH and EIT-REF */
        SetCommonXconnectionNumber(xconnection);

        /* Re-schedule again the common tables, now with new common xconnection */
        if (XCONNECTION_INVALID != xconnection)
        {
            CA_Enable_CAT(xconnection);

#ifdef VG_SESSION_SUPPORT
            (*table_cat.class->ScheduleTable)((TABLE *)&table_cat, xconnection);
#endif /* VG_SESSION_SUPPORT */

            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateCommonTableXconnection","Schedule ALL Tables"));
            (*table_tdt.class->ScheduleTable)(&table_tdt, xconnection);
            (*table_sdt.class->ScheduleTable)((TABLE *)(void *)&table_sdt, xconnection);
            (*table_nit.class->ScheduleTable)((TABLE *)(void *)&table_nit, xconnection);
            (*table_bat.class->ScheduleTable)((TABLE *)(void *)&table_bat, xconnection);
            (*table_tot.class->ScheduleTable)((TABLE *)(void *)&table_tot, xconnection);
            /*
            ULive00859674
            (*table_dsmcc.class->ScheduleTable)((TABLE *)(void *)&table_dsmcc, xconnection);
            */
            (*table_cdt.class->ScheduleTable)((TABLE *)(void *)&table_cdt, xconnection);
            (*table_pdt.class->ScheduleTable)((TABLE *)(void *)&table_pdt, xconnection);
#ifdef AZ_MODULE
            (*language_module_table.class->ScheduleTable)((TABLE *)(void *)&language_module_table, xconnection);
            (*service_module_table.class->ScheduleTable)((TABLE *)(void *)&service_module_table, xconnection);
            (*event_module_table.class->ScheduleTable)((TABLE *)(void *)&event_module_table, xconnection);
#endif  /*AZ_MODULE*/

#ifdef OCT_USED
            (*oob_configuration_table.class->ScheduleTable)((TABLE*)(void *)&oob_configuration_table, xconnection);
#endif /* OCT_USED */

#ifdef PPV_MULTIOFFER_SUPPORT
            (*table_moe.class->ScheduleTable)((TABLE *)(void *)&table_moe, xconnection);
            (*table_moo.class->ScheduleTable)((TABLE *)(void *)&table_moo, xconnection);
            (*table_moc.class->ScheduleTable)((TABLE *)(void *)&table_moc, xconnection);
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef EITSC_FAST_LOAD
            if (EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
            {
                if (TRUE != dbm_step_scan_running)
                {
                    /* CQ 881507 */
                    /* Clear the EIT timer and set it */
                    SetEITFastLoadTimer();
                }
                EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,  "UpdateCommonTableXconnection", "Schedule PF and start the timer to schedule EIT_SC"));
                (*table_eit_ref.class->ScheduleTable)((TABLE *)(void *)&table_eit_ref, xconnection);
            }
            else
            {
#ifndef CORE_DISABLE_DVBSI
                (*table_eit_sc.class->ScheduleTable)((TABLE *)(void *)&table_eit_sc, xconnection);
#endif /* !CORE_DISABLE_DVBSI */
                (*table_eit_ref.class->ScheduleTable)((TABLE *)(void *)&table_eit_ref, xconnection);
            }
#else
#ifndef CORE_DISABLE_DVBSI /* Flash is used in CDB only currently: Need to check how to separaate in future */
            /* No need to check dbm tsref->valid here, as schedule request will be validated in ScheduleTable() */
            if(EitScGetFlashState()!= FLASH_ACCESSING)
            {
                (*table_eit_sc.class->ScheduleTable)((TABLE *)(void *)&table_eit_sc, xconnection);
            }
#endif /* !CORE_DISABLE_DVBSI */
            (*table_eit_ref.class->ScheduleTable)((TABLE *)(void *)&table_eit_ref, xconnection);
#endif /* EITSC_FAST_LOAD */
/* CQ 1477442: MiniGuide feature */
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
            (*table_eit_pfo.class->ScheduleTable)((TABLE *)(void *)&table_eit_pfo, xconnection);
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
#ifdef ENABLE_DATA_SERVICE
            ScheduleAllDataServiceTables(xconnection);
#endif /* ENABLE_DATA_SERVICE */
#ifdef SKEVT_B_SCHEDULE
            (*table_skevtb_sc.class->ScheduleTable)((TABLE *)(void *)&table_skevtb_sc, xconnection);
#endif

        }
    }
}
#endif /* CORE_CONFIG_TABLE_ARRAY */

/*******************************************************************************
*
*  Function Name : GetXconnectionByIndex
*  Description   : Function to obtain the number of all the xconnection
*                  that are running. It returns the xconnection number of the given
*                  index according to the array inside dbm_xconnections.
*
*  Parameters    : USHORT xconn_index
*  Changes       : None.
*  Returns       : XCONNECTION
*
******************************************************************************/
XCONNECTION GetXconnectionByIndex(USHORT xconn_index)
{
  return(dbm_xconnections.xconn_info[xconn_index].xconnection);
}

/*******************************************************************************
*
*  Function Name : GetXconnectionIndex
*  Description   : Function to obtain the index of the given xconnection
*
*  Parameters    : XCONNECTION
*  Changes       : None.
*  Returns       : USHORT
*
******************************************************************************/
USHORT GetXconnectionIndex(XCONNECTION xconnection)
{
    USHORT i;

    for(i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
    {
        if (dbm_xconnections.xconn_info[i].xconnection == xconnection)
        {
            break;
        }
    }
    /* Not found:we will be returning index value as  MAX_OPEN_XCONNECTIONS */
    return (i);
}

#ifdef PSEUDO_PF
/*******************************************************************************
*
*  Function Name : GetDbmConnByTsRef
*  Description   : Function to obtain the index of the given xconnection
*
*  Parameters    : TRANSPORT_REF
*  Changes       : None.
*  Returns       : XCONN_INFO
*
******************************************************************************/
static XCONN_INFO *GetDbmConnByTsRef(USHORT original_network_id, USHORT transport_stream_id, USHORT *i)
{
    USHORT temp_index = *i;

    while(temp_index < MAX_OPEN_XCONNECTIONS)
    {
        if (dbm_xconnections.xconn_info[temp_index].tsref.original_network_id == original_network_id &&
            dbm_xconnections.xconn_info[temp_index].tsref.transport_stream_id == transport_stream_id)
        {
            *i = temp_index + 1;
            return (&dbm_xconnections.xconn_info[temp_index]);
        }
        temp_index++;
    }
    /* Not found if we get here, return NULL */
    return (NULL);
}

/*******************************************************************************
*
*  Function Name : GetDbmEitpfAvailable
*  Description   : Function to obtain the eit_pf_available flag of the given xconnection
*
*  Parameters    : XCONNECTION
*  Changes       : None.
*  Returns       : BOOLEAN
*
******************************************************************************/
BOOLEAN GetDbmEitpfAvailable(XCONNECTION xconnection)
{
    BOOLEAN eit_pf_available = FALSE;
    XCONN_INFO *xconn_info = NULL;

    if (XCONNECTION_INVALID != xconnection)
    {

        xconn_info = GetDbmConnInfoByXconnection(xconnection);
        if (NULL != xconn_info)
        {
            eit_pf_available = xconn_info->eit_pf_available;
        }
    }
    return (eit_pf_available);
}

#endif  /*(defined(PSEUDO_PF))*/

/*******************************************************************************
 *
 *  Function Name : GetDemuxDeviceNum
 *  Description   : Resolves an X-Connection into a demux DEVICE_NO.
 *
 *  Parameters  :
 *      XCONNECTION xconnection
 *  Changes     : None.
 *  Returns     : DEVICE_NO
 *
 ******************************************************************************/
DEVICE_NO GetDemuxDeviceNum(XCONNECTION xconnection)
{
    XCONNTYPE xconntype;
    XCONN_INFO  *xconn_info = NULL;
    DEVICE_NO   demux_number = 0;

    xconn_info = GetDbmConnInfoByXconnection(xconnection);
    if (NULL != xconn_info)
    {
        demux_number = xconn_info->demux_no;
    }
    else
    {
    XCGetXconnType(xconnection,&xconntype);
   if(XCONNTYPE_PLAYBACK == xconntype)
   {
            demux_number = demux_no;
   }
    }

    return demux_number;
}

/*******************************************************************************
 *
 *  Function Name : DescheduleAllTables
 *  Description   : Utility function to deschedule all tables for an xconnection
 *
 *  Parameters  : XCONNECTION xconnection
 *
 *  Changes     :
 *  Returns     :
 *
 ******************************************************************************/
static void DescheduleAllTables(XCONNECTION xconnection)
{
    /* Deschedule all the tables */
    scheduler.class->DescheduleAllSubTables(xconnection);

    /* NOTE:
    ** OOBfilter may need this handling to deschedule there tables
    */
}


/*******************************************************************************
 *
 *  Function Name : ProcessAddSupplementarySection
 *  Description   : This function will attempt to force a sub-table section
 *                : into the database
 *
 *  Parameters    : DBM_PL_ADD_SUPPLEMENTARY_SECTION *payload
 *  Changes       :
 *  Returns       : STATUS OK/ERROR
 *
 ******************************************************************************/
static STATUS ProcessAddSupplementarySection(DBM_PL_ADD_SUPPLEMENTARY_SECTION *payload)
{
    STATUS status = ERROR;

    if(NULL != payload)
    {
        status = AddSupplementarySection((SECTION *)payload->section, payload->xconnection);
    }

    return (status);
}


#ifdef PSEUDO_PF
/*******************************************************************************
 *
 *  Function Name : ProcessGenerateEitPf
 *  Description   : EIT PF timer has expired so the next event must be starting.
 *                  Therefore generate a new EIT PF.
 *  Parameters    : void* payload - contains timer id
 *  Changes       : Nothing
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS ProcessGenerateEitPf(void* payload)
{
    EV_PL_TIMER_TIMEOUT *timer = payload;
    USHORT indx;

    EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessGenerateEitPf", "EIT_PF_DEBUG"));

    for (indx = 0; indx != MAX_OPEN_XCONNECTIONS; indx++)
    {
        /* check if this is our timer */
        if (timer->TimerId == dbm_xconnections.xconn_info[indx].eitpf_timer_id)
        {
            EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessGenerateEitPf", "EIT_PF_DEBUG timer expired, service %u, xconn %u", dbm_xconnections.xconn_info[indx].service_id, dbm_xconnections.xconn_info[indx].xconnection));
            /* reset timer here, as we will be setting it again while creating pseduopf  */
            dbm_xconnections.xconn_info[indx].eitpf_timer_id = INVALID_TIMER_ID;

            /* generate updated eit pf */
            CreatePseudoEitPfFromSchedule(&dbm_xconnections.xconn_info[indx]);

            break;
        }
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CreatePseudoEitPf
 *  Description   : Creates a pseudo EIT PF with the specified parameters
 *
 *  Parameters    : SERVICE_REF service - current service
 *                  USHORT event_id     - current event
 *                  GENRE_SCH_GRID_EVENT *grid_event - event details
 *                  UBYTE *event_description - synopsis
 *  Changes       : Nothing
 *  Returns       : OK or NOT_OK if we couldn't get a section buffer
 *
 ******************************************************************************/
static STATUS CreatePseudoEitPf(SERVICE_REF service, const GENRE_SCH_GRID_EVENT *grid_event, const UBYTE *event_description, XCONNECTION xconnection,UBYTE section_number, UBYTE last_section_number)
{
    static UBYTE eitpf_version_number = 0;

    DBM_PL_ADD_SUPPLEMENTARY_SECTION pld = {0};
    UBYTE *section_data = NULL;
    USHORT event_name_length = 0;
    USHORT text_length = 0;
    USHORT section_length = 0;
    USHORT section_buffer_length = 0;
    USHORT desc_length_index = 0;
    USHORT desc_loop_len_index = 0;
    USHORT desc_loop_length = 0;
    STATUS status = NOT_OK;
    ULONG private_data_desc = NDS_PRIVATE_DATA_SPECIFIER;

    pld.xconnection = xconnection;

    /* may get section memory leak if we do this - subtablesectionacquired()
       does not free the section if it is flagged as new but isn't! */
    /* set version number to version number of EIT sched subtable
       that we have got the info from in the first place */

    /* get a section buffer then create an EIT PF section */
    (void)DvbStringLength((grid_event->event_name), &event_name_length);
    (void)DvbStringLength((event_description), &text_length);

    section_buffer_length = LEN_SEC_START + EIT_PF_BASIC_SEC_LENGTH + SHORT_EVENT_BASIC_DESC_LEN +
                     event_name_length + text_length + PARENTAL_RATING_LEN + CONTENT_LEN + PRIVATE_DATA_LEN + LEN_CRC;

#ifdef ENABLE_MHSI_SUPPORT
    /* event_name and event description text will need DVB prefix  */
    section_buffer_length += (LEN_DVB_PREFIX + LEN_DVB_PREFIX);
#endif

    /*CQ 882883 - separating the section memory pool from the existing section memory pool*/
    if(GetSupplementarySectionBuffer(section_buffer_length,
                            &section_data,
                            &pld.section) == OK)
    {
        USHORT i = 0;

        /* check for wrap of version number */
        if ( 0 == section_number )
        {
        if(MAX_VERSION_NUMBER == eitpf_version_number)
        {
            eitpf_version_number = 0;
        }
        else
        {
            eitpf_version_number++;
            }
        }

        /* table id & section length */
        section_data[i++] = TID_EIT_PF_ACTUAL;
        /* section length to be filled later after CRC */
        section_data[i++] = 0;
        section_data[i++] = 0;
        /* service id */
        section_data[i++] = MSB_ONLY(service.service_id);
        section_data[i++] = LSB_ONLY(service.service_id);
        /* version number & current_next indicator */
        section_data[i++] = (UBYTE)(0xC0 |
                                    eitpf_version_number << 1 |
                                    0x01);
        /* section number */
        section_data[i++] = section_number;
        /* last section number */
        section_data[i++] = last_section_number;
        /* transport stream id */
        section_data[i++] = MSB_ONLY(service.transport_stream_id);
        section_data[i++] = LSB_ONLY(service.transport_stream_id);
        /* original network id */
        section_data[i++] = MSB_ONLY(service.original_network_id);
        section_data[i++] = LSB_ONLY(service.original_network_id);
        /* segment last section number */
        section_data[i++] = 0;
        /* last table id */
        section_data[i++] = TID_EIT_PF_ACTUAL;
        /* event id */
        section_data[i++] = MSB_ONLY(grid_event->event_id);
        section_data[i++] = LSB_ONLY(grid_event->event_id);
        /* start day & time */
        section_data[i++] = MSB_ONLY(grid_event->event_start_day);
        section_data[i++] = LSB_ONLY(grid_event->event_start_day);
        i += BinaryToBcdTime(grid_event->event_start_time, &section_data[i]);
        /* duration */
        i += BinaryToBcdTime(grid_event->event_duration, &section_data[i]);
        /* running status & free CA mode & descriptors loop length */
        desc_loop_len_index = i;
        section_data[i++] = 0;
        section_data[i++] = 0;

        /**************************/
        /* SHORT EVENT DESCRIPTOR */
        /**************************/
        section_data[i++] = (UBYTE)DT_SHORT_EVENT;
        desc_length_index = i++;
        /* ISO 639 language */
        section_data[i++] = (UBYTE)((g_preferred_storage.language & 0x00FF0000 )>> BITS_IN_SHORT);
        section_data[i++] = (UBYTE)((g_preferred_storage.language & 0x0000FF00 )>> BITS_IN_BYTE);
        section_data[i++] = (UBYTE) (g_preferred_storage.language & 0x000000FF);
#ifdef ENABLE_MHSI_SUPPORT
        /* event name length */
        section_data[i++] = (UBYTE)(event_name_length + LEN_DVB_PREFIX);
        section_data[i++] = (UBYTE)DVB_UTF8_PRE; // as MHSI data is always in utf8 format
        /* event name */
        memcpy(&section_data[i], grid_event->event_name, event_name_length);
        i += section_data[i-2];
#else
        /* event name length */
        section_data[i++] = (UBYTE)event_name_length;
        /* event name */
        memcpy(&section_data[i], grid_event->event_name, event_name_length);
        i += section_data[i-1];
#endif

#ifdef ENABLE_MHSI_SUPPORT
        /* text length (event description) */
        section_data[i++] = (UBYTE)(text_length + LEN_DVB_PREFIX);
        section_data[i++] = (UBYTE)DVB_UTF8_PRE; // as MHSI data is always in utf8 format
        memcpy(&section_data[i], event_description, text_length);
        i += section_data[i-2];
#else
        /* text length (event description) */
        section_data[i++] = (UBYTE)text_length;
        memcpy(&section_data[i], event_description, text_length);
        i += section_data[i-1];
#endif
        /* now go back and fill in descriptor length */
        section_data[desc_length_index] = (UBYTE)(i - (desc_length_index + 1));

        /******************************/
        /* PARENTAL RATING DESCRIPTOR */
        /******************************/
        section_data[i++] = (UBYTE)DT_PARENTAL_RATING;
        /* descriptor length */
        section_data[i++] = PARENTAL_RATING_DESC_LEN;
        /* country code */
        section_data[i++] = (UBYTE)((g_preferred_storage.country & 0x00FF0000 )>> BITS_IN_SHORT);
        section_data[i++] = (UBYTE)((g_preferred_storage.country & 0x0000FF00 )>> BITS_IN_BYTE);
        section_data[i++] = (UBYTE) (g_preferred_storage.country & 0x000000FF);
        /* rating */
        section_data[i++] = grid_event->event_rating;

        /*CQ2073857: The private data desc should be added and should precede the
        content descriptor so that content nibble of the content desc can be processed
        based on this.*/
        if ((core_config_params.ignore_nds_private_data_specifier == FALSE)
            && (grid_event->event_content != 0))
        {
            /**********************/
            /* PRIVATE DATA DESCRIPTOR */
            /**********************/
            section_data[i++] = (UBYTE)DT_PRIVATE_DATA_SPECIFIER;
            /* descriptor length */
            section_data[i++] = PRIVATE_DATA_DESC_LEN;
            /*descriptor value*/
            section_data[i++] = (UBYTE)((private_data_desc & 0xFF000000 )>> BITS_IN_THREE_BYTES);
            section_data[i++] = (UBYTE)((private_data_desc & 0x00FF0000 )>> BITS_IN_SHORT);
            section_data[i++] = (UBYTE)((private_data_desc & 0x0000FF00 )>> BITS_IN_BYTE);
            section_data[i++] = (UBYTE) (private_data_desc & 0x000000FF);
        }

        /**********************/
        /* CONTENT DESCRIPTOR */
        /**********************/
        section_data[i++] = (UBYTE)DT_CONTENT;
        /* descriptor length */
        section_data[i++] = CONTENT_DESC_LEN;
        /* content nibbles - genre */
        section_data[i++] = grid_event->event_genre;
        /* user nibbles - content */
        section_data[i++] = grid_event->event_content;

        /* now go back and update descriptor loop length */
        desc_loop_length = i - (desc_loop_len_index + 2);
        /* running_status & free_CA_mode set to 0 */
        section_data[desc_loop_len_index] = (MSB_ONLY(desc_loop_length) & SI_LOWER_NIBBLE_MASK);
        section_data[desc_loop_len_index + 1] = LSB_ONLY(desc_loop_length);

        /* CRC - this is not checked */
        section_data[i++] = 0;
        section_data[i++] = 0;
        section_data[i++] = 0;
        section_data[i++] = 0;

        /* fill section length now */

        section_length = (i - LEN_SEC_START);
        section_data[1] = SI_UPPER_NIBBLE_MASK |
                            (MSB_ONLY(section_length) &
                             SI_LOWER_NIBBLE_MASK);
        section_data[2] = LSB_ONLY(section_length);


        /* add section to EIT PF subtable - NOTE: post sync is not used as
         * this function may be called in the context of the DB Manager e.g.
         * when EIT SCH arrives
         */
        OSQEasyPost(&pld,
                    sizeof(pld),
                    DBM_EV_QUEUE,
                    OSGetTaskID(),
                    DBM_TASK,
                    DBM_EV_ADD_SUPPLEMENTARY_SECTION);

        status = OK;
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : IsEventChanged
 *  Description   : compares grid event information
 *
 *  Parameters    : grid_event, pseudo_pf_event
 *  Changes       : nothing
 *  Returns       : TRUE, if there is any change
 *                      FALSE, if there is no change
 *
 ******************************************************************************/
static BOOLEAN IsEventChanged(GENRE_SCH_GRID_EVENT grid_event, GENRE_SCH_GRID_EVENT pseudo_pf_event)
{
    BOOLEAN ret_status = FALSE;

    if((grid_event.event_start_time != pseudo_pf_event.event_start_time)
       ||(grid_event.event_duration != pseudo_pf_event.event_duration)
       ||(grid_event.event_start_day != pseudo_pf_event.event_start_day)
       ||(grid_event.event_id != pseudo_pf_event.event_id)
       ||(grid_event.event_genre != pseudo_pf_event.event_genre)
       ||(grid_event.event_content != pseudo_pf_event.event_content)
       ||(grid_event.event_rating != pseudo_pf_event.event_rating)
       )
    {
        ret_status = TRUE;
    }
    return(ret_status);
}

/*******************************************************************************
 *
 *  Function Name : CheckForChangeInPFData
 *  Description   : compares already stored Pseudo EIT PF information and EIT SCH
 *
 *  Parameters    : grid_Event, synopsis, pseudo pf event data
 *  Changes       : Nothing
 *  Returns       : TRUE, if there is any change
 *                  FALSE, if there is no change
 ******************************************************************************/
BOOLEAN CheckForChangeInPFEvent(GENRE_SCH_GRID_EVENT *grid_event, GENRE_SCH_GRID_EVENT *pseudo_pf_event,
                                  UBYTE *curr_grd_synp, UBYTE *following_grd_synp, UBYTE *pseudo_curr_synp, UBYTE *pseudo_following_synp)
{
    BOOLEAN is_changed = FALSE;

    if( (TRUE == IsEventChanged(grid_event[SI_PRESENT_EVENT], pseudo_pf_event[SI_PRESENT_EVENT]))
       ||(TRUE == IsEventChanged(grid_event[SI_FOLLOWING_EVENT], pseudo_pf_event[SI_FOLLOWING_EVENT]))
       || ( ((memcmp((void *)grid_event[SI_PRESENT_EVENT].event_name, (void *)pseudo_pf_event[SI_PRESENT_EVENT].event_name, MAX_EVENT_NAME_SIZE) != 0)
             || (memcmp((void *)grid_event[SI_FOLLOWING_EVENT].event_name, (void *)pseudo_pf_event[SI_FOLLOWING_EVENT].event_name, MAX_EVENT_NAME_SIZE) != 0)
             || (memcmp((void *)curr_grd_synp, (void *)pseudo_curr_synp, SYNOPSIS_MAX_SIZE) != 0)
             ||(memcmp((void *)following_grd_synp, (void *)pseudo_following_synp, SYNOPSIS_MAX_SIZE) != 0))
          ))
    {
       is_changed = TRUE;
    }

    return (is_changed);
}

/*******************************************************************************
 *
 *  Function Name : CreatePseudoEitPfFromSchedule
 *  Description   : Creates an EIT PF section using EIT SCH and the current time
 *
 *  Parameters    : None
 *  Changes       : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/
/*CQ 764765*/
static void CreatePseudoEitPfFromSchedule(XCONN_INFO *p_xconn_info)
{
    GENRE_SCH_GRID_EVENT grid_event[2];
    DVB_EVENT_REF dvb_event_ref;
    SERVICE_REF service_ref;
    NDS_TIME current_time = {0};
    STATUS time_status = ERROR;
    STATUS present_event_sched_status = NOT_OK;
    STATUS following_event_sched_status = NOT_OK;
    LONG difference = 0;
    UBYTE acq_num_events = 0;
    UBYTE req_num_events = 0;
    UBYTE event_name[2][MAX_EVENT_NAME_SIZE] = {{0}};
    UBYTE event_description[2][SYNOPSIS_MAX_SIZE] = {{0}};
    UBYTE present_synp_len = SYNOPSIS_MAX_SIZE;
    UBYTE following_synp_len = SYNOPSIS_MAX_SIZE;
    UBYTE count = 0;
    GENRE_SCH_GRID_EVENT pseudo_pf_event[2] = {{0}};
    UBYTE pseudopf_ev_descr[2][SYNOPSIS_MAX_SIZE] = {{0}};
    UBYTE pseudopf_ev_name[2][MAX_EVENT_NAME_SIZE] = {{0}};
    STATUS status;
    BOOLEAN eitsc_update_data_unchanged = FALSE;
#ifdef IP_CMDC_SI_CLIENT
    BOOLEAN is_nwf_service = FALSE;
    USHORT present_synpopsis_len = SYNOPSIS_MAX_SIZE;
    USHORT following_synpopsis_len = SYNOPSIS_MAX_SIZE;
#endif /* IP_CMDC_SI_CLIENT */

#if defined (ENABLE_IBSI_SUPPORT) && defined (ENABLE_EMD_SUPPORT)
    USHORT                  req_start_day = 0;
    ULONG                   req_start_time = 0;
    UBYTE                   temp_num_events = 1;
    GENRE_SCH_GRID_EVENT    temp_grid_event = {0};
    NDS_TIME                temp_time;
#endif /* ENABLE_IBSI_SUPPORT */

    EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreatePseudoEitPfFromSchedule",
        "EIT_PF_DEBUG service %u, xconn %u", p_xconn_info->service_id, p_xconn_info->xconnection));
    service_ref.original_network_id = p_xconn_info->tsref.original_network_id;
    service_ref.transport_stream_id = p_xconn_info->tsref.transport_stream_id;
    service_ref.service_id = p_xconn_info->service_id;

    /* get the current time */
    time_status = GetUtcNdsCurrentTime(&current_time);

    if(OK == time_status)
    {
        for (count = 0; count < 2; count++)
        {
            event_name[count][0] = 0;
            grid_event[count].event_start_day  = current_time.mjd;
            grid_event[count].event_start_time = current_time.mutc;
            grid_event[count].event_name = event_name[count];
            grid_event[count].event_rating = 0;
            grid_event[count].event_genre = 0;
            grid_event[count].event_content = 0;
            pseudo_pf_event[count].event_name = pseudopf_ev_name[count];
        }

        req_num_events = 1; /* No., of events required */

/* Case 1: When EMD is off
        Case 1A: MHSI is off: DVBSI_SchEventServiceGroup is implemented in core_4_0 which gets the information from legacy EIT-SC structure/ram memory.
        Case 1B: MHSI is on: DVBSI_SchEventServiceGroup is implemented in core_4_0 which re-directs the request to qc module of mhsi.
    Case 2: When EMD is on
        DVBSI_SchEventServiceGroup is implemented in data_provider, it reads the data from event database which is as per EVO-DB schema.
    Case 3: When EMD is on & MHSI is on: This is the case we are trying to address in the #if part. Since the same function(DVBSI_SchEventServiceGroup) is already implemented in 2 different ways case 3 will lead to conflicts. To reduce the overall change in the stack, a new compile switch is added for this particular case.
    This way, all the variations of EIT-SC can be handled.
*/
#if defined (ENABLE_IBSI_SUPPORT) && defined (ENABLE_EMD_SUPPORT)
        req_start_day = grid_event[SI_PRESENT_EVENT].event_start_day;
        req_start_time = grid_event[SI_PRESENT_EVENT].event_start_time;
        present_event_sched_status = ExtractMHSIEventInformation(&service_ref, MAX_EVENT_NAME_SIZE, &grid_event[SI_PRESENT_EVENT], &req_num_events);

        if((req_num_events == 1) && ((req_start_day < grid_event[0].event_start_day) ||
            ((req_start_day == grid_event[0].event_start_day) &&
             (req_start_time < grid_event[0].event_start_time))))
        {
            /* Requirement is for Current event, but current event is hole,
            it would have got a nearby future event.
            Thus change the status and number of events to 0 */
            req_num_events = 0;
            present_event_sched_status = WARN_EVENT_NOT_AVAILABLE;
        }

        req_start_day = grid_event[SI_FOLLOWING_EVENT].event_start_day;
        req_start_time = grid_event[SI_FOLLOWING_EVENT].event_start_time;
        acq_num_events += req_num_events;
        req_num_events = 1; /* Always reset to 1, since it might have updated on the previous call on failure case */

        /* Get first event with application given start date and time,
         * if there is no current event(hole), the event got is a future (get based on num_events requested)
         * if first event event is a valid current event, get future/following events with grid_event[0]+duration */

        temp_grid_event = (&grid_event[SI_FOLLOWING_EVENT])[0];
        following_event_sched_status = ExtractMHSIEventInformation(&service_ref, MAX_EVENT_NAME_SIZE, &temp_grid_event, &temp_num_events);
        if ((OK == following_event_sched_status) && (temp_num_events > 0))
        {
            /* Check whether the obtained event is following since current event is hole */
            if ((req_start_day < temp_grid_event.event_start_day) ||
                    ((req_start_day == temp_grid_event.event_start_day) &&
                     (req_start_time < temp_grid_event.event_start_time)))
            {
                if (req_num_events > 1)
                {
                    following_event_sched_status = ExtractMHSIEventInformation(&service_ref, MAX_EVENT_NAME_SIZE, &grid_event[SI_FOLLOWING_EVENT], &req_num_events);
                }
                else
                {
                    /* Since required event is one following and it is been already aquired if it comes here, so no query again */
                    (&grid_event[SI_FOLLOWING_EVENT])[0] = temp_grid_event;
                    req_num_events = temp_num_events;
                }
            }
            else
            {
                /* Query again with current event's end time as start time to obtain following events */
                temp_time.mjd = temp_grid_event.event_start_day;
                temp_time.mutc = temp_grid_event.event_start_time;
                (void)AddSecondsToNdsTime(&temp_time, (LONG)temp_grid_event.event_duration);
                grid_event[SI_FOLLOWING_EVENT].event_start_day = temp_time.mjd;
                grid_event[SI_FOLLOWING_EVENT].event_start_time = temp_time.mutc;
                following_event_sched_status = ExtractMHSIEventInformation(&service_ref, MAX_EVENT_NAME_SIZE, &grid_event[SI_FOLLOWING_EVENT], &req_num_events);
            }
        }
        else
        {
            req_num_events = temp_num_events;
        }
#else
        present_event_sched_status = DVBSI_SchEventServiceGroup(&service_ref, SI_PRESENT_EVENT, MAX_EVENT_NAME_SIZE, &grid_event[SI_PRESENT_EVENT], &req_num_events, TRUE);

        /* req_num_events is set as 0 on the above call on failure case. On success
                  case it will be the number of events acquired, and here it is 1 */
        acq_num_events += req_num_events;
        req_num_events = 1; /* Always reset to 1, since it might have updated on the previous call on failure case */

        if(present_event_sched_status == OK)
        {
           dvb_event_ref.original_network_id = p_xconn_info->tsref.original_network_id;
           dvb_event_ref.transport_stream_id = p_xconn_info->tsref.transport_stream_id;
           dvb_event_ref.service_id = p_xconn_info->service_id;
           dvb_event_ref.event_id = grid_event[SI_PRESENT_EVENT].event_id;
           /* get the event description */

#ifdef IP_CMDC_SI_CLIENT
            if(OK == IsServiceAvailableInCAL(&service_ref))
            {
                is_nwf_service = TRUE;

                (void)Cal_GetInbandEventDescription(&dvb_event_ref,
                                                    event_description[SI_PRESENT_EVENT],
                                                    &present_synpopsis_len);
            }
            else
#endif /* IP_CMDC_SI_CLIENT */
            {
           (void)DVBSI_SchEventDescription(&dvb_event_ref,
                                  &current_time,
                                  event_description[SI_PRESENT_EVENT],
                                  &present_synp_len,
                                  TRUE);
            }
        }

        following_event_sched_status = DVBSI_SchEventServiceGroup(&service_ref, SI_FOLLOWING_EVENT, MAX_EVENT_NAME_SIZE, &grid_event[SI_FOLLOWING_EVENT], &req_num_events, TRUE);

        if (following_event_sched_status == OK)
        {
            /* Since we have the following event,
             * lets get the event description (synopsis) as well */

            acq_num_events += req_num_events;
            /* Get following event synopsis */
            dvb_event_ref.event_id = grid_event[SI_FOLLOWING_EVENT].event_id;

#ifdef IP_CMDC_SI_CLIENT
            if(TRUE == is_nwf_service)
            {
                (void)Cal_GetInbandEventDescription(&dvb_event_ref,
                                                    event_description[SI_FOLLOWING_EVENT],
                                                    &following_synpopsis_len);
            }
            else
#endif /* IP_CMDC_SI_CLIENT */
            {
            (void)DVBSI_SchEventDescription(&dvb_event_ref,
                            &current_time,
                            event_description[SI_FOLLOWING_EVENT],
                            &following_synp_len,
                            TRUE);
            }
        }
#endif /* (ENABLE_IBSI_SUPPORT) &&  (ENABLE_EMD_SUPPORT) */
        status = ExtractPFInfo(service_ref, &pseudo_pf_event[SI_PRESENT_EVENT], pseudopf_ev_descr[SI_PRESENT_EVENT], SI_PRESENT_EVENT, p_xconn_info->xconnection);
        if(status == OK)
        {
             status = ExtractPFInfo( service_ref,
                                                  &pseudo_pf_event[SI_FOLLOWING_EVENT],
                                                  pseudopf_ev_descr[SI_FOLLOWING_EVENT],
                                                  SI_FOLLOWING_EVENT,
                                                  p_xconn_info->xconnection);
        }
        if(OK != status)
        {
           EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreatePseudoEitPfFromSchedule",
                       "EIT_PF_DEBUG ExtractPFInfo Failed,return status 0x%X", status));
        }

        if((OK != status)
           || (TRUE == CheckForChangeInPFEvent(grid_event, pseudo_pf_event, event_description[SI_PRESENT_EVENT],
            event_description[SI_FOLLOWING_EVENT], pseudopf_ev_descr[SI_PRESENT_EVENT], pseudopf_ev_descr[SI_FOLLOWING_EVENT]))
           )
        {
            if (present_event_sched_status == OK)
            {
                EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreatePseudoEitPfFromSchedule",
                    "EIT_PF_DEBUG Got EIT SC - CREATE EVENT service %u, xconn %u event id %d acq_num_events: %d",
                    p_xconn_info->service_id, p_xconn_info->xconnection, grid_event[SI_PRESENT_EVENT].event_id, acq_num_events));

                if (CreatePseudoEitPf(service_ref, &grid_event[SI_PRESENT_EVENT], event_description[SI_PRESENT_EVENT], p_xconn_info->xconnection, 0, acq_num_events-1) == OK)
                {
                    /* now Create following section if the following event is present */
                    if (following_event_sched_status == OK)
                    {
                        EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreatePseudoEitPfFromSchedule",
                            "EIT_PF_DEBUG Got EIT SC - CREATE EVENT service %u, xconn %u event id %d acq_num_events: %d",
                            p_xconn_info->service_id, p_xconn_info->xconnection, grid_event[SI_FOLLOWING_EVENT].event_id, acq_num_events));
                        CreatePseudoEitPf(service_ref, &grid_event[SI_FOLLOWING_EVENT], event_description[SI_FOLLOWING_EVENT], p_xconn_info->xconnection, SI_FOLLOWING_EVENT, (acq_num_events-1));
                    }
                }
            } /* end if we got event */
            else
            {
                /* CQ1275944 */
                /* Fill the dummy event data here..! */
                FillPFInfoWithDummy(&grid_event[SI_PRESENT_EVENT],
                                    (UBYTE *)&event_name[SI_PRESENT_EVENT]);

                EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreatePseudoEitPfFromSchedule",
                    "EIT_PF_DEBUG CREATE DUMMY EVENT service %u, xconn %u",
                    p_xconn_info->service_id, p_xconn_info->xconnection));

                CreatePseudoEitPf(service_ref, &grid_event[SI_PRESENT_EVENT], event_description[SI_PRESENT_EVENT], p_xconn_info->xconnection,SI_PRESENT_EVENT,0);
            }
        }
        else
        {
            /* No change in data */
            /* If eitsc update trigger to create Pseudo EITPF and there is no change in data
               then timer should not be cleared and reconfigured. */
            if(p_xconn_info->eitpf_timer_id != INVALID_TIMER_ID)
            {
                eitsc_update_data_unchanged = TRUE;
            }

            EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreatePseudoEitPfFromSchedule",
                           "No change in event PF DATA"));
        }

        /* CQ966074: Timer had expired before one RTC tick from set time and current event
           didn't expire at that point of time. The current EITPF and two grid events data
           were same and timer was not set again. This below change will set new timer after
           expiry for remaining duration also to generate EITPF. */
        if ((eitsc_update_data_unchanged == FALSE) &&
            ((present_event_sched_status == OK) || (following_event_sched_status == OK)))
        {
            /* Timer should be set at the start of next event(EV2). Pls see below for the examples
              * --------------------
              * | EV1 |gap|EV2  |
              * -------------------
              *    (or)
              * ------------------
              * | EV1|EV2|EV3|
              *------------------
              * --------
              *|--|EV2|
              *---------*/
            if(OK == following_event_sched_status)
            {
                difference = (LONG)grid_event[SI_FOLLOWING_EVENT].event_start_day - (LONG)current_time.mjd;
                difference = (LONG)((difference * SECONDS_PER_DAY) + (LONG)(grid_event[SI_FOLLOWING_EVENT].event_start_time - current_time.mutc));
            }
            else        /* CQ 1274778 */
            {
                /* Setting the timer based on present event only */
                /* Difference of current event_duration and Current event_duration offset */
                difference = ((LONG)current_time.mjd - (LONG)grid_event[SI_PRESENT_EVENT].event_start_day) * SECONDS_PER_DAY ;
                difference += ((LONG)current_time.mutc - (LONG)grid_event[SI_PRESENT_EVENT].event_start_time);
                difference = (LONG)grid_event[SI_PRESENT_EVENT].event_duration - difference;
            }


            if (difference <= 0)
            {
                difference = 1;
            }
            else
            {
                /* convert into timer ticks */
                difference = (difference * MILLISECS_PER_SEC) / RTC_TIMER_UNITS_MS;
                if(OK != following_event_sched_status)
                {
                    /* CQ 1274778 */
                    /* Inorder to generate the EITPF immediately once the next event
                       starts, we are adding 1 RTC Tick(2 OS Ticks) to actual difference */
                    /* Adding 1 RTC Tick is just a precautionary. Just to make sure that
                       timer should expire only after the current event ends. */
                    difference += PSEUDO_PF_CREATION_GRACE_TIME;
                }
            }

            EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreatePseudoEitPfFromSchedule[following_event/Present]",
                    "evt pr_name[%s] pr_ev_id[%d] fo_name[%s] fo_ev_id[%d]",
                    grid_event[SI_PRESENT_EVENT].event_name, grid_event[SI_PRESENT_EVENT].event_id, grid_event[SI_FOLLOWING_EVENT].event_name, grid_event[SI_FOLLOWING_EVENT].event_id));
            EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreatePseudoEitPfFromSchedule[following_event/Present]",
                    "start day[%u], next evt start time[%u],event duration[%u]",
                    grid_event[SI_FOLLOWING_EVENT].event_start_day, grid_event[SI_FOLLOWING_EVENT].event_start_time, grid_event[SI_FOLLOWING_EVENT].event_duration));
            EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreatePseudoEitPfFromSchedule[following_event/Present]",
                    "current time mjd[%u], current time mutc[%u], difference[%u]ticks",
                    current_time.mjd, current_time.mutc, difference));
        }
    }
    else
    {
        /* just generate PF with service ref. and dummy id. as this will be required
         * by CASM.
         */
        /* CQ1275944 */
        FillPFInfoWithDummy(&grid_event[SI_PRESENT_EVENT],
                            (UBYTE *)&event_name[SI_PRESENT_EVENT]);

        EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreatePseudoEitPfFromSchedule",
            "EIT_PF_DEBUG CREATE DUMMY EVENT service %u, xconn %u",
            p_xconn_info->service_id, p_xconn_info->xconnection));

        CreatePseudoEitPf(service_ref, &grid_event[SI_PRESENT_EVENT], event_description[SI_PRESENT_EVENT], p_xconn_info->xconnection,SI_PRESENT_EVENT,0);
    }

    if (difference != 0)
    {
        /* stop the current timer if running */
        if (p_xconn_info->eitpf_timer_id != INVALID_TIMER_ID)
        {
            EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreatePseudoEitPfFromSchedule",
                "EIT_PF_DEBUG Cancel old PF Timer service %u, xconn %u",
                p_xconn_info->service_id, p_xconn_info->xconnection));
            (void)TimerClearTimerEx(DBM_TASK, p_xconn_info->eitpf_timer_id);
            p_xconn_info->eitpf_timer_id = INVALID_TIMER_ID;
        }

        /* now set timer. If this fails then there's nothing else we can do */
        EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreatePseudoEitPfFromSchedule",
            "EIT_PF_DEBUG Set PF Timer service %u, xconn %u",
            p_xconn_info->service_id, p_xconn_info->xconnection));
        (void)TimerSetTimerEx(&p_xconn_info->eitpf_timer_id, (ULONG)difference, DBM_EV_QUEUE, DBM_TASK, DBM_TASK, DBM_EV_GENERATE_EIT_PF);
    }
    else
    {
        EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreatePseudoEitPfFromSchedule",
               "SUSPICIOUS!!! time_status is not OK, no new timer is set to generate future event"));
    }
}

/* CQ1275944 */
/*******************************************************************************
 *
 *  Function Name : FillPFInfoWithDummy
 *  Description   : This function just fills the grid event information structure
 *                  with dummy informations.
 *  Parameters    : [out] GENRE_SCH_GRID_EVENT *grid_event_info
 *                  [in]  UBYTE                *dummy_event_name
 *  Changes       : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/
static void FillPFInfoWithDummy(GENRE_SCH_GRID_EVENT *grid_event_info,
                               UBYTE                *dummy_event_name)
{
    EIT_PF_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
               "FillPFInfoWithDummy", "Entry"));

    grid_event_info->event_start_day  = 0;
    grid_event_info->event_start_time = 0;
    grid_event_info->event_duration   = 0;
    grid_event_info->event_name       = dummy_event_name;
    grid_event_info->event_rating     = 0;
    grid_event_info->event_content    = 0;
    grid_event_info->event_id         = DUMMY_EVENT_ID;
    grid_event_info->event_genre      = 0;

    EIT_PF_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
               "FillPFInfoWithDummy", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : CheckSDTForEITPf
 *  Description   : Checks the SDT to see if EIT PF is present. If not then we
 *                  create an EIT PF section.
 *  Parameters    : None
 *  Changes       : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/

static void CheckSDTForEITPf(XCONN_INFO *xconn_info)
{
    SERV_INFO            service_info;
    GENRE_SCH_GRID_EVENT grid_event;
    UBYTE                dummy_event_name = 0;
    SERVICE_REF          current_service = {0};
    UBYTE                dummy_event_description = 0;
    EITPF_SCHEDULING_MODE    pf_scheduling_mode = ENABLE_EITPF_BASED_ON_SDT_FLAG;
    STATUS               status = OK;
    GENRE_SCH_GRID_EVENT pseudo_pf_event[2] = {{0}};
    UBYTE pseudo_curr_synp[SYNOPSIS_MAX_SIZE] = {0};
    UBYTE pseudo_following_synp[SYNOPSIS_MAX_SIZE] = {0};
    UBYTE pseudopf_ev_name[2][MAX_EVENT_NAME_SIZE] = {{0}};
    BOOLEAN             generate_from_eitsc = TRUE;

    /* this function will get called when CASM first enables EIT PF. If the SDT
     * has not arrived i.e. we can't check if EIT PF is present, then this function
     * will be called again when the SDT arrives.
     */
    EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckSDTForEITPf", "EIT_PF_DEBUG Service <%u %u %u>", current_service.original_network_id, current_service.transport_stream_id, current_service.service_id));
    current_service.service_id = xconn_info->service_id;
    current_service.transport_stream_id = xconn_info->tsref.transport_stream_id;
    current_service.original_network_id = xconn_info->tsref.original_network_id;
    EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckSDTForEITPf", "EIT_PF_DEBUG Service <%u %u %u>", current_service.original_network_id, current_service.transport_stream_id, current_service.service_id));

    /* Get the scheduling mode */
    pf_scheduling_mode = GetEitPFSchedulingMode();

    /*
     * CQ1275944
     * If scheduling mode is ENABLE_EITPF_BASED_ON_SDT_FLAG then only get the
     * service info
     */

    if (ENABLE_EITPF_BASED_ON_SDT_FLAG == pf_scheduling_mode)
    {
        /* get the service info from the SDT */
        status = APIServiceInfo(&current_service, &service_info);
        EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckSDTForEITPf",
            "EIT_PF_DEBUG service_info->eitpf_flag = %u, service_info->eitsc_flag = %u",
            service_info.eitpf_flag, service_info.eitsc_flag));
        if (OK == status)
        {
            /* Check for the eitpf_flag */
            if (service_info.eitpf_flag == 1)
            {
                status = NOT_OK;
            }
            /* Check for the eitsc_flag.
             * if eitsc_flag is not available then make generate_from_eitsc flag
             * as FALSE.
             */
            else if (service_info.eitsc_flag == 0)
            {
                generate_from_eitsc = FALSE;
            }
        }
    }

    if (status == OK)
    {
        xconn_info->eit_pf_available = FALSE;
        /* if generate_from_eitsc is TRUE create pseudo PF from schedule */
        if (TRUE == generate_from_eitsc)
        {
            EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckSDTForEITPf", "EIT_PF_DEBUG no PF - create event from EIT SC"));
            /* yes, so create EIT PF from the schedule */
            CreatePseudoEitPfFromSchedule(xconn_info);
        }
        else
        {
            /* schedule is not available, so create EIT PF with dummy event id.
             * CASM still needs the service ref to validate non-PPV events from the
             * Verifier.
             */
            EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckSDTForEITPf",
                        "EIT_PF_DEBUG no PF or EIT SC - create dummy event"));

            FillPFInfoWithDummy(&grid_event,&dummy_event_name);

            pseudo_pf_event[SI_PRESENT_EVENT].event_name = pseudopf_ev_name[SI_PRESENT_EVENT];
            pseudo_pf_event[SI_FOLLOWING_EVENT].event_name = pseudopf_ev_name[SI_FOLLOWING_EVENT];
                status = ExtractPFInfo( current_service, &pseudo_pf_event[SI_PRESENT_EVENT], pseudo_curr_synp, SI_PRESENT_EVENT, xconn_info->xconnection);
            if(status == OK)
            {
                    status = ExtractPFInfo( current_service, &pseudo_pf_event[SI_FOLLOWING_EVENT], pseudo_following_synp, SI_FOLLOWING_EVENT, xconn_info->xconnection);
            }

            if(OK != status)
            {
                EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckSDTForEITPf",
                           "EIT_PF_DEBUG ExtractPFInfo Failed,return status 0x%X", status));
            }

            /* Comparison of dummy grid event info (except event name and synopsis) with PF events
               is enough to decide whether to create new dummy EITPF or not. */
            if((OK != status) ||
               ((TRUE == IsEventChanged(grid_event, pseudo_pf_event[SI_PRESENT_EVENT])) ||
                (TRUE == IsEventChanged(grid_event, pseudo_pf_event[SI_FOLLOWING_EVENT]))))
            {
                    CreatePseudoEitPf(current_service, &grid_event, &dummy_event_description, xconn_info->xconnection,SI_PRESENT_EVENT,0);
            }
        }
    }
    else
    {
        if (service_info.eitpf_flag == 1)
        {
            EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckSDTForEITPf",
                    "EIT_PF_DEBUG SDT says eit_pf is available (0x%X,0x%X,0x%X)",
                    current_service.transport_stream_id,
                    current_service.original_network_id,
                    current_service.service_id));
        }
        else
        {
            EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckSDTForEITPf",
                    "EIT_PF_DEBUG Failed To Locate Service (0x%X,0x%X,0x%X)",
                    current_service.transport_stream_id,
                    current_service.original_network_id,
                    current_service.service_id));
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : GeneratePseudoEITPf
 *  Description   : Called when CASM enables EIT PF. Stores the current service
 *                  and then checks the SDT to see if EIT PF is present.
 *  Parameters    : XCONNECTION xconnection - xconnection
 *                  USHORT service_id
 *  Changes       : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/
void GeneratePseudoEITPf(XCONNECTION xconnection, USHORT service_id)
{
    XCONN_INFO *xconn_info = NULL;
    EITPF_SCHEDULING_MODE    pf_based_on_sdt_flag = ENABLE_EITPF_BASED_ON_SDT_FLAG;

    xconn_info = GetDbmConnInfoByXconnection(xconnection);

    if (NULL != xconn_info)
    {
        /* We are here as either of eitpf flag in sdt is false,
         * or application has said not to schedule  or on eitpf timeout */
        xconn_info->eit_pf_available = TRUE;
        xconn_info->service_id = service_id;

        EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GeneratePseudoEITPf",
            "EIT_PF_DEBUG - GeneratePSeudoPF for service %u, xconn %u",
            service_id, xconnection));

        pf_based_on_sdt_flag = GetEitPFSchedulingMode();
        if (ENABLE_EITPF_SCHEDULING_ALWAYS == pf_based_on_sdt_flag)
        {
            /* We are here as there is a PF timeout
             * For projects which always schedule without checking for SDT, needs
             * Generate pseudo pf from schedule without checking eitpf flag in sdt*/

            /* ULive01291317.
               Before creating the Pseudo PF make the eit_pf_available flag as FALSE
            */
            xconn_info->eit_pf_available = FALSE;
            CreatePseudoEitPfFromSchedule(xconn_info);
        }
        else
        {
            CheckSDTForEITPf(xconn_info);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : InvalidateCurrentService
 *  Description   : Called when CASM disables EIT PF. Invalidates the stored
 *                  current service and clears timer if present.
 *
 *  Parameters    : XCONNECTION
 *  Changes       : dbm_xconnections
 *  Returns       : Nothing
 *
 ******************************************************************************/
void InvalidateCurrentService(XCONNECTION xconn)
{
    XCONN_INFO *xconn_info = NULL;

    xconn_info = GetDbmConnInfoByXconnection(xconn);
    if (NULL != xconn_info)
    {
        EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InvalidateCurrentService", "EIT_PF_DEBUG service %u xconn %u",
            xconn_info->service_id, xconn));

        xconn_info->service_id = INVALID_SERVICE_ID;

        /* stop the current timer if running */
        if (INVALID_TIMER_ID != xconn_info->eitpf_timer_id)
        {
            EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InvalidateCurrentService",
                "EIT_PF_DEBUG Invalidate old PF Timer service %u, xconn %u",
                xconn_info->service_id, xconn_info->xconnection));
            (void)TimerClearTimerEx(DBM_TASK, xconn_info->eitpf_timer_id);
            xconn_info->eitpf_timer_id = INVALID_TIMER_ID;
        }
    }
}

#if defined (ENABLE_IBSI_SUPPORT) && defined (ENABLE_EMD_SUPPORT)
STATUS ExtractMHSIEventInformation(SERVICE_REF *service_reference,
        UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event,
        UBYTE *num_events)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria;
    MHSI_API_EVENT_INPUT_DATE_TIME event_date_time;
    MHSI_API_EVENT_OUTPUT output_event = {0};
    MHSI_API_EVENT_INFO* event_info = NULL;
    USHORT event_index = 0;
    STATUS status = NOT_OK;

    input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_DATE_TIME;
    input_criteria.criteria.event_date_time = &event_date_time;

    event_date_time.start_date_time =
        MHSI_CONVERT_TO_EPOCH(grid_event->event_start_day, grid_event->event_start_time);
    event_date_time.service_ref.service_id = service_reference->service_id;
    event_date_time.service_ref.ts_id = service_reference->transport_stream_id;
    event_date_time.service_ref.network_id = service_reference->original_network_id;

    event_date_time.num_of_events = *num_events;

    event_info = (MHSI_API_EVENT_INFO*)PseudoMalloc(((*num_events)* sizeof(MHSI_API_EVENT_INFO)));

    if(NULL != event_info)
    {
        output_event.elem.event_info = event_info;
        /* ULive01144387 - Series link icon is seen for events which is not a series event
           after tuning from series event service to non series event service */
        memset(event_info, 0, ((*num_events)* sizeof(MHSI_API_EVENT_INFO)));

        mhsi_status = MHSI_API_GetEventInformation(
                &input_criteria,
                &output_event);

        if(MHSI_API_STATUS_OK != mhsi_status)
        {
            *num_events = 0;
            status = WARN_NOT_AVAILABLE;
        }
        else
        {
            *num_events = output_event.num_of_results;

            for(event_index = 0; event_index < (output_event.num_of_results); event_index++)
            {
                grid_event[event_index].event_start_day =
                    (USHORT) MHSI_EPOCH_TO_MJD(event_info[event_index].start_date_time);
                grid_event[event_index].event_start_time =
                    MHSI_EPOCH_TO_SEC(event_info[event_index].start_date_time);
                grid_event[event_index].event_id = event_info[event_index].event_id;
                grid_event[event_index].event_genre = event_info[event_index].content_nibbles;
                grid_event[event_index].event_content = event_info[event_index].user_nibbles;
                grid_event[event_index].event_duration = event_info[event_index].duration;
                grid_event[event_index].event_rating = event_info[event_index].event_rating;

                if(grid_event[event_index].event_name != NULL)
                {
                    (void)CopyDvbStringToBuffer(
                            grid_event[event_index].event_name,
                            (UBYTE*)(event_info[event_index].event_name),
                            event_info[event_index].event_name_length,
                            max_size);
                }
            }
            status  = OK;
        }
        PseudoFree(event_info);
    }
    return(status);
}
#endif /*  (ENABLE_IBSI_SUPPORT) &&  (ENABLE_EMD_SUPPORT) */

#ifdef ENABLE_MHSI_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ProcessGeneratePseudoPfOnScheduleUpdate
 *  Description   : EIT schedule update from MHSI,
 *                  generate pseudo PF for xconnection without Pf.
 *
 *  Parameters    : nothing
 *  Changes       : Nothing
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS ProcessGeneratePseudoPfOnScheduleUpdate(void)
{
    USHORT indx;

    EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessGeneratePseudoPfOnScheduleUpdate", "EIT_PF_DEBUG"));

    for (indx = 0; indx != MAX_OPEN_XCONNECTIONS; indx++)
    {
        /* check if, pf is not available for this xconnection */
        if ( (XCONNECTION_INVALID != dbm_xconnections.xconn_info[indx].xconnection)
           && (FALSE == dbm_xconnections.xconn_info[indx].eit_pf_available) )
        {
            EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessGeneratePseudoPfOnScheduleUpdate",
             "EIT_PF_DEBUG Generate Pseudo Pf for service[%d]", dbm_xconnections.xconn_info[indx].service_id));

            /* Create pseudo pf for xconnection which has eit_pf_available as false */
            CreatePseudoEitPfFromSchedule(&dbm_xconnections.xconn_info[indx]);
        }
     }

    return OK;
}

/* Added for CQ794993 */
/********************************************************************************
 *
 *  Function Name : PSEUDOPF_CB_ScheduleListener
 *  Description   : Called when there is a schedule update from MHSI.This will
 *                  post an event to DBMtask to generate Pseudo PF from schedule
 *
 *  Parameters    : schedule_info_notification, schedule_info
 *  Changes       : Nothing
 *  Returns       : Nothing
 *
 ********************************************************************************/
void PSEUDOPF_CB_ScheduleListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification, MHSI_API_SCHEDULE_INFO *schedule_info)
{
     NDS_TIME nds_time;
     ULONG curr_time = 0;
     STATUS status = OK;

     if ((MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED == schedule_info_notification))
     {
          if((MHSI_API_SCHEDULE_INFO_TYPE_EVENT & schedule_info->schedule_info_type)
              && (MHSI_API_SCHEDULE_INFO_EVENT_TYPE_BASIC & schedule_info->schedule_info.evt_segment_info->event_type))
          {
               /*check only for first segment update for Pseudo PF update*/
               GetUtcNdsCurrentTime(&nds_time);
               curr_time = (ULONG)ConvertNdsTimeToTimeStamp(&nds_time);

               /*If current time falls in the start and end time we got the First Segment!*/
               if ( (curr_time >= schedule_info->schedule_info.evt_segment_info->epoch_start_date_time)
                   && (curr_time <= schedule_info->schedule_info.evt_segment_info->epoch_end_date_time))
               {
                   /* Post an event to DBMtask, which will generate pseudo pf for respective pseudo pf xconn's*/
                   status = OSQEasyPost(NULL,
                                        0,
                                        DBM_EV_QUEUE,
                                        OSGetTaskID(),
                                        DBM_TASK,
                                        DBM_EV_UPDATE_PSEUDO_PF_INFO);/* ProcessGeneratePseudoPfOnScheduleUpdate() */

                   if( status != OS_NO_ERR)
                   {
                       EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "PSEUDOPF_CB_ScheduleListener",
                                    "EIT_PF_DEBUG Posting to DBM task failed status 0x%X", status));
                   }
               }
               else
               {
                   EIT_PF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PSEUDOPF_CB_ScheduleListener", "Not a first segment"));
               }
          }
     }
}
#endif /* ENABLE_MHSI_SUPPORT */

#endif  /*(defined(PSEUDO_PF))*/

/*******************************************************************************
*
*  Function Name :  DBM_DiagnosticHandler
*  Description   :  Provides Database Manager informations like Bouquet Id for diagnostics.
*
*  Parameters    :  INPUT:  DIAGNOSTIC_TYPE,
*                   OUTPUT: DIAGNOSTIC_PARAMETER*
*  Changes       :
*  Returns       :  HANDLED_OK,
*                   NOT_HANDLED
*
******************************************************************************/
DIAG_HANDLER_STATUS DBM_DiagnosticHandler(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    DIAG_HANDLER_STATUS diag_ret_status = NOT_HANDLED;

    switch (diagnostic_type)
    {
        case BOUQUET_ID:
        {
            diagnostic_parameter->bouquet_id = DBM_GetBouquetId();
            diag_ret_status = HANDLED_OK;
        }
        break;

        default:
        break;
    }

    return diag_ret_status;

}

#ifdef PPV_MULTIOFFER_SUPPORT
/*******************************************************************************
*
*  Function Name :  ProcessMOXEnableAcquisition
*  Description   :  Process the message DBM_EV_MOFFER_EXT_ENABLE_ACQ received from
*                    application to request the acquisition of the MOX for the
*                    given offer_id.
*
*  Parameters    :  void *payload
*  Changes       :  table_mox, scheduler...
*  Returns       :  STATUS.
*
******************************************************************************/
static STATUS ProcessMOXEnableAcquisition(void *payload)
{
  STATUS status = ERROR;
  DBM_PL_PPV_MULTIOFFER_EXT *pld = (DBM_PL_PPV_MULTIOFFER_EXT *)payload;

  CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessMOXEnableAcquisition", "[%d]",  pld->offer_id));
    if (NULL != pld)
  {
    status = (*table_mox.class->EnableMOXAcquisition)((TABLE *)(void *)&table_mox, pld->offer_id);
  }
  return(status);
}

/*******************************************************************************
*
*  Function Name :  ProcessMOXDisableAcquisition
*  Description   :  Process the message DBM_EV_MOFFER_EXT_DISABLE_ACQ received from
*                    application to cancel the acquisition of the MOX for the
*                    given offer_id.
*
*  Parameters    :  void *payload
*  Changes       :  table_mox, scheduler...
*  Returns       :  STATUS.
*
******************************************************************************/

static STATUS ProcessMOXDisableAcquisition(void *payload)
{
    STATUS status = ERROR;
  DBM_PL_PPV_MULTIOFFER_EXT *pld = (DBM_PL_PPV_MULTIOFFER_EXT *)payload;

  CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessMOXDisableAcquisition", "[%d]",  pld->offer_id));
    if (NULL != pld)
  {
    status = (*table_mox.class->DisableMOXAcquisition)((TABLE *)(void *)&table_mox, pld->offer_id);
  }
  return(status);
}

/*******************************************************************************
*
*  Function Name :  NotifyMOXArrival
*  Description   :  Notify the application the arrival of a new MOX.
*
*  Parameters    :  TAG tag, USHORT mox_ext_len, ULONG  error_code
*  Changes       :  None.
*  Returns       :  None.
*
******************************************************************************/
void NotifyMOXArrival( TAG tag, USHORT mox_ext_len, ULONG  error_code )
{
  PL_EVENT_REQ_STATUS new_mox;

  new_mox.tag = tag;
  new_mox.data = mox_ext_len;
  new_mox.error_code = error_code;

  OSQEasyPostDlyLoop(&new_mox,
                     sizeof(PL_EVENT_REQ_STATUS),
                     APP_EV_QUEUE,
                     DBM_TASK,
                     APP_TASK,
                     EV_EVENT_REQ_STATUS,
                     DBM_API_WAIT_TICKS,
                     DBM_API_TRY_TIMES);
}

#endif /* PPV_MULTIOFFER_SUPPORT */

/****************************************************************************
 *
 *  Function Name : TableUpdatedTime
 *  Description   : To get the time when the particular table is updated
 *
 *  Arguments In  : TABLE_TYPE table_type
 *
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS TableUpdatedTime(TABLE_TYPE table_type)
{
    STATUS status = OK;

    switch(table_type)
    {
        case NIT:
        {
            if(GetUtcNdsCurrentTime(&(nit_updated_time.time_updated.nds_time)) == OK)
            {
                nit_updated_time.time_type = TIME_NDS;
                SetPrivateDiagnosticParameter(NIT_UPDATED_DATE_TIME, (void *)&(nit_updated_time.time_updated.nds_time));
            }
            else
            {
                nit_updated_time.time_updated.ticks = OSTimeGet();
                nit_updated_time.time_type = TIME_TICKS;
            }
        }
        break;

        case BAT:
        {
            if(GetUtcNdsCurrentTime(&(bat_updated_time.time_updated.nds_time)) == OK)
            {
                bat_updated_time.time_type = TIME_NDS;
                SetPrivateDiagnosticParameter(BAT_UPDATED_DATE_TIME, (void *)&(bat_updated_time.time_updated.nds_time));
            }
            else
            {
                bat_updated_time.time_updated.ticks = OSTimeGet();
                bat_updated_time.time_type = TIME_TICKS;
            }
        }
        break;

        case TDT:
        {
            if(GetUtcNdsCurrentTime(&(tdt_updated_time.time_updated.nds_time)) == OK)
            {
                ULONG tdt_ticks;
                ULONG ticks_diff;
                USHORT seconds_diff;

                tdt_updated_time.time_type = TIME_NDS;
                SetPrivateDiagnosticParameter(TDT_UPDATED_DATE_TIME, (void *)&(tdt_updated_time.time_updated.nds_time));
                tdt_ticks = OSTimeGet();

                if(nit_updated_time.time_type == TIME_TICKS)
                {
                    ticks_diff = tdt_ticks-nit_updated_time.time_updated.ticks;
                    if(!(ticks_diff > 0))
                    {
                        ticks_diff = (ULONG)(-1)+ticks_diff;
                    }
                    seconds_diff = (USHORT)(ticks_diff/NUMBER_OF_OS_TICKS_PER_SECOND);
                    if(seconds_diff > tdt_updated_time.time_updated.nds_time.mutc)
                    {
                        nit_updated_time.time_updated.nds_time.mutc = 86400-(seconds_diff-tdt_updated_time.time_updated.nds_time.mutc);
                        nit_updated_time.time_updated.nds_time.mjd = tdt_updated_time.time_updated.nds_time.mjd-1;
                    }
                    else
                    {
                        nit_updated_time.time_updated.nds_time.mutc = (tdt_updated_time.time_updated.nds_time.mutc-seconds_diff);
                        nit_updated_time.time_updated.nds_time.mjd = tdt_updated_time.time_updated.nds_time.mjd;
                    }

                    nit_updated_time.time_type = TIME_NDS;
                    SetPrivateDiagnosticParameter(NIT_UPDATED_DATE_TIME, (void *)&(nit_updated_time.time_updated.nds_time));

                }

                if(bat_updated_time.time_type == TIME_TICKS)
                {
                    ticks_diff = tdt_ticks-bat_updated_time.time_updated.ticks;
                    if(!(ticks_diff > 0))
                    {
                        ticks_diff = (ULONG)(-1)+ticks_diff;
                    }
                    seconds_diff = (USHORT)(ticks_diff/NUMBER_OF_OS_TICKS_PER_SECOND);
                    if(seconds_diff > tdt_updated_time.time_updated.nds_time.mutc)
                    {
                        bat_updated_time.time_updated.nds_time.mutc = 86400-(seconds_diff-tdt_updated_time.time_updated.nds_time.mutc);
                        bat_updated_time.time_updated.nds_time.mjd = tdt_updated_time.time_updated.nds_time.mjd-1;
                    }
                    else
                    {
                        bat_updated_time.time_updated.nds_time.mutc = (tdt_updated_time.time_updated.nds_time.mutc-seconds_diff);
                        bat_updated_time.time_updated.nds_time.mjd = tdt_updated_time.time_updated.nds_time.mjd;
                    }

                    bat_updated_time.time_type = TIME_NDS;
                    SetPrivateDiagnosticParameter(BAT_UPDATED_DATE_TIME, (void *)&(bat_updated_time.time_updated.nds_time));

                }
            }
        }
        break;

        default:
        {
            status = ERROR;
        }
        break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : DBM_IsStepScanSearching
 *  Description      :
 *
 *  Parameters     :
 *  Changes         :
 *  Returns          :  TRUE / FALSE
 *
 ******************************************************************************/
BOOLEAN DBMAN_IsStepScanSearching()
{
    /* evaluate if we are currently searching */
    return dbm_step_scan_running;
}

/*******************************************************************************
 *
 *  Function Name : DBMAN_TablestoScheduleforStepScan
 *  Description   : This function gives the configuration of the required
 *                   tables to be scheduled for stepscan. CQ902200.
 *
 *  Parameters    : none
 *  Returns       : configuration for tables to be scheduled.
 *
 ******************************************************************************/
ULONG DBMAN_TablestoScheduleforStepScan(void)
{
    return (g_step_scan_tables_to_schedule);
}

#ifdef CDB_USED
/*******************************************************************************
 *
 *  Function Name : ProcessStopEitscAcquisition
 *  Description     :Deschedules all the EITSC subtables
 *
 *  Parameters      :payload
 *  Changes         :none
 *  Returns         :status
 *
 ******************************************************************************/
STATUS ProcessStopEitscAcquisition(CDB_PL_EITSC_AQUISITION_STOPPED *payload)
{
    STATUS status = NOT_OK;
    XCONNECTION current_xconn;

    current_xconn = GetCommonXconnectionNumber();

#ifdef EITSC_FLASH_STORAGE
    EitScSetFlashState(FLASH_ACCESSING);
#endif

#ifndef CORE_DISABLE_DVBSI
    (*table_eit_sc.class->DescheduleTable)((TABLE *)(void *)&table_eit_sc, current_xconn);
#endif
    status = OSQEasyPost(payload, sizeof(CDB_PL_EITSC_AQUISITION_STOPPED), CDB_EV_QUEUE, DBM_TASK, CDB_TASK, CDB_EV_EITSC_AQUISITION_STOPPED);

    if (OK != status)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessStopEitscAcquisition", "OSQEasyPost failed with %u", status));
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : ProcessStartEitscAcquisition
 *  Description      :
 *
 *  Parameters     :
 *  Changes         :
 *  Returns          :
 *
 ******************************************************************************/
STATUS ProcessStartEitscAcquisition(DBM_PL_EITSC_START_ACQUIRE *payload)
{
    STATUS status = OK;
    XCONNECTION xconnection;

    xconnection = GetCommonXconnectionNumber();
#ifdef EITSC_FLASH_STORAGE
    EitScSetFlashState(FLASH_ACCESS_COMPLETE);
#endif
    EIT_FLASH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessStartEitscAcquisition","schedule eitsc"));

    if (TRUE == payload->restart_acquisition)
#ifndef CORE_DISABLE_DVBSI
    {
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,  "ProcessStartEitscAcquisition", "Restarting the EITSC Acquisition"));
        (*table_eit_sc.class->ReacquireAllEITSC)((TABLE *)(void *)&table_eit_sc);
    }

    (*table_eit_sc.class->ScheduleTable)((TABLE *)(void *)&table_eit_sc, xconnection);
#endif
    return status;
}
#endif /*CDB_USED*/

#ifdef HOME_NETWORK_SCAN
/*******************************************************************************
 *
 *  Function Name : ProcessRemoveNit
 *  Description   : This function is pass through to RemoveNit
 *
 *  Parameters    : payload
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void ProcessRemoveNit(DBM_PL_STEP_SCAN_REMOVE_NIT *payload)
{
    RemoveNit(payload->network_id);
}
#endif /*HOME_NETWORK_SCAN*/

/*******************************************************************************
 *
 *  Function Name : NotifyBATSignatureFailuretoAPP
 *  Description   : This function will notify the application if the BAT subtable
 *                  signature fails.
 *
 *  Parameters    : USHORT bouquet_id
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void NotifyBATSignatureFailuretoAPP(USHORT bouquet_id)
{
  PL_NEW_BAT_SUB_TABLE new_bat;

  new_bat.bouquet_id = bouquet_id;

  /* BAT signature is used but verification failed */
  OSQEasyPostDlyLoop(&new_bat,
                     sizeof(PL_NEW_BAT_SUB_TABLE),
                     APP_EV_QUEUE,
                     DBM_TASK,
                     APP_TASK,
                     EV_BAT_SUB_TABLE_SIGN_FAILED,
                     DBM_API_WAIT_TICKS,
                     DBM_API_TRY_TIMES);
}

#ifdef IP_CMDC_SI_CLIENT
/*******************************************************************************
 *
 *  Function Name : PostSemsNewEitscSubtable
 *  Description   : Post the event DBM_EV_SEMS_NEW_EITSC_SUBTABLE to DBMAN task
 *
 *  Parameters    : this_service_ref :- service ref of the xconnection for whom event needs
 *                to be posted
 *  Changes       :
 *  Returns       :
 *
 *****************************************************************************/
void PostSemsNewEitscSubtable(const SERVICE_REF* this_service_ref)
{
    DBM_PL_SEMS_NEW_EITSC_SUBTABLE sems_pld;

    /* send subtable comnplete event to SEMS */
    sems_pld.tid_extensions.table_id_extension_1 = this_service_ref->service_id;
    sems_pld.tid_extensions.table_id_extension_2 = this_service_ref->transport_stream_id;
    sems_pld.tid_extensions.table_id_extension_3 = this_service_ref->original_network_id;

    OSQEasyPostDlyLoop(&sems_pld,
                     sizeof(DBM_PL_SEMS_NEW_EITSC_SUBTABLE),
                     DBM_EV_QUEUE,
                     OSGetTaskID(),
                     DBM_TASK,
                     DBM_EV_SEMS_NEW_EITSC_SUBTABLE,
                     DBM_WAIT_TICKS,
                     DBM_TRY_TIMES);

}


#endif /*IP_CMDC_SI_CLIENT*/

/*******************************************************************************
 *
 *  Function Name : DBMAN_CheckTableAvailabilityFromTid
 *  Description   : To check the table availability for given table id
 *
 *  Parameters    : table_id
 *  Changes       :
 *  Returns       : Either OK or NOT_OK
 *                  OK      - If table is avialble for given table id
 *                  NOT_OK  - If table is not avialble for given table id
 *
 *****************************************************************************/
BOOLEAN DBMAN_CheckTableAvailabilityFromTid(UBYTE table_id)
{
    BOOLEAN return_status = NOT_OK;

    if (NULL != DBM_GetTableFromTid (table_id))
    {
        return_status = OK;
    }

    return return_status;
}

/*******************************************************************************
 *
 *  Function Name : DbmCheckIfXconnValid
 *  Description   : Check the availabilty of xconnection with DBMAN
 *
 *  Parameters  : XCONNECTION[IN]
 *  Changes     : None.
 *  Returns     : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN DbmCheckIfXconnValid(XCONNECTION xconnection)
{
    BOOLEAN ret_val = FALSE;

    if(GetDbmConnInfoByXconnection(xconnection) != NULL)
    {
        ret_val = TRUE;
    }
    return(ret_val);
}

#ifdef ENABLE_SCTE_SUBTITLES
/*******************************************************************************
 *
 *  Function Name : ProcessSCTESubEnable
 *  Description   : This function is a event handler function to enable SCTE27
 *                  subtitles.
 *  Parameters    : void* payload
 *  Changes       : None
 *  Returns       : ULONG - handle for the request that is enabled.
 *
 *****************************************************************************/
static ULONG ProcessSCTESubEnable( void *payload )
{
    DBM_PL_SCTE_SUB_ENABLE* pld = (DBM_PL_SCTE_SUB_ENABLE*)payload;
    ULONG handle = 0;
    STATUS status = NOT_OK;

    status = (*table_scte_subtitles.class->EnableService)( pld->pid,
                                   pld->xconection,
                                   &handle );

    if ( status != OK )
    {
        handle = 0; /* Something went wrong, return invalid handle */
    }

    return ( handle );
}

/*******************************************************************************
 *
 *  Function Name : ProcessSCTESubDisable
 *  Description   : This function is a event handler function to disable SCTE27
 *                  subtitles.
 *  Parameters    : void* payload
 *  Changes       : None
 *  Returns       : STATUS - to indicate whether disable request was successful.
 *
 *****************************************************************************/
static STATUS ProcessSCTESubDisable( void *payload )
{
    STATUS status = NOT_OK;

    DBM_PL_SCTE_SUB_DISABLE *pld = (DBM_PL_SCTE_SUB_DISABLE*) payload;

    status = (*table_scte_subtitles.class->DisableService)( pld->handle,
                               pld->xconnection );

    return ( status );


}
#endif

/*******************************************************************************
 *
 *  Function Name : DBMAN_IsSDTASectionValid
 *  Description   : This function deteremines the SDTA section validity which
 *                  will be always valid for NON satcr. In case of SATCR if
 *                  collision happened and section received is not for the
 *                  requested TS then this function will return FALSE.
 *
 *  Parameters    : XCONNECTION[in] & SECTION[in]
 *  Changes       : Updates TS detection states in case of SATCR
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN DBMAN_IsSDTASectionValid(XCONNECTION xconnection, SECTION *section)
{
    BOOLEAN     section_valid = TRUE;

#ifdef ENABLE_SATCR_SUPPORT
    SDT_HEADER      sdthead = {0};
    USHORT          bits_processed = 0;
    XCONN_INFO      *xconn_info = NULL;

    xconn_info = GetDbmConnInfoByXconnection(xconnection);

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DBMAN_IsSDTASectionValid",
            "is_xconn_in_satcr_mode =%d", xconn_info->is_xconn_in_satcr_mode));

    if ((NULL != xconn_info) && (TRUE == xconn_info->is_xconn_in_satcr_mode))
    {
        switch (xconn_info->ts_detection_state)
                {
                    case DBM_TSDS_WRONG_TS_FOUND:
                    case DBM_TSDS_WAITING_FOR_TS_INFO:
                    {
                        if(TRUE == xconn_info->tsref.valid)
                        {
                            (void)ExtractSdtHeader((*section->class->GetSectionData)(section), &bits_processed, &sdthead);

                            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DBMAN_IsSDTASectionValid","current ts %d nw %d SDT: ts %d nw %d XCONN %d",
                                                    xconn_info->tsref.transport_stream_id,
                                                    xconn_info->tsref.original_network_id,
                                                    sdthead.transport_stream_id,
                                                    sdthead.original_network_id,
                                                    xconnection));

                            /* Check if the requested TS is tuned to. If not, retry for the requested TS lock. */
                            if((xconn_info->tsref.transport_stream_id != sdthead.transport_stream_id)
                                || (xconn_info->tsref.original_network_id != sdthead.original_network_id))
                            {
                                if ((DBM_TSDS_WAITING_FOR_TS_INFO == xconn_info->ts_detection_state)
                                            && (RetrySATCRRequest(xconnection) == OK))
                                {
                                    xconn_info->ts_detection_state = DBM_TSDS_WRONG_TS_FOUND;
                                }
                                section_valid = FALSE;
                            }
                            else
                            {
                                xconn_info->ts_detection_state = DBM_TSDS_PROPER_TS_FOUND;
                            }
                        }
                        else
                        {
                            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DBMAN_IsSDTASectionValid"," SDT: ts %d nw %d",
                                                sdthead.transport_stream_id, sdthead.original_network_id));
                        }
                    }
                        break;

                    default:
                        break;
                }
    }
#endif /* ENABLE_SATCR_SUPPORT */

    return section_valid;
}

#ifdef ENABLE_SATCR_SUPPORT
/*******************************************************************************
 *
 *  Function Name : DBM_SDTATimedout
 *  Description   : This function handles the SDTA timeout in case of SATCR.
 *                  It will retry the SATCR request if the ts detection state is
 *                  waiting for info & SDTA gets timed out.
 *
 *  Parameters    : SUB_TABLE[in]
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void DBM_SDTATimedout(SUB_TABLE *self)
{
    XCONN_INFO  *xconn_info = NULL;

    xconn_info = GetDbmConnInfoByXconnection((*self->class->GetXconnection)(self));

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompleteSDTA",
                            "is_xconn_in_satcr_mode =%d", xconn_info->is_xconn_in_satcr_mode));

#ifdef CORE_CONFIG_ENABLE_SATCR_UB_CONFLICT_HANDLING
    if ((NULL != xconn_info) && (TRUE == xconn_info->is_xconn_in_satcr_mode) &&
        ((DBM_TSDS_WAITING_FOR_TS_INFO == xconn_info->ts_detection_state) ||
        (DBM_TSDS_PROPER_TS_FOUND == xconn_info->ts_detection_state)))
#else
    if ((NULL != xconn_info) && (TRUE == xconn_info->is_xconn_in_satcr_mode)  &&
        (DBM_TSDS_WAITING_FOR_TS_INFO == xconn_info->ts_detection_state))
#endif/* CORE_CONFIG_ENABLE_SATCR_CONFLICT_HANDLING */
    {
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableCompleteSDTA",
            "SDTA timedout Hence retrying satcr request xconn=%u", self->xconnection));
        RetrySATCRRequest(xconn_info->xconnection);
    }
}


/*******************************************************************************
 *
 *  Function Name : ProcessRetryTSDetection
 *  Description   : This function handles the event from SATCR as it goes for retry
 *                  satcr request and updates the ts detection state as it is waiting
 *                  for info for the retry request.
 *
 *  Parameters    : DBM_PL_RETRY_TS_DETECTION[in]
 *  Changes       : Updates the ts detection state
 *  Returns       : None
 *
 ******************************************************************************/
static void ProcessRetryTSDetection(DBM_PL_RETRY_TS_DETECTION *pl_retry)
{
    BOOLEAN     is_satcr_mode = FALSE;
    XCONN_INFO  *xconn_info = NULL;

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessRetryTSDetection", "retry on xconn %u", pl_retry->xconnection));

    is_satcr_mode = IsSwitchModeSATCR();
    xconn_info = GetDbmConnInfoByXconnection(pl_retry->xconnection);

    if ((TRUE == is_satcr_mode) && (NULL != xconn_info) &&
        (DBM_TSDS_WRONG_TS_FOUND == xconn_info->ts_detection_state))
    {
        xconn_info->ts_detection_state = DBM_TSDS_WAITING_FOR_TS_INFO;
     }

}
#endif /* ENABLE_SATCR_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : ProcessPlaybackXconnInformation
 *  Description   : Updates
 *
 *  Parameters    : void* payload
 *  Changes       : None
 *  Returns       : STATUS - to indicate whether disable request was successful.
 *
 *****************************************************************************/
static STATUS ProcessPlaybackXconnInformation (DBM_PL_PLAYBACK_INFORMATION *pld)
{
    UBYTE   free_slot = MAX_OPEN_XCONNECTIONS;
    int i;
    STATUS status = NOT_OK;

    /*
     * 1. Find a free slot in dbm xconnection.
     * 2. Make sure the xconnection is not added already.
     * 3. Return NOT_OK if neither matching xconn nor free slot was found
     */
    for (i=0;i<MAX_OPEN_XCONNECTIONS;i++)
    {
        if(dbm_xconnections.xconn_info[i].xconnection == pld->xconnection)
        {
            /* xconnection already available, So Dont allocate a free slot */
            free_slot = MAX_OPEN_XCONNECTIONS;
            status = OK;
            break;
        }
        else if ((free_slot == MAX_OPEN_XCONNECTIONS) && (dbm_xconnections.xconn_info[i].xconnection == XCONNECTION_INVALID))
        {
            /* A free slot is identified. Remember it. */
            free_slot = i;
        }
    }

    if (MAX_OPEN_XCONNECTIONS != free_slot)
    {
        dbm_xconnections.xconn_info[free_slot].xconnection = pld->xconnection;
        dbm_xconnections.xconn_info[free_slot].demux_no   = pld->demux_no;
        status = OK;
    }

    return status;
}
#if(defined(EITSC_FAST_LOAD) || defined(ENABLE_EITPF_OTHERS_SUPPORT))
/*******************************************************************************
 *
 *  Function Name : ProcessEnableEitOpenFilter
 *  Description   :
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
 static STATUS ProcessEnableEitOpenFilter(void *payload)
 {
    STATUS status = ERROR;
    DBM_PL_ENABLE_EIT_OPEN_FILTER *open_ftr_pld = (DBM_PL_ENABLE_EIT_OPEN_FILTER*)payload;

    if(open_ftr_pld != NULL)
    {
        switch (open_ftr_pld->table)
        {
#ifdef EITSC_FAST_LOAD
            case EIT_SCHED:
                status = EitscEnableOpenFilterAcquisition((TABLE *)(void *)&table_eit_sc);
                break;
#endif /* EITSC_FAST_LOAD */
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
            case EIT_PFO:
                status = EITPFOEnableOpenFilter((TABLE *)(void *)&table_eit_pfo);
                break;
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
            default:
                break;
        }
    }
    return(status);
}
#endif /* EITSC_FAST_LOAD/ENABLE_EITPF_OTHERS_SUPPORT */

#ifndef CORE_DISABLE_DVBSI
#ifdef ENABLE_CONTENT_LIST_SUPPORT
/******************************************************************************
 *
 *  Function Name : ProcessDvbContentListRequest
 *  Description   : Process content list request under dbman context
 *  Params        : [In] void *payload
 *  Returns       : none
 *
 ******************************************************************************/
static void ProcessDvbContentListRequest(void *payload)
{
    DBM_PL_CONTENT_LIST_REQUEST *cl_req_pl = (DBM_PL_CONTENT_LIST_REQUEST *)payload;

    ExtractAndProcessDvbContentList(cl_req_pl->asyc_cl_session_id,
                                    cl_req_pl->next_handle_indx,
                                    cl_req_pl->callback);
}


/******************************************************************************
 *
 *  Function Name : Dvb_ContentListRequest
 *  Description   : Content list request to dbman
 *
 *  Params        : [In] USHORT session_id,
 *                  [In] UBYTE next_handle_indx,
 *                  [In] ContentListHandleCb Cb
 *  Returns       : none
 *
 ******************************************************************************/
void Dvb_ContentListRequest(USHORT session_id,
                            UBYTE next_handle_indx,
                            ContentListHandleCb Cb)
{
    DBM_PL_CONTENT_LIST_REQUEST pl = {0};

    pl.asyc_cl_session_id = session_id;
    pl.next_handle_indx = next_handle_indx;
    pl.callback = Cb;

    if(OS_NO_ERR != OSQEasyPost((void *)&pl,
                                sizeof(pl),
                                DBM_EV_QUEUE,
                                OSGetTaskID(),
                                DBM_TASK,
                                DBM_EV_DVB_CONTENT_LIST_REQUEST))
    {
        CONTENT_LIST_MSG((CORE_SEVERITY_NONE,
                          INS_FILE_LINE,
                          "Dvb_ContentListRequest",
                          "ERROR: OSQEasyPost FAILED"));
    }
}
#endif /* ENABLE_CONTENT_LIST_SUPPORT */
#endif /* CORE_DISABLE_DVBSI */

static void OpenSITableDB(void)
{
#ifdef ENABLE_SARFT_SUPPORT
    if (SITablesOpenDB(TRUE) != OK)
    {
        SARFT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "OpenSITableDB", "SITablesOpenDB Failed"));
    }
#endif
}

void updateSDTtable(TID_EXTENSIONS *sdt_tid_extn)
{
#ifdef ENABLE_SARFT_SUPPORT
    if (UpdateServiceSQLTable(sdt_tid_extn->table_id_extension_1, sdt_tid_extn->table_id_extension_2) != OK)
    {
        SARFT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "updateSDTtable", "UpdateServiceSQLTable Failed!!!!!!!!!"));
    }
#endif
}

static void updateBATtable(USHORT bouquet_id)
{
#ifdef ENABLE_SARFT_SUPPORT
    if (UpdateBouquetSQLTable(bouquet_id) != OK)
    {
        SARFT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "updateBATtable", "UpdateBouquetSQLTable Failed!!!!!!!!!"));
    }
#endif
}

static void updateNITtable(USHORT network_id)
{
#ifdef ENABLE_SARFT_SUPPORT
    if (UpdateNetworkSQLTable(network_id) != OK)
    {
        SARFT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "updateNITtable", "UpdateNetworkSQLTable Failed!!!!!!!!!"));
    }
#endif
}

#ifdef ENABLE_SECTION_FILTER_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ProcessStartSectionFiltering
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static STATUS ProcessStartSectionFiltering(DBM_PL_START_SECTION_ACQUISITION *pl)
{
    STATUS status = ERROR;
    status = (*table_apit.class->EnableSection)((TABLE*)&table_apit,
        pl->tag, &(pl->filter_params), pl->cb_fn);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessStopSectionFiltering
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static STATUS ProcessStopSectionFiltering(DBM_PL_STOP_SECTION_ACQUISITION *pl)
{
    STATUS status = ERROR;
    status = (*table_apit.class->DisableSection)((TABLE*)&table_apit, pl->tag);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessStopSectionFiltering
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static STATUS ProcessDeleteSection(void *payload)
{
    STATUS status = ERROR;
    DBM_PL_DELETE_SECTION *pl = (DBM_PL_DELETE_SECTION*)payload;
    status = (*table_apit.class->DeleteSection)((TABLE*)&table_apit, pl->tag, pl->slot_number);
    return status;
}
#endif
#ifdef SKEVT_B_SCHEDULE
/*******************************************************************************
*
*  Function Name :  ProcessEnableSkevtbTableAcquistion
*  Description   :  Process the message DBM_EV_ENABLE_SKEVTB_TABLE_ACQUISITION
*                   received from application (through apidbm) .
*
*  Parameters    :  DBM_PL_ENABLE_SKEVTB_TABLE_ACQUISITION *payload
*  Changes       :  table_skevtb_sc, scheduler...
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessEnableSkevtbTableAcquistion(void *payload)
{
    STATUS status = ERROR;
    DBM_PL_ENABLE_SKEVTB_TABLE_ACQUISITION *pld
                    = (DBM_PL_ENABLE_SKEVTB_TABLE_ACQUISITION *)payload;

    if(NULL != pld)
    {
        switch (pld->table)
        {
            case SKEVT_B:
                status = (*table_skevtb_sc.class->EnableService)(
                          (TABLE *)(void *)&table_skevtb_sc);
                break;
            default:
                break;
        }
    }
    return(status);
}
/*******************************************************************************
*
*  Function Name :  ProcessDisableSkevtbTableAcquistion
*  Description   :  Process the message DBM_EV_DISABLE_SKEVTB_TABLE_ACQUISITION
*                   received from application (through apidbm) .
*
*  Parameters    :  DBM_PL_DISABLE_SKEVTB_TABLE_ACQUISITION *payload
*  Changes       :  table_skevtb_sc, scheduler...
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessDisableSkevtbTableAcquistion(void *payload)
{
    STATUS status = ERROR;
    DBM_PL_DISABLE_SKEVTB_TABLE_ACQUISITION *pld
                  = (DBM_PL_DISABLE_SKEVTB_TABLE_ACQUISITION *)payload;
    UBYTE dummy_payload = 0;

    if(NULL != pld)
    {
        switch (pld->table)
        {
            case SKEVT_B:

                status = (*table_skevtb_sc.class->DisableService)(
                          (TABLE *)(void *)&table_skevtb_sc);

                ASP_PostEvent(ASP_EV_DELETE_ALL_RECORDS_FROM_DB,
                             (void *)&dummy_payload, sizeof(UBYTE));
                break;

            default:
                break;
        }
    }
  return(status);
}

static STATUS ProcessBDLServiceReferencesAcquistion(void *payload)
{
    STATUS status = OK;
    DBM_PL_BDL_SET_SERVICES_FOR_SKEVTB_ACQUISITION *pld
                   = (DBM_PL_BDL_SET_SERVICES_FOR_SKEVTB_ACQUISITION *)payload;
    if(NULL != pld)
    {
        SKEVT_SetBDLServiceReferences(pld->service_reference,
                                pld->num_bdl_services);
    }

    return(status);
}

#endif /* SKEVT_B_SCHEDULE */

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
/*******************************************************************************
*
*  Function Name :  ProcessSIUpdateRegistration
*  Description   :  Process the NIT, PMT, SDTA and  SDT update registration
*                    received from application (through apidbm)
*
*  Parameters    :  DBM_PL_NIT_UPDATE_REGISTRATION *payload
*  Changes       :  nit, pmt, sdt, sdta
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessSIUpdateRegistration(void *payload)
{
    STATUS status = OK;

    DBM_PL_SI_UPDATE_REGISTRATION *pld
                   = (DBM_PL_SI_UPDATE_REGISTRATION *)payload;
    if(NULL != pld)
    {
        switch(pld->si_table_type)
        {
            case NIT:
                f_notifyNewNITAvailableCallback = pld->notifySIAvailableCallback;
                if(IsSubTableComplete(NIT, ExtractNetworkIdFromNitTable(),
                                                       GetCommonXconnectionNumber()))
                {
                    (*f_notifyNewNITAvailableCallback)(NIT, INVALID_XCONNECTION);
                }
                break;

            case PMT:
                f_notifyNewPMTAvailableCallback = pld->notifySIAvailableCallback;
                SetPMTSIAvailableCallback(pld->notifySIAvailableCallback);
                if(IsSubTableComplete(PMT, pld->pmt_info.service_id,
                                         (XCONNECTION)pld->pmt_info.xconnection))
                {
                    (*f_notifyNewPMTAvailableCallback)(PMT, pld->pmt_info.xconnection);
                }
                break;

            case SDTA:
                f_notifyNewSDTAAvailableCallback = pld->notifySIAvailableCallback;
                if(IsSubTableComplete(SDTA, UNUSED_EXTENSION, GetCommonXconnectionNumber()))
                {
                    (*f_notifyNewSDTAAvailableCallback)(SDTA, INVALID_XCONNECTION);
                }
                break;

            case SDT:
                f_notifyNewSDTOAvailableCallback = pld->notifySIAvailableCallback;
                if(IsSubTableComplete(SDT, UNUSED_EXTENSION, GetCommonXconnectionNumber()))
                {
                    (*f_notifyNewSDTOAvailableCallback)(SDT, INVALID_XCONNECTION);
                }
                break;
            default:
                break;
        }
    }

    return(status);
}
/*******************************************************************************
*
*  Function Name :  ProcessSIUpdateUnRegistration
*  Description   :  Process the NIT, PMT, SDTA and  SDT update unregistration
*                    received from application (through apidbm)
*
*  Parameters    :  DBM_PL_NIT_UPDATE_REGISTRATION *payload
*  Changes       :  nit, pmt, sdt, sdta
*  Returns       :  STATUS
*
******************************************************************************/
static STATUS ProcessSIUpdateUnRegistration(void *payload)
{
    STATUS status = OK;

    if (payload != NULL)
    {
        TABLE_TYPE *table_type = (TABLE_TYPE *)payload;
        switch(*table_type)
        {
            case NIT:
                f_notifyNewNITAvailableCallback = NULL;
                break;
            case PMT:
                f_notifyNewPMTAvailableCallback = NULL;
                break;
            case SDTA:
                f_notifyNewSDTAAvailableCallback = NULL;
                break;
            case SDT:
                f_notifyNewSDTOAvailableCallback = NULL;
                break;
            default:
                status = OK;
            break;
        }
    }

   return status;
}

/*******************************************************************************
*
*  Function Name : IsSubTableComplete
*  Description   : Whether Subtable is complete or not for given table type
*
*
*  Parameters    : TABLE_TYPE table_type,
*                : USHORT extension
*                : XCONNECTION media_connection
*
*  Changes       : nit,sdt, pmt
*  Returns       : BOOLEAN
*
******************************************************************************/
static BOOLEAN IsSubTableComplete(TABLE_TYPE table_type,
                                 USHORT extension, XCONNECTION xconnection)
{
    TID_EXTENSIONS tid_extensions = {0};
    DB_ACCESS_CONTROL access = {0};
    STATUS status = OK;
    UBYTE *section = NULL;
    BOOLEAN isSubtableComplete = FALSE;

    status = InitTableAccess(&access, &section, table_type, extension, xconnection);

    if(status == OK)
    {
        do
        {
            if (access.table != NULL && access.sub_table != NULL)
            {
                if ((*access.sub_table->class->Status)(access.sub_table, ST_COMPLETE))
                {
                    isSubtableComplete = TRUE;
                    break;
                }
            }
        } while (LocateNextSubTable(&access, &tid_extensions) == OK);
    }

    status = CloseTable(&access);

    if(status != OK)
    {
        isSubtableComplete = FALSE;
    }

    return isSubtableComplete;
}
/* END_IRIS_DATA_SER_DISCOVERY */

#ifdef EIT_PERIODIC_FAST_LOAD
/*******************************************************************************
*  Function Name : SetPeriodicEITFastLoadScheduleTimer
*  Description   : Function clears the timer if already started and starts the timer on EIT fast load Schedule
*  Parameters    : void
*  Returns       : None.
********************************************************************************/
void SetPeriodicEITFastLoadScheduleTimer(void)
{
    UBYTE taskId = OSGetTaskID();
    ULONG schedule_time_delay = (RESTART_EIT_PERIODIC_FAST_LOAD_TIME*MILLISECS_PER_SEC)/RTC_TIMER_UNITS_MS;

    if (periodic_eit_fast_load_schedule_timer_id != INVALID_TIMER_ID)
    {
        (void)TimerClearTimerEx(taskId, periodic_eit_fast_load_schedule_timer_id);
        EIT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "SetPeriodicEITFastLoadScheduleTimer","Clearing timer %d\n", periodic_eit_fast_load_schedule_timer_id));
        periodic_eit_fast_load_schedule_timer_id = INVALID_TIMER_ID;
    }

    (void)TimerSetTimerEx(&periodic_eit_fast_load_schedule_timer_id, schedule_time_delay, DBM_EV_QUEUE, taskId, taskId, DBM_EV_TIMER_EIT_FAST_LOAD_SCHEDULE);
    EIT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "SetPeriodicEITFastLoadScheduleTimer","Setting timer for %u\n", schedule_time_delay));
}

/*******************************************************************************
*  Function Name : ProcessPeriodicEITFastLoadScheduleTimerExpiry
*  Description   : Function deschedules EIT fast load and starts the timer on EIT fast load Deschedule
*  Parameters    : EV_PL_TIMER_TIMEOUT *payload
*  Returns       : STATUS.
********************************************************************************/
static STATUS ProcessPeriodicEITFastLoadScheduleTimerExpiry(void *payload)
{
    STATUS status = ERROR;
    XCONNECTION xconn = GetCommonXconnectionNumber();
    EV_PL_TIMER_TIMEOUT *ptimer_pld = (EV_PL_TIMER_TIMEOUT *)payload;

    if((ptimer_pld != NULL) && (INVALID_TIMER_ID != periodic_eit_fast_load_schedule_timer_id) && (ptimer_pld->TimerId == periodic_eit_fast_load_schedule_timer_id))
    {
        EIT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "ProcessPeriodicEITFastLoadScheduleTimerExpiry","Scheduling tables\n"));
        (*table_eit_sc.class->ScheduleTable)((TABLE *)(void *)&table_eit_sc, xconn);
        periodic_eit_fast_load_schedule_timer_id = INVALID_TIMER_ID;
        status = OK;
    }
    return status;
}
#endif
