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
*  Task/Module Name    :  XTV Application Transport stream module             *
*  File Name           :  TransportStream.c                                   *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Transport stream module      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.32.1.3  $$Author:   pramodk  $$Date:   Jul 05 2007 21:57:30  $ *
*                                                                             *
******************************************************************************/

/* System specefic headers */
#include <time.h>
#include<stdio.h>
#include<string.h>

/* Core specefic */
#include "type.h"
#include "hditype.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apidld.h"
#include "apinvram.h"
#include "apicagen.h"
#include "apirtc.h"
#include "apievent.h"
#include "apidlddg.h"
#include "apimodem.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidbm.h"
#include "api_upnp.h"
#include "api_ffs.h"
#include "apierror.h"
#include "apiplay.h"
#include "locator.h"
#ifdef FEATURE_SWM_SUPPORT
#include "apiftm.h"
#endif /* FEATURE_SWM_SUPPORT */

/* Nvram */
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

/* AppEngine Specefic */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "blocked.h"
#include "stream.h"
#include "parental.h"
#include "onsim.h"
#include "cablescan.h"
#include "usermonitoring.h"
#include "states.h"
#include "simonitoring.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "autofav.h"
#include "servicequery.h"
#include "remoteavtaction.h"
#include "networksearch.h"
#include "system.h"
#include "streamstate.h"
#include "remotebook.h"
#include "videoguard.h"
#include "housekeeping.h"
#include "storage.h"
#include "epgads.h"
#include "dlna.h"
#include "context.h"
#include "clientdef.h"
#include "mediaplayer.h"
#ifdef ENABLE_UPNP_CLIENT
#include "upnpclient.h"
#endif
#ifdef EPGENGINE_CONFIG_STATISTIC_ENGINE
/* SE Specefic */
#include "setypes.h"
#include "hp.h"
#include "sequery.h"
#include "sedbm.h"
#include "seconfig.h"
#include "sefeeder.h"
#endif
/* For Logger */
#include "applog.h"
#ifdef FEATURE_DCSS_REPROGRAMMING
#include "dcssprgm.h"
#endif

#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
#include "vwss_sp_ccs_notification.h"
#endif
#ifdef FEATURE_MTBF_SUPPORT
BOOLEAN g_mail_led_indicator_status = FALSE;
#endif

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_TRANSPORTSTREAM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_tuning_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

/* Constant Definitions */
#define MAX_MONITORING_XCONNECTIONS     (5)

/* Mask value is used to validate the signal source of Signal information monitoring*/

/* Mask Value for STREAM and tuner type*/
 #define    STREAM_TYPE_MASK            (0x0F000000)
 #define    TUNER_TYPE_MASK             (0x00F00000)
 #define    TUNER_MASK                  (0x000F0000)

/* Mask Value for Stream Type */
 #define    STREAM_TYPE_LIVE_MASK       (0x00000001|STREAM_TYPE_MASK)

/* Mask value to parse the tunerid ,stream type and frontend type*/
 #define    STREAM_MASK                 (0x0F)
 #define    FRONT_END_MASK              (0xF0)
 #define    TUNER_ID_MASK               (0x0F)
 #define    SHIFT_FRONT_END_BIT         (0x04)
 #define    SWM_DEVICE                  (0)
 #define    TUNER_DEVICE                 (1)

/*  Need to callback when the signal lock listener is registered. This needs to be done through a
timeout, for which the value is kept 0 second */
#define TIMEOUT_FOR_SIGNAL_LOCK_NOTIFICATION_ON_REGISTER    (0)

/*  Need a timeout value (in seconds) to consider the Home TP lock failure to trigger fallback Autoscan */
#define TIMEOUT_FOR_FALLBACK_AUTOSCAN                       (2)

#ifdef FEATURE_DEBUG_DIAGNOSTICS
#define MAX_SCNA_NCNA_CACHE      (10)
#define MAX_SERVICE_NAME_LEN    (255)

/* Default time used when no signal exists or TDT/TOT is not acquired */
#define DEFAULT_SECOND_COUNT  (0)
#define DEFAULT_DAY_COUNT  (MJD_01JAN1970)

typedef  enum
    _SERVICE_TUNE_STATUS
    {
        NOT_LOCKED  = 0,
        LOCKED      = 1
    } SERVICE_TUNE_STATUS;
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

typedef  enum
    _SIGNAL_QUALITY_REQUEST_TYPE
    {
        REGULAR     = 0,
        EXTENDED    = 1
    } SIGNAL_QUALITY_REQUEST_TYPE;

/* Mask values corresponding to the values in SignalInformationListener */
typedef enum _FRONT_END_TYPE
{
    FRONT_END_SATELLITE = 0x00,
    FRONT_END_TERRESTRIAL = 0x10,
    FRONT_END_CABLE = 0x20,
    FRONT_END_IP = 0x30
}FRONT_END_TYPE;

/* Tuner information */
typedef struct _TUNER_INFO
    {
        XCONNECTION      tuner_monitor_xconn;                 /* xconn created during monitoring */
        BOOLEAN          is_quality_monitored;
        BOOLEAN          is_quality_ex_monitored;
        USHORT           lock_monitored;
        BOOLEAN          is_timer_on;
        BOOLEAN          suppress_signal_lock;
        DELIVERY_DESC    active_delivery_desc;
        BOOLEAN            waiting_for_null_cons;
    }TUNER_INFO;

/* configuration of signal information monitoring */
typedef struct _SIGNAL_MONITORING_CONFIG
    {
        XCONNECTION     monitoring_xconn;           /* Xconn is used for  monitoring   */
        ULONG           signal_source_mask;         /* Maskvalue for signal source     */
        BOOLEAN         waiting_for_null_cons;      /* monitoring is waiting on null consumer connection */
        UBYTE           is_monitoring_enabled;      /* monitoring enabled or disabled  */
        SIGNAL_MONITOR_PARAM signal_monitor_param;  /* To store the monitoring params */
    }SIGNAL_MONITORING_CONFIG;

typedef struct _PL_NOTIFY_MANUAL_TUNE_INITIATED
{
    ULONG dummy;
}PL_NOTIFY_MANUAL_TUNE_INITIATED;

typedef struct _CONTEXT_TUNING_STATUS_DATA
{
    CONTEXT_ID              context_id;
    TUNING_STATUS           notified_tuning_status;         /* Notified to EPG */
    TUNING_STATUS           last_tuning_status;              /* Intermediate state */
    TUNING_STATUS           current_tuning_status;         /* Notified from CORE */
    /*ULive00761482: This change is to support Hybrid Box.
    Signal status needs to be notified eventhough there is no change but, when it comes for different delivery descriptor type. */
    UBYTE                   notified_delivery_type;                    /* Signal status notified for this Delivery tag */
    UBYTE                   current_delivery_type;                    /* Signal status received for this Delivery tag */
    TIMEUTIL_TIMER          timer;
}CONTEXT_TUNING_STATUS_DATA;

#ifdef FEATURE_DEBUG_DIAGNOSTICS
typedef struct _SERVICE_TUNE_INFO_
    {
        USHORT service_number;
        UBYTE service_name[MAX_DVB_TITLE];
        ANSI_TIME not_locked_time; /* Date and Time since last reboot for not locked status */
        ANSI_TIME locked_time; /* Date and Time for lock since last SCNA/NCNA */
        SERVICE_TUNE_STATUS tune_status;
        TUNING_STATUS service_status;
        BOOLEAN is_valid;
    }SERVICE_TUNE_INFO;
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

/* Global Variables */
static  CONTEXT_TUNING_STATUS_DATA f_tuning_status[EPGE_MAX_NUMBER_OF_CONTEXTS];
static  TUNER_INFO      f_tuner_info[EPGE_MAX_NUM_TUNERS] = {{0}};
static  BOOLEAN         f_waiting_for_null_cons =   FALSE;
static  TUNER_ID        f_tuner_select_signal;
static  SIGNAL_MONITORING_CONFIG    f_signal_monitoring_config[MAX_MONITORING_XCONNECTIONS] = {{0}};

/* Holds XCONNTYPE_NULL_CONSUMER creation is requested or not */
static  BOOLEAN         f_request_create_null_conn = FALSE;

/*If FEATURE_HDD_EXTENDER_SUPPORT is defined then Engine no need to start
the PVR timer. EPG will take care of it. So avoid this f_first_manual_tune
will be initialized to TRUE by default*/
#if ((defined FEATURE_HDD_EXTENDER_SUPPORT || defined ENABLE_LINUX_FS_SUPPORT) && (!defined FEATURE_OPEN_APP_SUPPORT))
static BOOLEAN f_first_manual_tune = TRUE;
#else
static BOOLEAN f_first_manual_tune = FALSE ;
#endif

static TIMEUTIL_TIMER f_ca_callback_timer = {0, NULL, NULL};
/* Tells that either signal is locked or not after box bootup*/
static BOOLEAN f_is_signal_locked_on_bootup = TRUE;

static SignalQualityCallback f_signal_quality_callback = NULL;

static SignalQualityExCallback f_signal_quality_ex_callback = NULL;
static SignalQualityExCallback f_tms_signal_quality_ex_callback = NULL;

static SignalInformationMonitoringCallback f_signal_information_monitoring_callback = NULL;

static SignalLockCallback f_signal_lock_callback = NULL;
static SignalLockCallback f_tms_signal_lock_callback = NULL;
static SignalLockExCallback f_tms_signal_lock_ex_callback = NULL;

/* Check if API manual tune is intiated on bootup to allow fallback TS scan */
static BOOLEAN f_fallback_ts_scan_allowed = FALSE;

/* Timer to trigger Fallback TS scan for Universal & Super LNB mode */
static ULONG f_fallback_ts_scan_timer = INVALID_TIMER_ID;

/* Check if fallback TS scan is triggerd */
static BOOLEAN f_fallback_ts_scan_triggered = FALSE;

#ifdef FEATURE_ANALYTICS_LOGGER
static SignalLockExCallback f_ivp_logger_signal_lock_callback = NULL;
#endif

#ifdef FEATURE_SWM_SUPPORT
static SwmStatusCallback f_swm_status_callback = NULL;
#endif /* FEATURE_SWM_SUPPORT */

static DELIVERY_DESC *f_del_desc_list = NULL;

static TSBufferThresholdNotificationHandler NotifyTSBufferThresholdHandler;

/*Varibale holds the info that whether the APIManualTune call is called by the Application(EPG)
or not. This variable is updated to TRUE in SelectDeliveryDescriptor()*/
static BOOLEAN f_is_manual_tune_called_by_epg = FALSE;
static STATUS SetTablePIDForSuperLNB(void);
static BOOLEAN ProcessTransportStreamEvent(ULONG event);
extern STATUS APIGetCurrentTransportRef(XCONNECTION xconnection, TRANSPORT_REF *transport_ref);

#ifdef FEATURE_DEBUG_DIAGNOSTICS
static SERVICE_TUNE_INFO f_scna_info[MAX_SCNA_NCNA_CACHE] = {{0}};
static SERVICE_TUNE_INFO f_ncna_info[MAX_SCNA_NCNA_CACHE] = {{0}};
static ULONG f_scna_ncna_count = 0; /* Total Number of SCNA/NCNA reported since last reboot */
static ULONG f_scna_count = 0;
static ULONG f_ncna_count = 0;
static UBYTE f_scna_index = 0;
static UBYTE f_ncna_index = 0;

static const char * f_day_names[ ] =
{
  "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
};

static const char *f_month_names[12] =
{
  "Jan", "Feb", "Mar", "Apr", "May", "Jun",
  "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};
#endif /* FEATURE_DEBUG_DIAGNOSTICS */
static SignalLockCallback f_transient_signal_lock_callback = NULL;

/*******************************************************************************************
                                STATIC FUNCTIONS
*****************************************************************************************/
/* Start a timer after first API manual tune. If timer expires before NIT-A
notification, enable PVR mode on time out else reset the timer upon
NIT-A notification */
static void StartPVRModeTimer(void);

/* Function to initialize Tuner Info to default values */
static void TRANSPORTSTREAM_InitializeTunerInfo(void);

static void
    NotifyCurrentLockStatus(_in_ USHORT tuner_id, _in_ BOOLEAN is_tuner_monitor_xconn, _in_ USHORT context_index);

static STATUS
    HandleSIParentalProblem( _in_ TUNING_STATUS tuning_status);

static STATUS
    FallBackTSScanTimerCallback(_in_ TAG user_data);

static void
    FallBackTSScanClearTimer(void);

static void
    SetTimer(_in_ USHORT timout, _in_ USHORT context_index);

static void
    ClearTimer(_in_ USHORT context_index);

static STATUS
    TimerProc (_in_ TIMEUTIL_TIMER *ts_timer);

static STATUS
    RequestSignalQualityEvents( _in_ USHORT tunerIndex, _in_ BOOLEAN enable, _in_ SIGNAL_QUALITY_REQUEST_TYPE request_type );


static STATUS
    SelectDeliveryDescriptor(_in_ USHORT tuner_id,
        _in_ DELIVERY_DESC *d_desc, _in_ XCONNECTION null_cons_xconn, _in_ BOOLEAN is_initiated_by_epg);


static void
    ExtractSignalQualityInformation(_in_ void *payload, _out_ uint32_t *bit_error_rate,
                                    _out_ UBYTE *signal_strength, _out_ UBYTE *signal_quality, _out_ USHORT *tuner_id);

/*Function synchronies the time in SMART CARD with the server to receive any EMM's if required. And
CA Callback trigger happens only if the macro (CLIENT_TIMEOUT_FOR_CA_CALLBACK_TRIGGER) is defined*/
static void
    DoCaCallback(_in_ TUNING_STATUS current_tuning_status);

/* start the ca callback timer */
static void
    StartCaCallbackTimer(_in_ ULONG time_duration);

/* trigger the ca callback once timer expire */
static STATUS
    CaCallbackTimeoutProc(_in_ TIMEUTIL_TIMER *Timer);

/* stop the ca callback timer */
static void
    StopCaCallbackTimer(void);

/* Initialise signal monitoring configuration*/
static void
    InitialiseSignalInformationMonitoringConfig(void);

/* Requests the signal infomation monitoring based on given signal source */
static STATUS
    RequestSignalInformationMonitoring(_in_ ULONG signal_source_mask,
            _in_ SIGNAL_MONITOR_PARAM *signal_monitor_param, _in_ BOOLEAN enable,
            _in_out_ XCONNECTION* monitor_xconn);

static STATUS RegisterDynamicTablePassphrase(void);

static STATUS ProcessPassphrase(SIGNING_TABLE_TYPE table_type);

static STATUS ReadPassphraseFromCard(_in_ UBYTE num_of_list,
    _in_ CARD_BYTE_INDEX *card_byte_index,
    _out_ UBYTE (*modifiable_passphrase)[EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES]);

static STATUS ReadPassphraseFromNvram(_in_ SIGNING_TABLE_TYPE table_type,
    _in_ UBYTE *num_of_item, NVRAM_PASSPHRASE *nv_passphrase);

static BOOLEAN IsNewPassphrase(
    UBYTE (*modifiable_passphrase)[EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES],
    NVRAM_PASSPHRASE *nv_passphrase);

static STATUS UpdatePassphrase(SIGNING_TABLE_TYPE table_type,
    UBYTE (*modifiable_passphrase)[EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES]);

static STATUS RegisterPassphrase(SIGNING_TABLE_TYPE table_type);

static void
    NotifyLastServiceStatus(_in_ USHORT tuner_id);

/*Method sets the config param on transportstream module initiallization with core
if the auto fec enables for the project */
static void SetConfigParamOnInitialization(void);

/* Method enables stream on transportstream module initialization */
static void HandleEnableStreamOnInitialization(void);

#ifdef FEATURE_HYBRID_SERVICE_LIST
/*Method initiate IP tune call if service is hybrid service and stream type is LIVE*/
static void HandleHybridServiceTune(_out_ BOOLEAN *notify_lock_status, _in_ USHORT context_index);

/*Method takes the action whether the notification for signal lock or not lock needs to be
proceed (to send application) or not.*/
static BOOLEAN IsValidNotification(_in_ XCONNECTION cur_decoder_xconn,
    _in_ USHORT tuner_id, _in_ USHORT context_index);

/* Method tells whether SI tables (BAT & NIT) needs to be reset or not. It returns FALSE when
num_of_front_end are more then 1 and delivery_tag is IP_DELIVERY_TAG else it returns TRUE */
static BOOLEAN IsHybridIpTag(_in_ UBYTE delivery_tag);

/*Method checks whether there is any change of front end with respect to the values which are
stored in NVRAM and the new values which are been passed by Application. Here new front end
indicats to the new front end values and the old front end indicats the values which are being
stored in NVRAM.*/
static BOOLEAN IsFrontEndChanged(_in_ ULONG *old_front_end_types,
    _in_ USHORT old_num_of_front_end, _in_ ULONG *new_front_end_type,
    _in_ USHORT new_num_of_front_end);

/* Reset the global variables used for Manual tune. on selecting the
   Front end in FTI case.*/
static void ResetManualTuneGlobals(void);

#endif /*FEATURE_HYBRID_SERVICE_LIST*/
/*Currently method handles the service list updation, when the service_status is
SS_NO_SIGNAL_LOCK. and stream_type is STREAM_TYPE_NONE*/
static void HandleServiceListUpdation(_in_ SERVICE_STATUS service_status,
    _in_ STREAM_TYPE stream_type);

/* Method tells which led has to be  glown  based on whether the service type is TV or LED */
static void GlowLedBasedonServiceType(_in_ void* payload);

static STATUS GetTSFromIndex (_in_ USHORT ep_index,
    _in_ ULONG front_end_type, _out_ TRANSPORT_STREAM* transport_stream);

static void UpdateTuningStatus(USHORT  context_index);

static void HandleTunerMonitoringServiceStatus(_in_ SERVICE_STATUS service_status,
    _in_ USHORT tuner_id, _in_ BOOLEAN notify_epg, _in_ USHORT context_index);

static BOOLEAN IsXConnectionUsedForTunerMonitoring(_in_ XCONNECTION payload_xconn);

static void SendTunerLockNotification(_in_ USHORT tuner_id, _in_ BOOLEAN is_tuner_monitor_xconn,
    _in_ BOOLEAN notify_epg, _in_ BOOLEAN notify_immediate, _in_ PL_SERVICE_STATUS* service_status_payload, _in_ USHORT context_index);

static STATUS GetDeliveryDescFromFreq(_in_out_ DELIVERY_DESC * delivery_desc,
    _in_ DELIVERY_DESC * delivery_desc_list, _in_ UBYTE num_of_delivery_desc);

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
static STATUS NotifyCurrentLockStatusToMP(_in_ USHORT tuner_id, _in_ CONTEXT_ID param_context_id);
#endif

static FRONTEND_TYPE GetCoreFrontendType(_in_ FRONT_END_TYPE engine_front_end_type);

static void GetCoreTunerMonInfo(_in_ USHORT tuner_id, _in_ FRONTEND_TYPE front_end_type,
   _in_ SIGNAL_MONITOR_PARAM *signal_monitor_param, _out_ TUNING_MONITORING_INFO *tun_mon_info);

static TUNING_MONITORING_PARAM_TYPE GetCoreTunerMonType(_in_ ULONG engine_tuner_mon_type);

static STATUS RequestSignalInfoMonByStreamType(_in_ STREAM_TYPE stream_type,
    _in_ BOOLEAN enable, _out_ XCONNECTION *monitor_xconn);

static STATUS RequestSignalInfoMonByTunerId(_in_ USHORT tuner_id,
    _in_ BOOLEAN enable, _out_ XCONNECTION *monitor_xconn);

static STATUS RequestSignalInfoMonByTunerType(_in_ USHORT tuner_id,  _in_ FRONT_END_TYPE fe_type,
    _in_ BOOLEAN enable, _in_ SIGNAL_MONITOR_PARAM *signal_monitor_param, _in_out_ XCONNECTION *monitor_xconn);

static void TuningStatusDataInit(void);

static STATUS GetIndexFromContextID(_in_ CONTEXT_ID context_id, _out_ USHORT* context_index);

static STATUS GetIndexForPrimaryContext(_out_ USHORT * context_index);

static BOOLEAN IsPrimaryContext(_in_ USHORT context_index);

#ifdef FEATURE_DEBUG_DIAGNOSTICS
static void UpdateServiceTuneDiagnosticsInfo(_in_ USHORT context_index);

static void SetServiceTuneDiagnosticsInfo(_in_ USHORT context_index);

static void SetTimeSinceLastScnaNcna(_in_ USHORT context_index);

static void SetServiceTuneInfo(_in_ USHORT service_num, _in_ LOCATOR *locator,
    _in_ USHORT context_index, _in_out_ SERVICE_TUNE_INFO *info, _in_out_ UBYTE *indx);

static BOOLEAN CheckForPrefix(_in_ UBYTE first_byte);

static void UpdateTime(_out_ ANSI_TIME *updated_time);

static void SetLockTime(_in_ USHORT service_number, _in_out_ SERVICE_TUNE_INFO *info);

static STATUS GetSCNADiagnostics(_in_out_ ULONG *buffer_size_available,
                _in_out_ ULONG *total_bytes_written, _out_ UBYTE *diaginfo_buffer);

static STATUS GetNCNADiagnostics(_in_out_ ULONG *buffer_size_available,
                _in_out_ ULONG *total_bytes_written, _out_ UBYTE *diaginfo_buffer);
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

#ifdef FEATURE_SWM_SUPPORT
static void HandleSwmDetectionStatus(_in_ void *payload);
static void HandleTunerRegistrationStatus(_in_ void *payload);
#endif /* FEATURE_SWM_SUPPORT */

static void TuneToTs(void);
static void ArrangeFrontEnds(USHORT num_of_front_end, ULONG *front_end_types);

#ifdef FEATURE_SWM_SUPPORT
static UBYTE GetLnbMode(void);
#endif /* FEATURE_SWM_SUPPORT */

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
static void EnableBouquetId (void);
#endif

static STATUS GetNITTransportStreamInfo(_in_ USHORT ep_index, _in_ ULONG front_end_type, _out_ TRANSPORT_STREAM* transport_stream);
static STATUS CreateNITDeliveryDescList(_in_ USHORT delivery_tag_type);
static void PrintDeliveryDesc(_in_ DELIVERY_DESC *delivery_desc, _in_ UBYTE num_of_delivery_desc);
static STATUS SetTablePIDForSuperLNBFromPAIT(void);

/*********************External Functions exposed*****************************/

/*  Returns entry-point type , e.g. satellite,cable */
USHORT
    ENGAPITransportStreamGetEntryPointType()
    {
        USHORT entry_point_type ;
        EPGE_ENTRY_DBG(("ENGAPITransportStreamGetEntryPointType"));
        entry_point_type = TRANSPORTSTREAM_GetEntryPointType();
           EPGE_DBG(("ENGAPITransportStreamGetEntryPointType : CLIENT_EntryPointType entry_point_type = %d", entry_point_type));
        EPGE_EXIT_DBG(("ENGAPITransportStreamGetEntryPointType"));
        return entry_point_type;
    }

/*  Register the Signal quality Event callback. */
STATUS
    ENGAPITransportStreamRegisterSignalQualityHandler(_in_ SignalQualityCallback handler)
    {
        XSTATUS     status      =   XSTATUS_OK;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamRegisterSignalQualityHandler"));
        EPGE_DBG(("ENGAPITransportStreamRegisterSignalQualityHandler: Parameter: handler = [%p] ", handler));
        f_signal_quality_callback = handler;
        EPGE_EXIT_DBG(("ENGAPITransportStreamRegisterSignalQualityHandler"));
        return status;
    }

/*  Register the Signal Quality Extended Event callback. */
STATUS
    ENGAPITransportStreamRegisterSignalQualityExHandler(_in_ SignalQualityExCallback handler)
    {
        XSTATUS     status      =   XSTATUS_OK;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamRegisterSignalQualityExHandler"));
        EPGE_DBG(("ENGAPITransportStreamRegisterSignalQualityExHandler: Parameter: handler = [%p] ", handler));
        f_signal_quality_ex_callback = handler;
        EPGE_EXIT_DBG(("ENGAPITransportStreamRegisterSignalQualityExHandler"));
        return status;
    }

STATUS
    ENGAPITransportStreamRegisterTMSSignalQualityExHandler(_in_ SignalQualityExCallback handler)
    {
        XSTATUS     status      =   XSTATUS_OK;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamRegisterTMSSignalQualityExHandler"));
        EPGE_DBG(("ENGAPITransportStreamRegisterTMSSignalQualityExHandler: Parameter: \
            handler = [%p] ", handler));
        f_tms_signal_quality_ex_callback = handler;
        EPGE_EXIT_DBG(("ENGAPITransportStreamRegisterTMSSignalQualityExHandler"));
        return status;
    }

/*  Register the Stream Signal information Event callback. */
STATUS
    ENGAPITransportStreamRegisterSignalInformationMonitoringHandler(_in_ SignalInformationMonitoringCallback handler)
    {
        XSTATUS     status      =   XSTATUS_OK;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamRegisterSignalInformationMonitoringHandler"));
        EPGE_DBG(("ENGAPITransportStreamRegisterSignalInformationMonitoringHandler: \
            Parameter: handler = [%p] ", handler));
        f_signal_information_monitoring_callback = handler;
        /* Signal information is initialised with default value if the handler is deregistered*/
        if(handler == NULL)
        {
            InitialiseSignalInformationMonitoringConfig();
        }
        EPGE_EXIT_DBG(("ENGAPITransportStreamRegisterSignalInformationMonitoringHandler"));
        return status;
    }

/* Start or Stop signal quality monitoring */
STATUS
    ENGAPITransportStreamEnableSignalQualityMonitoring(_in_ USHORT tuner_id,
        _in_ BOOLEAN enable)
    {
        STATUS      status                  = ERROR;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamEnableSignalQualityMonitoring"));
        status = RequestSignalQualityEvents(tuner_id, enable, REGULAR);
        EPGE_DBG(("ENGAPITransportStreamEnableSignalQualityMonitoring status = %d,tunerID = %d,enable =%d", status,tuner_id,enable));
        EPGE_EXIT_DBG(("ENGAPITransportStreamEnableSignalQualityMonitoring"));
        return status;
    }
/* Starts signal information monitoring */
STATUS
    ENGAPITransportStreamEnableSignalInformationMonitoring(_in_ ULONG signal_source_mask,
        _in_ SIGNAL_MONITOR_PARAM *signal_monitor_param)
    {
        STATUS          status                      = OK;
        UBYTE           monitoring_index            = 0;
        XCONNECTION     monitor_xconn               = XCONNECTION_INVALID;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamEnableSignalInformationMonitoring"));

        if (NULL == signal_monitor_param)
        {
            EPGE_DBG(("ENGAPITransportStreamEnableSignalInformationMonitoring: NULL signal_monitor_param"));
            EPGE_EXIT_DBG(("ENGAPITransportStreamEnableSignalInformationMonitoring"));
            return ERROR;
        }

        EPGE_DBG(("ENGAPITransportStreamEnableSignalInformationMonitoring:signal_source_mask=0x%x",signal_source_mask));

        status = RequestSignalInformationMonitoring(signal_source_mask, signal_monitor_param,
            TRUE, &monitor_xconn);
        EPGE_DBG(("RequestSignalInformationMonitoring:status=%d",status));

        if(status == OK)
        {
            /* Finds the free slot and updates the configuraion, if signal monitoring is enabled */
            for(monitoring_index = 0; monitoring_index < MAX_MONITORING_XCONNECTIONS; monitoring_index++ )
            {
                if(f_signal_monitoring_config[monitoring_index].is_monitoring_enabled == FALSE)
                {
                    f_signal_monitoring_config[monitoring_index].signal_source_mask     = signal_source_mask;
                    f_signal_monitoring_config[monitoring_index].monitoring_xconn       = monitor_xconn;
                    f_signal_monitoring_config[monitoring_index].is_monitoring_enabled  = TRUE;
                    f_signal_monitoring_config[monitoring_index].signal_monitor_param   = *signal_monitor_param;

                    if( ((signal_source_mask & TUNER_MASK) == TUNER_MASK) ||
                        ((signal_source_mask & TUNER_TYPE_MASK) == TUNER_TYPE_MASK))
                    {
                        f_signal_monitoring_config[monitoring_index].waiting_for_null_cons  = f_waiting_for_null_cons;
                    }
                    break;
                }
            }
        }
        EPGE_DBG(("ENGAPITransportStreamEnableSignalInformationMonitoring:status=%d",status));
        EPGE_EXIT_DBG(("ENGAPITransportStreamEnableSignalInformationMonitoring"));
        return status;
    }

STATUS ENGAPITransportStreamDisableSignalInformationMonitoring(_in_ ULONG signal_source_mask)
{
    STATUS          status                      = ERROR;
    UBYTE           monitoring_index            = 0;
    XCONNECTION     monitor_xconn               = XCONNECTION_INVALID;

    EPGE_ENTRY_DBG(("ENGAPITransportStreamDisableSignalInformationMonitoring"));

    for(monitoring_index =0; monitoring_index < MAX_MONITORING_XCONNECTIONS; monitoring_index++ )
    {
        if(f_signal_monitoring_config[monitoring_index].signal_source_mask == signal_source_mask)
        {
            monitor_xconn = f_signal_monitoring_config[monitoring_index].monitoring_xconn;
            status = RequestSignalInformationMonitoring(signal_source_mask,
                &f_signal_monitoring_config[monitoring_index].signal_monitor_param,
                FALSE, &monitor_xconn);

            EPGE_DBG(("RequestSignalInformationMonitoring:status=%d",status));
            /* Reset the below global structure "f_signal_monitoring_config" variable to default
               values irrespective of the status returned by "RequestSignalInformationMonitoring",
               since empty signal strength & qulaity displayed in UI because of not clearing the values
               in error case.*/
            f_signal_monitoring_config[monitoring_index].signal_source_mask     = 0;
            f_signal_monitoring_config[monitoring_index].monitoring_xconn       = XCONNECTION_INVALID ;
            f_signal_monitoring_config[monitoring_index].is_monitoring_enabled  = FALSE;
            f_signal_monitoring_config[monitoring_index].waiting_for_null_cons  = FALSE;
            memset(&f_signal_monitoring_config[monitoring_index].signal_monitor_param, 0x00,
                sizeof(SIGNAL_MONITOR_PARAM));
            break;
        }
    }

    EPGE_DBG(("ENGAPITransportStreamDisableSignalInformationMonitoring:status=%d",status));
    EPGE_EXIT_DBG(("ENGAPITransportStreamDisableSignalInformationMonitoring"));
    return status;
}

/* Check the signal source mask value */
STATUS
    ENGAPITransportStreamCheckSignalSourceMask(_in_ ULONG signalSourceMask)
    {
        STATUS          status      = OK;
        ULONG           tunerId     = ERROR;
        ULONG           frontend    = ERROR;
        ULONG           streamtype  = ERROR;

        EPGE_ENTRY_DBG((ENGAPITransportStreamCheckSignalSourceMask));
        EPGE_DBG(("ENGAPITransportStreamCheckSignalSourceMask:signalSourceMask=%ld",signalSourceMask));
        /*To check the given mask value of stream type is valid or not */
        if((signalSourceMask & STREAM_TYPE_MASK) == STREAM_TYPE_MASK)
        {
            /* Parses  the stream type from signal source mask value*/
            streamtype = (signalSourceMask & STREAM_MASK);

            if( ((signalSourceMask & TUNER_TYPE_MASK) == TUNER_TYPE_MASK)
                || ((signalSourceMask & TUNER_MASK) == TUNER_MASK) )
            {
                status = ILLEGAL_PARAMETER;
            }
            else if(streamtype != (STREAM_TYPE_LIVE_MASK & STREAM_MASK))
            {
                status = ILLEGAL_PARAMETER;
            }
        }
        /* To check the given mask of Front end type associated with tuner id is valid or not */
        else if((signalSourceMask & TUNER_TYPE_MASK) == TUNER_TYPE_MASK)
        {
            /* Parses  tunerid and frontend from signal source mask value*/
            tunerId = (signalSourceMask & TUNER_ID_MASK);
            frontend = (signalSourceMask & FRONT_END_MASK) >> SHIFT_FRONT_END_BIT;

            if((signalSourceMask & TUNER_MASK) != TUNER_MASK)
            {
                status = ILLEGAL_PARAMETER;
            }
            else if((tunerId >= TUNER_LAST) ||(frontend > TERRESTRIAL))
            {
                status = ILLEGAL_PARAMETER;
            }
        }
        /* To check the given mask of tuner id is valid or not */
        else if ((signalSourceMask & TUNER_MASK) == TUNER_MASK)
        {
            /* phrase tunerid from signal source mask value*/
            tunerId = (signalSourceMask & TUNER_ID_MASK);
            if (tunerId > TUNER_LAST)
            {
                status = ILLEGAL_PARAMETER;
            }
        }
        else
        {
            status = ILLEGAL_PARAMETER;
        }
        EPGE_DBG(("ENGAPITransportStreamCheckSignalSourceMask:status=%ld",status));
        EPGE_EXIT_DBG((ENGAPITransportStreamCheckSignalSourceMask));
        return status;
    }

/* Start or Stop signal quality extended event monitoring */
STATUS
    ENGAPITransportStreamEnableSignalQualityExMonitoring(_in_ USHORT tuner_id,
        _in_ BOOLEAN enable)
    {
        STATUS      status                  = ERROR;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamEnableSignalQualityExMonitoring"));
        status = RequestSignalQualityEvents(tuner_id, enable, EXTENDED);
        EPGE_DBG(("ENGAPITransportStreamEnableSignalQualityExMonitoring status = %d,tunerID = %d,enable =%d", status,tuner_id,enable));
        EPGE_EXIT_DBG(("ENGAPITransportStreamEnableSignalQualityExMonitoring"));
        return status;
    }

/*  Register the Signal lock Event callback.    */
STATUS
    ENGAPITransportStreamRegisterSignalLockHandler(_in_ USHORT tuner_id,
        _in_ SignalLockCallback handler)
    {
        BOOLEAN lock_monitor_status = FALSE;
        STATUS  status              = ERROR;
        USHORT time_out_value = CLIENT_GetTimeoutSignalLockNotification();
        USHORT context_index = 0;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamRegisterSignalLockHandler"));
        EPGE_DBG(("ENGAPITransportStreamRegisterSignalLockHandler: Parameter: tuner_id = [%d] handler = [%p]", tuner_id, handler));

        if(tuner_id < EPGE_MAX_NUM_TUNERS)
        {
            EPGE_DBG(("ENGAPITransportStreamRegisterSignalLockHandler: Valid Tuner id "));
            if(handler != NULL)
            {
                EPGE_DBG(("ENGAPITransportStreamRegisterSignalLockHandler: Valid Handler id "));
                f_signal_lock_callback  = handler;
                ++f_tuner_info[tuner_id].lock_monitored;

                if(!f_tuner_info[tuner_id].is_timer_on) /* Set the Timer if not already set */
                {
                     /* Reset the last tuning status */
                    EPGE_DBG(("ENGAPITransportStreamRegisterSignalLockHandler: Start the Timer"));
                    GetIndexForPrimaryContext(&context_index);
                    f_tuning_status[context_index].last_tuning_status   = TUNING_STATUS_NOT_AVAILABLE;

                    SetTimer(time_out_value, context_index);
                }
        }
        else
        {
            EPGE_DBG(("ENGAPITransportStreamRegisterSignalLockHandler: Handler is NULL "));
            if(f_tuner_info[tuner_id].lock_monitored > 0)
            {
                    f_tuner_info[tuner_id].lock_monitored--;
                    EPGE_DBG(("ENGAPITransportStreamRegisterSignalLockHandler: Current Signal Lock Monitored = [%d]", f_tuner_info[tuner_id].lock_monitored));
            }

            lock_monitor_status = ENGAPITransportStreamIsAnyTunerMonitorSignalLock( );

            if(lock_monitor_status != TRUE)
            {
                EPGE_DBG(("ENGAPITransportStreamRegisterSignalLockHandler: Signal Lock is not monitored - Remove the handler also"));
                f_signal_lock_callback = handler;
            }
        }
            status = OK;
        }
        EPGE_EXIT_DBG(("ENGAPITransportStreamRegisterSignalLockHandler"));
        return status;
    }

/*  Register the Signal lock Event callback.    */
void
    ENGAPITransportStreamRegisterTMSSignalLockHandler(_in_ SignalLockCallback handler)
{

    EPGE_ENTRY_DBG(("ENGAPITransportStreamRegisterTMSSignalLockHandler"));
    EPGE_DBG(("ENGAPITransportStreamRegisterTMSSignalLockHandler: Parameter: handler = [%p]", handler));

    EPGE_DBG(("ENGAPITransportStreamRegisterTMSSignalLockHandler: Valid Tuner id "));
    if(handler != NULL)
    {
        EPGE_DBG(("ENGAPITransportStreamRegisterTMSSignalLockHandler: Valid Handler id "));
        f_tms_signal_lock_callback = handler;
    }
    else
    {
        EPGE_DBG(("ENGAPITransportStreamRegisterTMSSignalLockHandler: Handler is NULL "));
        f_tms_signal_lock_callback= handler;
    }

    EPGE_EXIT_DBG(("ENGAPITransportStreamRegisterTMSSignalLockHandler"));
    return;
}

/* Register the Signal lock Ex callback */
void
    ENGAPITransportStreamRegisterTMSSignalLockExHandler(_in_ SignalLockExCallback handler)
{

    EPGE_ENTRY_DBG(("ENGAPITransportStreamRegisterTMSSignalLockExHandler"));
    EPGE_DBG(("ENGAPITransportStreamRegisterTMSSignalLockExHandler: handler = [%p]", handler));

    if(handler != NULL)
    {
        EPGE_DBG(("ENGAPITransportStreamRegisterTMSSignalLockExHandler: Valid Handler"));
    }
    else
    {
        EPGE_DBG(("ENGAPITransportStreamRegisterTMSSignalLockExHandler: Handler is NULL "));
    }

    f_tms_signal_lock_ex_callback = handler;

    EPGE_EXIT_DBG(("ENGAPITransportStreamRegisterTMSSignalLockExHandler"));

}

#ifdef FEATURE_ANALYTICS_LOGGER
/* Register a signal lock event callback for IVP Analytics Logger. */
STATUS
    ENGAPITransportStreamRegSgnlLckHndl_IVPLogger(_in_ SignalLockExCallback handler)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPITransportStreamRegSgnlLckHndl_IVPLogger"));
    EPGE_DBG(("ENGAPITransportStreamRegSgnlLckHndl_IVPLogger: " \
                        "Handler is [%p]", handler));

    EPGE_DBG(("ENGAPITransportStreamRegSgnlLckHndl_IVPLogger: Valid tuner id"));
    if (handler != NULL)
    {
        EPGE_DBG(("ENGAPITransportStreamRegSgnlLckHndl_IVPLogger: " \
                            "Valid handler id"));
        status = OK;
    }
    else
    {
        EPGE_DBG(("ENGAPITransportStreamRegSgnlLckHndl_IVPLogger: " \
                            "Handler is NULL"));
    }

    f_ivp_logger_signal_lock_callback = handler;

    EPGE_EXIT_DBG(("ENGAPITransportStreamRegSgnlLckHndl_IVPLogger"));
    return status;
}

/* Deregister a signal lock event callback for IVP Analytics Logger. */
STATUS
    ENGAPITransportStreamDeregSgnlLckHndl_IVPLogger(void)
{
    EPGE_ENTRY_DBG(("ENGAPITransportStreamDeregSgnlLckHndl_IVPLogger"));

    f_ivp_logger_signal_lock_callback = NULL;

    EPGE_EXIT_DBG(("ENGAPITransportStreamDeregSgnlLckHndl_IVPLogger"));
    return OK;
}

#endif

void
    ENGAPITransportStreamShutdownSignalLockHandler()
    {
        USHORT  tuner_index = 0;
        EPGE_ENTRY_DBG(("ENGAPITransportStreamShutdownSignalLockHandler"));
        f_signal_lock_callback = NULL;
        f_signal_quality_callback = NULL;
        f_signal_quality_ex_callback = NULL;
        f_signal_information_monitoring_callback = NULL;
        f_transient_signal_lock_callback = NULL;

        for(tuner_index=0; tuner_index<EPGE_MAX_NUM_TUNERS; ++tuner_index)
        {
            f_tuner_info[tuner_index].lock_monitored = 0;
        }
        InitialiseSignalInformationMonitoringConfig();
        EPGE_EXIT_DBG(("ENGAPITransportStreamShutdownSignalLockHandler"));
    }

/* Get the tuning status for he given tuner */
STATUS
    ENGAPITransportStreamGetTuningStatus(_in_ DEVICE_NO tuner_id, _out_ TUNING_STATUS* status)
    {

        STATUS          return_status = ERROR;
        USHORT context_index = 0;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamGetTuningStatus"));
        if(status != NULL && tuner_id < EPGE_MAX_NUM_TUNERS)
        {
            GetIndexForPrimaryContext(&context_index);
            *status = f_tuning_status[context_index].notified_tuning_status;
            return_status = OK;
        }
        EPGE_DBG(("ENGAPITransportStreamGetTuningStatus tuning status = %d,tunerID = %ld", *status,tuner_id));
        EPGE_EXIT_DBG((" ENGAPITransportStreamGetTuningStatus"));
        return return_status;
    }

STATUS ENGAPITransportStreamGetCurrentTuningStatus(_in_ DEVICE_NO tuner_id, _out_ TUNING_STATUS* status)
{
    STATUS          return_status = ERROR;
    USHORT          context_index = 0;

    EPGE_ENTRY_DBG(("ENGAPITransportStreamGetCurrentTuningStatus"));

    if((status != NULL) && (tuner_id < EPGE_MAX_NUM_TUNERS))
    {
        GetIndexForPrimaryContext(&context_index);
        *status = f_tuning_status[context_index].current_tuning_status;
        return_status = OK;
    }
    EPGE_DBG(("ENGAPITransportStreamGetCurrentTuningStatus tuning status = %d,tunerID = %ld", *status,tuner_id));
    EPGE_EXIT_DBG((" ENGAPITransportStreamGetCurrentTuningStatus"));
    return return_status;


}

/* Get the tuning status for the given context */
STATUS
    ENGAPITransportStreamGetContextTuningStatus(_in_ CONTEXT_ID context_id, _out_ TUNING_STATUS* status)
    {

        STATUS          return_status = ERROR;
        USHORT context_index = 0;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamGetContextTuningStatus"));
        if((status != NULL) && (context_id != CONTEXT_ID_INVALID))
        {
            GetIndexFromContextID(context_id,&context_index);
            *status = f_tuning_status[context_index].notified_tuning_status;
            return_status = OK;
        }
        EPGE_DBG(("ENGAPITransportStreamGetContextTuningStatus tuning status = %d,context_id = %ld", *status,context_id));
        EPGE_EXIT_DBG((" ENGAPITransportStreamGetContextTuningStatus"));
        return return_status;
    }

/* Get the current tuning status for the given context */
STATUS
    ENGAPITransportStreamGetContextCurrentTuningStatus(_in_ CONTEXT_ID context_id, _out_ TUNING_STATUS* status)
    {
        STATUS          return_status = ERROR;
        USHORT          context_index = 0;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamGetContextCurrentTuningStatus"));

        if((status != NULL) && (context_id != CONTEXT_ID_INVALID))
        {
            GetIndexFromContextID(context_id,&context_index);
            *status = f_tuning_status[context_index].current_tuning_status;
            return_status = OK;
        }
        EPGE_DBG(("ENGAPITransportStreamGetContextCurrentTuningStatus tuning status = %d,context_id = %ld", *status,context_id));
        EPGE_EXIT_DBG((" ENGAPITransportStreamGetContextCurrentTuningStatus"));
        return return_status;

    }

/* This function ensures that the given tuner is tuned to the given Transport stream */
STATUS
    ENGAPITransportStreamTuneToTransportStream (_in_ USHORT tuner_id,
        _in_ TRANSPORT_STREAM* transport_stream)
    {
        STATUS          status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamTuneToTransportStream "));

        if ((transport_stream != NULL) && (tuner_id < EPGE_MAX_NUM_TUNERS))
        {
            DVBSIM_MigrateToReprogrammedDCSSLNBOnSuperLNBSelection();
            status = TRANSPORTSTREAM_TuneToTransportStream(tuner_id, transport_stream, TRUE);
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPITransportStreamTuneToTransportStream: Transport stream"
                " is NULL or Invalid Tuner ID - tuner = [%d]", tuner_id));
        }

        EPGE_DBG(("ENGAPITransportStreamTuneToTransportStream status = %d", status));
        EPGE_EXIT_DBG((" ENGAPITransportStreamTuneToTransportStream"));
        return status ;
    }

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
/* This function stores the given transport stream's delivery descriptor */
STATUS
    ENGAPITransportStreamRegisterSecondaryTransportStream(
        _in_ TRANSPORT_STREAM* transport_stream)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamRegisterSecondaryTransportStream "));

        if (transport_stream != NULL)
        {
            status = TRANSPORTSTREAM_RegisterSecondaryTransportStream(transport_stream);
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPITransportStreamRegisterSecondaryTransportStream: Transport stream"
                " is NULL "));
        }

        EPGE_DBG(("ENGAPITransportStreamRegisterSecondaryTransportStream status = %d", status));

        EPGE_EXIT_DBG((" ENGAPITransportStreamRegisterSecondaryTransportStream"));

        return status ;
    }
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */

/* Tunes to the Given LNB configuration */
STATUS
    ENGAPITransportStreamTuneToLNBConfig(_in_ USHORT tuner_id,
        _in_ LNB_CONFIG_EX* lnb_config)
    {
        STATUS              status          = ERROR ;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamTuneToLNBConfig"));
        EPGE_DBG(("ENGAPITransportStreamTuneToLNBConfig: Parameter: tuner_id = [%d] ", tuner_id));
        if(lnb_config != NULL)
        {
            /* Set LNB_CONFIG value at index 0 and orbital position & West east flag as 0 */
            EPGE_DBG(("ENGAPITransportStreamTuneToLNBConfig: Valid lnb config"));
            lnb_config->orbital_position = 0;
            lnb_config->west_east_flag = 0;
            lnb_config->diseqc_port_mapped = DISEQC_MODE_NONE;
            status = TRANSPORTSTREAM_SetLNBConfigEx(0,lnb_config);
        }
        EPGE_DBG(("ENGAPITransportStreamTuneToLNBConfig status = %d", status));
        EPGE_EXIT_DBG(("ENGAPITransportStreamTuneToLNBConfig"));
        return status;
    }

/* Tunes to the Given diseqc configuration */
STATUS
    ENGAPITransportStreamTuneToDiSeqcConfig(_in_ USHORT tuner_id,
        _in_ DISEQC_MODE *diseqc_config)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamTuneToDiSeqcConfig"));
        EPGE_DBG(("ENGAPITransportStreamTuneToDiSeqcConfig: tuner_id = [%d] ", tuner_id));
        if(diseqc_config != NULL)
        {
            EPGE_DBG(("ENGAPITransportStreamTuneToDiSeqcConfig: APISetCoreConfigParam: Input: SELECT_LNB *diseqc_config = [%d] ", *diseqc_config));
            status = APISetCoreConfigParam((CORE_CONFIG_PARAM) SELECT_LNB,
                                            (TAG)(*diseqc_config));
        }
        EPGE_DBG((" ENGAPITransportStreamTuneToDiSeqcConfig status = %d", status));
        EPGE_EXIT_DBG(("ENGAPITransportStreamTuneToDiSeqcConfig"));
        return status;
    }

/* Tunes to the Given network info */
STATUS
    ENGAPITransportStreamTuneToNetworkInfo(_in_ USHORT tuner_id,
        _in_ void *network_info)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamTuneToNetworkInfo"));
        EPGE_DBG(("ENGAPITransportStreamTuneToNetworkInfo: Parameter: tuner_id = [%d] ", tuner_id));
        if(network_info != NULL)
        {
            status = OK;
        }
        EPGE_DBG((" ENGAPITransportStreamTuneToNetworkInfo status = %d", status));
        EPGE_EXIT_DBG((" ENGAPITransportStreamTuneToNetworkInfo"));
        return status;
    }

/* Checks if the given tuner is monitored for signal quality */
STATUS
    ENGAPITransportStreamIsSignalQualityMonitored(_in_ USHORT tuner_id,
        _out_ BOOLEAN* is_monitored)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamIsSignalQualityMonitored"));
        EPGE_DBG(("ENGAPITransportStreamIsSignalQualityMonitored: Parameter: tuner_id = [%d] is_monitored = [%p]", tuner_id, is_monitored));
        if((tuner_id < EPGE_MAX_NUM_TUNERS) && (is_monitored != NULL))
        {
            *is_monitored = f_tuner_info[tuner_id].is_quality_monitored;
            EPGE_DBG(("ENGAPITransportStreamIsSignalQualityMonitored: *is_monitored = [%d]", *is_monitored));
            status = OK;
        }
        EPGE_DBG((" ENGAPITransportStreamIsSignalQualityMonitored status = %d", status));
        EPGE_EXIT_DBG(("ENGAPITransportStreamIsSignalQualityMonitored"));
        return status;
    }

/* Checks if the given tuner is monitored for signal quality extended events*/
STATUS
    ENGAPITransportStreamIsSignalQualityExMonitored(_in_ USHORT tuner_id,
        _out_ BOOLEAN* is_monitored)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamIsSignalQualityExMonitored"));
        EPGE_DBG(("ENGAPITransportStreamIsSignalQualityExMonitored: Parameter: tuner_id = [%d] ", tuner_id));
        if((tuner_id < EPGE_MAX_NUM_TUNERS) && (is_monitored != NULL))
        {
            *is_monitored = f_tuner_info[tuner_id].is_quality_ex_monitored;
            EPGE_DBG(("ENGAPITransportStreamIsSignalQualityExMonitored: *is_monitored = [%d]", *is_monitored));
            status = OK;
        }
        EPGE_DBG((" ENGAPITransportStreamIsSignalQualityExMonitored status = %d", status));
        EPGE_EXIT_DBG(("ENGAPITransportStreamIsSignalQualityExMonitored"));
        return status;
    }

/* Get network name from NIT */
STATUS
    ENGAPITransportStreamGetNetworkName(_out_ UBYTE* network_name)
    {
        STATUS  status  =   ERROR;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamGetNetworkName"));

        if(network_name != NULL)
        {
           status = APINetworkName(network_name, EPGE_NV_MAX_SATELLITE_NAME);
           EPGE_DBG(("ENGAPITransportStreamGetNetworkName: APINetworkName: status = [%d] Network_name = [%s]", status, network_name));
        }

        EPGE_DBG((" ENGAPITransportStreamGetNetworkName status = %d",status));
        EPGE_EXIT_DBG(("ENGAPITransportStreamGetNetworkName"));
        return  status;
    }

/* Get Satellite name from Client data*/
STATUS
    ENGAPITransportStreamGetSatelliteName(_in_ DELIVERY_DESC sat_tuning_data, _out_ UBYTE* satellite_name)
    {
        STATUS      status       = ERROR;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamGetSatelliteName"));
        if(satellite_name != NULL)
        {
            status = CLIENT_GetSatelliteName(sat_tuning_data, satellite_name);
            EPGE_DBG(("ENGAPITransportStreamGetSatelliteName: CLIENT_GetSatelliteName status = %d, Satellite_name = %s",status, satellite_name));
        }

        EPGE_DBG((" ENGAPITransportStreamGetSatelliteName() status = %d", status));
        EPGE_EXIT_DBG(("ENGAPITransportStreamGetSatelliteName"));
        return status;
    }

/* Get Client Network Config List Size */
USHORT
    ENGAPITransportStreamGetClientNetworkConfigListSize()
    {
        USHORT list_size    = 0;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamGetClientNetworkConfigListSize"));
        list_size = CLIENT_GetNetworkConfigListSize();
        EPGE_DBG((" ENGAPITransportStreamGetClientNetworkConfigListSize list_size = %d", list_size));
        EPGE_EXIT_DBG(("ENGAPITransportStreamGetClientNetworkConfigListSize"));
        return list_size;
    }



STATUS ENGAPITransportStreamGetFilteredTransportStreamListSize(
    _in_ TRANSPORT_STREAM_FILTER *ts_filter_params, _out_ USHORT *size)
{
    USHORT list_size = 0;
    STATUS status = ERROR;
    CLIENT_NETWORK_INFO data ;
    USHORT ntwrk_id = 0;
    USHORT delivery_tag_type = SATELLITE_DELIVERY_TAG;
    ULONG  num_of_del_in_long = 0;

    EPGE_ENTRY_DBG(("ENGAPITransportStreamGetFilteredTransportStreamListSize"));

    memset(&data, 0, sizeof(CLIENT_NETWORK_INFO));
    if ((ts_filter_params == NULL) || (size == NULL))
    {
        EPGE_ERROR_DBG((" ENGAPITransportStreamGetFilteredTransportStreamListSize: NULL input parameters!!!"));
        EPGE_EXIT_DBG(("ENGAPITransportStreamGetFilteredTransportStreamListSize"));

        return status;
    }

    switch(ts_filter_params->frontend_type)
    {
        case IP_FRONTEND:
            if (ts_filter_params->frontend_data.ip_data.retrieval_source == RETRIEVAL_SOURCE_CLIENT)
            {
                list_size = CLIENT_getDefaultTuningDataListSize(IP_DELIVERY_TAG);
                status = OK;
            }
            break;

        case SATELLITE_FRONTEND:
        case CABLE_FRONTEND:
        case TERRESTRIAL_FRONTEND:
            if (ts_filter_params->frontend_data.sat_data.retrieval_source == RETRIEVAL_SOURCE_NVRAM)
            {
                status = ENGAPIStorageGetTotalTransportStream(&list_size);
            }
            else if(ts_filter_params->frontend_data.sat_data.retrieval_source == RETRIEVAL_SOURCE_NIT)
            {
                ntwrk_id = CLIENT_GetPrimaryBroadcasterNetworkId();

                delivery_tag_type = TRANSPORTSTREAM_GetEntryPointTypeFromFrontEndType (ts_filter_params->frontend_type);

                status = APIGetNumberOfDeliveryDescriptors(ntwrk_id, delivery_tag_type,&num_of_del_in_long);
                if(status == OK)
                {
                    list_size = (USHORT)num_of_del_in_long;
                }
            }
            else
            {
                status = ENGAPIOnSimGetClientNetworkInfo((USHORT)ts_filter_params->frontend_data.sat_data.network_id, &data);
                if (status == OK)
                {
                    list_size = data.num_transponder;
                }
            }
            break;

        default:
            EPGE_DBG((" ENGAPITransportStreamGetFilteredTransportStreamListSize Invalid Front End Type"));
            break;
    }

    if (status == OK)
    {
        *size = list_size;
    }

    EPGE_DBG(("ENGAPITransportStreamGetFilteredTransportStreamListSize list_size = %d", *size));

    EPGE_EXIT_DBG(("ENGAPITransportStreamGetFilteredTransportStreamListSize"));

    return status;
}

STATUS ENGAPITransportStreamGetFilteredTransportStream(_in_ USHORT ep_index,
    _in_ TRANSPORT_STREAM_FILTER *ts_filter_params, _out_ TRANSPORT_STREAM* transport_stream)
{
    STATUS status = ERROR;
    USHORT source = EP_SOURCE_NVRAM ;
    CLIENT_NETWORK_INFO data ;

    EPGE_ENTRY_DBG(("ENGAPITransportStreamGetFilteredTransportStream"));

    memset(&data, 0, sizeof(CLIENT_NETWORK_INFO));
    if ((ts_filter_params == NULL) || (transport_stream == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPITransportStreamGetFilteredTransportStream : NULL Input Parameters!!!"));
        EPGE_EXIT_DBG((" ENGAPITransportStreamGetFilteredTransportStream"));

        return status;
    }

    switch (ts_filter_params->frontend_type)
    {
        case IP_FRONTEND:
            source = (USHORT)ts_filter_params->frontend_data.ip_data.retrieval_source;
            status = OK;
            break;

        case SATELLITE_FRONTEND:
        case CABLE_FRONTEND:
        case TERRESTRIAL_FRONTEND:
            source = (USHORT)ts_filter_params->frontend_data.sat_data.retrieval_source;
            status = OK;
            break;

        default:
            EPGE_ERROR_DBG(("ENGAPITransportStreamGetFilteredTransportStream : Invalid Front End Type"));
            break;
    }

    if (status == OK)
    {
        switch (source)
        {
            case RETRIEVAL_SOURCE_NVRAM:
                status = ENGAPIStorageGetTransportStream(ep_index, transport_stream, ts_filter_params->frontend_type);
                break;

            case RETRIEVAL_SOURCE_CLIENT:
                if (ts_filter_params->frontend_type == IP_FRONTEND)
                {
                    status = TRANSPORTSTREAM_GetTransportStream(ep_index,
                        ts_filter_params->frontend_type, transport_stream);
                }
                else
                {
                    status = ENGAPIOnSimGetClientNetworkInfo(
                        (USHORT)ts_filter_params->frontend_data.sat_data.network_id, &data);
                    if (status == OK)
                    {
                        *transport_stream = data.ts_list[ep_index];
                    }
                }
                break;

            case RETRIEVAL_SOURCE_NIT:
                status = GetNITTransportStreamInfo(ep_index,ts_filter_params->frontend_type, transport_stream);
                break;

            default:
                EPGE_ERROR_DBG(("ENGAPITransportStreamGetFilteredTransportStream : wrong source"));
                status = ERROR;
                break;
        }
    }

    EPGE_DBG(("ENGAPITransportStreamGetFilteredTransportStream : status = [0x%x]", status));
    EPGE_EXIT_DBG((" ENGAPITransportStreamGetFilteredTransportStream"));

    return status;
}



USHORT ENGAPITransportStreamGetClientNetworkConfigListSizeByCountry(
    _in_ COUNTRY_CODE country)
{
    USHORT list_size = 0;
    CLIENT_SATELLITE_IDS sat_ids = {{{0}}, };

    EPGE_ENTRY_DBG(("ENGAPITransportStreamGetClientNetworkConfigListSize"));

    sat_ids.country = country;
    /*Condition check for validating the country if it matches with
    client define then function returns OK*/
    if (OK == CLIENT_GetSatelliteIDsByCountry(&sat_ids))
    {
        list_size = EPGE_NV_MAX_LNB_CONFIG;
    }

    EPGE_DBG((" ENGAPITransportStreamGetClientNetworkConfigListSize list_size = %d", list_size));
    EPGE_EXIT_DBG(("ENGAPITransportStreamGetClientNetworkConfigListSize"));
    return list_size;
}

/* Gets the maximum number of supported user bands for the given SATCR */
STATUS
    ENGAPITransportStreamGetTotalSATCRConfig(_out_ USHORT *value ,_in_ UBYTE satcr_device,_in_ USHORT satcr_index)
    {
        STATUS              status          = OK;
        USHORT              no_of_device    = 0;
        UBYTE               idx             = 0;
        SATCR_DEVICE_INFO   *satcr_device_info = NULL;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamGetTotalSATCRConfig"));
        if (value != NULL)
        {
            *value  =  0;
            status = CLIENT_GetSATCRDevicesInfo(&satcr_device_info, &no_of_device);
            EPGE_DBG(("ENGAPITransportStreamGetTotalSATCRConfig: status = [%d]\
            satcr_device_info[%p] no_of_device[%d]", status, satcr_device_info, no_of_device));

            if ((status == OK) && (satcr_device_info != NULL) && (no_of_device != 0))
            {
                if (OK == STORAGE_GetSATCRIndexbyDeviceId(satcr_device, &idx))
                {
                    satcr_index = idx;
                    *value = (satcr_device_info + satcr_index)->maximum_user_band;
                }
            }
        }
        EPGE_EXIT_DBG(("ENGAPITransportStreamGetTotalSATCRConfig"));
        return OK;
    }

/* Gets the satellite/cable delivery descriptor for given service reference from NIT */
STATUS
    ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef( _in_ SERVICE_REF  *srv_ref,
        _out_ DELIVERY_DESC *del_desc)
    {
        STATUS    status   =   ERROR;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef"));
        EPGE_DBG(("ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef: Parameter: srv_ref = [%d:%d:%d] ", srv_ref->service_id, srv_ref->transport_stream_id, srv_ref->original_network_id));

        if( srv_ref != NULL  && del_desc  != NULL)
        {
            status = APIGetDeliveryDescriptor(srv_ref, del_desc);
        }
        EPGE_DBG((" ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef: status = %d", status));
        EPGE_EXIT_DBG(("ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef"));
        return status;
    }

STATUS ENGAPITransportStreamGetActiveDeliveryDescriptor(_out_ DELIVERY_DESC *del_desc)
{
    XCONNECTION         xconn           = XCONNECTION_INVALID;
    STREAM_TYPE         stream_type     = STREAM_TYPE_NONE;
    STATUS              status          = ERROR;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    XPVR_XCON_INFO      rb_xconn_info   = {0};
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

    EPGE_ENTRY_DBG(("ENGAPITransportStreamGetActiveDeliveryDescriptor"));

    if (del_desc != NULL)
    {
        status = ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, &stream_type);
        EPGE_DBG(("ENGAPITransportStreamGetActiveDeliveryDescriptor: xconn[%d] stream type[%d]",
            xconn, stream_type));
        if (status == OK)
        {
            if (stream_type == STREAM_TYPE_LIVE)
            {
                /* If live use the decode xconnection itself */
                status = OK;
            }
            else if ((stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK) ||
                     (stream_type == STREAM_TYPE_REVIEWBUFFER))
            {
                /* If RB or RB PB, use the RB xconnection which will be a recording
                   xconnection */
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                status = XTVREVIEWBUFFER_GetReviewBufferXconnInfo(&rb_xconn_info, &xconn);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
            }
            else if (stream_type == STREAM_TYPE_PLAYBACK)
            {
                /* While playback is going on, try to get the NULL consumer,
                   NULL consumer will always be created on home TS */
                status = APIGetXConnectionByType(&xconn, XCONNTYPE_NULL_CONSUMER);

                if (status != OK)
                {
                    /* If not able to find a NULL consumer, get a recording
                       xconnection and use it to get the delivery */
                    status = APIGetXConnectionByType(&xconn, XCONNTYPE_SCHEDULED_RECORD);
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPITransportStreamGetActiveDeliveryDescriptor: "
                    "Not Supported stream type [%d]", stream_type));
                status = ERROR;
            }
        }

        if(status == OK)
        {
            /* Get the delivery info for the corresponding xconnection */
            status = APIGetDeliveryDescByXconnection(del_desc, xconn);
        }

        EPGE_DBG(("ENGAPITransportStreamGetActiveDeliveryDescriptor: status[%d] "
            "delivery Tag[%d]", status, del_desc->tag));
    }
    EPGE_EXIT_DBG(("ENGAPITransportStreamGetActiveDeliveryDescriptor"));

    return status;
}

STATUS
    ENGAPITransportStreamGetCurrentServiceStatus(SERVICE_REF *service, SERVICE_STATUS *status)
    {
        STATUS xstatus = OK;
        XCONNECTION     xconn           = XCONNECTION_INVALID;
        STREAM_TYPE     stream_type     = STREAM_TYPE_NONE;

    EPGE_ENTRY_DBG(("ENGAPITransportStreamGetCurrentServiceStatus"));

    EPGE_DBG(("ENGAPITransportStreamGetCurrentServiceStatus: Parameter: service ref = [%d:%d:%d] ", service->service_id, service->transport_stream_id, service->original_network_id));

        ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, &stream_type) ;

        if(stream_type == STREAM_TYPE_NONE)
        {
            APIGetXConnectionByType(&xconn, XCONNTYPE_NULL_CONSUMER);
        EPGE_DBG(("ENGAPITransportStreamGetCurrentServiceStatus: APIGetXConnectionByType: NULL CONSUMER xconn = [%d]", xconn));

            xstatus = APICurrentServiceStatus (service, status, xconn);
        EPGE_DBG(("ENGAPITransportStreamGetCurrentServiceStatus: APICurrentServiceStatus: xstatus = [%d]", xstatus));
    }
    EPGE_EXIT_DBG(("ENGAPITransportStreamGetCurrentServiceStatus"));

        return xstatus;
    }

/* Gets the current decoding service locator  */
STATUS
    ENGAPITransportStreamGetCurrentServiceLocator(_out_ LOCATOR *service_loc)
    {
        STATUS              status         = ERROR;
        XSTATUS             xstatus        = XSTATUS_ERROR;
        STREAM_TYPE         stream_type    = STREAM_TYPE_NONE;
        XCONNECTION         xconn          = XCONNECTION_INVALID;
        SERVICE_STATUS      serv_status    = SS_SERVICE_UNAVAILABLE;

        EPGE_ENTRY_DBG(("ENGAPITransportStreamGetCurrentServiceLocator"));

        ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, &stream_type);

        if ( service_loc != NULL )
        {
            if ( stream_type == STREAM_TYPE_PLAYBACK )
            {
                APIGetXConnectionByType(&xconn, XCONNTYPE_NULL_CONSUMER);
            EPGE_DBG(("ENGAPITransportStreamGetCurrentServiceLocator: APIGetXConnectionByType: NULL CONSUMER xconn = [%d]", xconn));

                status = APICurrentServiceStatus ((SERVICE_REF *) &(service_loc->loc.srv_ref), &serv_status, xconn);
            EPGE_DBG(("ENGAPITransportStreamGetCurrentServiceLocator: APICurrentServiceStatus: status = [%d]", status));
            }
            else
            {
                xstatus = ENGAPIStreamStateGetServiceLocator(xconn, service_loc);
                if(xstatus == XSTATUS_OK)
                {
                    status = OK;
                }
                else
                {
                 EPGE_DBG((" ENGAPITransportStreamGetCurrentServiceLocator: ENGAPIStreamGetServiceLocator() status = %d", xstatus));
                }
            }
            service_loc->loc_type = LOCATOR_TYPE_DVB_SERVICE;
        }

        EPGE_DBG((" ENGAPITransportStreamGetCurrentServiceLocator status = %d", status));
        EPGE_EXIT_DBG(("ENGAPITransportStreamGetCurrentServiceLocator"));

        return status;
    }

BOOLEAN
    ENGAPITransportStreamIsAnyTunerMonitorSignalLock(void)
    {
        USHORT  tuner_index = 0;
        BOOLEAN monitor_status = FALSE;
    EPGE_ENTRY_DBG(("ENGAPITransportStreamIsAnyTunerMonitorSignalLock"));

        for(tuner_index=0; tuner_index<EPGE_MAX_NUM_TUNERS; ++tuner_index)
        {
            if(f_tuner_info[tuner_index].lock_monitored != 0)
            {
            EPGE_DBG(("ENGAPITransportStreamIsAnyTunerMonitorSignalLock: Tuner id [%d] is monitored ", tuner_index));
                monitor_status = TRUE;
                break;
            }
        }
    EPGE_EXIT_DBG(("ENGAPITransportStreamIsAnyTunerMonitorSignalLock"));
        return monitor_status;
    }

ULONG
    ENGAPITransportStreamGetTSBufferLevel()
    {
        STATUS status   = ERROR;
        XCONNECTION     xconn       = XCONNECTION_INVALID;
        ULONG   bufferlevel;

    EPGE_ENTRY_DBG(("ENGAPITransportStreamGetTSBufferLevel"));

        APIGetXConnectionByType(&xconn, XCONNTYPE_LIVE_VIEWING);
    EPGE_DBG(("ENGAPITransportStreamGetTSBufferLevel: APIGetXConnectionByType: Output: xconn id for XCONNTYPE_LIVE_VIEWING = [%d]", xconn));
        status = APIGetTSBufferLevel(xconn, &bufferlevel);
    EPGE_DBG(("ENGAPITransportStreamGetTSBufferLevel: APIGetTSBufferLevel: Output: status = [%d] bufferlevel = [%d]", status, bufferlevel));


    EPGE_EXIT_DBG(("ENGAPITransportStreamGetTSBufferLevel"));
        if(status==OK)
            return(bufferlevel);
        else
            return(0);
    }

void
    ENGAPISystemRegisterTSBufferThresholdNotificationHandler( _in_ TSBufferThresholdNotificationHandler handler)
    {
        EPGE_ENTRY_DBG(("ENGAPISystemRegisterCallerIDDetailsNotificationHandler"));
        EPGE_DBG(("ENGAPISystemRegisterTSBufferThresholdNotificationHandler: Paramter: handler = [%p]", handler));
        NotifyTSBufferThresholdHandler = handler;
        EPGE_EXIT_DBG(("ENGAPISystemRegisterCallerIDDetailsNotificationHandler"));
    }

STATUS  ENGAPITransportStreamGetDescriptorInfo(_in_ int table_id,_in_ int descriptor_tag,
                        _in_out_ UBYTE *descriptor_info,_in_out_ USHORT *length)
{
    STATUS              status      = ERROR;
    DESC_INPUT_DATA     desc_input  = {0};
    LINKAGE_REF         linkage_ref = {0};
    LOCATOR             service_locator = {0};

    desc_input.type.linkage_ref = &linkage_ref;
    desc_input.desc_num         = 1;

    if ((descriptor_info != NULL) && (length != NULL) && (*length != 0))
    {
        switch (table_id)
        {
        case NIT_TABLE_ID:
            status = ENGAPIStorageGetNetworkId(&linkage_ref.bat_nit_id);
            table_id = NIT;
            break;

        case BAT_TABLE_ID:
            status = VIDEOGUARD_GetBouquetID(&linkage_ref.bat_nit_id);
            table_id = BAT;
            break;

        case SDT_TABLE_ID:
            status = STREAMSTATE_GetCurrentDecoderServiceLocator(&service_locator);
            desc_input.type.service_ref = &(service_locator.loc.srv_ref);
            desc_input.tag = (UBYTE)(service_locator.loc_type);
            table_id = SDT;
            EPGE_DBG(("ENGAPITransportStreamGetDescriptorInfo :serv_ref = %u:%u:%u Tag[%d]",
                desc_input.type.service_ref->service_id, desc_input.type.service_ref->transport_stream_id,
                desc_input.type.service_ref->original_network_id, desc_input.tag));
            break;

        default:
            break;
        }
        if (status == OK)
        {
            EPGE_DBG(("ENGAPITransportStreamGetDescriptorInfo[APIGetDescriptor _in_ descriptor_tag = %d "
               "_in_ table_id =%d _in_ length =%d _in_ linkage_ref.bat_nit_id =%d]",
            descriptor_tag,table_id, *length,linkage_ref.bat_nit_id));

            status = APIGetDescriptor((DESC_TAG)descriptor_tag,(TABLE_TYPE) table_id, 0 ,
                                desc_input, descriptor_info, length);
            EPGE_DBG(("ENGAPITransportStreamGetDescriptorInfo[APIGetDescriptor status = %d length =%d]", status, *length));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPITransportStreamGetDescriptorInfo[TABLE ID NOT SUPPORTED  table_id = %d ]",table_id));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPITransportStreamGetDescriptorInfo[ NULL POINTER PASSED ]"));
    }
    return status;
}

STATUS ENGAPIRegisterHomeTSForSIMonitoring(void)
{
    SERVICE_REF         serv_ref     = {0};
    NVRAM_HOME_TS_REF   home_ts_ref  = {0};
    USHORT entry_point_index = 0;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIRegisterHomeTSForSIMonitoring"));

    if ((TRANSPORTSTREAM_GetEntryPointType() == CABLE_DELIVERY_TAG)&&
        (CLIENT_IsSIMonitoringEnabled() == TRUE))
    {
        status = ENGAPIStorageGetStartupEntryPointIndex (&entry_point_index, CABLE_FRONTEND);
        if (status == OK)
        {
            status = STORAGE_GetHomeTSRef(&home_ts_ref, entry_point_index);
            EPGE_DBG(("ENGAPIRegisterHomeTSForSIMonitoring[ status = %d home_ts_ref.ts_id = %d home_ts_ref.ts_id = %d ]",
            status, home_ts_ref.ts_id, home_ts_ref.nw_id));
            if (status == OK && home_ts_ref.ts_id != INVALID_TS_ID)
            {
                serv_ref.transport_stream_id = home_ts_ref.ts_id;
                serv_ref.original_network_id = home_ts_ref.nw_id;
                APIRegisterSIMonitoringTS(&serv_ref, 1, 0);
            }
            else
            {
                EPGE_DBG(("ENGAPIRegisterHomeTSForSIMonitoring: Not registering for SI monitoring"));
            }
        }
    }
    EPGE_EXIT_DBG(("ENGAPIRegisterHomeTSForSIMonitoring"));
    return status;

}

/*Method gets the primary front end type. It gets the available front end types from the core
and then checks the current front end type and if the current front end type is not IP_FRONTEND
then it returns the same, in case the front end type is IP_FRONTEND then it checks for the next
front end type if there is any and returns the same. If there is only one front end type and that is
IP_FRONTEND then it returns the same.*/
STATUS ENGAPITransportStreamGetPrimaryFrontEndType(
    _out_ ULONG *front_end_type)
{
    STATUS status = ERROR;
    UBYTE count =0;
    UBYTE num_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    EPGE_ENTRY_DBG(("ENGAPITransportStreamGetPrimaryFrontEndType"));

    if (front_end_type != NULL)
    {
        status = APIGetFrontEndTypes((FRONTEND_TYPE *)front_end_types, &num_front_end);
        if (status == OK)
       {
           for(count = 0; count < num_front_end; count++)
            {
                *front_end_type = front_end_types[count];
                if (front_end_types[count] != IP_FRONTEND)
                {
                    break;
                }
            }
        }
        EPGE_DBG(("ENGAPITransportStreamGetPrimaryFrontEndType: returned : front_end_type[%d]"
            "status[%d]", *front_end_type, status));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPITransportStreamGetPrimaryFrontEndType: front_end_type is NULL"));
    }
    EPGE_EXIT_DBG(("ENGAPITransportStreamGetPrimaryFrontEndType"));
    return status;
}

STATUS ENGAPITransportStreamGetFrontEndTypes(
    _out_ ULONG *front_end_types, _out_ USHORT *num_of_front_end)
{
    STATUS status = ERROR;
    UBYTE front_end_count = 0;

    EPGE_ENTRY_DBG(("ENGAPITransportStreamGetFrontEndTypes"));

    if ((front_end_types != NULL) && (num_of_front_end != NULL))
    {
        status = APIGetFrontEndTypes((FRONTEND_TYPE *)front_end_types, &front_end_count);
        if (status == OK)
        {
            *num_of_front_end = front_end_count;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPITransportStreamGetFrontEndTypes: front_end_types is NULL"));
    }
    EPGE_DBG(("ENGAPITransportStreamGetFrontEndTypes: returned : status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPITransportStreamGetFrontEndTypes"));
    return status;
}

STATUS ENGAPITransportStreamSetFrontEndTypes(
    _in_ ULONG *front_end_types, _in_ USHORT num_of_front_end)
{
    STATUS status = ERROR;
    USHORT  old_num_of_front_end = 0;
    ULONG old_front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    EPGE_ENTRY_DBG(("ENGAPITransportStreamSetFrontEndTypes"));

    if (front_end_types != NULL)
    {
        status = ENGAPITransportStreamGetFrontEndTypes(old_front_end_types, &old_num_of_front_end);
        if (status == OK)
        {
            status = APISetFrontEndTypes((FRONTEND_TYPE *)front_end_types, (UBYTE)num_of_front_end);
#ifdef FEATURE_HYBRID_SERVICE_LIST
            if ((status == OK) && (CLIENT_IsOpenBATFilteringEnabled() == FALSE))
            {
                /* Reset the global variables used for Manual tune. on selecting the
                   Front end in FTI case.*/
                ResetManualTuneGlobals();

                /*For Hybrid project (SAT and IP) whenever there is any change in front end type
                value, Engine has to take care for enabling or disableing the bouquet with CORE
                (Based on condition). For Example - In NVRAM stored front end type is Hybrid
                (SAT & IP) and Application has requested to change it to SAT then Engine has to
                disable the bouquet for IP front end type with Core(Other cases are also handled)*/
                VIDEOGUARD_ChangeBouquet(old_front_end_types, old_num_of_front_end,
                    front_end_types, num_of_front_end);

                if (IsFrontEndChanged(old_front_end_types, old_num_of_front_end,
                    front_end_types, num_of_front_end) == TRUE)
                {
                    /*Setting  BAT flush status to TRUE i.e. as front end is changed so BAT service
                    info has to be flushed out before creating a new BAT service array.*/
                    DVBSIM_SetBATFlushInfo(TRUE);
                }
            }
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
                /* Unified image skipped VIDEOGUARD_EnableBouquetID during HandleCAStatus_CA_SYSTEM_CONFIG.
                   So, unified image has to take care of enabling the SC bouquet id here after required FE type is set */
                EnableBouquetId();
#endif
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPITransportStreamSetFrontEndTypes: front_end_types is NULL"));
    }

    EPGE_DBG(("ENGAPITransportStreamSetFrontEndTypes: returned : status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPITransportStreamSetFrontEndTypes"));
    return status;
}

STATUS ENGAPITransportStreamGetStartupEntryPointInfo (_in_ ULONG frontendtype, _out_ USHORT *source, _out_ USHORT *ep_index)
{
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPITransportStreamGetStartupEntryPointInfo : frontendtype = [%d]", frontendtype));

    status = ENGAPIStorageGetStartupEntryPointIndex(ep_index, frontendtype);

    if ((OK == status) && (NULL != ep_index) && ((NULL != source)))
    {
        if (*ep_index < ENTRY_POINT_CLIENT_INDEX_BASE_OFFSET)
        {
            *source = EP_SOURCE_NVRAM;
        }
        else
        {
            *source = EP_SOURCE_CLIENT;
            *ep_index = *ep_index - ENTRY_POINT_CLIENT_INDEX_BASE_OFFSET;
        }
    }
    EPGE_DBG(("ENGAPITransportStreamGetStartupEntryPointInfo : status = [0x%x] source = [%d] index = [%d]", status, *source, *ep_index));
    return status;
}

STATUS ENGAPITransportStreamGetTSFromIndexSrc (_in_ USHORT ep_index,
   _in_ USHORT source, _in_ ULONG front_end_type, _out_ TRANSPORT_STREAM* transport_stream)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPITransportStreamGetTSFromIndexSrc"));
    EPGE_DBG(("ENGAPITransportStreamGetTSFromIndexSrc : get TS for index [%d] source = [%d] front_end_type = [%d]", ep_index, source, front_end_type));

    switch (source)
    {
        case EP_SOURCE_NVRAM:
            status = ENGAPIStorageGetTransportStream (ep_index, transport_stream, front_end_type);
            break;

        case EP_SOURCE_CLIENT:
            status = TRANSPORTSTREAM_GetTransportStream (ep_index, front_end_type, transport_stream);
            break;

        default:
            EPGE_DBG(("ENGAPITransportStreamGetTSFromIndexSrc : wrong source"));
            break;
    }

    EPGE_DBG(("ENGAPITransportStreamGetTSFromIndexSrc : status = [0x%x]", status));
    EPGE_EXIT_DBG((" ENGAPITransportStreamGetTSFromIndexSrc"));
    return status;
}

STATUS ENGAPITransportStreamGetDeliveryDescFromFreq(_in_out_ DELIVERY_DESC* delivery_desc)
{
    ULONG           num_of_desc_in_long     = 0;
    DELIVERY_DESC*  delivery_desc_list      = NULL;
    USHORT          network_id              = 0;
    UBYTE           desc_index              = 0;
    UBYTE           num_of_delivery_desc    = 0;
    STATUS          status                  = ERROR;

    do
    {
        if (NULL == delivery_desc)
        {
            EPGE_ERROR_DBG(("ENGAPITransportStreamGetDeliveryDescByFreq : NULL Arugment"));
            break;
        }

        /* Get Count */
        if ((OK != ENGAPIStorageGetNetworkId(&network_id)) ||
            (OK != APIGetNumberOfDeliveryDescriptors(network_id, delivery_desc->tag, &num_of_desc_in_long)) ||
            (num_of_desc_in_long == 0))
        {
            EPGE_ERROR_DBG(("ENGAPITransportStreamGetDeliveryDescByFreq : Get delivery count Failed. Tag[%d] Desc_count[%lu] NW_ID[%d]",
            delivery_desc->tag, num_of_desc_in_long, network_id));
            break;
        }

        EPGE_DBG(("ENGAPITransportStreamGetDeliveryDescByFreq : Tag[%d], Desc_count[%lu] NW_ID[%d]",
                delivery_desc->tag, num_of_desc_in_long, network_id));

        num_of_delivery_desc = (UBYTE)num_of_desc_in_long;

        /* Memory */
        delivery_desc_list = (DELIVERY_DESC *)APIMalloc(sizeof(DELIVERY_DESC) * num_of_delivery_desc);

        if (NULL == delivery_desc_list)
        {
            EPGE_ERROR_DBG(("ENGAPITransportStreamGetDeliveryDescByFreq : Allocation Failed"));
            break;
        }

        memset(delivery_desc_list, 0, (sizeof(DELIVERY_DESC) * num_of_delivery_desc));

        /* Set tag for all descritor list */
        for (desc_index = 0; desc_index < num_of_delivery_desc; desc_index++)
        {
            delivery_desc_list[desc_index].tag = delivery_desc->tag;
        }

        if (OK == APIGetDeliveryDescriptors(network_id, delivery_desc_list, &num_of_delivery_desc))
        {
            /* Get matching frequency descritor from list */
            status = GetDeliveryDescFromFreq(delivery_desc, delivery_desc_list, num_of_delivery_desc);
        }

        APIFree(delivery_desc_list);
    }while(FALSE);

    EPGE_DBG(("ENGAPITransportStreamGetDeliveryDescByFreq : Desc_count[%lu] NW_ID[%d] status[%d]",
        num_of_desc_in_long, network_id, status));
    return status;
}

STATUS ENGAPITransportStreamGetPreviousLockedSatelliteName(_out_ UBYTE *satellite_name)
{
    TRANSPORT_STREAM transport_stream = {};
    STATUS status = ERROR;
    USHORT ts_index = 0;
    CLIENT_NETWORK_INFO *network_info_list = NULL;
    CLIENT_NETWORK_INFO *network_info = NULL;
    USHORT num_configs = 0;
    USHORT idx = 0;

    if (!satellite_name)
    {
        EPGE_ERROR_DBG(("ENGAPITransportStreamGetPreviousLockedSatelliteName : invalid arg (satellite_name)"));
    }
    /* get the startup entry point INDEX as stored in NVRAM (general settings) */
    else if (OK != ENGAPIStorageGetStartupEntryPointIndex(&ts_index, SATELLITE_FRONTEND))
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetStartupEntryPointIndex : Failed for SATELLITE_FRONTEND"));
    }
    else if (OK != GetTSFromIndex (ts_index, SATELLITE_FRONTEND, &transport_stream))
    {
        EPGE_ERROR_DBG(("GetTSFromIndex : Failed to get transport stream for SATELLITE_FRONTEND, ts_index %d", ts_index));
    }
    else if (OK != CLIENT_GetNetworkInfoConfig(&network_info_list, &num_configs))
    {
        EPGE_ERROR_DBG(("CLIENT_GetNetworkInfoConfig: Failed to get client network config lists"));
    }
    else
    {
        for (idx = 0; idx < num_configs; idx++)
        {
            network_info = &(network_info_list[idx]);
            if (network_info->tuning_data.network.satellite.west_east_flag == transport_stream.ts_delivery_descriptor.network.satellite.west_east_flag &&
                    network_info->tuning_data.network.satellite.orbital_position == transport_stream.ts_delivery_descriptor.network.satellite.orbital_position)
            {
                APIStrnCpy(satellite_name,network_info->network_name,
                           EPGE_NV_MAX_SATELLITE_NAME);
                status = OK;
                break;
            }
        }
    }

    EPGE_DBG(("ENGAPITransportSTreamGetPreviousLockedSatelliteName: CLIENT_GetSatelliteName"
            "status = %d, satelliteName = %s, ts_index = %d", status, satellite_name, ts_index));

    return status;
}

#ifdef FEATURE_DEBUG_DIAGNOSTICS
STATUS ENGAPITransportStreamGetServiceTuneDiagnosticsInfo(
    _in_ ULONG buffer_size, _out_ UBYTE *diaginfo_buffer)
{
    STATUS status = ERROR;
    ULONG bytes_written = 0;
    ULONG total_bytes_written = 0;
    ULONG buff_size_available = 0;
    UBYTE start_string[] = "**** Tuner Diagnostics Info ****\r\n";
    UBYTE end_string[] = "************************************\r\n";
    ULONG start_end_string_size = strlen((char *)start_string) + strlen((char *)end_string) + 1;

    if ((diaginfo_buffer != NULL) && (buffer_size >= start_end_string_size))
    {
        do
        {
            /* Remaining buffer size */
            buff_size_available = buffer_size - start_end_string_size;

            bytes_written = snprintf((char *)diaginfo_buffer, buffer_size, (char *)start_string);
            /* Here no need to check for overlow. As it is taken care in the paramter
               validation that buffer size is more then start end string */

            total_bytes_written += bytes_written;

            if (f_scna_ncna_count)
            {
                if (f_scna_count)
                {
                    bytes_written = snprintf((char *)(diaginfo_buffer + total_bytes_written), buff_size_available,
                                        "\tSCNA Since Reboot: %lu\r\n",f_scna_count);

                    total_bytes_written += bytes_written;

                    if (bytes_written >= buff_size_available)
                    {
                        break;
                    }

                    buff_size_available -= bytes_written;
                    if (OK != GetSCNADiagnostics(&buff_size_available, &total_bytes_written, diaginfo_buffer))
                    {
                        break;
                    }
                }

                if (f_ncna_count)
                {
                    bytes_written = snprintf((char *)(diaginfo_buffer + total_bytes_written), buff_size_available,
                                        "\tNCNA Since Reboot: %lu\r\n",f_ncna_count);

                    total_bytes_written += bytes_written;
                    if (bytes_written >= buff_size_available)
                    {
                        break;
                    }

                    buff_size_available -= bytes_written;
                    if (OK != GetNCNADiagnostics(&buff_size_available, &total_bytes_written, diaginfo_buffer))
                    {
                        break;
                    }
                }
            }
            else
            {
                bytes_written = snprintf((char *)(diaginfo_buffer + total_bytes_written), buff_size_available,
                                    "\tNO INFORMATION AVAILABLE\r\n");

                total_bytes_written += bytes_written;
                if (bytes_written >= buff_size_available)
                {
                    break;
                }
            }

            snprintf((char *)(diaginfo_buffer + total_bytes_written), buffer_size, (char *)end_string);

            status = OK;
        }while(0);
    }

    return status;
}
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

#ifdef FEATURE_SWM_SUPPORT
void ENGAPITransportStreamStartSwmDetection(void)
{
    APIFTMConnect(FALSE);
}

void ENGAPITransportStreamStopSwmDetection(void)
{
    APIFTMCancelConnect();
}

void ENGAPITransportStreamRegisterSwmDetectionHandler(_in_ SwmStatusCallback handler)
{
    EPGE_ENTRY_DBG(("ENGAPITransportStreamRegisterSwmDetectionHandler"));
    EPGE_DBG(("ENGAPITransportStreamRegisterSwmDetectionHandler: Parameter: handler = [%p] ", handler));
    f_swm_status_callback = handler;
    /* Enables the receipt of SWM registration events from the SWM. */
    if (NULL != f_swm_status_callback)
    {
        APIFTMEnableEvents();
    }
    EPGE_EXIT_DBG(("ENGAPITransportStreamRegisterSwmDetectionHandler"));
}
#endif /* FEATURE_SWM_SUPPORT */

/*  Register the Transient Signal lock Event callback.    */
void ENGAPITransportStreamRegisterTransientSignalLockHandler(_in_ SignalLockCallback handler)
{
    EPGE_ENTRY_DBG(("ENGAPITransportStreamRegisterTransientSignalLockHandler"));
    EPGE_DBG(("ENGAPITransportStreamRegisterTransientSignalLockHandler: Parameter: handler = [%p]", handler));

    if (handler != NULL)
    {
        EPGE_DBG(("ENGAPITransportStreamRegisterTransientSignalLockHandler: Valid Handler id "));
        f_transient_signal_lock_callback = handler;
    }
    else
    {
        EPGE_DBG(("ENGAPITransportStreamRegisterTransientSignalLockHandler: Handler is NULL "));
        f_transient_signal_lock_callback = handler;
    }

    EPGE_EXIT_DBG(("ENGAPITransportStreamRegisterTransientSignalLockHandler"));
}

/****************Functions Internal To AppEngine ******************************/

STATUS
    TRANSPORTSTREAM_BufferThresholdHandler (_in_ ULONG event, _in_ void* payload)
{
    STATUS              status              =   ERROR;

    EPGE_DBG(("TRANSPORTSTREAM_BufferThresholdHandler: Received threshold notification - event = [0x%x]", event));

    if(NotifyTSBufferThresholdHandler != NULL)
    {
        if(event == EV_TSBUFFER_LOW_THRESHOLD_REACHED)
        {
            status = NotifyTSBufferThresholdHandler((UBYTE)TS_BUFFER_LOW_THRESHOLD);
        }
        else
        {
            status = NotifyTSBufferThresholdHandler((UBYTE)TS_BUFFER_HIGH_THRESHOLD);
        }
        EPGE_DBG(("TRANSPORTSTREAM_BufferThresholdHandler: Notified to Application - status = [%d]", status));
    }
    return status;
}

STATUS TRANSPORTSTREAM_AutoScanAtBootUp()
{
    STATUS status                           = OK;
    UBYTE ts_source_idx = 0;
    NETWORK_SEARCH_PARAM search_param   = {0};

    search_param.search_type            = NETWORK_SEARCH_TYPE_HOME;
    search_param.scan_mode              = NETWORK_SEARCH_SCAN_MODE_ALL;
    search_param.scan_type              = NETWORK_SEARCH_SCAN_TYPE_AUTO;
    search_param.delivery_desc_num      = 0;
    search_param.is_primary             = TRUE;
    search_param.stop_scan_on_ts_found  = TRUE;

    while (ts_source_idx < TS_SOURCE_MAX)
    {
        search_param.ts_sources[ts_source_idx] = TS_SOURCE_INVALID;
        ts_source_idx++;
    }

    status= NetworkSearch_StartSearch(&search_param, (NETWORK_INFO *)NULL, (UBYTE)0,
        (BOOLEAN)FALSE, TRUE);

    EPGE_DBG((" TRANSPORTSTREAM_AutoScanAtBootUp NetworkSearch_StartSearch status = %d", status));

    return status;
}

/* Module specefic function definitions */
void TRANSPORTSTREAM_Init()
{
    STATUS status = ERROR;
    BOOLEAN is_setup_done = FALSE;
    XCONNECTION xconn = XCONNECTION_INVALID;

    EPGE_ENTRY_DBG(("TRANSPORTSTREAM_Init"));

    /* Initialising the Tuner Info */
    TRANSPORTSTREAM_InitializeTunerInfo();

    /* Initialise the signal monitoring configuration*/
    InitialiseSignalInformationMonitoringConfig();

    if (TRUE == CLIENT_IsDVBTableSigningEnabled())
    {
        RegisterDynamicTablePassphrase();
    }

    EPGE_DBG(("TRANSPORTSTREAM_Init: APISetTSBufferInputThreshold: Input:"
        "Xconn = [%d] BufferHighThreshold = [%d] BufferLowThreshold = [%d]",
        xconn, CLIENT_GetTSBufferHighThreshold(), CLIENT_GetTSBufferLowThreshold()));

    APISetTSBufferInputThreshold(xconn, CLIENT_GetTSBufferHighThreshold(),
        CLIENT_GetTSBufferLowThreshold());

    status = STORAGE_IsBoxSetupDone(&is_setup_done);
    EPGE_DBG(("TRANSPORTSTREAM_Init: IsBoxSetupDone : status = %d",status));

    SetConfigParamOnInitialization( );
    if(is_setup_done == TRUE)
    {
#ifdef FEATURE_SWM_SUPPORT
        if (SWM == GetLnbMode())
        {
            APIFTMConnect(TRUE);
            APIFTMEnableEvents();
        }
        /* ULive02373908
         * TuneToTs() is called for SWM on tuner registration notifications.
         */
#else
        TuneToTs();
#endif /* FEATURE_SWM_SUPPORT */
    }
    else
    {
        EPGE_DBG(("TRANSPORTSTREAM_Init: Setup is not done"));
    }
    EPGE_EXIT_DBG((" TRANSPORTSTREAM_Init"));
}

void TRANSPORTSTREAM_DoManualTuneForIPFrontend (void)
{
    USHORT ts_index = 0;
    TRANSPORT_STREAM transport_stream = {{0}};
    STATUS status              =   ERROR;
    USHORT num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    status = ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end);

    if ((OK == status) && (TRUE == ENGAPIStorageIsSetupDone()) && (num_of_front_end > 1))
    {
        status = ENGAPIStorageGetStartupEntryPointIndex(&ts_index, IP_FRONTEND);
        EPGE_DBG(("TRANSPORTSTREAM_DoManualTuneForIPFrontend: for index [%d]", ts_index));

        /* get the default TRANSPORT_STREAM */
        status |= GetTSFromIndex (ts_index, IP_FRONTEND, &transport_stream);
        EPGE_DBG((" TRANSPORTSTREAM_DoManualTuneForIPFrontend : GetTSFromIndex"
            "status = %d,ts_index = %d", status,ts_index));

        if(OK == status)
        {
            status = TRANSPORTSTREAM_SelectSignalOnStartup(
                            (TRANSPORT_STREAM*) &transport_stream);
            EPGE_DBG(("TRANSPORTSTREAM_DoManualTuneForIPFrontend :  TRANSPORTSTREAM_SelectSignalOnStartup"
                " status = %d", status));
        }
    }
}

/*  Read Transponder-name of given index from the NVRAM,
Here 2nd argument 'transponderName' must be UBYTE array of size EPGE_NV_MAX_SATELLITE_NAME   */
STATUS
    TRANSPORTSTREAM_GetTransponderName(_in_ USHORT ts_index, _out_ UBYTE *transponderName)
    {
        STATUS status;
        NVRAM_ENTRY_POINT  entry_point;

        EPGE_ENTRY_DBG((" TRANSPORTSTREAM_GetTransponderName"));
        status = STORAGE_GetEntryPoint (&entry_point, ts_index);
        EPGE_DBG((" TRANSPORTSTREAM_GetTransponderName : STORAGE_GetEntryPoint status = %d,ts_index = %d", status,ts_index));
        if(status == OK)
        {
            memcpy((char*)transponderName,(char*)entry_point.satellite_name,EPGE_NV_MAX_SATELLITE_NAME*sizeof(UBYTE));
            EPGE_DBG((" TRANSPORTSTREAM_GetTransponderName : transponderName = %s",transponderName));
        }

        EPGE_EXIT_DBG((" TRANSPORTSTREAM_GetTransponderName"));
        return status;
    }

STATUS
    TRANSPORTSTREAM_SignalLockSwitch(_in_ USHORT tuner_id, _in_ BOOLEAN signal_notification)
    {
        STATUS status = ERROR;
        USHORT context_index = 0;
        USHORT time_out_value = CLIENT_GetTimeoutSignalLockNotification();

        EPGE_ENTRY_DBG((" TRANSPORTSTREAM_SignalLockSwitch"));

        if(tuner_id < EPGE_MAX_NUM_TUNERS)
        {
            f_tuner_info[tuner_id].suppress_signal_lock = signal_notification;

            GetIndexForPrimaryContext(&context_index);
            ClearTimer(context_index);

            if(signal_notification == FALSE)
            {
                EPGE_DBG(("TRANSPORTSTREAM_SignalLockSwitch: Signal lock notification timer started for Tuner id = [%d]", tuner_id));
                SetTimer(time_out_value*3, context_index);
            }
            status = OK;
        }
        EPGE_EXIT_DBG((" TRANSPORTSTREAM_SignalLockSwitch"));
        return status;
    }

/* Handler for EV_SERVICE_STATUS. The signal loss is notified to the
application after a delay of CLIENT_TIMEOUT_FOR_SIGNAL_LOCK_NOTIFICATION (Cfg.h).
The signal lock should be notified to the aplication immediately.
*/
STATUS TRANSPORTSTREAM_HandleServiceStatus(_in_ ULONG event,
    _in_ void* payload,_in_ BOOLEAN notify_epg)
{
    PL_SERVICE_STATUS*  service_status_payload  =   (PL_SERVICE_STATUS*)payload;
    SERVICE_STATUS      service_status          =   service_status_payload->status;
    STATUS status = ERROR;
    ULONG              tuner_id                =   0;
    static USHORT last_tuner_id[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
    static XCONNECTION         last_decoder_xconn[EPGE_MAX_NUMBER_OF_CONTEXTS]       =   {XCONNECTION_INVALID};
    XCONNECTION         cur_decoder_xconn       =   XCONNECTION_INVALID;
    BOOLEAN is_tuner_monitor_xconn = FALSE;
#ifdef PAT_PMT_NOTIFICATION
    BOOLEAN             is_tuning_status_set    =   FALSE;
    TUNING_STATUS       tuning_status           =   0;
    SERVICE_STATUS_ADDITIONAL_INFO ss_additional_info = {0};
    STATUS reason_status = ERROR;
#elif defined (FEATURE_IP_VOD)
    BOOLEAN             is_tuning_status_set    =   FALSE;
    SERVICE_STATUS_ADDITIONAL_INFO ss_additional_info = {0};
    STATUS reason_status = ERROR;
#elif defined (FEATURE_CABLE_VOD)
    SERVICE_STATUS_ADDITIONAL_INFO ss_additional_info = {0};
    STATUS reason_status = ERROR;
#endif
    STREAM_TYPE         stream_type             =   STREAM_TYPE_NONE;
    XCONNTYPE           xconn_type;
    DELIVERY_DESC       current_delivery_desc   = {0};
    API_DEVICE_INFO device_info = {NULL};
    API_TUNER_INFO tuner_info = {0};
    CONTEXT_ID      context_id;
    USHORT          context_index = 0;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG             msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    EPGE_ENTRY_DBG((" TRANSPORTSTREAM_HandleServiceStatus "));

    status = APIGetXConnectionType(service_status_payload->xconnection, &xconn_type);
    /* ULive01938516
     * For PIP, the xconn type can be only live viewing.
     * Therefore, if the xconn type is Live viewing, pick the corresponding context index(Primary/PIP).
     * for all other xconn types, pick context index as that of primary context.
     */
    if(xconn_type == XCONNTYPE_LIVE_VIEWING)
    {
        APIGetContextIDbyXConnection(service_status_payload->xconnection, &context_id);
        GetIndexFromContextID(context_id,&context_index);
        ENGAPIStreamStateGetCurrentDecoderInfoEx(context_id,&cur_decoder_xconn, &stream_type);
    }
    else
    {
        GetIndexForPrimaryContext(&context_index);
        ENGAPIStreamStateGetCurrentDecoderInfo(&cur_decoder_xconn, &stream_type);
    }

    APIGetDeliveryDescByXconnection(&current_delivery_desc, service_status_payload->xconnection);
    EPGE_DBG((" TRANSPORTSTREAM_HandleServiceStatus: APIGetXConnectionType: status = %d xconn_type = %d",status,xconn_type));

    EPGE_DBG(("TRANSPORTSTREAM_HandleServiceStatus: cur_decoder_xconn = [%d] "
        "Notfication received Xconn = [%d] Service Status = [%d]", cur_decoder_xconn,
        service_status_payload->xconnection, service_status));

    device_info.tuner_info = &tuner_info;

    status |= APIGetDeviceInfoByXconnection(service_status_payload->xconnection, DEVICE_TUNER, &device_info);
    EPGE_DBG((" TRANSPORTSTREAM_HandleServiceStatus: APIGetDeviceInfoByXconnection: status = %d tuner_id = %d",status,tuner_id));

    tuner_id = tuner_info.tuner_device_num;
    is_tuner_monitor_xconn = IsXConnectionUsedForTunerMonitoring(service_status_payload->xconnection);

    EPGE_DBG(("TRANSPORTSTREAM_HandleServiceStatus: is_tuner_monitor_xconn = %s ",is_tuner_monitor_xconn?"TRUE":"FALSE"));

    /* Need to clear the timer when there is no need to notify to EPG */
    if(notify_epg == FALSE)
    {
        ClearTimer(context_index);
    }

    /* Check for status to ensure that xconnection is still valid. */

    /* Engine needs to send the lock status for both the tuners during signal quality monitoring.
       If not monitoring then only for tuner0 */
    /* If service status is not for cur_decoder_xconn handle it here.
       We don't have to update the box status in this case. */
    if((status == OK) && (is_tuner_monitor_xconn) && (service_status_payload->xconnection != cur_decoder_xconn))
    {
        HandleTunerMonitoringServiceStatus(service_status, (USHORT)tuner_id, notify_epg, context_index);
    }
    /* ULive01132719: The service status coming for xconn type Netwrok file playback is
            not for tuner and engine should ignore this */
    else if ((status == OK) && (xconn_type != XCONNTYPE_NETWORK_FILE_PLAYBACK))
    {
       /* Service status is either handled for null consumer xconnection OR
              * for the current decoding xconnection OR locked scenario in playback */
        if ((cur_decoder_xconn == XCONNECTION_INVALID) ||
            (service_status_payload->xconnection == cur_decoder_xconn))
        {
            if (!is_tuner_monitor_xconn)
            {
                tuner_id = 0;
            }

            if ((tuner_id != last_tuner_id[context_index]) ||
                (last_decoder_xconn[context_index] != cur_decoder_xconn)
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT /*For MGW Client current decoder xconn is set on session started notification*/
                || (cur_decoder_xconn == XCONNECTION_INVALID)
#endif
                )
            {
                f_tuning_status[context_index].last_tuning_status = TUNING_STATUS_NOT_AVAILABLE;
                last_tuner_id[context_index] = tuner_id;
                last_decoder_xconn[context_index] = cur_decoder_xconn;
            }
#ifdef FEATURE_EMS_TEST_FRAME_WORK
            if (IsEMSRequestedTuneToChannel())
            {
                EPGE_DBG(("Sending Message to EMS tuner_id[%u] service_status[%u]",tuner_id,service_status));
                memset(&msg, 0, sizeof(EMS_SRV_MSG));
                msg.msg_class =E_EMS_SRV_CLASS_SERVICE_RUNNING_STATUS;
                msg.type = E_EMS_SRV_MSG_CLASS_TYPE_SERVICE_RUNNING_STATUS;
                msg.info.ems_tune_info.tuner_id= tuner_id;
                msg.info.ems_tune_info.tuning_status = service_status;
                EMS_SRV_SendMessage(&msg);
            }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */


            switch(service_status)
            {
                case SS_NO_SIGNAL_LOCK:
                    EPGE_DBG(("SS_NO_SIGNAL_LOCK current_tuning_status:%d ",f_tuning_status[context_index].current_tuning_status));
                    if (f_tuning_status[context_index].current_tuning_status == TUNING_STATUS_NOT_LOCKED)
                    {
                        if (TRUE == CLIENT_IsTransientSignalLockStatusEnabled())
                        {
                            EPGE_DBG(("CLIENT_IsTransientSignalLockStatusEnabled is enabled"));
                            if (f_transient_signal_lock_callback != NULL)
                            {
                                EPGE_DBG(("Invoke transient_signal_lock_callback with tuner_id:%d current_tuning_status:%d context_id:%d ",
                                    f_tuner_select_signal, f_tuning_status[context_index].current_tuning_status, context_id));
                                f_transient_signal_lock_callback(tuner_id, f_tuning_status[context_index].current_tuning_status);
                            }
                            else
                            {
                                EPGE_ERROR_DBG(("transient_signal_lock_callback is NULL"));
                            }
                        }
                    }
                    /* Fall Through */
                case SS_AWAITING_SIGNAL_LOCK:
                 if ((f_tuning_status[context_index].current_tuning_status != TUNING_STATUS_NOT_LOCKED)
                    || (f_tuning_status[context_index].notified_delivery_type != current_delivery_desc.tag)
                    || (is_tuner_monitor_xconn))
                {
                    EPGE_DBG(("TRANSPORTSTREAM_HandleServiceStatus: No signal notification event [%d]"
                        "received for tuner = [%d] xconn = [%d] context_index=%d context_id=%d", service_status,
                        tuner_id, service_status_payload->xconnection, context_index, context_id));
#ifdef FEATURE_HYBRID_SERVICE_LIST
                    if (IsValidNotification(cur_decoder_xconn, tuner_id, context_index) == TRUE)
#endif /*FEATURE_HYBRID_SERVICE_LIST*/
                    {
#ifdef FEATURE_IP_VOD
                        /* ULive01254866:Starting the TSTV with Speed Zero, Core won't start the stream.
                         * There is no further notification from Core after SS_AWAITING_SIGNAL_LOCK, instead Core
                         * will set reason info as suspended.
                         * 1. Engine need to convert the Tuning status SUSPENDED to PAUSED and inform to EPG.
                         *    State will reset in SS_SERVICE_RUNNING
                         * 2. Stop the Signal Lock Timer
                         * 3. Don't change the tuning status UNLOCKED since service is in STATE_PAUSE
                         * 4. Since no further notification from core, XLocater need to set on successful xconn configure
                         */
                        if (service_status == SS_AWAITING_SIGNAL_LOCK)
                        {
                            reason_status = APIGetServiceStatusInfo(service_status_payload->xconnection, SS_AWAITING_SIGNAL_LOCK, &ss_additional_info);
                            EPGE_DBG(("TRANSPORTSTREAM_HandleServiceStatus: reason_status = %d, reason = %d",
                                reason_status, ss_additional_info.serv_status_info.service_awaiting_lock_info.reason));

                            if ((reason_status == OK) &&
                                (ss_additional_info.serv_status_info.service_awaiting_lock_info.reason == SERVICE_STATUS_AWAITING_LOCK_REASON_SERVICE_SUSPENDED))
                            {
                                if (STREAMSTATE_HandleServiceSuspended(service_status))
                                {
                                    ClearTimer(context_index);
                                    notify_epg = FALSE;
                                    is_tuning_status_set = TRUE;
                                }
                            }
                        }

                        if (is_tuning_status_set == FALSE)
#endif
                        {
                            f_tuning_status[context_index].current_tuning_status = TUNING_STATUS_NOT_LOCKED;
                            f_tuning_status[context_index].current_delivery_type = current_delivery_desc.tag;
                        }
                        SendTunerLockNotification((USHORT) tuner_id, is_tuner_monitor_xconn, notify_epg, FALSE, service_status_payload, context_index);
                    }
                } 
                HandleServiceListUpdation(service_status, stream_type);
                break;

#ifdef PAT_PMT_NOTIFICATION
                case SS_SERVICE_UNAVAILABLE:
                {
                    reason_status = APIGetServiceStatusInfo(service_status_payload->xconnection, SS_SERVICE_UNAVAILABLE, &ss_additional_info);
                    EPGE_DBG(("TRANSPORTSTREAM_HandleServiceStatus: reason_status = %d, reason = %d",
                        reason_status, ss_additional_info.serv_status_info.serv_unavailable_info.reason));

                    if ((reason_status == OK) &&
                          (ss_additional_info.serv_status_info.serv_unavailable_info.reason == SERVICE_STATUS_INFO_PMT_PID_NOT_FOUND))
                    {
                        tuning_status = TUNING_STATUS_PMT_PID_UNAVAILABLE;
                    }
#ifdef FEATURE_CABLE_VOD
                    /* ULive01277576:Starting the TSTV with Speed Zero. There is no further STREAM_STATE notification
                     * from Core, instead Core will set reason info as suspended.
                     * 1. Engine need to convert the Tuning status SUSPENDED to PAUSED and inform to EPG.
                     *    State will reset in SS_SERVICE_RUNNING
                     * 2. Stop the Signal Lock Timer
                     * 3. Don't change the tuning status since service is in STATE_PAUSE and PR is not supported WZ
                     */
                    else if ((reason_status == OK) &&
                            (ss_additional_info.serv_status_info.serv_unavailable_info.reason == SERVICE_STATUS_INFO_STREAM_PAUSED))
                    {
                        if (STREAMSTATE_HandleServiceSuspended(service_status))
                        {
                            ClearTimer(context_index);
                        }
                            break;
                    }
#endif
                    else
                    {
                        tuning_status = TUNING_STATUS_SERVICE_UNAVAILABLE;
                    }
                    if( f_tuning_status[context_index].current_tuning_status != tuning_status)
                    {
                        /* set the current status to Service Unavailable */
                        f_tuning_status[context_index].current_tuning_status = tuning_status;
                        f_tuning_status[context_index].current_delivery_type = current_delivery_desc.tag;

                        if (CLIENT_IsParentalRatingNotHandledByCA() == TRUE)
                        {
                            HandleSIParentalProblem(tuning_status);
                        }
                        SendTunerLockNotification((USHORT) tuner_id, is_tuner_monitor_xconn, notify_epg, FALSE, service_status_payload,context_index);
                    }
                }
                break;
                case SS_NO_SERVICE_SELECTED:
                case SS_AWAITING_SERVICE_INFORMATION:
                if(!is_tuning_status_set)
                {
                    /* set the current status to locked */
                    f_tuning_status[context_index].current_tuning_status = TUNING_STATUS_LOCKED;
                    f_tuning_status[context_index].current_delivery_type = current_delivery_desc.tag;
                    is_tuning_status_set = TRUE;
                }
                case SS_SERVICE_RUNNING:
                if(!is_tuning_status_set && f_tuning_status[context_index].current_tuning_status != TUNING_STATUS_SERVICE_RUNNING)
                {
                    /* set the current status to Service Running */
                    f_tuning_status[context_index].current_tuning_status = TUNING_STATUS_SERVICE_RUNNING;
                    f_tuning_status[context_index].current_delivery_type = current_delivery_desc.tag;
                    is_tuning_status_set = TRUE;
                }

                GlowLedBasedonServiceType(payload);
                SendTunerLockNotification((USHORT) tuner_id, is_tuner_monitor_xconn, notify_epg, TRUE, service_status_payload,context_index);
                if(CLIENT_IsParentalRatingNotHandledByCA() == TRUE)
                {
                    if(f_tuning_status[context_index].current_tuning_status == TUNING_STATUS_SERVICE_RUNNING)
                    {
                        HandleSIParentalProblem(TUNING_STATUS_SERVICE_RUNNING);
                    }
                }
#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
                if (service_status == SS_SERVICE_RUNNING)
                {
                    STREAMSTATE_HandleServiceSuspended(service_status);
                }
#endif
                break;
#else
                case SS_SERVICE_UNAVAILABLE:
#ifdef FEATURE_CABLE_VOD
                    /* Refer CQ ULive01277576 above */
                    reason_status = APIGetServiceStatusInfo(service_status_payload->xconnection, SS_SERVICE_UNAVAILABLE, &ss_additional_info);
                    EPGE_DBG(("TRANSPORTSTREAM_HandleServiceStatus: reason_status = %d, reason = %d",
                        reason_status, ss_additional_info.serv_status_info.serv_unavailable_info.reason));
                    if ((reason_status == OK) &&
                            (ss_additional_info.serv_status_info.serv_unavailable_info.reason == SERVICE_STATUS_INFO_STREAM_PAUSED))
                    {
                        if (STREAMSTATE_HandleServiceSuspended(service_status))
                        {
                            ClearTimer(context_index);
                        }
                            break;
                    }
                    /* No break */
#endif
                case SS_NO_SERVICE_SELECTED:
                case SS_AWAITING_SERVICE_INFORMATION:
                case SS_SERVICE_RUNNING:

                if((f_tuning_status[context_index].current_tuning_status != TUNING_STATUS_LOCKED)|| (is_tuner_monitor_xconn))
                {
                    /* set the current status to locked */
                    EPGE_DBG(("TRANSPORTSTREAM_HandleServiceStatus: Signal locked notification event [%d] reveiced for tuner = [%d] xconn = [%d]", service_status, tuner_id, service_status_payload->xconnection));
#ifdef FEATURE_HYBRID_SERVICE_LIST
                    if (IsValidNotification(cur_decoder_xconn, tuner_id, context_index) == TRUE)
#endif /*FEATURE_HYBRID_SERVICE_LIST*/
                    {
                        f_tuning_status[context_index].current_tuning_status = TUNING_STATUS_LOCKED;
                        f_tuning_status[context_index].current_delivery_type = current_delivery_desc.tag;
                        SendTunerLockNotification((USHORT) tuner_id, is_tuner_monitor_xconn, notify_epg, TRUE, service_status_payload,context_index);
                    }
                }

                GlowLedBasedonServiceType(payload);

                if(CLIENT_IsParentalRatingNotHandledByCA() == TRUE)
                {
                    /* CQ ULive00871755: changed the condition check to initiate handling
                       of SI parental rating appropriately based on service status */
                   if(service_status == SS_SERVICE_RUNNING)
                   {
                       HandleSIParentalProblem(TUNING_STATUS_SERVICE_RUNNING);
                   }
                   else if(service_status == SS_SERVICE_UNAVAILABLE)
                   {
                       HandleSIParentalProblem(TUNING_STATUS_SERVICE_UNAVAILABLE);
                   }
                 }

#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
                if (service_status == SS_SERVICE_RUNNING)
                {
                    STREAMSTATE_HandleServiceSuspended(service_status);
                }
#endif
                 break;
#endif /* PAT_PMT_NOTIFICATION */

#ifdef TS_NOT_AVAILABLE_NOTIFICATION
                case SS_DELIVERY_NOT_FOUND_IN_NIT:
                {
                    if( f_tuning_status[context_index].current_tuning_status != TUNING_STATUS_DELIVERY_NOT_FOUNT_IN_NIT)
                    {
                        /* set the current status to Service Unavailable */
                        f_tuning_status[context_index].current_tuning_status = TUNING_STATUS_DELIVERY_NOT_FOUNT_IN_NIT;
                        f_tuning_status[context_index].current_delivery_type = current_delivery_desc.tag;

                        if (CLIENT_IsParentalRatingNotHandledByCA() == TRUE)
                        {
                            HandleSIParentalProblem(TUNING_STATUS_DELIVERY_NOT_FOUNT_IN_NIT);
                        }

                        SendTunerLockNotification((USHORT) tuner_id, is_tuner_monitor_xconn,notify_epg, FALSE, service_status_payload,context_index);
                    }
                }
                break;
#endif /* TS_NOT_AVAILABLE_NOTIFICATION */

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
                case SS_ATTEMPTING_ALTERNATE_FREQ:
                {
                    /* Attempting alternate frequency, no need to notify EPG on
                       alternate frequency notification */
                    EPGE_DBG(("TRANSPORTSTREAM_HandleServiceStatus: Tuning to Alternate Frequency "));
                    break;
                }

                case SS_MISMATCHED_TS_ID_IN_PAT:
                {
                    f_tuning_status[context_index].current_tuning_status = TUNING_STATUS_TS_ID_MISMATCH;
                    f_tuning_status[context_index].current_delivery_type = current_delivery_desc.tag;
                    SendTunerLockNotification((USHORT) tuner_id, is_tuner_monitor_xconn, notify_epg, TRUE, service_status_payload,context_index);
                    break;
                }

                case SS_DELIVERY_NOT_FOUND_IN_NIT:
                {
                    f_tuning_status[context_index].current_tuning_status = TUNING_STATUS_DELIVERY_NOT_FOUNT_IN_NIT;
                    f_tuning_status[context_index].current_delivery_type = current_delivery_desc.tag;
                    SendTunerLockNotification((USHORT) tuner_id, is_tuner_monitor_xconn, notify_epg, TRUE, service_status_payload,context_index);
                    break;
                }
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */

                case SS_TUNER_NON_EXISTENT:
                {
                    f_tuning_status[context_index].current_tuning_status = TUNING_STATUS_TUNER_NON_EXISTENT;
                    f_tuning_status[context_index].current_delivery_type = current_delivery_desc.tag;
                    SendTunerLockNotification((USHORT) tuner_id, is_tuner_monitor_xconn, notify_epg, TRUE, service_status_payload,context_index);
                    break;
                }

                default:
                    EPGE_ERROR_DBG(("TRANSPORTSTREAM_HandleServiceStatus: Unknown Service"
                        "Status Received - service_status = [%d]", service_status));
                break;
            }
            if ((stream_type == STREAM_TYPE_LIVE) && (!is_tuner_monitor_xconn))
            {
                /* Notify the Service status to Usermonitoring module*/
                USERMONITORING_HandleServiceStatus(service_status);
            }
        }
        else
        {
            status = APIGetXConnectionType(cur_decoder_xconn, &xconn_type);
            EPGE_DBG((" TRANSPORTSTREAM_HandleServiceStatus: APIGetXConnectionType: status = %d xconn_type = %d",status,xconn_type));

            if ((xconn_type == XCONNTYPE_PLAYBACK) ||
                (xconn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK))
            {
                switch(service_status)
                {
                    case SS_NO_SIGNAL_LOCK:
                    case SS_AWAITING_SIGNAL_LOCK:
                    {
                        f_tuning_status[context_index].current_tuning_status = TUNING_STATUS_NOT_LOCKED;
                        f_tuning_status[context_index].notified_tuning_status = TUNING_STATUS_NOT_LOCKED;
                    }
                    break;

                    case SS_NO_SERVICE_SELECTED:
                    case SS_AWAITING_SERVICE_INFORMATION:
                    case SS_SERVICE_UNAVAILABLE:
                    case SS_SERVICE_RUNNING:
                    {
                        f_tuning_status[context_index].current_tuning_status = TUNING_STATUS_LOCKED;
                        f_tuning_status[context_index].notified_tuning_status = TUNING_STATUS_LOCKED;
                    }
                    break;
                    default:
                     EPGE_ERROR_DBG(("TRANSPORTSTREAM_HandleServiceStatus: Unknown Service"
                        "Status Received - service_status = [%d]", service_status));
                    break;
                }

                EPGE_DBG(("TRANSPORTSTREAM_HandleServiceStatus: Service Status"
                    "notification ignored for Tuner = [%d]  xconnection = [%d]", tuner_id,
                    service_status_payload->xconnection));
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("TRANSPORTSTREAM_HandleServiceStatus: APIGetXConnectionType() or "
            "APIGetDeviceInfoByXconnection() failed. Hence, Service Status notification "
            "is ignored, as X-connection may be no more valid."));
    }

    EPGE_EXIT_DBG((" TRANSPORTSTREAM_HandleServiceStatus"));
    return STATUS_CONTINUE;
}

STATUS
    TRANSPORTSTREAM_PropagateEvent (_in_ ULONG event, _in_ void* payload)
    {
        STATUS  status  = OK;
        /* In this there is no need to notify the event to EPG. */
        status = TRANSPORTSTREAM_HandleServiceStatus(event,payload,FALSE);

        return status;
    }


STATUS TRANSPORTSTREAM_TriggerLastServiceStatus(void)
{
    USHORT tuner_index = 0;

    /*ULive00761482:
    Engine needs to give call back for the live tuner only.
    Maintaining tuner id based signal status are not required for live.
    It is required only for signal monitoring */

    /* Notify the signal status only if the registered tuner
        is the same as that of the tuner that is locked */
    NotifyLastServiceStatus(tuner_index);

    return OK;
}

/*  Handler for EV_SIGNAL_QUALITY, Needed to notify the signal  level and the
bit error rate to application.  */
STATUS
    TRANSPORTSTREAM_HandleSignalQuality(_in_ ULONG event, _in_  void* payload)
    {
        uint32_t            bit_error_rate  = 0;
        UBYTE               signal_strength = 0;
        UBYTE               signal_quality  = 0;
        USHORT              tuner_id        = 0;

        EPGE_ENTRY_DBG((" TRANSPORTSTREAM_HandleSignalQuality"));

        ExtractSignalQualityInformation(payload, &bit_error_rate, &signal_strength, &signal_quality, &tuner_id);

        EPGE_DBG(("TRANSPORTSTREAM_HandleSignalQuality: Event Received - Payload - tuner_id = %d bit_error_rate = %d signal_strength = %d signal_quality = %d", tuner_id, bit_error_rate, signal_strength, signal_quality));


        if(f_signal_quality_callback != NULL)
        {
            f_signal_quality_callback(tuner_id, bit_error_rate, signal_strength, signal_quality);
        }

        EPGE_EXIT_DBG((" TRANSPORTSTREAM_HandleSignalQuality"));
        return STATUS_CONTINUE;
    }

/*  Handler for EV_SIGNAL_QUALITY_XT, needed to notify the bit error rate, signal level and the
carrier noise ratio to application.  */
STATUS
    TRANSPORTSTREAM_HandleSignalQualityEx(_in_ ULONG event, _in_  void* payload)
    {
        uint32_t                bit_error_rate         = 0;
        USHORT                  carrier_noise_ratio    = 0;  /*CSCuy17200-changed the data type to USHORT as value given by MW is in multiples of 10dB and can exceed 255*/
        UBYTE                   signal_strength        = 0;
        UBYTE                   signal_quality         = 0;
        UBYTE                   monitoring_index       = 0;
        USHORT                  tuner_id               = 0;
        PL_SIGNAL_QUALITY       signal_quality_payload = {0};
        PL_SIGNAL_QUALITY_XT    *signal_payload        = (PL_SIGNAL_QUALITY_XT*) payload;
        USHORT                  transport_stream_id    = 0;
        TRANSPORT_REF transport_ref= {0};
        STATUS  status  = NOT_OK;

        EPGE_ENTRY_DBG((" TRANSPORTSTREAM_HandleSignalQualityWithCNR"));

        signal_quality_payload.error_count   = signal_payload->error_count;
        signal_quality_payload.error_window  = signal_payload->error_window;
        signal_quality_payload.signal_level  = signal_payload->signal_level;
        signal_quality_payload.signal_margin = signal_payload->signal_margin;
        signal_quality_payload.xconnection   = signal_payload->xconnection;

        status = APIGetCurrentTransportRef(signal_payload->xconnection,&transport_ref);
        ExtractSignalQualityInformation((void*)&signal_quality_payload, &bit_error_rate, &signal_strength, &signal_quality, &tuner_id);

        carrier_noise_ratio  = signal_payload->carrier_noise;

        if(status == OK)
        {
            transport_stream_id    =   transport_ref.transport_stream_id;
        }
        EPGE_DBG(("TRANSPORTSTREAM_HandleSignalQualityEx: Event Received - Payload - tuner_id = %d bit_error_rate = %d signal_strength = %d signal_quality = %d carrier_noise_ratio = %d ", tuner_id, bit_error_rate, signal_strength, signal_quality, carrier_noise_ratio));

        if (f_signal_information_monitoring_callback != NULL)
        {
            for (monitoring_index = 0; monitoring_index < MAX_MONITORING_XCONNECTIONS; monitoring_index++)
            {
                if ((f_signal_monitoring_config[monitoring_index].is_monitoring_enabled == TRUE) &&
                    (f_signal_monitoring_config[monitoring_index].monitoring_xconn == signal_quality_payload.xconnection))
                {
                    f_signal_information_monitoring_callback(
                                        f_signal_monitoring_config[monitoring_index].signal_source_mask,
                                        bit_error_rate, signal_strength,
                                        signal_quality, carrier_noise_ratio);
                }
            }
        }

        if(f_signal_quality_ex_callback != NULL)
        {
            if (f_tuner_info[tuner_id].is_quality_ex_monitored == TRUE)
            {
                f_signal_quality_ex_callback(tuner_id, bit_error_rate, signal_strength, signal_quality, carrier_noise_ratio,transport_stream_id);
            }
        }

        if(f_tms_signal_quality_ex_callback != NULL)
        {
            if (f_tuner_info[tuner_id].is_quality_ex_monitored == TRUE)
            {
                f_tms_signal_quality_ex_callback(tuner_id, bit_error_rate, signal_strength, signal_quality, carrier_noise_ratio,transport_stream_id);
            }
        }

        EPGE_EXIT_DBG((" TRANSPORTSTREAM_HandleSignalQualityEx"));
        return STATUS_CONTINUE;
    }

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
STATUS
    TRANSPORTSTREAM_HandleSubtitleLanguage(_in_ ULONG event, _in_  void* payload)
{
    PL_LANG_STATUS *subtitle_payload = (PL_LANG_STATUS*)payload;

    EPGE_ENTRY_DBG((" TRANSPORTSTREAM_HandleSubtitleLanguage"));

    if(subtitle_payload->opt == DEFAULT_LANG)
    {
        EPGE_DBG(("TRANSPORTSTREAM_HandleSubtitleLanguage: Subtitles disabled"));
        ENGAPIStreamDisplaySubtitles(FALSE);
    }
    else
    {
        EPGE_DBG(("TRANSPORTSTREAM_HandleSubtitleLanguage: Subtitles enabled"));
        ENGAPIStreamDisplaySubtitles(TRUE);
    }

    EPGE_EXIT_DBG((" TRANSPORTSTREAM_HandleSubtitleLanguage"));
    return OK;
}
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */

static BOOLEAN ProcessTransportStreamEvent(ULONG event)
{
    STATUS status = ERROR;
    BOOLEAN process = TRUE;
    BOOLEAN is_setup_done = FALSE;

    status = STORAGE_IsBoxSetupDone(&is_setup_done);

    if ((OK == status) && (FALSE ==is_setup_done) && 
        (TRUE == DVBSIM_IsDCSSLNBReprogramScanInProgress()))
    {
        switch (event)
        {
            case EV_SIGNAL_QUALITY_XT:
            case EV_SERVICE_STATUS:
                process = FALSE;
            break;
        }
    }
    return process;
}

/*  Main Handler for the Frontend related events
which calls functions for respective events      */
STATUS
    TRANSPORTSTREAM_Handler (_in_ ULONG event, _in_ void* payload)
    {
        STATUS      status = STATUS_CONTINUE;
        XCONNECTION     xconn           = XCONNECTION_INVALID;
        XCONNECTION monitor_xconn       = XCONNECTION_INVALID;
        USHORT monitoring_index = 0;
        USHORT tuner_index = 0;
        PL_LNB_OVERCURRENT_STATUS *lnb_overcurrent_status = {0};

        EPGE_ENTRY_DBG((" TRANSPORTSTREAM_Handler"));

        if (FALSE == ProcessTransportStreamEvent(event))
        {
            return status;
        }

        switch(event)
        {
        case EV_SIGNAL_QUALITY:
            TRANSPORTSTREAM_HandleSignalQuality(event, payload);
            break;
        case EV_SIGNAL_QUALITY_XT:
            TRANSPORTSTREAM_HandleSignalQualityEx(event, payload);
            break;
        case EV_SERVICE_STATUS:
            TRANSPORTSTREAM_HandleServiceStatus(event, payload,TRUE);
            break;
#ifdef FEATURE_SI_MONITORING
        case EV_HOME_TS_MONITORING_STATUS:
            SIMONITORING_Handler(event,payload);
            break;
#endif /*FEATURE_SI_MONITORING*/

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
        case EV_MFN_ALTERNATE_FREQUENCY_LOCKED:
        case EV_MFN_ALTERNATE_FREQUENCY_LOCKED_EX:
            ONSIM_HandleMFNAlternateFreqLocked(event, payload);
            status = OK;
            break;
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */

        case EV_NETWORK_SEARCH_MODE_START:
        case EV_NETWORK_SEARCH_MODE_PROGRESS:
        case EV_NETWORK_SEARCH_MODE_TS_FOUND:
        case EV_NETWORK_SEARCH_MODE_TS_FOUND_EX:
        case EV_NETWORK_SEARCH_MODE_STOP:
        case EV_NEW_CHANNEL_DEFINITION:
        case EV_NEW_CHANNEL_DEFINITION_EX:
        case EV_NOTIFY_HOME_TS_FOUND:
        case EV_NIT_ACQUIRED_ON_HOME_TS:
        case EV_NETWORK_SEARCH_MODE_TS_STATUS:
#ifdef FEATURE_SARFT_SUPPORT
        case EV_NETWORK_SEARCH_MODE_BAT_FINISHED:
#endif
            status=NetworkSearch_Handler(event, payload);
            break;
        case EV_XCONNECTION_NEW_STATUS:
            EPGE_DBG(("TRANSPORTSTREAM_Handler: EV_XCONNECTION_NEW_STATUS received "));
            NetworkSearch_Handler(event, payload);
            if(f_waiting_for_null_cons == TRUE)
            {
                status = APIGetXConnectionByType(&xconn, XCONNTYPE_NULL_CONSUMER);
                EPGE_DBG(("TRANSPORTSTREAM_Handler: APIGetXConnectionByType: Output: "
                    "status = %d NULL CONSUMER xconn = %d ", status, xconn));


                if((status == OK) && (f_tuner_select_signal < EPGE_MAX_NUM_TUNERS))
                {
                    status = SelectDeliveryDescriptor((USHORT)f_tuner_select_signal,
                        &f_tuner_info[f_tuner_select_signal].active_delivery_desc, xconn, TRUE);
                }

                f_waiting_for_null_cons = FALSE;

                if(status == OK)
                {
                    for(tuner_index=0; tuner_index < EPGE_MAX_NUM_TUNERS; ++tuner_index)
                    {
                        if (f_tuner_info[tuner_index].waiting_for_null_cons)
                        {
                            if(f_tuner_info[tuner_index].is_quality_monitored)
                            {
                                RequestSignalQualityEvents(tuner_index,TRUE,REGULAR);
                            }
                            else if(f_tuner_info[tuner_index].is_quality_ex_monitored)
                            {
                                RequestSignalQualityEvents(tuner_index,TRUE,EXTENDED);
                            }
                        }
                    }
                }
                if(status == OK && f_signal_information_monitoring_callback != NULL )
                {
                    for(monitoring_index = 0; monitoring_index < MAX_MONITORING_XCONNECTIONS; monitoring_index++)
                    {
                        if((f_signal_monitoring_config[monitoring_index].is_monitoring_enabled == TRUE)
                            &&(f_signal_monitoring_config[monitoring_index].waiting_for_null_cons == TRUE)
                            &&( ((f_signal_monitoring_config[monitoring_index].signal_source_mask & TUNER_MASK) == TUNER_MASK) ||
                               ((f_signal_monitoring_config[monitoring_index].signal_source_mask & TUNER_TYPE_MASK) == TUNER_TYPE_MASK)) )
                        {
                            EPGE_DBG(("TRANSPORTSTREAM_Handler: APIStartTuningMonitoring: signal_source_mask [0x%x]",f_signal_monitoring_config[monitoring_index].signal_source_mask));
                            status = RequestSignalInformationMonitoring(f_signal_monitoring_config[monitoring_index].signal_source_mask,
                                &f_signal_monitoring_config[monitoring_index].signal_monitor_param, TRUE , &monitor_xconn);
                            if(status == OK )
                            {
                                f_signal_monitoring_config[monitoring_index].monitoring_xconn = monitor_xconn;
                            }
                            else
                            {
                                f_signal_monitoring_config[monitoring_index].is_monitoring_enabled = FALSE;
                                f_signal_monitoring_config[monitoring_index].signal_source_mask= 0;
                                f_signal_monitoring_config[monitoring_index].monitoring_xconn = XCONNECTION_INVALID ;
                                memset(&f_signal_monitoring_config[monitoring_index].signal_monitor_param, 0x00,
                                    sizeof(SIGNAL_MONITOR_PARAM));
                            }
                            f_signal_monitoring_config[monitoring_index].waiting_for_null_cons = FALSE;
                        }
                    }

                }
                status = OK;
            }
            break;
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
        case EV_CURRENT_SUBTITLE_LANGUAGE:

    /* Currently this functionality is achieved by Core config param
     * DISABLE_SUBTITLES_IN_DEFAULT_LANGUAGE */
#if 0
            if(TRUE == CLIENT_DisableSubtitlesInDefaultLanguage())
            {
                status = ENGAPIContextGetPrimaryContextID(&context_id);
                if (OK == status)
                {
                    ENGAPIStreamStateGetCurrentDecoderInfo(context_id, &xconn,&stream_type);
                }
                /* Removed the condition check for ULive00775961, as per the CORE and architects
                    view Play speed is internal to CORE, its CORE's responsibility to ensure that subtitles
                    are not displayed during trickmodes which is already handled in CORE*/
                if((stream_type == STREAM_TYPE_LIVE) || (stream_type == STREAM_TYPE_PLAYBACK)
                        || (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK) ||
                        (stream_type == STREAM_TYPE_HTTP_PLAYBACK))
                {
                    status = TRANSPORTSTREAM_HandleSubtitleLanguage(event, payload);
                }
            }
#endif
            status = OK;
            break;
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */
        case EV_LNB_OVERCURRENT_STATUS:
            lnb_overcurrent_status = (PL_LNB_OVERCURRENT_STATUS*)payload;
            SYSTEM_DeviceStatusHandler( DEVICE_TYPE_LNB, DEVICEINFO_DEVICE_ALL, DEVICE_STATUS_MODE_POWER_STATE, lnb_overcurrent_status->lnb_status);
            break;
        default:
            break;
        }
        EPGE_EXIT_DBG((" TRANSPORTSTREAM_Handler"));
        return status;
    }
#ifdef FEATURE_SWM_SUPPORT
STATUS TRANSPORTSTREAM_SwmStatusHandler(_in_ ULONG event, _in_ void *payload)
{
  EPGE_ENTRY_DBG(("TRANSPORTSTREAM_SwmStatusHandler"));
  EPGE_DBG(("TRANSPORTSTREAM_SwmStatusHandler: event = %u",event));

  switch(event)
  {
    case EV_FTM_DETECTION_STATUS:
        HandleSwmDetectionStatus(payload);
        break;
    case EV_FTM_TUNER_STATUS:
        HandleTunerRegistrationStatus(payload);
        break;
    default:
        break;
  }
  EPGE_EXIT_DBG(("TRANSPORTSTREAM_SwmStatusHandler"));
  return OK;
}
#endif /* FEATURE_SWM_SUPPORT */

static STATUS SetTablePIDForSuperLNBFromPAIT(void)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG((" SetTablePIDForSuperLNBFromPAIT"));
#ifdef FEATURE_DCSS_REPROGRAMMING
    {
        ULONG ghost_nit_pid = INVALID_PID;
        BOOLEAN is_super_lnb_active = FALSE;
        DCSS_REPROGRAMMING_CONFIGURATION dcss_reprogramming_config = {0};

        status = CLIENT_GetDcssReprogrammingConfiguration(&dcss_reprogramming_config);
        EPGE_DBG((" dcss_reprogramming_config.dynamic_dcss_flag: %x",dcss_reprogramming_config.dynamic_dcss_flag));
        if ((status == OK) && (dcss_reprogramming_config.dynamic_dcss_flag == TRUE))
        {
          /*Check if SuperLNB is active or not */
        status = STORAGE_IsSuperLNBModeActive(&is_super_lnb_active);
        EPGE_DBG(("SetTablePIDForSuperLNBFromPAIT: status for : %d is_super_lnb_active: %d ",status,is_super_lnb_active));
        if ((OK == status) && (TRUE == is_super_lnb_active))
        {
          /*Get GHOST NIT PID*/
            status = DCSSReprogram_GetLastReprogStageNITPid(&ghost_nit_pid);
          EPGE_DBG(("DCSS_GetGHOSTNITPID: status: %d, ghost_nit_pid: %x ",status,ghost_nit_pid));
          if((status == OK) && (ghost_nit_pid != INVALID_PID))
          {
          /*Set GHOST NIT PID*/
          status = APISetTablePID(NIT, ghost_nit_pid);
          }
          else
          {
           EPGE_ERROR_DBG(("Failed to get GHOST NIT PID"));
          }
        }
        else
        {
          EPGE_ERROR_DBG(("SuperLNB mode is not active"));
        }
        }
        else
        {
          EPGE_ERROR_DBG(("Dynamic reprogramming not enabled"));
        }
    }
#endif
    EPGE_DBG(("SetTablePIDForSuperLNBFromPAIT: Return Status = %u", status));
    EPGE_EXIT_DBG((" SetTablePIDForSuperLNBFromPAIT"));

    return status;
}


static STATUS SetTablePIDForSuperLNB(void)
{
   TABLE_TYPE_PID      table_typepid = {0};
   USHORT              pid_index = 0;
   BOOLEAN             is_super_lnb_active = FALSE;
   USHORT              nit_pid = 0;
   STATUS status =      OK;

   EPGE_ENTRY_DBG((" SetTablePIDForSuperLNB"));
   if( CLIENT_EnableNonStdTablePID() == TRUE)
   {
        for(pid_index = 0; pid_index < CLIENT_GetMaxTablePidInfo(); pid_index++)
        {
            status = CLIENT_GetTablePidData(pid_index, &table_typepid);
            if(status == OK)
            {
                status = STORAGE_IsSuperLNBModeActive(&is_super_lnb_active);
                EPGE_DBG(("SetTablePIDForSuperLNB: status for : %d is_super_lnb_active: %d table_type: %d \n",status,is_super_lnb_active,table_typepid.table_type));
                if ((OK == status) && (TRUE == is_super_lnb_active))
                {
                    if((TRUE == CLIENT_EnableChannelStackingLNBFSupport()) && (NIT == table_typepid.table_type))
                    {
                        /*If DCSS NIT PID is persisted use that value*/
                        if (OK == ENGAPIStorageGetDCSSNITPID(&nit_pid))
                        {
                            table_typepid.pid = nit_pid;
                        }
                        status = APISetTablePID(table_typepid.table_type, table_typepid.pid);
                        EPGE_DBG(("SetTablePIDForSuperLNB: APISetTablePID for : %d %d \n",table_typepid.table_type,table_typepid.pid));
                    }
                }
            }
        }
    }
   else
   {
       SetTablePIDForSuperLNBFromPAIT();
       EPGE_DBG(("SetTablePIDForSuperLNB: SetTablePIDForSuperLNBFromPAIT =  %d \n"));
   }

  EPGE_DBG(("SetTablePIDForSuperLNB: Return Status = %u", status));
   EPGE_EXIT_DBG((" SetTablePIDForSuperLNB"));
   return status;
}

/* Tunes to the given TransportStream (during initialisation only) */
STATUS TRANSPORTSTREAM_SelectSignalOnStartup(
    _in_ TRANSPORT_STREAM* transportStream)
{
    STATUS status = ERROR;
    DELIVERY_DESC d_desc = {0};
    PL_NOTIFY_MANUAL_TUNE_INITIATED pl = {0};
#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
    UBYTE purchase_mode = 0;
#endif
    USHORT context_index = 0;
    ULONG front_end_type = INVALID_FRONTEND;


    EPGE_ENTRY_DBG((" TRANSPORTSTREAM_SelectSignalOnStartup"));
    if(transportStream != NULL)
    {
        d_desc = transportStream->ts_delivery_descriptor;
        EPGE_DBG(("TRANSPORTSTREAM_SelectSignalOnStartup: APIManualTune called to tune"
            "to transport stream id = [%d:%d] name = [%s]", transportStream->ts_tid,
            transportStream->ts_nid, transportStream->ts_name));

#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
        status = ENGAPIStorageGetBoxPurchaseMode(&purchase_mode);
        if ((OK == status) && (purchase_mode != THIRD_PARTY_PURCHASE_MODE))
#endif
        {
            status = SetTablePIDForSuperLNB();
            if (OK == status)
            {
                /* Avoid APIManualTune call for IP Unicast case */
                ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);

                if (front_end_type == OTT_FRONTEND)
                {
                    EPGE_DBG(("Avoid APIManualTune for Unicast"));
                }
                else
                {
                    status = APIManualTune(&d_desc, XCONNECTION_INVALID);
                }

                GetIndexForPrimaryContext(&context_index);
                f_tuning_status[context_index].notified_tuning_status   = TUNING_STATUS_NOT_AVAILABLE;
                f_tuning_status[context_index].last_tuning_status  = TUNING_STATUS_NOT_AVAILABLE;
                StartPVRModeTimer();

                if (CLIENT_IsFallbackTSScanEnabled() == TRUE)
                {
                    EPGE_DBG(("TRANSPORTSTREAM_SelectSignalOnStartup: Enable Fallback TS scan on API manual tune on Bootup"));
                    f_fallback_ts_scan_allowed = TRUE;
                }

                /*
                * 1. APIManualTune used to return OK and NOT_OK
                *    only till now. Now, it will return other status like
                *    HARDWARE_RESTRICTION or PARAMETER_ERROR which is returned by
                *    HDI or SHIM.
                * 2. For HARDWARE_RESTRICTION & PARAMETER_ERROR, though
                *    the actual tuning hasnt happened, the resources are configured
                *    and hence this xconnection should not be destroyed.
                * 3. If the status is anything other than the above 3, it means no
                *    resources are available and hence the null consumer xconnection
                *    must be destroyed and ERROR status is returned to the caller.
                */
                if (status == ERROR)
                {
                    f_request_create_null_conn = FALSE;
                }

                if (status != OK)
                {
                    f_tuning_status[context_index].current_tuning_status   = TUNING_STATUS_NOT_LOCKED;
                }

                /* ULive00639761 NIT O registeration is Required after Api Manaul tune */
                APISendSelfEvent(AP_EV_MISC_NOTIFY_MANUAL_TUNE_INITIATED, (void *)&pl,
                	sizeof(PL_NOTIFY_MANUAL_TUNE_INITIATED));
           }
        }
    }
    EPGE_DBG(("TRANSPORTSTREAM_SelectSignalOnStartup: Return Status = %u", status));
    EPGE_EXIT_DBG((" TRANSPORTSTREAM_SelectSignalOnStartup"));
    return status;
}

STATUS TRANSPORTSTREAM_CompareDeliveryDescriptor(_in_ DELIVERY_DESC *desc_1,
    _in_ DELIVERY_DESC *desc_2, _out_ BOOLEAN *is_true)
{
    STATUS status = ERROR;
    SATELLITE_DELIVERY *sat_1, *sat_2;
    TERRESTRIAL_DELIVERY *ter_1, *ter_2;
    CABLE_DELIVERY *cab_1, *cab_2;

    EPGE_ENTRY_DBG((" TRANSPORTSTREAM_CompareDeliveryDescriptor"));

    if (!desc_1 || !desc_2 || !is_true)
    {
        EPGE_DBG(("TRANSPORTSTREAM_CompareDeliveryDescriptor: Invalid Parameter"));
        goto Exit;
    }

    if (desc_1->tag != desc_2->tag)
    {
        EPGE_DBG(("TRANSPORTSTREAM_CompareDeliveryDescriptor: Tag not Same"));
        goto Exit;
    }

    status = OK;

    switch (desc_1->tag)
    {
    case SAT_DELIVERY_SYSTEM:
    case SATELLITE_DELIVERY_TAG:
        sat_1 = &(desc_1->network.satellite);
        sat_2 = &(desc_2->network.satellite);
        *is_true = ((sat_1->FEC_inner == sat_2->FEC_inner) &&
            (sat_1->frequency == sat_2->frequency) &&
            (sat_1->modulation == sat_2->modulation) &&
            (sat_1->orbital_position == sat_2->orbital_position) &&
            (sat_1->polarisation == sat_2->polarisation) &&
            (sat_1->symbol_rate == sat_2->symbol_rate) &&
            (sat_1->west_east_flag == sat_2->west_east_flag));
        break;

    case CABLE_DELIVERY_TAG:
    case SC_CABLE_DELIVERY_TAG:
        cab_1 = &(desc_1->network.cable);
        cab_2 = &(desc_2->network.cable);
        *is_true = ((cab_1->frequency == cab_2->frequency) &&
            (cab_1->symbol_rate == cab_2->symbol_rate) &&
            (cab_1->modulation == cab_2->modulation) &&
            (cab_1->FEC_inner == cab_2->FEC_inner) &&
            (cab_1->FEC_outer == cab_2->FEC_outer));
        break;

    case TERRESTRIAL_DELIVERY_TAG:
    case TERRESTRIAL_DELIVERY_SYSTEM:
        ter_1 = &(desc_1->network.terrestrial);
        ter_2 = &(desc_2->network.terrestrial);
        *is_true = ((ter_1->frequency == ter_2->frequency) &&
            (ter_1->bandwidth == ter_2->bandwidth) &&
            (ter_1->code_rate_hi == ter_2->code_rate_hi) &&
            (ter_1->code_rate_lo == ter_2->code_rate_lo) &&
            (ter_1->constellation == ter_2->constellation) &&
            (ter_1->guard_interval == ter_2->guard_interval) &&
            (ter_1->hierarchy_info == ter_2->hierarchy_info) &&
            (ter_1->other_frequency_flag == ter_2->other_frequency_flag) &&
            (ter_1->transmission_mode == ter_2->transmission_mode));
        break;

    default:
        status = ERROR;
        EPGE_ERROR_DBG((" TRANSPORTSTREAM_CompareDeliveryDescriptor Invalid Delivery Desc Tag"));
        break;
    }

Exit:

    EPGE_EXIT_DBG((" TRANSPORTSTREAM_CompareDeliveryDescriptor"));
    return status;
}

STATUS TRANSPORTSTREAM_CompareSATDeliveryDescriptor(_in_ DELIVERY_DESC *desc_1,
    _in_ DELIVERY_DESC *desc_2, _out_ BOOLEAN *is_true)
{
    STATUS              status  = ERROR;
    SATELLITE_DELIVERY *sat_1   = NULL;
    SATELLITE_DELIVERY *sat_2   = NULL;

    EPGE_ENTRY_DBG((" TRANSPORTSTREAM_CompareSATDeliveryDescriptor"));

    if (!desc_1 || !desc_2 || !is_true)
    {
        EPGE_DBG(("TRANSPORTSTREAM_CompareSATDeliveryDescriptor: Invalid Parameter"));
        goto Exit;
    }

    *is_true = FALSE;

    if((desc_1->tag == desc_2->tag) &&
        ((desc_1->tag == SAT_DELIVERY_SYSTEM) ||
            (desc_1->tag == SATELLITE_DELIVERY_TAG)))
    {
        sat_1 = &(desc_1->network.satellite);
        sat_2 = &(desc_2->network.satellite);
        *is_true = ((sat_1->polarisation == sat_2->polarisation) &&
        (sat_1->frequency == sat_2->frequency) &&
        (sat_1->orbital_position == sat_2->orbital_position) &&
        (sat_1->symbol_rate == sat_2->symbol_rate) &&
        (sat_1->west_east_flag == sat_2->west_east_flag));
        status = OK;
    }
Exit:

    EPGE_EXIT_DBG((" TRANSPORTSTREAM_CompareSATDeliveryDescriptor"));
    return status;
}

#ifdef FEATURE_TERRESTRIAL_SUPPORT
/* Compare Terrestrial Delivery descriptors
   Note: In this comparision the FEC rates are not compared as sometimes the drivers configure it to AUTO FEC*/
STATUS TRANSPORTSTREAM_CompareTerrestrialDeliveryDescriptor(_in_ DELIVERY_DESC *desc_1,
    _in_ DELIVERY_DESC *desc_2, _out_ BOOLEAN *is_true)
{
    STATUS status = ERROR;
    TERRESTRIAL_DELIVERY *ter_1, *ter_2;
    T2_TERRESTRIAL_DELIVERY *ter_3, *ter_4;

    EPGE_ENTRY_DBG((" TRANSPORTSTREAM_CompareTerrestrialDeliveryDescriptor"));

    if (!desc_1 || !desc_2 || !is_true)
    {
        EPGE_DBG(("TRANSPORTSTREAM_CompareTerrestrialDeliveryDescriptor: Invalid Parameter"));
        goto Exit;
    }

    *is_true = FALSE;

    if(desc_1->tag == desc_2->tag)
    {
        if(desc_1->tag == TERRESTRIAL_DELIVERY_TAG)
        {
            ter_1 = &(desc_1->network.terrestrial);
            ter_2 = &(desc_2->network.terrestrial);
            *is_true = ((ter_1->frequency == ter_2->frequency) &&
            (ter_1->bandwidth == ter_2->bandwidth) &&
            (ter_1->constellation == ter_2->constellation) &&
            (ter_1->guard_interval == ter_2->guard_interval) &&
            (ter_1->hierarchy_info == ter_2->hierarchy_info) &&
            (ter_1->other_frequency_flag == ter_2->other_frequency_flag) &&
            (ter_1->transmission_mode == ter_2->transmission_mode));
            status = OK;
        }
        else if(desc_1->tag == T2_TERRESTRIAL_DELIVERY_TAG)
        {
            ter_3 = &(desc_1->network.t2_terrestrial);
            ter_4 = &(desc_2->network.t2_terrestrial);
            *is_true = ((ter_3->frequency == ter_4->frequency) &&
            (ter_3->bandwidth == ter_4->bandwidth));
            status = OK;
        }
    }
    else
    {
        if(desc_1->tag == TERRESTRIAL_DELIVERY_TAG)
        {
            ter_1 = &(desc_1->network.terrestrial);
            ter_3 = &(desc_2->network.t2_terrestrial);
            *is_true = ((ter_1->frequency == ter_3->frequency) &&
            (ter_1->bandwidth == ter_3->bandwidth));
        }
        else if(desc_1->tag == T2_TERRESTRIAL_DELIVERY_TAG)
        {
            ter_3 = &(desc_1->network.t2_terrestrial);
            ter_1 = &(desc_2->network.terrestrial);
            *is_true = ((ter_3->frequency == ter_1->frequency) &&
            (ter_3->bandwidth == ter_1->bandwidth));
        }
        status = OK;
    }
Exit:
    EPGE_EXIT_DBG((" TRANSPORTSTREAM_CompareTerrestrialDeliveryDescriptor"));
    return status;
}
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

/* Sets the LNB extended values to CORE */
STATUS
    TRANSPORTSTREAM_SetLNBConfigEx(_in_ USHORT ts_index, _in_ LNB_CONFIG_EX* lnb)
    {
        STATUS              status              = ERROR;
        USHORT              num_of_lnb_config   = 0;
        LNB_CONFIG_EX       lnb_config          = {0};
        BOOLEAN             is_super_lnb_active = FALSE;

        EPGE_ENTRY_DBG((" TRANSPORTSTREAM_SetLNBConfigEx"));
        if(lnb != NULL)
        {
            status = ENGAPIStorageGetActiveNumOfLNBConfig(&num_of_lnb_config);
            EPGE_DBG(("TRANSPORTSTREAM_SetLNBConfigEx : ENGAPIStorageGetActiveNumOfLNBConfig status = %ld", status));
            if((status == OK) && (ts_index < num_of_lnb_config))
            {
                status = STORAGE_IsSuperLNBModeActive(&is_super_lnb_active);

                /* Setting LNB Config values from client.h default values, if lnb mode is SuperLNB */
                if ((OK == status) && (TRUE == is_super_lnb_active))
                {
                    status = CLIENT_GetClientLnbConfigByIndex(ts_index, &lnb_config);

                    if (OK == status)
                    {
                        lnb->lo1 = lnb_config.lo1;
                        lnb->lo2 = lnb_config.lo2;
                        lnb->lo3 = lnb_config.lo3;
                        lnb->sw_point = lnb_config.sw_point;
                        lnb->invert = lnb_config.invert;
                        lnb->polarisation_mode = lnb_config.polarisation_mode;
                        lnb->lnb_type = LNB_TYPE_UNIVERSAL;
                        lnb->lnb_22khz_tone = lnb_config.lnb_22khz_tone;
                    }
                }

                if (OK == status)
                {
                    EPGE_DBG(("TRANSPORTSTREAM_SetLNBConfigEx: APISetConfigLNBEx: Input: transport index = [%d]", ts_index));
                    status = APISetConfigLNBEx(ts_index, *lnb);
                }
            }
        }
        EPGE_DBG(("TRANSPORTSTREAM_SetLNBConfigEx: number of LNB config= %d, status = %d",num_of_lnb_config,status));
        EPGE_EXIT_DBG((" TRANSPORTSTREAM_SetLNBConfigEx"));
        return status;
    }

void
    TRANSPORTSTREAM_SetNullXConnRequestState(_in_ BOOLEAN  req_state)
    {
        f_request_create_null_conn = req_state;
    }

STATUS TRANSPORTSTREAM_ProcessDynamicPassphrase(void)
{
    EPGE_DBG(("TRANSPORTSTREAM_ProcessDynamicPassphrase() <Dynamic table signing is enabled>"));
    if (TRUE == CLIENT_IsDynamicNITSigningEnabled())
    {
        EPGE_DBG(("TRANSPORTSTREAM_ProcessDynamicPassphrase() <Dynamic table signing is enabled for NIT>"));
        ProcessPassphrase(NIT_TABLE_SIGNING);
    }

    if (TRUE == CLIENT_IsDynamicBATSigningEnabled())
    {
        EPGE_DBG(("TRANSPORTSTREAM_ProcessDynamicPassphrase() <Dynamic table signing is enabled for BAT>"));
        ProcessPassphrase(BAT_TABLE_SIGNING);
    }

    return OK;
}

/*Method gets the primary front end type from ENGAPITransportStreamGetPrimaryFrontEndType
and returns the corresponding entry point type.*/
USHORT TRANSPORTSTREAM_GetEntryPointType(void)
{
    STATUS status = ERROR;
    ULONG front_end_type = INVALID_FRONTEND;
    USHORT entry_point_type = SATELLITE_DELIVERY_TAG;

    EPGE_DBG(("TRANSPORTSTREAM_GetEntryPointType"));
    status = ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);
    if (status == OK)
    {
        entry_point_type = TRANSPORTSTREAM_GetEntryPointTypeFromFrontEndType(front_end_type);
    }
    EPGE_DBG(("TRANSPORTSTREAM_GetEntryPointType : returned : entry_point_type[%d]",
        entry_point_type));

    return entry_point_type;
}

/*Method returns the entry_point_type based on imput param front_end_type.*/
USHORT TRANSPORTSTREAM_GetEntryPointTypeFromFrontEndType(
    _in_ ULONG front_end_type)
{
    USHORT entry_point_type = SATELLITE_DELIVERY_TAG;

    switch (front_end_type)
    {
        case SATELLITE_FRONTEND:
            entry_point_type = SATELLITE_DELIVERY_TAG;
            break;
        case CABLE_FRONTEND:
            entry_point_type = CABLE_DELIVERY_TAG;
            break;
        case TERRESTRIAL_FRONTEND:
            /*When front end is terrestrial it may corresponds to either
            TERRESTRIAL_DELIVERY_TAG or T2_TERRESTRIAL_DELIVERY_TAG
            so we have to get proper tag from the client*/
            entry_point_type = CLIENT_EntryPointType();
            break;
        case IP_FRONTEND:
            entry_point_type = IP_DELIVERY_TAG;
            break;
        default:
            break;
    }
    EPGE_DBG(("TRANSPORTSTREAM_GetEntryPointTypeFromFrontEndType : returned : entry_point_type[%d]",
        entry_point_type));

    return entry_point_type;
}

/*Method returns the entry_point_type based on imput param front_end_type.*/
ULONG TRANSPORTSTREAM_GetFrontEndTypeFromEntryPointType(
    _in_ USHORT entry_point_type)
{
    ULONG front_end_type = INVALID_FRONTEND;

    switch (entry_point_type)
    {
        case SATELLITE_DELIVERY_TAG:
            front_end_type = SATELLITE_FRONTEND;
            break;
        case CABLE_DELIVERY_TAG:
            front_end_type = CABLE_FRONTEND;
            break;
        case TERRESTRIAL_DELIVERY_TAG:
        case T2_TERRESTRIAL_DELIVERY_TAG:
            front_end_type = TERRESTRIAL_FRONTEND;
            break;
        case IP_DELIVERY_TAG:
            front_end_type = IP_FRONTEND;
            break;
         default :
            break;
    }
    EPGE_DBG(("TRANSPORTSTREAM_GetFrontEndTypeFromEntryPointType : returned : front_end_type[%d]",
        front_end_type));

    return front_end_type;
}

void TRANSPORTSTREAM_HandleLiveTune(_in_ FRONTEND_TYPE fe_type, _in_ FRONTEND_SUB_TYPE fe_sub_type, _in_ CONTEXT_ID context_id)
{
    USHORT context_index = 0;
    USHORT time_out_value = CLIENT_GetTimeoutSignalLockNotification();

    /* Override the time out value if defined in client.h */
    CLIENT_GetTimeoutSignalLockNotificationByTunerType(fe_type,
                fe_sub_type, &time_out_value);
    GetIndexFromContextID(context_id,&context_index);
    ClearTimer(context_index);
    SetTimer(time_out_value, context_index);
    EPGE_DBG(("TRANSPORTSTREAM_HandleLiveTune:time_out_value=%d", time_out_value));
}

BOOLEAN TRANSPORTSTREAM_IsManualTuneCalledByEPG(void)
{
    EPGE_DBG(("TRANSPORTSTREAM_IsManualTuneCalledByEPG : returned : [%d]",
        f_is_manual_tune_called_by_epg));

    return f_is_manual_tune_called_by_epg;
}

/* Ulive01713508 */
void TRANSPORTSTREAM_UpdateManualTuneCalledByEPG(_in_ BOOLEAN tune_flag)
{
    EPGE_DBG(("TRANSPORTSTREAM_UpdateManualTuneCalledByEPG : Setting f_is_manual_tune_called_by_epg to %d", tune_flag));

    f_is_manual_tune_called_by_epg = tune_flag;
}

STATUS TRANSPORTSTREAM_GetTransportStream (_in_ USHORT client_index,
    _in_ ULONG front_end_type, _out_ TRANSPORT_STREAM* transport_stream)
{
    STATUS status =   ERROR;
    USHORT tag = SATELLITE_DELIVERY_TAG;

    EPGE_ENTRY_DBG(("TRANSPORTSTREAM_GetTransportStream"));

    EPGE_DBG(("TRANSPORTSTREAM_GetTransportStream : get TS for index [%d] front_end_type = [%d]", client_index, front_end_type));

    tag = TRANSPORTSTREAM_GetEntryPointTypeFromFrontEndType (front_end_type);
    transport_stream->ts_delivery_descriptor.tag = (UBYTE)tag;
    status = CLIENT_getDefaultTuningData (client_index, &(transport_stream->ts_delivery_descriptor));

    if (OK == status)
    {
        memcpy((char*)transport_stream->ts_name,
                   (char*)CLIENT_DefaultEntryPointName (client_index),
                   EPGE_NV_MAX_SATELLITE_NAME);
    }

    EPGE_DBG(("TRANSPORTSTREAM_GetTransportStream : CLIENT_getDefaultTuningData status [0x%x]", status));
    EPGE_EXIT_DBG((" TRANSPORTSTREAM_GetTransportStream"));
    return status;
}

static STATUS GetNITTransportStreamInfo(_in_ USHORT ep_index,_in_ ULONG front_end_type,_out_ TRANSPORT_STREAM* transport_stream)
 {
    STATUS          status = OK;
    USHORT          delivery_tag_type = SATELLITE_DELIVERY_TAG;
    USHORT          del_index = 0;
    USHORT          ntwrk_id  = 0;

    EPGE_ENTRY_DBG(("GetNITTransportStreamInfo"));

    EPGE_DBG(("GetNITTransportStreamInfo: get TS for index [%d] front_end_type = [%lu]", ep_index, front_end_type));

    delivery_tag_type = TRANSPORTSTREAM_GetEntryPointTypeFromFrontEndType (front_end_type);
    transport_stream->ts_delivery_descriptor.tag = (UBYTE)delivery_tag_type;

    if (NULL == f_del_desc_list)
    {
        status = CreateNITDeliveryDescList(delivery_tag_type);
    }

    if (OK == status)
    {
        transport_stream->ts_delivery_descriptor.network.satellite.frequency = f_del_desc_list[ep_index].network.satellite.frequency;
        transport_stream->ts_delivery_descriptor.network.satellite.symbol_rate = f_del_desc_list[ep_index].network.satellite.symbol_rate;
        transport_stream->ts_delivery_descriptor.network.satellite.orbital_position = f_del_desc_list[ep_index].network.satellite.orbital_position;
        transport_stream->ts_delivery_descriptor.network.satellite.modulation = f_del_desc_list[ep_index].network.satellite.modulation;
        transport_stream->ts_delivery_descriptor.network.satellite.FEC_inner = f_del_desc_list[ep_index].network.satellite.FEC_inner;
        transport_stream->ts_delivery_descriptor.network.satellite.west_east_flag = f_del_desc_list[ep_index].network.satellite.west_east_flag;
        transport_stream->ts_delivery_descriptor.network.satellite.polarisation = f_del_desc_list[ep_index].network.satellite.polarisation;
    }

    EPGE_EXIT_DBG(("GetNITTransportStreamInfo"));
    return status;

}

static STATUS CreateNITDeliveryDescList(_in_ USHORT delivery_tag_type)
{
    STATUS         status = ERROR;
    ULONG          num_of_del_in_long = 0;
    UBYTE          num_of_delivery_desc = 0;
    USHORT         del_index = 0;
    USHORT         ntwrk_id  = 0;

    EPGE_ENTRY_DBG(("CreateNITDeliveryDescList"));

    ntwrk_id = CLIENT_GetPrimaryBroadcasterNetworkId();

    /* Get Count */
    status = APIGetNumberOfDeliveryDescriptors(ntwrk_id, delivery_tag_type, &num_of_del_in_long);

    EPGE_DBG(("CreateNITDeliveryDescList: Tag[%d], Desc_count[%lu] NW_ID[%d]",
                delivery_tag_type, num_of_del_in_long, ntwrk_id));

    num_of_delivery_desc = (UBYTE)num_of_del_in_long;

    if ((status == OK) && (num_of_delivery_desc > 0))
    {
        /*Memory Allocation */
        f_del_desc_list = ( DELIVERY_DESC*)(APIMalloc(sizeof(DELIVERY_DESC) * num_of_delivery_desc));

        if (NULL == f_del_desc_list)
        {
            status = ERROR;
            EPGE_ERROR_DBG(("CreateNITDeliveryDescList: Allocation Failed"));
        }
        else
        {
            memset(f_del_desc_list, 0, (sizeof(DELIVERY_DESC) * num_of_delivery_desc));

            /* Set tag for all descritor list */
            for (del_index = 0; del_index < num_of_delivery_desc; del_index++)
            {
                f_del_desc_list[del_index].tag = (UBYTE)delivery_tag_type;
            }

            /*Get Delivery Descriptors*/
            status = APIGetDeliveryDescriptors(ntwrk_id, f_del_desc_list, &num_of_delivery_desc);
        }
    }

    /*Debug purpose*/
    PrintDeliveryDesc(f_del_desc_list,num_of_delivery_desc);

    EPGE_EXIT_DBG(("CreateNITDeliveryDescList"));
    return status;
}

void TRANSPORTSTREAM_HandleNewNIT(void)
{
    if (f_del_desc_list != NULL)
    {
        APIFree(&f_del_desc_list[0]);
        f_del_desc_list = NULL;
    }
}

static void PrintDeliveryDesc(_in_ DELIVERY_DESC *delivery_desc, _in_ UBYTE num_of_delivery_desc)
{
#ifdef _DEBUG
    USHORT del_index = 0;

    for (del_index = 0; del_index < num_of_delivery_desc; del_index++)
    {
        EPGE_DBG(("PrintDeliveryDesc:: freq[%ld] sym[%ld] orb_pos[%d] mod[%d]\n",
                   delivery_desc[del_index].network.satellite.frequency,
                   delivery_desc[del_index].network.satellite.symbol_rate,
                   delivery_desc[del_index].network.satellite.orbital_position,
                   delivery_desc[del_index].network.satellite.modulation));
        EPGE_DBG((" fec_inn[%d] w_e_flag[%d] pola[%d]\n",
                    delivery_desc[del_index].network.satellite.FEC_inner,
                    delivery_desc[del_index].network.satellite.west_east_flag,
                    delivery_desc[del_index].network.satellite.polarisation));
    }
#endif
}

STATUS TRANSPORTSTREAM_TuneToTransportStream(_in_ USHORT tuner_id,
        _in_ TRANSPORT_STREAM* transport_stream, _in_ BOOLEAN is_initiated_by_epg)
{
    STATUS          status = ERROR;
    XCONNECTION     null_cons_xconn = XCONNECTION_INVALID;

    EPGE_ENTRY_DBG(("TRANSPORTSTREAM_TuneToTransportStream"));
    EPGE_DBG(("TRANSPORTSTREAM_TuneToTransportStream: Parameter: tuner_id = [%d]"
        " transport_stream id = [%d:%d] name = [%s] Delivery Descriptor tag (type) = [%d]",
        tuner_id, transport_stream->ts_tid, transport_stream->ts_nid, transport_stream->ts_name,
        transport_stream->ts_delivery_descriptor.tag));

    /* CQ - 449538 No -signal screen is not displayed when signal is removed when LTC
    occurs with the following scenario*/
    f_tuner_select_signal = 0;
    f_tuner_info[tuner_id].active_delivery_desc = transport_stream->ts_delivery_descriptor;

    /* Ensure that there are no active Xconnections */
    ENGAPIStreamStateStopDecoder();

    /* ULive00773365: We have initiated TS tune call. Blocking the table
     * processing till APIManualTune is called */
    DVBSIM_LockNewTableProcessing();

#ifndef FEATURE_XTV_TWO_STEP_INIT

#ifdef FEATURE_EIT_CACHE_IN_FLASH
    /* Disable PVR before starting auto HomeTS Scan, Enable after getting NIT notification */
    if (!f_first_manual_tune)
    {
        EPGE_DBG(("TRANSPORTSTREAM_TuneToTransportStream: Disable PVR before starting auto HomeTS Scan"));
        ENGAPIStreamEnableStreams(FALSE, E_XREC_ERR_REASON_OK, XPVR_ENABLED_TYPE_RECORD_PLAY);
    }
#else
    if ((!f_first_manual_tune) && (CLIENT_PerformSGDAfterManualTune()))
    {
        EPGE_DBG(("TRANSPORTSTREAM_TuneToTransportStream: Disable PVR before starting auto HomeTS Scan"));
        ENGAPIStreamEnableStreams(FALSE, E_XREC_ERR_REASON_OK, XPVR_ENABLED_TYPE_RECORD_PLAY);
    }
#endif /* FEATURE_EIT_CACHE_IN_FLASH */

#endif /* FEATURE_XTV_TWO_STEP_INIT */

    status = APIGetXConnectionByType(&null_cons_xconn, XCONNTYPE_NULL_CONSUMER);

    EPGE_DBG(("TRANSPORTSTREAM_TuneToTransportStream : APIGetXConnectionByType status = %d,"
        "null_cons_xconn = %ld", status, null_cons_xconn));
    /* status == OK --> Null consumer xconn available
       f_request_create_null_conn == False --> EPGE has not requested for creation */
    if (status == OK || f_request_create_null_conn == FALSE)
    {
        EPGE_DBG(("TRANSPORTSTREAM_TuneToTransportStream: Valid NULL Xconnection - Call Manual Tune"));
        f_waiting_for_null_cons = FALSE;
        f_request_create_null_conn = TRUE;
        status = SelectDeliveryDescriptor((USHORT)f_tuner_select_signal,
            &f_tuner_info[tuner_id].active_delivery_desc, null_cons_xconn, is_initiated_by_epg);
        EPGE_DBG(("TRANSPORTSTREAM_TuneToTransportStream : SelectDeliveryDescriptor status = %d", status));
    }
    else
    {
        /* Wait for EV_XCONNECTION_NEW_STATUS */
        EPGE_DBG(("TRANSPORTSTREAM_TuneToTransportStream: NULL Xconn is not created - Wait for creation"));
        f_waiting_for_null_cons = TRUE;
        status = OK;
    }
    EPGE_DBG(("TRANSPORTSTREAM_TuneToTransportStream : CLIENT_getDefaultTuningData status [0x%x]", status));
    EPGE_EXIT_DBG((" TRANSPORTSTREAM_TuneToTransportStream"));
    return status;
}

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
STATUS TRANSPORTSTREAM_RegisterSecondaryTransportStream(
        _in_ TRANSPORT_STREAM* transport_stream)
{
    STATUS          status = ERROR;

    EPGE_ENTRY_DBG(("TRANSPORTSTREAM_RegisterSecondaryTransportStream"));

    if (transport_stream != NULL)
    {
        EPGE_DBG(("TRANSPORTSTREAM_RegisterSecondaryTransportStream:"
            "Parameter: transport_stream id = [%d:%d] name = [%s] Delivery Descriptor tag (type) = [%d]",
            transport_stream->ts_tid, transport_stream->ts_nid, transport_stream->ts_name,
            transport_stream->ts_delivery_descriptor.tag));

        status = APIRegisterAlternateFrontEndDeliveryDescriptor(&transport_stream->ts_delivery_descriptor);
    }

    EPGE_DBG(("TRANSPORTSTREAM_RegisterSecondaryTransportStream :status [0x%x]", status));
    EPGE_EXIT_DBG((" TRANSPORTSTREAM_RegisterSecondaryTransportStream"));

    return status;
}
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */

void TRANSPORTSTREAM_ClearSignalLockTimer(_in_ CONTEXT_ID context_id)
{
    USHORT  context_index = 0;

    EPGE_DBG(("TRANSPORTSTREAM_ClearSignalLockTimer: Clearing timer"));
    GetIndexFromContextID(context_id,&context_index);
    ClearTimer(context_index);
}

STATUS TRANSPORTSTREAM_GetPreviousLockedTSInfo(ULONG front_end_type, TRANSPORT_STREAM *transport_stream)
{
    STATUS status = ERROR;
    USHORT ts_index = 0;

    /* get the startup entry point as stored in NVRAM and then tune to that transponder to start with */
    ENGAPIStorageGetStartupEntryPointIndex(&ts_index, front_end_type);
    EPGE_DBG(("TRANSPORTSTREAM_GetPreviousLockedTSInfo: ENGAPIStorageGetStartupEntryPointIndex"
        ": Startup Entry point ts index = [%d]", ts_index));

    /* get the default TRANSPORT_STREAM */
    status = GetTSFromIndex (ts_index, front_end_type, transport_stream);
    EPGE_DBG((" TRANSPORTSTREAM_GetPreviousLockedTSInfo : GetTSFromIndex"
            "status = %d,ts_index = %d", status, ts_index));

    return status;
}

/* Function to get the Bit Error Rate */
uint32_t TRANSPORTSTREAM_GetBitErrorRate(_in_ uint32_t error_count, _in_ uint32_t error_window)
{

    uint32_t bit_error_rate = 0;

    /* the ber is the number of errors in 2,500,000 bits */
    /* So for convenience calculate errors out of 10,000,000 bits */

    if (error_window != 0)
    {
        /* The HDI 3 drivers do not use error windows that are multiples of 10,000,000 */
        /* So we scale up to give more precision for multiplication and then divide back */
        /* to give more accurate  calculation */

        bit_error_rate = (ULONG)(((ULONG)10000000 << 8) / error_window);
        bit_error_rate = (ULONG)((error_count * bit_error_rate) >> 8);
    }
    else
    {
        bit_error_rate = 10000000; /* if a problem then set bit error rate to maximum */
    }

    EPGE_DBG(("TRANSPORTSTREAM_GetBitErrorRate: Bit error rate = [%d]", bit_error_rate));

    return (bit_error_rate);
}

/* This function helps to switch off/on the LNB power.
Note: It applies only last apllied polarization */
STATUS TRANSPORTSTREAM_SetLNBPower(_in_ UBYTE lnb_no, _in_ LNB_POWER_MODE power_mode)
{
    STATUS        status = ERROR;
    LNB_CONFIG_EX lnb_config  = {0};
    USHORT        num_of_lnb_config = 0;

    EPGE_DBG(("TRANSPORTSTREAM_SetLNBPower: lnb_no:%d power_mode:%d", lnb_no, power_mode));

    if((power_mode < LNB_POWER_OFF) && (power_mode > LNB_POWER_ON))
    {
        EPGE_DBG(("TRANSPORTSTREAM_SetLNBPower Invalid power mode selected"));
        return status;
    }

    status = ENGAPIStorageGetActiveNumOfLNBConfig(&num_of_lnb_config);
    EPGE_DBG(("TRANSPORTSTREAM_SetLNBPower: ENGAPIStorageGetActiveNumOfLNBConfig"
                "status:%ld and num_of_lnb_config:%d", status, num_of_lnb_config));
    if((status == OK) && (lnb_no < num_of_lnb_config))
    {
        lnb_config.polarisation_mode = NO_POLARISATION_CONTROL;
        /* Read NVRAM only when LNB_POWER_ON requested for APISetLNBPower */
        if(power_mode == LNB_POWER_ON)
        {
            status = ENGAPIStorageGetLNBConfig((USHORT)lnb_no, &lnb_config);
            EPGE_DBG(("TRANSPORTSTREAM_SetLNBPower: ENGAPIStorageGetLNBConfig: status:%d", status));
        }
        if(status == OK)
        {
            status = APISetLNBPower(lnb_no, (BOOLEAN)power_mode, lnb_config.polarisation_mode);
        }
    }
    EPGE_DBG(("TRANSPORTSTREAM_SetLNBPower: status:%d", status));
    return status;
}

STATUS TRANSPORTSTREAM_GetTSInfoForIndex(_in_ USHORT ts_index,
    _in_ ULONG front_end_type, _out_ TRANSPORT_STREAM* transport_stream)
{
    STATUS status = ERROR;
    if(transport_stream != NULL)
    {
        /* get the TRANSPORT_STREAM at the given index */
        status = GetTSFromIndex (ts_index, front_end_type, transport_stream);
        EPGE_DBG((" TRANSPORTSTREAM_GetTSInfoForIndex : GetTSFromIndex"
                "status = %d,ts_index = %d", status, ts_index));
    }
    return status;
}

STATUS TRANSPORTSTREAM_GetDiagInfoForTSScan(_out_ UBYTE *diaginfo_buffer,_in_ USHORT buffer_size)
{
    USHORT locked_tp_index = 0;
    STATUS status = ERROR;
    TRANSPORT_STREAM transport_stream = {{0}};
    ULONG front_end_type = SATELLITE_FRONTEND;
    USHORT buffer_index = 0;
    UBYTE *ts_scan_diagnostics_info_start = (UBYTE *)"*********** TP SCAN DIAGNOSTICS INFO START ***********\n";
    UBYTE *ts_scan_diagnostics_info_end =   (UBYTE *)"*********** TP SCAN DIAGNOSTICS INFO END *************\n";

    if (buffer_index < buffer_size)
    {
        buffer_index += snprintf((char*)diaginfo_buffer, buffer_size,(char*)ts_scan_diagnostics_info_start);
    }

    status = NetworkSearch_GetLockedTPIndex(&locked_tp_index);
    if(status == OK)
    {
        /* Get transport stream details for given index from NVRAM */
        status =  ENGAPIStorageGetTransportStream(locked_tp_index, &transport_stream, front_end_type);

        if(buffer_index < buffer_size)
        {
            buffer_index += snprintf((char*)&diaginfo_buffer[buffer_index],
                                (buffer_size - buffer_index),"TP List scan - TP recovery: YES\n");
        }

        if(buffer_index < buffer_size)
        {
            buffer_index += snprintf((char*)&diaginfo_buffer[buffer_index],
                                (buffer_size - buffer_index),"Fallback TP Locked : %s\n",transport_stream.ts_name);
        }
    }
    else
    {

        if(buffer_index < buffer_size)
        {
            buffer_index += snprintf((char*)&diaginfo_buffer[buffer_index],
                                (buffer_size - buffer_index),"TP List scan - TP recovery: NO\n");
        }

        if(buffer_index < buffer_size)
        {
            buffer_index += snprintf((char*)&diaginfo_buffer[buffer_index],
                                (buffer_size - buffer_index),"Fallback TP Locked: NA\n");
        }
    }

    if(buffer_index < buffer_size)
    {
        buffer_index += snprintf((char*)&diaginfo_buffer[buffer_index],
                            (buffer_size - buffer_index),(char*)ts_scan_diagnostics_info_end);
    }

    return OK;
}

/****************************Static Functions *************************************/
static void TuneToTs(void)
{
    STATUS status = ERROR;
    TRANSPORT_STREAM transport_stream = {{0}};
    BOOLEAN is_scan_started = FALSE;
    UBYTE count =0;
    USHORT  num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
#ifdef BOOT_UP_PERFORMANCE_LEVEL1
    ULONG os_ticks = 0;
#endif /* BOOT_UP_PERFORMANCE_LEVEL1 */
#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
    UBYTE purchase_mode = 0;
#endif
    ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end);

    ArrangeFrontEnds(num_of_front_end, front_end_types);

    for (count = 0; count < num_of_front_end; count++)
    {
        status = TRANSPORTSTREAM_GetPreviousLockedTSInfo(front_end_types[count], &transport_stream);

        /* Tune the default Tuner 1 */
        if (status == OK)
        {
            f_request_create_null_conn = TRUE; /* Requesting for creation of null consumer xconn & Tuning */

            /*This needs to be called only once even for hybrid system also*/
            if (count == 0)
            {
                HandleEnableStreamOnInitialization();
            }

#ifdef BOOT_UP_PERFORMANCE_LEVEL1
               APIGetOSTime(&os_ticks);
            EPGE_BOOT_UP_PERFORMANCE_DBG(("\n>%lu> TuneToTs \n",
                os_ticks));
#endif /* BOOT_UP_PERFORMANCE_LEVEL1 */

            if ((CLIENT_IsAutoScanOnStartupEnabled())
                && (front_end_types[count] != IP_FRONTEND))
            {
#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
                status = ENGAPIStorageGetBoxPurchaseMode(&purchase_mode);
                if ((OK == status) && (purchase_mode != THIRD_PARTY_PURCHASE_MODE))
#endif
                {
                    /*if scan has started and no. of FE is more than 1 is_scan_started is set to true.
                        This var is used to decide if tuning for IP FE is req or not.*/
                    if((OK == TRANSPORTSTREAM_AutoScanAtBootUp()) && (num_of_front_end > 1))
                    {
                        is_scan_started = TRUE;
                    }
                }

                EPGE_DBG(("TuneToTs: Auto scan on boot-up is enabled"));
            }
            else if (FALSE == is_scan_started)
            {
                status = TRANSPORTSTREAM_SelectSignalOnStartup(
                    (TRANSPORT_STREAM*) &transport_stream);
                EPGE_DBG(("TuneToTs :  TRANSPORTSTREAM_SelectSignalOnStartup"
                    " status = %d", status));
            }
        }
    }
}

static void ArrangeFrontEnds(USHORT num_of_front_end, ULONG *front_end_types)
{
    UBYTE count = 0;
    ULONG temp_front_end = 0;

    for (count = 0; count < (num_of_front_end - 1); count++)
    {
        /*This finds the currently supported front end type other then IP_FRONTEND
        and then does the API manual tune for them first.*/
        if (front_end_types[count] == IP_FRONTEND)
        {
            temp_front_end = front_end_types[num_of_front_end - 1];
            front_end_types[num_of_front_end - 1] = front_end_types[count];
            front_end_types[count] = temp_front_end;
            break;
        }
    }
}

static STATUS HandleSIParentalProblem(_in_ TUNING_STATUS tuning_status)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR serv_loc = {0};
    PL_PARENTAL_EVENT   parental_payload = {(PARENTAL_EVENT)0,{0}};
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    STATUS status = ERROR;

    /* SI Parental rating is handled only for primary context currently*/
    status = ENGAPIContextGetPrimaryContextID(&context_id);
    if (OK == status)
    {
        xstatus = ENGAPIStreamStateGetCurrentDecoderLocator(&serv_loc);
    }

    if((xstatus == XSTATUS_OK) && (serv_loc.loc_type != LOCATOR_TYPE_XTV_EVENT))
    {
        switch(tuning_status)
        {
            case TUNING_STATUS_SERVICE_RUNNING:
            parental_payload.event                              = PARENTAL_EVENT_SERVICE_RUNNING;
            parental_payload.evt_ref.loc.evt_ref.original_network_id    = serv_loc.loc.srv_ref.original_network_id;
            parental_payload.evt_ref.loc.evt_ref.transport_stream_id    = serv_loc.loc.srv_ref.transport_stream_id;
            parental_payload.evt_ref.loc.evt_ref.service_id             = serv_loc.loc.srv_ref.service_id;
            parental_payload.evt_ref.loc.evt_ref.event_id               = 0;
            parental_payload.evt_ref.loc_type                           = LOCATOR_TYPE_DVB_SERVICE;
            parental_payload.force                                      = TRUE;
            parental_payload.private_data = (TAG)(ULONG)context_id;
            VIDEOGUARD_HandleParentalRatingEvent(&parental_payload);
                break;
            case TUNING_STATUS_SERVICE_UNAVAILABLE:
#ifdef TS_NOT_AVAILABLE_NOTIFICATION
            case TUNING_STATUS_DELIVERY_NOT_FOUNT_IN_NIT:
#endif
                parental_payload.event                              = PARENTAL_EVENT_SERVICE_UNAVAILABLE;
                parental_payload.private_data = (TAG)(ULONG)context_id;
                VIDEOGUARD_HandleParentalRatingEvent(&parental_payload);
                break;
            default:
                 break;
        }
    }
    return OK;
}

static STATUS FallBackTSScanTimerCallback(_in_ TAG user_data)
{
    USHORT context_index = 0;

    EPGE_DBG(("Enter FallBackTSScanTimerCallback"));

    f_fallback_ts_scan_timer = INVALID_TIMER_ID;
    context_index = (ULONG)user_data;

    EPGE_DBG(("FallBackTSScanTimerCallback context_index:%d",context_index));

    /* Clear exisitng Signal lock timer */
    ClearTimer(context_index);

    if (f_fallback_ts_scan_allowed == TRUE)
    {
        f_fallback_ts_scan_allowed = FALSE;

        EPGE_DBG(("FallBackTSScanTimerCallback: AutoScan initiated"));

        f_fallback_ts_scan_triggered = TRUE;

        /* Initiate Auto scan on fallback TS list during bootup only after API manual tune is performed */
        TRANSPORTSTREAM_AutoScanAtBootUp();
    }

    return OK;
}

static void FallBackTSScanClearTimer(void)
{
    EPGE_DBG(("FallBackTSScanClearTimer: f_fallback_auto_scan_timer [%d]", f_fallback_ts_scan_timer));
    if (f_fallback_ts_scan_timer != INVALID_TIMER_ID)
    {
        TIMERUTIL_StopTimer(f_fallback_ts_scan_timer);
        f_fallback_ts_scan_timer = INVALID_TIMER_ID;
    }
    EPGE_DBG(("FallBackTSScanClearTimer: f_fallback_auto_scan_timer = %d", f_fallback_ts_scan_timer));
}

/* Set up Timer */
static void SetTimer(_in_ USHORT timeout, _in_ USHORT context_index)
{
    f_tuning_status[context_index].timer.delay = (ULONG)timeout;
    f_tuning_status[context_index].timer.timer_proc = TimerProc;
    f_tuning_status[context_index].timer.userdata = (void *)&f_tuning_status[context_index].context_id;
    TIMEUTIL_SetTimer(&f_tuning_status[context_index].timer);

    if (f_tuner_select_signal < EPGE_MAX_NUM_TUNERS)
    {
        f_tuner_info[f_tuner_select_signal].is_timer_on = TRUE;
    }
}

/* Clear timer */
static void ClearTimer(_in_ USHORT context_index)
    {
        TIMEUTIL_ClearTimer(&f_tuning_status[context_index].timer);

        if (f_tuner_select_signal < EPGE_MAX_NUM_TUNERS)
        {
            f_tuner_info[f_tuner_select_signal].is_timer_on  =   FALSE;
        }
    }

/* Notification for current locking status */
static STATUS TimerProc (_in_ TIMEUTIL_TIMER *lock_timer)
{
     BOOLEAN notify_lock_status = TRUE;
     USHORT  context_index = 0;
     UBYTE lnb_mode = DEVICE_NONE;
     STATUS status = ERROR;

    if (f_tuner_select_signal < EPGE_MAX_NUM_TUNERS)
    {
        if ((CLIENT_IsFallbackTSScanEnabled() == TRUE) && f_fallback_ts_scan_allowed)
        {
            status = ENGAPIStorageGetLNBMode(&lnb_mode);

            if (lnb_mode == SUPER_SATCR_EN50607 ||lnb_mode == SATCR_DEVICE_1 || lnb_mode == SATCR_DEVICE_2)
            {
                /*making it false so that Fallback TS scan is not triggered on subsequent NO Signal case*/
                f_fallback_ts_scan_allowed = FALSE;

                EPGE_DBG(("TimerProc: Trigger Fallback TS scan for SATCR"));

                f_fallback_ts_scan_triggered = TRUE;

                /*Initiate Auto scan on bootup only after API manual tune is performed*/
                TRANSPORTSTREAM_AutoScanAtBootUp();

                /* donot notify lock status */
                notify_lock_status = FALSE;
            }
        }

        EPGE_DBG(("TimerProc: Signal Notification notified to application for tuner = [%d]",
            f_tuner_select_signal));
        f_tuner_info[f_tuner_select_signal].is_timer_on = FALSE;

        GetIndexFromContextID((*(CONTEXT_ID *)(lock_timer->userdata)), &context_index);

#ifdef FEATURE_HYBRID_SERVICE_LIST
/*Switching to IP instance for Hybrid service is not required for PIP context,
  so not calling HandleHybridServiceTune for PIP context.*/
        if(IsPrimaryContext(context_index))
        {
            EPGE_DBG(("TimerProc= Calling HandleHybridServiceTune for ContextIndex %d",context_index));
            HandleHybridServiceTune(&notify_lock_status, context_index);
        }

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

        if(notify_lock_status == TRUE)
        {
            /* ULive02390196 [ASTRO]SCNA observed after Transponder Scan in Tuner Diagnostics for PVR boxes in DTH mode*/
            if (f_tuner_select_signal < EPGE_MAX_NUM_TUNERS)
            {
#ifdef FEATURE_DEBUG_DIAGNOSTICS
            /* As of now caching the diagnostics info related to service tune will be  done only for primary context */
                if (IsPrimaryContext(context_index))
                {
                    UpdateServiceTuneDiagnosticsInfo(context_index);
                }
#endif /* FEATURE_DEBUG_DIAGNOSTICS */
            }
            NotifyCurrentLockStatus((USHORT)f_tuner_select_signal, FALSE, context_index);
        }
    }
    return OK;
}

/* Notification for current locking status */
static void NotifyCurrentLockStatus(_in_ USHORT tuner_id,_in_ BOOLEAN is_tuner_monitor_xconn,_in_ USHORT context_index)
{
    STATUS status = STATUS_CONTINUE;
#ifdef EPGENGINE_CONFIG_STATISTIC_ENGINE
    SE_SUSPEND_LOG se_payload = {0};
#endif
#ifdef FEATURE_EMS_TEST_FRAME_WORK
        EMS_SRV_MSG             msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
    SIGNAL_LOCK_INFO signal_info = {TUNING_STATUS_NOT_AVAILABLE, CONTEXT_ID_INVALID};

    if (tuner_id < EPGE_MAX_NUM_TUNERS)
    {
        if ((f_tuning_status[context_index].last_tuning_status != f_tuning_status[context_index].current_tuning_status) || (f_tuning_status[context_index].notified_delivery_type != f_tuning_status[context_index].current_delivery_type))
        {
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
            status = NotifyCurrentLockStatusToMP(tuner_id, f_tuning_status[context_index].context_id);
#endif
            EPGE_DBG(("NotifyCurrentLockStatus: tuner_id[%d] context_index[%d] last_tuning_status[%d] current_tuning_status[%d] current_delivery_type[%d]",
                        tuner_id, context_index,
                        f_tuning_status[context_index].last_tuning_status,
                        f_tuning_status[context_index].current_tuning_status,
                        f_tuning_status[context_index].current_delivery_type));

            /* notify to RNC handler()*/
            if (f_tms_signal_lock_ex_callback != NULL)
            {
                signal_info.context_id = f_tuning_status[context_index].context_id;
                signal_info.tuning_status = f_tuning_status[context_index].current_tuning_status;
                f_tms_signal_lock_ex_callback(&signal_info);
            }

            if (f_tms_signal_lock_callback != NULL)
            {
                f_tms_signal_lock_callback(tuner_id, f_tuning_status[context_index].current_tuning_status);
            }
#ifdef FEATURE_EMS_TEST_FRAME_WORK
            EPGE_DBG(("NotifyCurrentLockStatus: Sending Message to EMS tuner_id[%u] service_status[%u]",tuner_id,f_tuning_status[context_index].current_tuning_status));
            memset(&msg, 0, sizeof(EMS_SRV_MSG));
            msg.msg_class =E_EMS_SRV_CLASS_SERVICE_DYNAMIC_STB_EVENT;
            msg.type = E_EMS_SRV_MSG_CLASS_TYPE_DYNAMIC_TUNE_EVENT;
            msg.info.ems_dynamic_stb_event_info.tune_event = f_tuning_status[context_index].current_tuning_status;
            EMS_MONITOR_SendMessage(&msg);
#endif

#ifdef FEATURE_ANALYTICS_LOGGER
            if (f_ivp_logger_signal_lock_callback != NULL)
            {
                f_ivp_logger_signal_lock_callback(&signal_info);
            }
#endif

/* For Non Java EPG projects, no monitoring is being done and tuning status is not updated,
     hence tuning status needs to be updated seperately */
#ifdef FEATURE_OPEN_APP_SUPPORT
            if (f_tuner_info[tuner_id].suppress_signal_lock == FALSE)
            {
                UpdateTuningStatus(context_index);
            }
#endif

            /*  Only Tuner id 0 is registered with AppEngine even though epg
                registered for both the tuners for lock notifications.
                If the live xconnection is on tuner id 1 during tuner monitoring,
                the lock status is not notified to epg. So adding the condition is_tuner_monitor_xconn.
             */
            if ((STATUS_CONTINUE == status) && ( (is_tuner_monitor_xconn) || (f_tuner_info[tuner_id].lock_monitored > 0 )))
            {
                if(IsPrimaryContext(context_index))
                {
                    /*Synchronies the time in SMART CARD with the server to receive any EMM's if required.And
                    CA Callback trigger happens only if the macro (CLIENT_TIMEOUT_FOR_CA_CALLBACK_TRIGGER) is defined*/
                    DoCaCallback(f_tuning_status[context_index].current_tuning_status);

#ifdef FEATURE_UPNP_MEDIARENDERER
                    REMOTEAVTACTION_NotifySignalState(f_tuning_status[context_index].current_tuning_status);
#endif /* FEATURE_UPNP_MEDIARENDERER */
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
           VWSS_CCS_SP_NotifySignalState(f_tuning_status[context_index].current_tuning_status);
#endif

                }
#ifdef EPGENGINE_CONFIG_STATISTIC_ENGINE
                if((f_tuning_status[context_index].current_tuning_status == TUNING_STATUS_LOCKED) || (f_tuning_status[context_index].current_tuning_status == TUNING_STATUS_SERVICE_RUNNING))
                {
                    se_payload.suspend_logging = SE_FALSE;
                }
                else
                {
                    se_payload.suspend_logging = SE_TRUE;
                }
                se_payload.reason = SE_SUSPEND_LOGGING_REASON_SIGNAL_STATUS;
                SEFEEDERAPI_LogSuspendLogging(&se_payload);
#endif
                if((f_signal_lock_callback != NULL) && (f_tuner_info[tuner_id].suppress_signal_lock == FALSE))
                {
                   EPGE_DBG(("NotifyCurrentLockStatus: Primary Context TuningStatus = %d",f_tuning_status[context_index].current_tuning_status));
                    UpdateTuningStatus(context_index);
                    if(IsPrimaryContext(context_index))
                    {
                        /* legacy callback*/
                        f_signal_lock_callback(tuner_id, f_tuning_status[context_index].current_tuning_status);
                        #ifdef FEATURE_MTBF_SUPPORT
                            if(f_tuning_status[context_index].current_tuning_status == TUNING_STATUS_LOCKED)
                            {
                                g_mail_led_indicator_status = TRUE;
                                APISetFrontPanelIndicator(INDICATOR_MAIL,TRUE);
                            }
                            else
                            {
                                g_mail_led_indicator_status = FALSE;
                                APISetFrontPanelIndicator(INDICATOR_MAIL,FALSE);
                            }
                        #endif
                    }
                    /* playercontext callback */
                    EPGE_DBG(("NotifyCurrentLockStatus: Secondary Context TuningStatus = %d",f_tuning_status[context_index].current_tuning_status));
                    CONTEXT_NotifyApplicationStatusChange(f_tuning_status[context_index].context_id,EVENT_TYPE_SIGNAL_STATUS);
                }
            }
        }
    }
}

/* Notify for the last lock status irrespective of the last notified status */
static void
    NotifyLastServiceStatus(_in_ USHORT tuner_id)
    {
        USHORT  context_index = 0;
        if (tuner_id < EPGE_MAX_NUM_TUNERS)
        {
            if (f_signal_lock_callback != NULL)
            {
                GetIndexForPrimaryContext(&context_index);
                EPGE_DBG((" NotifyLastServiceStatus: TuningStatus = %d", f_tuning_status[context_index].current_tuning_status));
                UpdateTuningStatus(context_index);
                f_signal_lock_callback(tuner_id, f_tuning_status[context_index].current_tuning_status);
            }
        }
    }

static void UpdateTuningStatus(USHORT  context_index)
{
    f_tuning_status[context_index].notified_tuning_status = f_tuning_status[context_index].current_tuning_status;
    f_tuning_status[context_index].last_tuning_status = f_tuning_status[context_index].current_tuning_status;
    f_tuning_status[context_index].notified_delivery_type = f_tuning_status[context_index].current_delivery_type;
}

static STATUS
    RequestSignalQualityEvents( _in_ USHORT tuner_id, _in_ BOOLEAN enable, _in_ SIGNAL_QUALITY_REQUEST_TYPE request_type)
    {
        STATUS      status              = ERROR;
        XCONNECTION monitor_xconn       = XCONNECTION_INVALID;
        SIGNAL_MONITOR_PARAM signal_monitor_param = {SIGNAL_MONITOR_TYPE_NONE};
        TUNING_MONITORING_INFO tun_mon_info = {TUNING_MONITORING_PARAM_TYPE_NONE};

        if(tuner_id < EPGE_MAX_NUM_TUNERS)
        {
            if(enable ==  TRUE  )
            {
                if(f_waiting_for_null_cons)
                {
                     f_tuner_info[tuner_id].waiting_for_null_cons = TRUE;
                     status = OK;
                }
                else
                {
                     f_tuner_info[tuner_id].waiting_for_null_cons = FALSE;

                     GetCoreTunerMonInfo(tuner_id, INVALID_FRONTEND, &signal_monitor_param, &tun_mon_info);
                     status =  APIStartTuningMonitoring(&tun_mon_info, &monitor_xconn);

                     if(request_type == REGULAR)
                     {
                         if((OK == status) && f_tuner_info[tuner_id].is_quality_ex_monitored)
                         {
                            EPGE_DBG(("RequestSignalQualityEvents: APIRequestSignalQualityEventsXt: Input: Disable signal quality listening for xconn = [%d]", monitor_xconn));
                             APIRequestSignalQualityEventsXt(FALSE, monitor_xconn) ;
                         }
                         EPGE_DBG(("RequestSignalQualityEvents: APIRequestSignalQualityEvents: Input: Signal quality listening for xconn = [%d] state = [%d]", monitor_xconn, enable));
                         APIRequestSignalQualityEvents(enable, monitor_xconn) ;
                     }
                     else
                     {
                         if((OK == status) && f_tuner_info[tuner_id].is_quality_monitored)
                         {
                            EPGE_DBG(("RequestSignalQualityEvents: APIRequestSignalQualityEvents: Input: Disable signal quality listening for xconn = [%d]", monitor_xconn));
                             APIRequestSignalQualityEvents(FALSE, monitor_xconn) ;
                         }
                         EPGE_DBG(("RequestSignalQualityEvents: APIRequestSignalQualityEventsXt: Input: Signal quality listening for xconn = [%d] state = [%d]", monitor_xconn, enable));
                         APIRequestSignalQualityEventsXt(enable, monitor_xconn) ;
                     }

                     f_tuner_info[tuner_id].tuner_monitor_xconn = monitor_xconn;
                }
            }
            else
            {
                if(request_type == REGULAR)
                {
                    EPGE_DBG(("RequestSignalQualityEvents: APIRequestSignalQualityEvents: Input: Signal quality listening for xconn = [%d] state = [%d]", f_tuner_info[tuner_id].tuner_monitor_xconn, enable));
                    APIRequestSignalQualityEvents(enable, f_tuner_info[tuner_id].tuner_monitor_xconn) ;
                }
                else
                {
                    EPGE_DBG(("RequestSignalQualityEvents: APIRequestSignalQualityEventsXt: Input: Signal quality listening for xconn = [%d] state = [%d]", f_tuner_info[tuner_id].tuner_monitor_xconn, enable));
                    APIRequestSignalQualityEventsXt(enable, f_tuner_info[tuner_id].tuner_monitor_xconn);
                }

                EPGE_DBG(("RequestSignalQualityEvents: APIEndTuningMonitoring: Input: Stop tuning monitoring for xconn = [%d]", f_tuner_info[tuner_id].tuner_monitor_xconn));
                status = APIEndTuningMonitoring (f_tuner_info[tuner_id].tuner_monitor_xconn);

                f_tuner_info[tuner_id].waiting_for_null_cons = FALSE;
                f_tuner_info[tuner_id].tuner_monitor_xconn  = XCONNECTION_INVALID;
            }

            if(request_type == REGULAR)
            {
                f_tuner_info[tuner_id].is_quality_monitored = enable;
                if(enable == TRUE)
                {
                    f_tuner_info[tuner_id].is_quality_ex_monitored = FALSE;
                }
            }
            else
            {
                f_tuner_info[tuner_id].is_quality_ex_monitored = enable;
                if(enable == TRUE)
                {
                    f_tuner_info[tuner_id].is_quality_monitored = FALSE;
                }
            }
        }
        EPGE_DBG(("RequestSignalQualityEvents: Status = %u", status));

        return status;
    }

static STATUS RequestSignalInfoMonByStreamType(_in_ STREAM_TYPE stream_type,
    _in_ BOOLEAN enable, _out_ XCONNECTION *monitor_xconn)
{
    STATUS status = ERROR;
    STREAM_TYPE current_stream_type = STREAM_TYPE_NONE;

    if(XSTATUS_OK == ENGAPIStreamStateGetCurrentDecoderInfo(monitor_xconn,&current_stream_type))
    {
        if(enable== TRUE)
        {
            if(current_stream_type == stream_type )
            {
                EPGE_DBG(("RequestSignalInfoMonByStreamType Xconnection =%ld,\t Stream type=%d",*monitor_xconn,stream_type));
                status = APIRequestSignalQualityEventsXt(TRUE, *monitor_xconn);
            }
        }
        else
        {
            status = APIRequestSignalQualityEventsXt(FALSE, *monitor_xconn);
            EPGE_ERROR_DBG(("RequestSignalInfoMonByStreamType: Disable "));
        }
    }
    else
    {
        status = ERROR;
        EPGE_ERROR_DBG(("RequestSignalInfoMonByStreamType: Invalid stream "));
    }

    return status;
}

static STATUS RequestSignalInfoMonByTunerId(_in_ USHORT tuner_id,
    _in_ BOOLEAN enable, _out_ XCONNECTION *monitor_xconn)
{
    STATUS status = ERROR;

    EPGE_DBG(("Current monitoring tuner_id =%ld,\t enable=%d",tuner_id,enable));
    EPGE_DBG(("Current monitoring is_quality_ex_monitored =%d",f_tuner_info[tuner_id].is_quality_ex_monitored));

    status = RequestSignalQualityEvents(tuner_id, enable, EXTENDED);
    if( status == OK )
    {
        EPGE_DBG(("Current monitoring status =%d",status));
        *monitor_xconn = f_tuner_info[tuner_id].tuner_monitor_xconn;
    }

    return status;
}

static STATUS RequestSignalInfoMonByTunerType(_in_ USHORT tuner_id,  _in_ FRONT_END_TYPE fe_type,
    _in_ BOOLEAN enable, _in_ SIGNAL_MONITOR_PARAM *signal_monitor_param, _in_out_ XCONNECTION *monitor_xconn)

{
    STATUS status = ERROR;
    FRONTEND_TYPE core_fe_type = INVALID_FRONTEND;
    TUNING_MONITORING_INFO tun_mon_info = {TUNING_MONITORING_PARAM_TYPE_NONE};

    core_fe_type = GetCoreFrontendType(fe_type);

    if(signal_monitor_param->signal_monitor_type == SIGNAL_MONITOR_TYPE_LOCATOR)
    {
        if(enable == TRUE)
        {
            GetCoreTunerMonInfo(tuner_id, core_fe_type, signal_monitor_param, &tun_mon_info);
            status =  APIStartTuningMonitoring(&tun_mon_info, monitor_xconn);

            if(OK == status)
            {
                status = APIRequestSignalQualityEventsXt(enable, *monitor_xconn);
            }
        }
        else
        {
            status = APIRequestSignalQualityEventsXt(enable, *monitor_xconn);

            if(OK == status)
            {
                status = APIEndTuningMonitoring(*monitor_xconn);
            }
        }
    }
    else
    {
        status = ERROR;
    }

    return status;
}

static STATUS RequestSignalInformationMonitoring(_in_ ULONG signal_source_mask,
        _in_ SIGNAL_MONITOR_PARAM *signal_monitor_param, _in_ BOOLEAN enable,
        _in_out_ XCONNECTION* monitor_xconn)
{
    STATUS  status                      = ERROR;
    STREAM_TYPE stream_type             = STREAM_TYPE_NONE;
    USHORT  tuner_id                    = 0;
    FRONT_END_TYPE engine_fe_type       = FRONT_END_SATELLITE;
    XCONNECTION xconnection             = XCONNECTION_INVALID;

    EPGE_DBG(("RequestSignalInformationMonitoring:signal_source_mask=0x%x,enable =%d,monitor_xconn =%d",signal_source_mask,enable,*monitor_xconn));
    if(monitor_xconn != NULL)
    {
        if( (signal_source_mask & STREAM_TYPE_MASK) == STREAM_TYPE_MASK )
        {
            /* Parses stream type from mask value*/
            stream_type = (signal_source_mask & STREAM_MASK);

            status = RequestSignalInfoMonByStreamType(stream_type, enable, &xconnection);
        }
        else if( (signal_source_mask & TUNER_TYPE_MASK) == TUNER_TYPE_MASK )
        {
            if(f_waiting_for_null_cons == FALSE)
            {
                engine_fe_type = (signal_source_mask & FRONT_END_MASK);
                tuner_id = (signal_source_mask & TUNER_ID_MASK);
                status = RequestSignalInfoMonByTunerType(tuner_id, engine_fe_type, enable,
                    signal_monitor_param, monitor_xconn);
                xconnection = *monitor_xconn;
            }
            else
            {
                EPGE_DBG(("Signal information monitoring is waiting for null connection : waiting_for_null_cons =%d",f_waiting_for_null_cons));
                status = OK;
            }
        }
        /* To check the given mask of tuner id is valid or not */
        else if( (signal_source_mask & TUNER_MASK) == TUNER_MASK )
        {
            if(f_waiting_for_null_cons == FALSE)
            {
                /* Parses  tunerid from mask value*/
                tuner_id = (signal_source_mask & TUNER_ID_MASK);
                status = RequestSignalInfoMonByTunerId(tuner_id, enable, &xconnection);
            }
            else
            {
                EPGE_DBG(("Signal information monitoring is waiting for null connection : waiting_for_null_cons =%d",f_waiting_for_null_cons));
                status = OK;
            }
        }

        *monitor_xconn  = xconnection;
    }
    return status;
}

/* Tunes to the given descriptor */
static STATUS SelectDeliveryDescriptor(_in_ USHORT tuner_id,
                             _in_ DELIVERY_DESC *d_desc,
                             _in_ XCONNECTION null_cons_xconn,
                             _in_ BOOLEAN is_initiated_by_epg)
{
    STATUS status = ERROR;
    PL_NOTIFY_MANUAL_TUNE_INITIATED pl = {0};
    USHORT context_index = 0;

    if (tuner_id != 0)
        return status;
#ifdef FEATURE_HYBRID_SERVICE_LIST
    if (IsHybridIpTag(d_desc->tag) == FALSE)
#endif /*FEATURE_HYBRID_SERVICE_LIST*/
    {
        ENGAPIDvbSimSetSITableLoadStatus(NIT_TABLE_ID, FALSE);
        ENGAPIDvbSimSetSITableLoadStatus(BAT_TABLE_ID, FALSE);
    }
    DVBSIM_SetSubTableTimeoutNotification(FALSE);

    /*ULive00855180 : Only the initialization should be happened from this place
      and the destination decoder locator should not be created*/
    STREAMSTATE_Initialize();

    EPGE_DBG(("SelectDeliveryDescriptor: APIManualTune: Input: Manual tune called for xconn = [%d]",
                null_cons_xconn));
    status = SetTablePIDForSuperLNB();
    if (OK==status)
    {
          status = APIManualTune(d_desc, null_cons_xconn);
          EPGE_DBG(("SelectDeliveryDescriptor: APIManualTune: status = [%d]",
                      status));
          f_is_manual_tune_called_by_epg = is_initiated_by_epg;

          DVBSIM_UnlockNewTableProcessing();
          /*
          * 1. APIManualTune used to return OK and NOT_OK
          *    only till now. Now, it will return other status like
          *    HARDWARE_RESTRICTION or PARAMETER_ERROR which is returned by
          *    HDI or SHIM.
          * 2. For HARDWARE_RESTRICTION & PARAMETER_ERROR, though
          *    the actual tuning hasnt happened, the resources are configured
          *    and hence this xconnection should not be destroyed.
          * 3. If the status is anyhting other than the above 3, it means no
          *    resources are available and hence the null consumer xconnection
          *    must be destroyed and ERROR status is returned to the caller.
          */

          if (status == ERROR)
          {
              f_request_create_null_conn = FALSE;
          }
          StartPVRModeTimer();

#ifdef FEATURE_MEDIA_GATEWAY
          if(f_is_manual_tune_called_by_epg)
          {
                       /*Disbaling the UPNP services and enabling again during manual tune call by EPG*/
                       APIControlUPnPServices(UPNP_SERVICES_ALL_SERVICES, FALSE);
                       UPNPCLIENT_SetEnableServices(TRUE);
           }
#endif

          if (status == OK)
          {
              if (FALSE == CLIENT_IsBATServicesSubsetOfOtherNetwork())
              {
                  DVBSIM_DisableEITScheduleAndPFInfo(d_desc->tag);
              }
      #ifdef FEATURE_HYBRID_SERVICE_LIST
              /* In case of hybrid front end f_notified_tuning_status,f_last_tuning_status and
              f_current_tuning_status needs to reset only when APImanual tune is done
              for SAT delivery Tag */
              if (IsHybridIpTag(d_desc->tag) == FALSE)
      #endif /*FEATURE_HYBRID_SERVICE_LIST*/
              {
                  for(context_index = 0; context_index < EPGE_MAX_NUMBER_OF_CONTEXTS; context_index++)
                  {
                      f_tuning_status[context_index].notified_tuning_status   = TUNING_STATUS_NOT_AVAILABLE;
                      f_tuning_status[context_index].last_tuning_status  = TUNING_STATUS_NOT_AVAILABLE;
                      f_tuning_status[context_index].current_tuning_status   = TUNING_STATUS_NOT_AVAILABLE;
                  }
              }
          }
     }
    else
    {
        for(context_index = 0; context_index < EPGE_MAX_NUMBER_OF_CONTEXTS; context_index++)
        {
            f_tuning_status[context_index].current_tuning_status   = TUNING_STATUS_NOT_LOCKED;
        }
        EPGE_ERROR_DBG(("SelectDeliveryDescriptor: Failed to tune to Transport Stream"));
    }

    /* ULive00639761 NIT O registeration is Required after Api Manaul tune */
    APISendSelfEvent(AP_EV_MISC_NOTIFY_MANUAL_TUNE_INITIATED, (void *)&pl,
        sizeof(PL_NOTIFY_MANUAL_TUNE_INITIATED));

    EPGE_DBG(("SelectDeliveryDescriptor: Status = %d ", status));
    return status;
}

static void StartPVRModeTimer()
{
    EPGE_DBG(("StartPVRModeTimer: f_first_manual_tune = %u", f_first_manual_tune));

#if ((defined FEATURE_XTV_TWO_STEP_INIT) || (defined FEATURE_EIT_CACHE_IN_FLASH))
    if (!f_first_manual_tune)
    {
        EPGE_DBG(("StartPVRModeTimer: call DVBSIM_SetPVRModeTimer()"));
        f_first_manual_tune  = TRUE;
        DVBSIM_SetPVRModeTimer(CLIENT_GetNITNotificationTimeout());
    }
#else
    if ((CLIENT_PerformSGDAfterManualTune()) && (!f_first_manual_tune))
    {
        EPGE_DBG(("StartPVRModeTimer: call DVBSIM_SetPVRModeTimer()"));
        f_first_manual_tune  = TRUE;
        DVBSIM_SetPVRModeTimer(CLIENT_GetNITNotificationTimeout());
    }
#endif
}

BOOLEAN TRANSPORTSTREAM_IsManualTunePerformed(void)
{
    EPGE_DBG(("TRANSPORTSTREAM_IsManualTunePerformed:f_first_manual_tune = %u",f_first_manual_tune));
    return f_first_manual_tune;
}

static void
    ExtractSignalQualityInformation(_in_ void *payload, _out_ uint32_t *bit_error_rate,
                                    _out_ UBYTE *signal_strength, _out_ UBYTE *signal_quality, _out_ USHORT *tuner_id)
    {
        USHORT  tuner_index = 0;
        PL_SIGNAL_QUALITY   *signal_payload = (PL_SIGNAL_QUALITY*) payload;

        for(tuner_index=0; tuner_index<EPGE_MAX_NUM_TUNERS; ++tuner_index)
                {
            if(signal_payload->xconnection == f_tuner_info[tuner_index].tuner_monitor_xconn)
                {
                *tuner_id = tuner_index;
                break;
                }
            }

        *bit_error_rate  = TRANSPORTSTREAM_GetBitErrorRate(signal_payload->error_count, signal_payload->error_window);
        *signal_strength = signal_payload->signal_level;
        *signal_quality  = signal_payload->signal_margin;


        EPGE_DBG(("ExtractSignalQualityInformation: bit_error_rate = %ld, signal_strength = %d, signal_quality = %d", *bit_error_rate, *signal_strength, *signal_quality));
    }

static void
    DoCaCallback(_in_ TUNING_STATUS current_tuning_status)
    {
        GCA_STATUS  gca_status                  = GCA_ACTION_FAILED;
        STATUS      status                      = OK;
        ULONG       ca_callback_time_out_value  = 0;

        EPGE_DBG(("DoCaCallback: Input :current_tuning_status [%d] ", current_tuning_status));

        status = CLIENT_GetTimeOutForCaCallbackTrigger(&ca_callback_time_out_value);
        EPGE_DBG(("CLIENT_GetTimeOutForCaCallbackTrigger : returned : ca_callback_time_out_value[%u] status[%d]",ca_callback_time_out_value, status));

        if(status == OK)
        {
            if(current_tuning_status == TUNING_STATUS_NOT_LOCKED)
            {
                if(f_is_signal_locked_on_bootup == TRUE)
                {
                    EPGE_DBG(("DoCaCallback: Calling APICaDoCaCallBack"));
                    gca_status = APICaDoCaCallBack(CA_CALLBACK_TYPE,0,NULL);
                    if(gca_status != GCA_OK)
                    {
                        EPGE_DBG(("NOTICE : APICaDoCaCallBack : returned : status: %u", status));
                    }
                }
                StartCaCallbackTimer(ca_callback_time_out_value);
            }
            else
            {
                StopCaCallbackTimer();
            }
            f_is_signal_locked_on_bootup = FALSE;
        }
        else
        {
            EPGE_DBG(("DoCaCallback : Ca callback trigger on no signal is not supported"));
        }

        EPGE_DBG(("DoCaCallback: Exit"));
    }

static void StartCaCallbackTimer(ULONG time_duration)
{
    EPGE_DBG(("StartCaCallbackNotificationTimer: duration: %u", time_duration));

    TIMEUTIL_ClearTimer(&f_ca_callback_timer);
    f_ca_callback_timer.delay       = time_duration;
    f_ca_callback_timer.timer_proc = CaCallbackTimeoutProc;
    f_ca_callback_timer.userdata = NULL;

    EPGE_DBG(("StartCaCallbackNotificationTimer: setting ca callback timer"));

    TIMEUTIL_SetTimer(&f_ca_callback_timer);

    EPGE_DBG(("StartCaCallbackTimer : Exit"));
}

static STATUS
    CaCallbackTimeoutProc(TIMEUTIL_TIMER *Timer)
    {
        STATUS  status                      = ERROR;
        ULONG   ca_callback_time_out_value  = 0;

        EPGE_DBG(("CaCallbackTimeoutProc: Timer: %p", Timer));

        TIMEUTIL_ClearTimer(&f_ca_callback_timer);
        EPGE_DBG(("CaCallbackTimeoutProc: Calling APICaDoCaCallBack"));
        status = APICaDoCaCallBack(CA_CALLBACK_TYPE,0,NULL);

        if(status != GCA_OK)
        {
            EPGE_DBG(("NOTICE : APICaDoCaCallBack : returned : status: %u", status));
        }
        status = CLIENT_GetTimeOutForCaCallbackTrigger(&ca_callback_time_out_value);
        EPGE_DBG(("CaCallbackTimeoutProc : Starting the ca callback timer again with time_out[%u]", ca_callback_time_out_value));
        if(status == OK)
        {
            StartCaCallbackTimer(ca_callback_time_out_value);
        }
        else
        {
            EPGE_DBG(("CaCallbackTimeoutProc : status[%d]", status));
        }

        EPGE_DBG(("CaCallbackTimeoutProc: return status: %u", status));
        return status;
    }

static void
    StopCaCallbackTimer(void)
    {
        EPGE_DBG(("StopCaCallbackTimer"));
        TIMEUTIL_ClearTimer(&f_ca_callback_timer);
        EPGE_DBG(("StopCaCallbackTimer : Exit"));
    }

static void
    InitialiseSignalInformationMonitoringConfig(void)
    {
        USHORT monitoring_index = 0;

        for( monitoring_index =0; monitoring_index < MAX_MONITORING_XCONNECTIONS; monitoring_index++ )
        {
            f_signal_monitoring_config[monitoring_index].signal_source_mask= 0;
            f_signal_monitoring_config[monitoring_index].monitoring_xconn = XCONNECTION_INVALID ;
            f_signal_monitoring_config[monitoring_index].is_monitoring_enabled = FALSE;
            f_signal_monitoring_config[monitoring_index].waiting_for_null_cons = FALSE;
            memset(&f_signal_monitoring_config[monitoring_index].signal_monitor_param, 0x00,
                sizeof(SIGNAL_MONITOR_PARAM));
        }
    }

static void TRANSPORTSTREAM_InitializeTunerInfo(void)
{
    USHORT tuner_index = 0;

    for (tuner_index=0; tuner_index<EPGE_MAX_NUM_TUNERS; ++tuner_index)
    {
        f_tuner_info[tuner_index].tuner_monitor_xconn       = XCONNECTION_INVALID;
        f_tuner_info[tuner_index].is_quality_monitored      = FALSE;
        f_tuner_info[tuner_index].is_quality_ex_monitored   = FALSE;
        f_tuner_info[tuner_index].lock_monitored            = 0;
        f_tuner_info[tuner_index].is_timer_on               = FALSE;
        f_tuner_info[tuner_index].suppress_signal_lock      = FALSE;
        f_tuner_info[tuner_index].waiting_for_null_cons     = FALSE;
    }

    /* Initializing the Context related tuning Info*/
    TuningStatusDataInit();
}

static STATUS RegisterDynamicTablePassphrase()
{
    STATUS  status = OK;

    if (TRUE == CLIENT_IsDynamicNITSigningEnabled())
    {
        status |= RegisterPassphrase(NIT_TABLE_SIGNING);
    }
    if (TRUE == CLIENT_IsDynamicBATSigningEnabled())
    {
        status |= RegisterPassphrase(BAT_TABLE_SIGNING);
    }
    return status;
}

#define PROCESS_PASSPHRASE(status, TABLE, CLIENT_GetPassphraseByteIndexOfCard) \
    do \
    { \
        UBYTE   num_of_list     = EPGE_NV_MAX_PASS_PHRASE_COUNT; \
        UBYTE   num_of_nv_item  = EPGE_NV_MAX_PASS_PHRASE_COUNT; \
        UBYTE   modifiable_passphrase[EPGE_NV_MAX_PASS_PHRASE_COUNT][EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES]; \
        CARD_BYTE_INDEX card_byte_index[EPGE_NV_MAX_PASS_PHRASE_COUNT]; \
        NVRAM_PASSPHRASE nv_passphrase[EPGE_NV_MAX_PASS_PHRASE_COUNT]; \
\
        status = CLIENT_GetPassphraseByteIndexOfCard(&num_of_list, card_byte_index); \
\
        status |= ReadPassphraseFromCard(num_of_list, card_byte_index, modifiable_passphrase); \
        if (OK == status) \
        { \
            status = ReadPassphraseFromNvram(TABLE, &num_of_nv_item, nv_passphrase); \
            if (OK == status) \
            { \
                if (TRUE == IsNewPassphrase(modifiable_passphrase, nv_passphrase)) \
                { \
                    EPGE_DBG(("ProcessPassphrase() <NEW PASS PHRASE>")); \
                    status = UpdatePassphrase(TABLE, modifiable_passphrase); \
                } \
            }  \
        } \
    }while(0)

static STATUS ProcessPassphrase(SIGNING_TABLE_TYPE table_type)
{
    STATUS status = ERROR;

    EPGE_DBG(("ProcessPassphrase() for table type =[%d]", table_type));

    if (NIT_TABLE_SIGNING == table_type)
    {
        PROCESS_PASSPHRASE(status, NIT_TABLE_SIGNING, CLIENT_GetNITPassphraseByteIndexOfCard);
    }
    else if (BAT_TABLE_SIGNING == table_type)
    {
        PROCESS_PASSPHRASE(status, BAT_TABLE_SIGNING, CLIENT_GetBATPassphraseByteIndexOfCard);
    }

    EPGE_DBG(("ProcessPassphrase() status =[%d]", status));

    return status;
}

static STATUS ReadPassphraseFromCard(_in_ UBYTE num_of_list,
    _in_ CARD_BYTE_INDEX *card_byte_index,
    _out_ UBYTE (*modifiable_passphrase)[EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES])
{
    STATUS  status              = ERROR;
    UBYTE   list_count          = 0;
    UBYTE   index_count         = 0;
    UBYTE   no_of_region_block  = 0;
    UBYTE   region_block_size   = 0;
    UBYTE   card_index          = 0;
    UBYTE   region_block_index  = 0;
    UBYTE*  region_data_block   = NULL;

    EPGE_DBG(("ReadPassphraseFromCard()"));

    status = CLIENT_GetPassphraseCardRegionBlockIndex(&region_block_index);
    EPGE_DBG(("ReadPassphraseFromCard() <CLIENT_GetPassphraseCardRegionBlockIndex Status> status =[%d]", status));
    if (OK == status)
    {
        status = ENGAPIVideoguardGetCARegionBlockProperty(&no_of_region_block, &region_block_size);
        EPGE_DBG(("ReadPassphraseFromCard() <ENGAPIVideoguardGetCARegionBlockProperty Status> status =[%d]", status));

        if ((OK == status) && (region_block_size > 0))
        {
            region_data_block = (UBYTE*)APIMalloc(region_block_size);

            if (NULL != region_data_block)
            {
                status = ENGAPIVideoguardReadCARegionBlock(region_block_index, region_data_block);

                for (list_count = 0; (list_count < num_of_list) && (OK == status); list_count++)
                {
                    for (index_count = 0;
                        (index_count < EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES) && (OK == status);
                        index_count++)
                    {
                        card_index = card_byte_index[list_count].byte_index[index_count];
                        modifiable_passphrase[list_count][index_count] = region_data_block[card_index];

                        EPGE_DBG(("ReadPassphraseFromCard() <Pass Phrase From Card> card_location =[%d] data[%d][%d] =[%d]",
                                card_index, list_count, index_count, modifiable_passphrase[list_count][index_count]));
                    }
                }
                APIFree(region_data_block);
            }
            else
            {
                EPGE_ERROR_DBG(("ReadPassphraseFromCard() <Malloc failed for the size> size =[%d]", region_block_size));
            }
        }
    }
    EPGE_DBG(("ReadPassphraseFromCard() <Return Status> status =[%d]", status));
    return status;
}

static STATUS ReadPassphraseFromNvram(_in_ SIGNING_TABLE_TYPE table_type,
    _in_ UBYTE *num_of_item, NVRAM_PASSPHRASE *nv_passphrase)
{
    STATUS  status = ERROR;
    UBYTE   loop_count = 0;

    EPGE_DBG(("ReadPassphraseFromNvram()"));

    for (loop_count = 0;
        loop_count < *num_of_item && loop_count < EPGE_NV_MAX_PASS_PHRASE_COUNT;
        loop_count++)
    {
        switch (table_type)
        {
          case NIT_TABLE_SIGNING:
            status = STORAGE_GetNITPassphrase(&nv_passphrase[loop_count], loop_count);
            break;

          case BAT_TABLE_SIGNING:
            status = STORAGE_GetBATPassphrase(&nv_passphrase[loop_count], loop_count);
            break;
        }
    }
    *num_of_item = loop_count;

    EPGE_DBG(("ReadPassphraseFromNvram() <Return Status> status =[%d]", status));
    return status;
}

static BOOLEAN IsNewPassphrase(
    UBYTE (*modifiable_passphrase)[EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES],
    NVRAM_PASSPHRASE *nv_passphrase)
{
    BOOLEAN is_new = FALSE;
    UBYTE   loop_count = 0;

    for (loop_count = 0;
        loop_count < EPGE_NV_MAX_PASS_PHRASE_COUNT && (FALSE == is_new);
        loop_count++)
    {
        if (0 != memcmp(modifiable_passphrase[loop_count],
                    nv_passphrase[loop_count].passphrase,
                    EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES))
        {
            is_new = TRUE;
            EPGE_DBG(("IsNewPassphrase() <New Pass Phrase Found @> loop_count =[%d]", loop_count));
        }
    }

    return is_new;
}

#define UPDATE_PASSPHRASE(status, STRUCT_PASSPHRASE, NVRAM_PutPassphrase, CLIENT_GetPassphrase, APIRegisterPassphrase) \
    do \
    { \
        UBYTE   loop_count = 0; \
        UBYTE   byte_count = 0; \
        UBYTE   passphrase_count = EPGE_NV_MAX_PASS_PHRASE_COUNT; \
        NVRAM_PASSPHRASE nv_passphrase[EPGE_NV_MAX_PASS_PHRASE_COUNT]; \
        STRUCT_PASSPHRASE passphrase[EPGE_NV_MAX_PASS_PHRASE_COUNT]; \
\
        status = CLIENT_GetPassphrase(&passphrase_count, passphrase); \
\
        for (loop_count = 0; (loop_count < EPGE_NV_MAX_PASS_PHRASE_COUNT) && (OK == status); \
            loop_count++) \
        { \
            memcpy(nv_passphrase[loop_count].passphrase, \
                modifiable_passphrase[loop_count], \
                EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES); \
\
            EPGE_DBG(("UpdatePassphrase() <Store Passphrase in NVRAM> ")); \
            status = NVRAM_PutPassphrase(&nv_passphrase[loop_count], loop_count); \
\
            /* Combine the passphrases (hardcoded passphrase + values from the card) */ \
            for (byte_count  = 0; byte_count  < EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES; byte_count++) \
            { \
                passphrase[loop_count].passphrase[passphrase[loop_count].passphrase_length] = modifiable_passphrase[loop_count][byte_count]; \
                passphrase[loop_count].passphrase_length++; \
            } \
\
            EPGE_DBG(("UpdatePassphrase() <Pass phrase set with Core is> %d.passphrase =[%s] %d.passphrase_length =[%d]", \
                loop_count, passphrase[loop_count].passphrase, \
                loop_count, passphrase[loop_count].passphrase_length)); \
        } \
        if (OK == status) \
        { \
            /* Register the pass phrase with Core */ \
            status = APIRegisterPassphrase(EPGE_NV_MAX_PASS_PHRASE_COUNT, passphrase); \
            EPGE_DBG(("UpdatePassphrase() <Status of APIRegisterPassphrase()> status =[%d]", status)); \
        } \
    }while(0)

static STATUS UpdatePassphrase(SIGNING_TABLE_TYPE table_type,
    UBYTE (*modifiable_passphrase)[EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES])
{
    STATUS status = ERROR;

    EPGE_DBG(("UpdatePassphrase() for table type =[%d]", table_type));
    if (NIT_TABLE_SIGNING == table_type)
    {
        UPDATE_PASSPHRASE(status, NIT_PASSPHRASE, STORAGE_PutNITPassphrase, CLIENT_GetNITPassphrase, APIRegisterNITPassphrase);
    }
    else if (BAT_TABLE_SIGNING == table_type)
    {
        UPDATE_PASSPHRASE(status, BAT_PASSPHRASE, STORAGE_PutBATPassphrase, CLIENT_GetBATPassphrase, APIRegisterBATPassphrase);
    }

    EPGE_DBG(("UpdatePassphrase() status =[%d]", status));

    return status;
}

#define REGISTER_PASSPHRASE(status, STRUCT_PASSPHRASE, TABLE, CLIENT_GetPassphrase, APIRegisterPassphrase) \
    do {\
        UBYTE   loop_count = 0; \
        UBYTE   byte_count = 0; \
        UBYTE   num_of_item = EPGE_NV_MAX_PASS_PHRASE_COUNT; \
        NVRAM_PASSPHRASE nv_passphrase[EPGE_NV_MAX_PASS_PHRASE_COUNT]; \
        STRUCT_PASSPHRASE passphrase[EPGE_NV_MAX_PASS_PHRASE_COUNT]; \
\
        status = ReadPassphraseFromNvram(TABLE, &num_of_item, nv_passphrase); \
        if (OK == status)\
        {\
            num_of_item = EPGE_NV_MAX_PASS_PHRASE_COUNT; \
            status = CLIENT_GetPassphrase(&num_of_item, passphrase); \
            EPGE_DBG(("RegisterPassphrase() <Status of CLIENT_GetPassphrase()> status =[%d]", status));\
            if (OK == status)\
            {\
                for (loop_count = 0; loop_count < EPGE_NV_MAX_PASS_PHRASE_COUNT; loop_count++)\
                {\
                    /* Combine the passphrases (hardcoded passphrase + values from the card) */\
                    for (byte_count  = 0; byte_count  < EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES; byte_count++)\
                    {\
                        passphrase[loop_count].passphrase[passphrase[loop_count].passphrase_length] =\
                            nv_passphrase[loop_count].passphrase[byte_count];\
                        passphrase[loop_count].passphrase_length++;\
                    }\
                }\
\
                /* Register the pass phrase with Core */\
                status = APIRegisterPassphrase(EPGE_NV_MAX_PASS_PHRASE_COUNT, passphrase);\
            }\
        }\
            EPGE_DBG(("RegisterPassphrase() <Status of APIRegisterPassphrase()> status =[%d]", status));\
    }while (0)

static STATUS RegisterPassphrase(SIGNING_TABLE_TYPE table_type)
{
    STATUS status = ERROR;

    EPGE_DBG(("RegisterPassphrase() for table type =[%d]", table_type));
    if (NIT_TABLE_SIGNING == table_type)
    {
        REGISTER_PASSPHRASE(status, NIT_PASSPHRASE, NIT_TABLE_SIGNING,
            CLIENT_GetNITPassphrase, APIRegisterNITPassphrase);
    }
    else if (BAT_TABLE_SIGNING == table_type)
    {
        REGISTER_PASSPHRASE(status, BAT_PASSPHRASE, BAT_TABLE_SIGNING,
            CLIENT_GetBATPassphrase, APIRegisterBATPassphrase);
    }
    EPGE_DBG(("RegisterPassphrase() status =[%d]", status));

    return status;
}

static void SetConfigParamOnInitialization(void)
{
    STATUS status = ERROR;

    /*currently supporting Auto FEC only for satellite box.*/
    /*Driver should support the auto FEC*/
    /*core need the auto fec not be allowed to set from EPG if client flag is not enabled */
    /*It should not be store in the Nvram also */
    /*Core should have this check inside there api*/

    if( CLIENT_IsAutoFECEnabled() == TRUE )
    {
        status = APISetCoreConfigParam(FEC_AUTO_MODE_FLAG,(TAG)TRUE);
        EPGE_DBG(("SetConfigParamOnInitialization : APISetCoreConfigParam returned status [0x%x]", status));
    }
    else
    {
        EPGE_DBG(("SetConfigParamOnInitialization : CLIENT_IsAutoFECEnabled NOT defined"));
    }
}

static void HandleEnableStreamOnInitialization(void)
{
#ifndef FEATURE_XTV_TWO_STEP_INIT

#ifdef FEATURE_EIT_CACHE_IN_FLASH
    /* Disable PVR before starting auto HomeTS Scan,
    * Enable after getting NIT notification */
    if (!f_first_manual_tune)
    {
        EPGE_DBG(("ENGAPITransportStreamTuneToTransportStream: Disable PVR before starting auto HomeTS Scan"));
        ENGAPIStreamEnableStreams(FALSE, E_XREC_ERR_REASON_OK, XPVR_ENABLED_TYPE_ALL);
    }
#else
    if((!f_first_manual_tune) && (CLIENT_PerformSGDAfterManualTune()))
    {
        EPGE_DBG(("ENGAPITransportStreamTuneToTransportStream: Disable PVR before starting auto HomeTS Scan"));
        ENGAPIStreamEnableStreams(FALSE, E_XREC_ERR_REASON_OK, XPVR_ENABLED_TYPE_ALL);
    }
#endif /* FEATURE_EIT_CACHE_IN_FLASH */

#endif /* FEATURE_XTV_TWO_STEP_INIT */
}

#ifdef FEATURE_HYBRID_SERVICE_LIST
static void HandleHybridServiceTune(_out_ BOOLEAN *notify_lock_status, _in_ USHORT context_index)
{
    LOCATOR locator = {0};
    ULONG conf_handle = 0;
    TUNE_STATE tune_state = 0;
    XSTATUS xstatus = XSTATUS_ERROR;
    EPG_SERVICE_INFO epg_serv_info = {{0}};
    XCONNECTION xconn = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    *notify_lock_status = TRUE;
    ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, &stream_type);
    EPGE_DBG((" HandleHybridServiceTune: stream_type [%d] current_tuning_status[%d]",
        stream_type, f_tuning_status[context_index].current_tuning_status));
    if ((stream_type == STREAM_TYPE_LIVE)
        && (f_tuning_status[context_index].current_tuning_status == TUNING_STATUS_NOT_LOCKED))
    {
        /*Get the current Service Locator which will be the SAT service locator of the hybrid
        service from which we can retrieve its corresponding IP service locator*/
        ENGAPIStreamStateGetCurrentDecoderLocator(&locator);
        ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&locator,&epg_serv_info);
        EPGE_DBG((" HandleHybridServiceTune: delivery_type_mask [%d], delivery_type [%d]",
            epg_serv_info.hybrid_serv_info.delivery_type_mask, epg_serv_info.hybrid_serv_info.delivery_type));
		//checking delivery_sub_type is used in IPMC mode installation to identify hybrid IPMC channels
        if ((epg_serv_info.hybrid_serv_info.delivery_type_mask == HYBRID_SERVICE)
            && (epg_serv_info.hybrid_serv_info.delivery_type == SERVICE_DELIVERY_TYPE_SAT || epg_serv_info.hybrid_serv_info.delivery_sub_type == SERVICE_DEL_SUB_TYPE_MULITCAST))
        {
            /*Get the IP Service Locator for this Hybrid Service through alternate index*/
#ifdef ENABLE_EMD_SUPPORT
            SERVICEQUERY_GetAlternateServiceLocator(SERVICE_QUERY_FILTER_TYPE_LCN, &locator);
#else
            DVBSIM_GetServiceLocatorAtIndex(epg_serv_info.hybrid_serv_info.alternate_index,
                &locator);
        #endif
            if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
            {
            /* TODO : Currently handled only for primary context, need to enhance further for secondary */
                xstatus = STREAMSTATE_HandleServiceTuneRequest(TUNE_REQUEST_SWITCH_CURRENT_SERVICE_TO_OTT);
                if(xstatus !=XSTATUS_OK)
                {
                    EPGE_DBG((" HandleHybridServiceTune: initiating IP tune call "));
                    /*Initiating Tune Call with IP Service Locator for Hybrid service*/
                    xstatus = ENGAPIStreamStateLiveTune(&locator,&conf_handle,FALSE,&tune_state,FALSE, context_id);
                }
            }
            if (xstatus == XSTATUS_OK)
            {
                *notify_lock_status = FALSE;
            }
        }
    }
    EPGE_DBG((" HandleHybridServiceTune : notify_lock_status [%d]", *notify_lock_status));
}

static BOOLEAN IsValidNotification(_in_ XCONNECTION cur_decoder_xconn,
    _in_ USHORT tuner_id, _in_ USHORT context_index)
{
    BOOLEAN notify = TRUE;
    USHORT num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end);
    EPGE_DBG(("IsValidNotification : num_of_front_end = [%d] ",
        num_of_front_end));

    /* Engine should not send signal lock or signal not lock notification to JEPG
    if Signal is already Locked for other front end*/
    if ((FALSE == STREAMSTATE_IsFirstLiveTuneInitiated())
        && (cur_decoder_xconn == XCONNECTION_INVALID)
        && (f_tuning_status[context_index].notified_tuning_status == TUNING_STATUS_LOCKED)
        && (num_of_front_end > 1))
    {
        notify = FALSE;
        EPGE_DBG(("IsValidNotification : No need to notify as signal is already locked for other front end"));
    }
    return notify;
}

/* Method tells whether SI tables (BAT & NIT) needs to be reset or not. It returns FALSE when
num_of_front_end are more then 1 and delivery_tag is IP_DELIVERY_TAG else it returns TRUE */
static BOOLEAN IsHybridIpTag(_in_ UBYTE delivery_tag)
{
    STATUS status = ERROR;
    BOOLEAN  ret = FALSE;
    USHORT  num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    status = ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end);

    if ((status == OK) && (num_of_front_end > 1) && (delivery_tag == IP_DELIVERY_TAG))
    {
        ret = TRUE;
    }

    EPGE_DBG((" IsSITableLoadStatusNeedsToReset : ret[%d]", ret));
    return ret;
}

/*Method checks whether there is any change of front end with respect to the values which are
stored in NVRAM and the new values which are been passed by Application. Here new front end
indicats to the new front end values and the old front end indicats the values which are being
stored in NVRAM.*/
static BOOLEAN IsFrontEndChanged(_in_ ULONG *old_front_end_types,
    _in_ USHORT old_num_of_front_end, _in_ ULONG *new_front_end_type,
    _in_ USHORT new_num_of_front_end)
{
    USHORT old_index = 0;
    USHORT new_index = 0;
    BOOLEAN is_matched = FALSE;
    BOOLEAN is_front_end_changed = FALSE;

    if (old_num_of_front_end != new_num_of_front_end)
    {
        is_front_end_changed = TRUE;
    }
    else
    {
        for (old_index = 0; old_index < old_num_of_front_end &&
            old_index < MAX_SUPPORTED_FRONT_ENDS; old_index++)
        {
            for(new_index = 0; new_index < new_num_of_front_end &&
                new_index < MAX_SUPPORTED_FRONT_ENDS; new_index++)
            {
                if (old_front_end_types[old_index] == new_front_end_type[new_index])
                {
                    is_matched = TRUE;
                    break;
                }
            }
            if (is_matched== FALSE)
            {
                is_front_end_changed = TRUE;
                break;
            }
        }
    }
    return is_front_end_changed;
}

static void ResetManualTuneGlobals(void)
{
    f_request_create_null_conn = FALSE;
    f_waiting_for_null_cons = FALSE;
#if ((defined FEATURE_HDD_EXTENDER_SUPPORT || defined ENABLE_LINUX_FS_SUPPORT) && (!defined FEATURE_OPEN_APP_SUPPORT))
    f_first_manual_tune = TRUE;
#else
    f_first_manual_tune = FALSE ;
#endif

}

#endif /* FEATURE_HYBRID_SERVICE_LIST */


static void GlowLedBasedonServiceType(_in_ void* payload)
{
   STATUS  status     = ERROR;
   XSTATUS xstatus = XSTATUS_ERROR;
   BOOLEAN nit_status = FALSE;
   BOOLEAN bat_status = FALSE;
   LOCATOR srv_loc   = {0};
   SERVICE_TYPE srv_type = 0 ;
   STREAM_TYPE stream_type = STREAM_TYPE_NONE;
   UBYTE  no_sources = 0;
   UBYTE  count = 0;
   PL_SERVICE_STATUS *srv_payload = (PL_SERVICE_STATUS*)payload;
   OPERATING_MODES    stb_Mode = NORMAL_MODE;
   ENG_SVC_INDICATOR_TYPE *led_srv_type = NULL;

   /* It will handle this scenario only in case of signal locked state.If signal
   is not in locked state then  it will exit ITV state and go to EPG.*/

   if (CLIENT_GetLedPreferrenceBasedonServiceType(&led_srv_type, &no_sources) == OK)
   {
       if (A_ITV == ENGAPIStatesGetApplicationType())
       {
          status = ENGAPISystemGetSTBOpertingMode(&stb_Mode);
          status |= ENGAPIDvbSimGetSITableLoadStatus(NIT_TABLE_ID, &nit_status);
          status |= ENGAPIDvbSimGetSITableLoadStatus(BAT_TABLE_ID, &bat_status);
          xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&(srv_payload->xconnection), &stream_type);

          EPGE_DBG(("GlowLedBasedonServiceType :status[%d] xstatus =%d nit_status  = %d bat_status = %d stb_Mode= %d",\
                    status, xstatus, nit_status, bat_status, stb_Mode));
          if ((status == OK) && (xstatus == XSTATUS_OK) && (stream_type == STREAM_TYPE_LIVE) && (stb_Mode == NORMAL_MODE) && (nit_status == TRUE) && (bat_status == TRUE))
          {
               srv_loc.loc.srv_ref = srv_payload->service_ref;
               ENGAPIDvbSimGetServiceType(&srv_loc, &srv_type);
               EPGE_DBG((" GlowLedBasedonServiceType : servicetype[%d]", srv_type));

               for (count = 0; count < no_sources; count++)
               {
                   if (led_srv_type[count].srv_type == srv_type)
                   {
                       status = ENGAPISystemSetFrontPanelIndicator(led_srv_type[count].indicator_type, TRUE);
                       EPGE_DBG((" GlowLedBasedonServiceType : status[%d]", status));
                   }
               }
          }
       }
       else
       {

           EPGE_ERROR_DBG(("GlowLedBasedonServiceType:APP is other then ITV. LED not glowed by Engine..!!"));
       }
   }
   EPGE_DBG((" GlowLedBasedonServiceType : status[%d]", status));
}

/*Currently method handles the service list updation, when the service_status is
SS_NO_SIGNAL_LOCK. and stream_type is STREAM_TYPE_NONE*/
static void HandleServiceListUpdation(_in_ SERVICE_STATUS service_status,
    _in_ STREAM_TYPE stream_type)
{
#ifdef FEATURE_HYBRID_SERVICE_LIST
    STATUS status = ERROR;
    USHORT card_bouquet_id = 0;
    USHORT  num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    status = ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end);
    /*Condition to handle the case "RF is not connected on bootup". In this case Engine
    internally sets the BAT acquired status to time out for primary front end first and then
    sends a service list update notification to Application based on the secondary BAT
    availability.
    Note:-1. The case is handled only for the Hybrid project i.e. projects which supports more
    then one front end at the run time. This condition is added because when the num_of_front_end
    is only one we should not send the service list update notification to application with status
    time out.
    2. Other case i.e. "Ethernate is not connected" case is handled in Core, in that case Core
    sends the EV_SERVICE_LIST_ACQUISITION_STATUS (in dvbsim modulue) with service list
    auquired status as SERVICE_LIST_ACQ_STATUS_TIMEOUT.*/
    if ((status == OK) && (num_of_front_end > 1) && (service_status == SS_NO_SIGNAL_LOCK))
    {
        if ((FALSE == STREAMSTATE_IsFirstLiveTuneInitiated()) &&
            (f_is_manual_tune_called_by_epg == FALSE) &&
            (stream_type == STREAM_TYPE_NONE) &&
            (FALSE == NetworkSearch_IsSearchStarted()))
        {
            status = VIDEOGUARD_GetBouquetID(&card_bouquet_id);
            if (status == OK)
            {
                /*Here the first param (card_bouquet_id) indicates that this call is been made
                for updating the BAT information for primary front end*/
                DVBSIM_HandleBATAndServiceListUpdation(card_bouquet_id, STATUS_TIME_OUT);
            }
        }
    }
#endif /* FEATURE_HYBRID_SERVICE_LIST */
}

static STATUS GetTSFromIndex (_in_ USHORT ep_index,
    _in_ ULONG front_end_type, _out_ TRANSPORT_STREAM* transport_stream)
{
    STATUS status              =   OK;

    EPGE_ENTRY_DBG(("GetTSFromIndex"));
    EPGE_DBG(("GetTSFromIndex : get TS for index [%d] front_end_type = [%d]", ep_index, front_end_type));

    if(ep_index < ENTRY_POINT_CLIENT_INDEX_BASE_OFFSET)
    {
        status = ENGAPIStorageGetTransportStream (ep_index, transport_stream, front_end_type);
    }
    else
    {
        ep_index = ep_index - ENTRY_POINT_CLIENT_INDEX_BASE_OFFSET;
        status = TRANSPORTSTREAM_GetTransportStream (ep_index, front_end_type, transport_stream);
    }

    EPGE_DBG(("GetTSFromIndex : status = [0x%x]", status));
    EPGE_EXIT_DBG((" GetTSFromIndex"));
    return status;
}

static BOOLEAN IsXConnectionUsedForTunerMonitoring(_in_ XCONNECTION payload_xconn)
{
    USHORT tuner_index = 0;
    BOOLEAN is_tuner_monitor_xconn = FALSE;

    for(tuner_index = 0; tuner_index < EPGE_MAX_NUM_TUNERS; ++tuner_index)
    {
        if (((f_tuner_info[tuner_index].is_quality_monitored) || (f_tuner_info[tuner_index].is_quality_ex_monitored))
            && (payload_xconn == f_tuner_info[tuner_index].tuner_monitor_xconn))
        {
            is_tuner_monitor_xconn = TRUE;
            break;
        }
    }

    return is_tuner_monitor_xconn;
}

/* Handle tuner lock/unlcok notification in case service status notification is
   sent for monitoring xconn(not shared with live xconn) */
static void HandleTunerMonitoringServiceStatus(_in_ SERVICE_STATUS service_status,
    _in_ USHORT tuner_id, _in_ BOOLEAN notify_epg, _in_ USHORT context_index)
{
    XCONNECTION   cur_decoder_xconn  = XCONNECTION_INVALID;
    TUNING_STATUS tuning_status = TUNING_STATUS_NOT_AVAILABLE;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    SIGNAL_LOCK_INFO signal_info = {TUNING_STATUS_NOT_AVAILABLE, CONTEXT_ID_INVALID};

    if (((f_signal_lock_callback != NULL) || (f_tms_signal_lock_callback != NULL) || (f_tms_signal_lock_ex_callback != NULL))
        && (f_tuner_info[tuner_id].suppress_signal_lock == FALSE))
    {
        switch (service_status)
        {
            case SS_DELIVERY_NOT_FOUND_IN_NIT:
            case SS_AWAITING_SIGNAL_LOCK:
            case SS_NO_SIGNAL_LOCK:
            /* case SS_ATTEMPTING_ALTERNATE_FREQ: *//* No need to notify EPG */
                tuning_status = TUNING_STATUS_NOT_LOCKED;
                break;
            case SS_NO_SERVICE_SELECTED:
            case SS_MISMATCHED_TS_ID_IN_PAT:
            case SS_AWAITING_SERVICE_INFORMATION:
            case SS_SERVICE_UNAVAILABLE:
            case SS_SERVICE_RUNNING:
                tuning_status = TUNING_STATUS_LOCKED;
                break;
            default:
                notify_epg = FALSE;
                EPGE_ERROR_DBG(("HandleTunerMonitoringServiceStatus: Unknow monitoring"
                    "service status service_status = %d",service_status));
        }

        /* ULive01459696 : On signal lock, there wont be any valid decoding xconnection to
           update the state machine, and on going to FSV, EPG wont get the signal locked status if they
           call for last notified or current status. Hence Engine will update the state machine in this case.*/
        if ((tuning_status == TUNING_STATUS_LOCKED) &&
            ((ENGAPIStreamStateGetCurrentDecoderInfo(&cur_decoder_xconn, &stream_type)) == XSTATUS_ERROR))
        {
            f_tuning_status[context_index].current_tuning_status = TUNING_STATUS_LOCKED;
            f_tuning_status[context_index].notified_tuning_status = TUNING_STATUS_LOCKED;
            f_tuning_status[context_index].last_tuning_status = TUNING_STATUS_LOCKED;
        }

        if (TRUE == notify_epg)
        {
            /* Clear previous timer if any started. */
            if ((f_tuner_select_signal < EPGE_MAX_NUM_TUNERS) && f_tuner_info[f_tuner_select_signal].is_timer_on == TRUE)
            {
                /* Before clearing the timer, update all tuning status varaibales*/
                UpdateTuningStatus(context_index);
                ClearTimer(context_index);
            }
            EPGE_DBG(("HandleTunerMonitoringServiceStatus: Notify tuner status for Monitoring Xconn"));
            if (f_signal_lock_callback != NULL)
            {
                f_signal_lock_callback(tuner_id, (USHORT)tuning_status);
            }
#ifdef FEATURE_OPEN_APP_SUPPORT
            /* notify to RNC handler()*/
            if (f_tms_signal_lock_ex_callback != NULL)
            {
                signal_info.context_id = f_tuning_status[context_index].context_id;
                signal_info.tuning_status = tuning_status;
                f_tms_signal_lock_ex_callback(&signal_info);
            }

            if (f_tms_signal_lock_callback != NULL)
            {
                f_tms_signal_lock_callback(tuner_id, (USHORT)tuning_status);
            }
#endif
        }
    }

    else
    {
        EPGE_DBG(("HandleTunerMonitoringServiceStatus: signal lock handler is not registered"));
    }
}

/* Handle tuner lock/unlcok notification in case service status notification is
   sent for current decoder xconn */
static void SendTunerLockNotification(_in_ USHORT tuner_id, _in_ BOOLEAN is_tuner_monitor_xconn,
    _in_ BOOLEAN notify_epg, _in_ BOOLEAN notify_immediate, _in_ PL_SERVICE_STATUS* service_status_payload, _in_ USHORT context_index)
{
    STATUS status = ERROR;
    USHORT time_out_value = 0;
    API_DEVICE_INFO device_info = {NULL};
    API_TUNER_INFO tuner_info = {0};
    XCONNECTION xconn = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    UBYTE lnb_mode = DEVICE_NONE;
    STREAM_STATE stream_state = STREAM_STATE_NONE;
    USHORT additional_time_out = 0;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    USHORT timeout_fallback_auto_scan = TIMEOUT_FOR_FALLBACK_AUTOSCAN;
    UBYTE fallback_ts_scan_start_index = 0;
    UBYTE fallback_ts_scan_end_index = 0;
    USHORT num_fallback_tps = 0;
    USHORT num_network_search_tp = 0;

    EPGE_DBG(("SendTunerLockNotification: tuner_id[%d] is_tuner_monitor_xconn[%d] notify_epg[%d] notify_immediate[%d] context_index[%d]",
                    tuner_id, is_tuner_monitor_xconn, notify_epg, notify_immediate, context_index));

    if ((CLIENT_IsFallbackTSScanEnabled() == TRUE) && f_fallback_ts_scan_allowed && 
        (f_tuning_status[context_index].current_tuning_status == TUNING_STATUS_NOT_LOCKED) && (!is_tuner_monitor_xconn))
    {
        status = ENGAPIStorageGetLNBMode(&lnb_mode);

        if (lnb_mode == UNIVERSAL || lnb_mode == SUPER_LNB_DEVICE)
        {
            EPGE_DBG(("SendTunerLockNotification:Start timer to trigger Fallback TS scan"));

            TIMERUTIL_StartTimer(&f_fallback_ts_scan_timer,
                            timeout_fallback_auto_scan * NUMBER_OF_MILLISECONDS_PER_SEC,
                            FallBackTSScanTimerCallback,
                            (TAG)(ULONG)context_index);
        }
    }

    device_info.tuner_info = &tuner_info;
    time_out_value = CLIENT_GetTimeoutSignalLockNotification();

    status = APIGetDeviceInfoByXconnection(service_status_payload->xconnection, DEVICE_TUNER, &device_info);
    if (status == OK)
    {
        status = CLIENT_GetTimeoutSignalLockNotificationByTunerType(tuner_info.tuner_type,
            tuner_info.tuner_sub_type, &time_out_value);
    }

    if (is_tuner_monitor_xconn || ((notify_immediate == TRUE) && (notify_epg == TRUE)))
    {
        EPGE_DBG(("SendTunerLockNotification: Notify EPG"));

        if (CLIENT_IsFallbackTSScanEnabled() == TRUE)
        {
           EPGE_DBG(("SendTunerLockNotification:Signal locked, fallback TS scan not required"));
           f_fallback_ts_scan_allowed = FALSE;

           /* Clear Fallback TS scan timer */
           FallBackTSScanClearTimer();
        }

        ClearTimer(context_index); /* Clear previous timer if any started */
        /* ULive02390196 [ASTRO]SCNA observed after Transponder Scan in Tuner Diagnostics for PVR boxes in DTH mode*/
        if (f_tuner_select_signal < EPGE_MAX_NUM_TUNERS)
        {
#ifdef FEATURE_DEBUG_DIAGNOSTICS
        /* As of now caching the diagnostics info related to service tune will be  done only for primary context */
            if ((IsPrimaryContext(context_index)) && (service_status_payload->status != SS_AWAITING_SIGNAL_LOCK))
            {
                UpdateServiceTuneDiagnosticsInfo(context_index);
            }
#endif /* FEATURE_DEBUG_DIAGNOSTICS */
        }
        NotifyCurrentLockStatus(tuner_id, is_tuner_monitor_xconn, context_index);
    }
    else if (notify_epg == TRUE)
    {
        /*Added logic to increase timeout for no signal notification in case of SATCR to
         * avoid momentry no signal osd during collision and retry scenario */
        if (0 != (additional_time_out = CLIENT_GetAdditionalTimeoutSignalLockNotification()))
        {
            status = ENGAPIContextGetPrimaryContextID(&context_id);
            if (OK == status)
            {
                ENGAPIStreamStateGetCurrentDecoderStreamState(context_id, &stream_state);
            }
            status = ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, &stream_type);
            status |= ENGAPIStorageGetLNBMode(&lnb_mode);
            EPGE_DBG(("SendTunerLockNotification: status = %d, lnb_mode = %d, stream_state = %d, stream_type = %d",status, lnb_mode, stream_state,stream_type));
            if ((SUPER_SATCR_EN50607 == lnb_mode) &&
                    ((stream_type == STREAM_TYPE_NONE) || ((stream_type == STREAM_TYPE_LIVE) &&
                        (stream_state == STREAM_STATE_STARTING || stream_state == STREAM_STATE_CREATED))))
            {
                 /* Additional time out in case of bootup. Ignore in case of standby out without signal */
                if ((stream_type == STREAM_TYPE_NONE) && (APPBASE_IsSystemTimeAvailable() == FALSE))
                {
                    time_out_value += additional_time_out;
                }
                time_out_value += additional_time_out;
            }
        }

        /* In fallback TS scan, when network scan is performed on all the fallback TPs and it fails to lock */
        /* set the timeout for no signal notification to TIMEOUT_FOR_FALLBACK_AUTOSCAN */
        if ((CLIENT_IsFallbackTSScanEnabled() == TRUE) && (f_fallback_ts_scan_triggered == TRUE))
        {
            /* Get TS start index and end index for Fallback TS scan feature */
            CLIENT_GetFallbackTSScanIndexRange(&fallback_ts_scan_start_index, &fallback_ts_scan_end_index);

            /* Get the number of TP which will be scanned by Fallback TS scan from the start and end index */
            num_fallback_tps = (fallback_ts_scan_end_index - fallback_ts_scan_start_index) + 1;

            /*Returns the number of TPs tried during network scan */
            NetworkSearch_GetSearchProgressCount(&num_network_search_tp);

             /* if number of TPs scanned during network scan is equal to total TP to be scanned,*/
             /* means Auto scan has checked all the TP for scan */
            if (num_network_search_tp == num_fallback_tps)
            {
                time_out_value = TIMEOUT_FOR_FALLBACK_AUTOSCAN;
                EPGE_DBG(("SendTunerLockNotification: Reduced no signal timer to = %d",time_out_value));
            }

            f_fallback_ts_scan_triggered = FALSE;
        }


        EPGE_DBG(("SendTunerLockNotification: Notification Timer started for time_out_value = %d service_status:%d", time_out_value, service_status_payload->status));
        /* Clear the timer if already set */
        ClearTimer(context_index);
        /*Set the timer to notify after CLIENT_TIMEOUT_FOR_SIGNAL_LOCK_NOTIFICATION*/
        SetTimer(time_out_value, context_index);

        /* As soon as timer started to send a delayed No Signal, send the transient signal loss event */
        if ((TRUE == CLIENT_IsTransientSignalLockStatusEnabled()) &&
            (service_status_payload->status == SS_NO_SIGNAL_LOCK))
        {
            EPGE_DBG(("CLIENT_IsTransientSignalLockStatusEnabled is enabled"));
            if (f_transient_signal_lock_callback != NULL)
            {
                EPGE_DBG(("Invoke transient_signal_lock_callback with tuner_id:%d current_tuning_status:%d context_id:%d ",
                    f_tuner_select_signal, f_tuning_status[context_index].current_tuning_status, context_id));
                f_transient_signal_lock_callback(tuner_id, f_tuning_status[context_index].current_tuning_status);
            }
            else
            {
                EPGE_ERROR_DBG(("transient_signal_lock_callback is NULL"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("Either service_status:%d is not SS_NO_SIGNAL_LOCK or client_cfg TransientSignalLockStatus:%d is disabled", service_status_payload->status, CLIENT_IsTransientSignalLockStatusEnabled()));
        }

    }
}

static STATUS GetDeliveryDescFromFreq(_in_out_ DELIVERY_DESC * delivery_desc,
    _in_ DELIVERY_DESC * delivery_desc_list, _in_ UBYTE num_of_delivery_desc)
{
    UBYTE desc_index = 0;
    STATUS status = ERROR;

    for (desc_index = 0; desc_index < num_of_delivery_desc; desc_index++)
    {
        if(delivery_desc->tag == CABLE_DELIVERY_TAG)
        {
            EPGE_DBG(("Req. Freq[%lu] Freq[%lu] SR[%lu] FEC_In[0x%x] FEC_Out[0x%x] Modulation[%d]",
                delivery_desc->network.cable.frequency,
                delivery_desc_list[desc_index].network.cable.frequency,
                delivery_desc_list[desc_index].network.cable.symbol_rate,
                delivery_desc_list[desc_index].network.cable.FEC_inner,
                delivery_desc_list[desc_index].network.cable.FEC_outer,
                delivery_desc_list[desc_index].network.cable.modulation));

            if (delivery_desc->network.cable.frequency == delivery_desc_list[desc_index].network.cable.frequency)
            {
                memcpy(delivery_desc, &delivery_desc_list[desc_index], sizeof(DELIVERY_DESC));
                status = OK;
                break;
            }
        }
    }

    return status;
}

#ifdef FEATURE_NGBH_SUPPORT
STATUS ENGAPITransportStreamGetDeliveryDescriptorFromXconn(_in_ XCONNECTION xconnection, _out_ DELIVERY_DESC *del_desc)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPITransportStreamGetDeliveryDescriptorFromXconn"));
    if (xconnection != XCONNECTION_INVALID && (del_desc != NULL))
    {
        status = APIGetDeliveryDescByXconnection(del_desc, xconnection);
        EPGE_DBG(("ENGAPITransportStreamGetDeliveryDescriptorFromXconn: status[%d] "
            "delivery Tag[%d]", status, del_desc->tag));
    }


    EPGE_EXIT_DBG(("ENGAPITransportStreamGetDeliveryDescriptorFromXconn"));

    return status;
}
#endif

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
static STATUS NotifyCurrentLockStatusToMP(_in_ USHORT tuner_id, _in_ CONTEXT_ID param_context_id)
{
    MEDIAPLAYER_NOTIFY_PAYLOAD mp_notify_pl = {MEDIAPLAYER_NOTIFY_EVENT_NETWORK_STATUS_CHANGE};
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    STATUS status         = STATUS_CONTINUE;
    BOOLEAN is_valid      = TRUE;
    USHORT context_index = 0;
    BOOLEAN is_primary = FALSE;

    if (OK == ENGAPIContextIsPrimaryContext(param_context_id, &is_primary))
    {
        EPGE_DBG(("NotifyCurrentLockStatusToMP: ENGAPIContextIsPrimaryContext: param_context_id[%d] is_primary[%d] tuner_id[%d]",
                    param_context_id, is_primary, tuner_id));
    }

    if (is_primary)
    {
        session_handle = STREAMSTATE_GetDecoderSessionHandle(context_id);
        GetIndexFromContextID(context_id, &context_index);

        EPGE_DBG(("NotifyCurrentLockStatusToMP: context_id[%d] session_handle[0x%X] context_index[%d] tuner_id[%d]",
                    context_id, session_handle, context_index, tuner_id));

        if (INVALID_PLAYER_SESSION_HANDLE != session_handle)
        {
            EPGE_DBG(("NotifyCurrentLockStatusToMP: tuner_id[%d], tuning_status[%d] session_handle[0x%x]", tuner_id, f_tuning_status[context_index].current_tuning_status, session_handle));

            mp_notify_pl.session_handle = session_handle;
            mp_notify_pl.context_id = context_id;

            switch(f_tuning_status[context_index].current_tuning_status)
            {
            case TUNING_STATUS_NOT_LOCKED:
                mp_notify_pl.event_payload.network_status.connected = FALSE;
                break;

            case TUNING_STATUS_LOCKED:
            case TUNING_STATUS_SERVICE_RUNNING:
                mp_notify_pl.event_payload.network_status.connected = TRUE;
                break;

            /* For usb based streaming */
            case TUNING_STATUS_TUNER_NON_EXISTENT:
                mp_notify_pl.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE;
                mp_notify_pl.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_ERROR;
                mp_notify_pl.event_payload.state_change_data.failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_RESOURCE_UNAVAILABLE;
                break;

            case TUNING_STATUS_TS_ID_MISMATCH:
            case TUNING_STATUS_SERVICE_UNAVAILABLE:
            case TUNING_STATUS_PMT_PID_UNAVAILABLE:
            case TUNING_STATUS_DELIVERY_NOT_FOUNT_IN_NIT:
                mp_notify_pl.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE;
                mp_notify_pl.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_ERROR;
                mp_notify_pl.event_payload.state_change_data.failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_CONTENT_NOT_FOUND;
                break;

            default:
                is_valid = FALSE;
                break;
            }

            if (TRUE == is_valid)
            {
                status = STREAMSTATE_NotifyPlayerEvents((void *)&mp_notify_pl);
                EPGE_DBG(("NotifyCurrentLockStatusToMP: STREAMSTATE_NotifyPlayerEvents() returned status [%d]", status));
            }

            if (OK == status)
            {
                /*Synchronies the time in SMART CARD with the server to receive any EMM's if required.And
                CA Callback trigger happens only if the macro (CLIENT_TIMEOUT_FOR_CA_CALLBACK_TRIGGER) is defined*/
                DoCaCallback(f_tuning_status[context_index].current_tuning_status);
#ifdef FEATURE_UPNP_MEDIARENDERER
                REMOTEAVTACTION_NotifySignalState(f_tuning_status[context_index].current_tuning_status);
#endif /* FEATURE_UPNP_MEDIARENDERER */
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
        VWSS_CCS_SP_NotifySignalState(f_tuning_status[context_index].current_tuning_status);
#endif


                UpdateTuningStatus(context_index);
            }
        }
    }
    return status;
}
#endif

static FRONTEND_TYPE GetCoreFrontendType(_in_ FRONT_END_TYPE engine_front_end_type)
{
    FRONTEND_TYPE core_front_end_type = INVALID_FRONTEND;

    switch (engine_front_end_type)
    {
        case FRONT_END_SATELLITE:
            core_front_end_type = SATELLITE_FRONTEND;
        break;

        case FRONT_END_TERRESTRIAL:
            core_front_end_type = TERRESTRIAL_FRONTEND;
        break;

        case FRONT_END_CABLE:
            core_front_end_type = CABLE_FRONTEND;
        break;

        case FRONT_END_IP:
            core_front_end_type = IP_FRONTEND;
        break;

        default:
            core_front_end_type = INVALID_FRONTEND;
    }

    return core_front_end_type;
}

static void GetCoreTunerMonInfo(_in_ USHORT tuner_id, _in_ FRONTEND_TYPE front_end_type,
   _in_ SIGNAL_MONITOR_PARAM *signal_monitor_param, _out_ TUNING_MONITORING_INFO *tun_mon_info)
{
    tun_mon_info->tuner_info.tuner_no = tuner_id;
    tun_mon_info->tuner_info.tuner_type = front_end_type;

    tun_mon_info->tuning_mon_param_type = (front_end_type == INVALID_FRONTEND) ?
        TUNING_MONITORING_PARAM_TYPE_NONE :
        GetCoreTunerMonType(signal_monitor_param->signal_monitor_type);

    if(signal_monitor_param->signal_monitor_type == SIGNAL_MONITOR_TYPE_LOCATOR)
    {
        if (signal_monitor_param->signal_monitor_param.locator.loc_type == LOCATOR_TYPE_DVB_SERVICE)
        {
            tun_mon_info->tuning_mon_params.service_ref =
                signal_monitor_param->signal_monitor_param.locator.loc.srv_ref;
        }
    }
}

static TUNING_MONITORING_PARAM_TYPE GetCoreTunerMonType(_in_ ULONG engine_tuner_mon_type)
{
    TUNING_MONITORING_PARAM_TYPE core_tuner_mon_type = TUNING_MONITORING_PARAM_TYPE_NONE;

    switch(engine_tuner_mon_type)
    {
        case SIGNAL_MONITOR_TYPE_LOCATOR:
            core_tuner_mon_type = TUNING_MONITORING_PARAM_TYPE_TS_REFERENCE;
            break;

        default:
            core_tuner_mon_type = TUNING_MONITORING_PARAM_TYPE_NONE;
    }

    return core_tuner_mon_type;
}

static void TuningStatusDataInit(void)
{
#ifdef FEATURE_CONTEXT_SUPPORT
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
    USHORT used_no_contexts = 0;
#endif
    STATUS status = OK;
    USHORT list_index = 0;

#ifdef FEATURE_CONTEXT_SUPPORT
    status = ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts);
#endif

    if (OK == status)
    {
        for (list_index = 0; list_index < EPGE_MAX_NUMBER_OF_CONTEXTS; list_index++)
        {
#ifdef FEATURE_CONTEXT_SUPPORT
            f_tuning_status[list_index].context_id = context_id_list[list_index];
#else
            f_tuning_status[list_index].context_id = list_index;
#endif
            f_tuning_status[list_index].timer.delay = 0;
            f_tuning_status[list_index].timer.timer_proc = NULL;
            f_tuning_status[list_index].timer.userdata = NULL;
            f_tuning_status[list_index].notified_tuning_status = TUNING_STATUS_NOT_AVAILABLE;
            f_tuning_status[list_index].last_tuning_status = TUNING_STATUS_NOT_AVAILABLE;
            f_tuning_status[list_index].current_tuning_status = TUNING_STATUS_NOT_AVAILABLE;
        }
    }
    if(OK != status)
    {
        EPGE_DBG(("TuningStatusDataInit: Failed status %d ", status));
    }
}

static STATUS GetIndexFromContextID(_in_ CONTEXT_ID context_id, _out_ USHORT* context_index)
{
    STATUS status = ERROR;

#ifdef FEATURE_CONTEXT_SUPPORT
    if (context_id != CONTEXT_ID_INVALID)
    {
        for (*context_index = 0; *context_index < EPGE_MAX_NUMBER_OF_CONTEXTS; (*context_index)++)
        {
            if (context_id == f_tuning_status[*context_index].context_id)
            {
                status = OK;
                break;
            }
        }
    }
#else
    *context_index = 0;
    status = OK;
#endif
    if(OK != status)
    {
        EPGE_DBG(("GetIndexFromContextID: Failed status %d ", status));
    }
    return status;
}

static STATUS GetIndexForPrimaryContext(_out_ USHORT* context_index)
{
    STATUS status = ERROR;
#ifdef FEATURE_CONTEXT_SUPPORT
    CONTEXT_ID context_id;
#endif

#ifdef FEATURE_CONTEXT_SUPPORT
    ENGAPIContextGetPrimaryContextID(&context_id);
    if (context_id != CONTEXT_ID_INVALID)
    {
        for (*context_index = 0; *context_index < EPGE_MAX_NUMBER_OF_CONTEXTS; (*context_index)++)
        {
            if (context_id == f_tuning_status[*context_index].context_id)
            {
                status = OK;
                break;
            }
        }
    }
#else
    *context_index = 0;
    status = OK;
#endif
    if(OK != status)
    {
        EPGE_DBG(("GetIndexForPrimaryContext: Failed status %d ", status));
    }

    return status;
}

static BOOLEAN IsPrimaryContext(_in_ USHORT context_index)
{
    BOOLEAN is_primary = TRUE;

#ifdef FEATURE_CONTEXT_SUPPORT
    if (f_tuning_status[context_index].context_id != CONTEXT_ID_INVALID)
    {
        ENGAPIContextIsPrimaryContext(f_tuning_status[context_index].context_id, &is_primary);
    }
#endif
    return is_primary;
}

#ifdef FEATURE_DEBUG_DIAGNOSTICS
static void UpdateServiceTuneDiagnosticsInfo(_in_ USHORT context_index)
{
    if ((f_tuning_status[context_index].current_tuning_status != TUNING_STATUS_LOCKED) &&
        (f_tuning_status[context_index].current_tuning_status != TUNING_STATUS_SERVICE_RUNNING))
    {
        SetServiceTuneDiagnosticsInfo(context_index);
    }
    else
    {
        SetTimeSinceLastScnaNcna(context_index);
    }
}

static STATUS GetSCNADiagnostics(_in_out_ ULONG *buffer_size_available,
                _in_out_ ULONG *total_bytes_written, _out_ UBYTE *diaginfo_buffer)
{
    STATUS status = OK;
    UBYTE count = 0;
    ULONG bytes_written = 0;

    for(count = 0; (count < MAX_SCNA_NCNA_CACHE && (f_scna_info[count].is_valid != FALSE)); count++)
    {
        bytes_written = snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)),
                            *buffer_size_available, "\tSCNA(%d) - %s %02d %s %04d %02d:%02d CH:%d %s\r\n",
                            f_scna_info[count].service_status,
                            f_day_names[f_scna_info[count].not_locked_time.tm_wday],
                            f_scna_info[count].not_locked_time.tm_mday,
                            f_month_names[f_scna_info[count].not_locked_time.tm_mon],
                            f_scna_info[count].not_locked_time.tm_year,
                            f_scna_info[count].not_locked_time.tm_hour,
                            f_scna_info[count].not_locked_time.tm_min,
                            f_scna_info[count].service_number,
                            f_scna_info[count].service_name);


        *total_bytes_written += bytes_written;

        if (bytes_written < *buffer_size_available) /* No truncation, enough memory, continue */
        {
            *buffer_size_available -= bytes_written;

            if ((f_scna_info[count].locked_time.tm_mday == 0) &&
                (f_scna_info[count].locked_time.tm_year == 0) &&
                (f_scna_info[count].locked_time.tm_hour == 0) &&
                (f_scna_info[count].locked_time.tm_min == 0))
            {
                bytes_written = snprintf((char *)(diaginfo_buffer + *total_bytes_written),
                                    *buffer_size_available, "\tSignal lock time since last SCNA - NOT LOCKED\r\n");
            }
            else
            {
                bytes_written = snprintf((char *)(diaginfo_buffer + *total_bytes_written),
                                    *buffer_size_available, "\tSignal lock time since last SCNA - %s %02d %s %04d %02d:%02d\r\n",
                                    f_day_names[f_scna_info[count].locked_time.tm_wday],
                                    f_scna_info[count].locked_time.tm_mday,
                                    f_month_names[f_scna_info[count].locked_time.tm_mon],
                                    f_scna_info[count].locked_time.tm_year,
                                    f_scna_info[count].locked_time.tm_hour,
                                    f_scna_info[count].locked_time.tm_min);
            }
            *total_bytes_written += bytes_written;
        }

        if (bytes_written >= *buffer_size_available)
        {
            status = ERROR;
            break;
        }
        else
        {
            *buffer_size_available -= bytes_written;
        }
    }

    return status;
}

static STATUS GetNCNADiagnostics(_in_out_ ULONG *buffer_size_available,
                _in_out_ ULONG *total_bytes_written, _out_ UBYTE *diaginfo_buffer)
{
    STATUS status = OK;
    UBYTE count = 0;
    ULONG bytes_written = 0;

    for(count = 0; (count < MAX_SCNA_NCNA_CACHE && (f_ncna_info[count].is_valid != FALSE)); count++)
    {
        bytes_written = snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)),
                            *buffer_size_available, "\tNCNA(%d) - %s %02d %s %04d %02d:%02d CH:%d %s\r\n",
                            f_ncna_info[count].service_status,
                            f_day_names[f_ncna_info[count].not_locked_time.tm_wday],
                            f_ncna_info[count].not_locked_time.tm_mday,
                            f_month_names[f_ncna_info[count].not_locked_time.tm_mon],
                            f_ncna_info[count].not_locked_time.tm_year,
                            f_ncna_info[count].not_locked_time.tm_hour,
                            f_ncna_info[count].not_locked_time.tm_min,
                            f_ncna_info[count].service_number,
                            f_ncna_info[count].service_name);



        *total_bytes_written += bytes_written;

        if (bytes_written < *buffer_size_available) /* No truncation, enough memory, continue */
        {
            *buffer_size_available -= bytes_written;

            if ((f_ncna_info[count].locked_time.tm_mday == 0) &&
                (f_ncna_info[count].locked_time.tm_year == 0) &&
                (f_ncna_info[count].locked_time.tm_hour == 0) &&
                (f_ncna_info[count].locked_time.tm_min == 0))
            {
                bytes_written = snprintf((char *)(diaginfo_buffer + *total_bytes_written),
                                    *buffer_size_available, "\tSignal lock time since last NCNA - NOT LOCKED\r\n");
            }
            else
            {
                bytes_written = snprintf((char *)(diaginfo_buffer + *total_bytes_written),
                                    *buffer_size_available, "\tSignal lock time since last NCNA - %s %02d %s %04d %02d:%02d\r\n",
                                    f_day_names[f_ncna_info[count].locked_time.tm_wday],
                                    f_ncna_info[count].locked_time.tm_mday,
                                    f_month_names[f_ncna_info[count].locked_time.tm_mon],
                                    f_ncna_info[count].locked_time.tm_year,
                                    f_ncna_info[count].locked_time.tm_hour,
                                    f_ncna_info[count].locked_time.tm_min);
            }
            *total_bytes_written += bytes_written;
        }

        if (bytes_written >= *buffer_size_available)
        {
            status = ERROR;
            break;
        }
        else
        {
            *buffer_size_available -= bytes_written;
        }
    }

    return status;
}

static void SetServiceTuneDiagnosticsInfo(_in_ USHORT context_index)
{
    LOCATOR     locator = {0};
    EPG_SERVICE_INFO epg_serv_info = {{0}};

    if (OK == ENGAPITransportStreamGetCurrentServiceLocator(&locator))
    {
        if (OK == ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&locator,&epg_serv_info))
        {
            if ((epg_serv_info.hybrid_serv_info.delivery_type == SERVICE_DELIVERY_TYPE_IP) ||
                (epg_serv_info.hybrid_serv_info.delivery_type == SERVICE_DELIVERY_TYPE_IP_EX))
            {
                SetServiceTuneInfo(epg_serv_info.pseudo_ch, &locator, context_index,
                    f_ncna_info, &f_ncna_index);

                f_ncna_count++;
            }
            else
            {
                SetServiceTuneInfo(epg_serv_info.pseudo_ch, &locator, context_index,
                    f_scna_info, &f_scna_index);

                f_scna_count++;
            }
        }
    }

    f_scna_ncna_count = f_scna_count + f_ncna_count;
}

static void SetServiceTuneInfo(_in_ USHORT service_num, _in_ LOCATOR *locator,
    _in_ USHORT context_index, _in_out_ SERVICE_TUNE_INFO *info, _in_out_ UBYTE *indx)
{
    USHORT size = MAX_SERVICE_NAME_LEN;
    UBYTE count = 0;
    BOOLEAN info_available = FALSE;

    if ((locator != NULL) && (info != NULL) && (indx != NULL))
    {
        for (count = 0; count < MAX_SCNA_NCNA_CACHE ; count++)
        {
            if (service_num == info[count].service_number)
            {
                info_available = TRUE;
                break;
            }
        }

        if ((info_available == TRUE) && (info[count].tune_status == LOCKED))
        {
            UpdateTime(&info[count].not_locked_time);

            info[count].service_status = f_tuning_status[context_index].current_tuning_status;
            memset(&info[count].locked_time, 0, sizeof(ANSI_TIME));
            info[count].tune_status = NOT_LOCKED;
        }
        else if (info_available == FALSE)
        {

            info[*indx].service_number = service_num;
            ENGAPIDvbSimGetServiceName(locator, info[(*indx)].service_name, &size);

            if (CheckForPrefix(info[*indx].service_name[0]))
            {
                /* As the first byte of the service name string contains the prefix need
                to skip this as it caused a junk character to be displayed on the screen */
                memmove(info[*indx].service_name,
                    &info[*indx].service_name[1], MAX_DVB_TITLE);
            }

            UpdateTime(&info[*indx].not_locked_time);
            /* The service tune debug info will be cached for MAX_SCNA_NCNA_CACHE
            entries. Once the max entry is reached, the info for the next service
            is cached from the 1st index again. Hence in this case if the
            locked_time field is not memset to 0, it will show the locked time
            for some other service, whereas actually it should show NOT LOCKED.
            Hence doing a memset here explicitly.*/
            memset(&info[*indx].locked_time, 0, sizeof(ANSI_TIME));

            info[*indx].service_status = f_tuning_status[context_index].current_tuning_status;
            info[*indx].is_valid = TRUE;

            *indx = (*indx + 1)%10;
        }
    }
}

static BOOLEAN CheckForPrefix(_in_ UBYTE first_byte)
{
    BOOLEAN prefix_present = FALSE;

    if ((first_byte == DVB_CYRILLIC_PRE) || (first_byte == DVB_ARABIC_PRE) ||
        (first_byte == DVB_GREEK_PRE) || (first_byte == DVB_HEBREW_PRE) ||
        (first_byte == DVB_LATIN5_PRE) || (first_byte == DVB_LATIN6_PRE) ||
        (first_byte == DVB_THAI_PRE) || (first_byte == DVB_INDIAN_PRE) ||
        (first_byte == DVB_LATIN7_PRE) || (first_byte == DVB_CELTIC_PRE) ||
        (first_byte == DVB_LATIN9_PRE) || (first_byte == DVB_8859_EXT_PRE) ||
        (first_byte == DVB_UNICODE_PRE) || (first_byte == DVB_KOREAN_PRE) ||
        (first_byte == DVB_GB2312_PRE) || (first_byte == DVB_BIG5_TRADITIONAL_CHINESE_PRE) ||
        (first_byte == DVB_UTF8_PRE))
    {
        prefix_present = TRUE;
    }

    return prefix_present;
}

static void UpdateTime(_out_ ANSI_TIME *updated_time)
{
    NDS_TIME nds_time = {0};

    if (updated_time != NULL)
    {
        if (OK != APIGetLocalNdsCurrentTime(&nds_time))
        {
            /* TDT/TOT not acquired, hence update defualt time */
            nds_time.mjd = DEFAULT_DAY_COUNT;
            nds_time.mutc = DEFAULT_SECOND_COUNT;
        }

        APIConvertNdsTimeToAnsiTime(&nds_time, updated_time);
        updated_time->tm_year += 1900;
    }
}

static void SetTimeSinceLastScnaNcna(_in_ USHORT context_index)
{
    LOCATOR     locator = {0};
    EPG_SERVICE_INFO epg_serv_info = {{0}};

    /* Only primary context supported as of now, context_index can be used in future
       when we need to hanlde for secondary context too. i.e., PIP */
    context_index = context_index; /* warning removal */

    if (OK == ENGAPITransportStreamGetCurrentServiceLocator(&locator))
    {
        if (OK == ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&locator,&epg_serv_info))
        {
            if ((epg_serv_info.hybrid_serv_info.delivery_type == SERVICE_DELIVERY_TYPE_IP) ||
                (epg_serv_info.hybrid_serv_info.delivery_type == SERVICE_DELIVERY_TYPE_IP_EX))
            {
                SetLockTime(epg_serv_info.pseudo_ch, f_ncna_info);
            }
            else
            {
                SetLockTime(epg_serv_info.pseudo_ch, f_scna_info);
            }
        }
    }
}

static void SetLockTime(_in_ USHORT service_number, _in_out_ SERVICE_TUNE_INFO *info)
{
    UBYTE count = 0;
    BOOLEAN info_available = FALSE;

    for (count = 0; count < MAX_SCNA_NCNA_CACHE; count++)
    {
        if (service_number == info[count].service_number)
        {
            info_available = TRUE;
            break;
        }
    }

    if ((info_available == TRUE) && (info[count].tune_status != LOCKED))
    {
        UpdateTime(&info[count].locked_time);

        info[count].tune_status = LOCKED;
    }
}
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

#ifdef FEATURE_SWM_SUPPORT
static void HandleSwmDetectionStatus(_in_ void *swm_payload)
{
    PL_FTM_DETECTION_STATUS *payload = (PL_FTM_DETECTION_STATUS *)swm_payload;

    SWM_DETECTION_STATUS detection_status = SWM_NOT_DETECTED;

    if (NULL == payload)
        return;

    /* If FTM payload->ftm_detected is FTM_DETECTED
     * then consider it has SWM_DETECTED. Else for all other cases it should be
     * SWM_NOT_DETECTED
     */
    if (FTM_DETECTED == payload->ftm_detected)
    {
        detection_status = SWM_DETECTED;
    }
    EPGE_DBG(("HandleSwmDetectionStatus: detection_status = %u",detection_status));
    /* If EPG has registered callback notify */
    if (NULL != f_swm_status_callback)
    {
        f_swm_status_callback(SWM_DEVICE, 0xFFFF, detection_status,
            FTM_TUNER_STATE_NOT_USED);
    }
}

static void HandleTunerRegistrationStatus(_in_ void *status_payload)
{
    static BOOLEAN is_swm_inital_status_notified = FALSE;
    PL_FTM_TUNER_STATUS *payload = (PL_FTM_TUNER_STATUS *)status_payload;
    BOOLEAN is_setup_done = FALSE;
    STATUS status = ERROR;

    if (NULL == payload)
        return;

    EPGE_DBG(("HandleTunerRegistrationStatus: tuner_id = %u, tuner_status = %u, channel_frequency = %u",
        payload->tuner_id, payload->tuner_status, payload->channel_frequency));

    status = STORAGE_IsBoxSetupDone(&is_setup_done);

    if ((is_setup_done == TRUE) && (is_swm_inital_status_notified == FALSE))
    {
        TuneToTs();
        is_swm_inital_status_notified = TRUE;
    }

    /* If EPG has register callback notify */
    if (f_swm_status_callback != NULL)
    {
        f_swm_status_callback(TUNER_DEVICE, payload->tuner_id,
            payload->tuner_status, payload->channel_frequency);
    }
}
#endif /* FEATURE_SWM_SUPPORT */

#ifdef FEATURE_SWM_SUPPORT
static UBYTE GetLnbMode(void)
{
    UBYTE lnb_mode = DEVICE_NONE;
    STATUS status = ERROR;

    status = ENGAPIStorageGetLNBMode(&lnb_mode);
    EPGE_DBG(("GetLnbMode: status = %d",status));

    return lnb_mode;
}
#endif

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
static void EnableBouquetId (void)
{
    NVRAM_GENERAL_SETTINGS  nvramData = {0};
    USHORT bouquet_id                 = 0;
    STATUS status                     = ERROR;

    status = STORAGE_GetGeneralSettings(&nvramData);
    bouquet_id = nvramData.bouquet_id;

    status = VIDEOGUARD_EnableBouquetID( bouquet_id );

    EPGE_DBG(("EnableBouquetId:VIDEOGUARD_EnableBouquetID status = %d", status));
}
#endif

