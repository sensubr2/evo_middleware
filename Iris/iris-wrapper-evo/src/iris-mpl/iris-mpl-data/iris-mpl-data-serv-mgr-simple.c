/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : IRIS-MPL-DATA-PES
*  File Name           : iris-mpl-data-serv-mgr-simple.c
*  Author              : Suresh Kumar
*  Originated          :
*
*  Description         : Implementation of SCD running along with live/NULL xconnection implementation
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */

/* External dependencies */
#include "type.h"
#include <string.h>
#include "malloc.h"

#include "iris-impl-types.h"
#include "iris-impl-common.h"
#include "iris-mpl-data-internal.h"
#include "iris-mpl-event.h"

#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_internal.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemconfig.h"   /* For SYSTEMCONFIG_* */

#include "iris-impl-util-circular-buffer.h"
#include "iris-mpl-data-impl.h"
#include "iris-impl-util-mem.h"
#include "iris-impl-util-thread.h"
#include "iris-mpl-data-serv-disc.h"
#include "iris-mpl-data-serv-api.h"
#include "iris-data-impl-serv-mgr.h"
#include "iris-data-impl-pes-collector.h"
#include "iris-data-impl.h"
#include "iris-impl-util-time-utils.h"
#include "iris-mpl-infra-probe-impl.h"


/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_DATA_CONFIG_FILENAME       "iris_impl.cfg"

#define DIAG_SEGMENT_NAME               "MPL_DATA"

#define INVALID_FILTER_HANDLE              -1
#define IRIS_INVALID_TAG                   0xFFFF
#define PMT_TABLE_ID                       (0x02)
#define IRIS_BITS_IN_PROGRAM_INFO_LENGTH   12 /* bits */
#define IRIS_BITS_IN_ES_INFO_LENGTH        12 /* bits */
#define IRIS_BITS_IN_PID                   13 /* bits */
#define IRIS_BYTE_OFFSET                   256
#define IRIS_LEN_SEC_START                 3
#define IRIS_PMT_SECTION_LENGTH_OFFSET     1
#define IRIS_SIZEOF_CRC_32                 4 /* bytes */
#define IRIS_GET_12BIT(p_byte)             (USHORT)((USHORT)(*(p_byte) & 0x0F) << 8 | *(p_byte+1))
#define IRIS_GET_USHORT(p_byte)            (USHORT)((USHORT)*(p_byte) << 8 | *(p_byte+1))
#define IRIS_MASK(num_bits)                 ~(-1 << num_bits)
#define IRIS_TRIM_USHORT(p_byte, num_bits) (IRIS_GET_USHORT(p_byte) & IRIS_MASK(num_bits))
#define GET_12BIT(p_byte)                  (USHORT)((USHORT)(*(p_byte) & 0x0F) << 8 | *(p_byte+1))

#define IRIS_MAX_XCONN_SUPPORTED 2*2 /*1- NULL 1-Live*/
#define IRIS_RECENT_FAIL_LIST_SIZE  (20u)

typedef struct _IRIS_ACTIVE_SCD_INFO {
    uint16_t       serviceid;
    uint16_t       onid;
    uint16_t       tsid;
    XCONNECTION    xconnection;
    XCONNTYPE      xconn_type;
    HANDLE         pmt_handle;
    uint16_t       scd_service_list_count;
    TIMER_HANDLE   scd_restart_timer_handle;
    uint16_t       scd_service_info[IRIS_MAX_SCD_SERVICES_PER_TS];
} IRIS_ACTIVE_SCD_INFO;

typedef struct _IRIS_PROGRAM_MAP_SECTION_HEADER
{
    UBYTE table_id[1];
    UBYTE section_length[2];
    UBYTE program_number[2];
    UBYTE version_number[1];
    UBYTE section_number[1];
    UBYTE last_section_number;
    UBYTE PCR_PID[2];
    UBYTE program_info_length[2];
    UBYTE outer_descriptors[1];
} IRIS_PROGRAM_MAP_SECTION_HEADER;

typedef struct _IRIS_ES_INFO
{
    UBYTE stream_type;
    UBYTE elementary_PID[2];
    UBYTE length[2];
    UBYTE descriptors[1];
} IRIS_ES_INFO;

typedef struct _IRIS_ACTIVE_NULL_CONN_INFO {
    uint16_t       onid;
    uint16_t       tsid;
    XCONNECTION    xconnection;
    bool is_active;
} IRIS_ACTIVE_NULL_CONN_INFO;

typedef struct _IRIS_ACTIVE_XCON_INFO {
    XCONNECTION         m_xconnection;
    XCONNTYPE           m_xconn_type;
    /* DVB Triplet */
    uint16_t            m_onid; /* DVB Original Network ID of tuned service */
    uint16_t            m_tsid; /* DVB Transport Stream ID of tuned service */
    uint16_t            m_sid;  /* DVB Service ID of tuned service */

}IRIS_ACTIVE_XCON_INFO;

typedef struct _IRIS_FAILED_SCD_SERVICE {
    uint16_t    tsid;
    uint16_t    onid;
    uint16_t    svcid;
    uint32_t    failure_time;
} IRIS_FAILED_SCD_SERVICE;

typedef struct _SIMPLE_MODULE_CONFIG {
    bool            m_use_default_scd_stream;
    bool            m_use_default_tms_stream;
    uint32_t        m_default_scd_pid;
    uint32_t        m_default_tms_pid;
    uint32_t        m_scd_restart_timeout_in_ms;
    uint32_t        m_scd_svc_fail_retry_delay;
    uint32_t        m_scd_recent_fail_threshold;
} SIMPLE_MODULE_CONFIG;


/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
extern IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_MPL_DATA_logging_id;

static IRIS_ACTIVE_SCD_INFO f_active_scd_info ={IRIS_INVALID_TAG,IRIS_INVALID_TAG,IRIS_INVALID_TAG,0,XCONNTYPE_INVALID,NULL,0,TIMER_HANDLE_INVALID,{0}};
static IRIS_ACTIVE_NULL_CONN_INFO f_active_null_conn_info = {IRIS_INVALID_TAG,IRIS_INVALID_TAG,0,FALSE};
static IRIS_ACTIVE_XCON_INFO f_active_xcon_info[IRIS_MAX_XCONN_SUPPORTED] = {{0}};

/* list of recently failed SCD services to help select alternate services
   on further tries or backoff before retry */
static IRIS_FAILED_SCD_SERVICE f_failed_services[IRIS_RECENT_FAIL_LIST_SIZE];
static TIMER_HANDLE f_retry_timer_handle = TIMER_HANDLE_INVALID;   /* for retrying after backoff in case of service failure */
static SIMPLE_MODULE_CONFIG    f_iris_pes_config;
extern IRIS_MPL_DATA_PES_PARAMS f_iris_data_pes_params;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

static IRIS_MPL_STATUS IRIS_MPL_DATA_HandleXconnectionRun(IRIS_MPL_TAG xconnection,IRIS_MPL_TAG xconn_type,uint16_t onid,uint16_t tsid,uint16_t sid,bool iswait);
static IRIS_MPL_STATUS IRIS_MPL_DATA_HandleXconnectionStop(IRIS_MPL_TAG xconnection);

static void Iris_Mpl_Data_HandleSCDStart(XCONNECTION xconnection,XCONNTYPE xconn_type,uint16_t onid,uint16_t tsid,uint16_t sid);
static void Iris_Mpl_Data_HandleSCDStop(XCONNECTION xconnection);
static void Iris_Mpl_Data_StartSCDForXconnection(XCONNECTION xconnection,uint16_t onid,uint16_t tsid ,uint16_t sid);
static void Iris_Mpl_Data_StopSCDForXconnection(XCONNECTION xconnection);

static void Iris_Mpl_Data_NitUpdateListener(void);
static void Iris_Mpl_Data_HandleNewPMTReceived(HANDLE pmt_handle,UBYTE* p_program_map_section);
static void Iris_Mpl_Data_HandleNewNITReceived(void);
static void Iris_Mpl_Data_FindSCDServiceHdlr(XCONNECTION xconnection,uint16_t onid,uint16_t tsid);
static void Iris_Mpl_Data_ResetActiveSCDInfo(void);
static HANDLE Iris_Mpl_Data_RequestPMTSection(XCONNECTION xconnection,uint16_t service_id);
static void Iris_Mpl_Data_HandleSCDChangeinNIT(uint16_t scd_service_ids_list_count);
static void Iris_Mpl_Data_ParsePMT(UBYTE *p_program_map_section, MODULE_ES_INFO* info, UBYTE *num_of_modules );
static IRIS_IMPL_STATUS IrisWrap_GetSCDServiceList(uint16_t onid,uint16_t tsid,uint16_t *scd_service_ids_list_count,uint16_t *scd_service_ids);

static void IrisWrap_SetScdRestartTimer(void);
static void IrisWrap_CancelScdRestartTimer(void);
static void Iris_Mpl_Data_RestartSCD(void);
static void IrisWrap_ScdRestartTimerCB(TIMER_HANDLE timer_handle,
                                                    void *p_user_data);

static IRIS_ACTIVE_XCON_INFO* IrisWrapData_GetInfoByXcon(XCONNECTION xconnection);

static void Iris_Mpl_Data_DataProcessingStatusHandler(XCONNECTION live_xconnection);
static void Iris_Mpl_Data_RetryTimeoutHandler(TIMER_HANDLE timer_handle, void *p_user_data);

static void Iris_Mpl_Data_RetryTimerCb(TIMER_HANDLE timer_handle, void *p_user_data);

static void IRIS_MPL_DATA_XconEventCb(E_XCONN_DAI_SESSION_EVENT event,
                                            XCONN_DAI_SESSION_EVENT_DATA data);

static IRIS_IMPL_STATUS Iris_Mpl_Data_SimpleReadConfig(void);

static void IRIS_MPL_DATA_PesServMgrInitialisation(void);
static void IRIS_MPL_DATA_AddToFailedSvc(uint16_t onid, uint16_t tsid, uint16_t svcid);
static void IRIS_MPL_DATA_RemFromFailedSvc(uint16_t onid, uint16_t tsid, uint16_t svcid);
static bool IRIS_MPL_DATA_IsSvcLastTryFail(uint16_t onid, uint16_t tsid, uint16_t svcid,
                                    uint32_t *p_svc_last_fail_time);
static void IRIS_MPL_DATA_SetRetryTimer(XCONNECTION live_xconnection,
                                 uint32_t scd_svc_fail_retry_delay);

static void IRIS_MPL_DATA_CancelRetryTimer(void);

static E_IRIS_MPL_PROBE_XCON_TYPE IrisDataImpl_CoreXconTypeToProbeXconType(
                                                    XCONNTYPE core_xcon_type);

static IRIS_IMPL_STATUS Iris_Mpl_InitialiseServMgr(void);
static IRIS_IMPL_STATUS Iris_Mpl_TermServMgr(void);
/*============================================================================*/

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_SimpleReadConfig
 *****************************************************************************/
 /*!
 *  \brief         reading scd specific configurations
 *
 * \param[in]
 *
 * \return        Returns status
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_Data_SimpleReadConfig(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;
    SYSTEM_STATUS sys_stat = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE config_handle = SYSTEMCONFIG_HANDLE_INVALID;

    sys_stat = SYSTEMCONFIG_OpenFile(IRIS_DATA_CONFIG_FILENAME, &config_handle);
    if (!SYSTEM_STATUS_IS_OK(sys_stat))
    {
        IRIS_LOG_ERROR(("SYSTEMCONFIG_OpenFile() FAILED, status 0x%08X",
                        sys_stat));
    }
    else
    {

        sys_stat = SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                "IRIS_MPL_SCD",
                                                "IRIS_USE_DEFAULT_SCD_PID",
                                                (bool *)&f_iris_pes_config.m_use_default_scd_stream );
        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetBooleanValue(IRIS_USE_DEFAULT_SCD_PID) "
                             "FAILED, status 0x%08X", sys_stat));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                            "IRIS_MPL_SCD",
                                                            "IRIS_SCD_SERV_DEFAULT_PID",
                                                            &f_iris_pes_config.m_default_scd_pid)))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue(IRIS_SCD_SERV_DEFAULT_PID) FAILED"));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                "IRIS_MPL_SCD",
                                                "IRIS_USE_DEFAULT_TMS_PID",
                                                (bool *)&f_iris_pes_config.m_use_default_tms_stream )))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetBooleanValue(IRIS_USE_DEFAULT_TMS_PID) "
                             "FAILED, status 0x%08X", sys_stat));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                            "IRIS_MPL_SCD",
                                                            "IRIS_TMS_DEFAULT_PID",
                                                            &f_iris_pes_config.m_default_tms_pid)))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue(IRIS_TMS_DEFAULT_PID) FAILED"));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                            "IRIS_MPL_SCD",
                                                            "IRIS_SCD_RESTART_TIMEOUT",
                                                            &f_iris_pes_config.m_scd_restart_timeout_in_ms)))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue(IRIS_SCD_RESTART_TIMEOUT) FAILED"));
        }

        sys_stat = SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                "IRIS_MPL_SCD",
                                                "SCD_SVC_FAIL_RETRY_DELAY",
                                                &f_iris_pes_config.m_scd_svc_fail_retry_delay);
        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue(SCD_SVC_FAIL_RETRY_DELAY) FAILED"));
        }

        sys_stat = SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                "IRIS_MPL_SCD",
                                                "SCD_RECENT_FAIL_THRESHOLD",
                                                &f_iris_pes_config.m_scd_recent_fail_threshold);
        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue(SCD_RECENT_FAIL_THRESHOLD) FAILED"));
        }

        IRIS_LOG_MIL(("IRIS_USE_DEFAULT_SCD_PID: %s IRIS_SCD_SERV_DEFAULT_PID %u IRIS_USE_DEFAULT_TMS_PID: %s TMS_DEFAULT_PID %u ",
                    (f_iris_pes_config.m_use_default_scd_stream ? "TRUE":"FALSE"),
                    f_iris_pes_config.m_default_scd_pid,
                    (f_iris_pes_config.m_use_default_tms_stream ? "TRUE":"FALSE"),
                    f_iris_pes_config.m_default_tms_pid,
                    f_iris_pes_config.m_scd_svc_fail_retry_delay,
                    f_iris_pes_config.m_scd_recent_fail_threshold ));

        sys_stat = SYSTEMCONFIG_CloseFile(config_handle);
        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_CloseFile() FAILED, status 0x%08X",
                            sys_stat));
            ret_stat = IRIS_IMPL_STATUS_FAILED;
        }
    }

    return ret_stat;
}

/******************************************************************************
 *  Function Name : Iris_Mpl_InitialiseServMgr
 *****************************************************************************/
 /*!
 *  \brief         Handles all initialisation of service manager simple
 *
 *
 *  \return
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_InitialiseServMgr(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_FAILED;
    IRIS_MPL_DATA_Register_NIT_UpdateListener(Iris_Mpl_Data_NitUpdateListener);

    /* Read IRIS Data related configuration */
    status = Iris_Mpl_Data_SimpleReadConfig();
    if( status != IRIS_IMPL_STATUS_OK )
    {
        IRIS_LOG_ERROR(("Iris_Mpl_Data_SimpleReadConfig Failed %u", status ));
    }
    else if(IRIS_IMPL_STATUS_OK != IrisMplEvent_RegisterXconEventClientCB(IRIS_MPL_DATA_XconEventCb))
    {
        IRIS_LOG_ERROR(("IrisMplEvent_RegisterXconEventClientCB Failed"));
        status = IRIS_IMPL_STATUS_FAILED;
    }

    IRIS_MPL_DATA_PesServMgrInitialisation();
    return status;
}

/******************************************************************************
 *  Function Name : Iris_Mpl_TermServMgr
 *****************************************************************************/
 /*!
 *  \brief         Handles Termination of service manager simple
 *
 *
 *  \return
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_TermServMgr(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    if(IRIS_IMPL_STATUS_OK != IrisMplEvent_UnRegisterXconEventClientCB(IRIS_MPL_DATA_XconEventCb))
    {
        status = IRIS_IMPL_STATUS_FAILED;
        IRIS_LOG_ERROR(("IrisMplEvent_UnRegisterXconEventClientCB Failed"));
    }
    return status;
}

/******************************************************************************
 *  Function Name : Iris_Mpl_DataSCDHandler
 *****************************************************************************/
 /*!
 *  \brief         Handles all simple method scd notifications
 *
 *
 *  \return
 *
 *****************************************************************************/
void Iris_Mpl_DataSCDHandler(IRIS_PES_THREAD_EVENT_PAYLOAD *payload,int32_t *p_poll_timeout)
{
    switch(payload->event_type)
    {
        case E_IRIS_MPL_DATA_EVENT_TYPE_PMT_CB_RECIEVED:
        {
            Iris_Mpl_Data_HandleNewPMTReceived(payload->u.scd_payload.pmt_handle,
                                               payload->u.scd_payload.p_program_map_section);
        }
        break;
        case E_IRIS_MPL_DATA_EVENT_TYPE_SCD_START:
        {
            IRIS_LOG_INFO(("SCD Start: xconn:%x xconntype:%d onid:%x tsid:%x",payload->u.scd_payload.xconnection,
                payload->u.scd_payload.xconn_type,
                payload->u.scd_payload.onid,
                payload->u.scd_payload.tsid));

            Iris_Mpl_Data_HandleSCDStart(payload->u.scd_payload.xconnection,
                                         payload->u.scd_payload.xconn_type,
                                         payload->u.scd_payload.onid,
                                         payload->u.scd_payload.tsid,
                                         payload->u.scd_payload.sid);
        }
        break;
        case E_IRIS_MPL_DATA_EVENT_TYPE_SCD_STOP:
        {
            IRIS_LOG_INFO(("SCD Stop: xconn:%x",payload->u.scd_payload.xconnection));
            Iris_Mpl_Data_HandleSCDStop(payload->u.scd_payload.xconnection);
            *p_poll_timeout = SYSTEMITC_API_PEND_FOREVER;
        }
        break;
        case E_IRIS_MPL_DATA_EVENT_TYPE_SCD_RESTART:
        {
            /*Check and start SCD*/
            IRIS_LOG_INFO(("SCD Restart:%u",f_active_null_conn_info.is_active));
            Iris_Mpl_Data_RestartSCD();
        }
        break;
        case E_IRIS_MPL_DATA_EVENT_TYPE_NIT_CB_RECIEVED:
        {
            Iris_Mpl_Data_HandleNewNITReceived();
        }
        break;
        case E_IRIS_MPL_DATA_EVENT_TYPE_DATA_PROCESSING_STATUS_HANDLING:
        {
            Iris_Mpl_Data_DataProcessingStatusHandler(payload->u.failure_data_payload.xconnection);
            *p_poll_timeout = SYSTEMITC_API_PEND_FOREVER;
        }
        break;
        case E_IRIS_MPL_DATA_EVENT_TYPE_RETRY_TIMEOUT:
        {
            Iris_Mpl_Data_RetryTimeoutHandler(payload->u.failure_data_payload.timer_handle, payload->u.failure_data_payload.p_user_data);
        }
        break;
        default:
        IRIS_LOG_INFO(("Not Handled:%d",payload->event_type));
        break;
    }
}

/******************************************************************************
 *  Function Name : Iris_Mpl_DataRunLevelHandler
 *****************************************************************************/
 /*!
 *  \brief         Handles all run level notifications for pes collector
 *
 *
 *  \return
 *
 *****************************************************************************/
IRIS_IMPL_STATUS Iris_Mpl_DataRunLevelHandler(IRIS_PES_THREAD_EVENT_PAYLOAD *payload)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    switch(payload->event_type)
    {
        case E_IRIS_MPL_DATA_EVENT_TYPE_RUN_LEVEL_INITIALIZE:
        {
            status =Iris_Mpl_InitialiseServMgr();
        }
        break;
        case E_IRIS_MPL_DATA_EVENT_TYPE_RUN_LEVEL_TERMINATE:
        {
            status = Iris_Mpl_TermServMgr();
        }
        break;
        default:
        IRIS_LOG_INFO(("Not Handled:%d",payload->event_type));
        break;
    }
    return status;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_DATA_IMPL_SERV_MGR_Enable(void)
{
    return IRIS_IMPL_STATUS_OK;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_DATA_IMPL_SERV_MGR_Disable(void)
{
    return IRIS_IMPL_STATUS_OK;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_DATA_IMPL_SERV_MGR_HandleServiceError(
                                            IRIS_MPL_TAG mpl_service_tag)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};

    payload.u.failure_data_payload.xconnection = mpl_service_tag;
    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_DATA_PROCESSING_STATUS_HANDLING;

    ret_stat = IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
                                       &payload, sizeof(payload));
    IRIS_CHECK_STATUS_E(ret_stat, "IRIS_MPL_DATA_PostEvent() FAILED");

    return ret_stat;
}

/*============================================================================*/
IRIS_MPL_STATUS IRIS_DATA_IMPL_GetTunedServiceProbeInfo(
                                IRIS_MPL_PROBE_DATA_SERV_INFO* p_data_serv_info)
{
    IRIS_MPL_STATUS ret_stat = IRIS_MPL_STATUS_OK;

    if (f_active_scd_info.xconnection == XCONNECTION_INVALID)
    {
        IRIS_LOG_WARN(("IRIS Data Service XCON not active !!"));
    }

    p_data_serv_info->mpl_service_tag = (IRIS_MPL_TAG) f_active_scd_info.xconnection;

    p_data_serv_info->service_ref.original_network_id = f_active_scd_info.onid;
    p_data_serv_info->service_ref.transport_stream_id = f_active_scd_info.tsid;
    p_data_serv_info->service_ref.service_id = f_active_scd_info.serviceid;

    p_data_serv_info->shared_xcon_tag = (IRIS_MPL_TAG) f_active_scd_info.xconnection;
    p_data_serv_info->shared_xcon_type = IrisDataImpl_CoreXconTypeToProbeXconType(
                                                f_active_scd_info.xconn_type);

    return ret_stat;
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

static void Iris_Mpl_Data_HandleSCDStart(XCONNECTION xconnection,XCONNTYPE xconn_type,uint16_t onid,uint16_t tsid,uint16_t sid)
{
    switch(xconn_type)
    {
        case XCONNTYPE_LIVE_VIEWING:
        {
            /*If SCD is already Running in NULL stop*/
            if(f_active_scd_info.xconn_type == XCONNTYPE_NULL_CONSUMER)
            {
                if(f_active_scd_info.serviceid != IRIS_INVALID_TAG)
                {
                    IRIS_MPL_DATA_NotifySCDServiceStop(f_active_scd_info.xconnection,
                                IRIS_DATA_SERV_STOP_REASON_USER_ABORTED);
                }

                Iris_Mpl_Data_StopSCDForXconnection(f_active_scd_info.xconnection);

            }

            /*if Any timer is Set to start SCD destroy that timer*/
            IrisWrap_CancelScdRestartTimer();

            Iris_Mpl_Data_StartSCDForXconnection(xconnection,onid,tsid,sid);

            f_active_scd_info.xconnection = xconnection;
            f_active_scd_info.onid = onid;
            f_active_scd_info.tsid = tsid;
            f_active_scd_info.xconn_type = xconn_type;
        }
        break;
        case XCONNTYPE_NULL_CONSUMER:
        {
            /*Ensure no existing active connection running SCD*/
            if((f_active_scd_info.xconn_type == XCONNTYPE_INVALID) && \
               ( f_active_scd_info.scd_restart_timer_handle == TIMER_HANDLE_INVALID))
            {
                Iris_Mpl_Data_StartSCDForXconnection(xconnection,onid,tsid,IRIS_INVALID_TAG);
                f_active_scd_info.xconnection = xconnection;
                f_active_scd_info.onid = onid;
                f_active_scd_info.tsid = tsid;
                f_active_scd_info.xconn_type = xconn_type;
            }

            f_active_null_conn_info.onid = onid;
            f_active_null_conn_info.tsid = tsid;
            f_active_null_conn_info.xconnection = xconnection;
            f_active_null_conn_info.is_active = TRUE;
        }
        break;
        default:
        break;
    }
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_HandleSCDStop
 *****************************************************************************/
 /*!
 *  \brief        Handle SCD Stop
 *
 *
 *  \return
 *
 *****************************************************************************/
static void Iris_Mpl_Data_HandleSCDStop(XCONNECTION xconnection)
{
    if(f_active_scd_info.xconnection == xconnection)
    {
        switch(f_active_scd_info.xconn_type)
        {
            case XCONNTYPE_LIVE_VIEWING:
            {
                Iris_Mpl_Data_StopSCDForXconnection(xconnection);

                /*Set SCD restart Timer to restart SCD in the available xconnection*/
                if(f_active_null_conn_info.is_active)
                {
                    IrisWrap_SetScdRestartTimer();
                }
            }
            break;
            case XCONNTYPE_NULL_CONSUMER:
            {
                Iris_Mpl_Data_StopSCDForXconnection(xconnection);
                f_active_null_conn_info.onid = IRIS_INVALID_TAG;
                f_active_null_conn_info.tsid = IRIS_INVALID_TAG;
                f_active_null_conn_info.xconnection = XCONNECTION_INVALID;
                f_active_null_conn_info.is_active = FALSE;
            }
            break;
            default:
            break;
        }
    }
    /*If its not active connection check NULL is active and stop comes for NULL*/
    else if(f_active_null_conn_info.xconnection == xconnection)
    {
        IRIS_LOG_INFO(("Xconnection Stop received for active NULL so resetting xconn:%u",xconnection));
        /*Reset active NULL info in the structure*/
        f_active_null_conn_info.onid = IRIS_INVALID_TAG;
        f_active_null_conn_info.tsid = IRIS_INVALID_TAG;
        f_active_null_conn_info.xconnection = XCONNECTION_INVALID;
        f_active_null_conn_info.is_active = FALSE;

        /*Cancel the timer if its set*/
        IrisWrap_CancelScdRestartTimer();
    }
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_StartSCDForXconnection
 *****************************************************************************/
 /*!
 *  \brief        Handle SCD Start for Xconnection
 *
 *
 *  \return
 *
 *****************************************************************************/
static void Iris_Mpl_Data_StartSCDForXconnection(XCONNECTION xconnection,uint16_t onid,uint16_t tsid,uint16_t sid )
{
    SCD_DATA_STREAM_INFO scd_service_info;

     /*if default scd pid enabled notify straightaway*/
    if ( f_iris_pes_config.m_use_default_scd_stream == TRUE )
    {
        IRIS_IMPL_PES_COLLECTOR_HandleDataXconStart(xconnection);

        scd_service_info.m_xconnection = xconnection;
        scd_service_info.is_pmt_update = FALSE;
        scd_service_info.use_default_service = TRUE;
        scd_service_info.default_scd_pid = f_iris_pes_config.m_default_scd_pid;
        scd_service_info.default_tms_pid = f_iris_pes_config.m_default_tms_pid;

        scd_service_info.onid = onid;
        scd_service_info.tsid = tsid;
        scd_service_info.sid  = sid;
        IRIS_MPL_DATA_NotifySCDService(&scd_service_info);
    }

    /*if any scd/tms not using default pid then request PMT*/
    if((f_iris_pes_config.m_use_default_scd_stream == FALSE) || (f_iris_pes_config.m_use_default_tms_stream == FALSE))
    {
        Iris_Mpl_Data_FindSCDServiceHdlr(xconnection,onid,tsid);
    }

}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_StopSCDForXconnection
 *****************************************************************************/
 /*!
 *  \brief        Handle SCD Stop for Xconnection
 *
 *
 *  \return
 *
 *****************************************************************************/
static void Iris_Mpl_Data_StopSCDForXconnection(XCONNECTION xconnection)
{
    Iris_Mpl_Data_CloseActiveSCDFilter();

    /* Cancel Retry Timer */
    IRIS_MPL_DATA_CancelRetryTimer();

    /*Disable the PMT request*/
    if( f_active_scd_info.pmt_handle != NULL)
    {
        CORE_DisableSISubTable(f_active_scd_info.pmt_handle);
        f_active_scd_info.pmt_handle = NULL;
    }

    IRIS_PROBE_IMPL_SCD_STATE(E_SCD_PROBE_STATE_NO_OPPORTUNITY);

    Iris_Mpl_Data_ResetActiveSCDInfo();
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_FindSCDServiceHdlr
 *****************************************************************************/
 /*!
 *  \brief         Fetch the SCD service list collected from NIT and do PMT request
 *                 for the same
 *
 * \param[in]       Xconnection handle
 * \param[in]       Original Network Id of currently tuned TS
 * \param[in]       Transport Stream Id of currently tuned TS
 *****************************************************************************/

static void Iris_Mpl_Data_FindSCDServiceHdlr(XCONNECTION xconnection,uint16_t onid,uint16_t tsid)
{
    uint16_t scd_service_ids_list_count = 0;
    IRIS_IMPL_STATUS status  = IRIS_IMPL_STATUS_SCD_NOTFOUND;
    uint16_t svc_idx = 0u;
    bool is_scd_svc_recent_failed = FALSE;
    uint32_t svc_last_fail_time = 0u;
    uint32_t time_since_last_fail = 0u;
    uint32_t curr_time = IRIS_IMPL_UTIL_GetMonotonicTimeInMs();
    bool scdsvc_in_retry_timeout = FALSE;

    status = IrisWrap_GetSCDServiceList(onid,tsid,&scd_service_ids_list_count,f_active_scd_info.scd_service_info);

    /*Check if any valid scd service found*/
    if((scd_service_ids_list_count>0) && (status == IRIS_IMPL_STATUS_OK))
    {
        f_active_scd_info.scd_service_list_count = scd_service_ids_list_count;
        f_active_scd_info.onid = onid;
        f_active_scd_info.tsid = tsid;

        IRIS_LOG_INFO(("SCD service list Found from NIT for onid:%x tsid:%x",onid,tsid));

        for (svc_idx = 0u; svc_idx < scd_service_ids_list_count; svc_idx++)
        {
            is_scd_svc_recent_failed = IRIS_MPL_DATA_IsSvcLastTryFail(f_active_scd_info.onid,
                                                                      f_active_scd_info.tsid,
                                                                      f_active_scd_info.scd_service_info[svc_idx],
                                                                      &svc_last_fail_time);

            time_since_last_fail = curr_time - svc_last_fail_time;

            /* If a service has failed in the last few minutes (config), we
               consider it as lower priority compared to other services */
            if ((is_scd_svc_recent_failed == TRUE) &&
                (time_since_last_fail < f_iris_pes_config.m_scd_recent_fail_threshold))
            {
                IRIS_LOG_MIL(("SCD service [%u %u %u] failed at %lu in last try before %lu ms cur time %lums retry delay = %u",
                                f_active_scd_info.onid, f_active_scd_info.tsid, f_active_scd_info.scd_service_info[svc_idx],
                                svc_last_fail_time, time_since_last_fail, curr_time, f_iris_pes_config.m_scd_svc_fail_retry_delay));

                if (time_since_last_fail < f_iris_pes_config.m_scd_svc_fail_retry_delay)
                {
                    scdsvc_in_retry_timeout = TRUE;
                }
                else
                {
                    f_active_scd_info.serviceid = f_active_scd_info.scd_service_info[svc_idx];
                }
            }
            else
            {
                f_active_scd_info.serviceid = f_active_scd_info.scd_service_info[svc_idx];
            }
        }

        /* If some SCD services were not used due to recent failure within retry
           timeout, then set a timer to retry after sometime */
        if (scdsvc_in_retry_timeout == TRUE)
        {
            IRIS_MPL_DATA_CancelRetryTimer();
            IRIS_MPL_DATA_SetRetryTimer(xconnection, f_iris_pes_config.m_scd_svc_fail_retry_delay);
            IRIS_PROBE_IMPL_SCD_STATE(
                                E_SCD_PROBE_STATE_SERVICE_ERROR_RETRY_TIMEOUT);
        }
        else
        {
            IRIS_PROBE_IMPL_SCD_STATE(E_SCD_PROBE_STATE_WAITING_FOR_SCD_PMT);

            f_active_scd_info.pmt_handle = Iris_Mpl_Data_RequestPMTSection(xconnection,f_active_scd_info.serviceid);

            if(f_active_scd_info.pmt_handle == NULL)
            {
                IRIS_LOG_ERROR(("CORE_EnableSISubTable failed Xconn:%u SID:%u",xconnection,f_active_scd_info.serviceid));
            }
            else
            {
                IRIS_LOG_INFO(("CORE_EnableSISubTable Success Xconn:%u SID:%u PMT-Handle-%x",xconnection,f_active_scd_info.serviceid,f_active_scd_info.pmt_handle));
            }
        }
    }
    else
    {
        IRIS_LOG_INFO(("NIT is not having any SCD service for onid:0x%x tsid:0x%x ",onid,tsid));
        IRIS_PROBE_IMPL_SCD_STATE(E_SCD_PROBE_STATE_SERVICE_NOT_FOUND);
    }
}

static void Iris_Mpl_Data_ProcessServicePmtCb(HANDLE pmt_handle)
{
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    UBYTE *p_program_map_section;
    uint16_t section_length =0;
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_FAILED;

    payload.u.scd_payload.pmt_handle = pmt_handle;
    payload.u.scd_payload.p_program_map_section = NULL;

    if(pmt_handle && (NULL!= f_active_scd_info.pmt_handle))
    {
        if ((p_program_map_section = CORE_LockSISubTable(pmt_handle)) != NULL)
        {
            section_length = ((p_program_map_section[IRIS_PMT_SECTION_LENGTH_OFFSET] & 0x0F) * IRIS_BYTE_OFFSET) +
                 p_program_map_section[IRIS_PMT_SECTION_LENGTH_OFFSET + 1];
            section_length += IRIS_LEN_SEC_START;

            IRIS_LOG_INFO(("PMT section with section length:%u",section_length ));

            if(section_length)
            {
                status = IRIS_IMPL_UTIL_MEM_AllocateStaticP(f_iris_data_pes_params.poolHandle,
                                                      section_length,
                                                      (void*)&payload.u.scd_payload.p_program_map_section );
                if( status != IRIS_IMPL_STATUS_OK )
                {
                    IRIS_LOG_ERROR(("IRIS_IMPL_AllocateMemory failed %u size:%u", status,section_length ));
                }
                else
                {
                    if(NULL != payload.u.scd_payload.p_program_map_section)
                    {
                        memcpy(payload.u.scd_payload.p_program_map_section, p_program_map_section, section_length);
                    }
                }

            }
        }
        CORE_UnlockSISubTable(pmt_handle);
    }

    if(status == IRIS_IMPL_STATUS_OK)
    {
        payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_PMT_CB_RECIEVED;
        IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD, &payload, sizeof(payload));
    }
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_HandleNewPMTReceived
 *****************************************************************************/
 /*!
 *  \brief        Handle New PMT received.
 *
 *
 *  \return
 *
 *****************************************************************************/
static void Iris_Mpl_Data_HandleNewPMTReceived(HANDLE pmt_handle,UBYTE *p_program_map_section)
{
    MODULE_ES_INFO info[IRIS_DATA_MAX_SCD_STREAMS];
    UBYTE num_of_modules = IRIS_DATA_MAX_SCD_STREAMS;
    UBYTE i = 0;
    uint8_t scd_stream_count = 0u,tms_stream_count=0;
    SCD_DATA_STREAM_INFO scd_data_stream_info = {0};
    SCD_DATA_STREAM_ES_INFO scd_es_info[IRIS_DATA_MAX_SCD_STREAMS];
    SCD_DATA_STREAM_ES_INFO tms_es_info[IRIS_DATA_MAX_SCD_STREAMS];

    if (!HANDLE_CMP(f_active_scd_info.pmt_handle, pmt_handle))
    {
        if((((unsigned long)pmt_handle & SUB_TABLE_AVAILABLE) == SUB_TABLE_AVAILABLE) ||
            (((unsigned long)pmt_handle & SUB_TABLE_NEW_VERSION) == SUB_TABLE_NEW_VERSION))
        {
            /*Fetch SCD Pid from PMT received*/
            IRIS_LOG_INFO(("Retrieving ES for Xconn:0x%x Sid:0x%x",
                                     f_active_scd_info.xconnection,
                                     f_active_scd_info.serviceid));

            Iris_Mpl_Data_ParsePMT(p_program_map_section,info,&num_of_modules);

            for (i = 0; i < num_of_modules; i++)
            {
                IRIS_LOG_INFO(("idx %u: stream_pid:0x%x stream_type:0x%x",
                                 i, info[i].es_pid,
                                 info[i].module_type.es_type));

                if (info[i].module_type.es_type == SCD_PRIVATE_DATA_STREAM_TYPE)
                {
                    scd_es_info[scd_stream_count].es_pid = (uint16_t)info[i].es_pid;
                    scd_es_info[scd_stream_count].es_type = (uint8_t)info[i].module_type.es_type;
                    scd_stream_count++;
                }
                else if(info[i].module_type.es_type == TMS_PRIVATE_DATA_STREAM_TYPE)
                {
                    tms_es_info[tms_stream_count].es_pid = (uint16_t)info[i].es_pid;
                    tms_es_info[tms_stream_count].es_type = (uint8_t)info[i].module_type.es_type;
                    tms_stream_count++;
                }
            }

            if(!f_iris_pes_config.m_use_default_scd_stream)
            {
                /*If PMT received and it has no SCD streams then close if any active opened filter*/
                if(scd_stream_count == 0)
                {
                    if(((unsigned long)pmt_handle & SUB_TABLE_NEW_VERSION) == SUB_TABLE_NEW_VERSION)
                    {
                        IRIS_LOG_INFO(("SCD stream count is 0 Check and stop SCD if its already running"));

                        Iris_Mpl_Data_CloseActiveSCDFilter();
                        scd_data_stream_info.m_xconnection = f_active_scd_info.xconnection;
                        scd_data_stream_info.use_default_service = FALSE;
                        scd_data_stream_info.num_of_ele_streams = scd_stream_count;
                        scd_data_stream_info.is_pmt_update = TRUE;
                        scd_data_stream_info.onid = f_active_scd_info.onid;
                        scd_data_stream_info.tsid = f_active_scd_info.tsid;
                        scd_data_stream_info.sid = f_active_scd_info.serviceid;

                        IRIS_MPL_DATA_NotifySCDService(&scd_data_stream_info);
                    }
                }
                /*If valid ES found then notify to start SCD*/
                else
                {
                    scd_data_stream_info.m_xconnection = f_active_scd_info.xconnection;
                    scd_data_stream_info.is_pmt_update = FALSE;
                    scd_data_stream_info.use_default_service = FALSE;
                    scd_data_stream_info.num_of_ele_streams = scd_stream_count;
                    scd_data_stream_info.onid = f_active_scd_info.onid;
                    scd_data_stream_info.tsid = f_active_scd_info.tsid;
                    scd_data_stream_info.sid = f_active_scd_info.serviceid;

                    memcpy(scd_data_stream_info.es_info,scd_es_info,scd_stream_count*(sizeof(SCD_DATA_STREAM_ES_INFO)));
                    if(((unsigned long)pmt_handle & SUB_TABLE_NEW_VERSION) == SUB_TABLE_NEW_VERSION)
                    {
                        /*Notify PMT update to ASDM*/
                        IRIS_LOG_INFO(("PMT new version received so notifying ASDM as PMT update"));
                        scd_data_stream_info.is_pmt_update = TRUE;
                    }

                   /* If SCD started fine,remove service from recently
                      failed list if previously added */
                    IRIS_MPL_DATA_RemFromFailedSvc(f_active_scd_info.onid,
                                                   f_active_scd_info.tsid,
                                                   f_active_scd_info.serviceid);

                    if (scd_data_stream_info.is_pmt_update == FALSE)
                    {
                        IRIS_IMPL_PES_COLLECTOR_HandleDataXconStart(
                                            scd_data_stream_info.m_xconnection);
                    }
                    IRIS_MPL_DATA_NotifySCDService(&scd_data_stream_info);
                }
            }
        }
    }
    else
    {
        IRIS_LOG_ERROR(("PMT handle mismatch in CB Req:%x Rec:%x",
                                     f_active_scd_info.pmt_handle,pmt_handle));

    }

    if( IRIS_IMPL_STATUS_OK != IRIS_IMPL_UTIL_MEM_FreeStaticP(f_iris_data_pes_params.poolHandle,
                                                            (void*)p_program_map_section))
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_MEM_FreeStaticP Failed"));
    }

}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_HandleNewNITReceived
 *****************************************************************************/
 /*!
 *  \brief        Handle New NIT received.
 *
 *
 *  \return
 *
 *****************************************************************************/
static void Iris_Mpl_Data_HandleNewNITReceived(void)
{
    uint16_t scd_service_ids_list_count = 0;
    uint16_t loop_count =0;
    IRIS_IMPL_STATUS status  = IRIS_IMPL_STATUS_SCD_NOTFOUND;
    uint16_t scd_service_info[IRIS_MAX_SCD_SERVICES_PER_TS];
    bool scd_service_found = FALSE;

    /*Ensure Xconnection is valid*/
    if((f_active_scd_info.xconnection != XCONNECTION_INVALID) &&
        (f_active_scd_info.onid != IRIS_INVALID_TAG) &&
        (f_active_scd_info.tsid != IRIS_INVALID_TAG))
    {
        status = IRIS_MPL_DATA_API_GetSCDServiceIdsListCount(f_active_scd_info.onid,f_active_scd_info.tsid,&scd_service_ids_list_count);

        /*Check if any valid scd service found*/
        if((scd_service_ids_list_count>0) && (status == IRIS_IMPL_STATUS_OK))
        {
            status = IRIS_MPL_DATA_API_GetSCDServiceIdsList(f_active_scd_info.onid,f_active_scd_info.tsid,(uint16_t *)&scd_service_info);

            if(status == IRIS_IMPL_STATUS_OK)
            {
                IRIS_LOG_INFO(("SCD service list Found from NIT for tsid:%x onid:%x",f_active_scd_info.onid,f_active_scd_info.tsid));

                /*Check whether active running scd service is in the new list*/
                for(loop_count =0;loop_count<scd_service_ids_list_count;++loop_count)
                {
                    IRIS_LOG_INFO(("#%d-Service_id #%u",loop_count,scd_service_info[loop_count]));

                    if(scd_service_info[loop_count]== f_active_scd_info.serviceid)
                    {
                        /*active service is in the new list so no need to do anything*/
                        IRIS_LOG_INFO(("Active SCD service found in NEW NIT"));
                        scd_service_found = TRUE;
                        break;
                    }
                }
            }
        }
        else
        {
            IRIS_LOG_INFO(("NIT is not having any SCD service for onid:0x%x tsid:0x%x ",f_active_scd_info.onid,f_active_scd_info.tsid));
        }

        if(scd_service_found == FALSE)
        {
            if(f_active_scd_info.serviceid != IRIS_INVALID_TAG)
            {
                IRIS_LOG_MIL(("Active SCD service missing in NEW NIT:0x%x",
                            f_active_scd_info.serviceid));

                /*Notify ASDM about active service removal*/
                IRIS_MPL_DATA_NotifySCDServiceStop(f_active_scd_info.xconnection,
                                    IRIS_DATA_SERV_STOP_REASON_SERVICE_REMOVED);
            }

            Iris_Mpl_Data_HandleSCDChangeinNIT(scd_service_ids_list_count);
        }
    }
}

static void Iris_Mpl_Data_ResetActiveSCDInfo(void)
{
    /*Initialise all parameters to default values*/
    f_active_scd_info.onid = IRIS_INVALID_TAG;
    f_active_scd_info.tsid = IRIS_INVALID_TAG;
    f_active_scd_info.serviceid = IRIS_INVALID_TAG;
    f_active_scd_info.xconnection = XCONNECTION_INVALID;
    f_active_scd_info.pmt_handle = NULL;
    f_active_scd_info.scd_service_list_count = 0;
    f_active_scd_info.xconn_type = XCONNTYPE_INVALID;
}

static HANDLE Iris_Mpl_Data_RequestPMTSection(XCONNECTION xconnection,uint16_t service_id)
{
    SUB_TABLE_ID sub_table_id = {0};
    HANDLE pmt_handle = NULL;

    sub_table_id.sub_table_id_mask = EXTENSIONS_1;
    sub_table_id.table_id = PMT_TABLE_ID;
    sub_table_id.table_id_extensions.extension_1 = service_id;

    pmt_handle = CORE_EnableSISubTable(
                                                         (TAG)xconnection,
                                                          REDUNDANT, &sub_table_id,
                                                          Iris_Mpl_Data_ProcessServicePmtCb);

    return pmt_handle;
}

static void Iris_Mpl_Data_HandleSCDChangeinNIT(uint16_t scd_service_ids_list_count)
{
    /*Close the active SCD filter*/
    Iris_Mpl_Data_CloseActiveSCDFilter();

    /*Disable the PMT request*/
    if( f_active_scd_info.pmt_handle != NULL)
    {
        CORE_DisableSISubTable(f_active_scd_info.pmt_handle);
        f_active_scd_info.pmt_handle = NULL;
    }

    f_active_scd_info.serviceid = IRIS_INVALID_TAG;
    f_active_scd_info.pmt_handle = NULL;
    f_active_scd_info.scd_service_list_count = 0;

    if(scd_service_ids_list_count)
    {
        Iris_Mpl_Data_FindSCDServiceHdlr(f_active_scd_info.xconnection,f_active_scd_info.onid,f_active_scd_info.tsid);
    }
}

static void Iris_Mpl_Data_NitUpdateListener(void)
{
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};

    IRIS_LOG_MIL(("IRIS_MPL_DATA_NIT_CB_Post to thread"));
    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_NIT_CB_RECIEVED;
    IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD, &payload, sizeof(payload));
}

static void Iris_Mpl_Data_ParsePMT(UBYTE * p_program_map_section, MODULE_ES_INFO* info, UBYTE *num_of_modules )
{
    const IRIS_PROGRAM_MAP_SECTION_HEADER *p_pmt_header;
    const IRIS_ES_INFO *p_es_info_header = {0};
    const UBYTE *p_es_info;
    UBYTE *    end_of_section;
    USHORT program_info_length;
    USHORT ES_info_length = 0;

    *num_of_modules = 0;

    p_pmt_header = (IRIS_PROGRAM_MAP_SECTION_HEADER *)(void*)p_program_map_section;

    program_info_length = IRIS_TRIM_USHORT(p_pmt_header->program_info_length, IRIS_BITS_IN_PROGRAM_INFO_LENGTH);

    p_es_info = p_pmt_header->outer_descriptors + program_info_length;

    end_of_section = p_program_map_section + IRIS_GET_12BIT(p_pmt_header->section_length)
        - IRIS_SIZEOF_CRC_32;

    while (p_es_info < end_of_section) /* pointer comparison */
    {
        p_es_info_header = (IRIS_ES_INFO *)(void*)p_es_info;
        ES_info_length = IRIS_TRIM_USHORT(p_es_info_header->length, IRIS_BITS_IN_ES_INFO_LENGTH);

        if((p_es_info_header->stream_type == SCD_PRIVATE_DATA_STREAM_TYPE) ||
            (p_es_info_header->stream_type == TMS_PRIVATE_DATA_STREAM_TYPE))
        {
            info[*num_of_modules].module_type.es_type = p_es_info_header->stream_type;
            info[*num_of_modules].es_pid              = IRIS_TRIM_USHORT(p_es_info_header->elementary_PID, IRIS_BITS_IN_PID);
            (*num_of_modules)++;

            if((*num_of_modules) == IRIS_DATA_MAX_SCD_STREAMS )
            {
                break;
            }
        }
        p_es_info = p_es_info_header->descriptors + ES_info_length;

    }

}

static IRIS_IMPL_STATUS IrisWrap_GetSCDServiceList(uint16_t onid,uint16_t tsid,uint16_t *scd_service_ids_list_count,uint16_t *scd_service_ids)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_SCD_NOTFOUND;

    status = IRIS_MPL_DATA_API_GetSCDServiceIdsListCount(onid,tsid,scd_service_ids_list_count);

    /*Check if any valid scd service found*/
    if((*scd_service_ids_list_count>0) && (status == IRIS_IMPL_STATUS_OK))
    {

        status = IRIS_MPL_DATA_API_GetSCDServiceIdsList(onid,tsid,scd_service_ids);
    }

    if(status != IRIS_IMPL_STATUS_OK)
    {
        *scd_service_ids_list_count = 0;
    }

    return status;
}

static void IrisWrap_SetScdRestartTimer(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    /* Set only if not already set as this might be called for VIDEO and AUDIO */
    if (TIMER_HANDLE_INVALID == f_active_scd_info.scd_restart_timer_handle)
    {
        ret_stat = IRIS_IMPL_UTIL_SetTimeout(IrisWrap_ScdRestartTimerCB,
                                       NULL,
                                       f_iris_pes_config.m_scd_restart_timeout_in_ms,
                                       &f_active_scd_info.scd_restart_timer_handle);

        if(IRIS_IMPL_STATUS_OK != ret_stat)
        {
            IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_SetTimeout() FAILED status:%x", ret_stat));
        }
    }
}

static void IrisWrap_CancelScdRestartTimer(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    if (TIMER_HANDLE_INVALID != f_active_scd_info.scd_restart_timer_handle)
    {
        ret_stat = IRIS_IMPL_ClearTimeout(f_active_scd_info.scd_restart_timer_handle);

        if(IRIS_IMPL_STATUS_OK != ret_stat)
        {
            IRIS_LOG_ERROR(("IRIS_IMPL_ClearTimeout() FAILED status:%x", ret_stat));
        }

        f_active_scd_info.scd_restart_timer_handle = TIMER_HANDLE_INVALID;
    }
}

/*---------------------------------------------------------------------------*/
static void IrisWrap_ScdRestartTimerCB(TIMER_HANDLE timer_handle,
                                                    void *p_user_data)
{
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};

    f_active_scd_info.scd_restart_timer_handle = TIMER_HANDLE_INVALID;
    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_SCD_RESTART;
    IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD, &payload, sizeof(payload));

}

static void Iris_Mpl_Data_RestartSCD(void)
{
    /*Check any active NULL connection available*/
    if(f_active_null_conn_info.is_active)
    {
        /*Start SCD in NULL connection*/
        IRIS_MPL_DATA_HandleXconnectionRun(f_active_null_conn_info.xconnection,
                                           XCONNTYPE_NULL_CONSUMER,
                                           f_active_null_conn_info.onid,
                                           f_active_null_conn_info.tsid,
                                           IRIS_INVALID_TAG,
                                           FALSE);
    }
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_DataProcessingStatusHandler
 *****************************************************************************/
 /*!
 *  \brief        Handle data processing status
 *
 *
 *  \return
 *
 *****************************************************************************/
static void Iris_Mpl_Data_DataProcessingStatusHandler(XCONNECTION live_xconnection)
{
    if(live_xconnection == f_active_scd_info.xconnection)
    {
        IRIS_MPL_DATA_AddToFailedSvc(f_active_scd_info.onid,
                                     f_active_scd_info.tsid,
                                     f_active_scd_info.serviceid);

        /* Close the devices if it is already configured */
        Iris_Mpl_Data_CloseActiveSCDFilter();

        /* Set the retry timer */
        IRIS_MPL_DATA_SetRetryTimer(live_xconnection,
                                    f_iris_pes_config.m_scd_svc_fail_retry_delay);

        /*Disable the PMT request*/
        if( f_active_scd_info.pmt_handle != NULL)
        {
            CORE_DisableSISubTable(f_active_scd_info.pmt_handle);
            f_active_scd_info.pmt_handle = NULL;
        }
    }
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_RetryTimeoutHandler
 *****************************************************************************/
 /*!
 *  \brief        Handle retry timeout handler
 *
 *
 *  \return
 *
 *****************************************************************************/
static void Iris_Mpl_Data_RetryTimeoutHandler(TIMER_HANDLE timer_handle, void *p_user_data)
{
    XCONNECTION live_xconnection = (XCONNECTION)p_user_data;

    IRIS_LOG_MIL(("Iris_Mpl_Data_RetryTimeoutHandler onid %u tsid %u xconn %u", f_active_scd_info.onid, f_active_scd_info.tsid, live_xconnection));

    if((timer_handle != TIMER_HANDLE_INVALID) && (f_active_scd_info.xconnection == live_xconnection))
    {
        /* Search for the oppurtunities again after timer expires */
        Iris_Mpl_Data_FindSCDServiceHdlr(live_xconnection,f_active_scd_info.onid,
                                         f_active_scd_info.tsid);
    }
}

/*---------------------------------------------------------------------------*/
static IRIS_ACTIVE_XCON_INFO* IrisWrapData_GetInfoByXcon(XCONNECTION xconnection)
{
    IRIS_ACTIVE_XCON_INFO* p_xcon = NULL;
    uint32_t idx;

    for (idx = 0u; idx < ARRAY_SIZE(f_active_xcon_info); idx++)
    {
        if (f_active_xcon_info[idx].m_xconnection == xconnection)
        {
            p_xcon = &(f_active_xcon_info[idx]);
        }
    }

    return p_xcon;
}

static void IRIS_MPL_DATA_XconEventCb(E_XCONN_DAI_SESSION_EVENT event,
                                            XCONN_DAI_SESSION_EVENT_DATA data)
{
    IRIS_ACTIVE_XCON_INFO *p_xcon_info = NULL;

    IRIS_LOG_INFO(("IRIS_MPL_DATA_XconEventCb Event:%u XconnType:%u [onid:%x tsid:%x]",
        event,data.xconn_type,data.service_ref.original_network_id,data.service_ref.transport_stream_id));

    if(XCONNTYPE_LIVE_VIEWING == data.xconn_type)
    {
        if (E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CREATE == event)
        {
            p_xcon_info = IrisWrapData_GetInfoByXcon(XCONNECTION_INVALID);
            if (NULL == p_xcon_info)
            {
                IRIS_LOG_ERROR(("XCON %u: Unable to allocate LIVE_XCON_INFO entry",
                                data.xconn));
                return;
            }
            p_xcon_info->m_xconnection = data.xconn;
            p_xcon_info->m_xconn_type = data.xconn_type;
            p_xcon_info->m_onid = data.service_ref.original_network_id;
            p_xcon_info->m_tsid = data.service_ref.transport_stream_id;
            p_xcon_info->m_sid  = data.service_ref.service_id;
            IRIS_LOG_INFO(("New connection[%x]Type[%u]Triplet[%x:%x:%x]",
                p_xcon_info->m_xconnection,
                p_xcon_info->m_xconn_type,
                p_xcon_info->m_onid,
                p_xcon_info->m_tsid,
                p_xcon_info->m_sid));
        }
        else
        {
            p_xcon_info = IrisWrapData_GetInfoByXcon(data.xconn);

            if (NULL == p_xcon_info)
            {
                IRIS_LOG_WARN(("LIVE_XCON_INFO not found for XCON %u",
                                data.xconn));
                return;
            }
        }
    }

    if(XCONNTYPE_NULL_CONSUMER == data.xconn_type)
    {
        if (E_XCONN_DAI_SESSION_EVENT_ON_XCONN_RUN == event)
        {
            /*Fetch for given xconn*/
            p_xcon_info = IrisWrapData_GetInfoByXcon(data.xconn);
            if(NULL == p_xcon_info)
            {
                 p_xcon_info = IrisWrapData_GetInfoByXcon(XCONNECTION_INVALID);
                if (NULL == p_xcon_info)
                {
                    IRIS_LOG_ERROR(("XCON %u: Unable to allocate LIVE_XCON_INFO entry",
                                    data.xconn));
                    return;
                }
                p_xcon_info->m_xconnection = data.xconn;
                p_xcon_info->m_xconn_type = data.xconn_type;
                p_xcon_info->m_onid = data.service_ref.original_network_id;
                p_xcon_info->m_tsid = data.service_ref.transport_stream_id;
                p_xcon_info->m_sid  = data.service_ref.service_id;
                IRIS_LOG_INFO(("New connection[%x]Type[%u]Triplet[%x:%x:%x]",
                    p_xcon_info->m_xconnection,
                    p_xcon_info->m_xconn_type,
                    p_xcon_info->m_onid,
                    p_xcon_info->m_tsid,
                    p_xcon_info->m_sid));
            }
            else
            {
                if( p_xcon_info->m_xconnection == data.xconn)
                {
                /*During Entry point change, NULL connection run is received with different
                  tsid/onid without stop for existing active NULL connection. To handle
                  this case added below check to compare tsid/onid if xconnection is same.
                  If tsid/onid differs then posting stop and run so that existing
                  connection is stopped properly*/

                    /*if both xconnection are same then check tsid/onid*/
                    if((p_xcon_info->m_onid != data.service_ref.original_network_id)||
                        (p_xcon_info->m_tsid != data.service_ref.transport_stream_id))
                    {
                            /*if xconnection is same and only tsid/onid changed then
                            Stop should be sent before run*/
                            IRIS_LOG_INFO(("Run received when already running xconn:%u Type:%u ONID:%u:%u TSID:%u:%u",
                            p_xcon_info->m_xconnection,
                            p_xcon_info->m_xconn_type,
                            p_xcon_info->m_onid,
                        data.service_ref.original_network_id,
                        p_xcon_info->m_tsid,
                        data.service_ref.transport_stream_id));

                        IRIS_MPL_DATA_HandleXconnectionStop(p_xcon_info->m_xconnection);

                        IRIS_LOG_INFO(("Resetting[%x]Type[%u]Triplet[%x:%x:%x]",
                        p_xcon_info->m_xconnection,
                        p_xcon_info->m_xconn_type,
                        p_xcon_info->m_onid,
                        p_xcon_info->m_tsid,
                        p_xcon_info->m_sid));
                        p_xcon_info->m_xconnection = XCONNECTION_INVALID;

                        p_xcon_info->m_xconnection = data.xconn;
                        p_xcon_info->m_xconn_type = data.xconn_type;
                        p_xcon_info->m_onid = data.service_ref.original_network_id;
                        p_xcon_info->m_tsid = data.service_ref.transport_stream_id;
                        p_xcon_info->m_sid  = data.service_ref.service_id;
                        IRIS_LOG_INFO(("New connection[%x]Type[%u]Triplet[%x:%x:%x]",
                            p_xcon_info->m_xconnection,
                            p_xcon_info->m_xconn_type,
                            p_xcon_info->m_onid,
                            p_xcon_info->m_tsid,
                            p_xcon_info->m_sid));

                    }
                    else
                    {
                         IRIS_LOG_WARN(("Xconnection[%u] Type[%u] ONID:%u TSID:%u is already active",
                                data.xconn,
                                p_xcon_info->m_xconn_type,
                                p_xcon_info->m_onid,
                                p_xcon_info->m_tsid));
                         return;
                    }
                }
            }
        }
        else
        {
            p_xcon_info = IrisWrapData_GetInfoByXcon(data.xconn);

            if (NULL == p_xcon_info)
            {
                IRIS_LOG_WARN(("LIVE_XCON_INFO not found for XCON %u",
                                data.xconn));
                return;
            }
        }
    }

    switch(event)
    {
        case E_XCONN_DAI_SESSION_EVENT_ON_XCONN_RUN:
            IRIS_MPL_DATA_HandleXconnectionRun(p_xcon_info->m_xconnection,p_xcon_info->m_xconn_type,p_xcon_info->m_onid,p_xcon_info->m_tsid,p_xcon_info->m_sid,TRUE);
            break;

        case E_XCONN_DAI_SESSION_EVENT_ON_XCONN_STOP:
            IRIS_MPL_DATA_HandleXconnectionStop(p_xcon_info->m_xconnection);
            if(XCONNTYPE_NULL_CONSUMER == data.xconn_type)
            {
                IRIS_LOG_INFO(("Resetting[%x]Type[%u]Triplet[%x:%x:%x]",
                p_xcon_info->m_xconnection,
                p_xcon_info->m_xconn_type,
                p_xcon_info->m_onid,
                p_xcon_info->m_tsid,
                p_xcon_info->m_sid));

                p_xcon_info->m_xconnection = XCONNECTION_INVALID;
            }
            break;
        case  E_XCONN_DAI_SESSION_EVENT_ON_XCONN_DESTROYED:
            if( XCONNTYPE_LIVE_VIEWING == data.xconn_type)
            {
                IRIS_LOG_INFO(("Resetting[%x]Type[%u]Triplet[%x:%x:%x]",
                p_xcon_info->m_xconnection,
                p_xcon_info->m_xconn_type,
                p_xcon_info->m_onid,
                p_xcon_info->m_tsid,
                p_xcon_info->m_sid));

                p_xcon_info->m_xconnection = XCONNECTION_INVALID;
            }
            break;
        default:
            IRIS_LOG_INFO(("IRIS_MPL_DATA_XconEventCb Event:%u Not handled",event));
            break;
    }
}

/*---------------------------------------------------------------------------*/
static void IRIS_MPL_DATA_PesServMgrInitialisation(void)
{
    uint16_t loop_count = 0u;

    for (loop_count = 0u; loop_count < IRIS_RECENT_FAIL_LIST_SIZE; loop_count++)
    {
        f_failed_services[loop_count].onid = IRIS_INVALID_TAG;
        f_failed_services[loop_count].tsid = IRIS_INVALID_TAG;
        f_failed_services[loop_count].svcid = IRIS_INVALID_TAG;
        f_failed_services[loop_count].failure_time = 0u;
    }

    f_retry_timer_handle = TIMER_HANDLE_INVALID;
}

/*---------------------------------------------------------------------------*/
void IRIS_MPL_DATA_AddToFailedSvc(uint16_t onid, uint16_t tsid, uint16_t svcid)
{
    uint16_t idx = 0u;
    uint16_t free_idx = IRIS_RECENT_FAIL_LIST_SIZE;
    uint16_t earliest_idx = IRIS_RECENT_FAIL_LIST_SIZE;
    uint32_t curr_time = IRIS_IMPL_UTIL_GetMonotonicTimeInMs();
    uint32_t earliest_time = curr_time;

    /* find a free entry and an existing entry for same service */
    for (idx = 0u; idx < IRIS_RECENT_FAIL_LIST_SIZE; idx++)
    {
        if (f_failed_services[idx].svcid != IRIS_INVALID_TAG)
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
            if (free_idx == IRIS_RECENT_FAIL_LIST_SIZE)
            {
                free_idx = idx;
            }
        }
    }

    /* If there is no existing entry for service, use free entry */
    if (idx == IRIS_RECENT_FAIL_LIST_SIZE)
    {
        idx = free_idx;
    }

    /* If there are no free entries, replace earliest failed service entry */
    if (idx == IRIS_RECENT_FAIL_LIST_SIZE)
    {
        IRIS_LOG_WARN(("idx %u: Replacing earliest failed service [%u %u %u]",
                         earliest_idx,
                         f_failed_services[earliest_idx].onid,
                         f_failed_services[earliest_idx].tsid,
                         f_failed_services[earliest_idx].svcid));
        idx = earliest_idx;
    }

    if (idx < IRIS_RECENT_FAIL_LIST_SIZE)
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
static void IRIS_MPL_DATA_RemFromFailedSvc(uint16_t onid, uint16_t tsid, uint16_t svcid)
{
    uint16_t idx = 0u;

    for (idx = 0u; idx < IRIS_RECENT_FAIL_LIST_SIZE; idx++)
    {
        if ((f_failed_services[idx].onid == onid) &&
            (f_failed_services[idx].tsid == tsid) &&
            (f_failed_services[idx].svcid == svcid))
        {
            IRIS_LOG_WARN(("idx %u: SCD service [%u %u %u] failed at time %lu is now OK",
                            idx, onid, tsid, svcid,
                            f_failed_services[idx].failure_time));

            f_failed_services[idx].onid = IRIS_INVALID_TAG;
            f_failed_services[idx].tsid = IRIS_INVALID_TAG;
            f_failed_services[idx].svcid = IRIS_INVALID_TAG;
            f_failed_services[idx].failure_time = 0u;
            break;
        }
    }
}

/*---------------------------------------------------------------------------*/
static bool IRIS_MPL_DATA_IsSvcLastTryFail(uint16_t onid, uint16_t tsid, uint16_t svcid,
                                    uint32_t *p_svc_last_fail_time)
{
    uint16_t idx = 0u;

    *p_svc_last_fail_time = 0u;

    for (idx = 0u; idx < IRIS_RECENT_FAIL_LIST_SIZE; idx++)
    {
        if ((f_failed_services[idx].onid == onid) &&
            (f_failed_services[idx].tsid == tsid) &&
            (f_failed_services[idx].svcid == svcid))
        {
            IRIS_LOG_MIL(("idx %u: SCD service [%u %u %u] failed at time %lu",
                            idx, onid, tsid, svcid,
                            f_failed_services[idx].failure_time));
            *p_svc_last_fail_time = f_failed_services[idx].failure_time;
            return TRUE;
        }
    }

    return FALSE;
}

/*---------------------------------------------------------------------------*/
static void IRIS_MPL_DATA_SetRetryTimer(XCONNECTION live_xconnection,
                                 uint32_t scd_svc_fail_retry_delay)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    /* NOTE: If there are multiple opportunities and all are failing, we want to
     * retry immediately after configured retry delay from first failure. So we
     * intentionally do not reset the Timer if it is already set.
     */
    if (TIMER_HANDLE_INVALID == f_retry_timer_handle)
    {
        ret_stat = IRIS_IMPL_UTIL_SetTimeout(Iris_Mpl_Data_RetryTimerCb,
                                             (void *)live_xconnection,
                                             scd_svc_fail_retry_delay,
                                             &f_retry_timer_handle);
        if (IRIS_IMPL_STATUS_OK != ret_stat)
        {
            IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_SetTimeout() FAILED status:%x", ret_stat));
        }
    }
}

/*---------------------------------------------------------------------------*/
static void IRIS_MPL_DATA_CancelRetryTimer(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    if (TIMER_HANDLE_INVALID != f_retry_timer_handle)
    {
        ret_stat = IRIS_IMPL_ClearTimeout(f_retry_timer_handle);

        if(IRIS_IMPL_STATUS_OK != ret_stat)
        {
            IRIS_LOG_ERROR(("IRIS_IMPL_ClearTimeout() FAILED status:%x", ret_stat));
        }

        f_retry_timer_handle = TIMER_HANDLE_INVALID;
    }
}

/*---------------------------------------------------------------------------*/
static void Iris_Mpl_Data_RetryTimerCb(TIMER_HANDLE timer_handle, void *p_user_data)
{
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};

    /* Set payload information */
    f_retry_timer_handle = TIMER_HANDLE_INVALID;
    payload.u.failure_data_payload.timer_handle = timer_handle;
    payload.u.failure_data_payload.p_user_data = p_user_data;
    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_RETRY_TIMEOUT;
    IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD, &payload, sizeof(payload));
}

/******************************************************************************
 *  Function Name : IRIS_MPL_DATA_XconnectionRun
 *****************************************************************************/
 /*!
 *  \brief         Xconn Run notification handling
 *
 *
 *
 *****************************************************************************/
static IRIS_MPL_STATUS IRIS_MPL_DATA_HandleXconnectionRun(IRIS_MPL_TAG xconnection,IRIS_MPL_TAG xconn_type,uint16_t onid,uint16_t tsid,uint16_t sid, bool iswait)
{
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_SCD_START;
    payload.u.scd_payload.xconnection = xconnection;
    payload.u.scd_payload.onid        = onid;
    payload.u.scd_payload.tsid        = tsid;
    payload.u.scd_payload.sid         = sid;
    payload.u.scd_payload.xconn_type  = (XCONNTYPE)xconn_type;

    IRIS_LOG_MIL(("IRIS_MPL_DATA_HandleXconnectionRun %d %d", xconnection,xconn_type ));

    if(iswait)
    {
        status = IRIS_MPL_DATA_PostEventAndWait(E_IRIS_MPL_DATA_EVENT_CLASS_SCD, &payload, sizeof(payload));
        if(status != IRIS_IMPL_STATUS_OK)
        {
            IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEventAndWait Failed Stat:%x Class[%u] Event[%u]",
                status,
                E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
                E_IRIS_MPL_DATA_EVENT_TYPE_SCD_START));
        }
    }
    else
    {
        IRIS_MPL_DATA_PostEvent(E_IRIS_MPL_DATA_EVENT_CLASS_SCD, &payload, sizeof(payload));
    }

    return status;
}


/******************************************************************************
 *  Function Name : IRIS_MPL_DATA_HandleXconnectionStop
 *****************************************************************************/
 /*!
 *  \brief         Handle Xconnection Stop
 *
 *
 *
 *****************************************************************************/
static IRIS_MPL_STATUS IRIS_MPL_DATA_HandleXconnectionStop(IRIS_MPL_TAG xconnection)
{

    IRIS_MPL_DATA_SERVICE_EVENT      data_service_event = { 0 };
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    bool bpoststop= FALSE;

    data_service_event.service_tag  = xconnection;
    payload.u.scd_payload.xconnection = xconnection;

    IRIS_LOG_MIL(("IRIS_MPL_DATA_HandleXconnectionStop %d",xconnection ));

    if(f_active_scd_info.xconnection == xconnection)
    {
        bpoststop = TRUE;
    }

    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_SCD_STOP;
    status = IRIS_MPL_DATA_PostEventAndWait(E_IRIS_MPL_DATA_EVENT_CLASS_SCD, &payload, sizeof(payload));
    if(status != IRIS_IMPL_STATUS_OK)
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEventAndWait Failed Stat:%x Class[%u] Event[%u]",
            status,
            E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
            E_IRIS_MPL_DATA_EVENT_TYPE_SCD_STOP));
    }

    /*Send stop only if stop called for active connection*/
    if(bpoststop)
    {
        IRIS_MPL_DATA_NotifySCDServiceStop(xconnection,
                                IRIS_DATA_SERV_STOP_REASON_USER_ABORTED);
    }

    return IRIS_MPL_STATUS_OK;
}

