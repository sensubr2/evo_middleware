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
*  Task/Module Name    : IRIS-MPL-LIVE
*  File Name           : iris-mpl-live-impl.c
*  Author              : Pravin Chenthilkumar
*  Originated          :
*
*  Description         : Implementation of IRIS-MPL-LIVE MPL layer.
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */
#include <string.h>         /* For strcmp() */

/* External dependencies */
#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "device.h"         /* For SCART_PIN8_LEVELS used by apisvm.h */
#include "xt_t048.h"        /* For XCONNECTION */
#include "apisvm.h"         /* For COMPONENT_TYPE, CT_VIDEO, CT_AUDIO ... */
#include "database.h"       /* For DB_ACCESS_CONTROL used by xconn.h */
#include "xconn.h"          /* For XCSetLiveSubstitutionAvailableStatus() */
#include "hdidemux.h"       /* For ESD_VIDEO_* and ESD_AUDIO_* */
#include "systemconfig.h"   /* For SYSTEMCONFIG_* */

/* MPL Interfaces being implemented by this file */
#include "iris-mpl-live.h"
#include "iris-mpl-live-ext.h"

/* IRIS-SDK User API Interfaces being used by this file */
#ifdef IRIS_CLIENT_PLUGIN_ARCH
#include "iris-client-api.h"
#endif

/* Internal interfaces being implemented by this file */
#include "iris-mpl-live-impl.h"
#include "iris-mpl-data-impl.h"
#include "iris-mpl-event.h"

#include "iris-mpl-infra-probe-impl.h"

/* Internal dependencies */
#include "iris-impl-common.h"
#include "iris-impl-util-log.h"
#include "iris-impl-util-time-utils.h"
#include "iris-mpl-live-injection-mgr.h"
#include "iris-mpl-live-device.h"
#include "iris-impl-util-thread.h"
#include "iris-mpl-data-serv-api.h"
#include "iris-mpl-infra-storage-impl.h"
#ifdef ENABLE_IRIS_BOOTUP_TIME_LOG
#include <time.h>
extern void DAI_PROBE_BootupData_Insert(char* bootup_str);
char buffers[256];
#endif
/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_IMPL_LOG_ACTIVE_SEGID          g_IRIS_MPL_LIVE_logging_id

#define DIAG_SEGMENT_NAME               "MPL_LIVE"

/* When LIVE viewing transitions from one service to another, it is allowed to
 * create new LIVE session before old LIVE is fully destroyed so we multiply
 * the number of user LIVE sessions with 2. */
#define LIVE_XCON_TRANSITION_MULTIPLIER (2)
#define MAX_LIVE_XCONS                  (1 * LIVE_XCON_TRANSITION_MULTIPLIER)

#define VIDEO_VERTICAL_SIZE_SD_480  (480)
#define VIDEO_VERTICAL_SIZE_SD_576  (576)
#define VIDEO_VERTICAL_SIZE_HD_720  (720)
#define VIDEO_VERTICAL_SIZE_HD_1080 (1080)
#define VIDEO_VERTICAL_SIZE_4K_2160 (2160)

/*
 * \brief Type to hold the reason(s) why substitution is currently disabled.
 *        Since there can be more than one reason why substitution disabled,
 *        this type is intended to hold multiple reasons as a bitmask.
 */
typedef uint32_t LIVE_SUBST_DISABLE_REASON;
#define LIVE_SUBST_DISABLE_REASON_NONE                  (0x00000000)
#define LIVE_SUBST_DISABLE_REASON_FRAME_NOT_PRESENTED   (0x00000001)
#define LIVE_SUBST_DISABLE_REASON_SIGNAL_LOST           (0x00000002)
#define LIVE_SUBST_DISABLE_REASON_SERVICE_OFF_AIR       (0x00000004)
#define LIVE_SUBST_DISABLE_REASON_CA_ERROR              (0x00000008)
#define LIVE_SUBST_DISABLE_REASON_CARD_REMOVED          (0x00000010)
#define LIVE_SUBST_DISABLE_REASON_CHANNEL_LOCKED        (0x00000020)
#define LIVE_SUBST_DISABLE_REASON_SERVICE_STOP          (0x00000040)
#define LIVE_SUBST_DISABLE_REASON_STEADY_STATE_DELAY    (0x00000080)
#define LIVE_SUBST_DISABLE_REASON_DISK_SUSPEND          (0x00000100)

typedef enum _E_LIVE_XCON_STATE {
    E_LIVE_XCON_STATE_UNDEF = 0,
    E_LIVE_XCON_STATE_IRIS_DISABLED,
    E_LIVE_XCON_STATE_CREATED,
    E_LIVE_XCON_STATE_CONFIGURED,
    E_LIVE_XCON_STATE_RUNNING,
    E_LIVE_XCON_STATE_STOPPED,
    E_LIVE_XCON_STATE_FREED,
    E_LIVE_XCON_STATE_LAST
} E_LIVE_XCON_STATE;


typedef struct _LIVE_XCON_INFO {
    XCONNECTION         m_xconnection;
    E_LIVE_XCON_STATE   m_state;

    /* DVB Triplet */
    uint16_t            m_onid; /* DVB Original Network ID of tuned service */
    uint16_t            m_tsid; /* DVB Transport Stream ID of tuned service */
    uint16_t            m_sid;  /* DVB Service ID of tuned service */

    IRIS_MPL_LIVE_SERVICE_INFO       m_service_info;

    /* Is SERVICE_START notified to IRIS-SDK and SERVICE_STOP not yet notified */
    bool                m_is_service_start_notified;

    IRIS_MPL_LIVE_SELECTED_COMP_INFO m_selected_video;
    IRIS_MPL_LIVE_SELECTED_COMP_INFO m_selected_audio;

    LIVE_SUBST_DISABLE_REASON   m_subst_disable_reason_mask;
    E_IRIS_SUBST_CONTROL_STATUS m_curr_subst_ctrl_status;

    INJECTION_MGR_HANDLE        m_inj_mgr_handle;
    DAI_DEVICE_HANDLE           m_video_decoder_fd;

    /* Steady State delay timer handler */
    TIMER_HANDLE                m_steady_state_delay_timer_handle;
} LIVE_XCON_INFO;

/* runtime config data for this module grouped together for readability */
typedef struct _MODULE_CONFIG {
    E_IRIS_MPL_LIVE_OPERATION_MODE live_operation_mode;
    /* Steady State delay after frame present to enable substitution */
    uint32_t                       steady_state_delay_timeout;

    /* Astro : Value = 100 & Others - Iris Enabled, Value = 8191 - Iris Disabled, Value = 12287 - Iris Enabled.
     * OSN : Value = 100 - Iris Enabled, Value = 8191 & Others - Iris Disabled, Value = 12287 - Iris Disabled.
     */
    uint32_t                       iris_dynamic_disabled_val; /* IRIS disabled value*/
    uint32_t                       iris_dynamic_enabled_val; /* IRIS enabled value */
    uint32_t                       iris_dynamic_delete_val; /* IRIS Delete value */
    uint32_t                       iris_dynamic_default_val; /*IRIS default value*/
    /*When CWT not available cases if user is switching to SCD TS means need to consider
     *iris service as SW or not*/
    bool                           iris_service_disable_as_default;
} MODULE_CONFIG;

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_MPL_LIVE_logging_id;

static MODULE_CONFIG f_cfg;

static IRIS_MPL_LIVE_EVENTS_HANDLER f_fp_live_event_handler = NULL;

static LIVE_XCON_INFO f_live_xcons[MAX_LIVE_XCONS] = {{0}};
INJECTION_MGR_IF f_injmgr_if = {0};

/* structure to cache current live stream information even if not a DAI service */
static IRIS_MPL_LIVE_STREAM_INFO f_live_stream_info = {0};

IRIS_TSPID_t f_pending_emm_pid = IRIS_TSPID_INVALID;

/* Specifically added for probing purpose. So shouldn't use it for other logical code. */
IRIS_MPL_TAG f_running_live_tag = XCONNECTION_INVALID;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static void IrisMplLive_XconDaiSessEventCb(E_XCONN_DAI_SESSION_EVENT event,
                                            XCONN_DAI_SESSION_EVENT_DATA data);

static void IrisMplLive_OnXconCreateHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data);
static void IrisMplLive_OnXconConfigHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data);
static void IrisMplLive_OnXconRunHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data);
static void IrisMplLive_OnXconStopHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data);
static void IrisMplLive_OnXconFreeHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data);
static void IrisMplLive_OnXconDestroyedHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data);
static void IrisMplLive_OnXconFailHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data);
static void IrisMplLive_OnXconCompSelectHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data);
static void IrisMplLive_OnXconCompControlHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data);
static void IrisMplLive_OnXconFramePresentedHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data);
static void IrisMplLive_OnXconPmtUpdateHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data);
static void IrisMplLive_OnXconCaInfoHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data);
static void IrisMplLive_OnXconClockPrimedHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data);
static void IrisMplLive_OnXconVideoParamUpdateHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data);

static bool IsIrisEnabledLiveService(uint16_t onid, uint16_t tsid, uint16_t sid);

static void IrisMplLive_NotifyServiceStart(LIVE_XCON_INFO* p_xcon);
static void IrisMplLive_NotifySelectCompInfoUpdate(LIVE_XCON_INFO* p_xcon,
                                IRIS_MPL_LIVE_SELECTED_COMP_INFO* p_comp_info);
static void IrisMplLive_NotifySubstCtrlStatus(LIVE_XCON_INFO* p_xcon);
static void IrisMplLive_NotifyServInfoUpdate(LIVE_XCON_INFO* p_xcon);
static void IrisMplLive_NotifyServiceStop(LIVE_XCON_INFO* p_xcon);

static bool IrisMplLive_IsFramePresented(LIVE_XCON_INFO* p_xcon);

static void IrisMplLive_SetSubstDisableReason(LIVE_XCON_INFO* p_xcon,
                                    LIVE_SUBST_DISABLE_REASON disable_reason);
static void IrisMplLive_ClearSubstDisableReason(LIVE_XCON_INFO* p_xcon,
                                    LIVE_SUBST_DISABLE_REASON disable_reason);
static bool IrisMplLive_IsSubstDisableReasonSet(LIVE_XCON_INFO* p_xcon,
                                    LIVE_SUBST_DISABLE_REASON disable_reason);
static const char* IrisMplLive_SubstDisableReasonToStr(
                    _in_ LIVE_SUBST_DISABLE_REASON subst_disable_reason_mask);

static void IrisMplLive_SetXconState(LIVE_XCON_INFO* p_xcon,
                                      E_LIVE_XCON_STATE new_state);
static LIVE_XCON_INFO* IrisMplLive_GetInfoByXcon(XCONNECTION xconnection);

static E_IRIS_MPL_COMP_STATUS IrisMplLive_ToIrisCompStatus(
                            _in_ E_XCONN_DAI_SESSION_COMP_CONTROL mw_comp_ctrl);
static E_IRIS_MPL_VIDEO_RESOLUTION IrisMplLive_ToIrisResolution(
                                                _in_ USHORT mw_vert_size,
                                                _in_ FRAME_RATES mw_frame_rate);
static E_IRIS_MPL_VIDEO_ASPECT_RATIO IrisMplLive_ToIrisAspectRatio(
                                            _in_ ASPECT_RATIOS mw_aspect_ratio);
static E_IRIS_MPL_COMP_ENCODING_TYPE IrisMplLive_ToIrisEncodingType(
                                                _in_ UBYTE mw_encoding_type);
static void IrisMplLive_ResetMplStreamInfo(void);

static IRIS_IMPL_STATUS IrisMplLive_ReadConfig(void);
static E_IRIS_MPL_LIVE_OPERATION_MODE IrisMplLive_StrToLiveOpMode(
                                                _in_ const char* p_op_mode_str);

static void IrisMplLive_AudioVideoCompSelectHandler(LIVE_XCON_INFO* p_xcon,
                                const XCONN_DAI_SESSION_EVENT_DATA* p_event_data,
                                bool can_process);
static void IrisMplLive_CaCompSelectHandler(LIVE_XCON_INFO* p_xcon,
                                const XCONN_DAI_SESSION_EVENT_DATA* p_event_data,
                                bool can_process);

static void IrisMplLive_SteadyStateDelayTimerCb(TIMER_HANDLE timer_handle,
                                                void *p_user_data);

#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
static const char* IrisMplLive_LiveOpModeToStr(_in_ E_IRIS_MPL_LIVE_OPERATION_MODE op_mode);
static const char* IrisMplLive_XconStateToStr(_in_ E_LIVE_XCON_STATE xcon_state);
#endif
/* ========================================================================= */
/*                         IRIS-SDK MPL API FUNCTIONS                        */
/* ========================================================================= */

/*============================================================================*/
IRIS_MPL_STATUS IRIS_MPL_LIVE_SetLiveEventsHandler(
                            IRIS_MPL_LIVE_EVENTS_HANDLER fp_live_event_handler)
{
    IRIS_MPL_STATUS mpl_stat = IRIS_MPL_STATUS_OK;

    IRIS_LOG_MIL(("Set IRIS_MPL_LIVE_EVENTS_HANDLER %p", fp_live_event_handler));

    f_fp_live_event_handler = fp_live_event_handler;

    if (fp_live_event_handler)
    {
        if (IRIS_IMPL_STATUS_OK != IrisMplEvent_RegisterXconEventClientCB(IrisMplLive_XconDaiSessEventCb))
        {
            mpl_stat = IRIS_MPL_STATUS_FAILURE;
        }
    }
    else
    {
        if (IRIS_IMPL_STATUS_OK != IrisMplEvent_UnRegisterXconEventClientCB(IrisMplLive_XconDaiSessEventCb))
        {
            mpl_stat = IRIS_MPL_STATUS_FAILURE;
        }
    }

    return mpl_stat;
}

/*============================================================================*/
IRIS_MPL_STATUS IRIS_MPL_LIVE_GetDisplayPTS(_in_  IRIS_MPL_TAG   live_tag,
                                            _out_ IRIS_MPL_PTS_t *p_pts)
{
    IRIS_MPL_STATUS mpl_stat = IRIS_MPL_STATUS_OK;
    IRIS_IMPL_STATUS iris_stat = IRIS_IMPL_STATUS_FAILED;

    LIVE_XCON_INFO* p_xcon = IrisMplLive_GetInfoByXcon((XCONNECTION) live_tag);

    if (NULL == p_xcon)
    {
        IRIS_LOG_WARN(("LIVE_XCON_INFO not found for LIVE_TAG %p", live_tag));
        mpl_stat = IRIS_MPL_STATUS_FAILURE;
    }
    else if (false == IrisMplLive_IsFramePresented(p_xcon))
    {
        IRIS_LOG_WARN(("FrameNotPresented for LIVE_TAG %p", live_tag));
        mpl_stat = IRIS_MPL_STATUS_NOT_AVAILABLE;
    }
    else
    {
        iris_stat = IRIS_MPL_LIVE_DEVICE_GetVideoDecoderPts(
                                    (DAI_SESSION_HANDLE) p_xcon->m_xconnection,
                                    p_xcon->m_video_decoder_fd, p_pts);
        if (IRIS_IMPL_STATUS_NOT_AVAILABLE == iris_stat)
        {
            mpl_stat = IRIS_MPL_STATUS_NOT_AVAILABLE;
        }
        else if (!IRIS_SYSTEM_STATUS_IS_OK(iris_stat))
        {
            IRIS_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetVideoDecoderPts() FAILED"));
            mpl_stat = IRIS_MPL_STATUS_FAILURE;
        }
        else
        {
            /* Nothing to do, mpl_stat already set to OK */
        }
    }

    return mpl_stat;
}

/*============================================================================*/
void IRIS_MPL_LIVE_NotifyAdSubstStatus(_in_ IRIS_MPL_TAG live_tag,
                            _in_ E_IRIS_MPL_LIVE_ADSUBST_STATUS adsubst_status)
{
    XCONN_DAI_SESSION_AD_SUBST_EVENT subst_payload = {0};

    LIVE_XCON_INFO* p_xcon = IrisMplLive_GetInfoByXcon((XCONNECTION) live_tag);

    if (NULL == p_xcon)
    {
        IRIS_LOG_WARN(("LIVE_XCON_INFO not found for LIVE_TAG %p", live_tag));
    }
    else
    {
        IRIS_LOG_MIL(("xconn [%d] susbtitution_status [%d]", p_xcon->m_xconnection, adsubst_status));
        switch(adsubst_status)
        {
            case E_IRIS_MPL_LIVE_ADSUBST_STATUS_STARTED:
                subst_payload.transition_type = E_XCONN_DAI_SESSION_LIVE_TO_SUBST_TRANSITION;
                break;

            case E_IRIS_MPL_LIVE_ADSUBST_STATUS_STOPPED:
                subst_payload.transition_type = E_XCONN_DAI_SESSION_SUBST_TO_LIVE_TRANSITION;
                break;

            default:
                subst_payload.transition_type = E_XCONN_DAI_SESSION_AD_SUBST_STATUS_NONE;
                IRIS_LOG_ERROR(("invalid Ad substitution status [%d]", adsubst_status));
                break;
        }
#ifdef IRIS_EXTERNAL_FS_SUPPORT
        IRIS_MPL_STORAGE_SetSubstStatus(adsubst_status);
#endif
        subst_payload.xconn = p_xcon->m_xconnection;
        XCONN_NotifySubstitutionStatus(&subst_payload);
    }
}

/*============================================================================*/
void IRIS_MPL_LIVE_RequestReset(_in_ IRIS_MPL_TAG live_tag)
{
    LIVE_XCON_INFO* p_xcon = IrisMplLive_GetInfoByXcon((XCONNECTION) live_tag);

    if (NULL == p_xcon)
    {
        IRIS_LOG_WARN(("LIVE_XCON_INFO not found for LIVE_TAG %p", live_tag));
    }
    else if (INJECTION_MGR_HANDLE_INVALID == p_xcon->m_inj_mgr_handle)
    {
        IRIS_LOG_WARN(("m_inj_mgr_handle not valid for XCON %u !",
                        p_xcon->m_xconnection));
    }
    else if (E_LIVE_XCON_STATE_RUNNING != p_xcon->m_state)
    {
        IRIS_LOG_WARN(("XCON %u: Reset not required at state %s !",
                        p_xcon->m_xconnection,
                        IrisMplLive_XconStateToStr(p_xcon->m_state)));
    }
    else
    {
        IRIS_IMPL_STATUS ret_stat = f_injmgr_if.Reset(p_xcon->m_inj_mgr_handle);
        IRIS_CHECK_STATUS_E(ret_stat, "INJECTION_MGR_IF::Reset() FAILED");
    }
}

/*============================================================================*/
IRIS_MPL_STATUS IRIS_MPL_LIVE_ControlLiveInput(
                            _in_ IRIS_MPL_TAG live_tag,
                            _in_ E_IRIS_MPL_COMP_TYPE component_type,
                            _in_ E_IRIS_MPL_LIVE_INPUT_CTRL live_input_ctrl)
{
    LIVE_XCON_INFO* p_xcon = IrisMplLive_GetInfoByXcon((XCONNECTION) live_tag);
    IRIS_IMPL_STATUS iris_stat = IRIS_IMPL_STATUS_FAILED;
    IRIS_MPL_STATUS mpl_stat = IRIS_MPL_STATUS_OK;

    if (NULL == p_xcon)
    {
        IRIS_LOG_WARN(("LIVE_XCON_INFO not found for LIVE_TAG %p", live_tag));
    }
    else if (INJECTION_MGR_HANDLE_INVALID == p_xcon->m_inj_mgr_handle)
    {
        IRIS_LOG_WARN(("m_inj_mgr_handle not valid for XCON %u !",
                        p_xcon->m_xconnection));
    }
    else
    {
        switch (live_input_ctrl)
        {
            case E_IRIS_MPL_LIVE_INPUT_CTRL_SUSPEND:
            {
                iris_stat = f_injmgr_if.DisableInputFiltering(
                                                    p_xcon->m_inj_mgr_handle,
                                                    component_type);
                if (!IRIS_SYSTEM_STATUS_IS_OK(iris_stat))
                {
                    IRIS_LOG_ERROR(("INJECTION_MGR_IF::DisableInputFiltering() FAILED"));
                    mpl_stat = IRIS_MPL_STATUS_FAILURE;
                }

                break;
            }

            case E_IRIS_MPL_LIVE_INPUT_CTRL_RESUME:
            {
                iris_stat = f_injmgr_if.EnableInputFiltering(
                                                    p_xcon->m_inj_mgr_handle,
                                                    component_type);
                if (!IRIS_SYSTEM_STATUS_IS_OK(iris_stat))
                {
                    IRIS_LOG_ERROR(("INJECTION_MGR_IF::EnableInputFiltering() FAILED"));
                    mpl_stat = IRIS_MPL_STATUS_FAILURE;
                }

                break;
            }

            case E_IRIS_MPL_LIVE_INPUT_CTRL_LAST:
            {
                IRIS_LOG_ERROR(("INVALID E_IRIS_MPL_LIVE_INPUT_CTRL %d",
                                live_input_ctrl));
                mpl_stat = IRIS_MPL_STATUS_INVALID_PARAM;
                break;
            }
        }
    }

    return mpl_stat;
}


/* ========================================================================= */
/*                         MODULE INTERFACE FUNCTIONS                        */
/* ========================================================================= */

/*============================================================================*/

IRIS_MPL_STATUS IRIS_MPL_LIVE_IMPL_GetCurrentLiveStreamInfo(IRIS_MPL_LIVE_STREAM_INFO *p_mpl_stream_info)
{
    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;
    uint32_t         nvram_iris_enabled_val = 0;
    E_IRIS_CLIENT_API_CHANNEL_STATUS channel_status;

    if( p_mpl_stream_info == NULL )
    {
        IRIS_LOG_ERROR(("Invalid main stream info param..!!"));
        status = IRIS_MPL_STATUS_INVALID_PARAM;
    }
    else
    {
        /* get the recently updated the PAM default attr value stored in NVRAM */
        if (!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_STORAGE_INTERNAL_GetIRISEnabledValue (&nvram_iris_enabled_val)))
        {
            IRIS_LOG_ERROR(("IRIS_MPL_STORAGE_INTERNAL_GetIRISEnabledValue() FAILED"));
        }
        else
        {
            f_live_stream_info.iris_dynamic_val = nvram_iris_enabled_val;

#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
            if ((nvram_iris_enabled_val == f_cfg.iris_dynamic_disabled_val) ||
#ifdef DISABLE_IRIS_FOR_PAM_DEFAULT_VALUE
                (nvram_iris_enabled_val == f_cfg.iris_dynamic_default_val) ||
#endif
                (nvram_iris_enabled_val == f_cfg.iris_dynamic_delete_val))
            {
                f_live_stream_info.isirisenabled = false;
            }
            else
            {
                f_live_stream_info.isirisenabled = true;
            }

            /* Fill the tenant id src */
            f_live_stream_info.isTenantIdFrmNIT = IRIS_MPL_DATA_IsTenatIDRetFrmNIT();
#else
            if ((nvram_iris_enabled_val == f_cfg.iris_dynamic_disabled_val) ||
#ifdef DISABLE_IRIS_FOR_PAM_DEFAULT_VALUE
                (nvram_iris_enabled_val == f_cfg.iris_dynamic_default_val) ||
#endif
                (nvram_iris_enabled_val == f_cfg.iris_dynamic_delete_val))
            {
                f_live_stream_info.isirisenabled = false;
            }
            else
            {
                f_live_stream_info.isirisenabled = true;
            }
#endif /* ENABLE_IRIS_MPL_IP_SUPPORT */
        }

        /* Check the service is available in CWT or not on every time invoke the diagnostic screen */
        channel_status = IRIS_CLIENT_API_IsIrisEnabledLiveService(
                                                                f_live_stream_info.onid,
                                                                f_live_stream_info.tsid,
                                                                f_live_stream_info.sid);
        switch (channel_status)
        {
            case E_IRIS_CLIENT_API_CHANNEL_STATUS_FOUND:
                f_live_stream_info.is_service_in_cwt = true;
                break;

            case E_IRIS_CLIENT_API_CHANNEL_STATUS_IRIS_DISABLED:
            case E_IRIS_CLIENT_API_CHANNEL_STATUS_CWT_NOT_FOUND:
            case E_IRIS_CLIENT_API_CHANNEL_STATUS_UNKNOWN:
            case E_IRIS_CLIENT_API_CHANNEL_STATUS_EMPTY_CHANNEL_LIST:
            case E_IRIS_CLIENT_API_CHANNEL_STATUS_NOT_FOUND:
            default:
                f_live_stream_info.is_service_in_cwt = false;
                break;
        }

        *p_mpl_stream_info = f_live_stream_info;
    }

    return status;
}

/*============================================================================*/

IRIS_IMPL_STATUS IRIS_MPL_LIVE_IMPL_Init(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;

    IRIS_MPL_LIVE_INJMGR_GetClassIF(&f_injmgr_if);

    ret_stat = IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(DIAG_SEGMENT_NAME,
                                                 strlen(DIAG_SEGMENT_NAME),
                                                 &g_IRIS_MPL_LIVE_logging_id);
    IRIS_CHECK_STATUS_AB(ret_stat,
                "IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(%s) FAILED, status:0X%X",
                DIAG_SEGMENT_NAME, ret_stat);

    ret_stat = IrisMplLive_ReadConfig();
    IRIS_CHECK_STATUS_AB(ret_stat, "IrisMplLive_ReadConfig() FAILED");

    ret_stat = f_injmgr_if.Init();
    IRIS_CHECK_STATUS_AB(ret_stat, "INJECTION_MGR_IF::Init() FAILED");

EXIT_POINT:
    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_IMPL_Term(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;
    uint32_t idx = 0u;

    /* Term() should only be called after all XCONs destroyed. If not, FATAL */
    for (idx = 0u; idx < ARRAY_SIZE(f_live_xcons); idx++)
    {
        if (XCONNECTION_INVALID != f_live_xcons[idx].m_xconnection)
        {
            IRIS_LOG_FATAL(("XCON %u, state %s: Term() before XCON DESTROY unsupported !!!",
                            f_live_xcons[idx].m_xconnection,
                            IrisMplLive_XconStateToStr(f_live_xcons[idx].m_state)));
            ret_stat = IRIS_IMPL_STATUS_FAILED;
        }
    }

    ret_stat = f_injmgr_if.Term();
    IRIS_CHECK_STATUS_E(ret_stat, "INJECTION_MGR_IF::Term() FAILED");

    ret_stat = IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(g_IRIS_MPL_LIVE_logging_id);
    IRIS_CHECK_STATUS_E(ret_stat, "IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(%s) FAILED, status:0X%X",
                        DIAG_SEGMENT_NAME, ret_stat);

    return ret_stat;
}

/*============================================================================*/
dai_uint64_t IRIS_MPL_LIVE_IMPL_GetCurrentVideoDisplayPTS (void)
{
    IRIS_MPL_STATUS mpl_stat = IRIS_MPL_STATUS_OK;
    IRIS_MPL_PTS_t display_pts = {0};
    dai_uint64_t display_pts_64 = IRIS_IMPL_UTIL_PTS_INVALID;

    if (XCONNECTION_INVALID != f_running_live_tag)
    {
        mpl_stat = IRIS_MPL_LIVE_GetDisplayPTS(f_running_live_tag,
                                               &display_pts);
        if (mpl_stat == IRIS_MPL_STATUS_OK)
        {
            display_pts_64 = IRIS_IMPL_UTIL_PTS_FROM_U32(display_pts.high, display_pts.low);
        }
        else
        {
            IRIS_LOG_ERROR(("IRIS_MPL_LIVE_GetDisplayPTS Failed. Err %u", mpl_stat));
        }
    }

    return display_pts_64;
}

/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/*---------------------------------------------------------------------------*/
static void IrisMplLive_XconDaiSessEventCb(E_XCONN_DAI_SESSION_EVENT event,
                                            XCONN_DAI_SESSION_EVENT_DATA data)
{
    LIVE_XCON_INFO* p_xcon = NULL;

    if ((XCONNTYPE_LIVE_VIEWING != data.xconn_type))
    {
        IRIS_LOG_MIL(("XCON %u: SKIPPING NOT INTERESTED XCON_TYPE %d",
                        data.xconn, data.xconn_type));
        return;
    }

    if (E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CREATE == event)
    {
        p_xcon = IrisMplLive_GetInfoByXcon(XCONNECTION_INVALID);
        if (NULL == p_xcon)
        {
            IRIS_LOG_ERROR(("XCON %u: Unable to allocate LIVE_XCON_INFO entry",
                            data.xconn));
            return;
        }
    }
    else
    {
        p_xcon = IrisMplLive_GetInfoByXcon(data.xconn);
        if (NULL == p_xcon)
        {
            IRIS_LOG_WARN(("LIVE_XCON_INFO not found for XCON %u",
                            data.xconn));
            return;
        }
    }

    switch (event)
    {
        case E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CREATE:
            IrisMplLive_OnXconCreateHandler(p_xcon, &data);
            break;

        case E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CONFIGURED:
            IrisMplLive_OnXconConfigHandler(p_xcon, &data);
            break;

        case E_XCONN_DAI_SESSION_EVENT_ON_XCONN_RUN:
            IrisMplLive_OnXconRunHandler(p_xcon, &data);
            break;

        case E_XCONN_DAI_SESSION_EVENT_ON_XCONN_STOP:
            IrisMplLive_OnXconStopHandler(p_xcon, &data);
            break;

        case E_XCONN_DAI_SESSION_EVENT_ON_XCONN_FREE:
            IrisMplLive_OnXconFreeHandler(p_xcon, &data);
            break;

        case E_XCONN_DAI_SESSION_EVENT_ON_XCONN_DESTROYED:
            IrisMplLive_OnXconDestroyedHandler(p_xcon, &data);
            break;

        case E_XCONN_DAI_SESSION_EVENT_ON_FAILURE:
            IrisMplLive_OnXconFailHandler(p_xcon, &data);
            break;

        case E_XCONN_DAI_SESSION_EVENT_ON_COMP_SELECT:
            IrisMplLive_OnXconCompSelectHandler(p_xcon, &data);
            break;

        case E_XCONN_DAI_SESSION_EVENT_ON_COMP_CONTROL:
            IrisMplLive_OnXconCompControlHandler(p_xcon, &data);
            break;

        case E_XCONN_DAI_SESSION_EVENT_ON_FRAME_PRESENTED:
            IrisMplLive_OnXconFramePresentedHandler(p_xcon, &data);
            break;

        case E_XCONN_DAI_SESSION_EVENT_ON_PMT_UPDATE:
            IrisMplLive_OnXconPmtUpdateHandler(p_xcon, &data);
            break;

        case E_XCONN_DAI_SESSION_EVENT_ON_CA_INFO:
            IrisMplLive_OnXconCaInfoHandler(p_xcon, &data);
            break;

        case E_XCONN_DAI_SESSION_EVENT_ON_CLOCK_PRIMED:
            IrisMplLive_OnXconClockPrimedHandler(p_xcon, &data);
            break;

        case E_XCONN_DAI_SESSION_EVENT_ON_VIDEO_PARAMS_UPDATE:
            IrisMplLive_OnXconVideoParamUpdateHandler(p_xcon, &data);
            break;

        case E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CREATED:
        case E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CONFIGURE:
        case E_XCONN_DAI_SESSION_EVENT_ON_XCONN_RUNNING:
        case E_XCONN_DAI_SESSION_EVENT_ON_XCONN_STOPPED:
        case E_XCONN_DAI_SESSION_EVENT_ON_XCONN_FREED:
        case E_XCONN_DAI_SESSION_EVENT_ON_XCONN_DESTROY:
            IRIS_LOG_WARN(("Skipping event %d !!", event));
            break;

        case E_XCONN_DAI_SESSION_EVENT_NONE:
            IRIS_LOG_FATAL(("INVALID event %d !!!", event));
            break;
    }
}
#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
/*---------------------------------------------------------------------------*/
static bool IsIrisEnabledLiveService(uint16_t onid, uint16_t tsid, uint16_t sid)
{
    bool is_iris_live_service = false;
    E_IRIS_CLIENT_API_CHANNEL_STATUS channel_status;
    static bool is_bootup_service = true;
    uint32_t nvram_iris_enabled_val;

    if (!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_STORAGE_INTERNAL_GetIRISEnabledValue (&nvram_iris_enabled_val)))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_STORAGE_INTERNAL_GetIRISEnabledValue() FAILED"));
    }
    else
    {
        /* default set as true (IRIS enabled by PAM) on every channel change */
        f_live_stream_info.isirisenabled = true;

        if ((nvram_iris_enabled_val == f_cfg.iris_dynamic_disabled_val) ||
#ifdef DISABLE_IRIS_FOR_PAM_DEFAULT_VALUE
            (nvram_iris_enabled_val == f_cfg.iris_dynamic_default_val) ||
#endif
            (nvram_iris_enabled_val == f_cfg.iris_dynamic_delete_val))
        {
            /* IRIS disabled by PAM */
            f_live_stream_info.isirisenabled = false;
        }

        /*Retrieve iris Enabled status from client*/
        f_live_stream_info.is_service_in_cwt = false;
        channel_status = IRIS_CLIENT_API_IsIrisEnabledLiveService(onid, tsid, sid);
        switch (channel_status)
        {
            /* If CHANNEL Found in channel list*/
            case E_IRIS_CLIENT_API_CHANNEL_STATUS_FOUND:
            {
                f_live_stream_info.is_service_in_cwt = true;
                is_iris_live_service = true;
            }
            break;

            case E_IRIS_CLIENT_API_CHANNEL_STATUS_IRIS_DISABLED:
            case E_IRIS_CLIENT_API_CHANNEL_STATUS_CWT_NOT_FOUND:
            case E_IRIS_CLIENT_API_CHANNEL_STATUS_UNKNOWN:
            case E_IRIS_CLIENT_API_CHANNEL_STATUS_EMPTY_CHANNEL_LIST:
            case E_IRIS_CLIENT_API_CHANNEL_STATUS_NOT_FOUND:
            case E_IRIS_CLIENT_API_CHANNEL_STATUS_CH_LIST_NOT_FOUND:
            {
                is_iris_live_service = false;
            }
            break;

            default:
                IRIS_LOG_ERROR(("Unhandled CHANNEL_STATUS %d !!", channel_status));
                is_iris_live_service = false;
                break;
        }

        /* Though channel is present in CWT/Ip channel list, if IRIS is disabled by PAM/subscriber info,
         * we consider as non-iris service.
         */
        if (false == f_live_stream_info.isirisenabled)
        {
            is_iris_live_service = false;
        }
    }

    /* bootup service is SW mode applicable cases : 1. Iris enabled in NVRAM. 2. First boot after NVRAM reset
     * bootup service is SW mode not applicable case : Iris disabled in NVRAM
     */
    if (is_bootup_service &&
       (nvram_iris_enabled_val != f_cfg.iris_dynamic_disabled_val))
    {
        IRIS_LOG_MIL(("Bootup Service considered as iris service"));
        is_iris_live_service = true;
        is_bootup_service = false;
        f_live_stream_info.isirisenabled = true;
    }

#ifdef ENABLE_VSTB_PROFILE
     if (f_live_stream_info.isirisenabled)
     	{
       is_iris_live_service = true;
       f_live_stream_info.is_service_in_cwt = true;
     	}
#endif

    return is_iris_live_service;
}

#else
/*---------------------------------------------------------------------------*/
static bool IsIrisEnabledLiveService(uint16_t onid, uint16_t tsid, uint16_t sid)
{
    bool is_iris_live_service = false;
    uint32_t nvram_iris_enabled_val;
    E_IRIS_CLIENT_API_CHANNEL_STATUS channel_status;

    if (!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_STORAGE_INTERNAL_GetIRISEnabledValue (&nvram_iris_enabled_val)))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_STORAGE_INTERNAL_GetIRISEnabledValue() FAILED"));
    }
    else
    {
        /* default set as true (IRIS enabled by PAM) on every channel change */
        f_live_stream_info.isirisenabled = true;

        if ((nvram_iris_enabled_val == f_cfg.iris_dynamic_disabled_val) ||
#ifdef DISABLE_IRIS_FOR_PAM_DEFAULT_VALUE
            (nvram_iris_enabled_val == f_cfg.iris_dynamic_default_val) ||
#endif
            (nvram_iris_enabled_val == f_cfg.iris_dynamic_delete_val))
        {
            /* IRIS disabled by PAM */
            f_live_stream_info.isirisenabled = false;
        }

        /* default set as false on every channel change */
        f_live_stream_info.is_service_in_cwt = false;

        /* query the CWT channel status to find sw injection needs to
         * configured and also for on screen daignostic.
         */
        channel_status = IRIS_CLIENT_API_IsIrisEnabledLiveService(
                                                                    onid, tsid, sid);
            switch (channel_status)
            {
                /* If CHANNEL in CWT means IRIS service, so return 'true' */
                case E_IRIS_CLIENT_API_CHANNEL_STATUS_FOUND:
                    is_iris_live_service = true;
                    f_live_stream_info.is_service_in_cwt = true;
                    break;

                /* If CWT not yet received or UNKNOWN (ATM not inited), return 'true'
                 * to allow IRIS in bootup service */
                case E_IRIS_CLIENT_API_CHANNEL_STATUS_CWT_NOT_FOUND:
                case E_IRIS_CLIENT_API_CHANNEL_STATUS_UNKNOWN:
                {
                    /* check SCD service availability in the tuned carrier
                     * if SCD is available then return iris live service as TRUE otherwise FALSE.
                     */
                    if(f_cfg.iris_service_disable_as_default == FALSE)
                    {
                        if (TRUE == IRIS_MPL_DATA_API_IsSCDServiceAvailable(onid, tsid))
                        {
                            IRIS_LOG_WARN(("CHANNEL_STATUS is %d and SCD service is availed. returning true",
                                            channel_status));
                            is_iris_live_service = true;
                        }
                        else
                        {
                            IRIS_LOG_WARN(("CHANNEL_STATUS is %d and SCD service is not availed. returning false",
                                           channel_status));
                            is_iris_live_service = false;
                        }
                    }
                    else
                    {
                        is_iris_live_service = false;
                    }
                }
                    break;

                /* If EMPTY_CHANNEL_LIST/CHANNEL_NOT_FOUND means not IRIS service,
                 * so return 'false'*/
                case E_IRIS_CLIENT_API_CHANNEL_STATUS_EMPTY_CHANNEL_LIST:
                case E_IRIS_CLIENT_API_CHANNEL_STATUS_NOT_FOUND:
                    is_iris_live_service = false;
                    break;

                default:
                    IRIS_LOG_ERROR(("Unhandled CHANNEL_STATUS %d !!", channel_status));
                    is_iris_live_service = false;
                    break;
            }

        /* Though channel is present in CWT, if IRIS is disabled by PAM,
         * we consider as non-iris service.
         */
        if (false == f_live_stream_info.isirisenabled)
        {
            is_iris_live_service = false;
        }
        /*PAM is enabled but D1 List is not there means consider
         *all iris service as HW service even though CWT is available.
         */
        else if(IRIS_MPL_DATA_API_IsSCDD1Available() == false)
        {
            is_iris_live_service = false;
        }
    }

#ifdef ENABLE_VSTB_PROFILE
     if (f_live_stream_info.isirisenabled)
     	{
       is_iris_live_service = true;
       f_live_stream_info.is_service_in_cwt = true;    
     	}
#endif

    return is_iris_live_service;
}
#endif

/*---------------------------------------------------------------------------*/
static void IrisMplLive_OnXconCreateHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data)
{
    bool is_iris_live_service = false;

    IRIS_LOG_MIL(("trace,xcon create XCON %u onid %d tsid %d sid %d",
                    p_event_data->xconn,
                    p_event_data->service_ref.original_network_id,
                    p_event_data->service_ref.transport_stream_id,
                    p_event_data->service_ref.service_id));
#ifdef ENABLE_IRIS_BOOTUP_TIME_LOG
        struct timespec ts;
        (void)clock_gettime(CLOCK_MONOTONIC, &ts);
        memset(buffers, 0, 256);
        snprintf(buffers, sizeof(buffers),"BOOTUP TRACE > XCON Create On Create %u sec %u msec",ts.tv_sec, (ts.tv_nsec / (1000 * 1000) ));
        DAI_PROBE_BootupData_Insert(buffers);
#endif
    /* Reset Live Stream Info*/
    IrisMplLive_ResetMplStreamInfo();

    /* NOTE: No need to check STATE as initial state set by this function */

    p_xcon->m_xconnection = p_event_data->xconn;

    p_xcon->m_inj_mgr_handle = INJECTION_MGR_HANDLE_INVALID;

    p_xcon->m_onid = p_event_data->service_ref.original_network_id;
    p_xcon->m_tsid = p_event_data->service_ref.transport_stream_id;
    p_xcon->m_sid = p_event_data->service_ref.service_id;

    p_xcon->m_subst_disable_reason_mask = LIVE_SUBST_DISABLE_REASON_NONE;
    IrisMplLive_SetSubstDisableReason(p_xcon,
                            LIVE_SUBST_DISABLE_REASON_FRAME_NOT_PRESENTED);
    IrisMplLive_SetSubstDisableReason(p_xcon,
                            LIVE_SUBST_DISABLE_REASON_STEADY_STATE_DELAY);
    p_xcon->m_curr_subst_ctrl_status = E_IRIS_SUBST_CONTROL_STATUS_DISABLED;

    p_xcon->m_selected_video.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
    p_xcon->m_selected_video.comp_espid = IRIS_TSPID_INVALID;
    p_xcon->m_selected_video.comp_status = E_IRIS_MPL_COMP_STATUS_STOPPED;
    p_xcon->m_selected_video.comp_encoding_type =
                                        E_IRIS_MPL_COMP_ENCODING_TYPE_UNDEF;
    p_xcon->m_selected_video.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_UNDEFINED;
    p_xcon->m_selected_video.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_UNDEFINED;

    p_xcon->m_selected_audio.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
    p_xcon->m_selected_audio.comp_espid = IRIS_TSPID_INVALID;
    p_xcon->m_selected_audio.comp_status = E_IRIS_MPL_COMP_STATUS_STOPPED;
    p_xcon->m_selected_audio.comp_encoding_type =
                                        E_IRIS_MPL_COMP_ENCODING_TYPE_UNDEF;

    p_xcon->m_video_decoder_fd = DAI_DEVICE_HANDLE_INVALID;
    p_xcon->m_steady_state_delay_timer_handle = TIMER_HANDLE_INVALID;

    /*Store Player Operation Mode as HW in Live Stream Info*/
    f_live_stream_info.player_operation_mode = E_IRIS_MPL_LIVE_OPERATION_MODE_HARDWARE;

    is_iris_live_service = IsIrisEnabledLiveService(p_xcon->m_onid,
                                                    p_xcon->m_tsid,
                                                    p_xcon->m_sid);
    if ((p_event_data->is_sat_frontend) &&
        ((E_IRIS_MPL_LIVE_OPERATION_MODE_SOFTWARE == f_cfg.live_operation_mode) ||
         ((E_IRIS_MPL_LIVE_OPERATION_MODE_HYBRID == f_cfg.live_operation_mode) &&
          (is_iris_live_service))))
    {
        if (OK != XCSetLiveSubstitutionAvailableStatus(p_xcon->m_xconnection,
                                                       TRUE))
        {
            IRIS_LOG_ERROR(("XCSetLiveSubstitutionAvailableStatus() FAILED !!"));
            IrisMplLive_SetXconState(p_xcon, E_LIVE_XCON_STATE_IRIS_DISABLED);
            f_live_stream_info.splice_pid = IRIS_TSPID_INVALID;

        }
        else
        {
            IrisMplLive_SetXconState(p_xcon, E_LIVE_XCON_STATE_CREATED);

            /*Store Player Operation Mode as SW in Live Stream Info*/
            f_live_stream_info.player_operation_mode = E_IRIS_MPL_LIVE_OPERATION_MODE_SOFTWARE;
        }
    }
    else
    {
        IRIS_LOG_MIL(("XCON %u: IS_SATELLITE_FRONTEND %s, IS_IRIS_LIVE %s, "
                       "LIVE_OPERATION_MODE %s => NOT INTERESTED",
                        p_xcon->m_xconnection,
                        (p_event_data->is_sat_frontend) ? "true" : "false",
                        (is_iris_live_service) ? "true" : "false",
                        IrisMplLive_LiveOpModeToStr(f_cfg.live_operation_mode)));
        IrisMplLive_SetXconState(p_xcon, E_LIVE_XCON_STATE_IRIS_DISABLED);
        (void) XCSetLiveSubstitutionAvailableStatus(p_xcon->m_xconnection,
                                                    FALSE);
        f_live_stream_info.splice_pid = IRIS_TSPID_INVALID;
    }

    /*Store Service Parameters in Live Stream Info*/
    f_live_stream_info.onid = p_xcon->m_onid;
    f_live_stream_info.tsid = p_xcon->m_tsid;
    f_live_stream_info.sid = p_xcon->m_sid;

    /*Send Live Tune Start Data to Probe*/
    IRIS_MPL_PROBE_LIVE_TUNE_DATA(p_xcon->m_onid,
                                  p_xcon->m_tsid,
                                  p_xcon->m_sid,
                                  true,
                                  f_live_stream_info.is_service_in_cwt,
                                  p_event_data->is_sat_frontend,
                                  f_live_stream_info.player_operation_mode,
                                  f_live_stream_info.isirisenabled);
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_OnXconConfigHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_MIL(("trace,xcon configured XCON %u", p_event_data->xconn));

    switch (p_xcon->m_state)
    {
        case E_LIVE_XCON_STATE_IRIS_DISABLED:
            break;

        case E_LIVE_XCON_STATE_CREATED:
        {
            IrisMplLive_SetXconState(p_xcon, E_LIVE_XCON_STATE_CONFIGURED);

            /* We create TSPUSH object only at Configured state to ensure
             * that previous LIVE is destroyed. */
            ret_stat = f_injmgr_if.Create((DAI_SESSION_HANDLE) p_xcon->m_xconnection,
                                        &p_xcon->m_inj_mgr_handle);
            IRIS_CHECK_STATUS_E(ret_stat, "INJECTION_MGR_IF::Create() FAILED stat:%x", ret_stat);

            if (INJECTION_MGR_HANDLE_INVALID != p_xcon->m_inj_mgr_handle)
            {
                ret_stat = f_injmgr_if.Configure(p_xcon->m_inj_mgr_handle);
                IRIS_CHECK_STATUS_E(ret_stat, "INJECTION_MGR_IF::Configure() FAILED stat:%x", ret_stat);
            }

            break;
        }

        default:
            IRIS_LOG_FATAL(("XCONN_CONFIGURED not expected at state %s !!!",
                            IrisMplLive_XconStateToStr(p_xcon->m_state)));
            break;
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_OnXconRunHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data)
{
    bool update_inhibit_mask = false;
    bool run_injmgr = false;

    IRIS_LOG_MIL(("trace,xcon run XCON %u", p_event_data->xconn));

    /* XCONN_RUN will only be notified when a valid PMT is available so that
     * we are no longer in SIGNAL_LOST, SERVICE_OFF_AIR or SERVICE_STOP error conditon. */
    IrisMplLive_ClearSubstDisableReason(p_xcon,
                                LIVE_SUBST_DISABLE_REASON_SIGNAL_LOST);
    IrisMplLive_ClearSubstDisableReason(p_xcon,
                                LIVE_SUBST_DISABLE_REASON_SERVICE_OFF_AIR);
    IrisMplLive_ClearSubstDisableReason(p_xcon,
                                LIVE_SUBST_DISABLE_REASON_SERVICE_STOP);
    IrisMplLive_NotifySubstCtrlStatus(p_xcon);

    /* For probe */
    f_running_live_tag = p_xcon->m_xconnection;

    switch (p_xcon->m_state)
    {
        case E_LIVE_XCON_STATE_IRIS_DISABLED:
            /*Store PCR PID in Live Stream Info for IRIS Disabled Service*/
            f_live_stream_info.pcr_pid = (INVALID_PID == p_event_data->pcr_pid) ?
                                                    IRIS_TSPID_INVALID :
                                                    p_event_data->pcr_pid;
            f_live_stream_info.splice_pid = (INVALID_PID == p_event_data->splice_pid) ?
                                            IRIS_TSPID_INVALID :
                                            p_event_data->splice_pid;
            break;

        case E_LIVE_XCON_STATE_CONFIGURED:
            p_xcon->m_service_info.pcr_pid = (INVALID_PID == p_event_data->pcr_pid) ?
                                                    IRIS_TSPID_INVALID :
                                                    p_event_data->pcr_pid;
            p_xcon->m_service_info.splice_pid = (INVALID_PID == p_event_data->splice_pid) ?
                                                    IRIS_TSPID_INVALID :
                                                    p_event_data->splice_pid;
            IrisMplLive_SetXconState(p_xcon, E_LIVE_XCON_STATE_RUNNING);

            IrisMplLive_NotifyServiceStart(p_xcon);
            update_inhibit_mask = true;
            run_injmgr = true;

            /*Store PCR PID in Live Stream Info for IRIS Enabled Service*/
            f_live_stream_info.pcr_pid = p_xcon->m_service_info.pcr_pid;
            f_live_stream_info.splice_pid = p_xcon->m_service_info.splice_pid;
            break;

        case E_LIVE_XCON_STATE_STOPPED:
            /* SERVICE_START previously notified so should not notify again */
            IrisMplLive_SetXconState(p_xcon, E_LIVE_XCON_STATE_RUNNING);
            update_inhibit_mask = true;
            run_injmgr = true;
            break;

        default:
            IRIS_LOG_FATAL(("XCONN_RUN not expected at state %s !!!",
                            IrisMplLive_XconStateToStr(p_xcon->m_state)));
            break;
    }

    if (update_inhibit_mask)
    {
        /* XCONN_RUN will only be notified when a valid PMT is available so we
         * can no longer be in SIGNAL_LOST, SERVICE_OFF_AIR or SERVICE_STOP error conditon. */
        IrisMplLive_ClearSubstDisableReason(p_xcon,
                                LIVE_SUBST_DISABLE_REASON_SIGNAL_LOST);
        IrisMplLive_ClearSubstDisableReason(p_xcon,
                                LIVE_SUBST_DISABLE_REASON_SERVICE_OFF_AIR);
        IrisMplLive_ClearSubstDisableReason(p_xcon,
                                    LIVE_SUBST_DISABLE_REASON_SERVICE_STOP);
        IrisMplLive_NotifySubstCtrlStatus(p_xcon);
    }

    if (run_injmgr)
    {
        if (INJECTION_MGR_HANDLE_INVALID != p_xcon->m_inj_mgr_handle)
        {
            IRIS_IMPL_STATUS ret_stat = f_injmgr_if.Run(p_xcon->m_inj_mgr_handle);
            IRIS_CHECK_STATUS_E(ret_stat, "INJECTION_MGR_IF::Run() FAILED stat:%x", ret_stat);
        }
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_NotifyServiceStart(LIVE_XCON_INFO* p_xcon)
{
    IRIS_MPL_LIVE_EVENT live_event = {0};

    if (p_xcon->m_is_service_start_notified)
    {
        IRIS_LOG_WARN(("XCON %u: SERVICE_START already notified !",
                        p_xcon->m_xconnection));
    }
    else
    {
        live_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_START;
        live_event.live_tag = (IRIS_MPL_TAG) p_xcon->m_xconnection;
        live_event.u.service_start.onid = p_xcon->m_onid;
        live_event.u.service_start.tsid = p_xcon->m_tsid;
        live_event.u.service_start.sid = p_xcon->m_sid;
        live_event.u.service_start.serv_info = p_xcon->m_service_info;
        live_event.u.service_start.subst_ctrl.subst_ctrl_status =
                                            p_xcon->m_curr_subst_ctrl_status;
        live_event.u.service_start.subst_ctrl.p_reason_code_str =
                                IrisMplLive_SubstDisableReasonToStr(
                                        p_xcon->m_subst_disable_reason_mask);

        p_xcon->m_is_service_start_notified = true;

        f_fp_live_event_handler(&live_event);

    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_OnXconStopHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_MIL(("trace,xcon stop XCON %u", p_event_data->xconn));

    switch (p_xcon->m_state)
    {
        case E_LIVE_XCON_STATE_IRIS_DISABLED:
            break;

        case E_LIVE_XCON_STATE_RUNNING:
        {
            if (TIMER_HANDLE_INVALID != p_xcon->m_steady_state_delay_timer_handle)
            {
                status = IRIS_IMPL_ClearTimeout(p_xcon->m_steady_state_delay_timer_handle);

                if (IRIS_IMPL_STATUS_OK != status)
                {
                    IRIS_LOG_ERROR(("IRIS_IMPL_ClearTimeout() FAILED status:%x", status));
                }

                p_xcon->m_steady_state_delay_timer_handle = TIMER_HANDLE_INVALID;
            }

            if (INJECTION_MGR_HANDLE_INVALID != p_xcon->m_inj_mgr_handle)
            {
                IRIS_IMPL_STATUS ret_stat = f_injmgr_if.Stop(p_xcon->m_inj_mgr_handle);
                IRIS_CHECK_STATUS_E(ret_stat, "INJECTION_MGR_IF::Stop() FAILED stat:%x", ret_stat);
            }

            IrisMplLive_SetXconState(p_xcon, E_LIVE_XCON_STATE_STOPPED);

            IrisMplLive_SetSubstDisableReason(p_xcon,
                                        LIVE_SUBST_DISABLE_REASON_SERVICE_STOP);

            IrisMplLive_NotifySubstCtrlStatus(p_xcon);
            break;
        }

        default:
            IRIS_LOG_FATAL(("XCONN_STOP not expected at state %s !!!",
                            IrisMplLive_XconStateToStr(p_xcon->m_state)));
            break;
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_OnXconFreeHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data)
{
    IRIS_LOG_MIL(("trace,xcon free XCON %u", p_event_data->xconn));

    switch (p_xcon->m_state)
    {
        case E_LIVE_XCON_STATE_IRIS_DISABLED:
            break;

        case E_LIVE_XCON_STATE_CREATED:
            /* Even when ON_XCONN_CONFIGURED not received (for example because
             * of SIGNAL_LOSS or user did zap before signal lock or PMT), we
             * can receive ON_XCONN_FREE so allow that. */
            break;

        case E_LIVE_XCON_STATE_CONFIGURED:
        case E_LIVE_XCON_STATE_STOPPED:
        {
            IrisMplLive_SetXconState(p_xcon, E_LIVE_XCON_STATE_FREED);
            IrisMplLive_ClearSubstDisableReason(p_xcon,
                                    LIVE_SUBST_DISABLE_REASON_STEADY_STATE_DELAY);

            /* For probe */
            f_running_live_tag = XCONNECTION_INVALID;

            if (INJECTION_MGR_HANDLE_INVALID != p_xcon->m_inj_mgr_handle)
            {
                IRIS_IMPL_STATUS ret_stat = f_injmgr_if.Free(p_xcon->m_inj_mgr_handle);
                IRIS_CHECK_STATUS_E(ret_stat, "INJECTION_MGR_IF::Free() FAILED stat:%x", ret_stat);

                ret_stat = f_injmgr_if.Destroy(p_xcon->m_inj_mgr_handle);
                IRIS_CHECK_STATUS_E(ret_stat, "INJECTION_MGR_IF::Destroy() FAILED stat:%x", ret_stat);
            }

            /* If we are in CONFIGURED state, then SERVICE_START not yet
             * notified so not notifying SERVICE_STOP */
            if (E_LIVE_XCON_STATE_CONFIGURED != p_xcon->m_state)
            {
                IrisMplLive_NotifyServiceStop(p_xcon);
            }

            break;
        }

        default:
            IRIS_LOG_FATAL(("XCONN_FREE not expected at state %s !!!",
                            IrisMplLive_XconStateToStr(p_xcon->m_state)));
            break;
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_NotifyServiceStop(LIVE_XCON_INFO* p_xcon)
{
    IRIS_MPL_LIVE_EVENT live_event = {0};

    if (p_xcon->m_is_service_start_notified)
    {
        live_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_STOP;
        live_event.live_tag = (IRIS_MPL_TAG) p_xcon->m_xconnection;

        p_xcon->m_is_service_start_notified = false;

        f_fp_live_event_handler(&live_event);

    }
    else
    {
        IRIS_LOG_WARN(("XCON %u: SERVICE_STOP not yet notified !",
                        p_xcon->m_xconnection));
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_OnXconDestroyedHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data)
{
    IRIS_LOG_MIL(("trace,xcon destroyed XCON %u", p_event_data->xconn));

    switch (p_xcon->m_state)
    {
        case E_LIVE_XCON_STATE_IRIS_DISABLED:
        case E_LIVE_XCON_STATE_FREED:
        case E_LIVE_XCON_STATE_CREATED:
            IrisMplLive_SetXconState(p_xcon, E_LIVE_XCON_STATE_UNDEF);
            p_xcon->m_xconnection = XCONNECTION_INVALID;
            break;

        default:
            IRIS_LOG_FATAL(("XCONN_DESTROYED not expected at state %s !!!",
                            IrisMplLive_XconStateToStr(p_xcon->m_state)));
            break;
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_OnXconFailHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data)
{
    IRIS_LOG_MIL(("trace,xcon fail XCON %u", p_event_data->xconn));

    /* NOTE: These errors also stop one or more components and there is no
     * indication from middleware when the error is cleared.
     * So we clear these errors in IrisMplLive_OnXconCompControlHandler. */
    switch (p_event_data->failure_type)
    {
        case E_XCONN_DAI_SESSION_FAILURE_TYPE_SIGNAL_LOSS:
            IrisMplLive_SetSubstDisableReason(p_xcon,
                                    LIVE_SUBST_DISABLE_REASON_SIGNAL_LOST);
            break;

        case E_XCONN_DAI_SESSION_FAILURE_TYPE_CA_ERROR:
            IrisMplLive_SetSubstDisableReason(p_xcon,
                                    LIVE_SUBST_DISABLE_REASON_CA_ERROR);
            break;

        case E_XCONN_DAI_SESSION_FAILURE_TYPE_PMT_TIMEOUT:
            IrisMplLive_SetSubstDisableReason(p_xcon,
                                    LIVE_SUBST_DISABLE_REASON_SERVICE_OFF_AIR);
            break;

        case E_XCONN_DAI_SESSION_FAILURE_TYPE_CARD_ERROR:
            IrisMplLive_SetSubstDisableReason(p_xcon,
                                    LIVE_SUBST_DISABLE_REASON_CARD_REMOVED);
            break;

        case E_XCONN_DAI_SESSION_FAILURE_TYPE_NONE:
            IRIS_LOG_ERROR(("INVALID XCONN_DAI_SESSION_FAILURE_TYPE %d !!",
                            p_event_data->ca_info_type));
            break;

        default:
            IRIS_LOG_ERROR(("UNHANDLED XCONN_DAI_SESSION_FAILURE_TYPE %d !!",
                            p_event_data->ca_info_type));
            break;
    }

    IrisMplLive_NotifySubstCtrlStatus(p_xcon);
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_OnXconCompSelectHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data)
{
    bool can_process = false;

    IRIS_LOG_MIL(("trace,xcon CompSelect XCON %u", p_event_data->xconn));

    switch (p_xcon->m_state)
    {
        case E_LIVE_XCON_STATE_IRIS_DISABLED:
            break;

        case E_LIVE_XCON_STATE_RUNNING:
            can_process = true;
            break;

        default:
            IRIS_LOG_FATAL(("COMP_SELECT not expected at state %s !!!",
                            IrisMplLive_XconStateToStr(p_xcon->m_state)));
            break;
    }

    if ((CT_VIDEO == p_event_data->comp_type) ||
        (CT_AUDIO == p_event_data->comp_type))
    {
        IrisMplLive_AudioVideoCompSelectHandler (p_xcon, p_event_data, can_process);
    }
    else if ((CA_PID_TYPE_EMM == p_event_data->comp_type) ||
        (CA_PID_TYPE_AUDIO_ECM == p_event_data->comp_type) ||
        (CA_PID_TYPE_VIDEO_ECM == p_event_data->comp_type))
    {
        IrisMplLive_CaCompSelectHandler (p_xcon, p_event_data, can_process);
    }
    else
    {
        IRIS_LOG_WARN(("Unsupported comp_type %d !!!",
                        p_event_data->comp_type));
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_AudioVideoCompSelectHandler(LIVE_XCON_INFO* p_xcon,
                                const XCONN_DAI_SESSION_EVENT_DATA* p_event_data,
                                bool can_process)
{
    IRIS_MPL_LIVE_SELECTED_COMP_INFO* p_comp_info = NULL;

    if (CT_VIDEO == p_event_data->comp_type)
    {
        p_comp_info = &p_xcon->m_selected_video;
        f_live_stream_info.video_pid = p_event_data->es_pid;
        f_live_stream_info.video_encoding_type = IrisMplLive_ToIrisEncodingType(p_event_data->encoding_type);
        f_live_stream_info.video_stream_type = p_event_data->stream_type;
    }
    else if (CT_AUDIO == p_event_data->comp_type)
    {
        p_comp_info = &p_xcon->m_selected_audio;
        f_live_stream_info.audio_pid = p_event_data->es_pid;
#ifdef ENABLE_VSTB_PROFILE
        /* Forcing the AV params for vstb profile to match with Ads till we find the proper stream for beIN.  */
        f_live_stream_info.audio_encoding_type = E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_MPEG;
        f_live_stream_info.audio_stream_type = 0x03; 
#else
        f_live_stream_info.audio_encoding_type = IrisMplLive_ToIrisEncodingType(p_event_data->encoding_type);
        f_live_stream_info.audio_stream_type = p_event_data->stream_type;
#endif
    }

    if ((can_process) && (p_comp_info))
    {
        IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
        INJMGR_CONFIG_COMP_DATA comp_config = {0};

        if (E_IRIS_MPL_COMP_STATUS_STOPPED != p_comp_info->comp_status)
        {
            IRIS_LOG_FATAL(("COMP_SELECT unexpected in comp_status %d !!!",
                            p_comp_info->comp_status));
        }

        p_comp_info->comp_espid = p_event_data->es_pid;
        p_comp_info->pmt_stream_type = p_event_data->stream_type;
        p_comp_info->comp_encoding_type = IrisMplLive_ToIrisEncodingType(
                                            p_event_data->encoding_type);

        if (CT_VIDEO == p_event_data->comp_type)
        {
            comp_config.comp_type = E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO;
        }
        else
        {
            comp_config.comp_type = E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_AUDIO;
#ifdef ENABLE_VSTB_PROFILE
        /* Forcing the AV params for vstb profile to match with Ads till we find the proper stream for beIN.  */
            p_comp_info->comp_encoding_type = E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_MPEG;
#endif
        }

        comp_config.comp_encode_type = p_comp_info->comp_encoding_type;
        comp_config.comp_pid = p_comp_info->comp_espid;
        comp_config.pcr_pid = p_xcon->m_service_info.pcr_pid;

        if ((IRIS_TSPID_INVALID != f_pending_emm_pid) &&
           (CT_VIDEO == p_event_data->comp_type))
        {
            comp_config.emm_pid = f_pending_emm_pid;
            f_pending_emm_pid = IRIS_TSPID_INVALID;
        }

        ret_stat = f_injmgr_if.ConfigComponent(p_xcon->m_inj_mgr_handle,
                                            &comp_config);
        IRIS_CHECK_STATUS_E(ret_stat, "INJECTION_MGR_IF::ConfigComponent() FAILED");

        IrisMplLive_NotifySelectCompInfoUpdate(p_xcon, p_comp_info);

        /* If we previously got SERVICE_OFF_AIR which does not have explicit
         * 'clear error' indication, clear it as COMP_SELECT (Config) can
         * only happen when a valid PMT is available. */
        IrisMplLive_ClearSubstDisableReason(p_xcon,
                            LIVE_SUBST_DISABLE_REASON_SERVICE_OFF_AIR);
        IrisMplLive_NotifySubstCtrlStatus(p_xcon);
    }

}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_CaCompSelectHandler(LIVE_XCON_INFO* p_xcon,
                                const XCONN_DAI_SESSION_EVENT_DATA* p_event_data,
                                bool can_process)
{
    IRIS_IMPL_STATUS        status = IRIS_IMPL_STATUS_OK;
    INJMGR_CONFIG_COMP_DATA comp_config = {0};

    /* DAI Enabled service */
    if (E_LIVE_XCON_STATE_IRIS_DISABLED != p_xcon->m_state)
    {
        if (true == can_process)
        {
            if (CA_PID_TYPE_EMM == p_event_data->comp_type)
            {
                f_pending_emm_pid = IRIS_TSPID_INVALID;
                comp_config.comp_type = E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_EMM;
                comp_config.emm_pid = p_event_data->es_pid;
            }
            else if (CA_PID_TYPE_AUDIO_ECM == p_event_data->comp_type)
            {
                comp_config.comp_type = E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_AUDIO_ECM;
            }
            else if (CA_PID_TYPE_VIDEO_ECM == p_event_data->comp_type)
            {
                comp_config.comp_type = E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO_ECM;
            }
            else
            {
                status = IRIS_IMPL_STATUS_FAILED;
                IRIS_LOG_WARN(("Unsupported comp_type %d !!!",
                                p_event_data->comp_type));
            }
        }

        if (IRIS_IMPL_STATUS_OK == status)
        {
            comp_config.comp_pid = p_event_data->es_pid;
            status = f_injmgr_if.ConfigComponent(p_xcon->m_inj_mgr_handle,
                                                &comp_config);
        }
    }
    /* non-DAI service */
    else
    {
        if (CA_PID_TYPE_EMM == p_event_data->comp_type)
        {
            f_pending_emm_pid = p_event_data->es_pid;
            IRIS_LOG_MIL(("nonDAI service. Cache Emm pid %d", f_pending_emm_pid));
        }
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_NotifySelectCompInfoUpdate(LIVE_XCON_INFO* p_xcon,
                                IRIS_MPL_LIVE_SELECTED_COMP_INFO* p_comp_info)
{
    IRIS_MPL_LIVE_EVENT live_event = {0};

    if (p_xcon->m_is_service_start_notified)
    {
        live_event.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
        live_event.live_tag = (IRIS_MPL_TAG) p_xcon->m_xconnection;
        live_event.u.selected_comp_info = *p_comp_info;
        f_fp_live_event_handler(&live_event);
    }
    else
    {
        IRIS_LOG_WARN(("XCON %u: SERVICE_START not yet notified, skip "
                        "SELECTED_COMP_INFO_UPDATED !",
                        p_xcon->m_xconnection));
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_OnXconCompControlHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data)
{
    bool can_process = false;
    IRIS_MPL_LIVE_SELECTED_COMP_INFO* p_comp_info = NULL;
    E_IRIS_MPL_COMP_STATUS new_comp_status = IrisMplLive_ToIrisCompStatus(
                                                p_event_data->comp_control);

    IRIS_LOG_MIL(("trace,xcon CompControl XCON %u", p_event_data->xconn));

    if (E_IRIS_MPL_COMP_STATUS_UNDEF == new_comp_status)
    {
        IRIS_LOG_FATAL(("INVALID comp_ctrl %d received from middleware !!",
                        p_event_data->comp_control));
        return;
    }

    switch (p_xcon->m_state)
    {
        case E_LIVE_XCON_STATE_IRIS_DISABLED:
            break;

        /* While RUNNING, middleware can both STOP and START components in cases
         * such as PID change and Parental PIN restrictions */
        case E_LIVE_XCON_STATE_RUNNING:
            can_process = true;
            break;

        /* middleware stops components after notifying XCON stop so expected to
         * get COMP_CONTROL STOP at STOPPED state */
        case E_LIVE_XCON_STATE_STOPPED:
            if (E_IRIS_MPL_COMP_STATUS_STOPPED == new_comp_status)
            {
                can_process = true;
            }
            else
            {
                IRIS_LOG_FATAL(("COMP_SELECT STOP unexpected at state %s !!!",
                                IrisMplLive_XconStateToStr(p_xcon->m_state)));
            }
            break;

        default:
            IRIS_LOG_FATAL(("COMP_SELECT not expected at state %s !!!",
                            IrisMplLive_XconStateToStr(p_xcon->m_state)));
            break;
    }

    switch(p_event_data->comp_type)
    {
        case CT_VIDEO:
            p_comp_info = &p_xcon->m_selected_video;
            f_live_stream_info.video_comp_state = new_comp_status;
            break;

        case CT_AUDIO:
            p_comp_info = &p_xcon->m_selected_audio;
            f_live_stream_info.audio_comp_state = new_comp_status;
            break;

        default:
            IRIS_LOG_WARN(("Unsupported comp_type %d !!!",
                            p_event_data->comp_type));
            break;
    }

    if ((can_process) && (p_comp_info))
    {
        if (new_comp_status != p_comp_info->comp_status)
        {
            p_comp_info->comp_status = new_comp_status;

            if (E_IRIS_MPL_COMP_STATUS_STARTED == new_comp_status)
            {
                IRIS_IMPL_STATUS ret_stat = f_injmgr_if.EnableComponent(
                                                p_xcon->m_inj_mgr_handle,
                                                p_comp_info->comp_type);
                IRIS_CHECK_STATUS_E(ret_stat, "INJECTION_MGR_IF::EnableComponent() FAILED");

                if(p_comp_info->comp_type == E_IRIS_MPL_COMP_TYPE_VIDEO)
                {
                    IRIS_IMPL_STATUS stat = IRIS_MPL_LIVE_DEVICE_GetVideoDecoderHandle(
                                            (DAI_SESSION_HANDLE)p_xcon->m_xconnection,
                                                               &p_xcon->m_video_decoder_fd);
                    IRIS_CHECK_STATUS_E(stat, "IRIS_MPL_LIVE_DEVICE_GetVideoDecoderHandle() FAILED stat:%x", ret_stat);
                }
            }

            IrisMplLive_NotifySelectCompInfoUpdate(p_xcon, p_comp_info);

            if (E_IRIS_MPL_COMP_STATUS_STOPPED == new_comp_status)
            {
                IRIS_IMPL_STATUS ret_stat = f_injmgr_if.DisableComponent(
                                                p_xcon->m_inj_mgr_handle,
                                                p_comp_info->comp_type);
                IRIS_CHECK_STATUS_E(ret_stat, "INJECTION_MGR_IF::DisableComponent() FAILED stat:%x", ret_stat);
            }
            else
            {
                IRIS_LOG_WARN(("XCON %u, COMP_TYPE %d: SKIPPING COMP_CONTROL "
                                "%d since COMP_STATUS is already %d !!",
                                p_xcon->m_xconnection, p_comp_info->comp_type,
                                new_comp_status, p_comp_info->comp_status));
            }

            /* If both VIDEO and AUDIO components are RUNNING, clear any errors
             * which don't have an explict 'clear error' notification.
             * Note: CARD_REMOVED should not be cleared here in case it is an FTA service */
            if ((E_IRIS_MPL_COMP_STATUS_STARTED ==
                                    p_xcon->m_selected_video.comp_status) &&
                (E_IRIS_MPL_COMP_STATUS_STARTED ==
                                    p_xcon->m_selected_audio.comp_status))
            {
                IrisMplLive_ClearSubstDisableReason(p_xcon,
                                        LIVE_SUBST_DISABLE_REASON_SIGNAL_LOST);
                IrisMplLive_ClearSubstDisableReason(p_xcon,
                                        LIVE_SUBST_DISABLE_REASON_CA_ERROR);
                IrisMplLive_ClearSubstDisableReason(p_xcon,
                                        LIVE_SUBST_DISABLE_REASON_SERVICE_OFF_AIR);

                /* Since we don't receive channel unlock notification from appengine
                 * whenever channel is unblocked during ad subst, subst ctrl status
                 * enabled is not triggered to Iris sdk so we are clearing this reason */
                IrisMplLive_ClearSubstDisableReason(p_xcon,
                                        LIVE_SUBST_DISABLE_REASON_CHANNEL_LOCKED);

                IrisMplLive_NotifySubstCtrlStatus(p_xcon);
            }
        }
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_OnXconFramePresentedHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data)
{
    IRIS_LOG_MIL(("trace,xcon FramePresented XCON %u", p_event_data->xconn));
#ifdef ENABLE_IRIS_BOOTUP_TIME_LOG
    struct timespec ts;
    (void)clock_gettime(CLOCK_MONOTONIC, &ts);
    memset(buffers, 0, 256);
    snprintf(buffers, sizeof(buffers),"BOOTUP TRACE >  XCON Frame presented %u sec %u msec",ts.tv_sec, (ts.tv_nsec / (1000 * 1000) ));
    DAI_PROBE_BootupData_Insert(buffers);
#endif

    if (E_LIVE_XCON_STATE_IRIS_DISABLED != p_xcon->m_state)
    {
        if (p_event_data->es_pid != p_xcon->m_selected_video.comp_espid)
        {
            IRIS_LOG_WARN(("XCON %u, state %s: Skip FramePresented on PID %u, "
                            "SelectedVideoPid %u",
                            p_xcon->m_xconnection,
                            IrisMplLive_XconStateToStr(p_xcon->m_state),
                            p_event_data->es_pid,
                            p_xcon->m_selected_video.comp_espid));
        }
        else
        {
            IRIS_IMPL_STATUS ret_stat = f_injmgr_if.FramePresented(p_xcon->m_inj_mgr_handle);
            IRIS_CHECK_STATUS_E(ret_stat, "INJECTION_MGR_IF::FramePresented() FAILED stat:%x", ret_stat);

            IrisMplLive_ClearSubstDisableReason(p_xcon,
                                    LIVE_SUBST_DISABLE_REASON_FRAME_NOT_PRESENTED);

            if (true == (IrisMplLive_IsSubstDisableReasonSet(p_xcon,
                               LIVE_SUBST_DISABLE_REASON_STEADY_STATE_DELAY)))
            {
                if (f_cfg.steady_state_delay_timeout > 0)
                {
                    if (TIMER_HANDLE_INVALID == p_xcon->m_steady_state_delay_timer_handle)
                    {
                        ret_stat = IRIS_IMPL_UTIL_SetTimeout(IrisMplLive_SteadyStateDelayTimerCb,
                                                             (void *)p_xcon,
                                                             f_cfg.steady_state_delay_timeout,
                                                             &p_xcon->m_steady_state_delay_timer_handle);
                        IRIS_CHECK_STATUS_E(ret_stat, "IRIS_IMPL_UTIL_SetTimeout() FAILED status:%x", ret_stat);
                    }
                }
            }
        }
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_SteadyStateDelayTimerCb(TIMER_HANDLE timer_handle,
                                                void *p_user_data)
{
    LIVE_XCON_INFO* p_xcon = NULL;

    if (NULL != p_user_data)
    {
        p_xcon = (LIVE_XCON_INFO*) p_user_data;

        if (timer_handle == p_xcon->m_steady_state_delay_timer_handle)
        {
            IrisMplLive_ClearSubstDisableReason(p_xcon,
                                    LIVE_SUBST_DISABLE_REASON_STEADY_STATE_DELAY);
            p_xcon->m_steady_state_delay_timer_handle = TIMER_HANDLE_INVALID;

            /* Added this check to avoid race condition between stop and timer trigger */
            if (E_LIVE_XCON_STATE_RUNNING == p_xcon->m_state)
            {
                IrisMplLive_NotifySubstCtrlStatus(p_xcon);
            }
        }
        else
        {
            IRIS_LOG_WARN(("Invalid Timer Notified.(%u != %u)", timer_handle,
                                  p_xcon->m_steady_state_delay_timer_handle));
        }
    }
    else
    {
        IRIS_LOG_ERROR(("Invalid UserData [%u]", p_user_data));
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_NotifySubstCtrlStatus(LIVE_XCON_INFO* p_xcon)
{
    IRIS_MPL_LIVE_EVENT live_event = {0};
    E_IRIS_SUBST_CONTROL_STATUS new_subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;

    if (LIVE_SUBST_DISABLE_REASON_NONE == p_xcon->m_subst_disable_reason_mask)
    {
        new_subst_ctrl_status = E_IRIS_SUBST_CONTROL_STATUS_ENABLED;
    }

    if (new_subst_ctrl_status != p_xcon->m_curr_subst_ctrl_status)
    {
        p_xcon->m_curr_subst_ctrl_status = new_subst_ctrl_status;

        if (p_xcon->m_is_service_start_notified)
        {
            live_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
            live_event.live_tag = (IRIS_MPL_TAG) p_xcon->m_xconnection;
            live_event.u.subst_ctrl.subst_ctrl_status =
                                            p_xcon->m_curr_subst_ctrl_status;
            live_event.u.subst_ctrl.p_reason_code_str =
                                IrisMplLive_SubstDisableReasonToStr(
                                        p_xcon->m_subst_disable_reason_mask);
            f_fp_live_event_handler(&live_event);
        }
        else
        {
            IRIS_LOG_WARN(("XCON %u, state %s: SERVICE_START not yet notified,"
                            " skip SUBST_CONTROL_STATUS !",
                            p_xcon->m_xconnection,
                            IrisMplLive_XconStateToStr(p_xcon->m_state)));
        }
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_OnXconPmtUpdateHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data)
{
    IRIS_LOG_MIL(("trace,xcon PmtUpdate XCON %u", p_event_data->xconn));

    switch (p_xcon->m_state)
    {
        case E_LIVE_XCON_STATE_IRIS_DISABLED:
            /*Store PCR PID in Live Stream Info for IRIS Disabled Service*/
            f_live_stream_info.pcr_pid = p_event_data->pcr_pid;
            f_live_stream_info.splice_pid = (INVALID_PID == p_event_data->splice_pid) ?
                                            IRIS_TSPID_INVALID :
                                            p_event_data->splice_pid;
            break;

        case E_LIVE_XCON_STATE_RUNNING:
        case E_LIVE_XCON_STATE_STOPPED: /* We may receive PMT update while XCON
                                         * STOPPED due to service off-air or
                                         * poor signal */
            p_xcon->m_service_info.pcr_pid = p_event_data->pcr_pid;
            p_xcon->m_service_info.splice_pid = p_event_data->splice_pid;
            IrisMplLive_NotifyServInfoUpdate(p_xcon);

            /*Store PCR PID in Live Stream Info for IRIS Enabled Service*/
            f_live_stream_info.pcr_pid = p_event_data->pcr_pid;
            f_live_stream_info.splice_pid = p_xcon->m_service_info.splice_pid;
            break;

        case E_LIVE_XCON_STATE_CONFIGURED:
            /* We may get a PMT udpate before XCONN_RUN but no need to notify
             * since SERVICE_START not yet notified */
            break;

        default:
            IRIS_LOG_FATAL(("PMT_UPDATE not expected at state %s !!!",
                            IrisMplLive_XconStateToStr(p_xcon->m_state)));
            break;
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_NotifyServInfoUpdate(LIVE_XCON_INFO* p_xcon)
{
    IRIS_MPL_LIVE_EVENT live_event = {0};

    if (p_xcon->m_is_service_start_notified)
    {
        live_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_INFO_UPDATED;
        live_event.live_tag = (IRIS_MPL_TAG) p_xcon->m_xconnection;
        live_event.u.serv_info_update = p_xcon->m_service_info;
        f_fp_live_event_handler(&live_event);
    }
    else
    {
        IRIS_LOG_WARN(("XCON %u: SERVICE_START not yet notified, skip "
                        "SERVICE_INFO_UPDATED !",
                        p_xcon->m_xconnection));
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_OnXconCaInfoHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data)
{
    IRIS_LOG_MIL(("trace,xcon CaInfo XCON %u", p_event_data->xconn));

    /* We deliberately skip the STATE check to avoid being too strict on the
     * XCON states and these asynchronous events. */

    switch (p_event_data->ca_info_type)
    {
        case E_XCONN_DAI_SESSION_CA_INFO_TYPE_CARD_REMOVED:
            IrisMplLive_SetSubstDisableReason(p_xcon,
                                    LIVE_SUBST_DISABLE_REASON_CARD_REMOVED);
            break;

        case E_XCONN_DAI_SESSION_CA_INFO_TYPE_CARD_INSERTED:
            IrisMplLive_ClearSubstDisableReason(p_xcon,
                                    LIVE_SUBST_DISABLE_REASON_CARD_REMOVED);
            break;

        case E_XCONN_DAI_SESSION_CA_INFO_TYPE_CHANNEL_LOCKED:
            IrisMplLive_SetSubstDisableReason(p_xcon,
                                    LIVE_SUBST_DISABLE_REASON_CHANNEL_LOCKED);
            break;

        case E_XCONN_DAI_SESSION_CA_INFO_TYPE_CHANNEL_UNLOCKED:
            IrisMplLive_ClearSubstDisableReason(p_xcon,
                                    LIVE_SUBST_DISABLE_REASON_CHANNEL_LOCKED);
            break;

        case E_XCONN_DAI_SESSION_CA_INFO_TYPE_NONE:
            IRIS_LOG_ERROR(("INVALID CA_INFO_TYPE %d !!",
                            p_event_data->ca_info_type));
            break;

        default:
            IRIS_LOG_ERROR(("UNHANDLED CA_INFO_TYPE %d !!",
                            p_event_data->ca_info_type));
            break;
    }

    IrisMplLive_NotifySubstCtrlStatus(p_xcon);
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_OnXconClockPrimedHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;

    IRIS_LOG_MIL(("trace,xcon ClockPrimed XCON %u", p_event_data->xconn));

    switch (p_xcon->m_state)
    {
        case E_LIVE_XCON_STATE_IRIS_DISABLED:
            break;

        case E_LIVE_XCON_STATE_RUNNING:
            ret_stat = f_injmgr_if.ClockPrimed(p_xcon->m_inj_mgr_handle);
            IRIS_CHECK_STATUS_E(ret_stat, "INJECTION_MGR_IF::ClockPrimed() FAILED stat:%x", ret_stat);
            break;

        default:
            IRIS_LOG_FATAL(("ClockPrimed not expected at state %s !!!",
                            IrisMplLive_XconStateToStr(p_xcon->m_state)));
            break;
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_OnXconVideoParamUpdateHandler(
                            LIVE_XCON_INFO* p_xcon,
                            const XCONN_DAI_SESSION_EVENT_DATA* p_event_data)
{
    IRIS_LOG_MIL(("trace,xcon VideoParamUpdate XCON %u", p_event_data->xconn));

    if (E_LIVE_XCON_STATE_IRIS_DISABLED != p_xcon->m_state)
    {
        if (p_xcon->m_is_service_start_notified)
        {
            p_xcon->m_selected_video.u.video.aspect_ratio =
                        IrisMplLive_ToIrisAspectRatio(p_event_data->aspect_ratio);
            p_xcon->m_selected_video.u.video.resolution =
                        IrisMplLive_ToIrisResolution(p_event_data->vert_size,
                                                        p_event_data->fr);
#ifdef ENABLE_VSTB_PROFILE
        /* Forcing the AV params for vstb profile to match with Ads till we find the proper stream for beIN.  */
            p_xcon->m_selected_video.u.video.resolution = E_IRIS_MPL_VIDEO_RESOLUTION_HD_1080_i;
            p_xcon->m_selected_video.u.video.aspect_ratio = E_IRIS_MPL_VIDEO_ASPECT_RATIO_16_9;
#endif
            IrisMplLive_NotifySelectCompInfoUpdate(p_xcon,
                                                    &p_xcon->m_selected_video);
        }
        else
        {
            IRIS_LOG_WARN(("SKIPPING VIDEO_PARAMS_UPDATE since SERVICE_START not "
                            "yet notified at state %s !!",
                            IrisMplLive_XconStateToStr(p_xcon->m_state)));
        }
    }

#ifdef ENABLE_VSTB_PROFILE
     /* Forcing the AV params for vstb profile to match with Ads till we find the proper stream for beIN.  */
    /*Store Aspect Ratio and Resolution in Live Stream Info*/
    f_live_stream_info.aspect_ratio = E_IRIS_MPL_VIDEO_ASPECT_RATIO_16_9;
    f_live_stream_info.resolution = E_IRIS_MPL_VIDEO_RESOLUTION_HD_1080_i;
#else
    /*Store Aspect Ratio and Resolution in Live Stream Info*/
    f_live_stream_info.aspect_ratio = IrisMplLive_ToIrisAspectRatio(p_event_data->aspect_ratio);
    f_live_stream_info.resolution = IrisMplLive_ToIrisResolution(p_event_data->vert_size, p_event_data->fr);
#endif
}

/*---------------------------------------------------------------------------*/
static E_IRIS_MPL_COMP_STATUS IrisMplLive_ToIrisCompStatus(
                            _in_ E_XCONN_DAI_SESSION_COMP_CONTROL mw_comp_ctrl)
{
    E_IRIS_MPL_COMP_STATUS iris_comp_status = E_IRIS_MPL_COMP_STATUS_UNDEF;

    switch (mw_comp_ctrl)
    {
        case E_XCONN_DAI_SESSION_CONTROL_START:
            iris_comp_status = E_IRIS_MPL_COMP_STATUS_STARTED;
            break;

        case E_XCONN_DAI_SESSION_CONTROL_STOP:
            iris_comp_status = E_IRIS_MPL_COMP_STATUS_STOPPED;
            break;

        case E_XCONN_DAI_SESSION_CONTROL_NONE:
        default:
            IRIS_LOG_ERROR(("INVALID comp_ctrl %d", mw_comp_ctrl));
            break;
    }

    return iris_comp_status;
}

/*---------------------------------------------------------------------------*/
static E_IRIS_MPL_VIDEO_ASPECT_RATIO IrisMplLive_ToIrisAspectRatio(
                                            _in_ ASPECT_RATIOS mw_aspect_ratio)
{
    /* assume 16:9 as default */
    E_IRIS_MPL_VIDEO_ASPECT_RATIO iris_aspect_ratio =
                                            E_IRIS_MPL_VIDEO_ASPECT_RATIO_16_9;

    switch (mw_aspect_ratio)
    {
        case AR16_9:
            iris_aspect_ratio = E_IRIS_MPL_VIDEO_ASPECT_RATIO_16_9;
            break;
        case AR4_3:
            iris_aspect_ratio = E_IRIS_MPL_VIDEO_ASPECT_RATIO_4_3;
            break;
        default:
            IRIS_LOG_ERROR(("UNHANDLED aspect ratio %d", mw_aspect_ratio));
            break;
    }

    return iris_aspect_ratio;
}

/*---------------------------------------------------------------------------*/
static E_IRIS_MPL_VIDEO_RESOLUTION IrisMplLive_ToIrisResolution(
                                                _in_ USHORT mw_vert_size,
                                                _in_ FRAME_RATES mw_frame_rate)
{
    /* assume 1080i as default */
    E_IRIS_MPL_VIDEO_RESOLUTION iris_resolution =
                                        E_IRIS_MPL_VIDEO_RESOLUTION_HD_1080_i;

    switch (mw_frame_rate)
    {
        case FR_25HZ:
        case FR_50HZ:
        case FR_30HZ:
        case FR_60HZ:
        case FR_29_97HZ:
        case FR_59_94HZ:
            if (mw_vert_size == VIDEO_VERTICAL_SIZE_SD_480)
            {
                iris_resolution = E_IRIS_MPL_VIDEO_RESOLUTION_SD_480_i;
            }
            else if (mw_vert_size ==  VIDEO_VERTICAL_SIZE_SD_576)
            {
                iris_resolution = E_IRIS_MPL_VIDEO_RESOLUTION_SD_576_i;
            }
            else if (mw_vert_size ==  VIDEO_VERTICAL_SIZE_HD_1080)
            {
                iris_resolution = E_IRIS_MPL_VIDEO_RESOLUTION_HD_1080_i;
            }
            else
            {
                IRIS_LOG_WARN(("UNHANDLED vertical size %u", mw_vert_size));
                /* default resolution will be used */
            }
            break;

        case FR_24:
        case FR_25PHZ:
        case FR_50PHZ:
        case FR_30PHZ:
        case FR_60PHZ:
        case FR_29_97PHZ:
        case FR_59_94PHZ:
        case FR_23_976PHZ:
            if (mw_vert_size == VIDEO_VERTICAL_SIZE_HD_720)
            {
                iris_resolution =  E_IRIS_MPL_VIDEO_RESOLUTION_HD_720_p;
            }
            else if (mw_vert_size == VIDEO_VERTICAL_SIZE_HD_1080)
            {
                iris_resolution =  E_IRIS_MPL_VIDEO_RESOLUTION_HD_1080_p;
            }
            else if (mw_vert_size == VIDEO_VERTICAL_SIZE_SD_576)
            {
                iris_resolution =  E_IRIS_MPL_VIDEO_RESOLUTION_SD_576_p;
            }
            else if (mw_vert_size == VIDEO_VERTICAL_SIZE_SD_480)
            {
                iris_resolution =  E_IRIS_MPL_VIDEO_RESOLUTION_SD_480_p;
            }
            else if (mw_vert_size == VIDEO_VERTICAL_SIZE_4K_2160)
            {
                iris_resolution =  E_IRIS_MPL_VIDEO_RESOLUTION_4K_2160_p;
            }
            else
            {
                IRIS_LOG_WARN(("UNHANDLED vertical size %u", mw_vert_size));
                /* default resolution will be used */
            }
            break;

        default:
            IRIS_LOG_ERROR(("UNHANDLED frame rate %d", mw_frame_rate));
            /* default resolution will be used */
            break;
    }

    return iris_resolution;
}

/*---------------------------------------------------------------------------*/
static E_IRIS_MPL_COMP_ENCODING_TYPE IrisMplLive_ToIrisEncodingType(
                                                _in_ UBYTE mw_encoding_type)
{
    E_IRIS_MPL_COMP_ENCODING_TYPE iris_encoding_type =
                                        E_IRIS_MPL_COMP_ENCODING_TYPE_UNDEF;

    switch (mw_encoding_type)
    {
        case ESD_VIDEO_MPEG1:
            iris_encoding_type = E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG1;
            break;
        case ESD_VIDEO:
            iris_encoding_type = E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG2;
            break;
        case ESD_VIDEO_MPEG4:
            iris_encoding_type = E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
            break;
        case ESD_VIDEO_HEVC:
            iris_encoding_type = E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEGH_HEVC;
            break;
        /* ESD_AUDIO type is used for MPEG1, MPEG2 and MPEG Layer 3 audio types */
        case ESD_AUDIO:
            iris_encoding_type = E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_MPEG;
            break;
        case ESD_AUDIO_AC3:
            iris_encoding_type = E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
            break;
        case ESD_AUDIO_DTS:
            iris_encoding_type = E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_DTS;
            break;
        case ESD_AUDIO_MPEG4:
        case ESD_AUDIO_MPEG4_HE_AAC:
        case ESD_AUDIO_MPEG4_HE_AAC_V2:
            iris_encoding_type = E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AAC_LOAS;
            break;
        case ESD_AUDIO_MPEG2_AAC:
            iris_encoding_type = E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AAC_ADTS;
            break;
        case ESD_AUDIO_DOLBY_PLUS:
            iris_encoding_type = E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3_PLUS;
            break;
        case ESD_VIDEO_VC1:
        case ESD_VIDEO_MPEG4_P2:
            /* Unsupported by IRIS-SDK */
            IRIS_LOG_WARN(("UNHANDLED encoding_type %u", mw_encoding_type));
            break;
        default:
            IRIS_LOG_ERROR(("UNKNOWN encoding_type %u", mw_encoding_type));
            break;
    }

    return iris_encoding_type;
}

/*---------------------------------------------------------------------------*/
static bool IrisMplLive_IsFramePresented(LIVE_XCON_INFO* p_xcon)
{
    /* we derive value for FRAME_PRESENTED based on FRAME_NOT_PRESENTED flag in
     * m_subst_disable_reason_mask to instead of maintaining separate flag */
    return !(IrisMplLive_IsSubstDisableReasonSet(p_xcon,
                                LIVE_SUBST_DISABLE_REASON_FRAME_NOT_PRESENTED));
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_SetSubstDisableReason(LIVE_XCON_INFO* p_xcon,
                                    LIVE_SUBST_DISABLE_REASON disable_reason)
{
    p_xcon->m_subst_disable_reason_mask |= disable_reason;
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_ClearSubstDisableReason(LIVE_XCON_INFO* p_xcon,
                                    LIVE_SUBST_DISABLE_REASON disable_reason)
{
    p_xcon->m_subst_disable_reason_mask &= ~disable_reason;
}

/*---------------------------------------------------------------------------*/
static bool IrisMplLive_IsSubstDisableReasonSet(LIVE_XCON_INFO* p_xcon,
                                    LIVE_SUBST_DISABLE_REASON disable_reason)
{
    return ((p_xcon->m_subst_disable_reason_mask & disable_reason) ? true : false);
}

/*---------------------------------------------------------------------------*/
static const char* IrisMplLive_SubstDisableReasonToStr(
                    _in_ LIVE_SUBST_DISABLE_REASON subst_disable_reason_mask)
{
    /* check so that most relevant error is first */
    if (subst_disable_reason_mask & LIVE_SUBST_DISABLE_REASON_SIGNAL_LOST)
    {
        return "signalLoss";
    }
    else if (subst_disable_reason_mask & LIVE_SUBST_DISABLE_REASON_CARD_REMOVED)
    {
        return "cardError";
    }
    else if (subst_disable_reason_mask & LIVE_SUBST_DISABLE_REASON_CHANNEL_LOCKED)
    {
        return "ServLocked";
    }
    else if (subst_disable_reason_mask & LIVE_SUBST_DISABLE_REASON_SERVICE_OFF_AIR)
    {
        return "ServOffAir";
    }
    else if (subst_disable_reason_mask & LIVE_SUBST_DISABLE_REASON_CA_ERROR)
    {
        return "caError";
    }
    else if (subst_disable_reason_mask & LIVE_SUBST_DISABLE_REASON_FRAME_NOT_PRESENTED)
    {
        return "FrameNotPresented";
    }
    else if (subst_disable_reason_mask & LIVE_SUBST_DISABLE_REASON_SERVICE_STOP)
    {
        return "userStopped";
    }
    else if (subst_disable_reason_mask & LIVE_SUBST_DISABLE_REASON_STEADY_STATE_DELAY)
    {
        return "SteadyStateDelay";
    }
    else if (subst_disable_reason_mask & LIVE_SUBST_DISABLE_REASON_DISK_SUSPEND)
    {
        return "DiskSuspend";
    }
    else if (subst_disable_reason_mask != LIVE_SUBST_DISABLE_REASON_NONE)
    {
        IRIS_LOG_WARN(("UNHANDLED LIVE_SUBST_DISABLE_REASON 0x%08X",
                        subst_disable_reason_mask));
        return "UnknownErr";
    }
    else
    {
        return "NA";
    }
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_SetXconState(LIVE_XCON_INFO* p_xcon,
                                      E_LIVE_XCON_STATE new_state)
/*!<
  \Description: Changes state of XCON.
  \Parameters:
  \- new_state : the state to switch to.
  \*---------------------------------------------------------------------------*/
{
    IRIS_LOG_MIL(("XCON %u: changing state from %s to %s at time %u",
                    p_xcon->m_xconnection,
                    IrisMplLive_XconStateToStr(p_xcon->m_state),
                    IrisMplLive_XconStateToStr(new_state),
                    IRIS_IMPL_UTIL_GetMonotonicTimeInMs()));
    p_xcon->m_state = new_state;
}

/*---------------------------------------------------------------------------*/
static LIVE_XCON_INFO* IrisMplLive_GetInfoByXcon(XCONNECTION xconnection)
{
    LIVE_XCON_INFO* p_xcon = NULL;
    uint32_t idx;

    for (idx = 0u; idx < ARRAY_SIZE(f_live_xcons); idx++)
    {
        if (f_live_xcons[idx].m_xconnection == xconnection)
        {
            p_xcon = &(f_live_xcons[idx]);
        }
    }

    return p_xcon;
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS IrisMplLive_ReadConfig(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;
    SYSTEM_STATUS sys_stat = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char op_mode_str[64] = {0};
    uint32_t opmode_str_buf_len = sizeof(op_mode_str);

    sys_stat = SYSTEMCONFIG_OpenFile(IRIS_IMPL_CONFIG_FILENAME, &config_handle);
    if (!SYSTEM_STATUS_IS_OK(sys_stat))
    {
        IRIS_LOG_ERROR(("SYSTEMCONFIG_OpenFile() FAILED, status 0x%08X",
                        sys_stat));
    }
    else
    {
        sys_stat = SYSTEMCONFIG_GetStringValue(config_handle,
                                               "IRIS_MPL_LIVE",
                                               "LIVE_OPERATION_MODE",
                                               &opmode_str_buf_len,
                                               op_mode_str);
        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            ret_stat = IRIS_IMPL_STATUS_FAILED;
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetStringValue(LIVE_OPERATION_MODE) "
                             "FAILED, status 0x%08X", sys_stat));
        }
        else
        {
            f_cfg.live_operation_mode = IrisMplLive_StrToLiveOpMode(op_mode_str);
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                "IRIS_MPL_LIVE",
                                                "STEADY_STATE_DELAY_TIMEOUT",
                                                &f_cfg.steady_state_delay_timeout)))
        {
            ret_stat = IRIS_IMPL_STATUS_FAILED;
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() FAILED"));
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                "IRIS_MPL_LIVE",
                                                "IRIS_DYNAMIC_BIT_DISABLED_VALUE",
                                                &f_cfg.iris_dynamic_disabled_val)))
        {
            ret_stat = IRIS_IMPL_STATUS_FAILED;
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() FAILED"));
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                "IRIS_MPL_LIVE",
                                                "IRIS_DYNAMIC_BIT_ENABLED_VALUE",
                                                &f_cfg.iris_dynamic_enabled_val)))
        {
            ret_stat = IRIS_IMPL_STATUS_FAILED;
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() FAILED"));
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                "IRIS_MPL_LIVE",
                                                "IRIS_DYNAMIC_BIT_DEFAULT_VALUE",
                                                &f_cfg.iris_dynamic_default_val)))
        {
            ret_stat = IRIS_IMPL_STATUS_FAILED;
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() FAILED"));
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                "IRIS_MPL_LIVE",
                                                "IRIS_SERVICE_DISABLE_AS_DEFAULT",
                                                &f_cfg.iris_service_disable_as_default)))
        {
            ret_stat = IRIS_IMPL_STATUS_FAILED;
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetBooleanValue() FAILED"));
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                "IRIS_MPL_LIVE",
                                                "IRIS_DYNAMIC_BIT_DELETE_VALUE",
                                                &f_cfg.iris_dynamic_delete_val)))
        {
            ret_stat = IRIS_IMPL_STATUS_FAILED;
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() FAILED"));
        }

        IRIS_LOG_MIL(("LIVE_OPERATION_MODE: %s (%d),STEADY_STATE_DELAY_TIMEOUT %ums,IRIS_DYNAMIC_BIT_DISABLED_VALUE %u,IRIS_DYNAMIC_BIT_ENABLED_VALUE %u,IRIS_DYNAMIC_BIT_DEFAULT_VALUE %u,IRIS_DYNAMIC_BIT_DELETE_VALUE %u iris_service_disable_as_default:%u",\
                        IrisMplLive_LiveOpModeToStr(f_cfg.live_operation_mode),
                        f_cfg.live_operation_mode,
                        f_cfg.steady_state_delay_timeout,
                        f_cfg.iris_dynamic_disabled_val,
                        f_cfg.iris_dynamic_enabled_val,
                        f_cfg.iris_dynamic_default_val,
                        f_cfg.iris_dynamic_delete_val,
                        f_cfg.iris_service_disable_as_default));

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

/*---------------------------------------------------------------------------*/
static E_IRIS_MPL_LIVE_OPERATION_MODE IrisMplLive_StrToLiveOpMode(
                                                _in_ const char* p_op_mode_str)
/*!<
  \Description: returns E_IRIS_MPL_LIVE_OPERATION_MODE for given string
  \Parameters:
  \- fsm_state : a E_IRIS_MPL_LIVE_OPERATION_MODE
  \Returns: E_IRIS_MPL_LIVE_OPERATION_MODE matching given string
            else E_IRIS_MPL_LIVE_OPERATION_MODE_HYBRID
  \*---------------------------------------------------------------------------*/
{
    /* default to HYBRID mode */
    E_IRIS_MPL_LIVE_OPERATION_MODE live_op_mode = E_IRIS_MPL_LIVE_OPERATION_MODE_HYBRID;

    if (strcmp(p_op_mode_str, "HYBRID") == 0)
    {
        live_op_mode = E_IRIS_MPL_LIVE_OPERATION_MODE_HYBRID;
    }
    else if (strcmp(p_op_mode_str, "SOFTWARE") == 0)
    {
        live_op_mode = E_IRIS_MPL_LIVE_OPERATION_MODE_SOFTWARE;
    }
    else if (strcmp(p_op_mode_str, "HARDWARE") == 0)
    {
        live_op_mode = E_IRIS_MPL_LIVE_OPERATION_MODE_HARDWARE;
    }
    else
    {
        IRIS_LOG_ERROR(("Unknown LIVE_OPERATION_MODE string %s", p_op_mode_str));
    }

    return live_op_mode;
}

/*---------------------------------------------------------------------------*/
static void IrisMplLive_ResetMplStreamInfo(void)
{
    f_live_stream_info.audio_encoding_type = E_IRIS_MPL_COMP_ENCODING_TYPE_UNDEF;
    f_live_stream_info.video_encoding_type = E_IRIS_MPL_COMP_ENCODING_TYPE_UNDEF;
    f_live_stream_info.player_operation_mode = E_IRIS_MPL_LIVE_OPERATION_MODE_UNDEF;
    f_live_stream_info.audio_stream_type = 0;
    f_live_stream_info.video_stream_type = 0;
    f_live_stream_info.audio_comp_state = E_IRIS_MPL_COMP_STATUS_UNDEF;
    f_live_stream_info.video_comp_state = E_IRIS_MPL_COMP_STATUS_UNDEF;
    f_live_stream_info.sid = 0u;
    f_live_stream_info.tsid = 0u;
    f_live_stream_info.onid = 0u;
    f_live_stream_info.video_pid = 0u;
    f_live_stream_info.audio_pid = 0u;
    f_live_stream_info.is_service_in_cwt = false;
    f_live_stream_info.pcr_pid = 0u;

    /* Reset to default resolution and aspect ratio */
    f_live_stream_info.resolution = E_IRIS_MPL_VIDEO_RESOLUTION_HD_1080_i;
    f_live_stream_info.aspect_ratio = E_IRIS_MPL_VIDEO_ASPECT_RATIO_16_9;
}

#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
/*---------------------------------------------------------------------------*/
static const char* IrisMplLive_LiveOpModeToStr(_in_ E_IRIS_MPL_LIVE_OPERATION_MODE op_mode)
/*!<
  \Description: returns a string representation of given E_IRIS_MPL_LIVE_OPERATION_MODE
  \Parameters:
  \- op_mode : a E_IRIS_MPL_LIVE_OPERATION_MODE
  \Returns: a string matching the given OPERATION mode
  \*---------------------------------------------------------------------------*/
{
    switch (op_mode)
    {
        case E_IRIS_MPL_LIVE_OPERATION_MODE_UNDEF:
            return "UNDEF";
        case E_IRIS_MPL_LIVE_OPERATION_MODE_HYBRID:
            return "HYBRID";
        case E_IRIS_MPL_LIVE_OPERATION_MODE_SOFTWARE:
            return "SOFTWARE";
        case E_IRIS_MPL_LIVE_OPERATION_MODE_HARDWARE:
            return "HARDWARE";
        case E_IRIS_MPL_LIVE_OPERATION_MODE_LAST:
            return "LAST";
    }

    IRIS_LOG_ERROR(("Unknown E_IRIS_MPL_LIVE_OPERATION_MODE %d", op_mode));
    return "UNKNOWN";
}

/*---------------------------------------------------------------------------*/
static const char* IrisMplLive_XconStateToStr(_in_ E_LIVE_XCON_STATE xcon_state)
/*!<
  \Description: returns a string representation of given E_LIVE_XCON_STATE
  \Parameters:
  \- xcon_state : a E_LIVE_XCON_STATE
  \Returns: a string matching the given XCON type
  \*---------------------------------------------------------------------------*/
{
    switch (xcon_state)
    {
        case E_LIVE_XCON_STATE_UNDEF:
            return "UNDEF";
        case E_LIVE_XCON_STATE_IRIS_DISABLED:
            return "IRIS_DISABLED";
        case E_LIVE_XCON_STATE_CREATED:
            return "CREATED";
        case E_LIVE_XCON_STATE_CONFIGURED:
            return "CONFIGURED";
        case E_LIVE_XCON_STATE_RUNNING:
            return "RUNNING";
        case E_LIVE_XCON_STATE_STOPPED:
            return "STOPPED";
        case E_LIVE_XCON_STATE_FREED:
            return "FREED";
        case E_LIVE_XCON_STATE_LAST:
            return "LAST";
    }

    IRIS_LOG_ERROR(("Unknown E_LIVE_XCON_STATE %d", xcon_state));
    return "UNKNOWN";
}
#endif

#ifdef IRIS_EXTERNAL_FS_SUPPORT
IRIS_IMPL_STATUS IRIS_MPL_LIVE_DisableSubstitutionForDiskSuspend(void)
{
    LIVE_XCON_INFO* p_xcon = NULL;
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_OK;

    if(f_running_live_tag != XCONNECTION_INVALID)
    {
        p_xcon = IrisMplLive_GetInfoByXcon((XCONNECTION) f_running_live_tag);

        if (NULL == p_xcon)
        {
            IRIS_LOG_WARN(("LIVE_XCON_INFO not found for LIVE_TAG %u", f_running_live_tag));
            impl_stat = IRIS_IMPL_STATUS_FAILED;
        }
        else
        {
            IrisMplLive_SetSubstDisableReason(p_xcon,
                                    LIVE_SUBST_DISABLE_REASON_DISK_SUSPEND);

            IrisMplLive_NotifySubstCtrlStatus(p_xcon);

            impl_stat = IRIS_IMPL_STATUS_OK;
        }
    }
    else
    {
        impl_stat = IRIS_IMPL_STATUS_FAILED;
    }

    return impl_stat;
}

#endif

#ifdef COMPONENT_TEST_ENABLED
bool VerifyIsIrisEnabledLiveService(uint16_t onid, uint16_t tsid, uint16_t sid)
{
    return IsIrisEnabledLiveService(onid,tsid,sid);
}
#endif
