/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : IRIS-MPL-DATA
*  File Name           : iris-data-impl-serv-mgr-sharedscdxcon.c
*  Author              :
*  Originated          :
*  Description         :
*
******************************************************************************/

/* standard C library and POSIX includes */
#include <sys/time.h>       /* For 'struct timezone' used in ucos.h */

/* General includes for Evo middleware*/
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "hdievent.h"
#include "hdishim_demux.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes*/
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "apicontext.h"
#include "context.h"
#include "intevent.h"
#include "dvb.h"
#include "apisienq.h"
#include "sienq.h"
#include "svmcmpnt.h"
#include "svmxconn.h"
#include "demuxelementaryfilter.h"
#include "systemconfig.h"
#include "svm_xcon_resmon.h"

#include "iris-impl-common.h"
#include "iris-impl-util-log.h"
#include "iris-impl-util-time-utils.h"
#include "iris-mpl-data-serv-api.h"
#include "iris-mpl-data-serv-disc.h"
#include "iris-mpl-data-internal.h"
#include "iris-data-impl-serv-mgr.h"
#include "iris-data-impl-pes-collector.h"
#include "iris-data-impl.h"
#include "iris-mpl-infra-probe-impl.h"


/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

#define MAX_PES_STREAM_INFO             (10U)
#define MAX_OPPORTUNITIES               (10ul)
#define MAX_THREAD_NAME_LENGTH          (24U)

#define SCD_XCON_MGR_THREAD             "SCD_XCON_MGR"

#define SCD_RECENT_FAIL_LIST_SIZE       (20u)

#define PMT_TABLE_ID                    (0x02)

/*
 * \brief INVALID values for ONID, TSID, ServiceID
 */
#define SCD_XCON_MGR_ONID_INVALID           (0xFFFF)
#define SCD_XCON_MGR_TSID_INVALID           (0xFFFF)
#define SCD_XCON_MGR_SVCID_INVALID          (0xFFFF)

typedef enum _E_SCD_XCON_MGR_FSM_STATE {
    E_SCD_XCON_MGR_FSM_STATE_DISABLED,
    E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES,
    E_SCD_XCON_MGR_FSM_STATE_CONFIGURING,
    E_SCD_XCON_MGR_FSM_STATE_STARTING,
    E_SCD_XCON_MGR_FSM_STATE_RUNNING,
    E_SCD_XCON_MGR_FSM_STATE_WAIT_FOR_RUN,  /* Will be moving this state only in case of xcon stopped during running state */
    E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RELEASE_ACK,
    E_SCD_XCON_MGR_FSM_STATE_STOPPING,
    E_SCD_XCON_MGR_FSM_STATE_FREEING,
} E_SCD_XCON_MGR_FSM_STATE;

typedef struct _SCD_XCON_MGR_CONTEXT {
    IRIS_MPL_TAG mpl_service_tag;    /* TAG uniquely identifying the XCONN */

    bool is_enabled;                         /* Is SCD_XCON_MGR enabled */
    E_SCD_XCON_MGR_FSM_STATE state;          /* SCD_XCON_MGR state */

    bool is_serv_start_notified;

    E_SCD_PROBE_STATE last_probe_state;

    SVM_XCON_RESMON_HANDLE resmon_handle;
    XCONNECTION xconnection;
    HANDLE pmt_handle;
    /* DVB triplet (ONID, TSID, SID) for currently selected SCD service */
    uint16_t tsid;
    uint16_t onid;
    uint16_t service_id;

    XCONNECTION shared_xcon;
    XCONNTYPE shared_xcon_type;

    /* When set, current available opportunities/services will be rechecked when
       current SCD XCON is disconnected */
    bool recheck_opportun_on_free;

    bool is_retry_timer_set;
    ULONG retry_timer_id;   /* for retrying after backoff in case of service failure */

    bool is_xcon_timeout_timer_set;
    ULONG xcon_timer_id;    /* timeout for configure/run steps of SCD XCON */
} SCD_XCON_MGR_CONTEXT;

typedef struct _FAILED_SCD_SERVICE {
    uint16_t    tsid;
    uint16_t    onid;
    uint16_t    svcid;
    uint32_t    failure_time;
} FAILED_SCD_SERVICE;

/* SCD-XCON-MGR config data grouped together for readability */
typedef struct _MODULE_CONFIG {
    bool        enable_nullcons_scd;
    bool        enable_record_scd;
    uint32_t    scd_svc_fail_retry_delay;
    uint32_t    scd_recent_fail_threshold;
    uint32_t    scd_xcon_timeout;

    bool use_serv_info_from_cfg;
    uint32_t scd_original_network_id;
    uint32_t scd_transport_stream_id;
    uint32_t scd_service_id;
    uint32_t scd_default_tspid;
    uint32_t scd_boot_idle_time_ms;
} MODULE_CONFIG;

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static MODULE_CONFIG f_cfg;

static SCD_XCON_MGR_CONTEXT f_scd_xcon_mgr;

static bool f_is_initialized = FALSE;

/* list of recently failed SCD services to help select alternate services
   on further tries or backoff before retry */
static FAILED_SCD_SERVICE f_failed_services[SCD_RECENT_FAIL_LIST_SIZE];

static ULONG f_scd_boot_idle_alarm = 0;
static bool  f_scd_bootup_timer_set = FALSE;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static IRIS_IMPL_STATUS IRIS_IMPL_SCD_XCON_Init(void);
static IRIS_IMPL_STATUS IRIS_IMPL_SCD_XCON_Term(void);

static IRIS_IMPL_STATUS ScdXconMgr_AddMonitor(void);

#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
static char* ScdXconMgr_FsmStateToString(E_SCD_XCON_MGR_FSM_STATE fsm_state);
static char* ScdXconMgr_EventToString(E_SCD_XCON_MGR_EVENT event);
#endif

static void ScdXconMgr_FsmSetState(SCD_XCON_MGR_CONTEXT *p_scd_context,
                                   E_SCD_XCON_MGR_FSM_STATE new_state);

static void ScdXconMgr_StartXcon(SCD_XCON_MGR_CONTEXT *p_scd_context,
                                 MW_EVENT_REF scd_service_ref,
                                 XCONNECTION shared_with_xcon,
                                 XCONNTYPE shared_xcon_type);

static void ScdXconMgr_FreeScdXcon(SCD_XCON_MGR_CONTEXT *p_scd_context,
                                   const char* p_stop_reason_str);

static IRIS_IMPL_STATUS ScdXconMgr_ReadConfig(void);

static void ScdXconMgr_FsmHandler(SCD_XCON_MGR_EVENT_PAYLOAD *p_event);

static void ScdXconMgr_ResmonEventListenerCb(SVM_XCON_RESMON_HANDLE resmon_handle,
                                             SVM_XCON_RESMON_EVENT *p_event);

static void ScdXconMgr_XconOpportunitiesUpdatedHandler(SVM_XCON_RESMON_HANDLE resmon_handle,
                                                       SVM_XCON_RESMON_EVENT *p_resmon_event);

static void ScdXconMgr_XconReleaseRequestHandler(SVM_XCON_RESMON_HANDLE resmon_handle,
                                                 SVM_XCON_RESMON_EVENT *p_resmon_event);

static IRIS_IMPL_STATUS ScdXconMgr_FindSCDServiceHdlr(uint16_t original_network_id,
                                                    uint16_t transport_stream_id,
                                                    uint16_t max_service_count,
                                                    uint16_t *p_scd_svc_ids_list,
                                                    uint16_t *p_actual_service_count);

static void ScdXconMgr_XconConnectedEventHandler(XCONNECTION xconnection,
                                                 XCONN_CONNECT_RESULT connect_result);

static void ScdXconMgr_XconRunningEventHandler(XCONNECTION xconnection,
                                               XCONN_RUN_RESULT run_result);

static void ScdXconMgr_XconStoppedEventHandler(XCONNECTION xconnection,
                                               XCONN_STOP_RESULT stop_result);

static void ScdXconMgr_XconDisconnectedEventHandler(XCONNECTION xconnection,
                                                    XCONN_DISCONNECT_RESULT disconnect_result);

static void ScdXconMgr_OpportunitiesUpdatedHandler(SCD_XCON_MGR_CONTEXT *p_this);
static bool ScdXconMgr_CanOpportunityBeUsed(XCONNTYPE opportunity_xcon_type);
static uint32_t ScdXconMgr_GetPriorityOfOpportunity(XCONNTYPE opportunity_xcon_type);

static void ScdXconMgr_ProcessServicePmtCb(HANDLE service_pmt_handle);
static void ScdXconMgr_PmtUpdateHandler(HANDLE pmt_handle);

static void ScdXconMgr_NotifyServiceTuned(SCD_XCON_MGR_CONTEXT *p_this);
static void ScdXconMgr_NotifyServiceInfoUpdate(SCD_XCON_MGR_CONTEXT *p_this);
static void ScdXconMgr_NotifyServiceStopped(SCD_XCON_MGR_CONTEXT *p_this,
                                            const char* p_stop_reason_str);
static void ScdXconMgr_FillScdServInfo(SCD_XCON_MGR_CONTEXT *p_this,
                                       SCD_DATA_STREAM_INFO* p_scd_service_info);
IRIS_IMPL_STATUS ScdXconMgr_GetPmtStreamList(
                                        SCD_XCON_MGR_CONTEXT *p_this,
                                        SCD_DATA_STREAM_ES_INFO *p_scd_es_list,
                                        uint16_t* p_num_pmt_streams);
static void ScdXconMgr_NotifyProbeState(SCD_XCON_MGR_CONTEXT *p_this,
                                        E_SCD_PROBE_STATE probe_state);

static void ScdXconMgr_EnableHandler(void);
static void ScdXconMgr_DisableHandler(void);
static void ScdXconMgr_ServiceFailedHandler(IRIS_MPL_TAG mpl_service_tag);

static void IrisImplScdXcon_NitUpdateListenerCb(void);
static void IrisImplScdXcon_NitUpdateHandler(void);
static bool IrisImplScdXcon_IsScdServicePresentInNIT(uint16_t onid, uint16_t tsid,
                                                    uint16_t service_id);

static void ScdXconMgr_SetRetryTimer(SCD_XCON_MGR_CONTEXT *p_this);
static void ScdXconMgr_RetryTimerCb(ULONG timer_id, TAG user_data);
static void ScdXconMgr_RetryTimeoutHandler(ULONG timer_id, TAG user_data);
static void ScdXconMgr_CancelRetryTimer(SCD_XCON_MGR_CONTEXT *p_this);
static void ScdXconMgr_AddToFailedSvc(uint16_t onid, uint16_t tsid, uint16_t svcid);
static void ScdXconMgr_RemFromFailedSvc(uint16_t onid, uint16_t tsid, uint16_t svcid);
static bool ScdXconMgr_IsSvcLastTryFail(uint16_t onid, uint16_t tsid, uint16_t svcid,
                                        ULONG *p_svc_last_fail_time);

static void ScdXconMgr_SetXconTimer(SCD_XCON_MGR_CONTEXT *p_this);
static void ScdXconMgr_XconTimeoutCb(ULONG timer_id, TAG user_data);
static void ScdXconMgr_XconTimeoutHandler(ULONG timer_id, TAG user_data);
static void ScdXconMgr_CancelXconTimer(SCD_XCON_MGR_CONTEXT *p_this);

static E_IRIS_MPL_PROBE_XCON_TYPE IrisDataImpl_CoreXconTypeToProbeXconType(
                                                    XCONNTYPE core_xcon_type);

static STATUS ScdXconMgr_ConnectionNotifyConnected(XCONNECTION          connection,
                                                   XCONN_CONNECT_RESULT reason);

static STATUS ScdXconMgr_ConnectionNotifyRunning(XCONNECTION      connection,
                                                 XCONN_RUN_RESULT reason);

static STATUS ScdXconMgr_ConnectionNotifyStopped(XCONNECTION       connection,
                                                 XCONN_STOP_RESULT reason);

static STATUS ScdXconMgr_ConnectionNotifyDisconnected(XCONNECTION             connection,
                                                      XCONN_DISCONNECT_RESULT reason);

static void ScdXconMgr_BootupScdDelayTimeoutCb (ULONG timer_id, TAG user_data);

static const CLIENT_HANDLER_LIST Client_DAI_SCD =
{
    ScdXconMgr_ConnectionNotifyConnected,
    ScdXconMgr_ConnectionNotifyRunning,
    ScdXconMgr_ConnectionNotifyStopped,
    ScdXconMgr_ConnectionNotifyDisconnected,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,                               /* xconn_notify_decoding_ca_status */
    NULL                                /* xconn_notify_service_change */
};


/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*============================================================================*/
IRIS_IMPL_STATUS Iris_Mpl_DataRunLevelHandler(IRIS_PES_THREAD_EVENT_PAYLOAD *payload)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    switch (payload->event_type)
    {
        case E_IRIS_MPL_DATA_EVENT_TYPE_RUN_LEVEL_INITIALIZE:
        {
            status = IRIS_IMPL_SCD_XCON_Init();
        }
        break;
        case E_IRIS_MPL_DATA_EVENT_TYPE_RUN_LEVEL_TERMINATE:
        {
            status = IRIS_IMPL_SCD_XCON_Term();
        }
        break;
        default:
        IRIS_LOG_INFO(("Not Handled:%d",payload->event_type));
        break;
    }

    return status;
}

/*============================================================================*/
static IRIS_IMPL_STATUS IRIS_IMPL_SCD_XCON_Init(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_IMPL_SCD_XCON_Init");

    if (FALSE == f_is_initialized)
    {
        uint16_t idx = 0u;

        for (idx = 0u; idx < SCD_RECENT_FAIL_LIST_SIZE; idx++)
        {
            f_failed_services[idx].onid = SCD_XCON_MGR_ONID_INVALID;
            f_failed_services[idx].tsid = SCD_XCON_MGR_TSID_INVALID;
            f_failed_services[idx].svcid = SCD_XCON_MGR_SVCID_INVALID;
            f_failed_services[idx].failure_time = 0u;
        }

        f_scd_xcon_mgr.is_enabled = FALSE;
        f_scd_xcon_mgr.state = E_SCD_XCON_MGR_FSM_STATE_DISABLED;
        f_scd_xcon_mgr.resmon_handle = SVM_XCON_RESMON_HANDLE_INVALID;
        f_scd_xcon_mgr.xconnection = XCONNECTION_INVALID;
        f_scd_xcon_mgr.onid = SCD_XCON_MGR_ONID_INVALID;
        f_scd_xcon_mgr.tsid = SCD_XCON_MGR_TSID_INVALID;
        f_scd_xcon_mgr.service_id = SCD_XCON_MGR_SVCID_INVALID;

        if (IRIS_IMPL_STATUS_OK != (status = ScdXconMgr_ReadConfig()))
        {
            IRIS_LOG_ERROR(("ScdXconMgr_ReadConfig failed with 0x%08X", status));
        }
        else
        {
            IRIS_LOG_INFO(("IRIS_IMPL_SCD_XCON_Init Success"));
            f_is_initialized = TRUE;
        }
    }

    return status;
}

/*============================================================================*/
static IRIS_IMPL_STATUS IRIS_IMPL_SCD_XCON_Term(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_IMPL_SCD_XCON_Term");

    if (f_is_initialized)
    {
        f_scd_xcon_mgr.is_enabled = FALSE;
        f_scd_xcon_mgr.state = E_SCD_XCON_MGR_FSM_STATE_DISABLED;
        f_scd_xcon_mgr.resmon_handle = SVM_XCON_RESMON_HANDLE_INVALID;
        f_scd_xcon_mgr.xconnection = XCONNECTION_INVALID;
        f_scd_xcon_mgr.onid = SCD_XCON_MGR_ONID_INVALID;
        f_scd_xcon_mgr.tsid = SCD_XCON_MGR_TSID_INVALID;
        f_scd_xcon_mgr.service_id = SCD_XCON_MGR_SVCID_INVALID;
        f_scd_xcon_mgr.last_probe_state = E_SCD_PROBE_STATE_UNDEF;

        f_is_initialized = FALSE;
    }

    return status;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_DATA_IMPL_SERV_MGR_Enable(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;
    STATUS call_stat = NOT_OK;

    /* SCD start delay not required case */
    if (0 == f_cfg.scd_boot_idle_time_ms)
    {
        /* sent message to handle in thread */
        payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_SCD_XCON;
        payload.u.scd_xcon_mgr.event_type = E_SCD_XCON_MGR_EVENT_ENABLE_CONTEXT;
        impl_stat = IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
                                            &payload, sizeof(payload));
        if (!IRIS_SYSTEM_STATUS_IS_OK(impl_stat))
        {
            IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEvent() failed with 0x%08X", impl_stat));
            ret_stat = IRIS_IMPL_STATUS_FAILED;
        }
    }
    /* delayed SCD start after bootup */
    else
    {
        call_stat = APISetTimerCallback (f_cfg.scd_boot_idle_time_ms,
                                         NULL,
                                         ScdXconMgr_BootupScdDelayTimeoutCb,
                                         &f_scd_boot_idle_alarm);
        if (OK != call_stat)
        {
            IRIS_LOG_FATAL(("APISetTimerCallback() Failed. SCD will not start"));
        }
        else
        {
            IRIS_LOG_MIL(("Set Alaram for SCD to start %d", f_cfg.scd_boot_idle_time_ms));
            f_scd_bootup_timer_set = TRUE;
        }
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_DATA_IMPL_SERV_MGR_HandleServiceError(
                                            IRIS_MPL_TAG mpl_service_tag)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;

    /* sent message to handle in thread */
    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_SCD_XCON;
    payload.u.scd_xcon_mgr.event_type = E_SCD_XCON_MGR_EVENT_SERVICE_FAILED;
    payload.u.scd_xcon_mgr.data.mpl_tag_payload.mpl_service_tag = mpl_service_tag;
    impl_stat = IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
                                        &payload, sizeof(payload));
    if (!IRIS_SYSTEM_STATUS_IS_OK(impl_stat))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEvent() failed with 0x%08X", impl_stat));
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_DATA_IMPL_SERV_MGR_Disable(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;
    STATUS call_stat = NOT_OK;

    if (TRUE == f_scd_bootup_timer_set)
    {
        call_stat = APIClearTimerCallback(f_scd_boot_idle_alarm);
        if (OK != call_stat)
        {
            IRIS_LOG_FATAL(("APIClearTimerCallback() FAILED"));
        }

        f_scd_bootup_timer_set = FALSE;
    }

    /* sent message to handle in thread */
    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_SCD_XCON;
    payload.u.scd_xcon_mgr.event_type = E_SCD_XCON_MGR_EVENT_DISABLE_CONTEXT;
    impl_stat = IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
                                        &payload, sizeof(payload));
    if (!IRIS_SYSTEM_STATUS_IS_OK(impl_stat))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEvent() failed with 0x%08X", impl_stat));
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    return ret_stat;
}

/*============================================================================*/
void Iris_Mpl_DataSCDHandler(IRIS_PES_THREAD_EVENT_PAYLOAD *payload,
                             int32_t *p_poll_timeout)
{
    ScdXconMgr_FsmHandler(&payload->u.scd_xcon_mgr);
}

/*============================================================================*/
IRIS_MPL_STATUS IRIS_DATA_IMPL_GetTunedServiceProbeInfo(
                                IRIS_MPL_PROBE_DATA_SERV_INFO* p_data_serv_info)
{
    IRIS_MPL_STATUS ret_stat = IRIS_MPL_STATUS_OK;

    if (f_scd_xcon_mgr.xconnection == XCONNECTION_INVALID)
    {
        IRIS_LOG_WARN(("IRIS Data Service SCD XCON not active !!"));
    }

    p_data_serv_info->mpl_service_tag = (IRIS_MPL_TAG) f_scd_xcon_mgr.xconnection;

    p_data_serv_info->service_ref.original_network_id = f_scd_xcon_mgr.onid;
    p_data_serv_info->service_ref.transport_stream_id = f_scd_xcon_mgr.tsid;
    p_data_serv_info->service_ref.service_id = f_scd_xcon_mgr.service_id;

    p_data_serv_info->shared_xcon_tag = (IRIS_MPL_TAG) f_scd_xcon_mgr.shared_xcon;
    p_data_serv_info->shared_xcon_type = IrisDataImpl_CoreXconTypeToProbeXconType(
                                                f_scd_xcon_mgr.shared_xcon_type);

    return ret_stat;
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS ScdXconMgr_AddMonitor(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    SVM_XCON_RESMON_MONITOR_PARAMS monitor_params;
    STATUS ret_stat = 0;

    IRIS_LOG_FN_ENTRY("ScdXconMgr_AddMonitor");

    monitor_params.xcon_type = XCONNTYPE_LDAI_SCD;
    monitor_params.service_ref.original_network_id = SVM_XCON_RESMON_ONID_ANY;
    monitor_params.service_ref.transport_stream_id = SVM_XCON_RESMON_TSID_ANY;
    monitor_params.service_ref.service_id          = SVM_XCON_RESMON_SVCID_ANY;
    monitor_params.strategy = SVM_XCON_RESMON_ALLOC_STRATEGY_SHARED;

    ret_stat = SVM_XCON_RESMON_AddMonitor(&monitor_params,
                                         ScdXconMgr_ResmonEventListenerCb,
                                         &f_scd_xcon_mgr.resmon_handle);
    if (OK != ret_stat)
    {
        IRIS_LOG_ERROR(("SVM_XCON_RESMON_AddMonitor() failed"));
        status = IRIS_IMPL_STATUS_FAILED;
    }

    f_scd_xcon_mgr.recheck_opportun_on_free = FALSE;
    return status;
}

/*---------------------------------------------------------------------------*/
static void IrisImplScdXcon_NitUpdateListenerCb(void)
{
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;

    IRIS_LOG_MIL(("NIT Update, Posting to thread"));

    /* sent message to handle in thread */
    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_SCD_XCON;
    payload.u.scd_xcon_mgr.event_type = E_SCD_XCON_MGR_EVENT_NIT_UPDATED;
    impl_stat = IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
                                        &payload, sizeof(payload));
    if (!IRIS_SYSTEM_STATUS_IS_OK(impl_stat))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEvent() failed with 0x%08X", impl_stat));
    }
}

#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
/*---------------------------------------------------------------------------*/
static char* ScdXconMgr_FsmStateToString(E_SCD_XCON_MGR_FSM_STATE fsm_state)
{
    switch (fsm_state)
    {
        case E_SCD_XCON_MGR_FSM_STATE_DISABLED:
            return "DISABLED";
        case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES:
            return "WAITING_FOR_RESOURCES";
        case E_SCD_XCON_MGR_FSM_STATE_CONFIGURING:
            return "CONFIGURING";
        case E_SCD_XCON_MGR_FSM_STATE_STARTING:
            return "STARTING";
        case E_SCD_XCON_MGR_FSM_STATE_RUNNING:
            return "RUNNING";
        case E_SCD_XCON_MGR_FSM_STATE_WAIT_FOR_RUN:
            return "WAIT_FOR_RUN";
        case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RELEASE_ACK:
            return "WAITING_FOR_RELEASE_ACK";
        case E_SCD_XCON_MGR_FSM_STATE_STOPPING:
            return "STOPPING";
        case E_SCD_XCON_MGR_FSM_STATE_FREEING:
            return "FREEING";
    }

    return "UNKNOWN";
}

/*---------------------------------------------------------------------------*/
static char* ScdXconMgr_EventToString(E_SCD_XCON_MGR_EVENT event)
{
    switch (event)
    {
        case E_SCD_XCON_MGR_EVENT_INVALID:
            return "INVALID";
        case E_SCD_XCON_MGR_EVENT_RESMON_OPPORTUNITIES_UPDATED:
            return "OPPORTUNITIES_UPDATED";
        case E_SCD_XCON_MGR_EVENT_RESMON_RELEASE_REQUEST:
            return "RELEASE_REQUEST";
        case E_SCD_XCON_MGR_EVENT_RETRY_TIMEOUT:
            return "RETRY_TIMEOUT";
        case E_SCD_XCON_MGR_EVENT_XCON_TIMEOUT:
            return "XCON_TIMEOUT";
        case E_SCD_XCON_MGR_EVENT_ENABLE_CONTEXT:
            return "ENABLE_CONTEXT";
        case E_SCD_XCON_MGR_EVENT_DISABLE_CONTEXT:
            return "DISABLE_CONTEXT";
        case E_SCD_XCON_MGR_EVENT_XCON_CONNECTED:
            return "XCON_CONNECTED";
        case E_SCD_XCON_MGR_EVENT_XCON_RUNNING:
            return "XCON_RUNNING";
        case E_SCD_XCON_MGR_EVENT_XCON_STOPPED:
            return "XCON_STOPPED";
        case E_SCD_XCON_MGR_EVENT_XCON_DISCONNECTED:
            return "XCON_DISCONNECTED";
        case E_SCD_XCON_MGR_EVENT_SERVICE_FAILED:
            return "SERVICE_FAILED";
        case E_SCD_XCON_MGR_EVENT_PMT_UPDATED:
            return "PMT_UPDATED";
        case E_SCD_XCON_MGR_EVENT_NIT_UPDATED:
            return "NIT_UPDATED";
        case E_SCD_XCON_MGR_EVENT_THREAD_TERMINATE:
            return "THREAD_TERMINATE";
        case E_SCD_XCON_MGR_EVENT_LAST:
            return "LAST";
    }

    return "UNKNOWN";
}
#endif /* if defined(BUILD_TYPE_RELEASE) || defined(BUILD_TYPE_RELEASE_DBG) */

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_FsmSetState(SCD_XCON_MGR_CONTEXT *p_scd_context,
                                   E_SCD_XCON_MGR_FSM_STATE new_state)
{
    IRIS_LOG_FN_ENTRY("ScdXconMgr_FsmSetState");

    IRIS_LOG_MIL(("SCD_XCON_MGR %p: Changing FSM state from %s to %s",
                p_scd_context,
                ScdXconMgr_FsmStateToString(p_scd_context->state),
                ScdXconMgr_FsmStateToString(new_state)));

    p_scd_context->state = new_state;

    IRIS_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_StartXcon(SCD_XCON_MGR_CONTEXT *p_scd_context,
                                 MW_EVENT_REF scd_service_ref,
                                 XCONNECTION shared_with_xcon,
                                 XCONNTYPE shared_xcon_type)
{
    STATUS status;
    NOTIFICATION_HANDLER_LIST scd_notify_handler;
    NOTIFICATION_HANDLER_LIST resmon_notify_handler;
    NOTIFICATION_CLIENT_LIST clientHandlerLlist = {0};
    XLOCATOR src_loc;
    XLOCATOR dest_loc;

    IRIS_LOG_FN_ENTRY("ScdXconMgr_StartXcon");

    /* New xconnection starting. We should notify NEW_CONTEXT when it is RUNNING */
    f_scd_xcon_mgr.is_serv_start_notified = FALSE;

    if(XSTATUS_OK != XMW_LOCATOR_MakeEvent(XFALSE,
                                           scd_service_ref,
                                           &src_loc))
    {
        IRIS_LOG_ERROR(("XMW_LOCATOR_MakeEvent() failed"));
    }

    if(XSTATUS_OK != XMW_LOCATOR_MakeNull(&dest_loc))
    {
        IRIS_LOG_ERROR(("XMW_LOCATOR_MakeNull() failed"));
    }

    ScdXconMgr_FsmSetState(&f_scd_xcon_mgr, E_SCD_XCON_MGR_FSM_STATE_CONFIGURING);

    /* RESMON should first receive notifications so that it is in right state when
     * we make calls such as SVM_XCON_RESMON_GetOpportunities() which are dependent
     * on that state change */
    resmon_notify_handler.tag = CLIENT_SVM_XCON_RESMON;
    resmon_notify_handler.xconn_notify_handler = Client_SVM_XCON_RESMON;
    clientHandlerLlist.hndlr_list[clientHandlerLlist.num_clients] = resmon_notify_handler;
    clientHandlerLlist.num_clients++;

    scd_notify_handler.tag = CLIENT_DAI_SCD;
    scd_notify_handler.xconn_notify_handler = Client_DAI_SCD;
    clientHandlerLlist.hndlr_list[clientHandlerLlist.num_clients] = scd_notify_handler;
    clientHandlerLlist.num_clients++;

    status = CORE_CONN_Configure(E_XCONNID_LDAI_SCD,
                                 &src_loc,
                                 &dest_loc,
                                 &p_scd_context->xconnection,
                                 shared_with_xcon,
                                 XRESOURCE_TYPE_TUNER,
                                 &clientHandlerLlist);
    if (XSTATUS_ASYNCHRONOUS != status)
    {
        IRIS_LOG_INFO(("CORE_CONN_Configure returned %u", status));
    }

    p_scd_context->mpl_service_tag = (IRIS_MPL_TAG) p_scd_context->xconnection;
    p_scd_context->shared_xcon = shared_with_xcon;
    p_scd_context->shared_xcon_type = shared_xcon_type;
    p_scd_context->onid = scd_service_ref.original_network_id;
    p_scd_context->tsid= scd_service_ref.transport_stream_id;
    p_scd_context->service_id = scd_service_ref.service_id;
    p_scd_context->pmt_handle = NULL;

    IRIS_LOG_INFO(("Configuring SCD %u with shared_with_xcon %u",
                       p_scd_context->xconnection, shared_with_xcon));

    ScdXconMgr_SetXconTimer(p_scd_context);
    ScdXconMgr_NotifyProbeState(p_scd_context, E_SCD_PROBE_STATE_CONFIGURING_XCON);

    IRIS_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_FreeScdXcon(SCD_XCON_MGR_CONTEXT *p_scd_context,
                                   const char* p_stop_reason_str)
{
    STATUS status;

    IRIS_LOG_FN_ENTRY("ScdXconMgr_FreeScdXcon");

    switch (p_scd_context->state)
    {
        case E_SCD_XCON_MGR_FSM_STATE_CONFIGURING:
        {
            ScdXconMgr_FsmSetState(&f_scd_xcon_mgr, E_SCD_XCON_MGR_FSM_STATE_FREEING);
            ScdXconMgr_CancelXconTimer(&f_scd_xcon_mgr);

            ScdXconMgr_NotifyProbeState(&f_scd_xcon_mgr,
                                        E_SCD_PROBE_STATE_FREEING_XCON);

            status = XMW_CONN_FreeConn(p_scd_context->xconnection);
            if (XSTATUS_ASYNCHRONOUS != status)
            {
                IRIS_LOG_INFO(("XMW_CONN_FreeConn returned %u", status));
            }

            break;
        }

        case E_SCD_XCON_MGR_FSM_STATE_STARTING:
        case E_SCD_XCON_MGR_FSM_STATE_RUNNING:
        case E_SCD_XCON_MGR_FSM_STATE_WAIT_FOR_RUN:
        {
            ScdXconMgr_FsmSetState(&f_scd_xcon_mgr, E_SCD_XCON_MGR_FSM_STATE_STOPPING);
            ScdXconMgr_CancelXconTimer(&f_scd_xcon_mgr);

            if (f_scd_xcon_mgr.is_serv_start_notified == TRUE)
            {
                ScdXconMgr_NotifyServiceStopped(p_scd_context, p_stop_reason_str);
                f_scd_xcon_mgr.is_serv_start_notified = FALSE;
            }

            ScdXconMgr_NotifyProbeState(&f_scd_xcon_mgr,
                                        E_SCD_PROBE_STATE_STOPPING_XCON);

            status = XMW_CONN_Stop(p_scd_context->xconnection, XSTOP_MODE_DEFAULT);
            if (XSTATUS_ASYNCHRONOUS != status)
            {
                IRIS_LOG_INFO(("XMW_CONN_Stop returned %u", status));
            }

            break;
        }

        case E_SCD_XCON_MGR_FSM_STATE_DISABLED:
        case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES:
        case E_SCD_XCON_MGR_FSM_STATE_STOPPING:
        case E_SCD_XCON_MGR_FSM_STATE_FREEING:
        {
            /* Nothing to free or we are already stopping and freeing */
            IRIS_LOG_INFO(("Unhandled state %s", ScdXconMgr_FsmStateToString(p_scd_context->state)));
            break;
        }

        default:
        {
            IRIS_LOG_ERROR(("Unknown state %d", p_scd_context->state));
            break;
        }
    }

    IRIS_LOG_FN_EXIT(0);
}

/*******************************************************************************
 *
 *  Function Name   : ScdXconMgr_ConnectionNotifyConnected
 *  Description     : Notification of new xconnection configured
 *
 *  Parameters[in]  : CORE_CONNECTION
 *  Parameters[in]  : XCONN_CONNECT_RESULT
 *
 *  Returns         : STATUS
 *
 ******************************************************************************/
static STATUS ScdXconMgr_ConnectionNotifyConnected(XCONNECTION          connection,
                                                   XCONN_CONNECT_RESULT reason)
{
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;

    IRIS_LOG_FN_ENTRY("ScdXconMgr_ConnectionNotifyConnected");

    IRIS_LOG_MIL(("XCONN %lu connected with result %d", connection, reason));

    /* sent message with payload to handle in thread */
    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_SCD_XCON;
    payload.u.scd_xcon_mgr.event_type = E_SCD_XCON_MGR_EVENT_XCON_CONNECTED;
    payload.u.scd_xcon_mgr.data.xcon_connect_event.xconnection = connection;
    payload.u.scd_xcon_mgr.data.xcon_connect_event.connect_result = reason;
    impl_stat = IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
                                        &payload, sizeof(payload));
    if (!IRIS_SYSTEM_STATUS_IS_OK(impl_stat))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEvent(E_SCD_XCON_MGR_EVENT_XCON_CONNECTED) failed with 0x%08X",
                        impl_stat));
    }

    IRIS_LOG_FN_EXIT(OK);
    return OK;
}

/*******************************************************************************
 *
 *  Function Name   : ScdXconMgr_ConnectionNotifyRunning
 *  Description     : Notification of xconnection enters into running state
 *
 *  Parameters[in]  : CORE_CONNECTION
 *  Parameters[in]  : XCONN_CONNECT_RESULT
 *
 *  Returns         : STATUS
 *
 ******************************************************************************/
static STATUS ScdXconMgr_ConnectionNotifyRunning(XCONNECTION      connection,
                                               XCONN_RUN_RESULT reason)
{
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;

    IRIS_LOG_FN_ENTRY("ScdXconMgr_ConnectionNotifyRunning");

    IRIS_LOG_MIL(("XCONN %lu running with result %d", connection, reason));

    /* sent message with payload to handle in thread */
    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_SCD_XCON;
    payload.u.scd_xcon_mgr.event_type = E_SCD_XCON_MGR_EVENT_XCON_RUNNING;
    payload.u.scd_xcon_mgr.data.xcon_run_event.xconnection = connection;
    payload.u.scd_xcon_mgr.data.xcon_run_event.run_result = reason;
    impl_stat = IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
                                        &payload, sizeof(payload));
    if (!IRIS_SYSTEM_STATUS_IS_OK(impl_stat))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEvent(E_SCD_XCON_MGR_EVENT_XCON_RUNNING) failed with 0x%08X",
                        impl_stat));
    }

    IRIS_LOG_FN_EXIT(OK);
    return OK;
}

/*******************************************************************************
 *
 *  Function Name   : ScdXconMgr_ConnectionNotifyStopped
 *  Description     : Notification of xconnection stopped
 *
 *  Parameters[in]  : CORE_CONNECTION
 *  Parameters[in]  : XCONN_CONNECT_RESULT
 *
 *  Returns         : STATUS
 *
 ******************************************************************************/
static STATUS ScdXconMgr_ConnectionNotifyStopped(XCONNECTION       connection,
                                                 XCONN_STOP_RESULT reason)
{
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;

    IRIS_LOG_FN_ENTRY("ScdXconMgr_ConnectionNotifyStopped");

    IRIS_LOG_MIL(("XCONN %lu stopped with result %d",
                       connection, reason));

    /* sent message with payload to handle in thread */
    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_SCD_XCON;
    payload.u.scd_xcon_mgr.event_type = E_SCD_XCON_MGR_EVENT_XCON_STOPPED;
    payload.u.scd_xcon_mgr.data.xcon_stop_event.xconnection = connection;
    payload.u.scd_xcon_mgr.data.xcon_stop_event.stop_result = reason;
    impl_stat = IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
                                        &payload, sizeof(payload));
    if (!IRIS_SYSTEM_STATUS_IS_OK(impl_stat))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEvent(E_SCD_XCON_MGR_EVENT_XCON_STOPPED) failed with 0x%08X",
                        impl_stat));
    }

    IRIS_LOG_FN_EXIT(OK);
    return OK;
}

/*******************************************************************************
 *
 *  Function Name   : ScdXconMgr_ConnectionNotifyDisconnected
 *  Description     : Notification of xconnection disconnected
 *
 *  Parameters[in]  : CORE_CONNECTION
 *  Parameters[in]  : XCONN_CONNECT_RESULT
 *
 *  Returns         : STATUS
 *
 ******************************************************************************/
static STATUS ScdXconMgr_ConnectionNotifyDisconnected(XCONNECTION             connection,
                                                      XCONN_DISCONNECT_RESULT reason)
{
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;

    IRIS_LOG_FN_ENTRY("ScdXconMgr_ConnectionNotifyDisconnected");

    IRIS_LOG_MIL(("XCONN %lu disconnected with result %d. is_enabled[%u]",
                      connection, reason, f_scd_xcon_mgr.is_enabled));

    /* sent message with payload to handle in thread */
    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_SCD_XCON;
    payload.u.scd_xcon_mgr.event_type = E_SCD_XCON_MGR_EVENT_XCON_DISCONNECTED;
    payload.u.scd_xcon_mgr.data.xcon_disconnect_event.xconnection = connection;
    payload.u.scd_xcon_mgr.data.xcon_disconnect_event.disconnect_result = reason;
    impl_stat = IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
                                        &payload, sizeof(payload));
    if (!IRIS_SYSTEM_STATUS_IS_OK(impl_stat))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEvent(E_SCD_XCON_MGR_EVENT_XCON_DISCONNECTED) failed with 0x%08X",
                        impl_stat));
    }

    IRIS_LOG_FN_EXIT(OK);
    return OK;
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_ResmonEventListenerCb(SVM_XCON_RESMON_HANDLE resmon_handle,
                                             SVM_XCON_RESMON_EVENT *p_event)
{
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;

    IRIS_LOG_FN_ENTRY("SCD_XCON_MGR_ResmonEventListenerCb");

    IRIS_LOG_MIL(("Received RESMON event %d", p_event->event_type));

    /* sent message with payload to handle in thread */
    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_SCD_XCON;
    payload.u.scd_xcon_mgr.data.resmon_event_payload.resmon_handle = resmon_handle;
    payload.u.scd_xcon_mgr.data.resmon_event_payload.resmon_event  = *p_event;

    switch(p_event->event_type)
    {
        case E_SVM_XCON_RESMON_EVENT_TYPE_OPPORTUNITIES_UPDATED:
            payload.u.scd_xcon_mgr.event_type = E_SCD_XCON_MGR_EVENT_RESMON_OPPORTUNITIES_UPDATED;
            break;

        case E_SVM_XCON_RESMON_EVENT_TYPE_RESOURCES_NEEDS_RELEASE:
            payload.u.scd_xcon_mgr.event_type = E_SCD_XCON_MGR_EVENT_RESMON_RELEASE_REQUEST;
            break;

        default:
            IRIS_LOG_FATAL(("Unknown RESMON event %d", p_event->event_type));
            payload.u.scd_xcon_mgr.event_type = E_SCD_XCON_MGR_EVENT_INVALID;
            break;
    }

    if (E_SCD_XCON_MGR_EVENT_INVALID != payload.u.scd_xcon_mgr.event_type)
    {
        impl_stat = IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
                                            &payload, sizeof(payload));
        if (!IRIS_SYSTEM_STATUS_IS_OK(impl_stat))
        {
            IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEvent() failed with 0x%08X", impl_stat));
        }

    }

    IRIS_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_FsmHandler(SCD_XCON_MGR_EVENT_PAYLOAD *p_event)
{
    IRIS_LOG_FN_ENTRY("ScdXconMgr_FsmHandler");

    IRIS_LOG_MIL(("Received event %s at state %s",
                      ScdXconMgr_EventToString(p_event->event_type),
                       ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));

    if((p_event->event_type >= E_SCD_XCON_MGR_EVENT_INVALID) &&
       (p_event->event_type <= E_SCD_XCON_MGR_EVENT_LAST))
    {
        switch (p_event->event_type)
        {
            case E_SCD_XCON_MGR_EVENT_RESMON_OPPORTUNITIES_UPDATED:
                ScdXconMgr_XconOpportunitiesUpdatedHandler(p_event->data.resmon_event_payload.resmon_handle,
                                                           &(p_event->data.resmon_event_payload.resmon_event));
                break;

            case E_SCD_XCON_MGR_EVENT_RESMON_RELEASE_REQUEST:
                ScdXconMgr_XconReleaseRequestHandler(p_event->data.resmon_event_payload.resmon_handle,
                                                     &(p_event->data.resmon_event_payload.resmon_event));
                break;

            case E_SCD_XCON_MGR_EVENT_RETRY_TIMEOUT:
                ScdXconMgr_RetryTimeoutHandler(p_event->data.timeout_payload.timer_id,
                                               p_event->data.timeout_payload.user_data);
                break;

            case E_SCD_XCON_MGR_EVENT_XCON_TIMEOUT:
                ScdXconMgr_XconTimeoutHandler(p_event->data.timeout_payload.timer_id,
                                              p_event->data.timeout_payload.user_data);
                break;

            case E_SCD_XCON_MGR_EVENT_ENABLE_CONTEXT:
                ScdXconMgr_EnableHandler();
                break;

            case E_SCD_XCON_MGR_EVENT_DISABLE_CONTEXT:
                ScdXconMgr_DisableHandler();
                break;

            case E_SCD_XCON_MGR_EVENT_XCON_CONNECTED:
                ScdXconMgr_XconConnectedEventHandler(p_event->data.xcon_connect_event.xconnection,
                                                     p_event->data.xcon_connect_event.connect_result);
                break;

            case E_SCD_XCON_MGR_EVENT_XCON_RUNNING:
                ScdXconMgr_XconRunningEventHandler(p_event->data.xcon_run_event.xconnection,
                                                   p_event->data.xcon_run_event.run_result);
                break;

            case E_SCD_XCON_MGR_EVENT_XCON_STOPPED:
                ScdXconMgr_XconStoppedEventHandler(p_event->data.xcon_stop_event.xconnection,
                                                   p_event->data.xcon_stop_event.stop_result);
                break;

            case E_SCD_XCON_MGR_EVENT_XCON_DISCONNECTED:
                ScdXconMgr_XconDisconnectedEventHandler(p_event->data.xcon_disconnect_event.xconnection,
                                                        p_event->data.xcon_disconnect_event.disconnect_result);
                break;

            case E_SCD_XCON_MGR_EVENT_SERVICE_FAILED:
                ScdXconMgr_ServiceFailedHandler(p_event->data.mpl_tag_payload.mpl_service_tag);
                break;

            case E_SCD_XCON_MGR_EVENT_PMT_UPDATED:
                ScdXconMgr_PmtUpdateHandler(p_event->data.pmt_update_payload.pmt_handle);
                break;

            case E_SCD_XCON_MGR_EVENT_NIT_UPDATED:
                IrisImplScdXcon_NitUpdateHandler();
                break;

            case E_SCD_XCON_MGR_EVENT_THREAD_TERMINATE:
            case E_SCD_XCON_MGR_EVENT_INVALID:
            case E_SCD_XCON_MGR_EVENT_LAST:
                IRIS_LOG_FATAL(("Invalid event %s",ScdXconMgr_EventToString(p_event->event_type)));
                break;
        }
    }
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_XconOpportunitiesUpdatedHandler(SVM_XCON_RESMON_HANDLE resmon_handle,
                                                       SVM_XCON_RESMON_EVENT *p_resmon_event)
{
    IRIS_LOG_FN_ENTRY("ScdXconMgr_XconOpportunitiesUpdatedHandler");

    IRIS_LOG_INFO(("RESMON Opportunities Updated received at state %s",
                       ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));

    switch(f_scd_xcon_mgr.state)
    {
        case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES:
            if(f_scd_xcon_mgr.resmon_handle == resmon_handle)
            {
                ScdXconMgr_OpportunitiesUpdatedHandler(&f_scd_xcon_mgr);
            }
            else
            {
                IRIS_LOG_WARN(("RESMON handle mismatch Exp:%lu Actual:%lu",
                                   f_scd_xcon_mgr.resmon_handle, resmon_handle));
            }
            break;

        case E_SCD_XCON_MGR_FSM_STATE_FREEING:
            /* recheck_opportun_on_free is set to TRUE to indicate that opportunities is
             * being updated in FREEING state so ScdXconMgr_OpportunitiesUpdatedHandler()
             * is called in ScdXconMgr_XconDisconnectedEventHandler()
             */
            f_scd_xcon_mgr.recheck_opportun_on_free = TRUE;
            break;

        case E_SCD_XCON_MGR_FSM_STATE_CONFIGURING:
             {
                 /*Do Nothing*/
             }
             break;

        case E_SCD_XCON_MGR_FSM_STATE_STARTING:
        case E_SCD_XCON_MGR_FSM_STATE_RUNNING:
        case E_SCD_XCON_MGR_FSM_STATE_WAIT_FOR_RUN:
        case E_SCD_XCON_MGR_FSM_STATE_STOPPING:
        case E_SCD_XCON_MGR_FSM_STATE_DISABLED:
        case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RELEASE_ACK:
            IRIS_LOG_FATAL(("OPPORTUNITIES_UPDATED event not expected at state %s",
                                ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));
            break;
    }

    IRIS_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_XconReleaseRequestHandler(SVM_XCON_RESMON_HANDLE resmon_handle,
                                                 SVM_XCON_RESMON_EVENT *p_resmon_event)
{
    IRIS_LOG_FN_ENTRY("ScdXconMgr_XconResmonEventHandler");

    IRIS_LOG_INFO(("RESMON_NEED_RELEASE received at state %s",
                       ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));

    switch(f_scd_xcon_mgr.state)
    {
        case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES:
        case E_SCD_XCON_MGR_FSM_STATE_CONFIGURING:
        case E_SCD_XCON_MGR_FSM_STATE_STARTING:
        case E_SCD_XCON_MGR_FSM_STATE_RUNNING:
        case E_SCD_XCON_MGR_FSM_STATE_WAIT_FOR_RUN:
        case E_SCD_XCON_MGR_FSM_STATE_STOPPING:
        case E_SCD_XCON_MGR_FSM_STATE_FREEING:
            ScdXconMgr_FreeScdXcon(&f_scd_xcon_mgr,
                            IRIS_DATA_SERV_STOP_REASON_USER_ABORTED);
            break;

        case E_SCD_XCON_MGR_FSM_STATE_DISABLED:
        case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RELEASE_ACK:
            IRIS_LOG_FATAL(("RELEASE_REQ event not expected at state %s",
                                ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));
            break;
    }

    IRIS_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS ScdXconMgr_FindSCDServiceHdlr(uint16_t original_network_id,
                                                    uint16_t transport_stream_id,
                                                    uint16_t max_service_count,
                                                    uint16_t *p_scd_svc_ids_list,
                                                    uint16_t *p_actual_service_count)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_SCD_NOTFOUND;
    IRIS_IMPL_STATUS call_stat = IRIS_IMPL_STATUS_FAILED;

    /* Init default values to return */
    *p_actual_service_count = 0u;

    /* Reading SCD service information from config is not supported in 'release' build */
#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
    if (f_cfg.use_serv_info_from_cfg)
    {
        if ((original_network_id == f_cfg.scd_original_network_id) &&
            (transport_stream_id == f_cfg.scd_transport_stream_id))
        {
            *p_actual_service_count = 1u;
            p_scd_svc_ids_list[0] = f_cfg.scd_service_id;
            ret_stat = IRIS_IMPL_STATUS_OK;

            IRIS_LOG_MIL(("ONID %u, TSID %u, returning config scd_service_id %u",
                            original_network_id, transport_stream_id,
                            p_scd_svc_ids_list[0]));
        }
        else
        {
            IRIS_LOG_MIL(("ONID %u TSID %u not matching config scd_service [%u %u %u]",
                            original_network_id, transport_stream_id,
                            f_cfg.scd_original_network_id,
                            f_cfg.scd_transport_stream_id,
                            f_cfg.scd_service_id));
        }
    }
    else
#endif
    {
        call_stat = IRIS_MPL_DATA_API_GetSCDServiceIdsListCount(original_network_id,
                                                                transport_stream_id,
                                                                p_actual_service_count);
        if (IRIS_SYSTEM_STATUS_IS_OK(call_stat) && (*p_actual_service_count > 0u))
        {
            if (*p_actual_service_count <= max_service_count)
            {
                call_stat = IRIS_MPL_DATA_API_GetSCDServiceIdsList(
                                                        original_network_id,
                                                        transport_stream_id,
                                                        p_scd_svc_ids_list);
                if (IRIS_SYSTEM_STATUS_IS_OK(call_stat))
                {
                    ret_stat = IRIS_IMPL_STATUS_OK;
                }
                else
                {
                    IRIS_LOG_ERROR(("IRIS_MPL_DATA_API_GetSCDServiceIdsList() FAILED"));
                }
            }
            else
            {
                /* If this happens, it is either a headend operational issue or if this becomes
                   genuine case in future, we should consider moving to pool heap memory */
                IRIS_LOG_ERROR(("Not enough memory for %u services, max is %u",
                                    *p_actual_service_count, max_service_count));
                ret_stat = IRIS_IMPL_STATUS_FAILED;
            }
        }

        IRIS_LOG_MIL(("ONID %u, TSID %u, scd_service_count %u, scd_service_id[0] %u",
                        original_network_id, transport_stream_id,
                        *p_actual_service_count, p_scd_svc_ids_list[0]));
    }

    return ret_stat;
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_XconConnectedEventHandler(XCONNECTION xconnection,
                                                 XCONN_CONNECT_RESULT connect_result)
{
    XSTATUS status = NOT_OK;
    SUB_TABLE_ID sub_table_id = {0};

    IRIS_LOG_FN_ENTRY("ScdXconMgr_XconConnectedEventHandler");

    if (f_scd_xcon_mgr.xconnection == xconnection)
    {
        switch(f_scd_xcon_mgr.state)
        {
            case E_SCD_XCON_MGR_FSM_STATE_CONFIGURING:
                /* If Connected successfully or some WARN/ERROR, then cancel the
                   timer. If OKAY_CONFIGURED, we should continue timer */
                if (connect_result != XCONN_CONNECT_RESULT_OKAY_CONFIGURED)
                {
                    ScdXconMgr_CancelXconTimer(&f_scd_xcon_mgr);
                }

                /* On first successful Connected, register for PMT updates */
                if ((connect_result == XCONN_CONNECT_RESULT_OKAY) &&
                    (f_scd_xcon_mgr.pmt_handle == NULL))
                {
                    /* Register for PMT update notifications */
                    sub_table_id.sub_table_id_mask = EXTENSIONS_1;
                    sub_table_id.table_id = PMT_TABLE_ID;
                    sub_table_id.table_id_extensions.extension_1 = f_scd_xcon_mgr.service_id;
                    f_scd_xcon_mgr.pmt_handle = CORE_EnableSISubTable(
                                                        (TAG)f_scd_xcon_mgr.xconnection,
                                                        REDUNDANT, &sub_table_id,
                                                        ScdXconMgr_ProcessServicePmtCb);
                    if (f_scd_xcon_mgr.pmt_handle == NULL)
                    {
                        IRIS_LOG_ERROR(("CORE_EnableSISubTable(PMT) FAILED"));
                    }
                }

            /* Deliberate Fallthrough */
            case E_SCD_XCON_MGR_FSM_STATE_WAIT_FOR_RUN:
                if (connect_result == XCONN_CONNECT_RESULT_OKAY)
                {
                    ScdXconMgr_FsmSetState(&f_scd_xcon_mgr,
                                        E_SCD_XCON_MGR_FSM_STATE_STARTING);

                    status = XMW_CONN_Run(f_scd_xcon_mgr.xconnection);
                    if (XSTATUS_ASYNCHRONOUS != status)
                    {
                        IRIS_LOG_ERROR(("XMW_CONN_Run returned %u", status));
                    }

                    ScdXconMgr_SetXconTimer(&f_scd_xcon_mgr);
                    ScdXconMgr_NotifyProbeState(&f_scd_xcon_mgr,
                                            E_SCD_PROBE_STATE_STARTING_XCON);
                }
                else if (connect_result == XCONN_CONNECT_RESULT_OKAY_CONFIGURED)
                {
                    /* ignore configure event  Waiting for RESULT_OKAY event */
                }
                else if (connect_result == XCONN_CONNECT_RESULT_WARN_TUNE_FAILED)
                {
                    ScdXconMgr_NotifyProbeState(&f_scd_xcon_mgr,
                                            E_SCD_PROBE_STATE_NO_SIGNAL);
                    ScdXconMgr_FreeScdXcon(&f_scd_xcon_mgr,
                                    IRIS_DATA_SERV_STOP_REASON_SIGNAL_LOSS);
                }
                /* reset the fsm state to E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES on
                    receiving the xcon error for resource unavailable */
                else if (connect_result == XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE)
                {
                    ScdXconMgr_FsmSetState(&f_scd_xcon_mgr,
                                        E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES);

                    f_scd_xcon_mgr.xconnection = XCONNECTION_INVALID;
                    f_scd_xcon_mgr.onid = SCD_XCON_MGR_ONID_INVALID;
                    f_scd_xcon_mgr.tsid = SCD_XCON_MGR_TSID_INVALID;
                    f_scd_xcon_mgr.service_id = SCD_XCON_MGR_SVCID_INVALID;

                    /* Not updating PROBE_STATE as this scenario is expected to
                     * happen when shared_xcon is destroyed before Configure of
                     * SCD XCON. ScdXconMgr_OpportunitiesUpdatedHandler() will
                     * recheck opportunities and update probe state accordingly.
                     */

                    ScdXconMgr_OpportunitiesUpdatedHandler(&f_scd_xcon_mgr);
                }
                else
                {
                    IRIS_LOG_WARN(("XCONN %lu configure not ok with result %d",
                                        xconnection, connect_result));

                    ScdXconMgr_NotifyProbeState(&f_scd_xcon_mgr,
                                        E_SCD_PROBE_STATE_XCON_CONFIG_FAILED);

                    ScdXconMgr_AddToFailedSvc(f_scd_xcon_mgr.onid,
                                            f_scd_xcon_mgr.tsid,
                                            f_scd_xcon_mgr.service_id);

                    /* We want to recheck other opportuntities/services in case there
                       were other SCD services already available in which case we will
                       not get OPPORTUNITIES_UPDATED notification from RESMON */
                    f_scd_xcon_mgr.recheck_opportun_on_free = TRUE;

                    ScdXconMgr_FreeScdXcon(&f_scd_xcon_mgr,
                                    IRIS_DATA_SERV_STOP_REASON_USER_ABORTED);
                }
                break;

            case E_SCD_XCON_MGR_FSM_STATE_FREEING:
                {
                        /* If XMW_CONN_Free() requested while XCONN configuring or recovering
                        * from signal loss, we may get CONNECTED notification followed by the
                        * FREED notification. So we ignore the CONNECTED notification.
                        */
                     IRIS_LOG_INFO(("XCONN %lu: XCON_CONNECTED event ignored at state %s",
                                         xconnection,
                                         ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));
                }
                break;

            case E_SCD_XCON_MGR_FSM_STATE_DISABLED:
            case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES:
            case E_SCD_XCON_MGR_FSM_STATE_STARTING:
            case E_SCD_XCON_MGR_FSM_STATE_RUNNING:
            case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RELEASE_ACK:
            case E_SCD_XCON_MGR_FSM_STATE_STOPPING:
                IRIS_LOG_FATAL(("XCONN %lu: XCON_CONNECTED event not expected at state %s",
                                    xconnection,
                                    ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));
                break;
        }
    }

    IRIS_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_ProcessServicePmtCb(HANDLE service_pmt_handle)
{
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;

    IRIS_LOG_DECLARE_FUNC("ScdXconMgr_ProcessServicePmtCb");

    /* sent message with payload to handle in thread */
    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_SCD_XCON;
    payload.u.scd_xcon_mgr.event_type = E_SCD_XCON_MGR_EVENT_PMT_UPDATED;
    payload.u.scd_xcon_mgr.data.pmt_update_payload.pmt_handle = service_pmt_handle;
    impl_stat = IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
                                        &payload, sizeof(payload));
    if (!IRIS_SYSTEM_STATUS_IS_OK(impl_stat))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEvent(PMT_UPDATED) failed with 0x%08X",
                        impl_stat));
    }
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_PmtUpdateHandler(HANDLE pmt_handle)
{
    SCD_XCON_MGR_CONTEXT *p_this = &f_scd_xcon_mgr;

    IRIS_LOG_DECLARE_FUNC("ScdXconMgr_PmtUpdateHandler");

    if (!HANDLE_CMP(pmt_handle, p_this->pmt_handle))
    {
        /* We are only interested in PMT updates, not first PMT */
        if (f_scd_xcon_mgr.is_serv_start_notified &&
            ((XULONG)pmt_handle & SUB_TABLE_NEW_VERSION))
        {
            ScdXconMgr_NotifyServiceInfoUpdate(&f_scd_xcon_mgr);
        }
    }
    else
    {
        IRIS_LOG_ERROR(("recvd pmt_handle %p not matching ctx pmt_handle %p",
                            pmt_handle, p_this->pmt_handle));
    }
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_XconRunningEventHandler(XCONNECTION xconnection,
                                               XCONN_RUN_RESULT run_result)
{
    XSTATUS status;

    IRIS_LOG_FN_ENTRY("ScdXconMgr_XconRunningEventHandler");

    if (f_scd_xcon_mgr.xconnection == xconnection)
    {
        switch(f_scd_xcon_mgr.state)
        {
            case E_SCD_XCON_MGR_FSM_STATE_STARTING:
                ScdXconMgr_CancelXconTimer(&f_scd_xcon_mgr);
                if (run_result == XCONN_RUN_RESULT_OKAY)
                {
                    ScdXconMgr_FsmSetState(&f_scd_xcon_mgr, E_SCD_XCON_MGR_FSM_STATE_RUNNING);

                    ScdXconMgr_NotifyServiceTuned(&f_scd_xcon_mgr);
                    f_scd_xcon_mgr.is_serv_start_notified = TRUE;

                    /* If XCON reaches RUNNING state, remove service from recently
                    failed list if previously added */
                    ScdXconMgr_RemFromFailedSvc(f_scd_xcon_mgr.onid,
                                                f_scd_xcon_mgr.tsid,
                                                f_scd_xcon_mgr.service_id);
                }
                else
                {
                    ScdXconMgr_AddToFailedSvc(f_scd_xcon_mgr.onid,
                                            f_scd_xcon_mgr.tsid,
                                            f_scd_xcon_mgr.service_id);

                    ScdXconMgr_NotifyProbeState(&f_scd_xcon_mgr,
                                            E_SCD_PROBE_STATE_XCON_RUN_FAILED);

                    /* We want to recheck other opportuntities/services in case there
                    were other SCD services already available in which case we will
                    not got OPPORTUNITIES_UPDATED notification from RESMON */
                    f_scd_xcon_mgr.recheck_opportun_on_free = TRUE;

                    ScdXconMgr_FsmSetState(&f_scd_xcon_mgr, E_SCD_XCON_MGR_FSM_STATE_FREEING);

                    if (f_scd_xcon_mgr.pmt_handle != NULL)
                    {
                        CORE_DisableSISubTable(f_scd_xcon_mgr.pmt_handle);
                        f_scd_xcon_mgr.pmt_handle = NULL;
                    }

                    status = XMW_CONN_FreeConn(f_scd_xcon_mgr.xconnection);
                    if (XSTATUS_ASYNCHRONOUS != status)
                    {
                        IRIS_LOG_ERROR(("XMW_CONN_FreeConn returned %u", status));
                    }
                }
                break;

            case E_SCD_XCON_MGR_FSM_STATE_DISABLED:
            case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES:
            case E_SCD_XCON_MGR_FSM_STATE_CONFIGURING:
            case E_SCD_XCON_MGR_FSM_STATE_RUNNING:
            case E_SCD_XCON_MGR_FSM_STATE_WAIT_FOR_RUN:
            case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RELEASE_ACK:
            case E_SCD_XCON_MGR_FSM_STATE_STOPPING:
            case E_SCD_XCON_MGR_FSM_STATE_FREEING:
                IRIS_LOG_FATAL(("XCONN %lu: XCON_RUNNING event not expected at state %s",
                                    xconnection,
                                    ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));
                break;
        }
    }

    IRIS_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_XconStoppedEventHandler(XCONNECTION xconnection,
                                               XCONN_STOP_RESULT stop_result)
{
    XSTATUS status;

    IRIS_LOG_FN_ENTRY("ScdXconMgr_XconStoppedEventHandler");

    if (f_scd_xcon_mgr.xconnection == xconnection)
    {
        switch(f_scd_xcon_mgr.state)
        {
            case E_SCD_XCON_MGR_FSM_STATE_STOPPING:
                ScdXconMgr_FsmSetState(&f_scd_xcon_mgr, E_SCD_XCON_MGR_FSM_STATE_FREEING);

                if (f_scd_xcon_mgr.pmt_handle != NULL)
                {
                    CORE_DisableSISubTable(f_scd_xcon_mgr.pmt_handle);
                    f_scd_xcon_mgr.pmt_handle = NULL;
                }

                ScdXconMgr_NotifyProbeState(&f_scd_xcon_mgr,
                                            E_SCD_PROBE_STATE_FREEING_XCON);

                status = XMW_CONN_FreeConn(f_scd_xcon_mgr.xconnection);
                if (XSTATUS_ASYNCHRONOUS != status)
                {
                    IRIS_LOG_ERROR(("XMW_CONN_FreeConn returned %u", status));
                }
                break;

            /* This case will be executed on signal loss during SCD xcon running */
            case E_SCD_XCON_MGR_FSM_STATE_RUNNING:

                /* In case of SIGNAL_LOSS or OFF_AIR, release the SCD so that we look
                 * for alternate opportunities. Else waiting for RUNNING notification
                 */

                if (stop_result == XCONN_STOP_RESULT_WARN_TUNE_FAILED ||
                    stop_result == XCONN_STOP_RESULT_WARN_PROGRAM_FAILED)
                {
                    ScdXconMgr_FreeScdXcon(&f_scd_xcon_mgr,
                                    IRIS_DATA_SERV_STOP_REASON_SIGNAL_LOSS);
                }
                else
                {
                    ScdXconMgr_FsmSetState(&f_scd_xcon_mgr, E_SCD_XCON_MGR_FSM_STATE_WAIT_FOR_RUN);
                }

                break;

                        /* If XMW_CONN_Stop() requested while XCON already being stopped as a
                        * result of SIGNAL_LOSS, then we will get 2 STOPPED notifications from
                        * CORE. Since our state machine starts XMW_CONN_Free() when first
                        * STOPPED is received, we need to ignore the 2nd STOPPED notification.
                        */
            case E_SCD_XCON_MGR_FSM_STATE_FREEING:
                IRIS_LOG_WARN(("XCONN %lu: XCON_STOPPED event ignored at state %s",
                                    xconnection,
                                    ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));
                break;

            case E_SCD_XCON_MGR_FSM_STATE_DISABLED:
            case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES:
            case E_SCD_XCON_MGR_FSM_STATE_CONFIGURING:
            case E_SCD_XCON_MGR_FSM_STATE_WAIT_FOR_RUN:
            case E_SCD_XCON_MGR_FSM_STATE_STARTING:
            case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RELEASE_ACK:
                IRIS_LOG_FATAL(("XCONN %lu: XCON_STOPPED event not expected at state %s",
                                    xconnection,
                                    ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));
                break;
        }
    }

    IRIS_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_XconDisconnectedEventHandler(XCONNECTION xconnection,
                                                    XCONN_DISCONNECT_RESULT disconnect_result)
{
    IRIS_LOG_FN_ENTRY("ScdXconMgr_XconDisconnectedEventHandler");

    if (f_scd_xcon_mgr.xconnection == xconnection)
    {
        switch(f_scd_xcon_mgr.state)
        {
            case E_SCD_XCON_MGR_FSM_STATE_FREEING:
            f_scd_xcon_mgr.xconnection = XCONNECTION_INVALID;

            f_scd_xcon_mgr.onid = SCD_XCON_MGR_ONID_INVALID;
            f_scd_xcon_mgr.tsid = SCD_XCON_MGR_TSID_INVALID;
            f_scd_xcon_mgr.service_id = SCD_XCON_MGR_SVCID_INVALID;

            f_scd_xcon_mgr.shared_xcon = XCONNECTION_INVALID;
            f_scd_xcon_mgr.shared_xcon_type = XCONNTYPE_INVALID;

            if (f_scd_xcon_mgr.is_enabled)
            {
                ScdXconMgr_FsmSetState(&f_scd_xcon_mgr, E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES);

                if(SVM_XCON_RESMON_HANDLE_INVALID == f_scd_xcon_mgr.resmon_handle)
                {
                    if(IRIS_IMPL_STATUS_OK != ScdXconMgr_AddMonitor())
                    {
                        IRIS_LOG_ERROR(("ScdXconMgr_AddMonitor() failed"));
                    }
                }

                /* If recheck_opportun_on_free is set, we recheck available
                 * opportunities and services
                 */
                if (f_scd_xcon_mgr.recheck_opportun_on_free == TRUE)
                {
                    ScdXconMgr_OpportunitiesUpdatedHandler(&f_scd_xcon_mgr);
                }

            }
            else
            {
                ScdXconMgr_FsmSetState(&f_scd_xcon_mgr, E_SCD_XCON_MGR_FSM_STATE_DISABLED);
            }
                break;

            case E_SCD_XCON_MGR_FSM_STATE_DISABLED:
            case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES:
            case E_SCD_XCON_MGR_FSM_STATE_CONFIGURING:
            case E_SCD_XCON_MGR_FSM_STATE_STARTING:
            case E_SCD_XCON_MGR_FSM_STATE_RUNNING:
            case E_SCD_XCON_MGR_FSM_STATE_WAIT_FOR_RUN:
            case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RELEASE_ACK:
            case E_SCD_XCON_MGR_FSM_STATE_STOPPING:
                IRIS_LOG_FATAL(("XCONN %lu: XCON_DISCONNECTED event not expected at state %s",
                                    xconnection,
                                    ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));
                break;
        }
    }

    IRIS_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_OpportunitiesUpdatedHandler(SCD_XCON_MGR_CONTEXT *p_this)
{
    SVM_XCON_RESMON_OPPORTUNITY xcon_opportunities[MAX_OPPORTUNITIES];
    ULONG actual_num_opportunities;
    ULONG idx;
    MW_EVENT_REF scd_service_ref = {0};
    BOOLEAN good_scd_service_found = FALSE;
    IRIS_IMPL_STATUS scd_serv_stat = IRIS_IMPL_STATUS_FAILED;
    XCONNECTION shared_with_xcon = XCONNECTION_INVALID;
    XCONNTYPE shared_xcon_type = XCONNTYPE_INVALID;
    uint32_t priority = 0u;
    uint32_t selected_opportunity_priority = 0u;
    bool scdsvc_in_retry_timeout = FALSE;
    uint16_t scd_service_count = 0u;
    uint16_t scd_service_ids_list[IRIS_MAX_SCD_SERVICES_PER_TS] = {0};
    uint16_t svc_idx = 0u;
    ULONG svc_last_fail_time = 0u;
    ULONG earliest_svc_fail_time = 0u;
    bool is_scd_svc_recent_failed = FALSE;
    uint32_t time_since_last_fail = 0u;
    uint32_t curr_time = IRIS_IMPL_UTIL_GetMonotonicTimeInMs();

    IRIS_LOG_FN_ENTRY("ScdXconMgr_OpportunitiesUpdatedHandler");

    f_scd_xcon_mgr.recheck_opportun_on_free = FALSE;

    /* check if resources available and query opportunities */
    if (OK != SVM_XCON_RESMON_GetOpportunities(p_this->resmon_handle,
                                               MAX_OPPORTUNITIES,
                                               xcon_opportunities,
                                               &actual_num_opportunities))
    {
        IRIS_LOG_ERROR(("SVM_XCON_RESMON_GetOpportunities() failed"));
        return;
    }

    for (idx = 0u; idx < actual_num_opportunities; idx++)
    {
        if (ScdXconMgr_CanOpportunityBeUsed(xcon_opportunities[idx].sharing_xcon_type))
        {
            /* Ask dai-sdk if there is a suitable SCD service on the same TS */
            scd_serv_stat = ScdXconMgr_FindSCDServiceHdlr(
                                    xcon_opportunities[idx].service_ref.original_network_id,
                                    xcon_opportunities[idx].service_ref.transport_stream_id,
                                    ARRAY_SIZE(scd_service_ids_list),
                                    scd_service_ids_list,
                                    &scd_service_count);
            if (IRIS_IMPL_STATUS_OK == scd_serv_stat)
            {
                for (svc_idx = 0u; svc_idx < scd_service_count; svc_idx++)
                {
                    IRIS_LOG_MIL(("SCD service [%u %u %u] found on same TS as opportunity with "
                                    "xcon %lu and service_ref [%u %u %u]",
                                    xcon_opportunities[idx].service_ref.original_network_id,
                                    xcon_opportunities[idx].service_ref.transport_stream_id,
                                    scd_service_ids_list[svc_idx],
                                    xcon_opportunities[idx].sharing_xconnection,
                                    xcon_opportunities[idx].service_ref.original_network_id,
                                    xcon_opportunities[idx].service_ref.transport_stream_id,
                                    xcon_opportunities[idx].service_ref.service_id));

                    is_scd_svc_recent_failed = ScdXconMgr_IsSvcLastTryFail(
                                                    xcon_opportunities[idx].service_ref.original_network_id,
                                                    xcon_opportunities[idx].service_ref.transport_stream_id,
                                                    scd_service_ids_list[svc_idx],
                                                    &svc_last_fail_time);

                    time_since_last_fail = curr_time - svc_last_fail_time;

                    /* If a service has failed in the last few minutes (config), we
                       consider it as lower priority compared to other services */
                    if ((is_scd_svc_recent_failed == TRUE) &&
                        (time_since_last_fail < f_cfg.scd_recent_fail_threshold))
                    {
                        IRIS_LOG_MIL(("SCD service [%u %u %u] failed at %lu in last try before %lu ms",
                                        xcon_opportunities[idx].service_ref.original_network_id,
                                        xcon_opportunities[idx].service_ref.transport_stream_id,
                                        scd_service_ids_list[svc_idx],
                                        svc_last_fail_time, time_since_last_fail));

                        if (time_since_last_fail < f_cfg.scd_svc_fail_retry_delay)
                        {
                            scdsvc_in_retry_timeout = TRUE;
                        }
                        else if (FALSE == good_scd_service_found)
                        {
                            if ((shared_with_xcon == XCONNECTION_INVALID)
                                || (svc_last_fail_time < earliest_svc_fail_time)
                                /* If two jobs share always shared service, always priority of Live goes top of other jobs
                                 * In Single tuner job where scd is shared with live and recording is not shared with scd
                                 * in this case need to connect with live job if background recording is ON.
                                 * When Live and REC are running, SCD should share with Live irrespective of failure reason.
                                 * If REC alone running than only we need to Share SCD with recording producer and
                                 * allocate dedicate demux.
                                 */
#ifdef IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL
                                || (XCONNTYPE_LIVE_VIEWING == xcon_opportunities[idx].sharing_xcon_type)
#endif /* IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL */
                               )
                            {
                                earliest_svc_fail_time = svc_last_fail_time;
                                shared_with_xcon = xcon_opportunities[idx].sharing_xconnection;
                                shared_xcon_type = xcon_opportunities[idx].sharing_xcon_type;

                                scd_service_ref.original_network_id =
                                                    xcon_opportunities[idx].service_ref.original_network_id;
                                scd_service_ref.transport_stream_id =
                                                    xcon_opportunities[idx].service_ref.transport_stream_id;
                                scd_service_ref.service_id = (XUSHORT) scd_service_ids_list[svc_idx];
                            }
                        }
                        else
                        {
                            /* Nothing to do as either good service found or SCD
                               service in retry timeout */
                        }
                    }
                    else
                    {
                        /* When there are multiple opportunities, we decide preference/priority
                         * based on the xcon type of the sharing xconnection */
                        priority = ScdXconMgr_GetPriorityOfOpportunity(
                                                    xcon_opportunities[idx].sharing_xcon_type);
                        if ((FALSE == good_scd_service_found) ||
                            (priority > selected_opportunity_priority))
                        {
                            shared_with_xcon = xcon_opportunities[idx].sharing_xconnection;
                            shared_xcon_type = xcon_opportunities[idx].sharing_xcon_type;
                            selected_opportunity_priority = priority;
                            good_scd_service_found = TRUE;

                            scd_service_ref.original_network_id =
                                                xcon_opportunities[idx].service_ref.original_network_id;
                            scd_service_ref.transport_stream_id =
                                                xcon_opportunities[idx].service_ref.transport_stream_id;
                            scd_service_ref.service_id = (XUSHORT) scd_service_ids_list[svc_idx];
                        }
                    }
                }
            }
            else
            {
                IRIS_LOG_MIL(("SCD service not found on same TS as opportunity with "
                                  "xcon %lu and service_ref [%u %u %u]",
                                  xcon_opportunities[idx].sharing_xconnection,
                                  xcon_opportunities[idx].service_ref.original_network_id,
                                  xcon_opportunities[idx].service_ref.transport_stream_id,
                                  xcon_opportunities[idx].service_ref.service_id));
            }
        }
        else
        {
            IRIS_LOG_MIL(("Skipping opportunity: xcon %lu, xcontype %d, service_ref [%u %u %u]",
                              xcon_opportunities[idx].sharing_xconnection,
                              xcon_opportunities[idx].sharing_xcon_type,
                              xcon_opportunities[idx].service_ref.original_network_id,
                              xcon_opportunities[idx].service_ref.transport_stream_id,
                              xcon_opportunities[idx].service_ref.service_id));
        }
    }

    if (shared_with_xcon != XCONNECTION_INVALID)
    {
        ScdXconMgr_CancelRetryTimer(p_this);
        ScdXconMgr_StartXcon(p_this, scd_service_ref, shared_with_xcon,
                             shared_xcon_type);
    }
    else
    {
        /* If some SCD services were not used due to recent failure within retry
           timeout, then set a timer to retry after sometime */
        if (scdsvc_in_retry_timeout)
        {
            ScdXconMgr_SetRetryTimer(p_this);
            ScdXconMgr_NotifyProbeState(p_this,
                                E_SCD_PROBE_STATE_SERVICE_ERROR_RETRY_TIMEOUT);
        }
        else
        {
            if (actual_num_opportunities)
            {
                /* When STB tuned to TS without SCD service, each user job change
                 * and any NIT update will force rechecking of opportunities. So
                 * notify SERVICE_NOT_FOUND only the first time.
                 */
                if (f_scd_xcon_mgr.last_probe_state !=
                                        E_SCD_PROBE_STATE_SERVICE_NOT_FOUND)
                {
                    ScdXconMgr_NotifyProbeState(p_this,
                                    E_SCD_PROBE_STATE_SERVICE_NOT_FOUND);
                }
            }
            else
            {
                ScdXconMgr_NotifyProbeState(p_this,
                                    E_SCD_PROBE_STATE_NO_OPPORTUNITY);
            }
        }
    }

    IRIS_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_EnableHandler(void)
{
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_OK;

    if (TRUE == f_scd_xcon_mgr.is_enabled)
    {
        IRIS_LOG_WARN(("Service Content is already enabled, state %s !!!",
                            ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));
    }
    else
    {
        IRIS_LOG_MIL(("Enabling SCD_XCON_MGR at state %s",
                            ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));

        f_scd_xcon_mgr.is_enabled = TRUE;
        f_scd_xcon_mgr.is_serv_start_notified = FALSE;
        f_scd_xcon_mgr.is_retry_timer_set = FALSE;
        f_scd_xcon_mgr.is_xcon_timeout_timer_set = FALSE;
        f_scd_xcon_mgr.last_probe_state = E_SCD_PROBE_STATE_UNDEF;

        if (E_SCD_XCON_MGR_FSM_STATE_DISABLED == f_scd_xcon_mgr.state)
        {
            ScdXconMgr_FsmSetState(&f_scd_xcon_mgr, E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES);

            IRIS_MPL_DATA_Register_NIT_UpdateListener(IrisImplScdXcon_NitUpdateListenerCb);

            impl_stat = ScdXconMgr_AddMonitor();
            if (!IRIS_SYSTEM_STATUS_IS_OK(impl_stat))
            {
                IRIS_LOG_ERROR(("ScdXconMgr_AddMonitor() failed"));
            }
        }
    }
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_DisableHandler(void)
{
    STATUS core_stat = OK;

    if (FALSE == f_scd_xcon_mgr.is_enabled)
    {
        IRIS_LOG_WARN(("SCD_XCON_MGR is not enabled, state %s !!!",
                            ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));
    }
    else
    {
        IRIS_LOG_MIL(("Disabling SCD_XCON_MGR at state %s",
                            ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));

        f_scd_xcon_mgr.is_enabled = FALSE;

        ScdXconMgr_CancelRetryTimer(&f_scd_xcon_mgr);

        /* Disable monitor before destroying the SCD xconnection so that RESMON does not
            * check for resource availability once SCD xconnection is destroyed */
        core_stat = SVM_XCON_RESMON_RemoveMonitor(f_scd_xcon_mgr.resmon_handle);
        if (OK != core_stat)
        {
            IRIS_LOG_ERROR(("SVM_XCON_RESMON_RemoveMonitor() failed"));
        }

        f_scd_xcon_mgr.resmon_handle = SVM_XCON_RESMON_HANDLE_INVALID;

        if (f_scd_xcon_mgr.state == E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES)
        {
            ScdXconMgr_FsmSetState(&f_scd_xcon_mgr, E_SCD_XCON_MGR_FSM_STATE_DISABLED);
        }
        else
        {
            ScdXconMgr_FreeScdXcon(&f_scd_xcon_mgr,
                            IRIS_DATA_SERV_STOP_REASON_USER_ABORTED);
        }
    }
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_ServiceFailedHandler(IRIS_MPL_TAG mpl_service_tag)
{
    IRIS_LOG_DECLARE_FUNC("ScdXconMgr_ServiceFailedHandler");

    if (f_scd_xcon_mgr.mpl_service_tag == mpl_service_tag)
    {
        switch (f_scd_xcon_mgr.state)
        {
            case E_SCD_XCON_MGR_FSM_STATE_RUNNING:
            case E_SCD_XCON_MGR_FSM_STATE_WAIT_FOR_RUN:
            {
                ScdXconMgr_AddToFailedSvc(f_scd_xcon_mgr.onid,
                                          f_scd_xcon_mgr.tsid,
                                          f_scd_xcon_mgr.service_id);

                /* We want to recheck other opportuntities/services in case there
                   were other SCD services already available in which case we will
                   not get OPPORTUNITIES_UPDATED notification from RESMON */
                f_scd_xcon_mgr.recheck_opportun_on_free = TRUE;

                ScdXconMgr_FreeScdXcon(&f_scd_xcon_mgr,
                                IRIS_DATA_SERV_STOP_REASON_USER_ABORTED);

                break;
            }

            case E_SCD_XCON_MGR_FSM_STATE_DISABLED:
            case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES:
            case E_SCD_XCON_MGR_FSM_STATE_CONFIGURING:
            case E_SCD_XCON_MGR_FSM_STATE_STARTING:
            case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RELEASE_ACK:
            case E_SCD_XCON_MGR_FSM_STATE_STOPPING:
            case E_SCD_XCON_MGR_FSM_STATE_FREEING:
            {
                IRIS_LOG_WARN(("MPL_TAG 0x%08X: SERVICE_FAILURE ignored at state %s",
                                f_scd_xcon_mgr.mpl_service_tag,
                                ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));
                break;
            }
        }
    }
    else
    {
        IRIS_LOG_WARN(("UNKNOWN MPL_TAG 0x%08X", mpl_service_tag));
    }
}

/*---------------------------------------------------------------------------*/
static bool IrisImplScdXcon_IsScdServicePresentInNIT(uint16_t onid, uint16_t tsid,
                                                    uint16_t service_id)
{
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_SCD_NOTFOUND;
    bool is_service_in_nit = false;
    uint16_t scd_service_ids_list_count = 0;
    uint16_t scd_service_info[IRIS_MAX_SCD_SERVICES_PER_TS] = {0};
    uint16_t loop_idx = 0u;

    impl_stat = IRIS_MPL_DATA_API_GetSCDServiceIdsListCount(onid, tsid,
                                                            &scd_service_ids_list_count);
    /*Check if any valid scd service found*/
    if ((scd_service_ids_list_count>0) && (impl_stat == IRIS_IMPL_STATUS_OK))
    {
        impl_stat = IRIS_MPL_DATA_API_GetSCDServiceIdsList(onid, tsid, scd_service_info);
        if (impl_stat == IRIS_IMPL_STATUS_OK)
        {
            /*Check whether active running scd service is in the new list*/
            for (loop_idx = 0; loop_idx < scd_service_ids_list_count; loop_idx++)
            {
                IRIS_LOG_INFO(("#%d-Service_id #%u", loop_idx, scd_service_info[loop_idx]));

                if (scd_service_info[loop_idx] == service_id)
                {
                    /*active service is in the new list so no need to do anything*/
                    IRIS_LOG_INFO(("Active SCD service found in NEW NIT"));
                    is_service_in_nit = true;
                    break;
                }
            }
        }
    }
    else
    {
        IRIS_LOG_INFO(("NIT is not having any SCD service for onid:0x%x tsid:0x%x ",
                        onid, tsid));
    }

    return is_service_in_nit;
}

/*---------------------------------------------------------------------------*/
static void IrisImplScdXcon_NitUpdateHandler(void)
{
    IRIS_LOG_DECLARE_FUNC("IrisImplScdXcon_NitUpdateHandler");

    switch (f_scd_xcon_mgr.state)
    {
        case E_SCD_XCON_MGR_FSM_STATE_CONFIGURING:
        case E_SCD_XCON_MGR_FSM_STATE_STARTING:
        case E_SCD_XCON_MGR_FSM_STATE_RUNNING:
        case E_SCD_XCON_MGR_FSM_STATE_WAIT_FOR_RUN:
        {
            if(!IrisImplScdXcon_IsScdServicePresentInNIT(f_scd_xcon_mgr.onid,
                                                        f_scd_xcon_mgr.tsid,
                                                        f_scd_xcon_mgr.service_id))
            {
                IRIS_LOG_MIL(("XCON %lu: Tuned SCD service [%u %u %u] missing in "
                              "NEW NIT, stopping xconnection",
                              f_scd_xcon_mgr.xconnection,
                              f_scd_xcon_mgr.onid,
                              f_scd_xcon_mgr.tsid,
                              f_scd_xcon_mgr.service_id));

                /* We want to recheck other opportuntities/services in case there
                were other SCD services already available in which case we will
                not get OPPORTUNITIES_UPDATED notification from RESMON */
                f_scd_xcon_mgr.recheck_opportun_on_free = TRUE;

                /* Notify ASDM about service removal and free xconnection */
                ScdXconMgr_FreeScdXcon(&f_scd_xcon_mgr,
                                IRIS_DATA_SERV_STOP_REASON_SERVICE_REMOVED);
            }
            break;
        }

        case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES:
        {
            /* recheck opportunities in case SCD service enabled in existing opportunity */
            ScdXconMgr_OpportunitiesUpdatedHandler(&f_scd_xcon_mgr);
            break;
        }

        case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RELEASE_ACK:
        case E_SCD_XCON_MGR_FSM_STATE_STOPPING:
        case E_SCD_XCON_MGR_FSM_STATE_FREEING:
        {
            /* new opportunities checked in ScdXconMgr_XconDisconnectedEventHandler */
            f_scd_xcon_mgr.recheck_opportun_on_free = TRUE;
            break;
        }

        case E_SCD_XCON_MGR_FSM_STATE_DISABLED:
        {
            IRIS_LOG_WARN(("NIT_UPDATE ignored at state %s",
                            ScdXconMgr_FsmStateToString(f_scd_xcon_mgr.state)));
            break;
        }
    }
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_NotifyServiceTuned(SCD_XCON_MGR_CONTEXT *p_this)
{
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;
    SCD_DATA_STREAM_INFO scd_service_info = {0};

    IRIS_LOG_MIL(("ScdXconMgr_NotifyServiceTuned XCON %u", p_this->xconnection));

    IRIS_IMPL_PES_COLLECTOR_HandleDataXconStart(p_this->xconnection);

    ScdXconMgr_FillScdServInfo(p_this, &scd_service_info);

    impl_stat = IRIS_MPL_DATA_NotifySCDService(&scd_service_info);
    IRIS_CHECK_STATUS_E(impl_stat, "IRIS_MPL_DATA_NotifySCDService() FAILED");
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_NotifyServiceInfoUpdate(SCD_XCON_MGR_CONTEXT *p_this)
{
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;
    SCD_DATA_STREAM_INFO scd_service_info = {0};

    ScdXconMgr_FillScdServInfo(p_this, &scd_service_info);
    scd_service_info.is_pmt_update = true;

    impl_stat = IRIS_MPL_DATA_NotifySCDService(&scd_service_info);
    IRIS_CHECK_STATUS_E(impl_stat, "IRIS_MPL_DATA_NotifySCDService() FAILED");
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_NotifyServiceStopped(SCD_XCON_MGR_CONTEXT *p_this,
                                            const char* p_stop_reason_str)
{
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;

    IRIS_IMPL_PES_COLLECTOR_HandleDataXconStop(p_this->xconnection);

    impl_stat = IRIS_MPL_DATA_NotifySCDServiceStop(p_this->mpl_service_tag,
                                                   p_stop_reason_str);
    IRIS_CHECK_STATUS_E(impl_stat, "IRIS_MPL_DATA_NotifySCDServiceStop() FAILED");
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_FillScdServInfo(SCD_XCON_MGR_CONTEXT *p_this,
                                       SCD_DATA_STREAM_INFO* p_scd_service_info)
{
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;

    p_scd_service_info->m_xconnection = p_this->xconnection;
    p_scd_service_info->onid = p_this->onid;
    p_scd_service_info->tsid = p_this->tsid;
    p_scd_service_info->sid = p_this->service_id;

    p_scd_service_info->num_of_ele_streams = ARRAY_SIZE(p_scd_service_info->es_info);
    impl_stat = ScdXconMgr_GetPmtStreamList(p_this,
                                            p_scd_service_info->es_info,
                                            &p_scd_service_info->num_of_ele_streams);
    IRIS_CHECK_STATUS_E(impl_stat, "IRIS_IMPL_SCD_XCON_GetPmtStreamList() FAILED");

    p_scd_service_info->is_pmt_update = false;
    p_scd_service_info->use_default_service = false;
}

/*---------------------------------------------------------------------------*/
IRIS_IMPL_STATUS ScdXconMgr_GetPmtStreamList(
                                        SCD_XCON_MGR_CONTEXT *p_this,
                                        SCD_DATA_STREAM_ES_INFO *p_scd_es_list,
                                        uint16_t* p_num_pmt_streams)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    MODULE_ES_INFO info[MAX_PES_STREAM_INFO];
    UBYTE num_of_modules = MAX_PES_STREAM_INFO;
    UBYTE i = 0;
    uint8_t pes_stream_count = 0u;
    STATUS api_status = OK;

    IRIS_LOG_FN_ENTRY("ScdXconMgr_GetPmtStreamList");

    if ((NULL != p_scd_es_list) &&
        (NULL != p_num_pmt_streams))
    {
        IRIS_LOG_INFO(("xcon:%u MPL_TAG:%p p_num_pmt_streams:%u",
                        p_this->xconnection, *p_num_pmt_streams));

        api_status = APIGetComponentEsInfo(f_scd_xcon_mgr.xconnection,
                                        ES_COMPONENT_OTHERS, info,
                                        &num_of_modules);
        if (OK == api_status)
        {
            IRIS_LOG_INFO(("num_of_modules available:%u", num_of_modules));

            pes_stream_count = 0u;
            for (i = 0; i < num_of_modules; i++)
            {
                IRIS_LOG_INFO(("idx %u: stream_pid:%u stream_type:%u",
                                   i, info[i].es_pid,
                                   info[i].module_type.es_type));

                if (pes_stream_count < (*p_num_pmt_streams))
                {
                    p_scd_es_list[pes_stream_count].es_pid = info[i].es_pid;
                    p_scd_es_list[pes_stream_count].es_type = info[i].module_type.es_type;
                    pes_stream_count++;
                }
                else
                {
                    IRIS_LOG_ERROR(("Skipping SCD PID %u at idx %u, pes_stream_count %u",
                                        info[i].es_pid, i, pes_stream_count));
                }
            }

            *p_num_pmt_streams = pes_stream_count;
        }
        else
        {
            IRIS_LOG_ERROR(("APIGetComponentEsInfo failed"));
            status = IRIS_IMPL_STATUS_FAILED;
        }
    }
    else
    {
        IRIS_LOG_ERROR(("Invalid param p_scd_es_list:%p p_num_pmt_streams:%p",
                        p_scd_es_list, p_num_pmt_streams));
        status = IRIS_IMPL_STATUS_INVALID_PARAM;
    }

    IRIS_LOG_FN_EXIT(status);
    return status;
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_NotifyProbeState(SCD_XCON_MGR_CONTEXT *p_this,
                                        E_SCD_PROBE_STATE probe_state)
{
    IRIS_LOG_DECLARE_FUNC("ScdXconMgr_NotifyProbeState");

    p_this->last_probe_state = probe_state;

    IRIS_PROBE_IMPL_SCD_STATE(probe_state);
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_SetRetryTimer(SCD_XCON_MGR_CONTEXT *p_this)
{
    STATUS call_stat = NOT_OK;

    IRIS_LOG_DECLARE_FUNC("ScdXconMgr_SetRetryTimer");

    /* NOTE: If there are multiple opportunities and all are failing, we want to
     * retry immediately after configured retry delay from first failure. So we
     * intentionally do not reset the Timer if it is already set.
     */
    if (!p_this->is_retry_timer_set)
    {
        call_stat = APISetTimerCallback(f_cfg.scd_svc_fail_retry_delay,
                                        p_this, ScdXconMgr_RetryTimerCb,
                                        &p_this->retry_timer_id);
        if (OK != call_stat)
        {
            IRIS_LOG_FATAL(("APISetTimerCallback() FAILED"));
        }
        else
        {
            p_this->is_retry_timer_set = TRUE;
        }
    }
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_RetryTimerCb(ULONG timer_id, TAG user_data)
{
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;

    IRIS_LOG_DECLARE_FUNC("ScdXconMgr_RetryTimerCb");

    /* sent message with payload to handle in thread */
    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_SCD_XCON;
    payload.u.scd_xcon_mgr.event_type = E_SCD_XCON_MGR_EVENT_RETRY_TIMEOUT;
    payload.u.scd_xcon_mgr.data.timeout_payload.timer_id = timer_id;
    payload.u.scd_xcon_mgr.data.timeout_payload.user_data = user_data;
    impl_stat = IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
                                        &payload, sizeof(payload));
    if (!IRIS_SYSTEM_STATUS_IS_OK(impl_stat))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEvent(RETRY_TIMEOUT) failed with 0x%08X",
                        impl_stat));
    }
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_RetryTimeoutHandler(ULONG timer_id, TAG user_data)
{
    SCD_XCON_MGR_CONTEXT *p_this = (SCD_XCON_MGR_CONTEXT*) user_data;

    IRIS_LOG_DECLARE_FUNC("ScdXconMgr_RetryTimeoutHandler");

    p_this->is_retry_timer_set = FALSE;

    switch(p_this->state)
    {
        case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES:
            if(p_this->retry_timer_id == timer_id)
            {
                ScdXconMgr_OpportunitiesUpdatedHandler(p_this);
            }
            else
            {
                IRIS_LOG_WARN(("TIMER ID mismatch Exp:%lu Actual:%lu",
                                   p_this->retry_timer_id, timer_id));
            }
            break;

        case E_SCD_XCON_MGR_FSM_STATE_CONFIGURING:
        case E_SCD_XCON_MGR_FSM_STATE_STARTING:
        case E_SCD_XCON_MGR_FSM_STATE_RUNNING:
        case E_SCD_XCON_MGR_FSM_STATE_WAIT_FOR_RUN:
        case E_SCD_XCON_MGR_FSM_STATE_STOPPING:
        case E_SCD_XCON_MGR_FSM_STATE_FREEING:
        case E_SCD_XCON_MGR_FSM_STATE_DISABLED:
        case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RELEASE_ACK:
            IRIS_LOG_WARN(("RETRY_TIMEOUT event ignored at state %s",
                                ScdXconMgr_FsmStateToString(p_this->state)));
            break;
    }
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_CancelRetryTimer(SCD_XCON_MGR_CONTEXT *p_this)
{
    IRIS_LOG_DECLARE_FUNC("ScdXconMgr_CancelRetryTimer");

    if (p_this->is_retry_timer_set)
    {
        if (OK != APIClearTimerCallback(p_this->retry_timer_id))
        {
            IRIS_LOG_WARN(("APIClearTimerCallback() FAILED"));
        }
        p_this->is_retry_timer_set = FALSE;
    }
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_SetXconTimer(SCD_XCON_MGR_CONTEXT *p_this)
{
    STATUS call_stat = NOT_OK;

    IRIS_LOG_DECLARE_FUNC("ScdXconMgr_SetXconTimer");

    if (p_this->is_xcon_timeout_timer_set)
    {
        IRIS_LOG_WARN(("XCON_TIMEOUT timer %lu already set so canceling",
                            p_this->xcon_timer_id));
        ScdXconMgr_CancelXconTimer(p_this);
    }

    call_stat = APISetTimerCallback(f_cfg.scd_xcon_timeout,
                                    p_this, ScdXconMgr_XconTimeoutCb,
                                    &p_this->xcon_timer_id);
    if (OK != call_stat)
    {
        IRIS_LOG_FATAL(("APISetTimerCallback() FAILED"));
    }
    else
    {
        p_this->is_xcon_timeout_timer_set = TRUE;
        IRIS_LOG_INFO(("XCON_TIMEOUT timer set with id %lu at TimeMs %lu",
                            p_this->xcon_timer_id,
                            IRIS_IMPL_UTIL_GetMonotonicTimeInMs()));
    }
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_XconTimeoutCb(ULONG timer_id, TAG user_data)
{
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;

    IRIS_LOG_DECLARE_FUNC("ScdXconMgr_XconTimeoutCb");

    IRIS_LOG_INFO(("XCON_TIMEOUT timer callback for id %lu at TimeMs %lu",
                        timer_id, IRIS_IMPL_UTIL_GetMonotonicTimeInMs()));

    /* sent message with payload to handle in thread */
    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_SCD_XCON;
    payload.u.scd_xcon_mgr.event_type = E_SCD_XCON_MGR_EVENT_XCON_TIMEOUT;
    payload.u.scd_xcon_mgr.data.timeout_payload.timer_id = timer_id;
    payload.u.scd_xcon_mgr.data.timeout_payload.user_data = user_data;
    impl_stat = IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
                                        &payload, sizeof(payload));
    if (!IRIS_SYSTEM_STATUS_IS_OK(impl_stat))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEvent(XCON_TIMEOUT) failed with 0x%08X",
                        impl_stat));
    }
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_XconTimeoutHandler(ULONG timer_id, TAG user_data)
{
    SCD_XCON_MGR_CONTEXT *p_this = (SCD_XCON_MGR_CONTEXT*) user_data;

    IRIS_LOG_DECLARE_FUNC("ScdXconMgr_XconTimeoutHandler");

    if (p_this->is_xcon_timeout_timer_set && (p_this->xcon_timer_id == timer_id))
    {
        p_this->is_xcon_timeout_timer_set = FALSE;

        switch(p_this->state)
        {
            case E_SCD_XCON_MGR_FSM_STATE_CONFIGURING:
            case E_SCD_XCON_MGR_FSM_STATE_STARTING:
            {
                IRIS_LOG_WARN(("XCON_TIMEOUT for XCON %lu at state %s",
                                    p_this->xconnection,
                                    ScdXconMgr_FsmStateToString(p_this->state)));

                if (p_this->state == E_SCD_XCON_MGR_FSM_STATE_CONFIGURING)
                {
                    ScdXconMgr_NotifyProbeState(&f_scd_xcon_mgr,
                                        E_SCD_PROBE_STATE_XCON_CONFIG_FAILED);
                }
                else
                {
                    ScdXconMgr_NotifyProbeState(&f_scd_xcon_mgr,
                                            E_SCD_PROBE_STATE_XCON_RUN_FAILED);
                }

                ScdXconMgr_AddToFailedSvc(p_this->onid, p_this->tsid,
                                        p_this->service_id);

                /* We want to recheck other opportuntities/services in case there
                were other SCD services already available in which case we will
                not get OPPORTUNITIES_UPDATED notification from RESMON */
                p_this->recheck_opportun_on_free = TRUE;

                ScdXconMgr_FreeScdXcon(p_this,
                                IRIS_DATA_SERV_STOP_REASON_USER_ABORTED);

                break;
            }

            case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RESOURCES:
            case E_SCD_XCON_MGR_FSM_STATE_RUNNING:
            case E_SCD_XCON_MGR_FSM_STATE_WAIT_FOR_RUN:
            case E_SCD_XCON_MGR_FSM_STATE_STOPPING:
            case E_SCD_XCON_MGR_FSM_STATE_FREEING:
            case E_SCD_XCON_MGR_FSM_STATE_DISABLED:
            case E_SCD_XCON_MGR_FSM_STATE_WAITING_FOR_RELEASE_ACK:
                IRIS_LOG_WARN(("XCON_TIMEOUT event ignored at state %s",
                                    ScdXconMgr_FsmStateToString(p_this->state)));
                break;
        }
    }
    else
    {
        IRIS_LOG_WARN(("TIMER ID mismatch Exp:%lu Actual:%lu",
                            p_this->xcon_timer_id, timer_id));
    }
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_CancelXconTimer(SCD_XCON_MGR_CONTEXT *p_this)
{
    IRIS_LOG_DECLARE_FUNC("ScdXconMgr_CancelXconTimer");

    if (p_this->is_xcon_timeout_timer_set)
    {
        IRIS_LOG_INFO(("XCON_TIMEOUT timer cancel for id %lu at TimeMs %lu",
                            p_this->xcon_timer_id,
                            IRIS_IMPL_UTIL_GetMonotonicTimeInMs()));

        if (OK != APIClearTimerCallback(p_this->xcon_timer_id))
        {
            IRIS_LOG_WARN(("APIClearTimerCallback() FAILED"));
        }
        p_this->is_xcon_timeout_timer_set = FALSE;
    }

}

/*---------------------------------------------------------------------------*/
static bool ScdXconMgr_CanOpportunityBeUsed(XCONNTYPE opportunity_xcon_type)
{
    switch (opportunity_xcon_type)
    {
        case XCONNTYPE_NULL_CONSUMER:
            return f_cfg.enable_nullcons_scd;

        case XCONNTYPE_SCHEDULED_RECORD:
            return f_cfg.enable_record_scd;

        case XCONNTYPE_LIVE_VIEWING:
        default:
            return TRUE;
    }
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_AddToFailedSvc(uint16_t onid, uint16_t tsid, uint16_t svcid)
{
    uint16_t idx = 0u;
    uint16_t free_idx = SCD_RECENT_FAIL_LIST_SIZE;
    uint16_t earliest_idx = SCD_RECENT_FAIL_LIST_SIZE;
    uint32_t curr_time = IRIS_IMPL_UTIL_GetMonotonicTimeInMs();
    uint32_t earliest_time = curr_time;

    IRIS_LOG_DECLARE_FUNC("ScdXconMgr_AddToFailedSvc");

    /* find a free entry and an existing entry for same service */
    for (idx = 0u; idx < SCD_RECENT_FAIL_LIST_SIZE; idx++)
    {
        if (f_failed_services[idx].svcid != SCD_XCON_MGR_SVCID_INVALID)
        {
            if ((f_failed_services[idx].onid == onid) &&
                (f_failed_services[idx].tsid == tsid) &&
                (f_failed_services[idx].svcid == svcid))
            {
                break;
            }

            if (f_failed_services[idx].failure_time <= earliest_time)
            {
                earliest_time = f_failed_services[idx].failure_time;
                earliest_idx = idx;
            }
        }
        else
        {
            if (free_idx == SCD_RECENT_FAIL_LIST_SIZE)
            {
                free_idx = idx;
            }
        }
    }

    /* If there is no existing entry for service, use free entry */
    if (idx == SCD_RECENT_FAIL_LIST_SIZE)
    {
        idx = free_idx;
    }

    /* If there are no free entries, replace earliest failed service entry */
    if (idx == SCD_RECENT_FAIL_LIST_SIZE)
    {
        IRIS_LOG_WARN(("idx %u: Replacing earliest failed service [%u %u %u]",
                            earliest_idx,
                            f_failed_services[earliest_idx].onid,
                            f_failed_services[earliest_idx].tsid,
                            f_failed_services[earliest_idx].svcid));
        idx = earliest_idx;
    }

    if (idx < SCD_RECENT_FAIL_LIST_SIZE)
    {
        f_failed_services[idx].onid = onid;
        f_failed_services[idx].tsid = tsid;
        f_failed_services[idx].svcid = svcid;
        f_failed_services[idx].failure_time = curr_time;

        IRIS_LOG_WARN(("idx %u: SCD service [%u %u %u] failed at time %lu",
                            idx, onid, tsid, svcid,
                            f_failed_services[idx].failure_time));
    }
    else
    {
        IRIS_LOG_FATAL(("No free entry for failed SCD service [%u %u %u]",
                            onid, tsid, svcid));
    }
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_RemFromFailedSvc(uint16_t onid, uint16_t tsid, uint16_t svcid)
{
    uint16_t idx = 0u;

    IRIS_LOG_DECLARE_FUNC("ScdXconMgr_RemFromFailedSvc");

    for (idx = 0u; idx < SCD_RECENT_FAIL_LIST_SIZE; idx++)
    {
        if ((f_failed_services[idx].onid == onid) &&
            (f_failed_services[idx].tsid == tsid) &&
            (f_failed_services[idx].svcid == svcid))
        {
            IRIS_LOG_WARN(("idx %u: SCD service [%u %u %u] failed at time %lu is now OK",
                               idx, onid, tsid, svcid,
                               f_failed_services[idx].failure_time));

            f_failed_services[idx].onid = SCD_XCON_MGR_ONID_INVALID;
            f_failed_services[idx].tsid = SCD_XCON_MGR_TSID_INVALID;
            f_failed_services[idx].svcid = SCD_XCON_MGR_SVCID_INVALID;
            f_failed_services[idx].failure_time = 0u;
            break;
        }
    }
}

/*---------------------------------------------------------------------------*/
static bool ScdXconMgr_IsSvcLastTryFail(uint16_t onid, uint16_t tsid, uint16_t svcid,
                                        ULONG *p_svc_last_fail_time)
{
    uint16_t idx = 0u;

    *p_svc_last_fail_time = 0u;

    for (idx = 0u; idx < SCD_RECENT_FAIL_LIST_SIZE; idx++)
    {
        if ((f_failed_services[idx].onid == onid) &&
            (f_failed_services[idx].tsid == tsid) &&
            (f_failed_services[idx].svcid == svcid))
        {
            *p_svc_last_fail_time = f_failed_services[idx].failure_time;
            return TRUE;
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Get priority/preference associated with given opportunity xcon.
 *        Higher the returned value, higher the priority/prefernce for the
 *        given xcon type. Below is the reasoning for given preference,
 *
 *        * Enhanced NULL_CONSUMER - highest priority since it is only freed
 *                                   if there is no other TUNER
 *        * LIVE                   - preferred over record to avoid disconnect
 *                                   just before or during DWR reception
 *        * RECORD                 - will be more stable than legacy NULL_CONS
 *        * Legacy NULL_CONSUMER   - low priority since it gets dropped when
 *                                   LIVE starts even if there is a free TUNER
 *
 * @param[in] opportunity_xcon_type - XCON type of opportunity
 *
 * @return priority of given xconnection type.
 */
static uint32_t ScdXconMgr_GetPriorityOfOpportunity(XCONNTYPE opportunity_xcon_type)
{
    IRIS_LOG_DECLARE_FUNC("ScdXconMgr_GetPriorityOfOpportunity");

    switch (opportunity_xcon_type)
    {
        case XCONNTYPE_NULL_CONSUMER:
#ifdef COMMON_XCONNECTION_ENHANCEMENT
            /* Enhanced NULL CONSUMER has highest priority */
            return 99u;
#else
            /* Legacy NULL CONSUMER has lower priority than LIVE and RECORD */
            return 1u;
#endif

        /* Recording is higher priority than legacy NULL CONSUMER */
        case XCONNTYPE_SCHEDULED_RECORD:
            return 2u;

        /* LIVE is higher priority than everything except enhanced NULL CONSUMER */
        case XCONNTYPE_LIVE_VIEWING:
            return 3u;

        /* All others are lowest priority */
        default:
            IRIS_LOG_WARN(("Unhandled xcon type %d", opportunity_xcon_type));
            return 0u;
    }
}

/*---------------------------------------------------------------------------*/
static void ScdXconMgr_BootupScdDelayTimeoutCb(ULONG timer_id, TAG user_data)
{
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;

    IRIS_LOG_DECLARE_FUNC("ScdXconMgr_BootupScdDelayTimeoutCb");

    f_scd_bootup_timer_set = FALSE;

    IRIS_LOG_MIL(("Starting scd after %d ms from boot", f_cfg.scd_boot_idle_time_ms));

    /* sent message to handle in thread */
    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_SCD_XCON;
    payload.u.scd_xcon_mgr.event_type = E_SCD_XCON_MGR_EVENT_ENABLE_CONTEXT;
    impl_stat = IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
                                        &payload, sizeof(payload));
    if (!IRIS_SYSTEM_STATUS_IS_OK(impl_stat))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEvent() failed with 0x%08X", impl_stat));
    }
}

/*---------------------------------------------------------------------------*/
static E_IRIS_MPL_PROBE_XCON_TYPE IrisDataImpl_CoreXconTypeToProbeXconType(
                                                    XCONNTYPE core_xcon_type)
{
    switch (core_xcon_type)
    {
        case XCONNTYPE_NULL_CONSUMER:
            return E_IRIS_MPL_PROBE_XCON_TYPE_NULLCONS;
        case XCONNTYPE_SCHEDULED_RECORD:
            return E_IRIS_MPL_PROBE_XCON_TYPE_RECORD;
        case XCONNTYPE_LIVE_VIEWING:
            return E_IRIS_MPL_PROBE_XCON_TYPE_LIVE;
        default:
            return E_IRIS_MPL_PROBE_XCON_TYPE_UNDEF;
    }
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS ScdXconMgr_ReadConfig(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    SYSTEM_STATUS sys_stat = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    IRIS_LOG_FN_ENTRY("ScdXconMgr_ReadConfig");

    sys_stat = SYSTEMCONFIG_OpenFile(IRIS_IMPL_CONFIG_FILENAME,
                                     &cfg_file_handle);
    if (!SYSTEM_STATUS_IS_OK(sys_stat))
    {
        IRIS_LOG_ERROR(("SYSTEMCONFIG_OpenFile FAILED, status=0x%08X", sys_stat));
    }
    else
    {
        sys_stat = SYSTEMCONFIG_GetBooleanValue(cfg_file_handle,
                                                "SCD_XCON_MGR",
                                                "ENABLE_NULLCONS_BASED_SCD",
                                                &f_cfg.enable_nullcons_scd);
        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetBooleanValue FAILED, status=0x%08X", sys_stat));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetBooleanValue(
                                                cfg_file_handle,
                                                "SCD_XCON_MGR",
                                                "ENABLE_RECORD_BASED_SCD",
                                                &f_cfg.enable_record_scd)))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetBooleanValue() FAILED"));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(
                                                cfg_file_handle,
                                                "IRIS_MPL_SCD",
                                                "SCD_SVC_FAIL_RETRY_DELAY",
                                                &f_cfg.scd_svc_fail_retry_delay)))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() FAILED"));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(
                                                cfg_file_handle,
                                                "IRIS_MPL_SCD",
                                                "SCD_RECENT_FAIL_THRESHOLD",
                                                &f_cfg.scd_recent_fail_threshold)))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() FAILED"));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(
                                                cfg_file_handle,
                                                "SCD_XCON_MGR",
                                                "SCD_XCON_CONFIG_RUN_TIMEOUT",
                                                &f_cfg.scd_xcon_timeout)))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() FAILED"));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetBooleanValue(
                                                cfg_file_handle,
                                                "SCD_XCON_MGR_FIXED_SERVICE",
                                                "USE_SERVICE_INFO_FROM_CFG",
                                                &f_cfg.use_serv_info_from_cfg)))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetBooleanValue() FAILED"));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(
                                                cfg_file_handle,
                                                "SCD_XCON_MGR_FIXED_SERVICE",
                                                "SCD_ONID",
                                                &f_cfg.scd_original_network_id)))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() FAILED"));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(
                                                cfg_file_handle,
                                                "SCD_XCON_MGR_FIXED_SERVICE",
                                                "SCD_TSID",
                                                &f_cfg.scd_transport_stream_id)))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() FAILED"));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(
                                                cfg_file_handle,
                                                "SCD_XCON_MGR_FIXED_SERVICE",
                                                "SCD_SERVICE_ID",
                                                &f_cfg.scd_service_id)))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() FAILED"));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(
                                                cfg_file_handle,
                                                "SCD_XCON_MGR_FIXED_SERVICE",
                                                "DEFAULT_SCD_SERVICE_PID",
                                                &f_cfg.scd_default_tspid)))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() FAILED"));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(
                                                cfg_file_handle,
                                                "IRIS_MPL_SCD",
                                                "SCD_BOOT_IDLE_TIME_MS",
                                                &f_cfg.scd_boot_idle_time_ms)))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() FAILED"));
        }
        else
        {
            if (f_cfg.use_serv_info_from_cfg)
            {
                IRIS_LOG_MIL(("FIXED_SERVICE_FROM_CFG: DEFAULT_SCD_SERVICE_PID %u, "
                            "SCD_ONID %u, SCD_TSID %u, SCD_SERVICE_ID %u",
                            f_cfg.scd_default_tspid,
                            f_cfg.scd_original_network_id,
                            f_cfg.scd_transport_stream_id,
                            f_cfg.scd_service_id));
            }

            IRIS_LOG_MIL(("ENABLE_NULLCONS_BASED_SCD: %s, ENABLE_RECORD_BASED_SCD: %s,"
                        " SCD_SVC_FAIL_RETRY_DELAY: %u ms, SCD_RECENT_FAIL_THRESHOLD: %u ms,"
                        "SCD_XCON_CONFIG_RUN_TIMEOUT: %u ms, SCD_BOOT_IDLE_TIME_MS %u",
                        f_cfg.enable_nullcons_scd ? "true" : "false",
                        f_cfg.enable_record_scd ? "true" : "false",
                        f_cfg.scd_svc_fail_retry_delay,
                        f_cfg.scd_recent_fail_threshold,
                        f_cfg.scd_xcon_timeout,
                        f_cfg.scd_boot_idle_time_ms));

            ret_stat = IRIS_IMPL_STATUS_OK;
        }

        sys_stat = SYSTEMCONFIG_CloseFile(cfg_file_handle);
        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_CloseFile FAILED, status=0x%08X", sys_stat));
        }
    }

    IRIS_LOG_FN_EXIT(ret_stat);
    return ret_stat;
}

/* EOF */
