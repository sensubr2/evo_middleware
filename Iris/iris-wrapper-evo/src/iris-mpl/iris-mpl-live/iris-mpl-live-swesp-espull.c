/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : dai-sdk
*  Task/Module Name    : dai-sdk-player
*  File Name           : dai-player-swesp.c
*  Author              : Manoharan Anbazhagan
*  Originated          :
*  Description         : This file implements Software Elementary Stream
*                        Processor (SWESP).
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */
#include <string.h>         /* For strcmp() */
#include <sys/time.h>       /* For 'struct timezone' and 'struct timeval' in ucos.h */

/* External dependencies */
#include "ucos.h"               /* For OSSem* */
#include "systemconfig.h"       /* For SYSTEMCONFIG_* */
#include "systemutil_thread.h"  /* For SYSTEMUTIL_THR_* */
#include "systemitc_api.h"      /* For SYSTEMITC_* */
#include "systemtime.h"         /* For SYSTEMTIME_GetClockCalenderStr */
#include "fusionsafec.h"        /* For errno_t, EOK, memset_s */
#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_common.h"         /* For DAI_PROBE*/
#endif /*FEATURE_EMS_TEST_FRAME_WORK*/

/* CDI includes */
#include "demuxelementaryfilter.h"
#include "cdi_proxy.h"
#include "videodecoder.h"
#include "audiodecoder.h"

/* Internal interfaces being implemented by this file */
#include "iris-mpl-live-swesp-espull.h"
#include "iris-mpl-live-injection-mgr.h"


/* Internal dependencies */
#include "iris-impl-util-time-utils.h"
#include "iris-impl-common.h"
#include "iris-impl-util-log.h"
#include "iris-impl-util-circular-buffer.h"
#include "iris-impl-util-watchdog.h"
#include "iris-impl-util-time-utils.h"
#include "iris-impl-util-pts-utils.h"
#include "iris-mpl-cdi-wrapper.h"
#include "iris-mpl-live-dai-port.h"
#include "iris-mpl-live-device.h"
#include "iris-impl-util-thread.h"
#include "iris-impl-util-mem.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_IMPL_LOG_ACTIVE_SEGID          g_IRIS_MPL_LIVE_logging_id


/*****************************************************************************\
\PLAYER Function Exit Label
\*****************************************************************************/
#define GOTO_PLAYER_EXIT_LABEL               goto __PLAYER_EXIT_LABEL
#define PLAYER_EXIT_POINT                   __PLAYER_EXIT_LABEL


typedef struct _SWESP_COMPONENT_DATA
{
    E_IRIS_MPL_COMP_TYPE            type;          /* component type either video or audio */
    E_IRIS_MPL_COMP_ENCODING_TYPE   encode_type;   /* component encoding format */
    uint32_t                        pid;           /* component pid to be configure */
    uint32_t                        pcr_pid;       /* pcr pid to be configure */
    bool                            is_comp_enabled;      /* whether component enabled or not */
    bool                            is_filtering_enabled; /* whether TPID added to TUNER_DEMUX_OUTPUT filtering or NOT */
}SWESP_COMPONENT_DATA;


typedef struct _SWESP_INJECTION
{
    DAI_SESSION_HANDLE       m_session_handle;       /* Xcon used as session handle */

    DAI_DEVICE_HANDLE        m_video_esfilter_handle;
    DAI_DEVICE_HANDLE        m_audio_esfilter_handle;
    DAI_DEVICE_HANDLE        m_video_decoder_handle; /* PTS polling & reset purpose */
    DAI_DEVICE_HANDLE        m_audio_decoder_handle; /* reset purpose */

    SWESP_COMPONENT_DATA     m_aud_comp;
    SWESP_COMPONENT_DATA     m_vid_comp;
    uint32_t                 m_pcr_pid;
    bool                     m_is_clock_primed;
    bool                     m_is_video_enable_pending;
    bool                     m_is_audio_enable_pending;

    bool                     m_is_substitution_reset_done;

    TIMER_HANDLE             m_comp_start_pending_timer;

    OS_EVENT                *m_p_sync_sem;

    uint8_t                 *m_p_video_esp_user_buffer;
    uint8_t                 *m_p_audio_esp_user_buffer;

    uint32_t                 m_video_no_of_drift_count;
    uint32_t                 m_audio_no_of_drift_count;
    uint32_t                 m_decode_starttime_ms;
    uint32_t                 m_frame_present_retry_count;


    int                      m_video_decoder_fd;
    int                      m_audio_decoder_fd;

    bool                     m_video_reset_needed_for_drift;
    bool                     m_audio_reset_needed_for_drift;
    bool                     m_is_ad_file_source;
    bool                     m_is_waiting_for_frame_presented;
    bool                     m_decoder_recovery_inprogress;
} SWESP_INJECTION;


/* SWESP config data grouped together for readability */
typedef struct _SWESP_CONFIG {
    /* If set to TRUE, VIDEO and AUDIO components will only be started after
       CLOCK_PRIMED is received from SESSION (MPL). This is required by drivers
       when running in MEMORY MODE with PCR as clock source. */
    bool comp_start_after_clock_primed;

    /* TIMEOUT upto which DECODER Start is held if CLOCK_PRIMED or VIDEO_DECODER
       start not received. Fallback in case PCR invalid or VIDEO not authorized */
    uint32_t comp_start_pending_timeout;

    uint32_t video_user_buffer_size;

    uint32_t audio_user_buffer_size;

    uint32_t cont_drift_count_for_reset;

    uint32_t vid_drift_toler_ms;

    uint32_t aud_drift_toler_percent;

    uint32_t frame_present_retry_timeout_ms;

    uint32_t frame_present_max_retry_count;

} SWESP_CONFIG;

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

static SWESP_INJECTION f_swesp_injection;
static SWESP_CONFIG f_config;
static IRIS_IMPL_MEM_POOLHANDLE f_mem_pool_handle;


/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */


static SWESP_INJECTION* SWESP_Construct(DAI_SESSION_HANDLE session_handle);

static void SWESP_Destruct(SWESP_INJECTION *p_SWESP_injection);

static DAI_PLAYER_STATUS SWESP_ReadConfig(void);

static IRIS_IMPL_STATUS Swesp_CheckAndStartComponents(SWESP_INJECTION *p_this,
                                                    bool timeout_force_start);

static void Swesp_UpdateCompStartPendingTimeoutTimer(SWESP_INJECTION *p_this);

static void Swesp_SetCompStartPendingTimeoutTimer(SWESP_INJECTION *p_this);

static void Swesp_CancelCompStartPendingTimeoutTimer(SWESP_INJECTION *p_this);

static void Swesp_CompStartPendingTimeoutHandler(TIMER_HANDLE timer_handle,
                                                    void *p_user_data);

static IRIS_IMPL_STATUS Swesp_StartVideoDevice(SWESP_INJECTION *p_this);

static IRIS_IMPL_STATUS Swesp_StartAudioDevice(SWESP_INJECTION *p_this);

static IRIS_IMPL_STATUS Swesp_StopVideoDevice (SWESP_INJECTION *p_this);

static IRIS_IMPL_STATUS Swesp_StopAudioDevice (SWESP_INJECTION *p_this);

static bool Swesp_IsLiveAudioDrifted(SWESP_INJECTION *p_this);

static bool Swesp_IsLiveVideoPTSDrifted(SWESP_INJECTION *p_this);

static void Swesp_DoDecoderReset(SWESP_INJECTION *p_this);

static void Swesp_StartDecoder(SWESP_INJECTION *p_this, E_IRIS_MPL_COMP_TYPE comp_type);

static void Swesp_StopDecoder(SWESP_INJECTION *p_this, E_IRIS_MPL_COMP_TYPE comp_type);

static IRIS_IMPL_STATUS Swesp_CheckFramePresentTimeOut(SWESP_INJECTION *p_this);

/* ========================================================================= */
/*                         IRIS-SDK MPL API FUNCTIONS                        */
/* ========================================================================= */

/*============================================================================*/
IRIS_MPL_STATUS IRIS_MPL_LIVE_GetPesBuffer(
                            _in_ IRIS_MPL_TAG live_tag,
                            _in_ E_IRIS_MPL_COMP_TYPE component_type,
                            _out_ IRIS_MPL_LIVE_BUFFER_PARAMS *p_live_buf_params)
{
    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;

    if( component_type == E_IRIS_MPL_COMP_TYPE_VIDEO)
    {
        p_live_buf_params->p_buffer = f_swesp_injection.m_p_video_esp_user_buffer;
        p_live_buf_params->buffer_size = f_config.video_user_buffer_size;
        p_live_buf_params->chunk_size_max = f_config.video_user_buffer_size;
        p_live_buf_params->chunk_start_alignment = 0;
    }
    else if ( component_type == E_IRIS_MPL_COMP_TYPE_AUDIO)
    {
        p_live_buf_params->p_buffer = f_swesp_injection.m_p_audio_esp_user_buffer;
        p_live_buf_params->buffer_size = f_config.audio_user_buffer_size;
        p_live_buf_params->chunk_size_max = f_config.audio_user_buffer_size;
        p_live_buf_params->chunk_start_alignment = 0;
    }
    else
    {
        status = IRIS_MPL_STATUS_FAILURE;
        IRIS_LOG_ERROR(("IRIS_MPL_LIVE_GetPesBuffer called for invalid type %u", component_type));
    }
    return status;
}


IRIS_MPL_STATUS IRIS_MPL_LIVE_ReadPesChunk(_in_  IRIS_MPL_TAG live_tag,
                                           _in_  E_IRIS_MPL_COMP_TYPE component_type,
                                           _in_  IRIS_MPL_DATA_CHUNK    *p_chunk_buffer,
                                           _out_ uint32_t* p_actual_bytes_read)
{
    DAI_SDK_MPL_STATUS status = DAI_SDK_MPL_STATUS_OK;
    uint32_t bufsize = 0;
    uint8_t *p_buffer = NULL;
    uint32_t bytes_read = 0;
    uint32_t aux_bytes_read = 0;
    DAI_DEVICE_HANDLE device_handle = DAI_DEVICE_HANDLE_INVALID;
    UBYTE    os_err = 0;

    IRIS_LOG_INFO(("Read Comp_type[%d] ESFilter AV[%d:%d] buf_siz[%u]", component_type,
        f_swesp_injection.m_audio_esfilter_handle,
        f_swesp_injection.m_video_esfilter_handle,
        p_chunk_buffer->buffer_size));

    p_buffer = p_chunk_buffer->p_buffer;
    bufsize = p_chunk_buffer->buffer_size;

    if( E_IRIS_MPL_COMP_TYPE_AUDIO == component_type)
    {
        OSSemPend(f_swesp_injection.m_p_sync_sem, OS_NO_TIMEOUT, &os_err);
        if(f_swesp_injection.m_decoder_recovery_inprogress == TRUE)
        {
            device_handle = DAI_DEVICE_HANDLE_INVALID;
        }
        else
        {
            device_handle = f_swesp_injection.m_audio_esfilter_handle;
        }
        OSSemPost(f_swesp_injection.m_p_sync_sem);
    }
    else if( E_IRIS_MPL_COMP_TYPE_VIDEO == component_type)
    {
        if ((f_swesp_injection.m_is_waiting_for_frame_presented) &&
        (!f_swesp_injection.m_decoder_recovery_inprogress)&&
        (f_swesp_injection.m_vid_comp.is_comp_enabled))
        {
            Swesp_CheckFramePresentTimeOut( &f_swesp_injection );
        }
        device_handle = f_swesp_injection.m_video_esfilter_handle;
    }
    else
    {
        status = DAI_SDK_MPL_STATUS_FAILURE;
        IRIS_LOG_ERROR(("IRIS_MPL_LIVE_ReadPesChunk called for invalid type %u", component_type));
    }

    if(device_handle != DAI_DEVICE_HANDLE_INVALID)
    {
        if((status = IRIS_MPL_LIVE_DEVICE_ReadChunk(device_handle, p_buffer, bufsize, &bytes_read)) == DAI_SDK_MPL_STATUS_OK)
        {
            if((bytes_read == bufsize) && (p_chunk_buffer->buffer_size_aux != 0u))
            {
                p_buffer = p_chunk_buffer ->p_buffer_aux;
                bufsize = p_chunk_buffer->buffer_size_aux;

                IRIS_LOG_INFO(("AuxRead Comp_type[%d] bytes_read[%d] aux_buf_siz[%u]", component_type, bytes_read, p_chunk_buffer->buffer_size_aux));

                if((status = IRIS_MPL_LIVE_DEVICE_ReadChunk(device_handle, p_buffer, bufsize, &aux_bytes_read)) != DAI_SDK_MPL_STATUS_OK)
                {
                    IRIS_LOG_FATAL(("DAI_MPL_DEVICE_ReadChunk() aux failed"));
                    GOTO_PLAYER_EXIT_LABEL;
                }
            }
            *p_actual_bytes_read = (bytes_read + aux_bytes_read);
        }
        else
        {
            status = DAI_SDK_MPL_STATUS_FAILURE;
            IRIS_LOG_FATAL(("DAI_MPL_DEVICE_ReadChunk() failed with 0x%08X", status));
            GOTO_PLAYER_EXIT_LABEL;
        }


        IRIS_LOG_INFO(("device_handle:%u actual_bytes_read:%u status:0x%x",
                          device_handle, *p_actual_bytes_read, status));
    }
    else
    {
        *p_actual_bytes_read = 0;
    }

PLAYER_EXIT_POINT:
    return status;
}


IRIS_MPL_STATUS IRIS_MPL_LIVE_InjectPesChunk(_in_  IRIS_MPL_TAG live_tag,
                                             _in_  E_IRIS_MPL_COMP_TYPE component_type,
                                             _in_  IRIS_MPL_DATA_CHUNK  *p_chunk_buffer,
                                             _out_ uint32_t* p_bytes_consumed)
{
    DAI_SDK_MPL_STATUS ret_status = DAI_SDK_MPL_STATUS_OK;
    uint32_t bufsize;
    uint8_t *p_buffer = NULL;
    uint32_t actual_bytes_written = 0;
    uint32_t aux_bytes_written = 0;
    int device_handle = DAI_DEVICE_HANDLE_INVALID;

    IRIS_LOG_INFO(("Inject Comp_type[%d] Decoder AV[%d:%d] buf_siz[%u]",
        component_type,
        f_swesp_injection.m_audio_decoder_handle,
        f_swesp_injection.m_video_decoder_handle,
        p_chunk_buffer->buffer_size));

    p_buffer = p_chunk_buffer->p_buffer;
    bufsize = p_chunk_buffer->buffer_size;

    if( E_IRIS_MPL_COMP_TYPE_AUDIO == component_type)
    {
        device_handle = (int)f_swesp_injection.m_audio_decoder_handle;

        /* Drift is monitored only for Live source */
        if ( f_swesp_injection.m_is_ad_file_source == FALSE )
        {
            if ( Swesp_IsLiveAudioDrifted( &f_swesp_injection ) == TRUE )
            {
                ++f_swesp_injection.m_audio_no_of_drift_count;
            }
            else
            {
                f_swesp_injection.m_audio_no_of_drift_count = 0;
            }
        }
    }
    else if( E_IRIS_MPL_COMP_TYPE_VIDEO == component_type)
    {
        device_handle = (int)f_swesp_injection.m_video_decoder_handle;

        /* Drift is monitored only for Live source */
        if(f_swesp_injection.m_is_ad_file_source == FALSE)
        {
            if(Swesp_IsLiveVideoPTSDrifted( &f_swesp_injection ) == TRUE)
            {
                ++f_swesp_injection.m_video_no_of_drift_count;
            }
            else
            {
                f_swesp_injection.m_video_no_of_drift_count = 0;
            }
        }
    }
    else
    {
        IRIS_LOG_ERROR(("IRIS_MPL_LIVE_InjectPesChunk called for invalid type %u", component_type));
    }

    if(device_handle != DAI_DEVICE_HANDLE_INVALID)
    {
        switch (component_type)
        {
            case E_IRIS_MPL_COMP_TYPE_VIDEO:
            {
                if((ret_status = IRIS_MPL_LIVE_DEVICE_Video_WriteChunk(device_handle,
                                                             p_buffer,
                                                             bufsize,
                                                             &actual_bytes_written)) == DAI_SDK_MPL_STATUS_OK)
                {
                    if((actual_bytes_written == bufsize) && (p_chunk_buffer->buffer_size_aux != 0u))
                    {
                        IRIS_LOG_INFO(("AuxInject Comp_type[%d] aux_buf_siz[%u]", component_type, p_chunk_buffer->buffer_size_aux));

                        p_buffer = p_chunk_buffer ->p_buffer_aux;
                        bufsize = p_chunk_buffer->buffer_size_aux;

                        if((ret_status = IRIS_MPL_LIVE_DEVICE_Video_WriteChunk(device_handle,
                                                                        p_buffer,
                                                                        bufsize,
                                                                        &aux_bytes_written)) != DAI_SDK_MPL_STATUS_OK)
                        {
                            PLAYER_LOG_FATAL(("IRIS_MPL_LIVE_DEVICE_Video_WriteChunk() failed with 0x%08X", ret_status));
                            GOTO_PLAYER_EXIT_LABEL;
                        }
                    }
                    *p_bytes_consumed = actual_bytes_written + aux_bytes_written;
                }
                else
                {
                    PLAYER_LOG_FATAL(("IRIS_MPL_LIVE_DEVICE_Video_WriteChunk() failed with 0x%08X", ret_status));
                    GOTO_PLAYER_EXIT_LABEL;
                }
                break;
            }

            case E_IRIS_MPL_COMP_TYPE_AUDIO:
            {
                if((ret_status = IRIS_MPL_LIVE_DEVICE_Audio_WriteChunk(device_handle,
                                                               p_buffer,
                                                               bufsize,
                                                               &actual_bytes_written)) == DAI_SDK_MPL_STATUS_OK)
                {
                    if((actual_bytes_written == bufsize) && (p_chunk_buffer->buffer_size_aux != 0u))
                    {
                        p_buffer = p_chunk_buffer ->p_buffer_aux;
                        bufsize = p_chunk_buffer->buffer_size_aux;

                        if((ret_status = IRIS_MPL_LIVE_DEVICE_Audio_WriteChunk(device_handle,
                                                                       p_buffer,
                                                                       bufsize,
                                                                       &aux_bytes_written)) != DAI_SDK_MPL_STATUS_OK)
                        {
                            PLAYER_LOG_FATAL(("IRIS_MPL_LIVE_DEVICE_Audio_WriteChunk() failed with 0x%08X", ret_status));
                            GOTO_PLAYER_EXIT_LABEL;
                        }
                    }
                    *p_bytes_consumed = actual_bytes_written + aux_bytes_written;
                }
                else
                {
                    PLAYER_LOG_FATAL(("IRIS_MPL_LIVE_DEVICE_Audio_WriteChunk() failed with 0x%08X", ret_status));
                    GOTO_PLAYER_EXIT_LABEL;
                }
                break;
            }

            default:
            {
                IRIS_LOG_ERROR(("INVALID device_type %d", component_type));
                ret_status = DAI_SDK_MPL_STATUS_FAILURE;
                break;
            }
        }
    }
    else
    {
        ret_status = DAI_SDK_MPL_STATUS_FAILURE;
        *p_bytes_consumed = 0;
    }

PLAYER_EXIT_POINT:
    return ret_status;
}


/* ========================================================================= */
/*                         MODULE INTERFACE FUNCTIONS                        */
/* ========================================================================= */

/*============================================================================*/
void IRIS_MPL_LIVE_INJMGR_GetClassIF(INJECTION_MGR_IF* p_injmgr_if)
{
    p_injmgr_if->Init = IRIS_MPL_LIVE_ESPULL_Init;
    p_injmgr_if->Term = IRIS_MPL_LIVE_ESPULL_Term;

    p_injmgr_if->Create = IRIS_MPL_LIVE_ESPULL_Create;
    p_injmgr_if->Configure = IRIS_MPL_LIVE_ESPULL_Configure;
    p_injmgr_if->Run = IRIS_MPL_LIVE_ESPULL_Run;
    p_injmgr_if->Stop = IRIS_MPL_LIVE_ESPULL_Stop;
    p_injmgr_if->Free = IRIS_MPL_LIVE_ESPULL_Free;
    p_injmgr_if->Destroy = IRIS_MPL_LIVE_ESPULL_Destroy;

    p_injmgr_if->ConfigComponent = IRIS_MPL_LIVE_ESPULL_ConfigComponent;
    p_injmgr_if->EnableComponent = IRIS_MPL_LIVE_ESPULL_EnableComponent;
    p_injmgr_if->DisableComponent = IRIS_MPL_LIVE_ESPULL_DisableComponent;
    p_injmgr_if->GetCompStatus = IRIS_MPL_LIVE_ESPULL_GetCompStatus;
    p_injmgr_if->ClockPrimed = IRIS_MPL_LIVE_ESPULL_ClockPrimed;
    p_injmgr_if->FramePresented = IRIS_MPL_LIVE_ESPULL_FramePresented;

    p_injmgr_if->Reset = IRIS_MPL_LIVE_ESPULL_Reset;

    p_injmgr_if->DisableInputFiltering = IRIS_MPL_LIVE_ESPULL_DisableInputFiltering;
    p_injmgr_if->EnableInputFiltering = IRIS_MPL_LIVE_ESPULL_EnableInputFiltering;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Init(void)
{
    IRIS_IMPL_STATUS        status = IRIS_IMPL_STATUS_FAILED;

    PLAYER_LOG_FN_ENTRY("SWESP_Init");

    if (!DAI_SYSTEM_STATUS_IS_OK(SWESP_ReadConfig()))
    {
        IRIS_LOG_ERROR(("SWESP_ReadConfig() FAILED"));
    }
    else if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_Init())
    {
        IRIS_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_Init() FAILED"));
    }
    else
    {
        status = IRIS_IMPL_UTIL_MEM_CreatePool(&f_mem_pool_handle,( f_config.video_user_buffer_size + f_config.audio_user_buffer_size));
        if( status != IRIS_IMPL_STATUS_OK )
        {
            IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_MEM_CreatePool %u", status ));
        }
        else
        {
            status = IRIS_IMPL_STATUS_OK;
        }
    }

    PLAYER_LOG_FN_EXIT(status);
    return status;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Term(void)
{
    IRIS_IMPL_STATUS        status = IRIS_IMPL_STATUS_FAILED;
    PLAYER_LOG_FN_ENTRY("IRIS_MPL_LIVE_ESPULL_Term");

    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_Term())
    {
        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_Term() FAILED"));
    }
    else
    {
        status = IRIS_IMPL_UTIL_MEM_DestroyPool(f_mem_pool_handle);
        if( status != IRIS_IMPL_STATUS_OK )
        {
            IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_MEM_CreatePool %u", status ));
        }
        else
        {
            status = IRIS_IMPL_STATUS_OK;
        }
    }

    PLAYER_LOG_FN_EXIT(status);

    return status;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Create(DAI_SESSION_HANDLE session_handle,
                                    INJECTION_MGR_HANDLE *p_inj_mgr_hdl)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    SWESP_INJECTION *p_SWESP = SWESP_Construct(session_handle);

    if (p_SWESP)
    {
        *p_inj_mgr_hdl = p_SWESP;
        ret_stat = IRIS_IMPL_STATUS_OK;
    }
    else
    {
        IRIS_LOG_ERROR(("IRIS_MPL_LIVE_ESPULL_Create failed status:0x%x", ret_stat));
    }

    IRIS_LOG_MIL(("ESPULL_Create Done status:0x%x", ret_stat));

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Configure(INJECTION_MGR_HANDLE inj_mgr_hdl)
{
    SWESP_INJECTION *p_this = (SWESP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    status = IRIS_IMPL_UTIL_MEM_AllocateStaticP(f_mem_pool_handle,
                                          f_config.video_user_buffer_size,
                                          (void*)&p_this->m_p_video_esp_user_buffer );
    if( status != IRIS_IMPL_STATUS_OK )
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_MEM_AllocateStaticP %u", status ));
    }

    status = IRIS_IMPL_UTIL_MEM_AllocateStaticP(f_mem_pool_handle,
                                          f_config.audio_user_buffer_size,
                                          (void*)&p_this->m_p_audio_esp_user_buffer );
    if( status != IRIS_IMPL_STATUS_OK )
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_MEM_AllocateStaticP %u", status ));
    }

    p_this->m_is_clock_primed = !f_config.comp_start_after_clock_primed;
    p_this->m_is_waiting_for_frame_presented = TRUE;

    IRIS_LOG_MIL(("IRIS_MPL_LIVE_ESPULL_Configure done VideoEspBuf %x AudioEspBuf %x status %u ",
                                p_this->m_p_video_esp_user_buffer,
                                p_this->m_p_audio_esp_user_buffer,
                                status ));

    return IRIS_IMPL_STATUS_OK;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Run(INJECTION_MGR_HANDLE inj_mgr_hdl)
{
    /* Unused in SWESP PULL Model */
    return IRIS_IMPL_STATUS_OK;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Stop(INJECTION_MGR_HANDLE inj_mgr_hdl)
{
    /* Unused in SWESP PULL Model */
    return IRIS_IMPL_STATUS_OK;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Free(INJECTION_MGR_HANDLE inj_mgr_hdl)
{
    SWESP_INJECTION *p_this = (SWESP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    Swesp_CancelCompStartPendingTimeoutTimer(p_this);

    status = IRIS_IMPL_UTIL_MEM_FreeStaticP(f_mem_pool_handle,
                                      p_this->m_p_video_esp_user_buffer );
    if( status != IRIS_IMPL_STATUS_OK )
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_MEM_FreeStaticP %u", status ));
    }

    status = IRIS_IMPL_UTIL_MEM_FreeStaticP(f_mem_pool_handle,
                                      p_this->m_p_audio_esp_user_buffer );
    if( status != IRIS_IMPL_STATUS_OK )
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_MEM_FreeStaticP %u", status ));
    }

    IRIS_LOG_MIL(("IRIS_MPL_LIVE_ESPULL_Free Done"));

    return status;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Destroy(INJECTION_MGR_HANDLE inj_mgr_hdl)
{
    SWESP_INJECTION* p_SWESP = (SWESP_INJECTION*) inj_mgr_hdl;

    UNUSED_PARAM(p_SWESP);

    SWESP_Destruct(p_SWESP);

    IRIS_LOG_MIL(("IRIS_MPL_LIVE_ESPULL_Destroy Done"));

    return IRIS_IMPL_STATUS_OK;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_ConfigComponent(INJECTION_MGR_HANDLE inj_mgr_hdl,
                                              INJMGR_CONFIG_COMP_DATA *p_config_comp_data)
{

    SWESP_INJECTION *p_SWESP = (SWESP_INJECTION*) inj_mgr_hdl;

    if( p_config_comp_data->comp_type == E_IRIS_MPL_COMP_TYPE_VIDEO )
    {
        p_SWESP->m_vid_comp.encode_type = p_config_comp_data->comp_encode_type;
        p_SWESP->m_vid_comp.pid = p_config_comp_data->comp_pid;
    }
    else if ( p_config_comp_data->comp_type == E_IRIS_MPL_COMP_TYPE_AUDIO )
    {
        p_SWESP->m_aud_comp.encode_type = p_config_comp_data->comp_encode_type;
        p_SWESP->m_aud_comp.pid = p_config_comp_data->comp_pid;
    }
    else
    {
        IRIS_LOG_ERROR(("Comp Conf called with invalid type () FAILED !!"));
    }

    return IRIS_IMPL_STATUS_OK;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_EnableComponent(INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type)
{
    SWESP_INJECTION* p_this = (SWESP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;

    IRIS_LOG_INFO(("EnableComponent comp_type %d", comp_type));

    if(comp_type == E_IRIS_MPL_COMP_TYPE_VIDEO)
    {
        p_this->m_is_video_enable_pending = TRUE;
        ret_stat = Swesp_CheckAndStartComponents(p_this, FALSE);
    }
    else if(comp_type == E_IRIS_MPL_COMP_TYPE_AUDIO)
    {
        p_this->m_is_audio_enable_pending = TRUE;
        ret_stat = Swesp_CheckAndStartComponents(p_this, FALSE);
    }
    else
    {
        IRIS_LOG_ERROR(("IRIS_MPL_LIVE_ESPULL_EnableComponent() FAILED !!"));
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    IRIS_LOG_MIL(("EnableComponent Done for %u stat:%x ", comp_type, ret_stat ));

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_DisableComponent(INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type)
{
    SWESP_INJECTION* p_this = (SWESP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_INFO(("DisableComponent comp_type %d", comp_type));

    if(comp_type == E_IRIS_MPL_COMP_TYPE_VIDEO )
    {
        if (p_this->m_is_video_enable_pending == TRUE)
        {
            p_this->m_is_video_enable_pending = FALSE;
            Swesp_UpdateCompStartPendingTimeoutTimer(p_this);
        }
        else
        {
            ret_stat = Swesp_StopVideoDevice(p_this);
            IRIS_CHECK_STATUS_E(ret_stat, "Swesp_StopVideoDevice() FAILED");
        }
    }
    else if (comp_type == E_IRIS_MPL_COMP_TYPE_AUDIO )
    {
        if( p_this->m_is_audio_enable_pending == TRUE)
        {
            p_this->m_is_audio_enable_pending = FALSE;
            Swesp_UpdateCompStartPendingTimeoutTimer(p_this);
        }
        else
        {
            ret_stat = Swesp_StopAudioDevice(p_this);
            IRIS_CHECK_STATUS_E(ret_stat, "Swesp_StopAudioDevice() FAILED");
        }
    }
    else
    {
        IRIS_LOG_ERROR(("IRIS_MPL_LIVE_ESPULL_DisableComponent() FAILED !!"));
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    IRIS_LOG_MIL(("DisableComponent Done for %u stat:%x ", comp_type, ret_stat ));

    return ret_stat;
}

/*============================================================================*/
E_IRIS_MPL_LIVE_COMP_STATUS IRIS_MPL_LIVE_ESPULL_GetCompStatus(INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type)
{
    /* Unused in SWESP PULL Model */
    return IRIS_IMPL_STATUS_OK;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_ClockPrimed (INJECTION_MGR_HANDLE inj_mgr_hdl)
{
    SWESP_INJECTION* p_this = (SWESP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    PLAYER_LOG_FN_ENTRY("IRIS_MPL_LIVE_ESPULL_ClockPrimed");

    if (!p_this->m_is_clock_primed)
    {
        p_this->m_is_clock_primed = TRUE;
        IRIS_LOG_MIL(("Set ClockPrimed TRUE(%d)", p_this->m_is_clock_primed));
        ret_stat = Swesp_CheckAndStartComponents(p_this, FALSE);
        PLAYER_CHECK_STATUS_E(ret_stat, "SwespMgr_CheckAndStartComponents() FAILED");
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_FramePresented (INJECTION_MGR_HANDLE inj_mgr_hdl)
{
    SWESP_INJECTION* p_this = (SWESP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    p_this->m_is_waiting_for_frame_presented = FALSE;

    return IRIS_IMPL_STATUS_OK;

}


/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Reset(INJECTION_MGR_HANDLE inj_mgr_hdl)
{
    PLAYER_LOG_FN_ENTRY("IRIS_MPL_LIVE_ESPULL_Reset");

    IRIS_LOG_INFO(("Resetting AV Decoder"));

    Swesp_DoDecoderReset((SWESP_INJECTION*)inj_mgr_hdl);

    return IRIS_IMPL_STATUS_OK;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_DisableInputFiltering(
                                            INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type)
{
    SWESP_INJECTION* p_this = (SWESP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG             msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    IRIS_LOG_MIL(("DisableInputFiltering comp_type %d", comp_type));
    /*
     * Live drift is monitored continuously when iris live is active.
     * When first component switch from live to Ad source that time
     * if any of component (either video or audio) reaches max drift
     * threshold count. Drift reset will applied for both component
     */
    if (( p_this->m_video_reset_needed_for_drift == FALSE ) &&
        ( p_this->m_audio_reset_needed_for_drift == FALSE ))
    {
        if ( p_this->m_video_no_of_drift_count > f_config.cont_drift_count_for_reset )
        {
            p_this->m_video_reset_needed_for_drift     = TRUE;
            p_this->m_audio_reset_needed_for_drift     = TRUE;

            IRIS_LOG_WARN(("Drift video drifted Applying reset[%u]",
                f_swesp_injection.m_video_no_of_drift_count,
                f_swesp_injection.m_audio_no_of_drift_count));
        }
        if ( p_this->m_audio_no_of_drift_count > f_config.cont_drift_count_for_reset )
        {
            p_this->m_video_reset_needed_for_drift     = TRUE;
            p_this->m_audio_reset_needed_for_drift     = TRUE;

            IRIS_LOG_WARN(("Drift audio drifted Applying reset[%u]",
                f_swesp_injection.m_video_no_of_drift_count,
                f_swesp_injection.m_audio_no_of_drift_count));
        }
#ifdef FEATURE_EMS_TEST_FRAME_WORK
        if((p_this->m_video_reset_needed_for_drift == TRUE) &&\
            (p_this->m_audio_reset_needed_for_drift == TRUE))
        {
            msg.msg_class = E_EMS_SRV_CLASS_DECODER_ERR_RECOVERY;
            msg.type = E_EMS_SRV_MSG_CLASS_TYPE_AV_DRIFT_APPLYING;
            EMS_SRV_SendMessage(&msg);
        }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
    }

    p_this->m_is_ad_file_source = TRUE;

    switch(comp_type)
    {
        case E_IRIS_MPL_COMP_TYPE_VIDEO:
        {
            if ( DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice(p_this->m_session_handle,
                                                                  E_DAI_MPL_DEVICE_TYPE_VIDEO_ESFILTER,
                                                                  p_this->m_video_esfilter_handle,
                                                                  TRUE))
            {
                IRIS_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_StopDevice(VIDEO_ESFILTER) failed"));
                ret_stat = IRIS_IMPL_STATUS_FAILED;
            }

            if ( p_this->m_video_reset_needed_for_drift == TRUE)
            {
                p_this->m_video_reset_needed_for_drift = FALSE;

                if ( DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice(p_this->m_session_handle,
                                                                      E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                      p_this->m_video_decoder_handle,
                                                                      TRUE))
                {
                    IRIS_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_StopDevice(VIDEO_DECODER) failed"));
                    ret_stat = IRIS_IMPL_STATUS_FAILED;
                }

                if ( DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice(p_this->m_session_handle,
                                                                      E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                      p_this->m_video_decoder_handle,
                                                                      TRUE))
                {
                    IRIS_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_StartDevice(VIDEO_DECODER) failed"));
                    ret_stat = IRIS_IMPL_STATUS_FAILED;
                }
            }
        }
            break;

        case E_IRIS_MPL_COMP_TYPE_AUDIO:
        {
            if ( DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice(p_this->m_session_handle,
                                                                  E_DAI_MPL_DEVICE_TYPE_AUDIO_ESFILTER,
                                                                  p_this->m_audio_esfilter_handle,
                                                                  TRUE))
            {
                IRIS_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_StopDevice(AUDIO_ESFILTER) failed"));
                ret_stat = IRIS_IMPL_STATUS_FAILED;
            }

            if ( p_this->m_audio_reset_needed_for_drift == TRUE)
            {
                p_this->m_audio_reset_needed_for_drift = FALSE;
                if ( DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice(p_this->m_session_handle,
                                                                      E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                                                      p_this->m_audio_decoder_handle,
                                                                      TRUE))
                {
                    IRIS_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_StopDevice(VIDEO_DECODER) failed"));
                    ret_stat = IRIS_IMPL_STATUS_FAILED;
                }

                if ( DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice(p_this->m_session_handle,
                                                                      E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                                                      p_this->m_audio_decoder_handle,
                                                                      TRUE))
                {
                    IRIS_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_StartDevice(VIDEO_DECODER) failed"));
                    ret_stat = IRIS_IMPL_STATUS_FAILED;
                }
            }
        }
            break;
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_EnableInputFiltering(
                                            INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type)
{
    SWESP_INJECTION* p_this = (SWESP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_MIL(("EnableInputFiltering comp_type %d", comp_type));

    p_this->m_is_ad_file_source = FALSE;
    p_this->m_video_no_of_drift_count = 0;
    p_this->m_audio_no_of_drift_count = 0;

    switch(comp_type)
    {
        case E_IRIS_MPL_COMP_TYPE_VIDEO:
        {
            if ( DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice(p_this->m_session_handle,
                                                                  E_DAI_MPL_DEVICE_TYPE_VIDEO_ESFILTER,
                                                                  p_this->m_video_esfilter_handle,
                                                                  FALSE))
            {
                IRIS_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_StartDevice(VIDEO_ESFILTER) failed"));
                ret_stat = IRIS_IMPL_STATUS_FAILED;
            }
        }
            break;

        case E_IRIS_MPL_COMP_TYPE_AUDIO:
        {
            if ( DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice(p_this->m_session_handle,
                                                                  E_DAI_MPL_DEVICE_TYPE_AUDIO_ESFILTER,
                                                                  p_this->m_audio_esfilter_handle,
                                                                  FALSE))
            {
                IRIS_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_StartDevice(AUDIO_ESFILTER) failed"));
                ret_stat = IRIS_IMPL_STATUS_FAILED;
            }
        }
            break;
    }

    return ret_stat;
}

/*****************************************************************************
 *  Function Name : SWESP_Construct
 ****************************************************************************/
 /*!
 *  \brief          Construct SWESP
 *
 *  \param[in]      session_handle - active session handle
 *  \param[out]     None.
 *
 *  \return         valid SWESP_INJECTION pointer if successful
 *                  NULL for any errors
 *
 *****************************************************************************/
static SWESP_INJECTION* SWESP_Construct(DAI_SESSION_HANDLE session_handle)
{
    SWESP_INJECTION *p_this = &f_swesp_injection;
    errno_t         safec_ret = EOK;

    PLAYER_DECLARE_FUNCTION("SWESP_Construct");

    IRIS_LOG_MIL(("SWESP_Construct for session %d", session_handle));

    if (session_handle != NULL)
    {
        p_this->m_session_handle                   = session_handle;
        p_this->m_video_decoder_handle             = DAI_DEVICE_HANDLE_INVALID;
        p_this->m_audio_decoder_handle             = DAI_DEVICE_HANDLE_INVALID;
        p_this->m_video_esfilter_handle            = DAI_DEVICE_HANDLE_INVALID;
        p_this->m_audio_esfilter_handle            = DAI_DEVICE_HANDLE_INVALID;
        p_this->m_pcr_pid                          = 0;
        p_this->m_aud_comp.is_comp_enabled         = FALSE;
        p_this->m_vid_comp.is_comp_enabled         = FALSE;

        p_this->m_is_video_enable_pending          = FALSE;
        p_this->m_is_audio_enable_pending          = FALSE;
        p_this->m_is_clock_primed                  = FALSE;
        p_this->m_p_video_esp_user_buffer          = NULL;
        p_this->m_p_audio_esp_user_buffer          = NULL;

        p_this->m_video_no_of_drift_count          = 0;
        p_this->m_audio_no_of_drift_count          = 0;
        p_this->m_video_decoder_fd                 = -1;
        p_this->m_audio_decoder_fd                 = -1;
        p_this->m_video_reset_needed_for_drift     = FALSE;
        p_this->m_audio_reset_needed_for_drift     = FALSE;
        p_this->m_is_ad_file_source                = FALSE;

        p_this->m_comp_start_pending_timer         = TIMER_HANDLE_INVALID;

        p_this->m_is_substitution_reset_done       = FALSE;

        p_this->m_is_waiting_for_frame_presented   = FALSE;

        p_this->m_decoder_recovery_inprogress      = FALSE;

        p_this->m_frame_present_retry_count        = 0;

        p_this->m_decode_starttime_ms              = 0;

        p_this->m_p_sync_sem = OSSemCreate(1);

        safec_ret = memset_s(&p_this->m_aud_comp, sizeof(p_this->m_aud_comp),
                             0, sizeof(p_this->m_aud_comp));
        PLAYER_ASSERT(ERR_IS_OK(safec_ret));

        safec_ret = memset_s(&p_this->m_vid_comp, sizeof(p_this->m_vid_comp),
                             0, sizeof(p_this->m_vid_comp));
        PLAYER_ASSERT(ERR_IS_OK(safec_ret));
    }

EXIT_POINT:
    return p_this;
}

/*****************************************************************************
 *  Function Name : SWESP_Destruct
 ****************************************************************************/
 /*!
 *  \brief          Terminate SWESP and free all resources
 *
 *  \param[in]      p_SWESP_injection - valid pointer SWESP struct.
 *  \param[out]     None.
 *
 *  \return         None.
 *
 *****************************************************************************/
static void SWESP_Destruct(SWESP_INJECTION *p_this)
{
    (void) OSSemDestroy(p_this->m_p_sync_sem);

    p_this->m_session_handle = NULL;
    p_this->m_video_decoder_handle  = DAI_DEVICE_HANDLE_INVALID;
    p_this->m_audio_decoder_handle  = DAI_DEVICE_HANDLE_INVALID;
    p_this->m_video_esfilter_handle = DAI_DEVICE_HANDLE_INVALID;
    p_this->m_audio_esfilter_handle = DAI_DEVICE_HANDLE_INVALID;
}

/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/*****************************************************************************
 *  Function Name : SWESP_ReadConfig
 ****************************************************************************/
 /*!
 *  \brief          Open player config file, read and store the config values in SWESP internal structure then close config file.
 *
 *  \param[in]      None
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
static DAI_PLAYER_STATUS SWESP_ReadConfig(void)
{
    DAI_PLAYER_STATUS ret_stat = DAI_PLAYER_STATUS_OK;
    SYSTEM_STATUS sys_stat = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    PLAYER_LOG_FN_ENTRY("SWESP_ReadConfig");

    /* Open config file */
    if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_OpenFile(
                                                    IRIS_IMPL_CONFIG_FILENAME,
                                                    &file_handle))))
    {
        PLAYER_LOG_FATAL(("SYSTEMCONFIG_OpenFile() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetBooleanValue(
                                                                        file_handle,
                                                                        "SWESP",
                                                                        "COMP_START_AFTER_CLOCK_PRIMED",
                                                                        &f_config.comp_start_after_clock_primed))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetBooleanValue() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(
                                                                        file_handle,
                                                                        "SWESP",
                                                                        "COMP_START_PENDING_TIMEOUT",
                                                                        &f_config.comp_start_pending_timeout))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetBooleanValue() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(
                                                                        file_handle,
                                                                        "SWESP",
                                                                        "VIDEO_USER_BUFFER_SIZE",
                                                                        &f_config.video_user_buffer_size))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(
                                                                        file_handle,
                                                                        "SWESP",
                                                                        "AUDIO_USER_BUFFER_SIZE",
                                                                        &f_config.audio_user_buffer_size))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(
                                                                        file_handle,
                                                                        "SWESP",
                                                                        "CONT_DRIFT_COUNT_FOR_RESET",
                                                                        &f_config.cont_drift_count_for_reset))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(
                                                                        file_handle,
                                                                        "SWESP",
                                                                        "VIDEO_DRIFT_TOLERANCE_MS",
                                                                        &f_config.vid_drift_toler_ms))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(
                                                                        file_handle,
                                                                        "SWESP",
                                                                        "AUDIO_DRIFT_TOLERANCE_PERCENT",
                                                                        &f_config.aud_drift_toler_percent))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(
                                                                        file_handle,
                                                                        "SWESP",
                                                                        "FRAME_PRESENT_RETRY_TIMEOUT_MS",
                                                                        &f_config.frame_present_retry_timeout_ms))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(
                                                                        file_handle,
                                                                        "SWESP",
                                                                        "FRAME_PRESENT_MAX_RETRY_COUNT",
                                                                        &f_config.frame_present_max_retry_count))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else
    {
        PLAYER_LOG_MIL(("COMP_START_AFTER_CLOCK_PRIMED %d COMP_START_PENDING_TIMEOUT %u VIDEO_USER_BUFFER_SIZE %u AUDIO_USER_BUFFER_SIZE %u",
                        f_config.comp_start_after_clock_primed,
                        f_config.comp_start_pending_timeout,
                        f_config.video_user_buffer_size,
                        f_config.audio_user_buffer_size ));

        PLAYER_LOG_MIL(("Drift Config VIDEO_DRIFT_TOLERANCE_MS %u AUDIO_DRIFT_TOLERANCE_PERCENT %u CONT_DRIFT_COUNT_FOR_RESET %u",
                        f_config.vid_drift_toler_ms,
                        f_config.aud_drift_toler_percent,
                        f_config.cont_drift_count_for_reset ));

    }

    if (SYSTEMCONFIG_HANDLE_INVALID != file_handle)
    {
        if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_CloseFile(file_handle))))
        {
            PLAYER_LOG_FATAL(("SYSTEMCONFIG_CloseFile() failed 0x%08X", sys_stat));
            ret_stat = DAI_PLAYER_STATUS_FAILURE;
        }
    }

    PLAYER_LOG_FN_EXIT(ret_stat);
    return ret_stat;
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Swesp_CheckFramePresentTimeOut(SWESP_INJECTION *p_this)
{
    UBYTE os_err = 0;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG             msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    /* If FRAME_PRESENTED is not received within configured timeout, then
     * notify DECODER_ERROR which will restart both decoders */
    uint32_t time_since_decode_start = IRIS_IMPL_UTIL_GetMonotonicTimeInMs() -
                                            p_this->m_decode_starttime_ms;

    if (time_since_decode_start > f_config.frame_present_retry_timeout_ms)
    {
#ifdef FEATURE_EMS_TEST_FRAME_WORK
        msg.msg_class = E_EMS_SRV_CLASS_FRAME_PRES_ERR_RESTART_DECODER;
        EMS_SRV_SendMessage(&msg);
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

        PLAYER_LOG_MIL(("DEC_ERR_RECOVERY: FramePresented TimeOut !!!"));

        OSSemPend(p_this->m_p_sync_sem, OS_NO_TIMEOUT, &os_err);

        p_this->m_decoder_recovery_inprogress = TRUE;
        OSSemPost(p_this->m_p_sync_sem);
        p_this->m_frame_present_retry_count++;

        Swesp_DoDecoderReset(p_this);

        OSSemPend(p_this->m_p_sync_sem, OS_NO_TIMEOUT, &os_err);
        p_this->m_decoder_recovery_inprogress = FALSE;
        OSSemPost(p_this->m_p_sync_sem);
    }

    if (p_this->m_frame_present_retry_count >= f_config.frame_present_max_retry_count)
    {
        p_this->m_is_waiting_for_frame_presented = FALSE;
    }
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Swesp_CheckAndStartComponents(SWESP_INJECTION *p_this,
                                                    bool timeout_force_start)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_MIL(("VidCompType %u VidEnblePend %u AudEnblePend %u ClockPrimed %u force_start %u",
                    p_this->m_vid_comp.encode_type,
                    p_this->m_is_video_enable_pending,
                    p_this->m_is_audio_enable_pending,
                    p_this->m_is_clock_primed,
                    timeout_force_start));

    /* Before CLOCK_PRIMED, none of the components can be started except in
       RADIO (AUDIO-only) services where PCR may not be present */
    if ((E_IRIS_MPL_COMP_ENCODING_TYPE_UNDEF == p_this->m_vid_comp.encode_type ) ||
        (p_this->m_is_clock_primed || timeout_force_start))
    {
        if (p_this->m_is_video_enable_pending)
        {
            p_this->m_is_video_enable_pending = FALSE;
            p_this->m_video_no_of_drift_count = 0;
            ret_stat = Swesp_StartVideoDevice(p_this);
            IRIS_CHECK_STATUS_E(ret_stat, "Swesp_StartVideoDevice() FAILED stat:%x", ret_stat);
        }

        if (p_this->m_is_audio_enable_pending)
        {
            /* AUDIO should only be STARTED after VIDEO if VIDEO component present */
            if ((E_IRIS_MPL_COMP_ENCODING_TYPE_UNDEF == p_this->m_aud_comp.encode_type) ||
                (p_this->m_vid_comp.is_comp_enabled) || timeout_force_start)
            {
                p_this->m_is_audio_enable_pending = FALSE;
                p_this->m_audio_no_of_drift_count = 0;
                ret_stat = Swesp_StartAudioDevice(p_this);
                IRIS_CHECK_STATUS_E(ret_stat, "Swesp_StartAudioDevice() FAILED stat:%x", ret_stat);
            }
        }
    }

    /* start/cancel component start PENDING timer as required */
    Swesp_UpdateCompStartPendingTimeoutTimer(p_this);

    return ret_stat;
}

/*---------------------------------------------------------------------------*/
static void Swesp_UpdateCompStartPendingTimeoutTimer(SWESP_INJECTION *p_this)
{
    /* If any of the components are PENDING, set wait timeout timer to handle
       cases such as missing/invalid PCR_PID and VIDEO not authorized. These are
       not expected to be valid cases in DAI services so this is just fallback */
    if (p_this->m_is_video_enable_pending || p_this->m_is_audio_enable_pending)
    {
        Swesp_SetCompStartPendingTimeoutTimer(p_this);
    }
    else
    {
        /* If NONE of components are PENDING, we cancel timer if previously set */
        Swesp_CancelCompStartPendingTimeoutTimer(p_this);
    }
}

/*---------------------------------------------------------------------------*/
static void Swesp_SetCompStartPendingTimeoutTimer(SWESP_INJECTION *p_this)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    /* Set only if not already set as this might be called for VIDEO and AUDIO */
    if (TIMER_HANDLE_INVALID == p_this->m_comp_start_pending_timer)
    {
        ret_stat = IRIS_IMPL_UTIL_SetTimeout(Swesp_CompStartPendingTimeoutHandler,
                                       p_this,
                                       f_config.comp_start_pending_timeout,
                                       &p_this->m_comp_start_pending_timer);

        if(IRIS_IMPL_STATUS_OK != ret_stat)
        {
            IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_SetTimeout() FAILED status:%x", ret_stat));
        }
    }
}

/*---------------------------------------------------------------------------*/
static void Swesp_CancelCompStartPendingTimeoutTimer(SWESP_INJECTION *p_this)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    if (TIMER_HANDLE_INVALID != p_this->m_comp_start_pending_timer)
    {
        ret_stat = IRIS_IMPL_ClearTimeout(p_this->m_comp_start_pending_timer);
        if(IRIS_IMPL_STATUS_OK != ret_stat)
        {
            IRIS_LOG_ERROR(("IRIS_IMPL_ClearTimeout() FAILED status:%x", ret_stat));
        }

        p_this->m_comp_start_pending_timer = TIMER_HANDLE_INVALID;
    }
}

/*---------------------------------------------------------------------------*/
static void Swesp_CompStartPendingTimeoutHandler(TIMER_HANDLE timer_handle,
                                                    void *p_user_data)
{
    SWESP_INJECTION *p_this = (SWESP_INJECTION*) p_user_data;
    DAI_PLAYER_STATUS ret_stat = DAI_PLAYER_STATUS_FAILURE;

    PLAYER_ASSERT(timer_handle == p_this->m_comp_start_pending_timer);
    p_this->m_comp_start_pending_timer = TIMER_HANDLE_INVALID;

    PLAYER_LOG_ERROR(("FALLBACK: Component Start Pending TIMER TIMEDOUT, "
                      "clock_primed %d, video_pending %d, audio_pending %d",
                      p_this->m_is_clock_primed,
                      p_this->m_is_video_enable_pending,
                      p_this->m_is_audio_enable_pending));

    ret_stat = Swesp_CheckAndStartComponents(p_this, TRUE);
    PLAYER_CHECK_STATUS_E(ret_stat, "Swesp_CheckAndStartComponents() FAILED");
}


/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Swesp_StartVideoDevice(SWESP_INJECTION *p_this)
{
    DAI_MPL_DEVICE_PARAMS device_params = { 0 };
    DAI_SDK_MPL_STATUS    mpl_stat = DAI_SDK_MPL_STATUS_FAILURE;
    IRIS_IMPL_STATUS      status = IRIS_IMPL_STATUS_FAILED;

    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_GetDeviceHandle(
                                                    p_this->m_session_handle,
                                                    E_DAI_MPL_DEVICE_TYPE_VIDEO_ESFILTER,
                                                    &p_this->m_video_esfilter_handle,
                                                    &device_params))
    {
        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetDeviceHandle(VIDEO_ESFILTER) failed"));
    }
    else if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_GetDeviceHandle(
                                                    p_this->m_session_handle,
                                                    E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                    &p_this->m_video_decoder_handle,
                                                    &device_params))
    {
        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetDeviceHandle(VIDEO_DECODER) failed"));
    }
    else if (IRIS_IMPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_GetVideoDecoderHandle(
                                                    p_this->m_session_handle,
                                                    &p_this->m_video_decoder_fd ))
    {
        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetVideoDecoderHandle (VIDEO_DECODER fd) failed"));
    }
    else
    {
        PLAYER_LOG_MIL(("Video Injection started with esfilter_handle %d and decoder_handle %d",
                        p_this->m_video_esfilter_handle, p_this->m_video_decoder_handle));


        mpl_stat = IRIS_MPL_LIVE_DEVICE_StartDevice(p_this->m_session_handle,
                                              E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                              p_this->m_video_decoder_handle,
                                              FALSE);
        if (DAI_SDK_MPL_STATUS_OK != mpl_stat)
        {
            PLAYER_LOG_FATAL(("IRIS_MPL_LIVE_DEVICE_StartDevice(VIDEO_DECODER) failed"));
        }
        else
        {
            status = IRIS_IMPL_STATUS_OK;
            p_this->m_vid_comp.is_comp_enabled = TRUE;
            PLAYER_LOG_MIL(("Video decoder decoder_handle %d", p_this->m_video_decoder_handle));
        }
        p_this->m_decode_starttime_ms = IRIS_IMPL_UTIL_GetMonotonicTimeInMs();

    }
    return status;
}
/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Swesp_StartAudioDevice(SWESP_INJECTION *p_this)
{
    DAI_MPL_DEVICE_PARAMS device_params = { 0 };
    DAI_SDK_MPL_STATUS    mpl_stat = DAI_SDK_MPL_STATUS_FAILURE;
    IRIS_IMPL_STATUS      status = IRIS_IMPL_STATUS_FAILED;

    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_GetDeviceHandle(
                                                    p_this->m_session_handle,
                                                    E_DAI_MPL_DEVICE_TYPE_AUDIO_ESFILTER,
                                                    &p_this->m_audio_esfilter_handle,
                                                    &device_params))
    {
        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetDeviceHandle(AUDIO_ESFILTER) failed"));
    }
    else if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_GetDeviceHandle(
                                                    p_this->m_session_handle,
                                                    E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                                    &p_this->m_audio_decoder_handle,
                                                    &device_params))
    {
        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetDeviceHandle(AUDIO_DECODER) failed"));
    }
    else
    {
        PLAYER_LOG_MIL(("Audio Injection started with esfilter_handle %d and decoder_handle %d",
                        p_this->m_audio_esfilter_handle, p_this->m_audio_decoder_handle));


        mpl_stat = IRIS_MPL_LIVE_DEVICE_StartDevice(p_this->m_session_handle,
                                              E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                              p_this->m_audio_decoder_handle,
                                              FALSE);
        if (DAI_SDK_MPL_STATUS_OK != mpl_stat)
        {
            PLAYER_LOG_FATAL(("IRIS_MPL_LIVE_DEVICE_StartDevice(AUDIO_DECODER) failed"));
        }
        else
        {
            status = IRIS_IMPL_STATUS_OK;
            p_this->m_aud_comp.is_comp_enabled = TRUE;
            PLAYER_LOG_MIL(("Audio decoder decoder_handle %d", p_this->m_audio_decoder_handle));
        }
    }
    return status;
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Swesp_StopVideoDevice (SWESP_INJECTION *p_this)
{
    IRIS_IMPL_STATUS      status = IRIS_IMPL_STATUS_OK;

    PLAYER_LOG_MIL(("Vid Comp enabled?? %u", p_this->m_vid_comp.is_comp_enabled));

    if (TRUE == p_this->m_vid_comp.is_comp_enabled)
    {
        if (DAI_DEVICE_HANDLE_INVALID != p_this->m_video_esfilter_handle)
        {
            if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(
                                                            p_this->m_session_handle,
                                                            E_DAI_MPL_DEVICE_TYPE_VIDEO_ESFILTER,
                                                            p_this->m_video_esfilter_handle))
            {
                PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(VIDEO_ESFILTER) failed"));
                status = IRIS_IMPL_STATUS_FAILED;
            }
        }

        if (DAI_DEVICE_HANDLE_INVALID != p_this->m_video_decoder_handle)
        {
            if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(
                                                            p_this->m_session_handle,
                                                            E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                            p_this->m_video_decoder_handle))
            {
                PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(VIDEO_DECODER) failed"));
                status = IRIS_IMPL_STATUS_FAILED;
            }
        }

        if(status == IRIS_IMPL_STATUS_OK)
        {
            p_this->m_video_esfilter_handle = DAI_DEVICE_HANDLE_INVALID;
            p_this->m_video_decoder_handle  = DAI_DEVICE_HANDLE_INVALID;
            p_this->m_video_decoder_fd      = -1;
            p_this->m_vid_comp.is_comp_enabled = FALSE;
        }
    }
    else
    {
        PLAYER_LOG_WARN(("Vid Comp Alrdy Disabled. Pid %d", p_this->m_vid_comp.pid));
    }
    return status;
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Swesp_StopAudioDevice (SWESP_INJECTION *p_this)
{
    IRIS_IMPL_STATUS      status = IRIS_IMPL_STATUS_OK;

    PLAYER_LOG_MIL(("Aud Comp enabled?? %u", p_this->m_aud_comp.is_comp_enabled));

    if (TRUE == p_this->m_aud_comp.is_comp_enabled)
    {
        if (DAI_DEVICE_HANDLE_INVALID != p_this->m_audio_esfilter_handle)
        {
            if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(
                                                            p_this->m_session_handle,
                                                            E_DAI_MPL_DEVICE_TYPE_AUDIO_ESFILTER,
                                                            p_this->m_audio_esfilter_handle))
            {
                PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(AUDIO_ESFILTER) failed"));
                status = IRIS_IMPL_STATUS_FAILED;
            }
        }

        if (DAI_DEVICE_HANDLE_INVALID != p_this->m_audio_decoder_handle)
        {
            if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(
                                                            p_this->m_session_handle,
                                                            E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                                            p_this->m_audio_decoder_handle))
            {
                PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(AUDIO_DECODER) failed"));
                status = IRIS_IMPL_STATUS_FAILED;
            }
        }

        if(status == IRIS_IMPL_STATUS_OK)
        {
            p_this->m_audio_esfilter_handle = DAI_DEVICE_HANDLE_INVALID;
            p_this->m_audio_decoder_handle  = DAI_DEVICE_HANDLE_INVALID;
            p_this->m_aud_comp.is_comp_enabled = FALSE;
        }
    }
    else
    {
        PLAYER_LOG_WARN(("Aud Comp Alrdy Disabled. Pid %d", p_this->m_aud_comp.pid));
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static bool Swesp_IsLiveVideoPTSDrifted(SWESP_INJECTION *p_this)
{
    IRIS_IMPL_STATUS      mpl_stat = IRIS_IMPL_STATUS_OK;
    IRIS_MPL_PTS_t        mpl_pts = {0};
    dai_uint64_t mpl_pts_64;
    DAI_MPL_PTS_t mpl_stc = { 0 };
    dai_uint64_t mpl_stc_64;
    uint32_t pts_diff;
    bool b_is_live_drifted = FALSE;

    PLAYER_DECLARE_FUNCTION("Swesp_IsLivePTSDrifted");

    mpl_stat = IRIS_MPL_LIVE_DEVICE_GetVideoDecoderPts(p_this->m_session_handle,
                                               p_this->m_video_decoder_fd,
                                               &mpl_pts);
    if (IRIS_IMPL_STATUS_NOT_AVAILABLE == mpl_stat)
    {
        PLAYER_LOG_INFO(("PTS not available "));
    }
    else if (IRIS_IMPL_STATUS_OK != mpl_stat)
    {
        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetVideoDecoderPts failed %u",mpl_stat));
    }
    else
    {
        mpl_stat = IRIS_MPL_LIVE_DEVICE_GetSTCClock(p_this->m_session_handle, &mpl_stc );
        if (DAI_SDK_MPL_STATUS_OK == mpl_stat)
        {
            mpl_stc_64 = IRIS_IMPL_UTIL_PTS_FROM_U32(mpl_stc.high, mpl_stc.low);
            mpl_pts_64 = IRIS_IMPL_UTIL_PTS_FROM_U32(mpl_pts.high, mpl_pts.low);
            if (IRIS_IMPL_UTIL_PTS_IsNearPtsGreaterOrEqual(mpl_stc_64, mpl_pts_64))
            {
                pts_diff = IRIS_IMPL_UTIL_PTS_SUB( mpl_stc_64, mpl_pts_64 );
            }
            else
            {
                pts_diff = 0u;
            }

            if (pts_diff > (f_config.vid_drift_toler_ms * IRIS_IMPL_UTIL_PTS_TICKS_PER_MS))
            {
                PLAYER_LOG_INFO(("Drift detected going to flush STC {high %u low %u} "
                                 "PTS {high %u low %u} diff %u (%u ms)",
                                 mpl_stc.high, mpl_stc.low,
                                 mpl_pts.high, mpl_pts.low,
                                 pts_diff, pts_diff / IRIS_IMPL_UTIL_PTS_TICKS_PER_MS));
                b_is_live_drifted = TRUE;
            }
            else
            {
                PLAYER_LOG_INFO(("STC {high %u low %u} PTS {high %u low %u} diff %u (%u ms)",
                                 mpl_stc.high, mpl_stc.low,
                                 mpl_pts.high, mpl_pts.low,
                                 pts_diff, pts_diff / IRIS_IMPL_UTIL_PTS_TICKS_PER_MS));
            }
        }
        else
        {
            PLAYER_LOG_WARN(("STC not available %u",mpl_stat));
        }
    }
    return b_is_live_drifted;
}

/*---------------------------------------------------------------------------*/
static bool Swesp_IsLiveAudioDrifted(SWESP_INJECTION *p_this)
{
    uint32_t buffer_size;
    uint32_t aud_available_bytes;
    uint32_t drift_threshold_bytes;
    bool b_is_live_drifted = FALSE;
    DAI_SDK_MPL_STATUS mpl_stat = DAI_SDK_MPL_STATUS_FAILURE;

    PLAYER_DECLARE_FUNCTION("Swesp_IsLiveAudioDrifted");

    if (p_this->m_audio_decoder_handle != DAI_DEVICE_HANDLE_INVALID)
    {
        mpl_stat = IRIS_MPL_LIVE_DEVICE_GetCurrentBufferStatus (p_this->m_audio_decoder_handle,
                                                        &buffer_size,
                                                        &aud_available_bytes);
        if (DAI_SDK_MPL_STATUS_OK != mpl_stat)
        {
            PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetCurrentBufferStatus() failed with 0x%08X", mpl_stat));
        }
        else
        {
            /*
             * Audio rate buffer is above 50 percent of full buffer size is considered
             * it as audio delayed in rate buffer. Considering Live scenior any data
             * coming into rate buffer will be consumed by decoder in normal case
             * so considering live audio bitrate is ~ 256kbps which shouldn't holded more
             * than 2 secs.
             */

            drift_threshold_bytes = (buffer_size * f_config.aud_drift_toler_percent) / 100u;

            if ( aud_available_bytes > drift_threshold_bytes )
            {
                b_is_live_drifted = TRUE;
                PLAYER_LOG_INFO(("Audio maybe drifted from live point BufferSize %u AvailableSize %u",
                                 drift_threshold_bytes, aud_available_bytes ));
            }
        }

    }
    else
    {
        PLAYER_LOG_ERROR(("Invlaid audio handle"));
    }

    return b_is_live_drifted;
}

/*---------------------------------------------------------------------------*/
static void Swesp_StopDecoder(SWESP_INJECTION *p_this, E_IRIS_MPL_COMP_TYPE comp_type)
{
    DAI_SDK_MPL_STATUS mpl_status;

    PLAYER_DECLARE_FUNCTION("Swesp_StopDecoder");

    switch(comp_type)
    {
        case E_IRIS_MPL_COMP_TYPE_VIDEO:
        {
            /* stop and flush the video decoder rate buffer */
            mpl_status = IRIS_MPL_LIVE_DEVICE_StopDevice(p_this->m_session_handle,
                                                   E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                   p_this->m_video_decoder_handle,
                                                   TRUE);
            if (DAI_SDK_MPL_STATUS_OK != mpl_status)
            {
                PLAYER_LOG_FATAL(("IRIS_MPL_LIVE_DEVICE_StopDevice(%u, VIDEO_DECODER, %d) failed",
                                  p_this->m_session_handle,
                                  p_this->m_video_decoder_handle));
            }
            else
            {
                PLAYER_LOG_INFO(("Stop Video decoder is success"));
            }
        }
        break;

        case E_IRIS_MPL_COMP_TYPE_AUDIO:
        {
            /* stop and flush the audio decoder rate buffer */
            mpl_status = IRIS_MPL_LIVE_DEVICE_StopDevice(p_this->m_session_handle,
                                                   E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                                   p_this->m_audio_decoder_handle,
                                                   TRUE);
            if (DAI_SDK_MPL_STATUS_OK != mpl_status)
            {
                PLAYER_LOG_FATAL(("IRIS_MPL_LIVE_DEVICE_StopDevice(%u, AUDIO_DECODER, %d) failed",
                                  p_this->m_session_handle,
                                  p_this->m_audio_decoder_handle));
            }
            else
            {
                PLAYER_LOG_INFO(("Stop Audio decoder is success"));
            }
        }
        break;
    }
}

/*---------------------------------------------------------------------------*/
static void Swesp_StartDecoder(SWESP_INJECTION *p_this, E_IRIS_MPL_COMP_TYPE comp_type)
{
    DAI_SDK_MPL_STATUS mpl_status;

    PLAYER_DECLARE_FUNCTION("Swesp_StartDecoder");

    switch(comp_type)
    {
        case E_IRIS_MPL_COMP_TYPE_VIDEO:
        {
            mpl_status = IRIS_MPL_LIVE_DEVICE_StartDevice(p_this->m_session_handle,
                                                  E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                  p_this->m_video_decoder_handle,
                                                  FALSE);
            if (DAI_SDK_MPL_STATUS_OK != mpl_status)
            {
                PLAYER_LOG_FATAL(("IRIS_MPL_LIVE_DEVICE_StartDevice(VIDEO_DECODER) failed"));
            }
            else
            {
                PLAYER_LOG_INFO(("Video Decoder Start Success"));
            }
        }
        break;

        case E_IRIS_MPL_COMP_TYPE_AUDIO:
        {
            mpl_status = IRIS_MPL_LIVE_DEVICE_StartDevice(p_this->m_session_handle,
                                                  E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                                  p_this->m_audio_decoder_handle,
                                                  FALSE);
            if (DAI_SDK_MPL_STATUS_OK != mpl_status)
            {
                PLAYER_LOG_FATAL(("IRIS_MPL_LIVE_DEVICE_StartDevice(AUDIO_DECODER) failed"));
            }
            else
            {
                PLAYER_LOG_INFO(("Audio Decoder Start Success"));
            }
        }
        break;
    }
}

/*---------------------------------------------------------------------------*/
static void Swesp_DoDecoderReset(SWESP_INJECTION *p_this)
{
    PLAYER_DECLARE_FUNCTION("Swesp_DoDecoderReset");
    PLAYER_LOG_MIL(("Triggering DECODER Reset"));

    /* Stop Video and Audio decoder */
    Swesp_StopDecoder(p_this, E_IRIS_MPL_COMP_TYPE_VIDEO);

    Swesp_StopDecoder(p_this, E_IRIS_MPL_COMP_TYPE_AUDIO);

    /* Start decoder for VIDEO before AUDIO */
    Swesp_StartDecoder(p_this, E_IRIS_MPL_COMP_TYPE_VIDEO);

    /* Start decoder for AUDIO after VIDEO */
    Swesp_StartDecoder(p_this, E_IRIS_MPL_COMP_TYPE_AUDIO);

    PLAYER_LOG_MIL(("DECODER Reset Completed!"));
}

/*---------------------------------------------------------------------------*/

/* EOF */
