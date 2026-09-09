/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  SI Service Event Module                             *
*  File Name           :  DVBSIM.c                                            *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:  1.47  $$Author:   dipankard  $$Date:   Jul 19 2007 17:17:54 $  *
*                                                                             *
******************************************************************************/

#include <time.h>
#include <string.h>

/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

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
#include "locator.h"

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

#include "lpsapi_common.h"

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
#ifdef EPGENGINE_CONFIG_STATISTIC_ENGINE
/* SE Specefic */
#include "setypes.h"
#include "hp.h"
#include "sequery.h"
#include "sedbm.h"
#include "seconfig.h"
#include "sefeeder.h"
#include "statengineinit.h"
#endif

#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))
#include "appmgr.h"
#include "appvod.h"
#endif

#ifdef FEATURE_AUTO_STANDBY
#include "autostandby.h"
#endif /*FEATURE_AUTO_STANDBY*/

#include "blocked.h"
#include "biss.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "timebasedblock.h"
#include "pmm.h"
#include "sdbm.h"
#include "sdbmadapter.h"
#include "clientdef.h"
#include "switchback.h"
#include "context.h"

#ifdef ENGINE_AIT_SUPPORT_ENABLED
#include "api_ait.h"
#include "aithandler.h"
#endif
#ifdef ENABLED_WATER_MARKING_SUPPORT
#include "system_common.h"
#include "wm_api.h"
#endif /* ENABLED_WATER_MARKING_SUPPORT */
#ifdef FEATURE_MOSAIC
#include "mosaic.h"
#endif
#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
#include "recommendations.h"
#endif
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
#include "caservicemapping.h"
#endif
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif /* SAFEC_LIB_SUPPORT */
#ifdef FEATURE_CHANNEL_SEGMENTATION
#include "channelsegmentation.h"
#endif /*FEATURE_CHANNEL_SEGMENTATION*/
/* For Logger */
#include "appenglog.h"
#ifdef ENABLE_FP_MONITORING
#include "fpmonitor.h"
#endif /* ENABLE_FP_MONITORING */

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_DVBSIM_DBG(params)
#else
    #define EPGE_DBG(params)

#endif

/* pseudo channel info */
#define SERV_NULL_PSEUDO                (0xffffu)
#define INVALID_TABLE_TYPE                (0xFFFF)
#define TOTAL_NUM_SI_TABLE              (9)

#define INVALID_TOT_OFFSET              (-1)

#ifndef SAFEC_LIB_SUPPORT
#define strncpy_s(dest, dmax, src, n) strncpy(dest, src, n)
#define memcpy_s(dest, dmax, src, n) memcpy(dest, src, n)
#define memset_s(s, smax, c, n) memset(s, c, n)
#endif /* SAFEC_LIB_SUPPORT */

/* Enumerations to know acquired BAT information */
typedef enum _SI_TABLE_INDEX
{
    SI_TABLE_INDEX_NIT = 0,
    SI_TABLE_INDEX_BAT = 1,
    SI_TABLE_INDEX_SDT = 2,
    SI_TABLE_INDEX_PF  = 3,
    SI_TABLE_INDEX_SCH = 4,
    SI_TABLE_INDEX_REF = 5,
    SI_TABLE_INDEX_TDT = 6,
    SI_TABLE_INDEX_TOT = 7,
    SI_TABLE_INDEX_ALL_SDT = 8,
} SI_TABLE_INDEX;

/* Enumerations to know acquired BAT information */
typedef enum _BAT_ACQUIRED_MASK
{
    BAT_ACQUIRED_MASK_UNKONWN = 0x00000000,
    BAT_ACQUIRED_MASK_PRIMARY = 0x00000001,
    BAT_ACQUIRED_MASK_PRIMARY_TIMEOUT = 0x00000002,
    BAT_ACQUIRED_MASK_SECONDARY = 0x00000004,
    BAT_ACQUIRED_MASK_SECONDARY_TIMEOUT = 0x00000008,
    BAT_ACQUIRED_MASK_TIMEOUT_SAC_FAILURE = 0x00000010
} BAT_ACQUIRED_MASK;

typedef enum _NIT_ACQUIRED_INFO
{
    NIT_UNKNOWN,
    NIT_ACQUIRED,
    NIT_TIMEDOUT
}NIT_ACQUIRED_INFO;

typedef enum _DCSS_LNB_REPROGRAM_SCAN_STATE
{
    DCSS_LNB_REPROGRAM_SCAN_STATE_NONE,
    DCSS_LNB_REPROGRAM_SCAN_STATE_IN_PROGRESS,
    DCSS_LNB_REPROGRAM_SCAN_STATE_COMPLETE
}DCSS_LNB_REPROGRAM_SCAN_STATE;

typedef struct
    _SERVICE_LIST
    {
        DVB_SERVICE_FILTER      serv_list_filter;
        DVB_SERVICE_LIST        serv_list;
        BOOLEAN                 valid_serv_list;
    } SERVICE_LIST;

typedef struct _DCSS_LNB_SCAN_DATA
{
    UBYTE migration_Id;
    UBYTE nit_time_out;
    USHORT nit_pid;
    TRANSPORT_STREAM test_TS;
    UBYTE tp_id;
    UBYTE force_migration_status;
}DCSS_LNB_SCAN_DATA;

/***** local variables *******/

#define MAX_NUM_DESCRIPTOR_INFO (255)
#define COMPONENT_DESCRIPTOR_TAG (0x50)
#define DCSS_SCAN_NIT_LINKAGE_LEN (20)
#define NIT_LINKAGE_BUFFER_LENGTH (256)
#ifdef FEATURE_PERIODIC_REBOOT
#define PERIODICREBOOT_NIT_LINKAGE_LEN (7)
#endif /* FEATURE_PERIODIC_REBOOT */

/* variable to cache TS ID notified in nit descriptor for DCSS LNB reprogram validation */
static UBYTE f_test_ts_id = 0;

static BOOLEAN
    f_si_table_load_status[TOTAL_NUM_SI_TABLE]  = {FALSE};

/* holds the information about acuired bat table notification from lower layer */
static BAT_ACQUIRED_MASK f_bat_notification_info = BAT_ACQUIRED_MASK_UNKONWN;

static NIT_ACQUIRED_INFO f_nit_notification_info = NIT_UNKNOWN;

static TIMEUTIL_TIMER f_PVR_mode_timer = {0, NULL, NULL};
static USHORT f_nit_table_network_id = 0;
static BOOLEAN f_is_wait_for_fast_load_complete = FALSE;

/* Set the PVR mode entry flag TRUE in case of Extended HDD support and
 * DVRLite feature. In this case EPG will enable PVR mode.
 * Other cases Appengine will enable PVR mode during Livetune.
 * Its added for EVO14 (FEATURE_OPEN_APP_SUPPORT)
 */
#ifdef FEATURE_OPEN_APP_SUPPORT
#if (defined FEATURE_HDD_EXTENDER_SUPPORT || defined FEATURE_USB_XTVLITE)
    /* EPG will enable PVR mode */
static BOOLEAN f_enable_pvrmode_entry = TRUE;
#else
    /* Appengine will enable PVR mode during LiveTune */
static BOOLEAN f_enable_pvrmode_entry = FALSE;
#endif /* FEATURE_HDD_EXTENDER_SUPPORT || FEATURE_USB_XTVLITE */
#else
/*If boolean flag is made as true , EPG will enable the PVR
  *If boolean flag is made as flase , Engine will enable PVR after first live tune*/
#if (defined FEATURE_HDD_EXTENDER_SUPPORT || defined ENABLE_LINUX_FS_SUPPORT)
static BOOLEAN f_enable_pvrmode_entry = TRUE;
#else
static BOOLEAN f_enable_pvrmode_entry = FALSE;
#endif
#endif /* FEATURE_OPEN_APP_SUPPORT */

static BOOLEAN f_notify_si_after_SGD = FALSE;

static BOOLEAN f_notify_si_after_DCSS_LNB_reprogram_scan = FALSE;
static DCSS_LNB_REPROGRAM_SCAN_STATE f_DCSS_LNB_reprogram_scan_state = DCSS_LNB_REPROGRAM_SCAN_STATE_NONE ;
static DCSS_LNB_SCAN_DATA f_dcss_lnb_scan_data = {0};
static ULONG f_DCSS_scan_timer = INVALID_TIMER_ID;
/*static USHORT                       f_global_network_id     = 0 ;*//* VARIABLE ONLY ASSIGNED , NOT USED ANYWHERE*/
/*static USHORT                       f_global_bouquet_id       = 0;*//* VARIABLE ONLY ASSIGNED , NOT USED ANYWHERE*/


#ifdef FEATURE_HYBRID_SERVICE_LIST
static const HYBRID_SERVICE_INFO NULL_HYB_SERVICE = {0xff,0xff,0xffff};
/* holds the information of num of sat services */
static USHORT f_num_sat_services_in_bat = 0;
/* holds the information of num of ip services */
static USHORT f_num_ip_services_in_bat = 0;
#endif /* FEATURE_HYBRID_SERVICE_LIST */

/*Holds information whether thw service list update (timeout) notified to EPG  or not*/
static BOOLEAN f_sub_table_timout_notified = FALSE;

/* It holds the current service list table entry */
static DVB_SERVICE_REF
    f_serv_ref_list[EPGE_DVBSIM_MAX_NUM_SERVICES];

static BOOLEAN
    f_is_broadcaster_services_included_in_stored = FALSE;

static BOOLEAN
    f_process_new_table = TRUE;
static BOOLEAN f_is_broadcaster_list_changed = FALSE ;

/* The home network registered to the core for the TS monitoring */
#ifndef FEATURE_CABLESCAN
static SERVICE_REF f_home_nw_serv_ref               = {0};
#endif

static SERVICE_LIST
    f_service_list = { {0},{0},0 };

/* Holds the information of the event which was notified to EPG and
used to ignore the duplicate EIT-PF notifications */

static DVB_EVENT_INFO   f_previous_event_info = {{0},0};

/* Number of days for which schedule can be stored in core */
static UBYTE
    f_num_eit_sch_days = 0;

/* Callback function to SI Table aquire notification */
static SITableAquiredClBk
    NotifySITableChangeHandler = NULL;

/* Callback function to SI Table aquire notification */
static UnAuthorizeSITableAquiredClBk
    NotifyUnAuthorizeSITableHandler = NULL;

/* Callback function to broadcaster network tune */
static BroadcasterNetworkTuneClBk
    NotifyBroadcasterNetworkTuneHandler = NULL;

static BroadcasterNetworkTuneClBk
    NotifyTMSBroadcasterNetworkTuneHandler = NULL;

/* Call back function to notify the SI Query Response Availability */
static SIQueryClBk
    NotifySIQueryHandler = NULL;

/* Call back function to notify service list update notification */
static ServiceListUpdateClBk
    NotifyServiceListUpdateHandler = NULL;

static ServiceListUpdateClBk
    NotifyTMSServiceListUpdateHandler = NULL;

static ServiceLogoUpdateClbk
    NotifyTMSServiceLogoUpdateHandler = NULL;

static ScheduleUpdateClBk
    NotifyTMSScheduleUpdateHandler = NULL;

static DCSSScanStatusCB NotifyDCSSScanStatusHandler = NULL;

/* Timer to broadcaster network tune */
static BROADCASTER_NETWORK_AUTO_TUNE_TIMER_INFO
    f_broadcaster_network_auto_tune = {0};

/*Static pointer for buffer allocated for Linkageservices list creation*/
static LINKAGE_DESC_INFO *f_linkage_services = NULL;
static LINKAGE_DESC_INFO f_cached_linkage_service[1] = {{0}};

/* This static variable is moved to file level from the function
 * getDVBServiceExtendedInfo(), as this value should be reset while changing
 * the box language. By resetting the locator, This will avoid the junk value
 * cache in service title after the box language change.
 */
static LOCATOR f_srv_ext_info_locator = {0};

static LONG f_last_tot_offset = INVALID_TOT_OFFSET; /*last time offset value received from TOT*/

/* Call back function to notify tot update notification */
static TOTUpdateClBk NotifyTOTUpdateHandler = NULL;
static TOTUpdateClBk NotifyTMSTOTUpdateHandler = NULL;
static TDTUpdateClBk NotifyTMSTDTUpdateHandler = NULL;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

static FILTERED_BROADCASTER_SERVICE_LIST f_filtered_broadcaster_list[EPGE_MAX_FILTERED_BROADCASTER_LIST];

static FILTERED_CATEGORY_SERVICE_LIST f_filtered_category_list = {0};

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
static PAT_NOTIFICATION_CALLBACK f_pat_notify_callback = NULL;

/**** local (static function declarations) */
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

/*Function to get the index of new BAT ServiceList from BAT ServiceList array*/
static STATUS
    GetNewFilteredBroadcasterServiceList(_out_ UBYTE *serv_list_index);

static void
    ResetAllFilteredBroadcasterLists(void);

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

/*Callback for time out of pvr mode timer*/
static XSTATUS PVRModeTimeOutProc(_in_ TIMEUTIL_TIMER *timer);

/* Entry to enable PVR mode after Manual tune */
static void PVRModeEntry(void);

static void NotifySIAfterSGD(void);

/* Auto tune timer callback procedure */
static STATUS
    BroadcasterNetworkTuneTimerProc (_in_ TIMEUTIL_TIMER *timer);

/* FUNCTION NOT USED ANYWHERE*/
/*
static void
    UpdatePseudoChannels (_in_ BAT_SERVICE_INFO *old_entry, _in_ BAT_SERVICE_INFO *new_entry);
*/

/* Note : This function should be called after CommenceSITableEnquiry(_in_ TABLE_TYPE table) */
static STATUS GetServiceRefFromCore(_in_ SERVICE_TYPE service_type,
    _in_ USHORT counter, _out_ LOCATOR *serv_loc, _in_ TABLE_TYPE table,
    _in_ USHORT bouquet_id);

static STATUS
    getDVBServiceExtendedInfo (_in_ LOCATOR *serv_loc, _in_out_ EXTENDED_DVB_SERVICE_INFO *serv_info);

/* Srevice List related local functions */
static void
    InitializeServiceList (_in_out_ SERVICE_LIST *serv_list, _in_ DVB_SERVICE_FILTER *serv_filter,
        _in_ DVB_SERVICE_REF serv_ref_list[]);

static BOOLEAN
    IsValidServiceList (_in_ SERVICE_LIST *serv_list);

static BOOLEAN
    IsEqualServiceListFilter (_in_ DVB_SERVICE_FILTER *filter_1, _in_ DVB_SERVICE_FILTER *filter_2);

static void
    CreateServiceList (_in_out_ SERVICE_LIST *serv_list);

static void
    DestroyServiceList (_in_out_ SERVICE_LIST *serv_list);

static
    ULONG NetworkTypeMaskFromNetworkId(_in_ USHORT network_id);

static STATUS
    getLocatorFromDvbServiceInfo(_in_ DVB_SERVICE_INFO *serv_info, _out_ LOCATOR *loc);

static BOOLEAN
    ProcessSITable(ULONG event);

static USHORT MapAppTableId(_in_ SITableID table_id);


static STATUS GetLinkageServiceList(_in_ LINKAGE_DESC_REQUEST_INFO*request_info ,
    _out_ USHORT *srv_list_size);
static STATUS CreateLinkageServiceList(_in_  LINKAGE_DESC_REQUEST_INFO*request_info ,
        _out_ LINKAGE_DESC_INFO **linkage_desc_info, _out_ USHORT *srv_list_size);
static STATUS   UpdateLinkageDescInfo(_in_out_  LINKAGE_DESC_REQUEST_INFO* request_info);
static STATUS FindVODBarkerLinkageServiceRef(_in_ SERVICE_REF linkage_service,
    _in_ LINKAGE_DESC_INFO* service_desc, _in_ USHORT num_linkage_desc_info,_out_ USHORT* match_index);
static ULONG GetVODServiceGroupId(_in_ LINKAGE_DESC_INFO *linkage, _in_ GROUP_ID_REF *group_id_ref);
static void AllocateBufferForLinkageServices(void);

/*Method notifies service list updatation to Application with valid source, status and tablemaskvalues
which are defined in SERVICE_LIST_SOURCE & SERVICE_LIST_STATUS & TABLE_ID_MASK enums respectivly*/
static void NotifyServiceListUpdate(_in_ ULONG source, _in_ ULONG status,_in_ ULONG table_mask);
static void NotifyEventListUpdate(void);

/*Method updates the global variable w.r.t input value*/
static void UpdateBatAcquiredInfo(_in_ USHORT bouquet_id,
    _in_ SERVICE_LIST_STATUS srv_list_status);

#if ((defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST))
/* Method checks the deliver type of the service and if it's SERVICE_DELIVERY_TYPE_IP then
it sets the epg_info flag to "NON_RECORDABLE_MASK" */
static STATUS SetEPGInfoBitsForOTTIPService(_in_ LOCATOR *serv_locator,
    _out_ UBYTE *epg_info, _in_ USHORT *info_buffer_length);

#endif /*(defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST)*/

#ifdef FEATURE_HYBRID_SERVICE_LIST
/*Function returns deliver tag based on the srv_delivery_type */
static UBYTE GetDeliveryTag(_in_ SERVICE_DELIVERY_TYPE srv_delivery_type);
#endif

/*Method tells that whether client is dependent on input table_mask or not. Method decides the
return value based on macro CLIENT_TABLE_MASK_FOR_SERVICE_LIST_UPDATION value.*/
static BOOLEAN IsClientDependsOnTableMask(ULONG table_mask);

/*Method tells whether BATs are timed out or not.
NOTE : 1. If APIManualTune is called by EPG, and any one of the BAT is timed out then method
returns TRUE.
2. This method should be used only for the BAT, NIT and Service List Notifications,cannot be used
else where as it is dependent on the manual tune flow.*/
static BOOLEAN IsAllBATTimedOut(void);

/*Method returns BAT acquisition status. If there is only one front end then it checks only for
the primary BAT acquisition status and if num of front ends are more than one (currently two)
then it checks for both primary and secondary BAT acquisition status
NOTE : 1. If APIManualTune is called by EPG, and any one of the BAT is aquired then method
returns TRUE.
2. This method should be used only for the BAT, NIT and Service List Notifications,cannot be used
else where as it is dependent on the manual tune flow.*/
static BOOLEAN IsAllBATAcquired(void);

/*Method tells whether service list needs to notify or not.
NOTE :-This method should be used only for the BAT, NIT and Service List Notifications,
cannot be used else where as it is dependent on the manual tune flow.*/
static BOOLEAN IsServiceListNotifyOnNIT(void);

/*Method tell whether service belongs to broadcater network or not. It returns TRUE in following
conditions :-
    1. IF project supports test n/w id i.e. if CLIENT_TEST_NETWORK_ID is enabled for project,
    then it compares the test n/w id with n/w id which is stored in NVRAM. And if both are matches
    then it checks the service network id (input param) if this also matches.
    2. ELSE it check with client defined broadcaster n/w ids
        A). IF client n/w id is not zero AND any one of the client n/w id in the list
            matches with service n/w id.
        B). ELSE IF client n/w id is  zero AND client n/w id matches with RAM cached n/w id
            (f_nit_table_network_id).
Method returns FALSE if any of above conditions don't match*/
static BOOLEAN IsBroadcasterNetworkService(_in_ USHORT given_nw_id);

/* Method tells if we have to schedule for EIT or not for a particular service */
static BOOLEAN IsScheduleForEITAllowed(_in_ SERVICE_REF *serv_ref);

/* Method to get the table Id mask values into service list update info*/
static void GetTableIdMask(_out_ TABLE_ID_MASK *table_id_mask);

/************************** DVBSIM_Handler internal Methods ***************************/
static void ProcessNewEITPF(_in_ void *, _out_ LOCATOR *, _out_ BOOLEAN *);
static void ProcessNewEITREF(_in_ void *, _out_ LOCATOR *, _out_ BOOLEAN *);
static void ProcessNewEITSCH(_in_ void *, _out_ LOCATOR *, _out_ BOOLEAN *, _out_ EIT_SCHED_DAYS *);
static void ProcessNewBAT(_in_ void *, _out_ LOCATOR *, _out_ BOOLEAN *);
static void ProcessNewServiceLogo(void);
static void ProcessServiceList(_in_ void *, _out_ LOCATOR *);
static void ProcessNewNIT(_in_ void *, _out_ LOCATOR *, _out_ BOOLEAN *);
static void ProcessNewSDT(_in_ void *, _out_ LOCATOR *, _out_ BOOLEAN *);
static void ProcessAllSDT(_in_ void *);
static void ProcessEventReq(_in_ void *);
static void ProcessNewTOT(_in_ void *, _out_ BOOLEAN *);
static void ProcessNewTDT(_in_ void *, _out_ BOOLEAN *);
static void ProcessNITSignFailed(_in_ void *, _out_ LOCATOR *, _out_ BOOLEAN *);
static void ProcessSubTableTimeOut(_in_ void *payload);
static void ProcessTimeRetrieved(_in_ void *payload);
static void ProcessNITTimeOut(void);
static void ProcessBATTimeOut(void);
static void UpdateNitAcquiredInfo(_in_ SERVICE_LIST_STATUS srv_list_status);
static BOOLEAN IsPrimaryBATAcquired(void);
static BOOLEAN IsSecondaryBATAcquired(void);
static BOOLEAN IsPrimaryBATTimedOut(void);
static BOOLEAN IsSecondaryBATTimedOut(void);
static BOOLEAN IsNITAcquired(void);
static BOOLEAN IsNITTimedOut(void);
static BOOLEAN IsNITInfoAcquired(void);

#ifdef FEATURE_DRM_SUPPORT
static STATUS ProcessSubTableTimeOutOfSACFailure( _in_ USHORT bouquet_id );
#endif

#ifdef FEATURE_USER_PRIVATE_DATA_SUPPORT
static void ProcessNewPDT(_in_ void *payload, _out_ USHORT *table_id, _out_ LOCATOR *serv_loc,
    _out_ BOOLEAN *new_si_notify);
static USHORT MapComponentTypeToMask(_in_ AUX_DATA_COMP_TYPE component_type);
#endif /* FEATURE_USER_PRIVATE_DATA_SUPPORT */

static void RefereshDBOnBrodcasterUpdate(void);

static BOOLEAN IsWaitForFastLoadComplete(void);
static void ProcessFastLoadComplete(_in_ void *payload);
static STATUS GetDCSSLNBScanData(_out_ DCSS_LNB_SCAN_DATA *dcss_lnb_scan_data);
static STATUS TuneToStartUpTs(BOOLEAN save_migration_data);
static STATUS DCSSScanTimeOutProc(_in_ TAG user_data);
static void DCSSClearTimer(void);
static void HandleDCSSLNBReprogramScanComplete(void);
static DCSS_LNB_REPROGRAM_METHOD GetDCSSLNBMigrationStrategy (void);
static void NotifySIToApplication(ULONG table_id);
static void HandleNoSignalDescData(void);
#ifdef FEATURE_PERIODIC_REBOOT
static void HandlePeriodicRebootDescData(void);
#endif /* FEATURE_PERIODIC_REBOOT */

/**************************************************************************************/

/********************External Functions Exposed********************/


/*
 * EPG will informs the Middleware about the client SI schedule depth configuration
 * and its receiving table mode.
 */

/* Notification Handler for SI Updates */
void
    ENGAPIDvbSimRegisterSIChangeHandler(_in_ SITableAquiredClBk clbkFunc)
    {
        NotifySITableChangeHandler = clbkFunc;
        EPGE_DBG(("ENGAPIDvbSimRegisterSIChangeHandler: Notification"));
    }

/* Notification Handler for unauthorize SI Updates */
void ENGAPIDvbSimRegisterUnAuthorizeSITableHandler(
    _in_ UnAuthorizeSITableAquiredClBk clbkFunc)
{
    UNAUTHORIZE_NIT_TABLE_STATUS nit_authorization_status = {0};

    NotifyUnAuthorizeSITableHandler = clbkFunc;

    SDBM_API_GetNITAuthorizationStatus(&nit_authorization_status);
    EPGE_DBG(("ENGAPIDvbSimRegisterUnAuthorizeSITableHandler: Notification[%u]",
        NotifySITableChangeHandler));

    /**
    * In box bootup case, the core may post the NIT signed failure notification
    * as earlier before the Java-EPG is register the listener for unauthorize
    * event callback. In this case, the Engine shall maintains the status and
    * send the notification to EPG when they register the listener.
    */
    if (NotifyUnAuthorizeSITableHandler &&
        (nit_authorization_status.nit_authorization_status ==
        UNAUTHORIZED_SI_TABLE))
    {
        APISendSelfEvent(AP_EV_DB_NIT_SUB_TABLE_SIGN_FAILED,
            &nit_authorization_status.unauthorized_nit_payload,
            sizeof(PL_APP_NEW_NIT_SUB_TABLE));

        EPGE_DBG((" EV_NEW_NIT_SUB_TABLE WITH NETWORK ID = %d ",
            nit_authorization_status.unauthorized_nit_payload.network_id));

    }
}

/* Notification Handler for broadcaster network tune */
void
    ENGAPIDvbSimRegisterBroadcasterNetworkTuneHandler(_in_ BroadcasterNetworkTuneClBk clbkFunc)
    {
        NotifyBroadcasterNetworkTuneHandler = clbkFunc;
        EPGE_DBG(("ENGAPIDvbSimRegisterBroadcasterNetworkTuneHandler: Notification"));
    }

/* Notification Handler for broadcaster network tune */
void ENGAPIDvbSimRegisterTMSBroadcasterNetworkTuneHandler(
        _in_ BroadcasterNetworkTuneClBk clbkFunc)
{
    NotifyTMSBroadcasterNetworkTuneHandler = clbkFunc;
    EPGE_DBG(("ENGAPIDvbSimRegisterTMSBroadcasterNetworkTuneHandler: Notification"));
}

/*******************************************************************************
* Function : ENGAPIDvbSimRegisterSIQueryHandler
* Description : This functions initializes the handled with call back function
* Parameters :
*            _in_ SIQueryClBk : name of the callback function
********************************************************************************/
void
    ENGAPIDvbSimRegisterSIQueryHandler(_in_ SIQueryClBk clbkFunc)
    {
        NotifySIQueryHandler = clbkFunc;
    }

void ENGAPIDvbSimRegisterServiceListUpdateHandler(
    _in_ ServiceListUpdateClBk clbkFunc)
{
    EPGE_ENTRY_DBG(("ENGAPIDvbSimRegisterServiceListUpdateHandler"));
    NotifyServiceListUpdateHandler = clbkFunc;
    EPGE_EXIT_DBG((" ENGAPIDvbSimRegisterServiceListUpdateHandler"));
}

void ENGAPIDvbSimRegisterTMSServiceListUpdateHandler(
        _in_ ServiceListUpdateClBk clbkFunc)
{
    EPGE_ENTRY_DBG(("ENGAPIDvbSimRegisterTMSServiceListUpdateHandler"));
    NotifyTMSServiceListUpdateHandler = clbkFunc;
    EPGE_EXIT_DBG((" ENGAPIDvbSimRegisterTMSServiceListUpdateHandler"));
}

void ENGAPIDvbSimRegisterTMSServiceLogoUpdateHandler(
        _in_ ServiceLogoUpdateClbk clbkFunc)
{
    EPGE_ENTRY_DBG(("ENGAPIDvbSimRegisterTMSServiceLogoUpdateHandler"));
    NotifyTMSServiceLogoUpdateHandler = clbkFunc;
    EPGE_EXIT_DBG((" ENGAPIDvbSimRegisterTMSServiceLogoUpdateHandler"));
}

STATUS ENGAPIDvbSimGetIPServiceDeliveryInfo(_in_ SERVICE_REF *service_ref,
                                            _out_ IP_DELIVERY_DESC_EX *ip_delivery_desc)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetIPServiceDeliveryInfo"));
    /* TODO
        Appropriate APIGet... to get delivery info via non-EVODB CAL shall be defined.
    */
    EPGE_ERROR_DBG(("TODO: Implement service delivery retrieval from legacy non-EVODB cal interface"));
    EPGE_EXIT_DBG((" ENGAPIDvbSimGetIPServiceDeliveryInfo"));

    return status;
}

STATUS ENGAPIDvbSimGetRecordReplayInfo(_in_ LOCATOR *serv_loc,
                                       _out_ UBYTE *rec_rep_info)
{
    STATUS              status = ERROR;
    USHORT              info_byte = RECORD_REPLAY_DESC_LEN;
    DESC_INPUT_DATA     desc_input = {0};
    TABLE_TYPE          table_id = SDT;
    DVB_SERVICE_INFO    service_info = {0};
    LOCATOR             loc = {0};

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetRecordReplayInfo"));

    if ((serv_loc != NULL) && (rec_rep_info != NULL))
    {
        desc_input.type.service_ref = &(serv_loc->loc.srv_ref);
        desc_input.tag = (UBYTE)(serv_loc->loc_type);

        status = APIGetDescriptor(RECORD_REPLAY_DESC, table_id,
                    (USHORT)PRIV_DESCRIPTOR, desc_input, rec_rep_info, &info_byte);
        EPGE_DBG(("ENGAPIDvbSimGetRecordReplayInfo: APIGetDescriptor: status: %d "
            "info_byte: %d", status, *rec_rep_info));

        if ((OK != status) && (TRUE == ONSIM_IsOtherNetworkServicesSupported()))
        {
            /* Read Service RecordReplayAccessInfo info from ONS */
            loc = *serv_loc;
            loc.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;

            status = ENGAPIOnSimGetServiceInfo(&loc, &service_info);
            if (OK == status)
            {
                *rec_rep_info = service_info.record_replay_info;
            }
            EPGE_DBG(("ENGAPIDvbSimGetRecordReplayInfo: "
                "ENGAPIOnSimGetServiceInfo: status: %d info_byte: %d", status, *rec_rep_info));
        }
    }
    EPGE_EXIT_DBG(("ENGAPIDvbSimGetRecordReplayInfo"));
    return status;
}

STATUS ENGAPIDvbSimGetGetRestartInfo(_in_ LOCATOR * serv_loc, _out_ RESTART_SERVICE_PROPERTY *restart_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetGetRestartInfo"));

    if((serv_loc != NULL) && (restart_info != NULL))
    {
        status = APIGetRestartCatchupCapabilities(RESTART_SERVICE_AVAILABILITY, &serv_loc->loc.srv_ref, restart_info);
        EPGE_DBG(("ENGAPIDvbSimGetGetRestartInfo::APIGetRestartCatchupCapabilities:status[%d]",status));
    }
    EPGE_EXIT_DBG(("ENGAPIDvbSimGetGetRestartInfo"));

    return status;
}

void ENGAPIDvbSimRegisterTMSScheduleUpdateHandler(
        _in_ ScheduleUpdateClBk clbkFunc)
{
    EPGE_ENTRY_DBG(("ENGAPIDvbSimRegisterTMSScheduleUpdateHandler"));
    NotifyTMSScheduleUpdateHandler = clbkFunc;
    EPGE_EXIT_DBG((" ENGAPIDvbSimRegisterTMSScheduleUpdateHandler"));
}

/* Notification Handler for broadcaster network tune */
void
    ENGAPIDvbSimStartBroadcasterNetworkTuneTimer(LOCATOR *serv_loc)
    {
        ULONG       duration                = 0;
        BOOLEAN     is_broadcaster_service  = FALSE;

        EPGE_ENTRY_DBG(("ENGAPIDvbSimStartBroadcasterNetworkTuneTimer"));

        is_broadcaster_service = ENGAPIDvbSimIsBroadcasterService(serv_loc);
        if(is_broadcaster_service == TRUE)
        {
            ENGAPIDvbSimClearBroadcasterNetworkTuneTimer();
        }
        else if(f_broadcaster_network_auto_tune.timer_enabled != TRUE)
        {
            duration = CLIENT_GetBroadcasterNetworkTuneDuration();
            ENGAPIDvbSimResetBroadcasterNetworkTuneTimer(duration);
        }
        else
        {
            EPGE_DBG(("NOTICE:Neither Broadcase service nor Broadcaster N/W auto tune enabled"));
        }
        EPGE_EXIT_DBG(("ENGAPIDvbSimStartBroadcasterNetworkTuneTimer"));
    }

void ENGAPIDvbSimResetBroadcasterNetworkTuneTimer(_in_ ULONG duration)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIDvbSimResetBroadcasterNetworkTuneTimer"));

    if(duration)
    {
    f_broadcaster_network_auto_tune.timer.delay      = duration;
    f_broadcaster_network_auto_tune.timer.timer_proc = BroadcasterNetworkTuneTimerProc;

    status = TIMEUTIL_SetTimer(&(f_broadcaster_network_auto_tune.timer));
    if (status == OK)
    {
        f_broadcaster_network_auto_tune.timer_enabled = TRUE;
    }
    }
    else
    {
            EPGE_DBG(("ENGAPIDvbSimResetBroadcasterNetworkTuneTimer:  Broadcaster N/W auto tune not enabled "));
    }
    EPGE_EXIT_DBG(("ENGAPIDvbSimResetBroadcasterNetworkTuneTimer"));
}

void
    ENGAPIDvbSimClearBroadcasterNetworkTuneTimer()
    {
        EPGE_ENTRY_DBG(("ENGAPIDvbSimClearBroadcasterNetworkTuneTimer"));
        f_broadcaster_network_auto_tune.timer_enabled = FALSE;
        TIMEUTIL_ClearTimer(&(f_broadcaster_network_auto_tune.timer));
        EPGE_EXIT_DBG(("ENGAPIDvbSimClearBroadcasterNetworkTuneTimer"));
    }

BOOLEAN
    ENGAPIDvbSimIsBroadcasterService(_in_ LOCATOR *serv_loc)
    {
        ULONG   network_type_mask = NETWORK_TYPE_MASK_UNKNOWN;
        BOOLEAN is_broadcaster_serv = FALSE;

        EPGE_ENTRY_DBG(("ENGAPIDvbSimIsBroadcasterService"));

        network_type_mask = NetworkTypeMaskFromNetworkId(((serv_loc->loc).srv_ref).original_network_id);

        if(network_type_mask == NETWORK_TYPE_MASK_BROADCASTER)
        {
            is_broadcaster_serv = TRUE;
        }
        else
        {
            EPGE_DBG(("NOTICE:Not Broadcaster N/W and network_type_mask = %ul",network_type_mask));
        }
        EPGE_EXIT_DBG(("ENGAPIDvbSimIsBroadcasterService"));
        return is_broadcaster_serv;
    }

STATUS
    ENGAPIDvbSimSetSITableLoadStatus(_in_ SITableID table_id,
        _in_ BOOLEAN load_status)
    {
        STATUS status = ERROR;
        ULONG table_index = 0;
        EPGE_ENTRY_DBG(("ENGAPIDvbSimSetSITableLoadStatus"));
        switch (table_id)
        {
            case NIT_TABLE_ID:
                f_si_table_load_status[SI_TABLE_INDEX_NIT] = load_status;
                table_index = SDBM_SI_TABLE_INDEX_NIT;
                status = SDBM_API_SetSITableLoadStatus((ULONG)table_index,load_status);
                if (load_status == FALSE)
                {
                    f_nit_notification_info = NIT_UNKNOWN;
                }
                status = OK;
               break;

            case BAT_TABLE_ID:
                f_si_table_load_status[SI_TABLE_INDEX_BAT] = load_status;
                table_index = SDBM_SI_TABLE_INDEX_BAT;
                status = SDBM_API_SetSITableLoadStatus((ULONG)table_index,load_status);
                if (load_status == FALSE)
                {
                    f_bat_notification_info = BAT_ACQUIRED_MASK_UNKONWN;
                }
                status = OK;
                break;

            case SDT_TABLE_ID:
                f_si_table_load_status[SI_TABLE_INDEX_SDT] = load_status;
                table_index = SI_TABLE_INDEX_SDT;
                status = OK;
                break;

            case EIT_PF_TABLE_ID:
                f_si_table_load_status[SI_TABLE_INDEX_PF] = load_status;
                table_index = SI_TABLE_INDEX_PF;
                status = OK;
                break;

            case EIT_SCH_TABLE_ID:
                f_si_table_load_status[SI_TABLE_INDEX_SCH] = load_status;
                table_index = SI_TABLE_INDEX_SCH;
                status = OK;
                break;

            case EIT_REF_TABLE_ID:
                f_si_table_load_status[SI_TABLE_INDEX_REF] = load_status;
                table_index = SI_TABLE_INDEX_REF;
                status = OK;
                break;

            case SDT_ALL_DUMMY_TABLE_ID:
                f_si_table_load_status[SI_TABLE_INDEX_ALL_SDT] = load_status;
                status = OK;
                break;

            default:
                EPGE_ERROR_DBG(("Other DVB Table ID = 0x00%x",table_id));
                break;
        }
        EPGE_EXIT_DBG((" ENGAPIDvbSimSetSITableLoadStatus status = %d",status));

        return status;
    }

STATUS
    ENGAPIDvbSimGetSITableLoadStatus(_in_ SITableID table_id,
        _out_ BOOLEAN *is_loaded)
    {
        STATUS status = ERROR;
        EPGE_ENTRY_DBG(("ENGAPIDvbSimGetSITableLoadStatus"));

        if(is_loaded != NULL)
        {
            *is_loaded = FALSE;
            switch (table_id)
            {
                case NIT_TABLE_ID:
                    *is_loaded = f_si_table_load_status[SI_TABLE_INDEX_NIT];
                    EPGE_DBG(("GetSITableLoadStatus SI Table Loadf_si_table_load_status[SI_TABLE_INDEX_NIT][%d]",
                        f_si_table_load_status[SI_TABLE_INDEX_NIT]));
                    status = OK;
                   break;

                case BAT_TABLE_ID:
                    *is_loaded = f_si_table_load_status[SI_TABLE_INDEX_BAT];
                    EPGE_DBG(("GetSITableLoadStatus f_si_table_load_status[SI_TABLE_INDEX_BAT][%d]",
                        f_si_table_load_status[SI_TABLE_INDEX_BAT]));
                    status = OK;
                    break;

                case SDT_TABLE_ID:
                    *is_loaded = f_si_table_load_status[SI_TABLE_INDEX_SDT];
                    EPGE_DBG(("GetSITableLoadStatus f_si_table_load_status[SI_TABLE_INDEX_SDT][%d]",
                        f_si_table_load_status[SI_TABLE_INDEX_SDT]));
                    status = OK;
                    break;

                case EIT_PF_TABLE_ID:
                    *is_loaded = f_si_table_load_status[SI_TABLE_INDEX_PF];
                    EPGE_DBG(("GetSITableLoadStatus f_si_table_load_status[EIT_PF_TABLE_ID][%d]",
                        f_si_table_load_status[SI_TABLE_INDEX_PF]));
                    status = OK;
                    break;

                case EIT_SCH_TABLE_ID:
                    *is_loaded = f_si_table_load_status[SI_TABLE_INDEX_SCH];
                    EPGE_DBG(("GetSITableLoadStatus f_si_table_load_status[EIT_SCH_TABLE_ID][%d]",
                        f_si_table_load_status[SI_TABLE_INDEX_SCH]));
                    status = OK;
                    break;

                case EIT_REF_TABLE_ID:
                    *is_loaded = f_si_table_load_status[SI_TABLE_INDEX_REF];
                    EPGE_DBG(("GetSITableLoadStatus f_si_table_load_status[EIT_REF_TABLE_ID][%d]",
                        f_si_table_load_status[SI_TABLE_INDEX_REF]));
                    status = OK;
                    break;

                case TDT_TABLE_ID:
                    *is_loaded = f_si_table_load_status[SI_TABLE_INDEX_TDT];
                    EPGE_DBG(("GetSITableLoadStatus f_si_table_load_status[TDT_TABLE_ID][%d]",
                        f_si_table_load_status[SI_TABLE_INDEX_TDT]));
                    status = OK;
                    break;

                case TOT_TABLE_ID:
                    *is_loaded = f_si_table_load_status[SI_TABLE_INDEX_TOT];
                    EPGE_DBG(("GetSITableLoadStatus f_si_table_load_status[TOT_TABLE_ID][%d]",
                        f_si_table_load_status[SI_TABLE_INDEX_TOT]));
                    status = OK;
                    break;

                case SDT_ALL_DUMMY_TABLE_ID:
                    *is_loaded = f_si_table_load_status[SI_TABLE_INDEX_ALL_SDT];
                    EPGE_DBG(("GetSITableLoadStatus f_si_table_load_status[SI_TABLE_INDEX_ALL_SDT][%d]",
                        f_si_table_load_status[SI_TABLE_INDEX_ALL_SDT]));
                    status = OK;
                    break;

                default:
                    EPGE_ERROR_DBG(("Other DVB Table ID = 0x00%x",table_id));
                    break;
            }
        }

        EPGE_EXIT_DBG((" ENGAPIDvbSimGetSITableLoadStatus:  status [%d], table_id [%d], is_loaded [%d] ",
            status, table_id, *is_loaded));

        return status;
    }


/* Get the cached service list */
/* Note : API will Create the service cache list if required */
STATUS
    ENGAPIDvbSimGetServiceListCache(_in_ DVB_SERVICE_FILTER *srv_filter,
                                    _out_ DVB_SERVICE_LIST *srv_list)
    {
        STATUS              status          = ERROR     ;
        BOOLEAN             is_valid        = FALSE     ;
        BOOLEAN             is_equal        = FALSE     ;

        EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceListCache"));

        if((srv_filter != NULL) && (srv_list != NULL))
        {
            is_valid = IsValidServiceList(&f_service_list);
            if(is_valid == TRUE)
            {
                is_equal = IsEqualServiceListFilter(&(f_service_list.serv_list_filter), srv_filter);
            }

            if(is_equal == FALSE)
            {
                InitializeServiceList(&f_service_list, srv_filter, f_serv_ref_list);
                CreateServiceList(&f_service_list);
            }

            status = OK;
            *srv_list = f_service_list.serv_list;
        }
        EPGE_EXIT_DBG((" ENGAPIDvbSimGetServiceListCache status = %d",status));

        return status;
    }

/* Destroy the cached service list */
STATUS
    ENGAPIDvbSimDestroyServiceListCache(_in_ DVB_SERVICE_FILTER *srv_filter)
    {
        STATUS              status          = ERROR     ;
        EPGE_ENTRY_DBG(("ENGAPIDvbSimDestroyServiceListCache"));
        if(srv_filter != NULL)
        {
            DestroyServiceList(&f_service_list);
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("NULL srv_filter address"));
        }
        EPGE_EXIT_DBG((" ENGAPIDvbSimDestroyServiceListCache status = %d",status));

        return status;
    }


/*
 * ENGAPIDvbSimGetServiceType: gets a service ref. If the service is in the BAT
 * service table then the service type is retreived from the BAT service table,
 * otherwise the fuction GetServiceTypeFromCore is called
 */
STATUS
    ENGAPIDvbSimGetServiceType(_in_ LOCATOR *serv_loc, _out_ SERVICE_TYPE *service_type)
    {
        STATUS              status              = ERROR         ;
        DVB_SERVICE_INFO    service_info        = {0}           ;

        EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceType"));

        if((serv_loc != NULL) && (service_type != NULL))
        {
            status = DVBSIM_getDVBServiceInfo(serv_loc, &service_info);
            if (status == OK)
            {
                *service_type = service_info.serv_type;
            }
            else
            {
                EPGE_DBG(("NOTICE:DVBSIM_getDVBServiceInfo Failed"));
            }
        }
        EPGE_EXIT_DBG((" ENGAPIDvbSimGetServiceType status = %d",status));

        return status;
    }


STATUS
    ENGAPIDvbSimGetServiceInfo(_in_ LOCATOR *serv_loc, _out_ DVB_SERVICE_INFO *service_info)
    {
        STATUS              status              = ERROR         ;
        EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceInfo"));

        if((serv_loc != NULL) && (service_info != NULL))
        {
            status = DVBSIM_getDVBServiceInfo(serv_loc, service_info);
        }
        EPGE_EXIT_DBG((" ENGAPIDvbSimGetServiceInfo status = %d",status));

        return status;
    }

#ifdef FEATURE_EPG_COLOURING
STATUS ENGAPIDvbSimGetServiceInfoExtn(_in_ LOCATOR *loc,
    _out_ DVB_SERVICE_INFO_EXTN *service_info_extn)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceInfoExtn"));

    if((loc != NULL) && (service_info_extn != NULL))
    {
        switch(loc->extra_info.cache_info.cache_type)
        {
        case LOCATOR_CACHE_TYPE_DVB_SI:
            status = SDBM_API_GetServiceInfoExtn(service_info_extn, loc->loc.srv_ref.service_id, SDBM_BATDB);
            break;
        case LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH:
        case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
            /* service_enabled status is made TRUE by default, as this data is
               not availble for other network services. */
            service_info_extn->service_id = loc->loc.srv_ref.service_id;
            service_info_extn->ca_desc_bits = 0;
            service_info_extn->service_enabled = TRUE;
            status = OK;
            break;
        default:
            break;
        }
    }

    EPGE_EXIT_DBG((" ENGAPIDvbSimGetServiceInfoExtn status = %d",status));

    return status;
}
#endif

STATUS ENGAPIDvbSimGetTimeshiftAvailableInfo(_in_ LOCATOR * serv_loc,
        _out_ BOOLEAN *timeshift_available)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("[STUB]ENGAPIDvbSimGetTimeshifAvailableInfo"));
    /* For Non-EVODB flow, parsing of this info from CAL -> SDBM is NOT
     * yet done. Hence hardcoding this info as always available. So that
     * timeshift operations will work on OTT services. In other words it will
     * behave as un-restricted OTT service.
     */
    if((serv_loc != NULL) && (timeshift_available != NULL))
    {
        *timeshift_available = TRUE;
        EPGE_DBG(("ENGAPIDvbSimGetTimeshiftAvailableInfo timeshift_available[0x%X]",
            *timeshift_available));
        status = OK;
    }

    EPGE_EXIT_DBG(("[STUB]ENGAPIDvbSimGetTimeshifAvailableInfo status = %d",status));
    return status;
}

/* Get the service name from the service locator */
STATUS
    ENGAPIDvbSimGetServiceName(_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_name, _in_out_ USHORT *size)
    {
        STATUS status = ERROR;
        UBYTE srv_title[MAX_DVB_TITLE + 1] = {0};
     EXTENDED_DVB_SERVICE_INFO ext_serv_info = {0} ;

        EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceName"));

        if((serv_loc != NULL) && (serv_name != NULL) && (size != NULL))
        {
            ext_serv_info.title = srv_title;
        ext_serv_info.title_length = MAX_DVB_TITLE;

            status = getDVBServiceExtendedInfo(serv_loc, &ext_serv_info);
            if(status == OK)
            {
                if(*size > ext_serv_info.title_length)
                {
                    *size = ext_serv_info.title_length;
                }

                APIStrnCpy(serv_name, ext_serv_info.title, *size);
            }
            else
            {
                EPGE_DBG(("NOTICE:getDVBServiceExtendedInfo Failed"));
            }
        }
        EPGE_EXIT_DBG((" ENGAPIDvbSimGetServiceName status = %d",status));

        return status;
    }

/* Get the service provider name from the service locator */
STATUS
    ENGAPIDvbSimGetServiceProviderName(_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_provider,
        _in_out_ USHORT *size)
    {
        STATUS status = ERROR;
        EXTENDED_DVB_SERVICE_INFO extd_dvb_svc_info = {0};

        EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceProviderName"));

        if((serv_loc != NULL) && (serv_provider != NULL) && (size != NULL))
        {
            extd_dvb_svc_info.provider = serv_provider;
            extd_dvb_svc_info.provider_length = (UBYTE) *size;

            status = SDBM_API_GetDVBServiceExtendedInfoByLocator(SDBMAdapter_GetHandle(),
                &extd_dvb_svc_info, serv_loc, SDBM_BATDB);
        }
        EPGE_EXIT_DBG((" ENGAPIDvbSimGetServiceProviderName status = %d",status));

        return status;
    }

/* Get the service descriptio name from the service locator */
STATUS
    ENGAPIDvbSimGetServiceDescription(_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_desc,
        _in_out_ USHORT *size)
    {
        STATUS status = ERROR;

        /* The current middleware is need to support this if required */

        return status;
    }

STATUS ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
        _in_ SOURCE_TYPE source_type, _in_ BOOLEAN find_nearest_serv, _out_ LOCATOR *serv_loc)
{
    STATUS status = ERROR;
    BOOLEAN ch_found = FALSE;
    NEAREST_DCA_SEARCH_INFO client_dca_search_enable_info = {0};
    SERVICE_CHANNEL_NUM nearest_chan_num = ILLEGAL_CHANNEL_NUMBER;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    SERVICE_CHANNEL_NUM actual_chan_num = 0;
#endif

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber"));

    if(serv_loc != NULL)
    {
        EPGE_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber chanNum[%d], find_nearest_serv = %u",
            chan_num, find_nearest_serv));

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        switch(source_type)
        {
            case SOURCE_TYPE_FAV:
                if (TRUE == FAVOURITES_IsChannelNumberBelongsToFavourite(chan_num))
                {
                    status = FAVOURITES_GetActualChannelNumber(chan_num,&actual_chan_num, find_nearest_serv, &ch_found);
                    EPGE_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber: chan[%d] actualChanNum[%d] status %d",
                        chan_num, actual_chan_num, status));
                    chan_num = actual_chan_num;
                    find_nearest_serv = FALSE;
                    if (status == OK)
                    {
                        status = DVBSIM_GetServiceLocatorFromActualChannelNumber(chan_num, serv_loc, find_nearest_serv);
                    }
                }
                else
                {
                    EPGE_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber: Invalid Fav channel Number"));
                }
                break;

            case SOURCE_TYPE_ALL:
                CLIENT_GetNearestDCASearchInfo(&client_dca_search_enable_info);
                EPGE_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber boundary_check[%d], "
                    "find_nearest_serv = %u",client_dca_search_enable_info.boundary_check, find_nearest_serv));

                if((find_nearest_serv == TRUE) && (client_dca_search_enable_info.boundary_check == FALSE))
                {
                    status = SERVICEQUERY_FindNearestChannelNumber(client_dca_search_enable_info.boundary_check, chan_num, &nearest_chan_num);
                    EPGE_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber: ALL: SERVICEQUERY_FindNearestChannelNumber: nearest_chan_num = %u",nearest_chan_num));
                    if(status == OK)
                    {
                        chan_num = nearest_chan_num ;
                    }
                    find_nearest_serv = FALSE;
                }
                if (TRUE == FAVOURITES_IsChannelNumberBelongsToFavourite(chan_num))
                {
                    FAVOURITES_GetActualChannelNumber(chan_num,&actual_chan_num, find_nearest_serv,&ch_found);
                    EPGE_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber: chan[%d] actualChanNum[%d]",
                        chan_num, actual_chan_num));
                    chan_num = actual_chan_num;
                    find_nearest_serv = FALSE;
                }
                status = DVBSIM_GetServiceLocatorFromActualChannelNumber(chan_num, serv_loc, find_nearest_serv);

                break;

            case SOURCE_TYPE_BROADCASTER:
                status = DVBSIM_GetServiceLocatorFromActualChannelNumber(chan_num, serv_loc, find_nearest_serv);
                break;

            default:
                EPGE_ERROR_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber: Invalid source type"));
        }
#else
        status = DVBSIM_GetServiceLocatorFromActualChannelNumber(chan_num, serv_loc, FALSE);
#endif
    }

    EPGE_DBG((" ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber"));
    return status;
}

STATUS
    ENGAPIDvbSimGetExtendedServiceInfo(_in_ LOCATOR *serv_loc,
        _out_ EXTENDED_DVB_SERVICE_INFO *ext_service_info)
    {
        STATUS              status              = ERROR         ;

        EPGE_ENTRY_DBG((" ENGAPIDvbSimGetExtendedServiceInfo "));
        if((serv_loc != NULL) && (ext_service_info != NULL))
        {
            status = getDVBServiceExtendedInfo(serv_loc, ext_service_info);
        }
        EPGE_EXIT_DBG((" ENGAPIDvbSimGetExtendedServiceInfo status = %d",status));
        return status;
    }

/* This function looks up the specified linkage type in the NIT
    or looks up the specified service in the BAT (based on table_type) and
    then parses the linkage descriptor. If one is present, and returns the
    contained service. */

STATUS
    ENGAPIDvbSimGetLinkageService(_in_  UBYTE       table_type,
                                  _in_  UBYTE       linkage_type,
                                  _out_ UBYTE*      buffer,
                                  _out_ USHORT*     length,
                                  _out_ LOCATOR*    service_locator)
    {
        USHORT      bouquet_id  = 0;
        USHORT      network_id  = 0;
        STATUS      status      = ERROR;
        UBYTE       desc_indx = 0;
        UBYTE       nit_linkage = 0;
        STORAGE_NOSIGNAL_DESC_DATA storage_nosignal_desc_data = {0};

        EPGE_ENTRY_DBG(("ENGAPIDvbSimGetLinkageService"));

        if(service_locator != NULL)
        {
            switch(table_type)
            {
                case TABLE_TYPE_BAT:

                    status = VIDEOGUARD_GetBouquetID(&bouquet_id);

                    if(status == OK)
                    {
                        status = APIGetReplacementServiceBATLinkage(bouquet_id,
                                                                linkage_type,
                                                                buffer,
                                                                length,
                                                                &(service_locator->loc.srv_ref));
            EPGE_DBG(("ENGAPIDvbSimGetLinkageService:TABLE_TYPE_BAT: APIGetReplacementServiceBATLinkage returns %u",status));
                    }
                    break;

                case TABLE_TYPE_NIT:
                    /* Is this linkage type defined per project? if 'yes' then retrieve desc data from local source
                       This particular descriptor data is stored in persistent memory as the data is not accessible
                       during No Signal state */
                    if ((OK == CLIENT_GetLinkageTypePerFeature(table_type,
                                  LINKAGE_DESC_DATA_NO_SIGNAL, &nit_linkage)) &&
                                  (nit_linkage == linkage_type))
                    {
                        /* Get no signal desc data from NVRAM */
                        status = STORAGE_API_GetNoSignalDescData(&storage_nosignal_desc_data);
                        EPGE_DBG(("ENGAPIDvbSimGetLinkageService: STORAGE_API_GetNoSignalDescData: status = [%d]",status));
                        if (OK == status)
                        {
                            /* Copy length */
                            *length = storage_nosignal_desc_data.desc_data_length;
                            /* copy descriptor data */
                            for(desc_indx=0; desc_indx < *length; desc_indx++)
                            {
                                buffer[desc_indx] = storage_nosignal_desc_data.desc_data[desc_indx];
                            }
                        }
                    }
                    else {
                        status = ENGAPIStorageGetNetworkId(&network_id);

                        if(status == OK)
                        {
                            status = APIGetNITLinkageDescriptor(network_id,
                                                                linkage_type,
                                                                buffer,
                                                                length,
                                                                &(service_locator->loc.srv_ref));
                              EPGE_DBG(("ENGAPIDvbSimGetLinkageService:TABLE_TYPE_NIT: APIGetNITLinkageDescriptor returns %u",status));
                        }
                    }
                    break;
            }
        }
        EPGE_EXIT_DBG((" ENGAPIDvbSimGetLinkageService status = %d",status));
        return status;
    }

STATUS ENGAPIDvbSimGetPrivateEPGInfoBits(_in_ LOCATOR *serv_locator,
    _in_ int descriptor_Tag, _out_ UBYTE *epg_info, _in_out_ USHORT *info_buffer_length)
{
    STATUS status = ERROR;
    DESC_INPUT_DATA desc_input = {0};
    TABLE_TYPE table_id = SDT;
    DVB_SERVICE_INFO service_info = {0};
    LOCATOR loc = {0};

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetPrivateEPGInfoBits"));

    if ((serv_locator != NULL) && (epg_info != NULL) && (info_buffer_length != NULL))
    {
#if ((defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST))
        status = SetEPGInfoBitsForOTTIPService(serv_locator, epg_info, info_buffer_length);
#endif /*(defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST)*/
        if (status == ERROR)
        {
            desc_input.type.service_ref = &(serv_locator->loc.srv_ref);
            desc_input.tag = (UBYTE)(serv_locator->loc_type);
            status = APIGetDescriptor(descriptor_Tag, table_id, (USHORT)PRIV_DESCRIPTOR,
                desc_input, epg_info, info_buffer_length);

            if ((OK != status) && (descriptor_Tag == RECORD_REPLAY_DESC) &&
                (TRUE == ONSIM_IsOtherNetworkServicesSupported()))
            {
                /*Read Service RecordReplayAccessInfo info from ONS*/
                loc=*serv_locator;
                loc.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;
                status = ENGAPIOnSimGetServiceInfo(&loc, &service_info);
                if(OK == status)
                {
                    *epg_info = service_info.record_replay_info;
                }
                EPGE_DBG(("ENGAPIDvbSimGetPrivateEPGInfoBits::ENGAPIOnSimGetServiceInfo ONS %d STATUS 0x%X", *epg_info, status));
            }
        }
    }
    EPGE_EXIT_DBG((" ENGAPIDvbSimGetPrivateEPGInfoBits status = %d",status));
    return status;
}

STATUS ENGAPIDvbSimGetStreamCompType(_in_ LOCATOR *serv_locator, _out_ UBYTE *stream_content,_out_ UBYTE *component_type)
{
    STATUS status = ERROR;
    DESC_INPUT_DATA desc_input = {0};
    TABLE_TYPE table_id = SDT;
    int descriptor_Tag = COMPONENT_DESCRIPTOR_TAG;
    UBYTE desc_info[MAX_NUM_DESCRIPTOR_INFO] = {0};
    USHORT info_buffer_length = MAX_NUM_DESCRIPTOR_INFO;

    if ((serv_locator != NULL))
    {
        desc_input.type.service_ref = &(serv_locator->loc.srv_ref);
        desc_input.tag = (UBYTE)(serv_locator->loc_type);
        status = APIGetDescriptor(descriptor_Tag, table_id, 0,desc_input, desc_info, &info_buffer_length);
        if(OK == status)
        {
            if(stream_content != NULL)
            {
                *stream_content = (desc_info[0]&(0x0F));
            }
            if(component_type != NULL)
            {
                *component_type= desc_info[1];
            }
        }
    }
    return status;
}

/*********************************************************************************************
*Function: ENGAPIDvbSimSendSIQueryRequest
*  Description: This function accepts the query request and gets the query tag from Core
*               after calling Core API APIRequestEventInfo(...). This tag is to be returned
*               to EPG for fetching the response.
*  Parameters:
*             _in_ SI_QUERY_REQUEST_FILTER : This provides the input as the query type
*                                            and the id for which the request is made.
*             _out_ SI_QUERY_RESPONSE* : This provides the output value containing the tag and
*                                       status associated with the query request.
*  Returns:   STATUS : returns the core status:
*                   STATUS_ASYNC : If the request will be served asynchronously
*                   DATA_NOT_AVAILABLE: if the data is not available.
*                   ERROR: for any other errors.
***********************************************************************************************/
STATUS ENGAPIDvbSimSendSIQueryRequest( _in_ OFFER_SI_QUERY_REQUEST_FILTER *request_filter, _out_ SI_QUERY_RESPONSE* query_resp)
{
    STATUS          status          = ERROR;
    EVENT_INFO_REQ  event_info_req  = {0};
    TAG             tag             = NULL;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimSendSIQueryRequest"));

    EPGE_DBG(("ENGAPIDvbSimSendSIQueryRequest: Requestfiltertype=%d",request_filter->request_filter_type));

    if(request_filter->request_filter_type == SI_QUERY_TYPE_OFFER)
    {
        event_info_req.req_type = REQ_MULTIOFFER_EXT_INFO;
        event_info_req.event_info_req_query.multioffer_ext_info_req.offer_id = request_filter->offer_id;
    }
    else
    {
        EPGE_DBG(("Invalid Request Filter Type"));
    }

    status = APIRequestEventInfo(&tag, &event_info_req , NULL);
    if(status != ERROR && status != DATA_NOT_AVAILABLE)
    {
        query_resp->resp_status = status;
        query_resp->resp_tag = (ULONG)tag;
        EPGE_DBG(("query_resp->resp_ tag=%d ",query_resp->resp_tag));

        status = OK;
    }
    else
    {
        EPGE_DBG(("Data is not available"));
    }

    EPGE_EXIT_DBG(("ENGAPIDvbSimSendSIQueryRequest status=%d",status));
    return status;
}

/*****************************************************************************************
* Function : ENGAPIDvbSimGetSIQueryResponse
* Description : This function fetches the response for the query request made by EPG.
*               Core API APIRequestEventInfo(...) is used to fetch the response.
* Parameters:
*           _in_ ULONG tag: This is the tag value which was issued when the request was
*                           successfully made.
*           _out_ EVENT_INFO_RES* : This is the response structure filled by Core with the
*                                   respective value obtained from the private tables.
* Returns: STATUS:
*                   STATUS_SYNC : If the request will be served synchronously
*                   DATA_NOT_AVAILABLE: if the data is not available.
*                   ERROR: for any other errors.
*******************************************************************************************/
STATUS ENGAPIDvbSimGetSIQueryResponse(_in_ ULONG tag, _out_ EVENT_INFO_RES* event_info_res)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetSIQueryResponse  tag=%d",tag));

    status = APIRequestEventInfo((TAG)&tag, NULL , event_info_res);

    EPGE_EXIT_DBG(("ENGAPIDvbSimGetSIQueryResponse  status=%d, extended_info = %s",status,event_info_res->event_info_res_data.multioffer_ext_info_res.offer_ext_info));

    return status;
}

STATUS
    ENGAPIDvbSimCancelSiQuery(_in_ SI_QUERY_TYPE siquery_type, _in_ ULONG tag)
    {
        STATUS status = ERROR   ;
        UBYTE  flag   = 0       ;

        /* Tag zero means cancel all the  request  */
        if(0 == tag)
        {
            flag = 1;
        }

        status = APICancelEventRequest((ULONG)flag, (TAG)tag);

        return status;
    }

/* API to find out Change regarding the Update */
 void  ENGAPIDvbSimGetUpdateStatus( _in_ SI_UPDATE_INDEX mode ,_out_ BOOLEAN *update_status )
{

     EPGE_ENTRY_DBG(("ENGAPIDvbSimGetUpdateStatus"));
    if ( update_status != NULL)
     {
        switch( mode )
        {
            case SI_UPDATE_BAT_SERVICE_LIST :
            case SI_UPDATE_BROADCASTER_SERVICE_LIST:
                *update_status = f_is_broadcaster_list_changed;
                break;
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
            case SI_UPDATE_NIT_VER_CHG_FOR_MFN:
                *update_status = ONSIM_IsNitVerChangedForMFN();
                break;
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
            default :
                EPGE_DBG(("WRONG parameter for the fuction "));
                break;
        }
        EPGE_DBG(("ENGAPIDvbSimGetUpdateStatus  update_status %d",*update_status));
     }

    EPGE_EXIT_DBG(("ENGAPIDvbSimGetUpdateStatus"));
}


 /* API to reset the  Change regarding the Update */
 void ENGAPIDvbSimResetUpdateStatus( _in_ SI_UPDATE_INDEX mode)
{
    EPGE_ENTRY_DBG(("ENGAPIDvbSimResetUpdateStatus"));
     switch( mode )
    {
        case SI_UPDATE_BAT_SERVICE_LIST :          /*NoBreak - Fall Through*/
        case SI_UPDATE_BROADCASTER_SERVICE_LIST :
            f_is_broadcaster_list_changed = FALSE ;
            break;

        default :
            EPGE_DBG(("WRONG parameter for the fuction "));
            break;
    }

    EPGE_DBG((" ENGAPIDvbSimResetUpdateStatus  f_is_broadcaster_list_changed %d", f_is_broadcaster_list_changed));
    EPGE_EXIT_DBG(("ENGAPIDvbSimResetUpdateStatus"));

}

STATUS ENGAPIDvbSimGetFirstBroadcasterNetworkService(_out_ LOCATOR *serv_loc, _in_ SERVICE_TYPE svc_type)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetFirstBroadcasterNetworkService"));

    if (NULL != serv_loc)
    {
        if ((CLIENT_IsBATServicesSubsetOfOtherNetwork() == TRUE) && (CLIENT_IsDynamicUpdationOfHomeTSRefEnabled() == TRUE))
        {
            status = ONSIM_GetFirstBroadcasterNetworkService(serv_loc, svc_type);
        }
        else
        {
            status = SDBM_API_GetFirstBroadcasterNetworkService(
                        SDBMAdapter_GetHandle(), serv_loc, svc_type, SDBM_BATDB);
        }
    }

    EPGE_DBG((" ENGAPIDvbSimGetFirstBroadcasterNetworkService status %d",status));
    EPGE_EXIT_DBG(("ENGAPIDvbSimGetFirstBroadcasterNetworkService"));

    return status;
}

STATUS ENGAPIDvbSimGetBroadcasterNetworkService(_out_ LOCATOR *serv_loc, _in_ SERVICE_TYPE svc_type ,
    _in_ SITableID table_id, _in_ USHORT service_index)
{
    STATUS status = ERROR;
    USHORT map_table_id = INVALID_TABLE_TYPE;
    USHORT card_bouquet_id = 0;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetFirstBroadcasterNetworkService"));

    if (NULL != serv_loc)
    {
        serv_loc->loc_type = LOCATOR_TYPE_DVB_SERVICE;
        map_table_id = MapAppTableId(table_id);

        if(map_table_id != INVALID_TABLE_TYPE)
        {
            VIDEOGUARD_GetBouquetID(&card_bouquet_id);
            status = GetServiceRefFromCore(svc_type,service_index,serv_loc,
                (TABLE_TYPE)map_table_id, card_bouquet_id);
        }
    }
    else
    {
        EPGE_DBG((" ENGAPIDvbSimGetFirstBroadcasterNetworkService[ NULL POINTER PASSED ]"));
    }

    EPGE_DBG((" ENGAPIDvbSimGetFirstBroadcasterNetworkService status %d", status));
    EPGE_EXIT_DBG(("ENGAPIDvbSimGetFirstBroadcasterNetworkService"));

    return status;
}

ULONG ENGAPIDvbSimGetMaxServiceGenreListSize(void)
{
    return BYTES_SERVICE_GENRE_LEN;
}

BOOLEAN ENGAPIDvbSimIsBroadcasterNetworkService(_in_ USHORT nw_id)
{
    BOOLEAN is_brodcaster_nw_srv = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimIsBroadcasterNetworkService"));

    is_brodcaster_nw_srv = IsBroadcasterNetworkService(nw_id);

    EPGE_DBG((" ENGAPIDvbSimIsBroadcasterNetworkService is_brodcaster_nw_srv %d", is_brodcaster_nw_srv));
    EPGE_EXIT_DBG(("ENGAPIDvbSimIsBroadcasterNetworkService"));
    return is_brodcaster_nw_srv;
}

/* For getting default SI language */
STATUS ENGAPIDvbSimGetDefaultSiLanguagePref(_out_ ISO639* arg_default_si_lang)
{
    STATUS status = ERROR;
    status = CLIENT_GetDefaultSiLanguagePref(arg_default_si_lang);
    return status;
}

STATUS ENGAPIDvbSimSetSiLanguagePref(_in_ ISO639  default_si_lang)
{
    STATUS status = ERROR;
    status = APISetSiLang(default_si_lang);
    return status;
}

/* For getting last time offset recieved in TOT */
STATUS ENGAPIDvbSimGetTimeOffset(_out_ LONG* offset)
{
    STATUS status = ERROR;
    if ((offset != NULL) && (f_last_tot_offset != INVALID_TOT_OFFSET))
    {
        *offset = f_last_tot_offset;
        status = OK;
    }
    return status;
}

/* Notification Handler for TDT Updates */
void ENGAPIDvbSimRegisterTOTUpdateHandler(_in_ TOTUpdateClBk clbkFunc)
{
    NotifyTOTUpdateHandler = clbkFunc;
    EPGE_DBG(("ENGAPIDvbSimRegisterTOTUpdateHandler : Notification"));
}

void ENGAPIDvbSimRegisterTMSTOTUpdateHandler(_in_ TOTUpdateClBk clbkFunc)
{
    NotifyTMSTOTUpdateHandler = clbkFunc;
    EPGE_DBG((" ENGAPIDvbSimRegisterTMSTOTUpdateHandler : Notification"));
}

void ENGAPIDvbSimRegisterTMSTDTUpdateHandler(_in_ TDTUpdateClBk clbkFunc)
{
    NotifyTMSTDTUpdateHandler = clbkFunc;
    EPGE_DBG((" ENGAPIDvbSimRegisterTMSTDTUpdateHandler : Notification"));
}


STATUS ENGAPIDvbSimGetServiceListUpdateStatus(_out_ SERVICE_LIST_UPDATE_INFO *srv_list_update, _in_ ULONG source)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceListUpdateStatus"));

    if ((SOURCE_HOME_NETWORK == source) && (srv_list_update != NULL))
    {
        if (TRUE == IsAllBATAcquired())
        {
            srv_list_update->srv_list_source = SOURCE_HOME_NETWORK;
            srv_list_update->srv_list_status = STATUS_SUCCESS;
            GetTableIdMask(&srv_list_update->table_id_mask);
        }
        else if (TRUE == IsAllBATTimedOut())
        {
            srv_list_update->srv_list_source = SOURCE_HOME_NETWORK;
            srv_list_update->srv_list_status = STATUS_TIME_OUT;
            GetTableIdMask(&srv_list_update->table_id_mask);
        }
        status = OK;

        EPGE_DBG(("ENGAPIDvbSimGetServiceListUpdateStatus source[%d]"
            "service list status[%d] and table id mask[%d]",
            srv_list_update->srv_list_source,
            srv_list_update->srv_list_status,
            srv_list_update->table_id_mask));
    }

    EPGE_EXIT_DBG(("ENGAPIDvbSimGetServiceListUpdateStatus"));
    return status;
}


USHORT ENGAPIDvbSimGetNumberOfServices(_in_ FRONTEND_TYPE front_end_type)
{
    STATUS status = ERROR;
    USHORT num_services = 0;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetNumberOfServices"));

    status = SDBM_API_GetNumServices(front_end_type, &num_services);

    EPGE_DBG(("ENGAPIDvbSimGetServiceListUpdateStatus"
        "SDBM_API_GetNumServices status[%d] num_services[%d]",
        status, num_services));

    EPGE_EXIT_DBG(("ENGAPIDvbSimGetNumberOfServices"));
    return num_services;
}

STATUS ENGAPIDvbSimGetAlternateServRef(_in_ LOCATOR *serv_loc,
                    _in_ SERVICE_DELIVERY_TYPE del_type, _out_ LOCATOR *alternate_serv_loc)
{
    STATUS status = ERROR;
    EPG_SERVICE_INFO serv_info = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetAlternateServRef"));

    if ((del_type == SERVICE_DELIVERY_TYPE_SAT)
        || (del_type == SERVICE_DELIVERY_TYPE_IP))
    {
        if (OK == ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(serv_loc, &serv_info))
        {
            if ((serv_info.hybrid_serv_info.delivery_type_mask == HYBRID_SERVICE)
                && (serv_info.hybrid_serv_info.delivery_type == del_type))
            {
                DVBSIM_GetServiceLocatorAtIndex(serv_info.hybrid_serv_info.alternate_index,
                alternate_serv_loc);
                status = OK;
            }
        }
    }
    EPGE_DBG(("ENGAPIDvbSimGetAlternateServRef:status =%d",status));
    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetAlternateServRef"));

    return status;
}

/*******************Internal Functions To AppEngine*******************/

/* Function to initialize unitialized global variables */
void
    DVBSIM_InitGlobals(void)
{
}

void
    DVBSIM_Init(void)
    {
        NIT_PASSPHRASE  nit_signature_info[MAX_NUM_NIT_PASSPHRASES]= {{0}};
        USHORT  num_of_nit_signature    = MAX_NUM_NIT_PASSPHRASES;

        ULONG num_eit_sch_servie = CLIENT_NumServicesWithEitSch();
        EPGE_ENTRY_DBG((" DVBSIM_Init "));
        if(CLIENT_IsWaitForFastLoadCompleteOnBootUp() == TRUE)
        {
            f_is_wait_for_fast_load_complete = TRUE;
        }

        APIInitSdtMode(BAT);
        APIInitEitServices(num_eit_sch_servie, &f_num_eit_sch_days);
        ENGAPIDvbSimRegisterSIChangeHandler(NULL);

        if ( CLIENT_IsSignedNITEnable ( ) == TRUE )
        {
            EPGE_DBG(("CLIENT_SIGNED_NIT_ENABLE=>Enable"));

            /* browse the client specific nit signature and register that signature with core */
            if (CLIENT_GetNITSignatureInfo(&num_of_nit_signature, nit_signature_info)!= ERROR)
            {
                EPGE_DBG(("Signature[%s]",nit_signature_info[0].passphrase));
                APIRegisterNITPassphrase (num_of_nit_signature,nit_signature_info);
            }
        }

        if (CLIENT_DCSSLNBReprogramScanRequired() == TRUE)
        {
            f_notify_si_after_DCSS_LNB_reprogram_scan = TRUE;
        }
        EPGE_EXIT_DBG((" DVBSIM_Init "));
    }

void
    DVBSIM_LockNewTableProcessing(void)
    {
        f_process_new_table = FALSE;
        SDBM_API_EnableNewTableProcessing(FALSE);
    }

void
    DVBSIM_UnlockNewTableProcessing(void)
    {
        f_process_new_table = TRUE;
        SDBM_API_EnableNewTableProcessing(TRUE);
    }

void DVBSIM_EnableBouquet(void)
{
    USHORT bouquet_id  = 0;

    VIDEOGUARD_GetBouquetID(&bouquet_id);
    /*Here second param is FALSE because bouquet_id
    is not required to store in the global variable
    f_active_bouquet_ids (in videoguard module) */
    VIDEOGUARD_EnableBouquet(bouquet_id, FALSE);
}

static BOOLEAN IsWaitForFastLoadComplete(void)
{
    return f_is_wait_for_fast_load_complete;
}

static void ProcessFastLoadComplete(_in_ void *payload)
{
    if(IsWaitForFastLoadComplete() == TRUE)
    {
        if ((CLIENT_GetTableMaskForServiceListUpdation() ==
                        (SI_EVENT_MASK_NIT |SI_EVENT_MASK_BAT )) &&
                        (f_si_table_load_status[SI_TABLE_INDEX_BAT]) &&
                        (f_si_table_load_status[SI_TABLE_INDEX_NIT]))
        {
            NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_SUCCESS,
                NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK);
        }
        else if ((CLIENT_GetTableMaskForServiceListUpdation() == SI_EVENT_MASK_NIT) &&
                    (f_si_table_load_status[SI_TABLE_INDEX_NIT]))
        {
            NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_SUCCESS,
                NIT_TABLE_ID_MASK);
        }
    }
    f_is_wait_for_fast_load_complete = FALSE;

    /* Notify via TMS clients about EIT FAST LOAD complete */
    NotifyEventListUpdate();
}

/* SI Data Base main event handler */
STATUS DVBSIM_Handler(_in_ ULONG event, _in_ void *payload)
{
    SITableID table_id = UNDEF_TABLE_ID;
    LOCATOR serv_loc = {0};
    EIT_SCHED_DAYS num_sch_days = DAYS_0_3;
    BOOLEAN new_si_notify = FALSE;
    PL_OOB_GRID_WINDOW *grid_req_status = NULL;
    BOOLEAN unauthorize_si_notify = FALSE;
#ifdef EPGENGINE_CONFIG_STATISTIC_ENGINE	
	UBYTE dummy_payload = 0;
#endif

    serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;

    EPGE_ENTRY_DBG((" DVBSIM_Handler "));

    if(ProcessSITable(event))
    {
#ifdef FEATURE_SARFT_SUPPORT
        NetworkSearch_Handler(event, payload); /* Need to notify EPG before DVBSIM handles */
#endif
        switch (event)
        {
        case EV_NEW_EIT_PF_SUB_TABLE:
            EPGE_DBG((" DVBSIM_Handler Got EV_NEW_EIT_PF_SUB_TABLE "));
            ProcessNewEITPF(payload, &serv_loc, &new_si_notify);
            table_id = EIT_PF_TABLE_ID;
            break;

        case AP_EV_SDBM_EITREF_UPDATED:
            EPGE_DBG(("DVBSIM_Handler: EV_SDBM_EITREF_UPDATED"));
            ProcessNewEITREF(payload,  &serv_loc, &new_si_notify);
            table_id = EIT_REF_TABLE_ID;
            break;

        case AP_EV_SDBM_EITSCH_UPDATED:
            EPGE_DBG(("DVBSIM_Handler: EV_SDBM_EITSCH_UPDATED"));
            ProcessNewEITSCH(payload,  &serv_loc, &new_si_notify, &num_sch_days);
            table_id = EIT_SCH_TABLE_ID;
            break;

        case EV_EIT_FAST_LOAD_COMPLETED:
            EPGE_DBG(("DVBSIM_Handler: EV_EIT_FAST_LOAD_COMPLETED"));
            ProcessFastLoadComplete(payload);
            break;

        case AP_EV_SDBM_BAT_UPDATE_AVAILABLE:
            EPGE_DBG(("DVBSIM_Handler: EV_SDBM_BAT_UPDATE_AVAILABLE"));
            ProcessNewBAT(payload,  &serv_loc, &new_si_notify);
            table_id = BAT_TABLE_ID;
            EPGE_DBG(("DVBSIM_Handler: EV_SDBM_BAT_UPDATE_AVAILABLE"
                "new_si_notify[%d]",new_si_notify));
            break;

        case AP_EV_SDBM_SERVICE_LOGO_UPDATE_AVAILABLE:
            ProcessNewServiceLogo();
            break;

        case AP_EV_SDBM_SVC_LIST_STATUS:
            EPGE_DBG(("DVBSIM_Handler: EV_SDBM_SVC_LIST_STATUS"));
            ProcessServiceList(payload,  &serv_loc);
            break;

        case AP_EV_SDBM_BAT_UPDATED:
            EPGE_DBG(("DVBSIM_Handler: AP_EV_SDBM_BAT_UPDATED"
                "new_si_notify[%d]",new_si_notify));
            break;

        case AP_EV_SDBM_NIT_UPDATED:
            EPGE_DBG(("DVBSIM_Handler: EV_SDBM_NEW_NIT_SUB_TABLE"));
            ProcessNewNIT(payload,  &serv_loc, &new_si_notify);
            table_id = NIT_TABLE_ID;
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
           CASERVICEMAPPING_HandleNewNIT();
#endif
            TRANSPORTSTREAM_HandleNewNIT();
            STORAGE_HandleNewNit();
#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
            if ((TRUE == new_si_notify) && (TRUE == ((PL_APP_NEW_NIT_SUB_TABLE *)payload)->notify))
            {
                OWR_HandleUpdate(OWR_UPDATE_TYPE_NIT);
            }
#endif /* FEATURE_ONEWAY_RECOMMENDATIONS */
#ifdef ENABLE_FP_MONITORING
            /* Notify FP monitor that NIT has been received */
            FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, NULL);
#endif /* ENABLE_FP_MONITORING */

            break;

        case AP_EV_SDBM_SDT_UPDATE_AVAILABLE:/* No Break:Fall through*/
            EPGE_DBG(("DVBSIM_Handler: EV_SDBM_SDT_UPDATE_AVAILABLE"));
            ProcessNewSDT(payload,  &serv_loc, &new_si_notify);
            table_id = SDT_TABLE_ID;
            EPGE_DBG(("DVBSIM_Handler: EV_SDBM_SDT_UPDATE_AVAILABLE"
                "new_si_notify[%d]", new_si_notify));
            break;

        case AP_EV_SDBM_SDT_UPDATED:
            EPGE_DBG(("DVBSIM_Handler: AP_EV_SDBM_SDT_UPDATED new_si_notify[%d]",new_si_notify));
            break;

        case AP_EV_SDBM_ALL_SDT_COLLECTION_STATUS:
            EPGE_DBG(("DVBSIM_Handler: AP_EV_SDBM_ALL_SDT_COLLECTION_STATUS"));
#ifdef EPGENGINE_CONFIG_STATISTIC_ENGINE		
            SEFEEDERAPI_LogAllSDTAcquired(&dummy_payload);
#endif
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
           CASERVICEMAPPING_HandleAllSDTAquistion();
#endif
            ProcessAllSDT(payload);
            break;

        case AP_EV_SDBM_FAV_UPDATED:
            EPGE_DBG(("DVBSIM_Handler: AP_EV_SDBM_FAV_UPDATED"
                "new_si_notify[%d]",new_si_notify));
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            FAVOURITES_Rollback ();
#endif
            NotifyServiceListUpdate(SOURCE_FAVOURITE, STATUS_SUCCESS, 0);
            break;

        case AP_EV_SDBM_SKIP_CH_UPDATED:
            EPGE_DBG(("DVBSIM_Handler: AP_EV_SDBM_SKIP_CH_UPDATED"
                "new_si_notify[%d]",new_si_notify));
            NotifyServiceListUpdate(SOURCE_SKIP_SERVICE_LIST, STATUS_UPDATE, NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK);
            break;

        case AP_EV_SDBM_ONS_UPDATED:
            EPGE_DBG(("DVBSIM_Handler: AP_EV_SDBM_ONS_UPDATED"
                "new_si_notify[%d] ",new_si_notify));

            NotifyServiceListUpdate(SOURCE_OTHER_NETWORK, STATUS_SUCCESS, 0);
            break;

        /* Following case EV_EVENT_REQ_STATUS is added for the asynchronous
           SI Query Request handling */
        case EV_EVENT_REQ_STATUS:
            ProcessEventReq(payload);
            break;

        case EV_OOB_GRID_RESP:
            grid_req_status = (PL_OOB_GRID_WINDOW*)payload;
            if ((NotifySIQueryHandler != NULL) &&
                (DVBEIM_IsValidGRIDQueryRequest(grid_req_status->req_id) ==
                TRUE))
            {
                /* Notify to EPG only when the response is for registered Request. */
                EPGE_DBG(("EV_OOB_GRID_RESP temp_tag=%d",(ULONG)(grid_req_status->req_id)));
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
                /* If currently tuned serive is part of SI grid request query and EIT-PF
                   is available for current service then notify OK to EPG.*/
                if ((NOT_OK == grid_req_status->error_code) &&
                    ((TRUE == DVBEIM_IsPFToScheduleMergeRequired(grid_req_status->req_id))))
                {
                    /*  Set status as OK and PF merge is handled in ENGAPIDvbEimCreateGridSiDataListCache */
                    grid_req_status->error_code = OK;
                }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
                NotifySIQueryHandler((ULONG)(grid_req_status->req_id), (USHORT)grid_req_status->error_code);
            }
            else if(NotifySIQueryHandler == NULL)
            {
                EPGE_ERROR_DBG(("EV_OOB_GRID_RESP::No Listener is registered"));
            }
            else
            {
                EPGE_ERROR_DBG(("EV_OOB_GRID_RESP::Request for request_tag %d is already cancelled. So no need to notify to EPG.", grid_req_status->req_id));
            }
            break;

        case EV_NEW_TOT_SUB_TABLE:
            EPGE_DBG(("DVBSIM_Handler: EV_NEW_TOT_TABLE"));
            ProcessNewTOT(payload, &new_si_notify);
            table_id = TOT_TABLE_ID;
            break;

#ifdef FEATURE_USER_PRIVATE_DATA_SUPPORT
        case EV_NEW_PDT_SUB_TABLE:
            EPGE_DBG(("DVBSIM_Handler : EV_NEW_PDT_SUB_TABLE"));
            ProcessNewPDT(payload, (USHORT*)&table_id, &serv_loc, &new_si_notify);
            break;
#endif /* FEATURE_USER_PRIVATE_DATA_SUPPORT */

        case EV_NEW_TDT_SUB_TABLE:
            ProcessNewTDT(payload, &new_si_notify);
            table_id = TDT_TABLE_ID;
            break;

        case AP_EV_DB_NIT_SUB_TABLE_SIGN_FAILED:/* No Break:Fall through*/
        case AP_EV_SDBM_NIT_SUB_TABLE_SIGN_FAILED:
            ProcessNITSignFailed(payload,  &serv_loc, &unauthorize_si_notify);
             table_id = NIT_TABLE_ID;
            break;

        case EV_TSBUFFER_LOW_THRESHOLD_REACHED:
        case EV_TSBUFFER_HIGH_THRESHOLD_REACHED:
            TRANSPORTSTREAM_BufferThresholdHandler(event, payload);
            break;

        case EV_SUB_TABLE_TIMED_OUT:
            EPGE_DBG(("DVBSIM_Handler: EV_SUB_TABLE_TIMED_OUT"));
            ProcessSubTableTimeOut(payload);
            break;

        case EV_TIME_RETRIEVED:
            EPGE_DBG(("DVBSIM_Handler: EV_TIME_ RETRIEVED"));
            ProcessTimeRetrieved(payload);
            break;

#ifdef  ENGINE_AIT_SUPPORT_ENABLED
        case EV_AIT_STATUS:
        case EV_NEW_AIT_SUB_TABLE :
             AITHANDLER_NotificationHandler(event,payload);
             break;
#endif

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
        case EV_IPC_TIME_SET:
#ifdef FEATURE_AUTO_STANDBY
             ENGAPIAutoStandbyInit();
#endif /* FEATURE_AUTO_STANDBY */
             break;
#endif /* FEATURE_MEDIA_GATEWAY_CLIENT */

        default:
            break;
    }

    if(NotifySITableChangeHandler != NULL && new_si_notify == TRUE)
    {
        NotifySITableChangeHandler((USHORT)table_id, &serv_loc, (USHORT)num_sch_days);
        EPGE_DBG((" NOTIFY SI TABLE : TABLE ID = %d ",table_id));
    }
    else if(NotifyUnAuthorizeSITableHandler != NULL && unauthorize_si_notify == TRUE)
    {
        EPGE_DBG((" NOTIFY UNAUTHORIZE SI TABLE : TABLE ID = %d ",table_id));
        NotifyUnAuthorizeSITableHandler((USHORT)table_id, &serv_loc);
    }

    EPGE_EXIT_DBG((" DVBSIM_Handler "));

    }
    return (STATUS_CONTINUE);
}

/* Converts the service ref to pseudo channel number */
STATUS
    DVBSIM_GetPseudoChannelNumber(_in_ LOCATOR *serv_loc, _out_ SERVICE_CHANNEL_NUM *pseudo_ch)
    {
        STATUS              status              = ERROR         ;
        DVB_SERVICE_INFO    service_info        = {0}           ;

        EPGE_ENTRY_DBG((" DVBSIM_GetPseudoChannelNumber "));
        if((serv_loc != NULL) && (pseudo_ch != NULL))
        {
            status = DVBSIM_getDVBServiceInfo(serv_loc, &service_info);
            if (status == OK)
            {
                *pseudo_ch = service_info.pseudo_ch;
            }
        }
        EPGE_EXIT_DBG((" DVBSIM_GetPseudoChannelNumber "));
        return status;
    }


STATUS
    DVBSIM_GetReplacementServiceBATLinkage(_in_ UBYTE linkageType, _out_ UBYTE* buffer,
        _out_ USHORT* length, _out_ SERVICE_REF* service_ref)
    {
        USHORT bouquet_id   =   0;
        STATUS status       =   ERROR;

        EPGE_ENTRY_DBG((" DVBSIM_GetReplacementServiceBATLinkage "));
        status = VIDEOGUARD_GetBouquetID(&bouquet_id);
        if(status == OK)
        {
            status = APIGetReplacementServiceBATLinkage(bouquet_id, linkageType,
                                                        buffer, length, service_ref);
            EPGE_DBG(("DVBSIM_GetReplacementServiceBATLinkage: APIGetReplacementServiceBATLinkage returns %u",status));
        }
        EPGE_EXIT_DBG((" DVBSIM_GetReplacementServiceBATLinkage "));
        return status;
    }

ULONG
    DVBSIM_ServTypeMaskFromServType(_in_ SERVICE_TYPE service_type)
    {
        return SDBM_API_ServTypeMaskFromServType(service_type);
    }

BOOLEAN
    DVBSIM_ProcessServiceCAType(_in_ ULONG ca_type_mask, _in_ UBYTE free_ca_mode)
    {
        return SDBM_API_ProcessServiceCAType(ca_type_mask, free_ca_mode);
    }

XSTATUS
    DVBSIM_DisableEITPFScheduleInfo(LOCATOR *loc)
    {
        STATUS status = ERROR;
        EPGE_ENTRY_DBG((" DVBSIM_DisableEITPFScheduleInfo "));
        if(loc != NULL)
        {
            status = APIDisableEitService(&(loc->loc.srv_ref), EIT_PF);
        }
        EPGE_EXIT_DBG((" DVBSIM_DisableEITPFScheduleInfo "));
        return status;
    }

XSTATUS
    DVBSIM_EnableEITPFScheduleInfo(LOCATOR *loc)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG((" DVBSIM_EnableEITPFScheduleInfo "));

        if (loc != NULL)
        {
            if (IsScheduleForEITAllowed(&(loc->loc.srv_ref)) == TRUE)
            {
                status = APIEnableEitService(&(loc->loc.srv_ref), EIT_PF);
            }
        }
        EPGE_EXIT_DBG((" DVBSIM_EnableEITPFScheduleInfo "));
        return status;
    }

/*  All EIT Schedule data to be loaded from the satellite. */
STATUS DVBSIM_EnableAllScheduleInfo(void)

{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" DVBSIM_EnableAllScheduleInfo "));

    status = SDBM_API_EnableAllEITScheduleInfo (SDBMAdapter_GetHandle(),
        SDBM_BATDB) ;

    EPGE_DBG(("DVBSIM_EnableAllScheduleInfo: Return status = %u",status));
    EPGE_EXIT_DBG((" DVBSIM_EnableAllScheduleInfo "));

    return status;
}

STATUS DVBSIM_DisableAllEITScheduleInfo(void)
{
    STATUS status = OK ;
    LOCATOR current_loc = {0};

    EPGE_ENTRY_DBG((" DVBSIM_DisableAllEITScheduleInfo "));

    status = SDBM_API_DisableAllEITScheduleInfo(SDBMAdapter_GetHandle(), SDBM_BATDB);

    status = STREAMSTATE_GetCurrentLiveLocator(&current_loc);
    if (status == OK)
    {
        DVBSIM_DisableEITPFScheduleInfo(&current_loc);
    }

    EPGE_EXIT_DBG((" DVBSIM_DisableAllEITScheduleInfo "));

    return status;
}
#ifdef FEATURE_EPG_COLOURING
STATUS DVBSIM_UpdateRegionDataBlock(_in_ UBYTE *region_data_block)
{
    return SDBM_API_UpdateRegionDataBlock(region_data_block);
}

STATUS DVBSIM_GetRegionDataBuffer(_out_ UBYTE *region_data_block)
{
    return SDBM_API_GetRegionDataBuffer (region_data_block);
}

STATUS DVBSIM_UpateServiceEnabledData(void)
{
    return SDBM_API_UpdateServiceEnabledData (SDBM_BATDB);
}
#endif /* FEATURE_EPG_COLOURING */

#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
STATUS DVBSIM_UpdateSkipChannelRegionBlock(_in_ UBYTE *region_data_block,BOOLEAN is_check_for_updation_required)
{
    return SDBM_API_UpdateSkipChannelRegionBlock(region_data_block, is_check_for_updation_required);
}
#endif

STATUS DVBSIM_DisableEITScheduleAndPFInfo(_in_ UBYTE delivery_tag)
{
    STATUS status = ERROR;
    LOCATOR current_loc = {0};
#ifdef FEATURE_HYBRID_SERVICE_LIST
    EPG_SERVICE_INFO epg_serv_info = {{0}};
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

    EPGE_ENTRY_DBG((" DVBSIM_DisableEITScheduleAndPFInfo : delivery_tag[%d]", delivery_tag));
    status = SDBM_API_DisableEITScheduleInfo(delivery_tag,SDBM_BATDB);

    status = STREAMSTATE_GetCurrentLiveLocator(&current_loc);
    if (status == OK)
    {
#ifdef FEATURE_HYBRID_SERVICE_LIST
        ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&current_loc,&epg_serv_info);
        if (delivery_tag == GetDeliveryTag(epg_serv_info.hybrid_serv_info.delivery_type))
#endif /*FEATURE_HYBRID_SERVICE_LIST*/
        {
            DVBSIM_DisableEITPFScheduleInfo(&current_loc);
        }
    }

    EPGE_EXIT_DBG((" DVBSIM_DisableEITScheduleAndPFInfo "));
    return status;
}

#ifdef FEATURE_HYBRID_SERVICE_LIST

/*Method returns the start index and end_index of IP logical BAT table(BAT service data array)
if FEATURE_HYBRID_SERVICE_LIST is defined. And also it returns STATUS error when start &
end index values are same i.e. when the IP logical BAT table doesn't contain any IP services.*/
STATUS DVBSIM_GetStartAndEndIndex(_in_out_ USHORT *start_index,
    _in_out_ USHORT *end_index)
{
    STATUS status = OK;

    if ((start_index != NULL) && (end_index != NULL))
    {
        status = SDBM_API_GetStartAndEndIndex(start_index, end_index);
    }
    else
    {
        EPGE_ERROR_DBG(("DVBSIM_GetStartAndEndIndex: one of the in out param is NULL"));
    }

    return status;
}

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

/*
 * DVBSIM_CheckIfPseudoChIsInTable: gets a pseudo channel, & updates a boolean
 * value indicating whether or not the pseudo channel is in the table.
 * If requested, will give the index (in the Broadcaster service data array)
 * of the channel.
 */
STATUS
    DVBSIM_CheckIfPseudoChIsInTable(_in_ USHORT pseudo_ch,
    _out_ BOOLEAN *ch_found, _out_ USHORT *bat_index, _in_ BOOLEAN find_nearest_serv)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" DVBSIM_CheckIfPseudoChIsInTable "));
    EPGE_DBG((" DVBSIM_CheckIfPseudoChIsInTable : pseudo_ch = %u, find_nearest_serv = %u",pseudo_ch, find_nearest_serv));

    status = SDBM_API_CheckIfPseudoChIsInDb(SDBMAdapter_GetHandle(), pseudo_ch,
        ch_found, bat_index, find_nearest_serv, SDBM_BATDB);

    EPGE_DBG(("DVBSIM_CheckIfPseudoChIsInTable: *bat_index = %u,", *bat_index));
    EPGE_EXIT_DBG((" DVBSIM_CheckIfPseudoChIsInTable "));
    return status;
}

/*Resetting the locator to avoind junk cache during language change*/
void
    DVBSIM_ResetServiceExtendedLocatorInfo (void)
    {
        memset(&f_srv_ext_info_locator, 0, sizeof(LOCATOR));
    }

/*Function to get DVB Event Refference from DVB Service Refference */
STATUS
    DVBSIM_GetEventRefFromServiceRef(_in_ SERVICE_REF *service_ref,_out_ DVB_EVENT_REF   *event_ref )
    {
        STATUS              status      =   OK;

        event_ref->service_id               = service_ref->service_id;
        event_ref->original_network_id      = service_ref->original_network_id;
        event_ref->transport_stream_id      = service_ref->transport_stream_id;
        event_ref->event_id                 = 0;

        return status;
    }

/*
 * DVBSIM_CheckIfServRefIsInTable: given a service ref, & updates a boolean
 * value indicating whether or not the service ref is in the table.
 * If requested, will give the index (in the BAT service data array)
 * of the channel.
 */
STATUS
    DVBSIM_CheckIfServRefIsInTable(_in_ LOCATOR *service_loc, _out_ BOOLEAN *service_found, _out_ USHORT *service_index)
    {
        STATUS         status      =   ERROR;
        BOOLEAN     found = FALSE;
        USHORT        table_index = 0;

        EPGE_ENTRY_DBG((" DVBSIM_CheckIfServRefIsInTable "));

        status = SDBM_API_IsServiceRefIsInDb(SDBMAdapter_GetHandle(), service_loc,
            &found, &table_index, SDBM_BATDB);

        if(status == OK)
        {
            *service_found = found;
            *service_index = table_index;
        }

        EPGE_EXIT_DBG((" DVBSIM_CheckIfServRefIsInTable "));

        return status;
    }

STATUS DVBSIM_GetServiceLocatorAtIndex(_in_ USHORT serv_index,
    _out_ LOCATOR *service_locator)
{
    return SDBM_API_GetLocatorByIndex(SDBMAdapter_GetHandle(), service_locator,
            serv_index, SDBM_BATDB);
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

STATUS DVBSIM_GetFilteredBroadcasterServiceList(_in_ EPG_SERVICE_LIST_FILTER *serv_filter,
    _out_ FILTERED_BROADCASTER_SERVICE_LIST **filtered_broadcaster_list)
{
    STATUS status = ERROR;
    UBYTE serv_list_index = INVALID_FILTER_LIST_INDEX;
    SDBM_FILTERED_LIST sdbm_filtered_list;
    LIST_SORT_CRITERIA  sort_criteria = {0};

    EPGE_ENTRY_DBG((" DVBSIM_GetFilteredBATServiceList "));

    if (serv_filter != NULL && filtered_broadcaster_list !=NULL)
    {
        status = GetNewFilteredBroadcasterServiceList(&serv_list_index);
        EPGE_DBG(("DVBSIM_GetFilteredBroadcasterServiceList::GetNewFilteredBATServiceList:"
            " status= %d", status));

        if ((status == OK) && (serv_list_index != INVALID_FILTER_LIST_INDEX))
        {
            *filtered_broadcaster_list = &f_filtered_broadcaster_list[serv_list_index];
            memset(*filtered_broadcaster_list, 0, sizeof(FILTERED_BROADCASTER_SERVICE_LIST));

            if((serv_filter->filter_mask & DVB_SERVICE_FILTER_MASK_STRING_TYPE)
                || (serv_filter->filter_mask & DVB_SERVICE_FILTER_MASK_USER_CRITERIA))
            {
                sdbm_filtered_list.num_services = serv_filter->num_required_serv;
            }else
            {
                sdbm_filtered_list.num_services = EPGE_DVBSIM_MAX_NUM_SERVICES;
            }

            sdbm_filtered_list.cache_index = (*filtered_broadcaster_list)->mark_cache_index;

            status = SDBM_API_CreateFilteredList (SDBMAdapter_GetHandle(),
                            &sdbm_filtered_list,
                            serv_filter,
                            &sort_criteria,
                            SDBM_BATDB);
            EPGE_DBG(("SDBM_API_CreateFilteredList  1 status= %d", status));

            if(!(*filtered_broadcaster_list)->in_use)
            {
                (*filtered_broadcaster_list)->in_use = TRUE;
                (*filtered_broadcaster_list)->num_services = sdbm_filtered_list.num_services;
                (*filtered_broadcaster_list)->service_filter = *serv_filter;
                EPGE_DBG(("SDBM_API_CreateFilteredList 2 status= %d", status));
            }

        }
    }

    EPGE_EXIT_DBG((" DVBSIM_GetFilteredBATServiceList:: status= %d",status));
    return status;
}

/*This function returns the freely avaliable Broadcaster filter list which is used for sort list */
STATUS DVBSIM_GetNewFilteredBroadcasterServiceList(_out_ FILTERED_BROADCASTER_SERVICE_LIST **filtered_broadcaster_list)
{
    STATUS status = ERROR;
    UBYTE serv_list_index = INVALID_FILTER_LIST_INDEX;

    EPGE_ENTRY_DBG((" DVBSIM_GetNewFilteredBroadcasterServiceList "));

    if (filtered_broadcaster_list !=NULL)
    {
        status = GetNewFilteredBroadcasterServiceList(&serv_list_index);
        if (status == OK)
        {
            memset(&f_filtered_broadcaster_list[serv_list_index] ,0, sizeof(FILTERED_BROADCASTER_SERVICE_LIST));
            *filtered_broadcaster_list = &f_filtered_broadcaster_list[serv_list_index];
        }
    }

    EPGE_DBG(("DVBSIM_GetNewFilteredBroadcasterServiceList::serv_list_index = [%d]"
        "  Return status = [%d]", serv_list_index, status));
    EPGE_EXIT_DBG((" DVBSIM_GetNewFilteredBroadcasterServiceList"));
    return status;
}

/*This function returns the freely avaliable category filter list which is used for sort list */
STATUS DVBSIM_GetNewFilteredCategoryServiceList(_out_ FILTERED_CATEGORY_SERVICE_LIST **filtered_category_list)
{
    STATUS  status          = ERROR;

    EPGE_ENTRY_DBG((" DVBSIM_GetNewFilteredCategoryServiceList "));

    if (filtered_category_list != NULL)
    {
        if (!f_filtered_category_list.in_use)
        {
            memset(&f_filtered_category_list, 0, sizeof(FILTERED_CATEGORY_SERVICE_LIST));
            *filtered_category_list = &f_filtered_category_list;
            status = OK;
        }
    }
    EPGE_DBG(("DVBSIM_GetNewFilteredCategoryServiceList::Return status = [%d]", status));
    EPGE_EXIT_DBG((" DVBSIM_GetNewFilteredCategoryServiceList "));
    return status;
}

USHORT DVBSIM_GetNumberOfService(void)
{
    USHORT num_of_services = 0;

    SDBM_API_GetNumOfServices (SDBMAdapter_GetHandle(), &num_of_services,
        SDBM_BATDB);

    return num_of_services;
}

STATUS DVBSIM_GetFilteredCategoryServiceList(
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
    _out_ FILTERED_CATEGORY_SERVICE_LIST **category_serv_list,
    _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS status = OK;
    SDBM_FILTERED_LIST   sdbm_filtered_list;

    EPGE_ENTRY_DBG((" DVBSIM_GetFilteredCategoryServiceList "));

    if((srv_filter != NULL) && (category_serv_list != NULL))
    {
        if(!f_filtered_category_list.in_use)
        {
            *category_serv_list = &f_filtered_category_list;
            memset(*category_serv_list,0,sizeof(FILTERED_CATEGORY_SERVICE_LIST));

            if(srv_filter->filter_mask & DVB_SERVICE_FILTER_MASK_USER_CRITERIA)
            {
                sdbm_filtered_list.num_services = srv_filter->num_required_serv;
            }
            else
            {
                sdbm_filtered_list.num_services = EPGE_DVBSIM_MAX_NUM_SERVICES;
            }
            sdbm_filtered_list.cache_index = (*category_serv_list)->mark_cache_index;

            status = SDBM_API_CreateFilteredList (SDBMAdapter_GetHandle(),
                            &sdbm_filtered_list,
                            srv_filter,
                            criteria,
                            SDBM_BATDB);

            (*category_serv_list)->in_use = TRUE;
            (*category_serv_list)->num_services = sdbm_filtered_list.num_services;
            (*category_serv_list)->service_filter = *srv_filter;
        }
    }

    EPGE_EXIT_DBG((" DVBSIM_GetFilteredCategoryServiceList:: status= %d",status));
    return status;
}

void DVBSIM_ResetUserInfo(USHORT reset_bit_mask)
{
    EPGE_ENTRY_DBG((" DVBSIM_ResetUserInfo "));

    SDBM_API_ResetUserInfoInDb (SDBMAdapter_GetHandle(), reset_bit_mask,
        SDBM_BATDB);

    EPGE_EXIT_DBG((" DVBSIM_ResetUserInfo "));
}

void DVBSIM_UpdateUserInfo(USHORT serv_index, USHORT user_mask)
{
    EPGE_ENTRY_DBG((" DVBSIM_UpdateProfileServiceInfo "));

    SDBM_API_UpdateUserInfoInDb (SDBMAdapter_GetHandle(), user_mask, serv_index, SDBM_BATDB);

    EPGE_EXIT_DBG((" DVBSIM_UpdateProfileServiceInfo "));
}

BOOLEAN
    DVBSIM_ProcessService(_in_ SERVICE_REF service_ref,
                          _in_ SERVICE_TYPE service_type,
                          _in_ SERVICE_CHANNEL_NUM pseudo_ch,
                          _in_ EPG_SERVICE_LIST_FILTER *filter,
                          _in_ BOOLEAN *is_first_radio_service,
                          _in_ LIST_SORT_CRITERIA *criteria,
                          _out_ USHORT *genre_order)
    {
        BOOLEAN                 add_to_filtered_list        = FALSE ;

        EPGE_ENTRY_DBG((" DVBSIM_ProcessService "));

        if ((filter != NULL) && (criteria != NULL) && (genre_order != NULL))
        {
            add_to_filtered_list = SDBM_API_ProcessService(&service_ref,
                service_type, pseudo_ch, filter,
                is_first_radio_service,criteria,genre_order);
        }
        EPGE_EXIT_DBG((" DVBSIM_ProcessService:: add_to_filtered_list= %d ",add_to_filtered_list));

        return add_to_filtered_list;
    }

  BOOLEAN
    DVBSIM_ProcessServiceBasedOnSlot(_in_ EPG_SERVICE_LIST_FILTER *filter,
                          _in_ USHORT slot)
    {
        EPG_SERVICE_INFO epg_serv_info = {{0}};
        BOOLEAN is_first_radio_service = FALSE;
        BOOLEAN add_to_filtered_list = FALSE ;
        STATUS                  status                      = ERROR ;
        LIST_SORT_CRITERIA criteria = {0};
        USHORT genre_order = 0;

        EPGE_ENTRY_DBG((" DVBSIM_ProcessServiceBasedOnSlot "));

        if(filter != NULL)
            {
            status = DVBSIM_GetEPGServiceInfoAtIndex(slot , &epg_serv_info);
                if (status == OK)
                {
                add_to_filtered_list = DVBSIM_ProcessService((epg_serv_info.serv_locator.loc.srv_ref),
                    epg_serv_info.serv_type,epg_serv_info.actual_channel_num, filter, &is_first_radio_service,
                    &criteria,&genre_order);


            }
        }
        EPGE_EXIT_DBG((" DVBSIM_ProcessServiceBasedOnSlot:: add_to_filtered_list= %d ",add_to_filtered_list));

        return add_to_filtered_list;
    }

BOOLEAN
    DVBSIM_ProcessEITInfo(_in_ UBYTE filter_eit_info,
                          _in_ SERV_INFO *serv_info)
    {
        return SDBM_API_ProcessEITInfo (filter_eit_info, serv_info);
    }

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

STATUS DVBSIM_GetEPGServiceInfoAtIndex(_in_ USHORT serv_index,
    _out_ EPG_SERVICE_INFO *serv_info)
{
    return SDBM_API_GetEPGServiceInfoByIndex(SDBMAdapter_GetHandle(),
                serv_info, serv_index, SDBM_BATDB);
}

BOOLEAN DVBSIM_IsServiceAvailable(USHORT pseudo_ch)
{
    return SDBM_API_IsServiceAvailable (SDBMAdapter_GetHandle(), pseudo_ch,
        SDBM_BATDB);
}

BOOLEAN
    DVBSIM_ProcessStartChannelNumber(_in_ ULONG pseudo_ch, _in_ ULONG start_ch_num)
    {
        return SDBM_API_ProcessStartChannelNumber (pseudo_ch, start_ch_num);
    }

BOOLEAN
    DVBSIM_ProcessEndChannelNumber(_in_ ULONG pseudo_ch, _in_ ULONG end_ch_num)
    {
        return SDBM_API_ProcessEndChannelNumber (pseudo_ch, end_ch_num);
    }

void DVBSIM_DisableEitService(SERVICE_REF *service_ref, TABLE_TYPE table)
{
    /*Condition check to avoid the multiple disbale calls (ULive01483553)*/
    /* Ulive01918894: We should not check for event_id for PF */
    if ((f_previous_event_info.evt_ref.service_id != 0) &&
        (f_previous_event_info.evt_ref.transport_stream_id != 0) &&
        (f_previous_event_info.evt_ref.original_network_id != 0))
    {
        memset( &f_previous_event_info, 0, sizeof(DVB_EVENT_INFO));
        APIDisableEitService(service_ref, table);
    }
}

void
    DVBSIM_EnableEitService(SERVICE_REF *service_ref, TABLE_TYPE table)
    {
        if (IsScheduleForEITAllowed(service_ref) == TRUE)
        {
            /* Ulive01918894: Update the service reference only if EITPF
               is enabled from AppEngine. */
            if(EIT_PF == table)
            {
                f_previous_event_info.evt_ref.service_id = service_ref->service_id;
                f_previous_event_info.evt_ref.transport_stream_id = service_ref->transport_stream_id;
                f_previous_event_info.evt_ref.original_network_id = service_ref->original_network_id;
            }
            APIEnableEitService(service_ref, table);
        }
    }

 STATUS DVBSIM_GetCurrentTableVersion(_in_ TABLE_TYPE tbl_type, _out_ UBYTE *version_number)
 {
     STATUS status = ERROR;
     TABLE_PARAMS table_params = {0};
     XCONNECTION xconn = XCONNECTION_INVALID;

     status = APIGetXConnectionByType(&xconn, XCONNTYPE_NULL_CONSUMER);
     EPGE_DBG(("XCONNTYPE_NULL_CONSUMER[status=%d]", status));
     if (status != OK)
     {
         status = APIGetXConnectionByType(&xconn, XCONNTYPE_LIVE_VIEWING);
         EPGE_DBG(("XCONNTYPE_LIVE_VIEWING[status=%d]", status));
         if (status != OK)
         {
             status = APIGetXConnectionByType(&xconn, XCONNTYPE_SCHEDULED_RECORD);
             EPGE_DBG(("XCONNTYPE_SCHEDULED_RECORD[status=%d]", status));
         }
     }

     if (status == OK)
     {
         switch (tbl_type)
         {
             case NIT:
                 status = ENGAPIStorageGetNetworkId(&table_params.network_id);
                 EPGE_DBG(("DVBSIM_GetCurrentTableVersion: Status[%d] Persisted Network Id[%d]", status,
                     table_params.network_id));
                 break;

             case BAT:
                 status = VIDEOGUARD_GetBouquetID(&table_params.bouquet_id);
                 EPGE_DBG(("DVBSIM_GetCurrentTableVersion: Status[%d] Card Bouqet Id[%d]", status,
                     table_params.bouquet_id));
                 break;

             default:
                 status = ERROR;
                 break;
         }
     }

     if (status == OK)
     {
         status = APIGetTableVersion(tbl_type, &table_params, version_number, xconn);
         EPGE_DBG(("DVBSIM_GetCurrentTableVersion: Table [%d] Vesrion is [%d]", tbl_type,
             *version_number));
         if (status != OK)
         {
             *version_number = 0;
             EPGE_DBG(("DVBSIM_GetCurrentTableVersion: APIGetTableVersion: ERROR:"
                 "status = [%d]", status));
         }
     }
     else
     {
         EPGE_DBG(("DVBSIM_GetCurrentTableVersion: Unable to get Xconn - status [%d]", status));
     }
     return status;
 }

STATUS DVBSIM_SetPVRModeTimer(ULONG delay)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("DVBSIM_SetPVRModeTimer"));

    if(!f_enable_pvrmode_entry)
    {
        EPGE_DBG(("DVBSIM_SetPVRModeTimer: call TIMEUTIL_SetTimer"));
        f_PVR_mode_timer.delay = delay;
        f_PVR_mode_timer.timer_proc =  PVRModeTimeOutProc;
        TIMEUTIL_SetTimer(&f_PVR_mode_timer);
        if (CLIENT_PerformSGDAfterManualTune())
            f_notify_si_after_SGD = TRUE;
       
        status = OK;
   }

   EPGE_EXIT_DBG(("DVBSIM_SetPVRModeTimer"));
   return status;
}

STATUS DVBSIM_ResetPVRModeTimer(void)
{
   STATUS status = ERROR;
   EPGE_ENTRY_DBG(("DVBSIM_ResetPVRModeTimer"));

   if(!f_enable_pvrmode_entry)
   {
       EPGE_DBG(("DVBSIM_ResetPVRModeTimer: call TIMEUTIL_ClearTimer"));
       TIMEUTIL_ClearTimer(&f_PVR_mode_timer);
       status = OK;
   }

   EPGE_EXIT_DBG(("DVBSIM_ResetPVRModeTimer"));
   return status;
}

XSTATUS DVBSIM_EnablePVRModeEntry(void)
{
   XSTATUS  xstatus = XSTATUS_ERROR;

   EPGE_ENTRY_DBG(("DVBSIM_EnablePVRModeEntry"));
   if(!f_enable_pvrmode_entry)
   {
       f_enable_pvrmode_entry = TRUE;

#ifdef FEATURE_XTV_TWO_STEP_INIT
       xstatus = XTVAPPINIT_EnableMode(XINIT_MODE_FULL_PVR, TRUE);
       EPGE_DBG(("DVBSIM_EnablePVRModeEntry: XTVAPPINIT_EnableMode"
       ":xstatus = %u", xstatus));
#else
       xstatus = ENGAPIStreamEnableStreams(TRUE, E_XREC_ERR_REASON_REQUESTED,
                                            XPVR_ENABLED_TYPE_ALL);

       EPGE_DBG(("DVBSIM_EnablePVRModeEntry: ENGAPIStreamEnableStreams: "
       "xstatus = %u", xstatus));
#endif
   }

   EPGE_EXIT_DBG(("DVBSIM_EnablePVRModeEntry"));
   return xstatus;
}

STATUS DVBSIM_HandleSGDCompleted(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("DVBSIM_HandleSGDCompleted"));

#ifdef FEATURE_XTV_TWO_STEP_INIT
        DVBSIM_SetPVRModeTimer(LIVE_TUNE_TIMER_DELAY);
#else
        DVBSIM_EnablePVRModeEntry();
#endif

    if (f_notify_si_after_SGD == TRUE)
    {
        NotifySIAfterSGD();
    }

    EPGE_EXIT_DBG(("DVBSIM_HandleSGDCompleted"));
    return status ;
}

SERVICE_DELIVERY_TYPE DVBSIM_GetServiceDeliveryType(_in_ UBYTE delivery_tag)
{
    SERVICE_DELIVERY_TYPE srv_delivery_type = SERVICE_DELIVERY_TYPE_NONE;

    EPGE_ENTRY_DBG(("DVBSIM_GetServiceDeliveryType"));

    srv_delivery_type = SDBM_API_GetServiceDeliveryType (delivery_tag);

    EPGE_DBG(("DVBSIM_GetServiceDeliveryType : returned : srv_delivery_type=%d", srv_delivery_type));
    EPGE_EXIT_DBG(("DVBSIM_GetServiceDeliveryType"));
    return srv_delivery_type;
}

void DVBSIM_SetSubTableTimeoutNotification(_in_ BOOLEAN status)
{
    EPGE_DBG(("DVBSIM_SetSubTableTimeoutNotification : status[%d]", status));
    f_sub_table_timout_notified = status;
}

BOOLEAN DVBSIM_IsAllBATSucceed(void)
{
    BOOLEAN ret = FALSE;
    STATUS status = ERROR;
    USHORT  num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    EPGE_ENTRY_DBG(("DVBSIM_IsAllBATSucceed"));

    status = ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end);
    if (status == OK)
    {
        if ((num_of_front_end > 1)
            && ((IsPrimaryBATAcquired() == TRUE) && (IsSecondaryBATAcquired() == TRUE)))
        {
            ret = TRUE;
        }
        else if ((num_of_front_end == 1) && (IsPrimaryBATAcquired() == TRUE))
        {
            ret = TRUE;
        }
    }

    EPGE_DBG(("DVBSIM_IsAllBATSucceed : returned : ret[%d]", ret));
    EPGE_EXIT_DBG(("DVBSIM_IsAllBATSucceed"));
    return ret;
}

UBYTE DVBSIM_GetServiceStatusAtIndex(_in_ USHORT serv_index)
{
    EPGE_ENTRY_DBG(("DVBSIM_GetServiceStatusAtIndex"));

    EPGE_EXIT_DBG(("DVBSIM_GetServiceStatusAtIndex"));

    return SDBM_API_GetServiceStatusByIndex (serv_index, SDBM_BATDB);
}

void DVBSIM_HandleBATAndServiceListUpdation(_in_ USHORT bouquet_id,
    _in_ SERVICE_LIST_STATUS srv_list_status)
{
    STATUS status = ERROR;
    USHORT card_bouquet_id = 0;

    if (srv_list_status == STATUS_TIME_OUT)
    {
        /*CQ2372247:Set BAT timeout only if it has not yet been acquired.*/
        if (IsPrimaryBATAcquired() != TRUE)
        {
            UpdateBatAcquiredInfo(bouquet_id, srv_list_status);
        }

        status = VIDEOGUARD_GetBouquetID(&card_bouquet_id);

        /* If BAT TimeOut is for SAT then Update the Nit Info also as TImeOut.
        Because when we get SAT BAT TimeOut, there is no point in waiting for
        NIT as there wont be any SAT services in the Service List. Check if IP Service
        List is acquired and notify SUCCESS if acquired else notify Timeout */
        if ((OK == status) && (card_bouquet_id == bouquet_id))
        {
            /*CQ2372247:Set NIT timeout only if it has not yet been acquired.*/
            if (IsNITAcquired() != TRUE)
            {
                UpdateNitAcquiredInfo(STATUS_TIME_OUT);
            }
        }
    }


    /*Client depends on both NIT and BAT*/
    if (IsClientDependsOnTableMask(SI_EVENT_MASK_BAT | SI_EVENT_MASK_NIT) == TRUE)
    {
        if ((IsAllBATAcquired() == TRUE) && (IsNITInfoAcquired() == TRUE))
        {
            NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_SUCCESS,
                NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK);
        }
        else if (IsAllBATTimedOut() == TRUE)
        {
            /*Both NIT and BAT are timed out as the signal is not locked*/
            NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_TIME_OUT,
                NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK);
        }
    }
    /*Client depends on only NIT*/
    else if (IsClientDependsOnTableMask(SI_EVENT_MASK_NIT) == TRUE)
    {
        if(IsServiceListNotifyOnNIT() == TRUE)
        {
            NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_SUCCESS,
                NIT_TABLE_ID_MASK);
        }
        else
        {
            NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_TIME_OUT,
                NIT_TABLE_ID_MASK);
        }
    }
}

void DVBSIM_SetBATFlushInfo(_in_ BOOLEAN flush_info)
{
    SDBM_API_SetBATFlushInfo(flush_info);
    /*When flushing BAT data, this flag needs to be set to UNKNOWN state*/
    if (flush_info)
    {
        f_bat_notification_info = BAT_ACQUIRED_MASK_UNKONWN;
    }
}

STATUS DVBSIM_GetServiceRefList(_in_ EPG_SERVICE_LIST_FILTER * epg_serv_filter,
    _out_ SERVICE_REF *srv_ref, _in_out_ ULONG *num_of_services)
{
    STATUS status = ERROR;

    EPGE_DBG(("DVBSIM_GetServiceRefList"));
    status = SDBM_API_GetServiceRefList(epg_serv_filter, srv_ref, num_of_services, SDBM_BATDB);

    EPGE_DBG(("DVBSIM_GetServiceRefList : returned : status[%d]", status));
    return status;
}

/*****************Static functions***********************/

/* Intialize the Service List */
static void
    InitializeServiceList(_in_out_ SERVICE_LIST *serv_list, _in_ DVB_SERVICE_FILTER *serv_filter,
        _in_ DVB_SERVICE_REF serv_ref_list[])
    {
        memset(serv_list, 0, sizeof(SERVICE_LIST));
        serv_list->serv_list.serv_ref_list = serv_ref_list;
        serv_list->serv_list_filter = *serv_filter;
    }

/* Checks for the validity */
static BOOLEAN
    IsValidServiceList(_in_ SERVICE_LIST *serv_list)
    {
        BOOLEAN ret = FALSE;

        if(serv_list->valid_serv_list == TRUE)
        {
            ret = TRUE;
        }

        return ret;
    }

/* Checks the equality of the filter */
static BOOLEAN
    IsEqualServiceListFilter(_in_ DVB_SERVICE_FILTER *filter_1, _in_ DVB_SERVICE_FILTER *filter_2)
    {
        BOOLEAN ret = FALSE;

        if (filter_1->serv_type_mask == filter_2->serv_type_mask)
        {
            ret = TRUE;
        }

        if(ret == TRUE)
        {
            ret = DVBSIM_IsEqualServiceGenreList(&(filter_1->service_genre_info), &(filter_2->service_genre_info));
        }

        return ret;
    }

/* Creates the service list based on the DVB Service Filter */
static void CreateServiceList(_in_out_ SERVICE_LIST *serv_list)
{
    SDBM_API_CreateLocatorList (SDBMAdapter_GetHandle(), &serv_list->serv_list,
    &serv_list->serv_list_filter, SDBM_BATDB);

    serv_list->valid_serv_list = TRUE;
}

/* Destroy the service list */
static void
    DestroyServiceList(_in_out_ SERVICE_LIST *serv_list)
    {
        serv_list->valid_serv_list = FALSE;
    }

static BOOLEAN
    ProcessSITable(ULONG event)
    {
        BOOLEAN process_status = FALSE;
        ULONG mask = CLIENT_MonitorSITableLoadStatusWhileScanning(); /* TODO: client table mask has encorporated */

        if(NetworkSearch_IsSearchStarted () == TRUE)
        {
            switch(event)
            {
                case AP_EV_SDBM_BAT_UPDATED: /* No Break*/
                case AP_EV_SDBM_BAT_UPDATE_AVAILABLE:
                    process_status = ((mask & SI_EVENT_MASK_BAT) == SI_EVENT_MASK_BAT);
                    break;
                case AP_EV_SDBM_SDT_UPDATED:/* No Break */
                case AP_EV_SDBM_SDT_UPDATE_AVAILABLE:
                    process_status = ((mask & SI_EVENT_MASK_SDT) == SI_EVENT_MASK_SDT);
                    break;
                case AP_EV_SDBM_NIT_UPDATED:
                    process_status = ((mask & SI_EVENT_MASK_NIT) == SI_EVENT_MASK_NIT);
                    break;
                case EV_NEW_EIT_PF_SUB_TABLE:
                    process_status = ((mask & SI_EVENT_MASK_EIT_PF) == SI_EVENT_MASK_EIT_PF);
                    break;
                case AP_EV_SDBM_EITSCH_UPDATED:
                    process_status = ((mask & SI_EVENT_MASK_EIT_SCH) == SI_EVENT_MASK_EIT_SCH);
                    break;
                case EV_NEW_PDT_SUB_TABLE:
                    process_status = ((mask & SI_EVENT_MASK_PDT) == SI_EVENT_MASK_PDT);
                    break;
                case AP_EV_SDBM_EITREF_UPDATED:
                    process_status = ((mask & SI_EVENT_MASK_EIT_REF) == SI_EVENT_MASK_EIT_REF);
                    break;
                case EV_AZ_LIST_SEARCH_RESULT_READY:
                    process_status = ((mask & SI_EVENT_MASK_AZ_LIST_SEARCH_RESULT_READY) == SI_EVENT_MASK_AZ_LIST_SEARCH_RESULT_READY);
                    break;
                case EV_NEW_TDT_SUB_TABLE:
                    process_status = ((mask & SI_EVENT_MASK_TDT) == SI_EVENT_MASK_TDT);
                    break;
                case EV_NEW_TOT_SUB_TABLE:
                    process_status = ((mask & SI_EVENT_MASK_TOT) == SI_EVENT_MASK_TOT);
                    break;
                case AP_EV_SDBM_NIT_SUB_TABLE_SIGN_FAILED:
                    process_status = ((mask & SI_EVENT_MASK_NIT_SUB_TABLE_SIGN_FAILED) == SI_EVENT_MASK_NIT_SUB_TABLE_SIGN_FAILED);
                    break;
                default:
                    process_status = FALSE;
            }
        }
        else
        {
            process_status = TRUE;
        }

        return process_status;
    }

STATUS DVBSIM_GetServiceAt(_in_ USHORT srv_index, _out_ DVB_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" DVBSIM_GetServiceAt "));
    EPGE_DBG((" DVBSIM_GetServiceAt : srv_index[%d]", srv_index));

    if (NULL != serv_info)
    {
        status = SDBM_API_GetDvbServiceInfoByIndex (serv_info, srv_index, SDBM_BATDB);
    }

    EPGE_DBG((" DVBSIM_GetServiceAt status= %d",status));

    EPGE_EXIT_DBG((" DVBSIM_GetServiceAt"));
    return status;
}

/* This function is usefull in the frequent data acessing of the service */
STATUS DVBSIM_getDVBServiceInfo(_in_ LOCATOR *serv_loc,
    _in_out_ DVB_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;
    BOOLEAN is_sdt_info_available = FALSE;
    LOCATOR serv_loc_other = {0};

    EPGE_ENTRY_DBG((" DVBSIM_getDVBServiceInfo "));

    if(serv_loc != NULL && serv_info != NULL)
    {
        status = SDBM_API_GetDvbServiceInfoByLocator (serv_info, serv_loc, &is_sdt_info_available, SDBM_BATDB);

        /*Required in case of error handling scenarios: if service locator does
        not contain cache type and index.*/
        /*ULive00988400-if APIServiceInfo() returns error then engine will get service info from ONS Cache*/

        if (((OK != status) || (FALSE == is_sdt_info_available)) &&
            ((TRUE == CLIENT_IsBATServicesSubsetOfOtherNetwork()) ||
             (serv_loc->extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_FTA_STORED))
            )
        {
            EPGE_DBG(("Service Info not Found in NIT, calling ENGAPIOnSimGetServiceInfo"));
            memcpy(&serv_loc_other, serv_loc, sizeof(LOCATOR));
            serv_loc_other.extra_info.cache_info.cache_type
                = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;
            status      = ENGAPIOnSimGetServiceInfo(&serv_loc_other, serv_info);
        }
        EPGE_DBG(("DVBSIM_getDVBServiceInfo:srv_info.pseudo_ch = %u,"
             "srv_info.serv_ref.service_id = %u ",serv_info->pseudo_ch,
             serv_info->serv_ref.service_id));

    }
    else
    {
        EPGE_ERROR_DBG (("DVBSIM_getDVBServiceInfo: NULL serv_loc or serv_info"));
    }

    EPGE_EXIT_DBG((" DVBSIM_getDVBServiceInfo exit with status = [%d]", status));
    return status;
}

STATUS DVBSIM_ClearServices(void)
{
    EPGE_DBG((" DVBSIM_ClearServices"));
    SDBM_API_ResetDb(SDBMAdapter_GetHandle(), SDBM_BATDB);
    return OK;
}

BOOLEAN DVBSIM_IsBroadcasterServicesIncludedInStoredServices(void)
{
    EPGE_DBG((" DVBSIM_IsBroadcasterServicesIncludedInStoredServices %d", f_is_broadcaster_services_included_in_stored));

    return f_is_broadcaster_services_included_in_stored;
}


/* Checks the equality of the genre list filter */
BOOLEAN DVBSIM_IsEqualServiceGenreList(_in_ DVB_SERVICE_GENRE_INFO *service_genre_info_1,
    _in_ DVB_SERVICE_GENRE_INFO *service_genre_info_2)
{
    BOOLEAN is_equal    = FALSE;
    UBYTE   count       = 0;

    EPGE_ENTRY_DBG(("DVBSIM_IsEqualServiceGenreList "));

    if ((NULL != service_genre_info_1) && (NULL != service_genre_info_2))
    {
        if ((service_genre_info_1->genre_list_size == service_genre_info_2->genre_list_size) &&
            (service_genre_info_1->exclude == service_genre_info_2->exclude) &&
            (service_genre_info_1->match_all == service_genre_info_2->match_all))
        {
            is_equal = TRUE;
            for (count = 0; count < service_genre_info_1->genre_list_size; count++)
            {
                if (service_genre_info_1->genre_list[count] != service_genre_info_2->genre_list[count])
                {
                    is_equal = FALSE;
                    break;
                }
            }
        }
    }

    EPGE_DBG(("DVBSIM_IsEqualServiceGenreList isEqual %d", is_equal));
    EPGE_EXIT_DBG(("DVBSIM_IsEqualServiceGenreList"));

    return is_equal;
}

STATUS DVBSIM_GetServiceLocatorFromActualChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
    _out_ LOCATOR *serv_loc, _in_ BOOLEAN find_nearest_serv)
{
    STATUS status = ERROR;
    DVB_SERVICE_INFO serv_info = {0};
    ONS_SERVICE_INFO ons_info = {{{0}}};

    EPGE_ENTRY_DBG(("DVBSIM_GetServiceLocatorFromActualChannelNumber"));

    EPGE_DBG(("DVBSIM_GetServiceLocatorFromActualChannelNumber chanNum[%d]",
        chan_num));

    if (NULL != serv_loc)
    {
        if ((TRUE == CLIENT_IsBATServicesSubsetOfOtherNetwork()) ||
            (TRUE == ONSIM_IsPCNBelongsToOtherNetworkServices(chan_num)))
        {
            status = ONSIM_GetServiceWithChannelNumber(chan_num, &ons_info,
                find_nearest_serv);

            if (OK == status)
            {
                serv_info.serv_type = ons_info.epg_svc_info.serv_type;
                serv_info.serv_ref = ons_info.epg_svc_info.serv_locator.loc.srv_ref;
                serv_loc->extra_info.cache_info.cache_type  = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;
                serv_loc->extra_info.cache_info.cache_index =
                    ONSIM_GetSlotIndexFromChannelNumber(chan_num, find_nearest_serv);
            }
            else
            {
                EPGE_DBG(("NOTICE: ONSIM_GetServiceWithChannelNumber: "
                    "failed to get stored other network service info"));
            }
        }
        else
        {
            status = SDBM_API_GetDvbServiceInfoByByActualChannelNumber(&serv_info,
                chan_num, find_nearest_serv, SDBM_BATDB);
        }

        if(status == OK)
        {
            getLocatorFromDvbServiceInfo(&serv_info, serv_loc);
        }
    }
    EPGE_DBG((" DVBSIM_GetServiceLocatorFromActualChannelNumber status = %d",status));

    EPGE_EXIT_DBG(("DVBSIM_GetServiceLocatorFromActualChannelNumber"));

    return status;
}

STATUS DVBSIM_GetLocatorByDVBServiceId(_in_ USHORT service_id,
    _out_ LOCATOR *service_locator)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("DVBSIM_GetLocatorByDVBServiceId"));
    status = SDBM_API_GetLocatorByDVBServiceId (service_id,
            SDBM_BATDB, service_locator);
    EPGE_DBG((" DVBSIM_GetLocatorByDVBServiceId status = %d",status));

    EPGE_EXIT_DBG(("DVBSIM_GetLocatorByDVBServiceId"));
    return status;
}

BOOLEAN DVBSIM_IsDCSSLNBReprogramScanInProgress(void)
{
    BOOLEAN scan_in_progress = FALSE;

    if (f_DCSS_LNB_reprogram_scan_state == DCSS_LNB_REPROGRAM_SCAN_STATE_IN_PROGRESS)
    {
        scan_in_progress = TRUE;
    }
    return scan_in_progress;
}

STATUS DVBSIM_IsDCSSLNBReprogramScanRequired(_out_ DCSS_LNB_REPROGRAM_METHOD *method)
{
    STATUS status = OK;
    STATUS ret_status = NOT_OK;
    BOOLEAN is_super_lnb_active = FALSE;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    XCONNECTION xconnection= XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;

    *method = DCSS_LNB_REPROGRAM_METHOD_NONE;
    if (CLIENT_DCSSLNBReprogramScanRequired() == TRUE)
    {
        status = STORAGE_IsSuperLNBModeActive(&is_super_lnb_active);
        if ((OK == status) && (TRUE == is_super_lnb_active))
        {
            if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
            {
                status = ENGAPIStreamStateGetCurrentDecoderInfoEx(context_id, &xconnection, &stream_type);
            }

            if (stream_type == STREAM_TYPE_NONE)
            {
                *method = GetDCSSLNBMigrationStrategy();
                if (DCSS_LNB_REPROGRAM_METHOD_NONE != *method)
                {
                    ret_status = OK;
                }
            }
        }

        if ((*method == DCSS_LNB_REPROGRAM_METHOD_NONE ) && (TRUE == f_notify_si_after_DCSS_LNB_reprogram_scan))
        {
            NotifySIToApplication(BAT_TABLE_ID);
        }
    }
    EPGE_DBG(("DVBSIM_IsDCSSLNBReprogramScanRequired method = %d, ret_status = %d\n",*method, ret_status));

    return ret_status;
}

STATUS DVBSIM_TriggerDCSSLNBReprogramScan(DCSS_LNB_REPROGRAM_METHOD method)
{
    STATUS status = ERROR;

    EPGE_DBG(("DVBSIM_TriggerDCSSLNBReprogramScan:  inprogress = %d",f_DCSS_LNB_reprogram_scan_state));

    if (f_DCSS_LNB_reprogram_scan_state == DCSS_LNB_REPROGRAM_SCAN_STATE_NONE)
    {
        ENGAPIStreamEnableStreams(FALSE, E_XREC_ERR_REASON_OK, XPVR_ENABLED_TYPE_RECORD_PLAY);
        if (DCSS_LNB_REPROGRAM_METHOD_FORCED == method)
        {
            status = TuneToStartUpTs(TRUE);
        }
        else
        {
            status = TRANSPORTSTREAM_TuneToTransportStream(TUNER_0, &f_dcss_lnb_scan_data.test_TS, FALSE);
            if (status == OK)
            {
                TIMERUTIL_StartTimer(&f_DCSS_scan_timer,
                                    f_dcss_lnb_scan_data.nit_time_out * NUMBER_OF_MILLISECONDS_PER_SEC,
                                    DCSSScanTimeOutProc,
                                    NULL);
                f_DCSS_LNB_reprogram_scan_state = DCSS_LNB_REPROGRAM_SCAN_STATE_IN_PROGRESS;
                f_notify_si_after_DCSS_LNB_reprogram_scan = TRUE;
            }
        }
        if (OK != status)
        {
            NotifySIToApplication(BAT_TABLE_ID);
        }
    }
    EPGE_DBG(("TriggerDCSSLNBReprogramScan: status = %d, inprogress = %d\n",status, f_DCSS_LNB_reprogram_scan_state));
    return status;
}

void DVBSIM_SetDCSSScanStatusCallback(_in_ DCSSScanStatusCB callback)
{
    NotifyDCSSScanStatusHandler = callback;
}

void DVBSIM_MigrateToReprogrammedDCSSLNBOnSuperLNBSelection(void)
{
    STATUS status = NOT_OK;
    BOOLEAN is_super_lnb_active = FALSE;
    DCSS_LNB_REPROGRAM_METHOD strategy = DCSS_LNB_REPROGRAM_METHOD_NONE;
    STORAGE_DCSS_LNB_INFO lnb_info = {0};

    if (CLIENT_DCSSLNBReprogramScanRequired() == TRUE)
    {
        status = STORAGE_IsSuperLNBModeActive(&is_super_lnb_active);
        if ((OK == status) && (TRUE == is_super_lnb_active))
        {
            strategy = GetDCSSLNBMigrationStrategy();
            if (DCSS_LNB_REPROGRAM_METHOD_FORCED == strategy)
            {
                lnb_info.nit_pid  = f_dcss_lnb_scan_data.nit_pid;
                lnb_info.migration_id = f_dcss_lnb_scan_data.migration_Id;
                status = STORAGE_API_PutDCSSStatusInfo(&lnb_info);
                EPGE_DBG(("DVBSIM_MigrateToReprogrammedDCSSLNBOnSuperLNBSelection: migration_id = %d, nit_pid = %d",
                    lnb_info.migration_id, lnb_info.nit_pid));
            }
        }
    }
    EPGE_DBG(("DVBSIM_MigrateToReprogrammedDCSSLNBOnSuperLNBSelection: is_super_lnb_active = %d, status = %d",
        is_super_lnb_active, status));
}

/* This function is usefull in the frequent data acessing of title/provider name etc */
static STATUS getDVBServiceExtendedInfo(_in_ LOCATOR *serv_loc,
                                        _in_out_ EXTENDED_DVB_SERVICE_INFO *serv_info)
{
    STATUS                              status                          = ERROR;
    LOCATOR                             serv_loc_other                  = {0};

    status = SDBM_API_GetDVBServiceExtendedInfoByLocator (SDBMAdapter_GetHandle(), serv_info, serv_loc, SDBM_BATDB);
    EPGE_DBG(("getDVBServiceExtendedInfo: GetServiceTilteFromCore() returned status [%d]", status));

    /*Required in case of error handling scenarios: if service locator does not contain cache type and index.*/
    if ((status != OK) && (TRUE == ONSIM_IsOtherNetworkServicesSupported()))
    {
        /* Update the locator with proper cache-type, for calling ONSIM module functions. */
        memcpy(&serv_loc_other, serv_loc, sizeof(LOCATOR));
        serv_loc_other.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;
        status = ENGAPIOnSimGetServiceName(&serv_loc_other, serv_info->title, (USHORT *) &(serv_info->title_length));
        EPGE_DBG(("getDVBServiceExtendedInfo: ENGAPIOnSimGetServiceName() returned status [%d]", status));
    }

    EPGE_DBG(("getDVBServiceExtendedInfo: returned with status [%d]", status));
    return status;
}

static ULONG
    NetworkTypeMaskFromNetworkId(_in_ USHORT network_id)
    {

        ULONG       network_type_mask       = NETWORK_TYPE_MASK_UNKNOWN ;
        USHORT      broadcaster_network_id  = 0                         ;

        ENGAPIStorageGetNetworkId(&broadcaster_network_id);
        /*
         * When Broadcaster Network ID defined as 0,
         * then all the services has to be considered as Broadcaster Network Service only.
         */
        if((broadcaster_network_id == network_id)||(broadcaster_network_id == 0))
        {
            network_type_mask = NETWORK_TYPE_MASK_BROADCASTER;
        }
        else if(broadcaster_network_id != 0)
        {
            network_type_mask = NETWORK_TYPE_MASK_OTHER;
        }

        return network_type_mask;
    }


/* This API is used when application passes the necessary information(request_info) to Engine. If Table type is
 *  NIT then the application should provide NW ID. For BAT, Bouquet ID is required. For SDT, Service reference
 *  and for EIT_PF, event reference should be provided by the application. This function gets the Linkage services
 *  list for passed  table type, request_info and linkage type*/
STATUS
    ENGAPIDvbSimGetLinkageServicesEx(_in_  LINKAGE_DESC_REQUEST_INFO*request_info ,
        _out_ LINKAGE_DESC_INFO **linkage_desc_info, _out_ USHORT *srv_list_size)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetLinkageServicesEx"));
    status = CreateLinkageServiceList(request_info,linkage_desc_info,srv_list_size);
    EPGE_EXIT_DBG(("ENGAPIDvbSimGetLinkageServicesEx"));
    return status;
}


/*Gets the Linkage services list for passed table type and linkage type*/
STATUS
    ENGAPIDvbSimGetLinkageServices(_in_  UBYTE table_type, _in_  UBYTE linkage_type,
        _out_ LINKAGE_DESC_INFO **linkage_desc_info, _out_ USHORT *srv_list_size)
{

    STATUS status = ERROR;
    LINKAGE_DESC_REQUEST_INFO request_info = {0};
    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetLinkageServices"));
    request_info.table_type = table_type;
    request_info.linkage_type = linkage_type;
    status = UpdateLinkageDescInfo(&request_info);
    if(status == OK)
    {
        status = CreateLinkageServiceList(&request_info, linkage_desc_info, srv_list_size);
    }
    EPGE_EXIT_DBG(("ENGAPIDvbSimGetLinkageServices"));
    return status;
}

static STATUS CreateLinkageServiceList(_in_  LINKAGE_DESC_REQUEST_INFO*request_info ,
        _out_ LINKAGE_DESC_INFO **linkage_desc_info, _out_ USHORT *srv_list_size)
{
    STATUS status = ERROR;
    static UBYTE    last_table_type     = 0;
    static UBYTE    last_linkage_type   = 0;
    static  BOOLEAN is_list_valid       = FALSE;
    BOOLEAN is_equal = FALSE;

    if (request_info != NULL && linkage_desc_info != NULL && srv_list_size != NULL)
    {
        EPGE_DBG(("CreateLinkageServiceList: table_type: 0x%x, linkage_type: 0x%x, "
            "linkage_desc_info address = %p srv_list_size address: %p ", request_info->table_type,
            request_info->linkage_type, linkage_desc_info, srv_list_size));
        if (is_list_valid == TRUE)
        {
            is_equal = (last_table_type == request_info->table_type && last_linkage_type == request_info->linkage_type)?TRUE:FALSE;
        }
        if (is_equal == FALSE)
        {
            EPGE_DBG(("CreateLinkageServiceList: is_equal == FALSE"));
            status = GetLinkageServiceList(request_info, srv_list_size);

            /*if list size is 0 then no need to cache linkage services*/
            if ((status == OK) && (*srv_list_size > 0))
            {
                is_list_valid       = TRUE;
                last_table_type     = request_info->table_type;
                last_linkage_type   = request_info->linkage_type;
            }
            else
            {
                /*Free the allocated memory as there is error case*/
                ENGAPIDvbSimDestroyLinkageServicesCache();
            }
        }
        else
        {
            is_list_valid       = FALSE;
            last_table_type     = 0;
            last_linkage_type   = 0;
            status = OK;
        }
        *linkage_desc_info = f_linkage_services;
    }
    else
    {
        EPGE_ERROR_DBG(("CreateLinkageServiceList: invalid linkage_desc_info"));
    }
    EPGE_DBG(("CreateLinkageServiceList: return status: %u", status));
    return status;
}

void ENGAPIDvbSimDestroyLinkageServicesCache(void)
{
    SHORT loop_index = 0;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimDestroyLinkageServicesCache"));
    if (f_linkage_services)
    {
        for (loop_index = 0; loop_index < EPGE_DVBSIM_MAX_NUM_LINKAGE_SERVICES &&
                EPGE_MAX_LINKAGE_SERVICE_PRIVATE_DATA_LENGTH; loop_index++)
        {
            APIFree(f_linkage_services[loop_index].private_data_buffer);
        }
        APIFree(f_linkage_services);
        f_linkage_services = NULL;
    }
    EPGE_EXIT_DBG(("ENGAPIDvbSimDestroyLinkageServicesCache"));

}

STATUS ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(_in_ GROUP_ID_REF group_id_ref,
    _out_ ULONG *srv_group_id)
{
    STATUS  status          = ERROR;
    USHORT  network_id      = 0;
    USHORT  match_index     = 0;
    UBYTE   linkage_type    = 0;

    USHORT  num_linkage_desc_info = EPGE_DVBSIM_MAX_NUM_LINKAGE_SERVICES;
    LINKAGE_DESC_REQUEST_INFO request_info = {0};

    /* + 1 is to avoid warning in case EPGE_MAX_LINKAGE_SERVICE_PRIVATE_DATA_LENGTH
       is defined as 0 in memcfg.h */
    static UBYTE priv_buffer[EPGE_MAX_LINKAGE_SERVICE_PRIVATE_DATA_LENGTH + 1] = {0};

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID"));

    if (!srv_group_id)
    {
        EPGE_ERROR_DBG(("ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID Invalid Input Parameter."));
        return status;
    }

    status = ENGAPIStorageGetNetworkId(&network_id);
    EPGE_DBG(("ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID status = %d network_id= %d",
        status, network_id));

    linkage_type = CLIENT_GetVODLinkageServiceType();
    EPGE_DBG(("ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID linkage_type=%d",
        linkage_type));

    if (status != OK || linkage_type == 0)
    {
        EPGE_ERROR_DBG(("ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID Could not get "
            "Netork ID or Linkage Type."));
        return status;
    }

    AllocateBufferForLinkageServices();

    if (!f_linkage_services)
    {
        status = ERROR;
        EPGE_ERROR_DBG(("ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID Failed to Allocate Memory."));
        return status;
    }

    request_info.table_type = NIT;
    request_info.si_request_info.network_id = network_id;
    request_info.linkage_type = linkage_type;
    status = APIGetLinkageDescriptorEx(&request_info, 0, &num_linkage_desc_info, f_linkage_services);
    EPGE_DBG(("APIGetLinkageDescriptorEx status=%d num_linkage_desc_info=%d",
        status, num_linkage_desc_info));
    if (status == OK || status == STATUS_MORE_DATA_AVAILABLE)
    {
        if (num_linkage_desc_info > EPGE_DVBSIM_MAX_NUM_LINKAGE_SERVICES)
        {
            num_linkage_desc_info = EPGE_DVBSIM_MAX_NUM_LINKAGE_SERVICES;
        }

        status = FindVODBarkerLinkageServiceRef(group_id_ref.linkage_service,
            f_linkage_services, num_linkage_desc_info,&match_index);

        if (status == OK)
        {
            *srv_group_id = GetVODServiceGroupId(&f_linkage_services[match_index], &group_id_ref);

            if (*srv_group_id)
            {
                /* Caching the valid linkage service information */
                memcpy((void *)priv_buffer, (void *)f_linkage_services[match_index].private_data_buffer,
                    f_linkage_services[match_index].private_data_len);
                f_cached_linkage_service[0].private_data_buffer = priv_buffer;
                f_cached_linkage_service[0].private_data_len = f_linkage_services[match_index].private_data_len;
                f_cached_linkage_service[0].linkage_service = f_linkage_services[match_index].linkage_service;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID !!SERVICE NOT FOUND !!"));
        }
    }

    /* If calculation fails to get Service Group ID using NIT-A,
       Try using cached data. */
    if (status != OK || !*srv_group_id)
    {
        status = FindVODBarkerLinkageServiceRef(group_id_ref.linkage_service,
            f_cached_linkage_service, 1, &match_index);

        if (status == OK)
            *srv_group_id = GetVODServiceGroupId(f_cached_linkage_service, &group_id_ref);
    }
    ENGAPIDvbSimDestroyLinkageServicesCache();

    EPGE_DBG(("ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID status=%d *srv_group_id=%d",
        status, *srv_group_id));
    EPGE_EXIT_DBG(("ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID"));
    return status;
}

/*static functions for linkage services*/
static void AllocateBufferForLinkageServices(void)
{
    USHORT  loop_index   = 0;
    USHORT num_linkage_desc_info = EPGE_DVBSIM_MAX_NUM_LINKAGE_SERVICES;

    if (f_linkage_services == NULL)
    {
        f_linkage_services = (LINKAGE_DESC_INFO *)APIMalloc((size_t)(sizeof(LINKAGE_DESC_INFO) * num_linkage_desc_info));
        if (f_linkage_services != NULL)
        {
            memset(f_linkage_services,0,(size_t)(sizeof(LINKAGE_DESC_INFO) * num_linkage_desc_info));
            for (loop_index =0;loop_index < num_linkage_desc_info && EPGE_MAX_LINKAGE_SERVICE_PRIVATE_DATA_LENGTH;loop_index++)
            {
                f_linkage_services[loop_index].private_data_buffer = (UBYTE *)APIMalloc((size_t)(sizeof(UBYTE)* EPGE_MAX_LINKAGE_SERVICE_PRIVATE_DATA_LENGTH));
                if (f_linkage_services[loop_index].private_data_buffer != NULL)
                {
                    memset(f_linkage_services[loop_index].private_data_buffer,0,(size_t)(sizeof(UBYTE)* EPGE_MAX_LINKAGE_SERVICE_PRIVATE_DATA_LENGTH));
                    f_linkage_services[loop_index].private_data_len = EPGE_MAX_LINKAGE_SERVICE_PRIVATE_DATA_LENGTH;
                }
                else
                {
                    /*Error handling incase APIMalloc fails to allocate the memory*/
                    EPGE_ERROR_DBG(("APIMalloc failed for private_data_buffer!!"));
                    /*Since memory allocation fails for private data buffer so we need to free the all extisint memort to private data buffer*/
                    while (loop_index != 0)
                    {
                        APIFree(f_linkage_services[loop_index].private_data_buffer);
                        loop_index --;
                    }
                    APIFree(f_linkage_services);
                    f_linkage_services = NULL;
                    break;
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("AllocateBufferForLinkageServices Failed to allocate memory for f_linkage_services!!"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("AllocateBufferForLinkageServices f_linkage_services is NOT NULL"));
    }
}

static STATUS FindVODBarkerLinkageServiceRef(_in_ SERVICE_REF linkage_service,_in_ LINKAGE_DESC_INFO* service_desc, _in_ USHORT num_linkage_desc_info,_out_ USHORT* match_index)
{
    STATUS status = ERROR;
    USHORT loop_index =0;
    BOOLEAN srv_found = FALSE;

    EPGE_DBG(("FindVODBarkerLinkageServiceRef linkageSrv Sid=%d TsID=%d NID=%d",
        linkage_service.service_id, linkage_service.transport_stream_id, linkage_service.original_network_id));

    for (loop_index = 0; !srv_found && loop_index < num_linkage_desc_info; loop_index++)
    {
        if (APPBASE_CompareDVBServiceRef(&linkage_service, &(service_desc[loop_index].linkage_service)))
        {
            srv_found = TRUE;
            *match_index = loop_index;
            status = OK;
        }
    }
    EPGE_DBG(("FindVODBarkerLinkageServiceRef status = %d srv_found =%d loop_index=%d", status, srv_found, loop_index));
    return status;
}

/* This function calculates service group ID for VOD.
   Assumption: Input parameters are not NULL. */
/* This function gest the service group ID based on mask type.
   If mask type is VOD_SGD_MASK_TYPE_MASKING, then masking in done(Aster)
   If mask type is VOD_SGD_MASK_TYPE_SHIFTING, then shifting is done(GET, KBW)
   Default value of CLIENT_GetVODServiceGroupIDMaskType() is VOD_SGD_MASK_TYPE_SHIFTING */
static ULONG GetVODServiceGroupId(_in_ LINKAGE_DESC_INFO *linkage, _in_ GROUP_ID_REF *group_id_ref)
{
    UBYTE   shift_value      = NUMBER_OF_BITS_IN_VOD_BARKER_TS;
    UBYTE   mask_type       = VOD_SGD_MASK_TYPE_NONE;
    ULONG   mask_value      = VOD_SGD_DEFAULT_MASK;

    mask_type = CLIENT_GetVODServiceGroupIDMaskType();

    if ((mask_type & VOD_SGD_MASK_TYPE_MASKING) ==  VOD_SGD_MASK_TYPE_MASKING)
    {
        mask_value = CLIENT_GetVODServiceGroupIDMaskValue();
        EPGE_DBG(("GetVODServiceGroupId: mask_value : %d", mask_value));

        group_id_ref->group_id = (group_id_ref->group_id) & mask_value;
    }

    if ((mask_type & VOD_SGD_MASK_TYPE_SHIFTING) == VOD_SGD_MASK_TYPE_SHIFTING)
    {

        if (linkage->private_data_len == 0)
        {
            shift_value = CLIENT_GetVODServiceGroupIDMask();
        }
        else
        {
            shift_value = linkage->private_data_buffer[0];
            /*
            This 8-bit field specifies the number of most significant bits for the mask value
            used to assign the service group ID representation from the transport stream ID.
            If it is greater than 0x10 then 0x10 is used.
            Example 1: value = "0x01" ? mask = "1000 0000 0000 0000" = "0x8000"
            Example 2: value = "0x04" ? mask = "1111 0000 0000 0000" = "0xF800"
            Example 3: value = "0x10" ? mask = "1111 1111 1111 1111" = "0xFFFF"
            */
        }

        if (shift_value > NUMBER_OF_BITS_IN_VOD_BARKER_TS)
        {
            shift_value = NUMBER_OF_BITS_IN_VOD_BARKER_TS;
        }

        EPGE_DBG(("GetVODServiceGroupId: Before shifting :  group_id_ref.group_id=%d shift_value=%d",
        group_id_ref->group_id, shift_value));

        group_id_ref->group_id = ((group_id_ref->group_id) >> (NUMBER_OF_BITS_IN_VOD_BARKER_TS - shift_value));
    }

    EPGE_DBG(("GetVODServiceGroupId: group_id_ref->group_id : %ld", group_id_ref->group_id));

    return group_id_ref->group_id;
}

/* EMPTY FUNCTION */
/*
static void
    UpdatePseudoChannels(BAT_SERVICE_INFO *old_entry, BAT_SERVICE_INFO *new_entry)
            {
        // Debashish: As of now we don't maintain any pseudo channel state so this does nothing.
        // In the future if we maintain any pseudo ch locally within the engine we should
        // update the new values here

        return;
                }
*/

/* GetServiceRefFromCore: calls appropriate functions for either NIT, BAT or SDT */
static STATUS GetServiceRefFromCore (_in_ SERVICE_TYPE service_type,
    _in_ USHORT counter, _out_ LOCATOR *serv_loc, _in_ TABLE_TYPE table,
    _in_ USHORT bouquet_id)
{
    STATUS status = ERROR;

    switch (table)
            {
        case BAT:
            status = APIBouquetServiceRef(service_type, bouquet_id, counter,
                &(serv_loc->loc.srv_ref));
            EPGE_DBG(("GetServiceRefFromCore[APIBouquetServiceRef status =%d ]",status));
           break;

        case NIT:
           status = APINetworkServiceRef(service_type, counter, &(serv_loc->loc.srv_ref));
            EPGE_DBG(("GetServiceRefFromCore[APINetworkServiceRef status =%d ]",status));
           break;

        case SDT:
           status = APIServiceRef(service_type, counter, &(serv_loc->loc.srv_ref));
           EPGE_DBG(("GetServiceRefFromCore[APIServiceRef status =%d ]",status));
           break;
     default:
           break;
                    }

    return status;
}

static STATUS getLocatorFromDvbServiceInfo(_in_ DVB_SERVICE_INFO *serv_info, _out_ LOCATOR *loc)
{
    STATUS status = OK;

    if(serv_info->serv_type == SRVC_TYPE_NVOD_REFERENCE)
    {
        loc->loc_type = LOCATOR_TYPE_DVB_REF_SERVICE;
    }
    else if(serv_info->serv_type == SRVC_TYPE_NVOD_TIME_SHIFT)
    {
        loc->loc_type = LOCATOR_TYPE_DVB_REF_SERVICE;
    }
    else
    {
        loc->loc_type = LOCATOR_TYPE_DVB_SERVICE;
    }

    loc->loc.srv_ref = serv_info->serv_ref;

    return status;
}

/* Auto tune timer callback procedure */
static STATUS BroadcasterNetworkTuneTimerProc (_in_ TIMEUTIL_TIMER *timer)
{
    STATUS status = OK;
    PL_ITV_BRODCASTER_NETWORK_TUNE_EVENT payload;

    if(NotifyTMSBroadcasterNetworkTuneHandler != NULL)
    {
        NotifyTMSBroadcasterNetworkTuneHandler();
    }

    if(NotifyBroadcasterNetworkTuneHandler != NULL)
    {
        NotifyBroadcasterNetworkTuneHandler();
    }
    else
    {
        APISendSelfEvent(AP_EV_ITV_BRODCASTER_NETWORK_TUNE, &payload, sizeof(payload));
    }

    ENGAPIDvbSimClearBroadcasterNetworkTuneTimer();

    return status;
}

static void
    ProcessNewEITPF(_in_ void *payload, _out_ LOCATOR *serv_loc, _out_ BOOLEAN *new_si_notify)
    {
        PL_NEW_EIT_PF_SUB_TABLE *pf_table = NULL;
        SERVICE_TYPE service_type = {0};
        BOOLEAN is_same_event_ref = FALSE;
        USHORT event_id = 0;
        STATUS status = ERROR;
#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
#endif
        ULONG svc_type_mask = 0;
        SCHEDULE_EVENT sch_event_info = {{0}};
        LOCATOR evt_loc = {0};
        DVB_EVENT_INFO cur_evt_info = {{0},0};
        LOCATOR current_live_locator = {0};

        EPGE_DBG((" ProcessNewEITPF Got EV_NEW_EIT_PF_SUB_TABLE "));
        f_si_table_load_status[SI_TABLE_INDEX_PF] = TRUE;

        if ((f_process_new_table == TRUE) && (OK == STREAMSTATE_GetCurrentLiveLocator(&current_live_locator)) &&
                (TRUE == APPBASE_CompareDVBServiceRef(&(((PL_NEW_EIT_PF_SUB_TABLE *)payload)->service), &(current_live_locator.loc.srv_ref))))
        {
            pf_table = (PL_NEW_EIT_PF_SUB_TABLE *)payload;
            (serv_loc->loc).srv_ref = pf_table->service;

            /* Ulive01918894: Need to store the service ref for every update */
            cur_evt_info.evt_ref.service_id =(serv_loc->loc).srv_ref.service_id;
            cur_evt_info.evt_ref.transport_stream_id = (serv_loc->loc).srv_ref.transport_stream_id;
            cur_evt_info.evt_ref.original_network_id = (serv_loc->loc).srv_ref.original_network_id;

            status = ENGAPIDvbSimGetServiceType(serv_loc, &service_type);
            svc_type_mask = SDBM_API_ServTypeMaskFromServType(service_type);
            EPGE_DBG(("ProcessNewEITPF: status[%d] typeMask[0x%x]", status, svc_type_mask));

            if ((status == OK) && ((svc_type_mask & CLIENT_GetServiceTypeForPFEventFiltering()) == svc_type_mask))
            {
                is_same_event_ref = TRUE;
                status = DVBEIM_GetPFEvent(&((serv_loc->loc).srv_ref), &event_id, NULL);
                EPGE_DBG(("ProcessNewEITPF: status[%d] evtID[%d]", status, event_id));

                if (status == OK)
                {
                    evt_loc.loc_type                        = LOCATOR_TYPE_DVB_EVENT;
                    evt_loc.loc.evt_ref.event_id            = event_id;
                    evt_loc.loc.evt_ref.service_id          = (serv_loc->loc).srv_ref.service_id;
                    evt_loc.loc.evt_ref.transport_stream_id = (serv_loc->loc).srv_ref.transport_stream_id;
                    evt_loc.loc.evt_ref.original_network_id = (serv_loc->loc).srv_ref.original_network_id;

                    if (ENGAPIDvbEimGetDVBEitPFInfo(&evt_loc, &sch_event_info) == OK)
                    {
                        cur_evt_info.evt_ref.event_id   = event_id;
                        cur_evt_info.evt_start_day      = sch_event_info.evt_grid_item.event_start_day;
                        cur_evt_info.evt_start_time     = sch_event_info.evt_grid_item.event_start_time;
                        cur_evt_info.evt_duration       = sch_event_info.evt_grid_item.event_duration;
                        cur_evt_info.evt_content        = sch_event_info.evt_grid_item.event_content;
                        cur_evt_info.evt_rating         = sch_event_info.evt_grid_item.event_rating;
                        cur_evt_info.evt_genre          = sch_event_info.evt_grid_item.event_genre;

                        EPGE_DBG(("ProcessNewEITPF: EvtID[%d] Content[%d] Rating[%d] Genre[%d]",
                            event_id, cur_evt_info.evt_content,
                            cur_evt_info.evt_rating, cur_evt_info.evt_genre));
                    }

                    is_same_event_ref = APPBASE_CompareDVBEventRef(&cur_evt_info.evt_ref, &f_previous_event_info.evt_ref);
                }
            }

            EPGE_DBG(("ProcessNewEITPF: IsSameEventRef[%d]", is_same_event_ref));

            if (is_same_event_ref == FALSE ||
                APPBASE_CompareDVBEventInfo((void*)&cur_evt_info,(void*)&f_previous_event_info) == FALSE)
            {
                *new_si_notify = TRUE;
                DVBEIM_UpdateCurrentEventInfo(serv_loc);
                f_previous_event_info = cur_evt_info;

                if (FALSE == is_same_event_ref)
                {
#ifdef FEATURE_XTV_TWO_STEP_INIT
                    if(SYSTEM_GetEngineState() == ENGINE_SYSTEM_STATE_PVR)
#endif /* FEATURE_XTV_TWO_STEP_INIT */
                    {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                        status = XTVREVIEWBUFFER_HandleEITPF();
#endif
                    }
#ifdef FEATURE_BISS
                    BISS_HandleEITPFNotification(serv_loc);
#endif /* FEATURE_BISS */

#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
                    /*currently PF is notified for current cotext from core .If multiple
                    PF notification is posted for PIP , below check for primary context should
                    to removed. */
                   if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
                   {
                       SWITCHBACK_HandleEITPFNotification(context_id, serv_loc);
                   }
#endif
                }
            }
        }
    }

static void
    ProcessNewEITREF(_in_ void *payload, _out_ LOCATOR *serv_loc, _out_ BOOLEAN *new_si_notify)
    {
        PL_APP_NEW_EIT_REF_SUB_TABLE        *ref_table  = NULL;
        LOCATOR                         locator = {0};

        EPGE_DBG(("DVBSIM_Handler: EV_NEW_EIT_REF_SUB_TABLE "));
        f_si_table_load_status[SI_TABLE_INDEX_REF] = TRUE;

        if((f_process_new_table == TRUE) && (OK == STREAMSTATE_GetCurrentLiveLocator(&locator)) &&
                (TRUE == APPBASE_CompareDVBServiceRef(&(((PL_NEW_EIT_REF_SUB_TABLE *)payload)->service), &(locator.loc.srv_ref))))
        {
            ref_table = (PL_APP_NEW_EIT_REF_SUB_TABLE *)payload;
            (serv_loc->loc).srv_ref = ref_table->service;
            *new_si_notify = TRUE;

        }
    }

static void
    ProcessNewEITSCH(_in_ void *payload, _out_ LOCATOR *serv_loc, _out_ BOOLEAN *new_si_notify,_out_ EIT_SCHED_DAYS *num_sch_days)
    {
        PL_APP_NEW_EIT_SCH_SUB_TABLE        *sch_table  = NULL;
        LOCATOR                         locator = {0};

        EPGE_DBG(("DVBSIM_Handler: EV_NEW_EIT_SCH_SUB_TABLE "));
        f_si_table_load_status[SI_TABLE_INDEX_SCH] = TRUE;

        if ((f_process_new_table == TRUE) && (OK == STREAMSTATE_GetCurrentLiveLocator(&locator)) &&
                (TRUE == APPBASE_CompareDVBServiceRef(&(((PL_NEW_EIT_SCH_SUB_TABLE *)payload)->service), &(locator.loc.srv_ref))))
        {
            sch_table = (PL_APP_NEW_EIT_SCH_SUB_TABLE *)payload;
        (serv_loc->loc).srv_ref = sch_table->service;
        *new_si_notify = TRUE;

            *num_sch_days = sch_table->days;
        }

    }

static void ProcessHomeTS(_in_ SI_TABLE_INDEX table_idx)
{
    /* The implementaion is specific to the cablescan funtionality.
   *  Hence has been put under FEATURE_CABLESCAN.
   */
#ifdef FEATURE_CABLESCAN
    TABLE_TYPE table_type = PMT;
    LINKAGE_REF linkage_ref;
    /*
    * if table type is NIT, it means find HOME TS info in NIT
    * else in BAT
    */
    CLIENT_GetLinkageDescriptorInfo(&table_type, &linkage_ref);

    if ((table_type == NIT && table_idx == SI_TABLE_INDEX_NIT) ||
        (table_type == BAT && table_idx == SI_TABLE_INDEX_BAT))
    {
        if (CLIENT_IsPostProcessingRequiredForCableScan() == TRUE)
        {
            CABLESCAN_ProcessHomeTS();
            ENGAPIRegisterHomeTSForSIMonitoring();
        }
    }
#endif /* FEATURE_CABLESCAN */
}

static void ProcessServiceList(_in_ void *payload, _out_ LOCATOR *serv_loc)
{
    BOOLEAN new_si_notify = FALSE;
    PL_APP_NEW_SVC_LIST_SUB_TABLE *svc_list_payload = payload;
    PL_SUB_TABLE_INFO sub_table_info = {0};
    STATUS status = ERROR;
    USHORT num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    if (NULL != svc_list_payload)
    {
        if (svc_list_payload->serv_list_acq_status == SERVICE_LIST_ACQ_STATUS_ACQUIRED)
        {
            status = ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end);
            if ((status == OK) && (num_of_front_end == 1) && (front_end_types[0] == IP_FRONTEND))
            {
               /*If there exists only one front end which is IP, then we wont get any NIT acquisition info.
                Hence, Make the Nit Acqusition Info as acquired as this info is checked everywhere before
                notifying EPG about the service list */
                f_si_table_load_status[SI_TABLE_INDEX_NIT] = TRUE;
                UpdateNitAcquiredInfo(STATUS_SUCCESS);
            }
            ProcessNewBAT((void*)&svc_list_payload->bat_sub_table, serv_loc, &new_si_notify);
        }
        else if (svc_list_payload->serv_list_acq_status == SERVICE_LIST_ACQ_STATUS_TIMEOUT)
        {
            sub_table_info.event_info.bouquet_id = svc_list_payload->bat_sub_table.bouquet_id;
            sub_table_info.type = (TABLE_TYPE)BAT;
            ProcessSubTableTimeOut((void*)&sub_table_info);
        }
#ifdef FEATURE_DRM_SUPPORT
        else if ( svc_list_payload->serv_list_acq_status == SERVICE_LIST_ACQ_STATUS_SAC_TIMEOUT_ERROR )
        {
            ProcessSubTableTimeOutOfSACFailure(svc_list_payload->bat_sub_table.bouquet_id);
        }
#endif
    }
}

#ifdef FEATURE_USER_PRIVATE_DATA_SUPPORT
static void ProcessNewPDT(_in_ void *payload, _out_ USHORT *table_id, _out_ LOCATOR *serv_loc,
    _out_ BOOLEAN *new_si_notify)
{
    if (payload != NULL)
    {
        PL_NEW_PDT_SUB_TABLE *pdt_table = NULL;

        pdt_table = (PL_NEW_PDT_SUB_TABLE *)payload;
        *table_id = pdt_table->table_id;

        EPGE_DBG(("DVBSIM_Handler : ProcessNewPDT *table_id = 0x%x comp type = 0x%x",
            *table_id, pdt_table->PDT_Data.Aux_SubTableData.Aux_Comp_Type));

        /* Map the Component type passed from Core to the Engine mask value, network -id
            param is used to store the component id for private content data */
        ((serv_loc->loc).srv_ref).original_network_id =
                MapComponentTypeToMask(pdt_table->PDT_Data.Aux_SubTableData.Aux_Comp_Type);

        *new_si_notify = TRUE;
    }
}

/* Map the Component type passed from Core to the mask value */
static USHORT MapComponentTypeToMask(_in_ AUX_DATA_COMP_TYPE component_type)
{
    USHORT MappedAuxCompMaskVal = AUX_CT_NONE;

    switch(component_type)
    {
        case AUX_CT_AUDIO:
            MappedAuxCompMaskVal = (USHORT)AUX_COMP_TYPE_AUDIO_MASK;
            break;
        default:
            break;
    }

    return MappedAuxCompMaskVal;
}
#endif /* FEATURE_USER_PRIVATE_DATA_SUPPORT */


static void ProcessNewBAT(_in_ void *payload, _out_ LOCATOR *serv_loc,
    _out_ BOOLEAN *new_si_notify)
{
    USHORT bouquet_id = 0;
    BOOLEAN prev_bat_load_status = FALSE;
    PL_APP_NEW_BAT_SUB_TABLE *bat_table = NULL;
    UNAUTHORIZE_NIT_TABLE_STATUS nit_authorization_status = {0};
#ifdef EPGENGINE_CONFIG_STATISTIC_ENGINE
    UBYTE dummy_payload = 0;
#endif
    if (payload != NULL)
    {
        bat_table = (PL_APP_NEW_BAT_SUB_TABLE *)payload;
        VIDEOGUARD_GetBouquetID(&bouquet_id);

        prev_bat_load_status = f_si_table_load_status[SI_TABLE_INDEX_BAT];

        if (f_process_new_table == TRUE)
        {
            f_service_list.valid_serv_list = FALSE;
            UpdateBatAcquiredInfo(bat_table->bouquet_id, STATUS_SUCCESS);
            EPGE_DBG(("ProcessNewBAT:bat_table->bouquet_id[%d],"
                "bat_table->is_bat_changed[%d], bat_table->list_size[%d],"
                "bat_table->waiting_for_sync[%d], bouquet_id [%d]",
                bat_table->bouquet_id, bat_table->is_bat_changed,
                bat_table->list_size, bat_table->waiting_for_sync,
                bouquet_id));

            if (bat_table->waiting_for_sync == TRUE)
            {
                SDBM_API_UpdateSITableProcess(SDBMAdapter_GetHandle(),
                    SI_TABLE_INDEX_BAT, TRUE);
                EPGE_DBG(("SDBM_API_UpdateSITableProcess :SI_TABLE_INDEX_BAT"));
            }

            SDBM_API_GetNITAuthorizationStatus(&nit_authorization_status);
            if ((CLIENT_IsSignedNITEnable() == FALSE) ||
                (nit_authorization_status.nit_authorization_status == AUTHORIZED_SI_TABLE))
            {
                f_si_table_load_status[SI_TABLE_INDEX_BAT] = TRUE;

            }

            ProcessHomeTS(SI_TABLE_INDEX_BAT);

            if (f_si_table_load_status[SI_TABLE_INDEX_BAT] == TRUE)
            {
                f_service_list.serv_list.serv_ref_list_size =
                    bat_table->list_size;

                if(CLIENT_IsPostProcessingRequiredForCableScan() == TRUE)
                {
                    f_is_broadcaster_services_included_in_stored = TRUE;
                    ONSIM_ReOrderOtherNetworkServicesAccordingToBAT();
                }

                if (bat_table->is_bat_changed == TRUE)
                {
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
                    PROFILE_InitialiseUserInfo(TRUE, SERVICE_CACHE_TYPE_MASK_BROADCASTER);
                    ResetAllFilteredBroadcasterLists();
                    /*Sort the service lists when BAT is updated*/
                    SERVICEQUERY_CreateSortedServiceDatebase( SORT_ACTION_BROADCASTER_UPDATE);
#endif
#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
                    SWITCHBACK_RefreshService();
#endif

                   /**
                    * New BAT processing is needed by ONS module -
                    * So notify ONS module that BAT has changed
                    */
                   if (ONSIM_IsOtherNetworkServicesSupported() == TRUE)
                   {
                        ONSIM_NewBatReceived();
                   }

                    /* Need to set the f_is_broadcaster_list_changed only when BAT change
                    is there, whereas EPG will take care of resetting the variable */
                    f_is_broadcaster_list_changed = TRUE;
                }

                /**
                * If SGD is triggered, NIT & BAT notification should
                * not be notified to EPG. When SGD completes,
                * NIT & BAT will be notified
                */
                if(((CLIENT_PerformSGDAfterManualTune()) && (f_notify_si_after_SGD)) ||
                    (f_notify_si_after_DCSS_LNB_reprogram_scan))
                {
                    *new_si_notify = FALSE;
                }
                else
                {
                    *new_si_notify = TRUE;
                }

                if (DVBSIM_IsAllBATSucceed() == TRUE)
                {
                    RefereshDBOnBrodcasterUpdate();
#ifdef FEATURE_SKIPPED_SERVICE
                    SKIPPEDSERVICE_RefreshSkippedServiceOnBroadcasterUpdate();
#endif /* FEATURE_SKIPPED_SERVICE */
                }
            }
            /* Ulive01713508: EPGE has to notify the service list notification either if there is change in
            servicelist or EPG initiates Manual tune call. */
            if ((*new_si_notify == TRUE) &&
                ((bat_table->is_bat_changed == TRUE) ||
                 (TRUE == TRANSPORTSTREAM_IsManualTuneCalledByEPG())))
            {
                if ((bat_table->bouquet_id == bouquet_id) &&
                    ((CLIENT_GetTableMaskForServiceListUpdation() ==
                     (SI_EVENT_MASK_NIT |SI_EVENT_MASK_BAT)) &&
                     (IsNITInfoAcquired() == TRUE)))
                {
                    if ((IsWaitForFastLoadComplete() == FALSE) && (IsAllBATAcquired() == TRUE))
                    {
                        NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_SUCCESS,
                            NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK);
                    }
                }
#ifdef FEATURE_HYBRID_SERVICE_LIST
                else if (bat_table->bouquet_id ==
                        (bouquet_id + VIDEOGUARD_GetBouquetOffsetForHybrid()))
                {
                    /* If BAT acqusition info is acquired for both front ends AND
                       if 1)If SAT BAT is acquired and NIT Acqstn Info is acquired OR
                          2)If SAT BAT is TimedOut,(then dont check for NIT status) notify SUCCESS to App
                       as IP Service List is aquired succesfully. */
                    if ((IsWaitForFastLoadComplete() == FALSE) && (TRUE == IsAllBATAcquired()) &&
                        (((IsPrimaryBATAcquired() == TRUE) && (IsNITInfoAcquired()== TRUE)) ||
                        (IsPrimaryBATTimedOut() == TRUE)))
                    {
                        NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_SUCCESS,
                            NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK);
                    }
                }
#endif /*FEATURE_HYBRID_SERVICE_LIST*/
            }
            if (bat_table->is_bat_changed == TRUE)
            {
                DVBSIM_ResetServiceExtendedLocatorInfo();
#ifdef EPGENGINE_CONFIG_STATISTIC_ENGINE
                SEFEEDERAPI_LogBATUpdate(&dummy_payload);
#endif
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
            VIDEOGUARD_UpdateSkipChannelsBySubscriptionStatus();
#endif
            }
        }
        else
        {
            SDBM_API_UpdateSITableProcess(SDBMAdapter_GetHandle(),
                SI_TABLE_INDEX_BAT, FALSE);
            EPGE_DBG(("ProcessNewBAT:New Table processing is not enabled "));
        }

        /* Create a reminder list to notify to application */
        if ((f_si_table_load_status[SI_TABLE_INDEX_BAT] == TRUE) &&
            (prev_bat_load_status == FALSE))
        {
            XTVSIM_CreateReminderListToNotify();
        }
    }
    else
    {
        EPGE_DBG(("ProcessNewBAT: Invalid payload"));
    }
}

static void ProcessNewServiceLogo(void)
{
    if (NotifyTMSServiceLogoUpdateHandler != NULL)
    {
        NotifyTMSServiceLogoUpdateHandler(STATUS_SUCCESS);
    }
    else
    {
        EPGE_DBG(("ProcessNewServiceLogo: NotifyTMSServiceLogoUpdateHandler handler is not registered "));
    }
}

#ifdef FEATURE_SARFT_SUPPORT
static void ProcessNewNIT(_in_ void *payload, _out_ LOCATOR *serv_loc,_out_ BOOLEAN *new_si_notify)
{
    PL_APP_NEW_NIT_SUB_TABLE *nit_table = NULL;
    USHORT network_id               = 0;
    STATUS status                   = ERROR;
    USHORT num_services = 0;
    USHORT idx = 0;
    LOCATOR srv_loc = {0};

    nit_table = (PL_APP_NEW_NIT_SUB_TABLE *)payload;
    network_id = nit_table->network_id;
    EPGE_DBG(("ProcessNewNIT for FEATURE_SARFT_SUPPORT"));

    if(NetworkSearch_IsSearchStarted () == FALSE)
    {
        if ( f_si_table_load_status[SI_TABLE_INDEX_NIT] == FALSE)
        {
            EPGE_DBG(("ProcessNewNIT [EV_NEW_NIT_SUB_TABLE WITH NETWORK ID = %d,"
                    " f_si_table_load_status = %u", network_id,
                    f_si_table_load_status[SI_TABLE_INDEX_NIT]));

            f_si_table_load_status[SI_TABLE_INDEX_NIT] = TRUE;
            UpdateNitAcquiredInfo(STATUS_SUCCESS);

            if (APICommenceScheduleOrder() == OK)
            {
                EPGE_DBG(("ProcessNewNIT: calling GetNumServicesFromCore"));

                status = APINumNetworkServices(SRVC_TYPE_NDS_ALL_TYPES, &num_services);
                EPGE_DBG(("ProcessNewNIT: status=%d, num_services=%d",status, num_services));

                /* Enable EIT-SCH for all the services */
                for (idx = 0; idx < num_services; idx++)
                {
                    srv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                    srv_loc.loc.srv_ref.service_id = 0;
                    srv_loc.loc.srv_ref.transport_stream_id = 0;
                    srv_loc.loc.srv_ref.original_network_id = 0;

                    /* get service ref */
                    status = GetServiceRefFromCore(SRVC_TYPE_NDS_ALL_TYPES, idx , &srv_loc, NIT, 0);
                    if (status == OK)
                    {
                        status = APIEnableEitService(&(srv_loc.loc.srv_ref), EIT_SCHED);
                        EPGE_DBG(("ProcessNewNIT: idx = %d service_id = %d Ts_id = %d & Network_id = %d status=%d",
                        idx, srv_loc.loc.srv_ref.service_id, srv_loc.loc.srv_ref.transport_stream_id,
                        srv_loc.loc.srv_ref.original_network_id, status));
                    }
                    else
                    {
                        EPGE_DBG(("ProcessNewNIT: GetServiceRefFromCore failed for index %d!!! ", idx));
                    }
                }
                EPGE_DBG(("ProcessNewNIT: Calling APIFinishScheduleOrder"));
                APIFinishScheduleOrder();
                EPGE_DBG(("ProcessNewNIT: after APIFinishScheduleOrder"));
            }
            else
            {
                EPGE_DBG(("ProcessNewNIT: APICommenceScheduleOrder failed !!! "));
            }
        }
    }
}
#else
static void ProcessNewNIT(_in_ void *payload, _out_ LOCATOR *serv_loc,
    _out_ BOOLEAN *new_si_notify)
{
    STATUS status = ERROR;
    PL_APP_NEW_NIT_SUB_TABLE *nit_table = NULL;
    USHORT network_id = 0;
    BOOLEAN last_nit_status = FALSE;
#ifndef FEATURE_CABLESCAN
    UBYTE linkage_type = 0;
    UBYTE *linkage_buffer = NULL;
    SERVICE_REF serv_ref = {0};
    USHORT linkage_length = 0;
#endif
    DCSS_LNB_REPROGRAM_METHOD method = DCSS_LNB_REPROGRAM_METHOD_NONE;

    if (payload != NULL )
    {
        nit_table = (PL_APP_NEW_NIT_SUB_TABLE *)payload;
        EPGE_DBG((" ProcessNewNIT network_id[%d]", nit_table->network_id));
        last_nit_status = f_si_table_load_status[SI_TABLE_INDEX_NIT];
        f_si_table_load_status[SI_TABLE_INDEX_NIT] = TRUE;
#ifdef FEATURE_CHANNEL_SEGMENTATION
        CS_HandleTableUpdate(NIT_TABLE_ID);
#endif /*FEATURE_CHANNEL_SEGMENTATION*/
        UpdateNitAcquiredInfo(STATUS_SUCCESS);
        status = ENGAPIStorageGetNetworkId(&network_id);

        if(status == OK)
        {
            STORAGE_SetBroadcasterNetworkID(nit_table->network_id);
            EPGE_DBG(("ProcessNewNIT [TEST NETWORK ID = %d ]",
                nit_table->network_id));
        }
        if (f_process_new_table == TRUE)
        {
            ((serv_loc->loc).srv_ref).original_network_id =
                nit_table->network_id;

             if(nit_table->enable_bouquet == TRUE)
             {
                DVBSIM_EnableBouquet();
             }

#if (defined FEATURE_TERRESTRIAL_MFN_SUPPORT && defined FEATURE_HOUSEKEEPING)
            PMM_TriggerJobCheck (JOB_ID_HOUSEKEEPING);
#endif
            /*IF SGD is to be triggered, NIT & BAT notification should
             * not be notified to EPG. When SGD completes,
             * NIT & BAT will be notified*/
            if ((CLIENT_PerformSGDAfterManualTune()) &&
                (f_notify_si_after_SGD))
            {
                f_nit_table_network_id = nit_table->network_id;
                *new_si_notify = FALSE;
            }
            else
            {
                *new_si_notify = TRUE;
            }

            ProcessHomeTS(SI_TABLE_INDEX_NIT);

            if(DVBSIM_IsDCSSLNBReprogramScanInProgress())
            {
                *new_si_notify = FALSE;
            }
            else if((TRUE == f_notify_si_after_DCSS_LNB_reprogram_scan) &&
                (OK == DVBSIM_IsDCSSLNBReprogramScanRequired(&method)) &&
                (OK == DVBSIM_TriggerDCSSLNBReprogramScan(method)))
            {
                *new_si_notify = FALSE;
            }
            else
            {
                HandleDCSSLNBReprogramScanComplete();
                PVRModeEntry();
            }

            EPGE_DBG(("ProcessNewNIT: new_si_notify = %d",*new_si_notify));
#ifndef FEATURE_CABLESCAN
                if (CLIENT_IsSIMonitoringEnabled() == TRUE)
                {
                    linkage_type = EPG_SERVICE_LINKAGE_TYPE;

                    EPGE_DBG(("NIT_UPDATE :EPG_SERVICE_LINKAGE_TYPE"));
                    status = APIGetNITLinkageDescriptor(network_id,linkage_type,
                        linkage_buffer,&linkage_length,&serv_ref);

                    if ((status == OK) &&
                        (FALSE == APPBASE_CompareDVBServiceRef(&f_home_nw_serv_ref,&serv_ref)))
                    {
                        f_home_nw_serv_ref.original_network_id=
                            serv_ref.original_network_id;
                        f_home_nw_serv_ref.transport_stream_id=
                            serv_ref.transport_stream_id;
                        f_home_nw_serv_ref.service_id=
                            serv_ref.service_id;
                        status = APIRegisterSIMonitoringTS(&serv_ref,1,0);

                        EPGE_DBG(("NIT_UPDATE"
                        "ON_id:%d,TS_id:%d,service_id:%d,status:%d",
                        serv_ref.original_network_id,
                        serv_ref.transport_stream_id, serv_ref.service_id,
                        status));
                    }
                    EPGE_DBG(("ProcessNewNIT: status [%d]",status));
                }
#endif
        }

#ifdef FEATURE_THIRD_PARTY_SERVICES
        if (TRANSPORTSTREAM_GetEntryPointType() == SATELLITE_DELIVERY_TAG)
        {
            ENGAPIONSIMUpdateNITRegisterFromNetworkId(nit_table->network_id);
        }
#endif /* FEATURE_THIRD_PARTY_SERVICES */

        STORAGE_UpdateEntryPoint(nit_table->network_id);

        /* Handle no signal linkage descriptor data */
        HandleNoSignalDescData();

#ifdef FEATURE_PERIODIC_REBOOT
        /* Handle periodic reboot linkage descriptor data */
        HandlePeriodicRebootDescData();
#endif /* FEATURE_PERIODIC_REBOOT */

        if (*new_si_notify == TRUE)
        {
#ifdef FEATURE_HYBRID_SERVICE_LIST
            if ((IsAllBATAcquired() == TRUE) && (IsWaitForFastLoadComplete() == FALSE))
            {
                NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_SUCCESS,
                    NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK);
            }
            /*Client depends on only NIT table.*/
            else if ((IsClientDependsOnTableMask(SI_EVENT_MASK_NIT) == TRUE) &&
                     (IsServiceListNotifyOnNIT() == TRUE) &&
                     (IsWaitForFastLoadComplete() == FALSE))
            {
                NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_SUCCESS,
                    NIT_TABLE_ID_MASK);
            }
#else
            if ((CLIENT_GetTableMaskForServiceListUpdation() ==
                (SI_EVENT_MASK_NIT |SI_EVENT_MASK_BAT)) &&
                (f_si_table_load_status[SI_TABLE_INDEX_BAT]) &&
                (last_nit_status == FALSE || nit_table->notify == TRUE) &&
                (IsWaitForFastLoadComplete() == FALSE))
            {
                NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_SUCCESS,
                    NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK);
            }
            if ((CLIENT_GetTableMaskForServiceListUpdation() == SI_EVENT_MASK_NIT) &&
                (IsWaitForFastLoadComplete() == FALSE))
            {
                NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_SUCCESS,
                    NIT_TABLE_ID_MASK);
            }
#endif /*FEATURE_HYBRID_SERVICE_LIST*/
        }
    }
    else
    {
        EPGE_DBG(("ProcessNewNIT : Invalid payload"));
    }

    EPGE_DBG(("ProcessNewNIT : status [%d]",status));
}
#endif

static void ProcessAllSDT(_in_ void *payload)
{
    PL_ALL_SDT_COLLECTION_STATUS *sdt_all_table = NULL;

    if (NULL != payload)
    {
        if (f_process_new_table == TRUE)
        {
            sdt_all_table = (PL_ALL_SDT_COLLECTION_STATUS *)payload;
            EPGE_DBG(("ProcessAllSDT sdt_all_table status :%d", sdt_all_table->status));
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            /*Sort the service lists when Broadcaster services is updated*/
            SERVICEQUERY_CreateSortedServiceDatebase(SORT_ACTION_BROADCASTER_UPDATE);
#endif

            /* Set ALL SDT loaded when SDT status is SDT_COLLECTION_STATUS_FULL */
            if (sdt_all_table->status == SDT_COLLECTION_STATUS_FULL)
            {
                f_si_table_load_status[SI_TABLE_INDEX_ALL_SDT] = TRUE;
            }

            NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_UPDATE,
                SDT_ALL_TABLE_ID_MASK);
            }
    }
}

static void ProcessNewSDT(_in_ void *payload, _out_ LOCATOR *serv_loc,
        _out_ BOOLEAN *new_si_notify)
{
    PL_APP_NEW_SDT_SUB_TABLE *sdt_table = NULL;
#ifdef SDT_ONLY_ACCESS
        PL_APP_NEW_BAT_SUB_TABLE *bat_table = NULL;
#endif /* SDT_ONLY_ACCESS */

    if (payload != NULL )
    {
        sdt_table = (PL_APP_NEW_SDT_SUB_TABLE *)payload;

#ifdef SDT_ONLY_ACCESS
        bat_table = &sdt_table->sdt_only_payload;
#endif /* SDT_ONLY_ACCESS */

        f_si_table_load_status[SI_TABLE_INDEX_SDT] = TRUE;

        BLOCKED_RefreshOnSDTUpdate(sdt_table->transport_stream_id);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        SERVICEQUERY_ProcessNewSDT(TRUE);
#endif
        /* Clear LOCATOR structure. This is done as a part of the CQ ULive01119938
        to make the Engine to query the CORE and get the updated service name */
        DVBSIM_ResetServiceExtendedLocatorInfo();

        if (f_process_new_table == TRUE)
        {

#ifdef SDT_ONLY_ACCESS
            if (bat_table->waiting_for_sync == TRUE)
            {
                SDBM_API_UpdateSITableProcess(SDBMAdapter_GetHandle(),
                    SI_TABLE_INDEX_SDT, TRUE);
                EPGE_DBG(("ProcessNewSDT :SI_TABLE_INDEX_BAT"));
            }
            if(bat_table->is_bat_changed == TRUE)
            {
                f_is_broadcaster_list_changed = TRUE;
            }
            f_service_list.serv_list.serv_ref_list_size = bat_table->list_size;

            if(CLIENT_IsPostProcessingRequiredForCableScan() == TRUE)
            {
                f_is_broadcaster_services_included_in_stored = TRUE;
                ONSIM_ReOrderOtherNetworkServicesAccordingToBAT();
            }

            DestroyServiceList(&f_service_list);
#endif /* SDT_ONLY_ACCESS */

            (serv_loc->loc).srv_ref.original_network_id = sdt_table->original_network_id;
            (serv_loc->loc).srv_ref.transport_stream_id = sdt_table->transport_stream_id;
            *new_si_notify = TRUE;

            if((TRUE == sdt_table->is_sdta) &&  f_notify_si_after_DCSS_LNB_reprogram_scan)
            {
                if(sdt_table->transport_stream_id == f_test_ts_id)
                {
                    TuneToStartUpTs(TRUE);
                    *new_si_notify = FALSE;
                }
                else
                {
                    EPGE_DBG(("ProcessNewSDT: SDTA is not of test TS"));
                }
            }
            else
            {
                EPGE_DBG(("ProcessNewSDT: DCSS LNB reprogrm scan status handling not required. " 
                            "SDTA = %s, f_notify_si_after_DCSS_LNB_reprogram_scan = %s",
                            (sdt_table->is_sdta)?"TRUE":"FALSE", f_notify_si_after_DCSS_LNB_reprogram_scan?"TRUE":"FALSE"));
            }
        }
        else
        {
            SDBM_API_UpdateSITableProcess(SDBMAdapter_GetHandle(),
                SI_TABLE_INDEX_SDT, FALSE);
            EPGE_DBG(("ProcessNewSDT:New Table processing is not enabled "));
        }
#ifdef FEATURE_MOSAIC
        MOSAIC_HandleSDTUpdate();
#endif
    }
    else
    {
        EPGE_DBG(("ProcessNewSDT :ProcessNewSDT Invalid Payload"));
    }
}

static void
    ProcessEventReq(_in_ void *payload)
    {
        PL_EVENT_REQ_STATUS         *req_status = NULL;

        req_status = (PL_EVENT_REQ_STATUS*)payload;
        if(req_status->error_code == OK && (NotifySIQueryHandler != NULL))
        {
            EPGE_DBG(("EV_EVENT_REQ_STATUS temp_tag=%d",(ULONG)(req_status->tag)));
            NotifySIQueryHandler((ULONG)(req_status->tag), (USHORT)req_status->error_code);
        }
        else
        {
            EPGE_ERROR_DBG(("EV_EVENT_REQ_STATUS::Error code=%d",req_status->error_code));
        }
    }

static void
    ProcessNewTOT(_in_ void *payload, _out_ BOOLEAN *new_si_notify)
    {
        PL_NEW_TOT_SUB_TABLE            *tot_table  = NULL;
        static UBYTE is_tot_notified_to_epg = FALSE;

        EPGE_ENTRY_DBG(("ProcessNewTOT"));

        tot_table = (PL_NEW_TOT_SUB_TABLE *)payload;
        if(f_last_tot_offset != tot_table->offset)
        {
            f_last_tot_offset = tot_table->offset;

            if (NotifyTOTUpdateHandler != NULL)
            {
                NotifyTOTUpdateHandler(tot_table->offset);
            }

            if (NotifyTMSTOTUpdateHandler != NULL)
            {
                NotifyTMSTOTUpdateHandler(tot_table->offset);
            }

            is_tot_notified_to_epg = FALSE;
            if(CLIENT_OverrideTimeOffsetFromTOT() == TRUE)
            {
                /*With TOT we will get the time offset in seconds.
                  Pass the time offset in minutes to NVRAM genral setting*/
                STORAGE_SetLocalTimeOffset ((SHORT)((tot_table->offset)/60));
            }

            if(f_si_table_load_status[SI_TABLE_INDEX_TDT] == TRUE)
            {
                PROFILE_HandleTimeAvailable();

#ifdef FEATURE_TIME_BASED_BLOCK
                /*Time Based Block  Module should be triggered if there is change in
                  time zone also */
                TIMEBASEDBLOCK_EventHandler(TIME_BASED_BLOCK_EV_INIT);
                BLOCKED_ProcessTimeBasedBlock();
#endif
            }

            if( f_si_table_load_status[SI_TABLE_INDEX_TOT] == FALSE)
            {
                f_si_table_load_status[SI_TABLE_INDEX_TOT] = TRUE;
                LPS_API_SetConfigParams(LPS_CONFIG_PARAM_IS_TOT_ACQUIRED, &f_si_table_load_status[SI_TABLE_INDEX_TOT]);
                if(f_si_table_load_status[SI_TABLE_INDEX_TDT] == TRUE)
                {
#ifdef FEATURE_AUTO_STANDBY
                    ENGAPIAutoStandbyInit();
#endif /* FEATURE_AUTO_STANDBY */
#ifdef FEATURE_SI_MONITORING
                    /* Initialize SIMonitoring state machine to run */
                    SIMONITORING_Init();
#endif

                    if (TRUE == VIDEOGUARD_IsSEMonitorStartRequired())
                    {
                        EPGE_DBG(("ProcessNewTOT: VIDEOGUARD_MonitorSE"));
                        VIDEOGUARD_MonitorSE();
                    }

#ifdef ENABLED_WATER_MARKING_SUPPORT
                    EPGE_DBG(("ProcessNewTOT: notify watermark to update bootup timecode"));
                    WaterMark_API_Notify_Time_Available(TRUE);
#endif/* ENABLED_WATER_MARKING_SUPPORT */

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
                    STORAGE_HandleTDTAndTOTNotification();
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */
                }
            }
        }
        /* TOT is notified to JEPG only when the TOT offset changes.*/

        /*Note: If NotifySITableChangeHandler is registerd for TOT table and it's not
            notified yet And also NotifyTimeUpdateHandler is not registerd then Engine
            notifies to only SITable listener(not to TimeUpdate listener) and next time
            also it will not notify to TimeUpdate listener even though it is registered on
            next time.*/
        if (is_tot_notified_to_epg == FALSE)
        {
            if (NotifySITableChangeHandler != NULL)
            {
                *new_si_notify = TRUE;
                is_tot_notified_to_epg = TRUE;
            }
            if (OK == SYSTEM_NotifyTimeUpdate(LOCAL_TIME))
            {
                is_tot_notified_to_epg = TRUE;
            }
        }
    }

static void
    ProcessNewTDT(_in_ void *payload, _out_ BOOLEAN *new_si_notify)
    {
        static UBYTE is_tdt_notified_to_epg = FALSE;
        ULONG tdt_time=0;
        PL_NEW_TDT_SUB_TABLE *new_tdt=NULL;

        EPGE_ENTRY_DBG(("ProcessNewTDT"));
        if( f_si_table_load_status[SI_TABLE_INDEX_TDT] == FALSE)
        {
            f_si_table_load_status[SI_TABLE_INDEX_TDT] = TRUE;
            LPS_API_SetConfigParams(LPS_CONFIG_PARAM_IS_TDT_ACQUIRED,&f_si_table_load_status[SI_TABLE_INDEX_TDT]);
            if((f_si_table_load_status[SI_TABLE_INDEX_TOT] == TRUE) || (CLIENT_OverrideTimeOffsetFromTOT() == FALSE))
            {
                /* Initialize AutoStandby to run */
#ifdef FEATURE_AUTO_STANDBY
                ENGAPIAutoStandbyInit();
#endif /* FEATURE_AUTO_STANDBY */
#ifdef FEATURE_SI_MONITORING
                /* Initialize SIMonitoring to run */
                SIMONITORING_Init();
#endif
#ifdef FEATURE_TIME_BASED_BLOCK
                TIMEBASEDBLOCK_EventHandler(TIME_BASED_BLOCK_EV_INIT);
                BLOCKED_ProcessTimeBasedBlock();
#endif
                PROFILE_HandleTimeAvailable();

                if (TRUE == VIDEOGUARD_IsSEMonitorStartRequired())
                {
                    EPGE_DBG(("ProcessNewTDT: VIDEOGUARD_MonitorSE"));
                    VIDEOGUARD_MonitorSE();
                }

#ifdef ENABLED_WATER_MARKING_SUPPORT
                EPGE_DBG(("ProcessNewTDT: notify watermark to update bootup timecode"));
                WaterMark_API_Notify_Time_Available(TRUE);
#endif/* ENABLED_WATER_MARKING_SUPPORT */

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
                STORAGE_HandleTDTAndTOTNotification();
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */
                EPGE_DBG(("ProcessNewTDT: EV_NEW_TDT_SUB_TABLE"));
            }

#ifdef FEATURE_AUTO_FAVOURITES
            AUTOFAVOURITES_UpdateTDTLoadStatus(TRUE);
#endif
            PMM_HandleTDTAcquired();
            XTVSIM_CreateReminderListToNotify();
#ifdef FEATURE_GIRGIT_MANAGER
            HandleGirgitEvent(EV_NEW_TDT_SUB_TABLE, payload);
#endif

#ifdef FEATURE_CHANNEL_SEGMENTATION
            CS_HandleTableUpdate(TDT_TABLE_ID);
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

            if (NotifyTMSTDTUpdateHandler != NULL)
            {
              new_tdt = (PL_NEW_TDT_SUB_TABLE*)payload;
              tdt_time = (ULONG)ConvertNdsTimeToTimeStamp(&(new_tdt->nds_time));
              EPGE_DBG((" DVBSIM: ProcessNewTDT calling ConvertNdsTimeToTimeStamp :%ul",tdt_time));
              NotifyTMSTDTUpdateHandler(tdt_time);
            }

#if (defined FEATURE_IP_CMDC_CLIENT && defined SELECT_CMDC_HOST_USING_CA_SERVICE)
            /* Start CA Service monitor */
            VIDEOGUARD_HandleCMDCHostHeaderOverride();
#endif /* FEATURE_IP_CMDC_CLIENT && SELECT_CMDC_HOST_USING_CA_SERVICE */

#ifdef FEATURE_PANORAMA_ENABLE_SOFT_LAUNCH
            REMOTEDIAG_HandlePanoramaSoftLaunch(FEATURE_ID_PANORAMA);
#endif /* FEATURE_PANORAMA_ENABLE_SOFT_LAUNCH */

        }
        /* TDT is notified to JEPG*/

        EPGE_DBG((" DVBSIM: calling reset CSB function "));
        VIDEOGUARD_CheckAndUpdateCSB();

        /*Note: If NotifySITableChangeHandler is registerd for TDT table and it's not
            notified yet And also NotifyTimeUpdateHandler is not registerd then Engine
            notifies to only SITable listener(not to TimeUpdate listener) and next time
            also it will not notify to TimeUpdate listener even though it is registered on
            next time.*/
        if (is_tdt_notified_to_epg == FALSE)
        {
            if (NotifySITableChangeHandler != NULL)
            {
                *new_si_notify = TRUE;
                is_tdt_notified_to_epg = TRUE;
            }
            if (OK == SYSTEM_NotifyTimeUpdate(GMT_TIME))
            {
                is_tdt_notified_to_epg = TRUE;
            }
        }
    }

static void ProcessNITSignFailed(_in_ void *payload,
    _out_ LOCATOR *serv_loc, _out_ BOOLEAN *unauthorize_si_notify)
{
    USHORT network_id  = 0;
    PL_APP_NEW_NIT_SUB_TABLE *nit_table  = NULL;

    if (CLIENT_IsSignedNITEnable())
    {
        nit_table = (PL_APP_NEW_NIT_SUB_TABLE*)payload;
        ENGAPIStorageGetNetworkId(&network_id);
#ifdef WIN32
        nit_table->network_id = network_id;
#endif
        EPGE_DBG(("DVBSIM_Handler: EV_NIT_SUB_TABLE_SIGN_FAILED[%d:%d]",
            nit_table->network_id, network_id ));

        ((serv_loc->loc).srv_ref).original_network_id = nit_table->network_id;
        *unauthorize_si_notify = TRUE;
    }
}

static void ProcessSubTableTimeOut(_in_ void *payload)
{
    PL_SUB_TABLE_INFO *sub_table_info = NULL;

    if (payload != NULL)
    {
        sub_table_info = (PL_SUB_TABLE_INFO*)payload;
        if (f_sub_table_timout_notified == FALSE)
        {
            /*Table timeout is recived for the BAT table and client is dependent on both
            NIT and BAT tables*/
            if ((sub_table_info->type == BAT) &&
                (IsClientDependsOnTableMask(SI_EVENT_MASK_BAT | SI_EVENT_MASK_NIT)))
            {
                UpdateBatAcquiredInfo(sub_table_info->event_info.bouquet_id, STATUS_TIME_OUT);
                ProcessBATTimeOut();
            }
            else if ((sub_table_info->type == NIT) && (f_si_table_load_status[SI_TABLE_INDEX_NIT] == FALSE))
            {
                UpdateNitAcquiredInfo(STATUS_TIME_OUT);
                ProcessNITTimeOut();
            }
        }
    }
}

static void ProcessBATTimeOut(void)
{
    /* Condition handles the case when BAT is loaded() from one front end and its
    is timed out from other front end (primary OR secondary).*/
    if ((IsAllBATAcquired() == TRUE) &&
        ((TRANSPORTSTREAM_IsManualTuneCalledByEPG() == FALSE) ||
        (f_si_table_load_status[SI_TABLE_INDEX_BAT] == FALSE)))
    {
        /*If SAT BAT is Acquired & IP is timing out, check for NIT Acquistion Info
          a) If NIT Acqstn status is SUCCESS, then notify SUCCESS.
          b) If NIT Acqstn status is TIMEOUT, then notify TimeOut */
        if ((IsPrimaryBATAcquired() == TRUE) &&
            (IsNITInfoAcquired() == TRUE))
        {
           if (IsNITAcquired() == TRUE)
           {
               NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_SUCCESS,
                   NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK);
           }
           else
           {
               NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_TIME_OUT,
                   NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK);
           }
        }
        /* If SAT BAT is TimedOut with IP Sucess, Notify SUCCESS */
        else if (IsPrimaryBATTimedOut() == TRUE)
        {
                    NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_SUCCESS,
                        NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK);
        }
    }
    else
    {
        /*Condition handles the case when BAT is timed out from both the front ends
        (primary AND secondary). In this case Engine notifies STATUS_TIME_OUT
        to Application.*/
        if (IsAllBATTimedOut() == TRUE)
        {
            NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_TIME_OUT,
                BAT_TABLE_ID_MASK);
        }
    }
}

static void ProcessNITTimeOut(void)
{
    STATUS status = ERROR;
    USHORT  num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    /*Table timeout is recived for the NIT table and client is also dependent on only
    NIT table. In this case Engine notifies STATUS_TIME_OUT to Application.*/
    if (IsClientDependsOnTableMask(SI_EVENT_MASK_NIT))
    {
        NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_TIME_OUT,
            NIT_TABLE_ID_MASK);
    }

    /*Table timeout is received for the NIT table and client is also dependent on both
    NIT  and BAT table. In hybrid mode, Engine notifies STATUS_TIME_OUT to Application if IP is also timedout */
    else if (IsClientDependsOnTableMask(SI_EVENT_MASK_BAT | SI_EVENT_MASK_NIT))
    {
        status = ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end);

        if (OK == status)
        {
            /* a)When NIT is timed out with only one frontend, OR
               b)When NIT & IP both are timed out, then irrespective of SAT BAT acquisition status, notify TIMEOUT to App */
            if ((1 == num_of_front_end) || (IsSecondaryBATTimedOut() == TRUE))
            {
                NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_TIME_OUT,
                    NIT_TABLE_ID_MASK);
            }
            else if ((num_of_front_end > 1) && (IsSecondaryBATAcquired() == TRUE))
            {
                /* When NIT is timed out, if IP BAT is acquired then, irrespective of SAT BAT acquisition
                    status notify STATUS_SUCCESS to App */
                    NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_SUCCESS,
                        NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK);
            }
        }
    }
}

#ifdef FEATURE_DRM_SUPPORT
/*
1.The status of the SAC creation will be synchronously queried by the application.
2.STB may use SGW(Secure Gate Way)for securing CMDC interactions.
3.If there is a SAC Failure, Engine need to notify it to EPG only if CMDC is behind SGW.
*/
static STATUS ProcessSubTableTimeOutOfSACFailure( _in_ USHORT bouquet_id )
{
    STATUS status = ERROR ;
    ULONG table_mask = 0;

    EPGE_DBG(("ProcessSubTableTimeOutOfSACFailure "));
    UpdateBatAcquiredInfo( bouquet_id, STATUS_TIME_OUT_SAC_FAILURE );

    if ( IsClientDependsOnTableMask(SI_EVENT_MASK_BAT | SI_EVENT_MASK_NIT ) &&
                                            ( FALSE == f_si_table_load_status[SI_TABLE_INDEX_BAT]) )
    {
        table_mask = ( NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK ) ;
    }
    /*Table timeout is recived for the NIT table and client is also dependent on only
    NIT table. In this case Engine notifies STATUS_TIME_OUT_SAC_FAILURE to Application.*/
    else if ( IsClientDependsOnTableMask( SI_EVENT_MASK_NIT) &&
                                            ( FALSE == f_si_table_load_status[SI_TABLE_INDEX_NIT] ) )
    {
        table_mask = NIT_TABLE_ID_MASK ;
    }

    EPGE_DBG(("ProcessSubTableTimeOutOfSACFailure table_mask = %u",table_mask));

    if ( table_mask != 0 )
    {
        status = OK ;
        NotifyServiceListUpdate( SOURCE_HOME_NETWORK, STATUS_TIME_OUT_SAC_FAILURE,
                                                                                                                        table_mask);
    }

    EPGE_DBG(("ProcessSubTableTimeOutOfSACFailure status = %u",status));
    return status ;
}
#endif
static void ProcessTimeRetrieved(_in_ void *payload)
{
    BOOLEAN si_notify = FALSE;
    LOCATOR serv_loc = {0};
    EIT_SCHED_DAYS num_sch_days = DAYS_0_3;
    PL_NEW_TDT_SUB_TABLE pl_new_tdt = {{0}};
    PL_NEW_TOT_SUB_TABLE pl_new_tot = {{{0}}, 0, 0};
    PL_TIME_RETRIEVED *pl_time_retrived = NULL;


    serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;

    if (payload != NULL)
    {
        pl_time_retrived = (PL_TIME_RETRIEVED *)payload;

        if ((pl_time_retrived->TimeFlag & GMT_TIME) == GMT_TIME)
        {
            ProcessNewTDT((void*) &pl_new_tdt, &si_notify);
            if ((si_notify == TRUE) && (NotifySITableChangeHandler != NULL))
            {
                NotifySITableChangeHandler((USHORT)TDT_TABLE_ID, &serv_loc, (USHORT)num_sch_days);
            }
        }
        if ((pl_time_retrived->TimeFlag & LOCAL_TIME) == LOCAL_TIME)
        {
            pl_new_tot.offset = pl_time_retrived->time_type.local_time - pl_time_retrived->time_type.gmt_time;
            ProcessNewTOT((void*) &pl_new_tot, &si_notify);
            if ((si_notify == TRUE) && (NotifySITableChangeHandler != NULL))
            {
                NotifySITableChangeHandler((USHORT)TOT_TABLE_ID, &serv_loc, (USHORT)num_sch_days);
            }
        }
    }
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

STATUS DVBSIM_FindNearestChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
_out_ SERVICE_CHANNEL_NUM *bat_chan_num, _out_ BOOLEAN *ch_found)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("DVBSIM_FindNearestChannelNumber"));

    status = SDBM_API_FindNearestChannelNumber (SDBMAdapter_GetHandle(), chan_num, bat_chan_num, ch_found,
        SDBM_BATDB);

    EPGE_DBG(("DVBSIM_FindNearestChannelNumber: status = %u",status ));
    EPGE_EXIT_DBG(("DVBSIM_FindNearestChannelNumber"));
    return status;
}

/*Function to get the index of new BAT ServiceList from BAT ServiceList array*/
static STATUS GetNewFilteredBroadcasterServiceList(_out_ UBYTE *serv_list_index)
{
    BOOLEAN serv_list_found = FALSE;
    STATUS  status          = ERROR;
    UBYTE   list_index      = 0;

    for(list_index =0; list_index < EPGE_MAX_FILTERED_BROADCASTER_LIST && !serv_list_found; list_index++)
    {
        if(!f_filtered_broadcaster_list[list_index].in_use)
        {
            *serv_list_index     = list_index;
            serv_list_found     = TRUE;
            status              = OK;
        }
    }
    return status;
}

static void ResetAllFilteredBroadcasterLists(void)
{
    UBYTE filter_list_index = 0;

    for(filter_list_index=0; (filter_list_index < EPGE_MAX_FILTERED_BROADCASTER_LIST) &&
        (f_filtered_broadcaster_list[filter_list_index].in_use); filter_list_index++)
    {
        f_filtered_broadcaster_list[filter_list_index].num_services = 0;
        f_filtered_broadcaster_list[filter_list_index].in_use       = FALSE;
    }

}


#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

static USHORT MapAppTableId(_in_ SITableID table_id)
{
    USHORT table_type = INVALID_TABLE_TYPE;

    switch (table_id)
    {
    case BAT_TABLE_ID:
       table_type = BAT;
        break;

    case NIT_TABLE_ID:
        table_type = NIT;
        break;

    case SDT_TABLE_ID:
        table_type = SDT;
        break;

    default:
        break;
    }
    return table_type;
}


static STATUS   UpdateLinkageDescInfo(_in_out_  LINKAGE_DESC_REQUEST_INFO* request_info)
    {
    STATUS  status      = ERROR;
    EPGE_DBG(("UpdateLinkageDescInfo: table_type: %u, linkage_type: %u", request_info->table_type, request_info->linkage_type));
    if (request_info != NULL)
        {
        switch(request_info->table_type)
            {
            case BAT_TABLE_ID:
                    request_info->table_type = BAT;
                    status = VIDEOGUARD_GetBouquetID(& (request_info->si_request_info.bouquet_id));
                    EPGE_DBG(("UpdateLinkageDescInfo: bouquet_id:  %u",request_info->si_request_info.bouquet_id));
        break;
            case NIT_TABLE_ID:
                    request_info->table_type = NIT;
                    status = ENGAPIStorageGetNetworkId(&(request_info->si_request_info.network_id));
                    EPGE_DBG(("UpdateLinkageDescInfo: network_id:  %u",request_info->si_request_info.network_id));
        break;

        default:
        break;
            }

    }
    EPGE_DBG(("UpdateLinkageDescInfo: return status is %u", status));
    return status;
}
static STATUS GetLinkageServiceList(_in_  LINKAGE_DESC_REQUEST_INFO* request_info , _out_ USHORT *srv_list_size)
            {
    STATUS  status      = ERROR;
    USHORT  num_linkage_desc_info = EPGE_DVBSIM_MAX_NUM_LINKAGE_SERVICES;

    AllocateBufferForLinkageServices();
    if (f_linkage_services)
    {
        EPGE_DBG(("GetLinkageServiceList: f_linkage_services is not NULL."));
        status = APIGetLinkageDescriptorEx(request_info, 0, &num_linkage_desc_info, f_linkage_services);
        EPGE_DBG(("GetLinkageServiceList: APIGetLinkageDescriptorEx status = %d num_linkage_desc_info = %d", status, num_linkage_desc_info));

                if (status == OK || status == STATUS_MORE_DATA_AVAILABLE)
                {
                    status = OK;
                    if (num_linkage_desc_info > EPGE_DVBSIM_MAX_NUM_LINKAGE_SERVICES)
                    {
                        num_linkage_desc_info = EPGE_DVBSIM_MAX_NUM_LINKAGE_SERVICES;
                    }
                    *srv_list_size = num_linkage_desc_info;
                }
                else
                {
                    EPGE_ERROR_DBG(("APIGetLinkageDescriptorEx status NOT OK"));
                }

            }
    EPGE_DBG(("GetLinkageServiceList: return status: %u *srv_list_size = %u", status,*srv_list_size));
    return status;
}

static void PVRModeEntry(void)
{
#ifdef FEATURE_CABLE_VOD
    GROUP_ID_REF group_id_ref = {0};
#endif

    /* Only for the first time after getting NIT-A notification reset the timer & trigger
    SGD.If SGD is triggered, PVR mode will be enabled after SGD complete/failure
    notification. Otherwise PVR mode will be enabled directly*/

    if (TRANSPORTSTREAM_IsManualTunePerformed())
    {
        DVBSIM_ResetPVRModeTimer();

        if (CLIENT_PerformSGDAfterManualTune() == TRUE)
        {
            EPGE_DBG(("ProcessNewNIT: NIT - Actual Notification. PerformSGDOnBootup"));


            /* Perform SGD Operation. Upon getting complete/failure notification
            start a timer. If timer expires before live tune call from EPG, enable
            PVR mode in timeout proc else if live tune happens before timer
            expiry, enable PVR mode in live tune
            Note : Timer will be started only in case of FEATURE_XTV_TWO_STEP_INIT
            . If FEATURE_XTV_TWO_STEP_INIT is not enabled, directly set PVR mode
            with XTV*/

#ifdef FEATURE_CABLE_VOD
            EPGE_DBG(("ProcessNewNIT: SGD is supported on Bootup. Trigger SGD"));
            ENGAPIGetVODGroupIDInfo(VOD_BARKER_TS, TRUE, &group_id_ref);
#endif
        }
        else
        {
            EPGE_DBG(("ProcessNewNIT: SGD is not supported on Bootup"));

#ifdef FEATURE_XTV_TWO_STEP_INIT
            DVBSIM_SetPVRModeTimer(LIVE_TUNE_TIMER_DELAY);
#else
            DVBSIM_EnablePVRModeEntry();
#endif
        }
    }
}

static void NotifySIToApplication(ULONG table_id)
{
    EIT_SCHED_DAYS num_sch_days = DAYS_0_3;
    LOCATOR serv_loc = {0};

    EPGE_ENTRY_DBG(("NotifySIToApplication"));

    if (NotifySITableChangeHandler != NULL)
    {
        if ( (f_si_table_load_status[SI_TABLE_INDEX_NIT] == TRUE) && (NIT_TABLE_ID == table_id) )
        {
            serv_loc.loc.srv_ref.original_network_id = f_nit_table_network_id ;

            NotifySITableChangeHandler((USHORT)NIT_TABLE_ID, &serv_loc, (USHORT)num_sch_days);
            EPGE_DBG(("NotifySIToApplication : NOTIFY NIT to EPG"));
        }
        else if(NIT_TABLE_ID == table_id)
        {
            EPGE_DBG(("NotifySIToApplication : NIT is not Loaded"));
        }

        if ( (f_si_table_load_status[SI_TABLE_INDEX_BAT] == TRUE) && (BAT_TABLE_ID == table_id) )
        {
            VIDEOGUARD_GetBouquetID(&(serv_loc.loc.srv_ref.original_network_id));

            NotifySITableChangeHandler((USHORT)BAT_TABLE_ID, &serv_loc, (USHORT)num_sch_days);
            EPGE_DBG(("NotifySIToApplication : NOTIFY BAT to EPG"));
        }
        else if(BAT_TABLE_ID == table_id)
        {
            EPGE_DBG(("NotifySIToApplication : BAT is not Loaded"));
        }
    }

    EPGE_EXIT_DBG(("NotifySIToApplication"));
}

static void NotifyServiceListNotification()
{
    ULONG table_mask = SI_EVENT_MASK_UNDEF;

    EPGE_ENTRY_DBG(("NotifyServiceListNotification"));

    table_mask = CLIENT_GetTableMaskForServiceListUpdation();

    if (table_mask == (SI_EVENT_MASK_NIT |SI_EVENT_MASK_BAT))
    {
        if ((IsAllBATAcquired() == TRUE) && (IsNITAcquired() == TRUE))
        {
            NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_SUCCESS,
                NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK);
        }
        else
        {
            EPGE_DBG(("NotifyServiceListNotification : NIT/BAT not Loaded : NIT[%d] BAT status[%d]",
                f_si_table_load_status[SI_TABLE_INDEX_NIT], f_si_table_load_status[SI_TABLE_INDEX_BAT]));
        }
    }
    else if (table_mask == SI_EVENT_MASK_NIT)
    {
        /*Checks for NIT acquisition status*/
        if (IsServiceListNotifyOnNIT() == TRUE)
        {
            NotifyServiceListUpdate(SOURCE_HOME_NETWORK, STATUS_SUCCESS,
                NIT_TABLE_ID_MASK);
        }
        else
        {
            EPGE_DBG(("NotifyServiceListNotification : NIT not loaded."));
        }
    }
    EPGE_EXIT_DBG(("NotifyServiceListNotification"));
}

static void NotifySIAfterSGD(void)
{
    EPGE_ENTRY_DBG(("NotifySIAfterSGD"));

    NotifyServiceListNotification();
    NotifySIToApplication(NIT_TABLE_ID);
    NotifySIToApplication(BAT_TABLE_ID);

    /*NIT & BAT notified to EPG. Reset the flag*/
    f_notify_si_after_SGD = FALSE;

    EPGE_EXIT_DBG(("NotifySIAfterSGD"));
}

/* Trigger last SI Table Event to Application */
void DVBSIM_TriggerLastSITableNotification(ULONG table_id)
{
    NotifySIToApplication(table_id);
}

/* Description : Trigger last ServiceList Event to Application */
void DVBSIM_TriggerLastServiceListNotification(void)
{
    NotifyServiceListNotification();
}

static XSTATUS PVRModeTimeOutProc(_in_ TIMEUTIL_TIMER *timer)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = DVBSIM_EnablePVRModeEntry();
    f_notify_si_after_SGD = FALSE;

    return xstatus;
}

/*Method updates the global variable(f_bat_notification_info) w.r.t input params*/
static void UpdateBatAcquiredInfo(_in_ USHORT bouquet_id,
    _in_ SERVICE_LIST_STATUS srv_list_status)
{
    STATUS status = ERROR;
    USHORT card_bouquet_id = 0;
    USHORT  num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    status = ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end);
    status |= VIDEOGUARD_GetBouquetID(&card_bouquet_id);

    if (status == OK)
    {
        /*Here the second condition check is to set the f_bat_notification_info to Primary when there
        is only one front end irrespective of the box type i.e. there can be a condition when the
        box supports the hybrid mode(FEATURE_HYBRID_SERVICE_LIST is enabled) but currently
        it's selected to support only for one front end which can be anything. So at that time
        irespective of the front end we update the global variable with primary front end type only.
        Example :- Box is hybrid box but currently supported front end is IP. So even though IP
        front end is treated as secondary for the hybrid.box but as currently only one front end
        is supported so will treat the IP as Primary front end only.*/
        if ((card_bouquet_id == bouquet_id) || (num_of_front_end == 1))
        {
            if (srv_list_status == STATUS_SUCCESS)
            {
                /*Check whether primary BAT was timed out earlier and if YES then clear it that
                information as now you got the primary BAT success notification.*/
                if ((IsPrimaryBATTimedOut() == TRUE))
                {
                    f_bat_notification_info &=  ~BAT_ACQUIRED_MASK_PRIMARY_TIMEOUT;
                }
                f_bat_notification_info = f_bat_notification_info | BAT_ACQUIRED_MASK_PRIMARY;
            }
            else if (srv_list_status == STATUS_TIME_OUT)
            {
                /*Check whether primary BAT was sucsess earlier and if YES then clear it that
                information as now you got the primary BAT timed out notification.*/
                if (IsPrimaryBATAcquired() == TRUE)
                {
                    f_bat_notification_info &=  ~BAT_ACQUIRED_MASK_PRIMARY;
                }
                f_bat_notification_info = f_bat_notification_info | BAT_ACQUIRED_MASK_PRIMARY_TIMEOUT;
            }
            else if ( srv_list_status == STATUS_TIME_OUT_SAC_FAILURE )
            {
                f_bat_notification_info = f_bat_notification_info | BAT_ACQUIRED_MASK_TIMEOUT_SAC_FAILURE;
            }
        }
#ifdef FEATURE_HYBRID_SERVICE_LIST
        /*Here the first condition check is only for safty pupose which assures that global variable
        f_bat_notification_info will be updated with secondary BAT acquired information only when
        the box current mode is hybrid(supportes more then 1 front ends)*/
        else if ((num_of_front_end > 1)
            && (bouquet_id == (card_bouquet_id + VIDEOGUARD_GetBouquetOffsetForHybrid())))
        {
            if (srv_list_status == STATUS_SUCCESS)
            {
                /*Check whether secondary BAT was timed out earlier and if YES then clear it that
                information as now you got the secondary BAT success notification.*/

                if (IsSecondaryBATTimedOut() == TRUE)
                {
                    f_bat_notification_info &=  ~BAT_ACQUIRED_MASK_SECONDARY_TIMEOUT;
                }
                f_bat_notification_info = f_bat_notification_info | BAT_ACQUIRED_MASK_SECONDARY;
            }
            else if (srv_list_status == STATUS_TIME_OUT)
            {
                /*Check whether secondary BAT was sucsess earlier and if YES then clear it that
                information as now you got the secondary BAT timed out notification.*/
                if (IsSecondaryBATAcquired() == TRUE)
                {
                    f_bat_notification_info &=  ~BAT_ACQUIRED_MASK_SECONDARY;
                }
                f_bat_notification_info = f_bat_notification_info | BAT_ACQUIRED_MASK_SECONDARY_TIMEOUT;
            }
        }
#endif /*FEATURE_HYBRID_SERVICE_LIST*/
    }
}

void DVBSIM_NotifyServiceListUpdateOnONSUpdate(_in_ USHORT status)
{
    if (NotifyTMSServiceListUpdateHandler != NULL)
    {
        NotifyTMSServiceListUpdateHandler(SOURCE_OTHER_NETWORK, status, 0);
    }
    else
    {
        EPGE_DBG(("NotifyTMSServiceListUpdateHandler handler is not registered "));
    }

    if (NotifyServiceListUpdateHandler != NULL)
    {
        NotifyServiceListUpdateHandler(SOURCE_OTHER_NETWORK, status, 0);
    }
    else
    {
        EPGE_DBG(("NotifyServiceListUpdate : handler is not registered "));
    }
}


/*Method notifies Event list updatation to Application */
 static void NotifyEventListUpdate(void)
{
    EPGE_DBG(("NotifyEventListUpdate"));


    if (NotifyTMSScheduleUpdateHandler != NULL)
    {
        NotifyTMSScheduleUpdateHandler();
    }
    else
    {
       EPGE_ERROR_DBG(("NotifyEventListUpdate handler is not registered"));
    }

}

/*Method notifies service list updatation to Application with valid source and status and table_mask values
which are defined in SERVICE_LIST_SOURCE & SERVICE_LIST_STATUS & TABLE_ID_MASK enums respectivly*/
 static void NotifyServiceListUpdate(_in_ ULONG source, _in_ ULONG status,
    _in_ ULONG table_mask)
{
    EPGE_DBG(("NotifyServiceListUpdate: source[%u] status[0x%x] table_mask[0x%x]",
        source, status, table_mask));

    if ( (SOURCE_HOME_NETWORK == source ) && (STATUS_SUCCESS == status ))
    {
        SDBM_API_PopulateServiceDeliveryDescriptorTag( SDBM_BATDB ) ;
    }

    if (NotifyTMSServiceListUpdateHandler != NULL)
    {
        NotifyTMSServiceListUpdateHandler(source, status, table_mask);
    }
    else
    {
       EPGE_ERROR_DBG(("NotifyTMSServiceListUpdateHandler handler is not registered"));
    }

    /* Ulive01713508 */
    /* NOTE: If a service list timeout notification or success with service list size as 0 comes
    from one frontend(let say IP)after a success notification of other frontend(let say SAT),
    EPGE will not notify any service list notification to Application even though APIManualTune
    call is initiated by Application. When this needs to be handled, we should not reset
    f_is_manual_tune_called_by_epg blindly. Currently it does not impact as OK button is not
    shown to user for secondary front end. However still we need to cover this usecase for future. */


    if (NotifyServiceListUpdateHandler != NULL)
    {
        TRANSPORTSTREAM_UpdateManualTuneCalledByEPG(FALSE);
        EPGE_IPC_MILESTONE_DBG(("IPCMSB7 NOTIFY SERVICE LIST TO EPG"));

        NotifyServiceListUpdateHandler(source, status, table_mask);


    /* CQ1720666: We should not notify Timeout notification to EPG after one success/Timeout
         notification. So only we are updating f_sub_table_timout_notified with TRUE for
         SOURCE_HOME_NETWORK on any notification to EPG. */
    /*This is required for mandatory tables(NIT,BAT), not required for SDT*/
        if ((source == SOURCE_HOME_NETWORK) && (table_mask != SDT_ALL_TABLE_ID_MASK))
        {
            f_sub_table_timout_notified = TRUE;
        }
    }
    else
    {
       EPGE_ERROR_DBG(("NotifyServiceListUpdate : handler is not registered"));
    }
}

#ifdef FEATURE_HYBRID_SERVICE_LIST
/*Function returns deliver tag based on the srv_delivery_type */
static UBYTE GetDeliveryTag(_in_ SERVICE_DELIVERY_TYPE srv_delivery_type)
{
    UBYTE delivery_tag = 0;

    switch(srv_delivery_type)
    {
        case SERVICE_DELIVERY_TYPE_SAT:
            delivery_tag = SATELLITE_DELIVERY_TAG;
            break;
        case SERVICE_DELIVERY_TYPE_CABLE:
            delivery_tag = CABLE_DELIVERY_TAG;
            break;
        case SERVICE_DELIVERY_TYPE_TERRESTRIAL:
            delivery_tag = TERRESTRIAL_DELIVERY_TAG;
            break;
        case SERVICE_DELIVERY_TYPE_TERRESTRIAL2:
            delivery_tag = T2_TERRESTRIAL_DELIVERY_TAG;
            break;

        case SERVICE_DELIVERY_TYPE_ISDB_TERRESTRIAL:
            delivery_tag = ISDBTb_DELIVERY_TAG;
            break;

        case SERVICE_DELIVERY_TYPE_IP:
            delivery_tag = IP_DELIVERY_TAG;
            break;
        default:
            break;
    }
    return delivery_tag;
}
#endif
#if ((defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST))
/* Method checks the deliver type of the service and if it's SERVICE_DELIVERY_TYPE_IP then
it sets the epg_info flag to "NON_RECORDABLE_MASK" */
static STATUS SetEPGInfoBitsForOTTIPService(_in_ LOCATOR *serv_locator,
    _out_ UBYTE *epg_info, _in_ USHORT *info_buffer_length)
{
    STATUS status = ERROR;
    BOOLEAN ch_found = FALSE;
    USHORT serv_index = INVALID_INDEX;
    EPG_SERVICE_INFO serv_info = {{0}};

    SDBM_API_IsServiceRefIsInDb(SDBMAdapter_GetHandle(), serv_locator, &ch_found, &serv_index, SDBM_BATDB);
    if (ch_found == TRUE)
    {
        DVBSIM_GetEPGServiceInfoAtIndex(serv_index, &serv_info);
        if (serv_info.hybrid_serv_info.delivery_type == SERVICE_DELIVERY_TYPE_IP)
        {
            /*Setting buffer length to MAX_NUM_EPG_INFO_BYTES*/
            *info_buffer_length = MAX_NUM_EPG_INFO_BYTES;

            /* Setting epg_info bit to NON_RECORDABLE_MASK, as the service
                is IP service and for IP service PVR functionality is not allowed. */
            epg_info[0] = epg_info[0] | NON_RECORDABLE_MASK;
            status = OK;
        }
        else
        {
            status = ERROR;
        }
    }
    return status;
}
#endif /*(defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST)*/

static BOOLEAN IsClientDependsOnTableMask(ULONG table_mask)
{
    BOOLEAN is_depended = FALSE;

    EPGE_DBG(("IsClientDependsOnTable : Input : table_mask[%d]", table_mask));

    if (table_mask == CLIENT_GetTableMaskForServiceListUpdation())
    {
        is_depended = TRUE;
    }

    EPGE_DBG(("IsClientDependsOnTable : returned : is_depended[%d]", is_depended));
    return is_depended;
}

/*Method tells whether BATs are timed out or not.
NOTE : 1. If APIManualTune is called by EPG, and any one of the BAT is timed out then method
returns TRUE.
2. This method should be used only for the BAT, NIT and Service List Notifications,cannot be used
else where as it is dependent on the manual tune flow.*/
static BOOLEAN IsAllBATTimedOut(void)
{
    BOOLEAN is_bat_timed_out = FALSE;
    STATUS status = ERROR;
    USHORT  num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    status = ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end);

    if (status == OK)
    {
        if (num_of_front_end > 1)
        {
            /*If APIManualTune is called by EPG, and any one of the BAT is timed out */
            if ((TRANSPORTSTREAM_IsManualTuneCalledByEPG() == TRUE) &&
                (IsPrimaryBATTimedOut() == TRUE))
            {
                is_bat_timed_out = TRUE;
            }
            /*If APIManualTune is called by Engine, and both the BATs are timed out */
            else if ((IsPrimaryBATTimedOut() == TRUE) && (IsSecondaryBATTimedOut() == TRUE))
            {
                is_bat_timed_out = TRUE;
            }
            EPGE_DBG(("f_si_table_load_status[BAT] %d, f_si_table_load_status[NIT] %d",f_si_table_load_status[SI_TABLE_INDEX_BAT],f_si_table_load_status[SI_TABLE_INDEX_NIT]));
        }
        /*System supports only one front end, and for which BATs is timed out.*/
        else if ((num_of_front_end == 1) &&
            (IsPrimaryBATTimedOut() == TRUE))
       {
            is_bat_timed_out = TRUE;
        }
    }

    EPGE_DBG(("IsAllBATTimedOut : returned : is_bat_timed_out[%d]", is_bat_timed_out));
    return is_bat_timed_out;
}

/*Method tells whether BATs are aquired or not.
NOTE : If APIManualTune is called by EPG, and any one of the BAT is aquired then method
returns TRUE.
2. This method should be used only for the BAT, NIT and Service List Notifications,cannot be used
else where as it is dependent on the manual tune flow.*/
static BOOLEAN IsAllBATAcquired(void)
{
    BOOLEAN is_bat_acquired = FALSE;
    STATUS status = ERROR;
    USHORT  num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    status = ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end);
    if (status == OK)
    {
        if (num_of_front_end > 1)
        {
            /*If APIManualTune is called by EPG, and any one of the BAT is acquired with
            status sucesss*/
            if ((TRANSPORTSTREAM_IsManualTuneCalledByEPG() == TRUE) &&
                ((IsPrimaryBATAcquired() == TRUE)|| (IsSecondaryBATAcquired() == TRUE)))
            {
                is_bat_acquired = TRUE;
            }
#ifdef FEATURE_HYBRID_SERVICE_LIST
            /*If APIManualTune is called by Engine, and both the BATs are aquired
            A. Both the BATs are aquired with status Sucess.
            B. Primary BAT aquired with status Sucess and secondary BAT aquired with status Time out.
            C Primary BAT aquired with status Time out and secondary BAT aquired with status Sucess*/
            else if (((IsPrimaryBATAcquired() == TRUE) && (IsSecondaryBATAcquired() == TRUE)) ||
                     ((IsPrimaryBATAcquired() == TRUE) && (IsSecondaryBATTimedOut() == TRUE))||
                     ((IsPrimaryBATTimedOut() == TRUE)&& (IsSecondaryBATAcquired() == TRUE)))
#else
            /* If Single BAT contains both front end's service list,
             * there is no secondary BAT acquisation.
             */
            else if (IsPrimaryBATAcquired() == TRUE)
#endif /* FEATURE_HYBRID_SERVICE_LIST */
            {
                is_bat_acquired = TRUE;
            }
        }
        /*System supports only one front end, and for which BATs is acquired.*/
        else if ((num_of_front_end == 1) && (IsPrimaryBATAcquired() == TRUE))
        {
            is_bat_acquired = TRUE;
        }
    }

    EPGE_DBG(("IsAllBATAcquired : returned : is_bat_acquired[%d]", is_bat_acquired));

    return is_bat_acquired;
}

/*Method tells whether service list needs to notify or not.
NOTE :-This method should be used only for the BAT, NIT and Service List Notifications,
cannot be used else where as it is dependent on the manual tune flow.*/
static BOOLEAN IsServiceListNotifyOnNIT(void)
{
    BOOLEAN notify = FALSE;
    STATUS status = ERROR;
    USHORT  num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    status = ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end);
    if ((status == OK) && (IsNITAcquired() == TRUE))
    {
        /*If number of frontend is only one OR API manual tune is called by EPG then notify status
        is made true as the status of IsNITAcquired is already checked in above condition.
        NOTE:- NIT Acquired is true either  when new NIT notification (ProcessNewNIT) comes OR
        service list acquisition comes (EV_SERVICE_LIST_ACQUISITION_STATUS) when IP is the only front end configured */
        if ((num_of_front_end == 1) ||(TRANSPORTSTREAM_IsManualTuneCalledByEPG() == TRUE))
        {
            notify = TRUE;
        }
        else
        {
            /*If number of frontends are more then one or manual tune call is not called by EPG,
            then we check whether the BAT is aquired for secondary front end or not
            NOTE:- BAT condition is cehcked becoz for currently for secondary frontend we wont get
            the NIT notification.*/
            if ((IsSecondaryBATAcquired() == TRUE) || (IsSecondaryBATTimedOut() == TRUE))
            {
                notify = TRUE;
            }
        }
    }

    EPGE_DBG(("IsServiceListNotifyOnNIT : returned : notify[%d]", notify));

    return notify;
}

/*Method tell whether service belongs to broadcater network or not*/
static BOOLEAN IsBroadcasterNetworkService(_in_ USHORT given_nw_id)
{
    STATUS status = ERROR;
    UBYTE count = 0;
    USHORT *nw_ids = NULL;
    UBYTE no_of_nw_ids = 0;
    USHORT nv_nw_id = 0;
    USHORT test_nw_id = 0;
    BOOLEAN is_brodcaster_nw_srv = FALSE;

    status = STORAGE_GetBroadcasterNetworkID(&nv_nw_id);
    if (status == OK)
    {
        status = CLIENT_GetTestNetworkId(&test_nw_id);
        if ((status == OK) && (nv_nw_id == test_nw_id))
        {
            /*Condition checks the n/w id value with test_network_id */
            if (test_nw_id == given_nw_id)
            {
                is_brodcaster_nw_srv = TRUE;
            }
        }
        else
        {
            status = CLIENT_GetBroadcasterNetworkIdList(&nw_ids, &no_of_nw_ids);
             if (status == OK)
            {
                for(count = 0; count < no_of_nw_ids; count++)
                {
                    /*Condition checks the n/w id value with client network id list*/
                    if ((nw_ids[count] != 0) && (nw_ids[count] == given_nw_id))
                    {
                        is_brodcaster_nw_srv = TRUE;
                        break;
                    }
                    /*Condition checks the n/w id value with RAM cached value f_nit_table_network_id */
                    else if ((nw_ids[count] == 0) && (given_nw_id == f_nit_table_network_id))
                    {
                        is_brodcaster_nw_srv = TRUE;
                        break;
                    }
                }
            }
        }
    }

    return is_brodcaster_nw_srv;
}

static BOOLEAN IsScheduleForEITAllowed(_in_ SERVICE_REF *serv_ref)
{
    BOOLEAN schedule_eit = TRUE;

    if (FALSE == CLIENT_IsEITEnabledForThirdPartyServicesInBouquet())
    {
        if (FALSE == IsBroadcasterNetworkService(serv_ref->original_network_id))
        {
            schedule_eit = FALSE;
            EPGE_DBG(("IsScheduleForEIT:not scheduling EIT for 3rd party service"));
        }
    }

    EPGE_DBG(("IsScheduleForEITAllowed returns %d",schedule_eit));
    return schedule_eit;
}

void ENGAPIDvbSimRegisterPATNotifyCallback( _in_ PAT_NOTIFICATION_CALLBACK clbk)
{
    EPGE_ENTRY_DBG(("ENGAPIDvbSimRegisterPATNotifyCallback"));
    f_pat_notify_callback =  clbk;
    EPGE_EXIT_DBG(("ENGAPIDvbSimRegisterPATNotifyCallback"));
}

void DVBSIM_ProcessNewPat( void* payload )
{
    PL_NEW_PAT_SUB_TABLE* pld = (PL_NEW_PAT_SUB_TABLE*)payload;

    if ( f_pat_notify_callback != NULL )
    {
        EPGE_DBG(("DVBSIM_ProcessNewPat ts_id:%d, version:%d",pld->transport_stream_id, pld->version ));
        f_pat_notify_callback(pld->transport_stream_id, pld->version);
    }
}

static void GetTableIdMask(_out_ TABLE_ID_MASK *table_id_mask)
{
    if (table_id_mask != NULL)
    {
        if (CLIENT_GetTableMaskForServiceListUpdation() ==
                (SI_EVENT_MASK_NIT |SI_EVENT_MASK_BAT))
        {
            *table_id_mask = (NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK);
        }
        else if (CLIENT_GetTableMaskForServiceListUpdation() ==
                (SI_EVENT_MASK_NIT))
        {
            *table_id_mask = NIT_TABLE_ID_MASK;
        }
    }
}

static void RefereshDBOnBrodcasterUpdate(void)
{
    DB_REFRESH_INFO *db_refresh_info = NULL;
    USHORT count = 0;
    USHORT no_of_elements = 0;

    /*Blocked Db needs to be refresh by default and Favouroites/profiles Db's will be
    refreshed based on project(client define) requirement*/
    BLOCKED_RefreshBlockedOnBroadcasterUpdate();

    if ((OK == CLIENT_GetDbRefreshInfoOnBraodcasterUpdate(&db_refresh_info, &no_of_elements))
            && (no_of_elements > 0) && (db_refresh_info != NULL))
    {
        for (count = 0; count < no_of_elements; count++)
        {
            switch(db_refresh_info[count].list_source_type)
            {
                case SERVICE_LIST_SOURCE_TYPE_FAVOURITE:
                    ENGAPIFavouritesRefreshFavouriteServiceList(
                        LIST_REFRESH_ON_BROADCASTER_SERVICES_UPDATE,db_refresh_info[count].defragment);
                    break;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
                case SERVICE_LIST_SOURCE_TYPE_PROFILE_SERVICE:
                    /*No defragmentation for profile DB*/
                    ENGAPIProfileRefreshServiceList(LIST_REFRESH_ON_BROADCASTER_SERVICES_UPDATE);
                    break;
#endif
                default:
                    break;
            }
        }
    }
}

static void UpdateNitAcquiredInfo(_in_ SERVICE_LIST_STATUS srv_list_status)
{
    if (srv_list_status == STATUS_SUCCESS)
    {
        f_nit_notification_info = NIT_ACQUIRED;
    }
    else if (srv_list_status == STATUS_TIME_OUT)
    {
        f_nit_notification_info = NIT_TIMEDOUT;
    }
}

static BOOLEAN IsPrimaryBATAcquired(void)
{
    BOOLEAN is_acquired = FALSE;

    is_acquired = ((f_bat_notification_info & BAT_ACQUIRED_MASK_PRIMARY)
                                        == BAT_ACQUIRED_MASK_PRIMARY)? TRUE:FALSE;
    EPGE_DBG(("IsPrimaryBATAcquired returns %d",is_acquired));

    return is_acquired;
}

static BOOLEAN IsSecondaryBATAcquired(void)
{
    BOOLEAN is_acquired = FALSE;

    is_acquired = ((f_bat_notification_info & BAT_ACQUIRED_MASK_SECONDARY)
                                            == BAT_ACQUIRED_MASK_SECONDARY)? TRUE:FALSE;
    EPGE_DBG(("IsSecondaryBATAcquired returns %d",is_acquired));

    return is_acquired;
}

static BOOLEAN IsPrimaryBATTimedOut(void)
{
    BOOLEAN is_timed_out = FALSE;

    is_timed_out = ((f_bat_notification_info & BAT_ACQUIRED_MASK_PRIMARY_TIMEOUT)
                                            == BAT_ACQUIRED_MASK_PRIMARY_TIMEOUT)? TRUE:FALSE;
    EPGE_DBG(("IsPrimaryBATTimedOut returns %d",is_timed_out));

    return is_timed_out;
}

static BOOLEAN IsSecondaryBATTimedOut(void)
{
    BOOLEAN is_timed_out = FALSE;

    is_timed_out =((f_bat_notification_info & BAT_ACQUIRED_MASK_SECONDARY_TIMEOUT)
                                            == BAT_ACQUIRED_MASK_SECONDARY_TIMEOUT)? TRUE:FALSE;
    EPGE_DBG(("IsSecondaryBATTimedOut returns %d",is_timed_out));

    return is_timed_out;
}

static BOOLEAN IsNITAcquired(void)
{
    BOOLEAN is_acquired = FALSE;

    is_acquired = (f_nit_notification_info == NIT_ACQUIRED)? TRUE:FALSE;
    EPGE_DBG(("IsNITAcquired returns %d",is_acquired));

    return is_acquired;
}

static BOOLEAN IsNITTimedOut(void)
{
    BOOLEAN is_timed_out = FALSE;

    is_timed_out = (f_nit_notification_info == NIT_TIMEDOUT)? TRUE:FALSE;
    EPGE_DBG(("IsNITTimedOut returns %d",is_timed_out));

    return is_timed_out;
}

static BOOLEAN IsNITInfoAcquired(void)
{
    BOOLEAN is_info_acquired = FALSE;

    if ((IsNITAcquired() == TRUE) || (IsNITTimedOut() == TRUE))
    {
        is_info_acquired = TRUE;
    }
    EPGE_DBG(("IsNITInfoAcquired returns %d ",is_info_acquired));

    return is_info_acquired;
}

BOOLEAN IsHomeNetworkService(SERVICE_REF *service_ref)
{
    USHORT *nw_ids = NULL;
    UBYTE no_of_nw_ids = 0;
    BOOLEAN is_home_network = FALSE;
    UBYTE i = 0;

    if (OK == CLIENT_GetBroadcasterNetworkIdList(&nw_ids,&no_of_nw_ids))
    {
        for (i = 0; i < no_of_nw_ids; i ++)
        {
            if (service_ref->original_network_id == nw_ids[i])
            {
                is_home_network = TRUE;
                break;
            }
        }
    }

    return (is_home_network);
}

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
STATUS ENGAPIDvbSimGetAssociatedDeliveryType(SERVICE_REF *service_ref, UBYTE *delivery_type)
{
        STATUS ret_status = NOT_OK;
        EPGE_ENTRY_DBG("ENGAPIDvbSimGetAssociatedDeliveryType");
        if((service_ref != NULL) && (delivery_type != NULL))
        {
            ret_status = SDBM_API_GetAssociatedDeliveryType(service_ref, delivery_type, SDBM_BATDB);
            EPGE_DBG(("ENGAPIDvbSimGetAssociatedDeliveryType ret_status : %d ,  delivery_type : %d ",ret_status , delivery_type));
        }
        else
        {
            EPGE_ERROR_DBG(("NULL input parameters (service_ref or  *delivery_type "));
        }
        EPGE_EXIT_DBG("ENGAPIDvbSimGetAssociatedDeliveryType");
        return ret_status;
}
#endif

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
void DVBSIM_OWRRCDataChanged(void)
{
    NotifyServiceListUpdate(SOURCE_SKIP_SERVICE_LIST, STATUS_UPDATE, NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK);
}
#endif /*FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS*/

static STATUS GetDCSSLNBScanData(_out_ DCSS_LNB_SCAN_DATA *dcss_lnb_scan_data)
{
    STATUS status = ERROR;
    UBYTE bytes_to_skip = 0;
    UBYTE buffer[DCSS_SCAN_NIT_LINKAGE_LEN] = {0};
    USHORT length = DCSS_SCAN_NIT_LINKAGE_LEN;
    LOCATOR serv_locator = {0};
    UBYTE table_type = TABLE_TYPE_NIT;
    UBYTE linkage_type = 0;

    status = CLIENT_GetLinkageTypePerFeature(table_type, LINKAGE_DESC_DATA_DCSSLNBREPROGRAMSCAN, &linkage_type);
    if (OK == status)
    {
        status = ENGAPIDvbSimGetLinkageService(table_type, linkage_type, buffer, &length, &serv_locator);

        if (OK == status)
        {
            /* migration ID */
            dcss_lnb_scan_data->migration_Id = *(buffer + bytes_to_skip);
            bytes_to_skip += sizeof(UBYTE);

            /* NIT  PID ID*/
            memcpy_s(&(dcss_lnb_scan_data->nit_pid), sizeof(USHORT), (buffer + bytes_to_skip), sizeof(USHORT));
            bytes_to_skip += sizeof(USHORT);
            APPBASE_ChangeEndianShort(&(dcss_lnb_scan_data->nit_pid));

            dcss_lnb_scan_data->test_TS.ts_delivery_descriptor.tag = 0;

            /* frequency */
            memcpy_s(&(dcss_lnb_scan_data->test_TS.ts_delivery_descriptor.network.satellite.frequency), sizeof(ULONG), (buffer + bytes_to_skip), sizeof(ULONG));
            bytes_to_skip += sizeof(ULONG);
            APPBASE_ChangeEndianLong(&(dcss_lnb_scan_data->test_TS.ts_delivery_descriptor.network.satellite.frequency), sizeof(ULONG));

            /* symbol_rate */
            memcpy_s(&(dcss_lnb_scan_data->test_TS.ts_delivery_descriptor.network.satellite.symbol_rate), sizeof(ULONG), (buffer + bytes_to_skip), sizeof(ULONG));
            bytes_to_skip += sizeof(ULONG);
            APPBASE_ChangeEndianLong(&(dcss_lnb_scan_data->test_TS.ts_delivery_descriptor.network.satellite.symbol_rate), sizeof(ULONG));

            /* orbital_position */
            memcpy_s(&(dcss_lnb_scan_data->test_TS.ts_delivery_descriptor.network.satellite.orbital_position), sizeof(ULONG), (buffer + bytes_to_skip), sizeof(USHORT));
            bytes_to_skip += sizeof(USHORT);
            APPBASE_ChangeEndianShort(&(dcss_lnb_scan_data->test_TS.ts_delivery_descriptor.network.satellite.orbital_position));

            /* modulation */
            dcss_lnb_scan_data->test_TS.ts_delivery_descriptor.network.satellite.modulation = *(buffer + bytes_to_skip);
            bytes_to_skip += sizeof(UBYTE);

            /* FEC_inner */
            dcss_lnb_scan_data->test_TS.ts_delivery_descriptor.network.satellite.FEC_inner =*(buffer + bytes_to_skip);
            bytes_to_skip += sizeof(UBYTE);

            /* west_east_flag */
            dcss_lnb_scan_data->test_TS.ts_delivery_descriptor.network.satellite.west_east_flag = *(buffer + bytes_to_skip);
            bytes_to_skip += sizeof(UBYTE);

            /* polarisation */
            dcss_lnb_scan_data->test_TS.ts_delivery_descriptor.network.satellite.polarisation = *(buffer + bytes_to_skip);
            bytes_to_skip += sizeof(UBYTE);

            /* NIT timeout */
            dcss_lnb_scan_data->nit_time_out = *(buffer + bytes_to_skip);
            bytes_to_skip += sizeof(UBYTE);

            /* TP/TS ID */
            dcss_lnb_scan_data->tp_id = *(buffer + bytes_to_skip);
            bytes_to_skip += sizeof(UBYTE);
            f_test_ts_id = dcss_lnb_scan_data->tp_id;

            if(length == DCSS_SCAN_NIT_LINKAGE_LEN)
            {
                dcss_lnb_scan_data->force_migration_status = *(buffer + bytes_to_skip);
                bytes_to_skip += sizeof(UBYTE);
            }
            EPGE_DBG(("GetDCSSLNBScanData : migration_Id=%d, nit_pid=0x%x,nit_time_out=%d",dcss_lnb_scan_data->migration_Id,dcss_lnb_scan_data->nit_pid,dcss_lnb_scan_data->nit_time_out));
        }
    }
    return status;
}

static STATUS TuneToStartUpTs(BOOLEAN save_migration_data)
{
    STATUS    status = OK;
    TRANSPORT_STREAM transport_stream  = {0};
    ULONG     front_end_type = INVALID_FRONTEND;
    STORAGE_DCSS_LNB_INFO lnb_info = {0};
    USHORT locked_ts_index = 0;

    EPGE_DBG(("TuneToStartUpTs: scan_status = %d",save_migration_data));
    DCSSClearTimer();
    if(save_migration_data == TRUE)
    {
        lnb_info.nit_pid  = f_dcss_lnb_scan_data.nit_pid;
        lnb_info.migration_id = f_dcss_lnb_scan_data.migration_Id;
        status = STORAGE_API_PutDCSSStatusInfo(&lnb_info);
        EPGE_DBG(("TuneToStartUpTs: STORAGE_API_PutDCSSStatusInfo: status = %d",status));
    }

    f_notify_si_after_DCSS_LNB_reprogram_scan = FALSE;
    f_DCSS_LNB_reprogram_scan_state = DCSS_LNB_REPROGRAM_SCAN_STATE_COMPLETE;

    status = ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);

    status |= NetworkSearch_GetLockedTSIndex(front_end_type,&locked_ts_index);

    status |= TRANSPORTSTREAM_GetTSInfoForIndex(locked_ts_index,front_end_type,&transport_stream);

    status |= TRANSPORTSTREAM_TuneToTransportStream(TUNER_0, &transport_stream, FALSE);

    DVBSIM_SetBATFlushInfo(TRUE);

    return status;
}

static void HandleDCSSLNBReprogramScanComplete(void)
{
    if(NotifyDCSSScanStatusHandler != NULL)
    {
        EPGE_DBG(("HandleDCSSLNBReprogramScanComplete: Notifying PMM"));
        NotifyDCSSScanStatusHandler();
    }
    if(f_DCSS_LNB_reprogram_scan_state == DCSS_LNB_REPROGRAM_SCAN_STATE_COMPLETE)
    {
        ENGAPIStreamEnableStreams(TRUE, E_XREC_ERR_REASON_OK, XPVR_ENABLED_TYPE_RECORD_PLAY);
    }
    f_DCSS_LNB_reprogram_scan_state = DCSS_LNB_REPROGRAM_SCAN_STATE_NONE;
    f_notify_si_after_DCSS_LNB_reprogram_scan = FALSE;
}

static STATUS DCSSScanTimeOutProc(_in_ TAG user_data)
{
    f_DCSS_scan_timer = INVALID_TIMER_ID;
    TuneToStartUpTs(FALSE);
}

static void DCSSClearTimer(void)
{
    EPGE_DBG(("DCSSClearTimer(): f_DCSS_scan_timer [%u]", f_DCSS_scan_timer));
    if (f_DCSS_scan_timer != INVALID_TIMER_ID)
    {
        TIMERUTIL_StopTimer(f_DCSS_scan_timer);
        f_DCSS_scan_timer = INVALID_TIMER_ID;
    }
    EPGE_DBG(("DCSSClearTimer(): f_DCSS_scan_timer = %d", f_DCSS_scan_timer));
}

static DCSS_LNB_REPROGRAM_METHOD GetDCSSLNBMigrationStrategy (void)
{
    STATUS status = NOT_OK;
    UBYTE migration_id_nvram = 0;
    USHORT dcss_pid_nvram = 0;
    DCSS_LNB_REPROGRAM_METHOD strategy = DCSS_LNB_REPROGRAM_METHOD_NONE;

    memset_s(&f_dcss_lnb_scan_data, sizeof(DCSS_LNB_SCAN_DATA), 0, sizeof(DCSS_LNB_SCAN_DATA));
    status = GetDCSSLNBScanData(&f_dcss_lnb_scan_data);
    EPGE_DBG(("GetDCSSLNBMigrationStrategy: GetDCSSLNBScanData: status = %d",status));

    status |= ENGAPIStorageGetDCSSMigrationId(&migration_id_nvram);
    status |= ENGAPIStorageGetDCSSNITPID(&dcss_pid_nvram); /*Reading it to print pid*/
    EPGE_DBG(("GetDCSSLNBMigrationStrategy: status = %d, migration_id_nvram= %d, pid_nvram = %d",
                          status, migration_id_nvram, dcss_pid_nvram));
    if ((status == OK) &&
        (f_dcss_lnb_scan_data.migration_Id != 0) && (f_dcss_lnb_scan_data.migration_Id != migration_id_nvram))
    {
        if(TRUE == f_dcss_lnb_scan_data.force_migration_status)
        {
            strategy = DCSS_LNB_REPROGRAM_METHOD_FORCED;
        }
        else
        {
            strategy = DCSS_LNB_REPROGRAM_METHOD_LEGACY;
        }
    }
    EPGE_DBG(("GetDCSSLNBMigrationStrategy: strategy = %d",strategy));
    return strategy;
}

/* Handle QR code ASCII data for no signal screen */
static void HandleNoSignalDescData(void)
{
    STATUS status = ERROR;
    UBYTE buffer[NIT_LINKAGE_BUFFER_LENGTH] = {0};
    USHORT linkage_length = NIT_LINKAGE_BUFFER_LENGTH;
    SERVICE_REF serv_ref = {0};
    USHORT network_id  = 0;
    UBYTE nit_linkage = 0;
    UBYTE table_type = TABLE_TYPE_NIT;
    UBYTE bytes_to_skip = 0;
    STORAGE_NOSIGNAL_DESC_DATA nosignal_storage_desc_data = {0};
    STORAGE_NOSIGNAL_DESC_DATA nosignal_new_desc_data = {0};
    BOOLEAN is_update_required = TRUE;
    BOOLEAN new_desc_data_available = FALSE;
    int32_t memdiff = 0;

    /* Check linkage type */
    if (OK == CLIENT_GetLinkageTypePerFeature(table_type, LINKAGE_DESC_DATA_NO_SIGNAL,
                                               &nit_linkage))
    {
        if (OK == ENGAPIStorageGetNetworkId(&network_id))
        {
            status = APIGetNITLinkageDescriptor(network_id,
                                                    nit_linkage,
                                                    buffer,
                                                    &linkage_length,
                                                    &serv_ref);
            EPGE_DBG(("HandleNoSignalDescData:TABLE_TYPE_NIT: APIGetNITLinkageDescriptor returns [%u]",status));
            if ((OK == status) && ((linkage_length > 0) &&
                 (linkage_length <= (EPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH + 1))))
            {
                /* Copy first byte, the first byte is total length
                   of the QR code ASCII data */
                nosignal_new_desc_data.desc_data_length = *(buffer + bytes_to_skip);
                /* Guard against a corrupt/stale length byte: must be non-zero and
                   fit within desc_data, which is EPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH bytes long */
                if ((nosignal_new_desc_data.desc_data_length > 0) &&
                    (nosignal_new_desc_data.desc_data_length <= EPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH))
                {
                    bytes_to_skip += sizeof(UBYTE);
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                    /* Copy QR code data */
                    memcpy_s((void*)(nosignal_new_desc_data.desc_data),
                                     (rsize_t)nosignal_new_desc_data.desc_data_length,
                                     (const void *)(buffer + bytes_to_skip),
                                     (rsize_t)nosignal_new_desc_data.desc_data_length);
#else
                    memcpy((void*)nosignal_new_desc_data.desc_data, (void*)(buffer + bytes_to_skip),
                                                   nosignal_new_desc_data.desc_data_length);
#endif
                    new_desc_data_available = TRUE;
                }
                else
                {
                    EPGE_ERROR_DBG(("HandleNoSignalDescData: Invalid descriptor length [%u] for linkage length [%u]",
                                    nosignal_new_desc_data.desc_data_length, linkage_length));
                }
            }
            else
            {
                /* Reset to default when descriptor is absent or empty */
                status = CLIENT_GetDefaultNoSignalDescData(&(nosignal_new_desc_data.desc_data_length),
                                                           nosignal_new_desc_data.desc_data);
                EPGE_DBG(("HandleNoSignalDescData: CLIENT_GetDefaultNoSignalDescData: status = [%d]",status));
                if (OK == status)
                {
                    new_desc_data_available = TRUE;
                }
            }

            if (TRUE == new_desc_data_available)
            {
                status = STORAGE_API_GetNoSignalDescData(&nosignal_storage_desc_data);
                EPGE_DBG(("HandleNoSignalDescData: STORAGE_API_GetNoSignalDescData: status = [%d]",status));
                if (OK == status)
                {
                    /* Compare linkage and NVRAM QR ASCII data length */
                    if (nosignal_new_desc_data.desc_data_length ==
                                     nosignal_storage_desc_data.desc_data_length)
                    {
                        /* Same length, compare QR code data */
                        if (
#ifdef SAFEC_LIB_SUPPORT
                             ((EOK == memcmp_s((const void *)nosignal_new_desc_data.desc_data,
                                               (rsize_t) EPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH,
                                               (const void *) nosignal_storage_desc_data.desc_data,
                                               (rsize_t) EPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH, &memdiff))
                                               && (0 == memdiff))
#else
                             (0 == memcmp((const void *)nosignal_new_desc_data.desc_data,
                                    (const void *)nosignal_storage_desc_data.desc_data,
                                    EPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH))
#endif /* SAFEC_LIB_SUPPORT */
                            )
                        {
                            /* Same data, NVRAM update is not required */
                            is_update_required =FALSE;
                        }
                    }
                    /* Update NVRAM with new QR code data */
                    if (TRUE == is_update_required)
                    {
                        status = STORAGE_API_PutNoSignalDescData(&nosignal_new_desc_data);
                        EPGE_DBG(("HandleNoSignalDescData: STORAGE_API_PutNoSignalDescData: status = [%d]",status));
                    }
                    else
                    {
                        EPGE_DBG(("HandleNoSignalDescData: Update not required, same Data status =[%d]",status));
                    }
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("HandleNoSignalDescData: ENGAPIStorageGetNetworkId failed !!! status =[%d]",status));
        }
    }

}

#ifdef FEATURE_PERIODIC_REBOOT
/* Handle Periodic reboot linkage descriptor data for periodic reboot settings*/
static void HandlePeriodicRebootDescData(void)
{
    STATUS status = ERROR;
    UBYTE buffer[PERIODICREBOOT_NIT_LINKAGE_LEN] = {0};
    USHORT linkage_length = PERIODICREBOOT_NIT_LINKAGE_LEN;
    SERVICE_REF serv_ref = {0};
    USHORT network_id  = 0;
    UBYTE nit_linkage = 0;
    UBYTE table_type = TABLE_TYPE_NIT;
    UBYTE bytes_to_skip = 0;
    PERIODIC_REBOOT_SETTINGS periodic_reboot_settings = {0};

    /* Check linkage type */
    if (OK == CLIENT_GetLinkageTypePerFeature(table_type, LINKAGE_DESC_DATA_PERIODICREBOOT,
                                               &nit_linkage))
    {
        if (OK == ENGAPIStorageGetNetworkId(&network_id))
        {
            status = APIGetNITLinkageDescriptor(network_id, nit_linkage,
                                                buffer, &linkage_length,
                                                &serv_ref);
            EPGE_DBG(("HandlePeriodicRebootDescData:TABLE_TYPE_NIT: APIGetNITLinkageDescriptor returns [%u]",status));
            if ((OK == status) && ((linkage_length > 0) &&
                (linkage_length <= PERIODICREBOOT_NIT_LINKAGE_LEN)))
            {
                if (linkage_length == PERIODICREBOOT_NIT_LINKAGE_LEN)
                {
                    /* Start time in Hours and Minutes */
                    periodic_reboot_settings.periodic_reboot_start_time = (*(buffer + bytes_to_skip) * SECONDS_PER_HOUR);
                    bytes_to_skip += sizeof(UBYTE);

                    periodic_reboot_settings.periodic_reboot_start_time += (*(buffer + bytes_to_skip) * SECONDS_PER_MINUTE);
                    bytes_to_skip += sizeof(UBYTE);

                    /* End time in Hours and Minutes */
                    periodic_reboot_settings.periodic_reboot_end_time = (*(buffer + bytes_to_skip) * SECONDS_PER_HOUR);
                    bytes_to_skip += sizeof(UBYTE);

                    periodic_reboot_settings.periodic_reboot_end_time += (*(buffer + bytes_to_skip) * SECONDS_PER_MINUTE);
                    bytes_to_skip += sizeof(UBYTE);

                    /*Number of days after which periodic reboot occurs*/
                    periodic_reboot_settings.minimun_periodic_reboot_time = (*(buffer + bytes_to_skip))*(SECONDS_PER_DAY);
                    bytes_to_skip += sizeof(UBYTE);

                    /* Additional number of days after minimum periodic reboot time */
                    periodic_reboot_settings.threshold_reboot_time = (*(buffer + bytes_to_skip))*(SECONDS_PER_DAY);
                    bytes_to_skip += sizeof(UBYTE);

                    /*  STB inactivity in hours */
                    periodic_reboot_settings.inactivity_period = (*(buffer + bytes_to_skip))*(SECONDS_PER_HOUR);
                    bytes_to_skip += sizeof(UBYTE);
                    PeriodicReboot_UpdateSettings(&periodic_reboot_settings, linkage_length);
                }
                else if (linkage_length == sizeof(UBYTE))
                {
                    periodic_reboot_settings.periodic_reboot_start_time = *buffer;
                    PeriodicReboot_UpdateSettings(&periodic_reboot_settings, linkage_length);
                }
                /* Update periodic reboot settings */
            }
        }
        else
        {
            EPGE_ERROR_DBG(("HandlePeriodicRebootDescData: ENGAPIStorageGetNetworkId failed !!! status =[%d]",status));
        }
    }
}
#endif /* FEATURE_PERIODIC_REBOOT */
