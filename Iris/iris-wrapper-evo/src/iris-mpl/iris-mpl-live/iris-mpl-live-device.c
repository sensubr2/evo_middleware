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
*  Project Name     : IRIS-IMPL
*  Task/Module Name : IRIS-MPL-LIVE
*  File Name        : iris-mpl-live-device.c
*  Author           : Pravin Chenthilkumar
*  Originated       :
*  Description      : This module provides helper functions abstracting CDI
*                     device access via system calls (direct or via cdi_proxy),
*                     CORE and SHIM from main IRIS-IMPL modules which
*                     implement IRIS-MPL-LIVE functionality.
*                     Currently this is an exact copy of DAI-SDK 1.0 MPL
*                     implementation for dai-mpl-device.h but expected to be
*                     adapted as required over the course of development.
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library includes */
#include <sys/time.h>   /* For 'struct timeval' used in 'ucos.h' included by 'shim_dmx_interface.h' */
#include <unistd.h>     /* For write() */
#include <sys/types.h>  /* For ssize_t */
#include <sys/ioctl.h>
#include <sys/mman.h>

/* Interface being implemented by this source file */
#include "iris-mpl-live-device.h"

/* Internal inter-service includes */
#include "iris-impl-util-log.h"
#include "iris-mpl-cdi-wrapper.h"
#include "iris-impl-util-pts-utils.h"
#include "iris-impl-common.h"
#include "iris-impl-util-circular-buffer.h"
#include "iris-impl-util-mem.h"

/* SHIM includes */
/* Replacing PTS to HDI_PTS_UNUSED in HDI headers to avoid namespace conflict with
   CDI headers which are included next. We do not use HDI PTS so this is ok */
#define PTS HDI_PTS_UNUSED
#include "shim_dmx_interface.h"
#undef PTS
#include "type.h"
#include "hditype.h"
#include "hx_vcr.h"
#include "hdivideo.h"
#include "hdiaudio.h"
#include "shim_iris_live_tsp.h"
#include "shim_iris_live.h"

/* CDI includes */
#include "common.h"
#include "demuxelementaryfilter.h"
#include "videodecoder.h"
#include "audiodecoder.h"
#include "demuxchunkinput.h"
#include "demuxoutput.h"
#include "cdi_proxy.h" /* for iCDIP interface which this module calls */

/* CMCF includes */
#include "systemconfig.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_IMPL_LOG_ACTIVE_SEGID          g_IRIS_MPL_LIVE_logging_id

#define GOTO_DAI_MPL_EXIT_LABEL goto _DAI_MPL_EXIT_LABEL
#define DAI_MPL_EXIT_POINT      _DAI_MPL_EXIT_LABEL

#define DAI_MPL_XERR_GO(expression) \
    do { \
        if (!(expression)) { \
            DAI_MPL_LOG_ERROR(("**** XERR_GO: %s failed", #expression)); \
            GOTO_DAI_MPL_EXIT_LABEL; \
        } \
    } while(0)

#define DAI_MPL_DECLARE_FUNCTION(function)  IRIS_LOG_DECLARE_FUNC(function)
#define DAI_MPL_LOG_FN_ENTRY(function)      IRIS_LOG_FN_ENTRY(function)
#define DAI_MPL_LOG_FN_EXIT(status)         IRIS_LOG_FN_EXIT(status)
#define DAI_MPL_LOG_CB_ENTRY()              IRIS_LOG_CB_ENTRY()
#define DAI_MPL_LOG_CB_EXIT(status)         IRIS_LOG_CB_EXIT(status)
#define DAI_MPL_LOG_PARAMS(message)         IRIS_LOG_PARAMS(message)
#define DAI_MPL_LOG_RETURN(message)         IRIS_LOG_RETURN(message)
#define DAI_MPL_LOG_EVENT(message)          IRIS_LOG_EVENT(message)
#define DAI_MPL_LOG_INFO(message)           IRIS_LOG_INFO(message)
#define DAI_MPL_LOG_WARN(message)           IRIS_LOG_WARN(message)
#define DAI_MPL_LOG_MIL(message)            IRIS_LOG_MIL(message)
#define DAI_MPL_LOG_ERROR(message)          IRIS_LOG_ERROR(message)
#define DAI_MPL_LOG_FATAL(message)          IRIS_LOG_FATAL(message)
#define DAI_MPL_LOG_VERBOSE(message)        IRIS_LOG_VERBOSE(message)


#define ARRAY_SIZE(array)   sizeof(array)/sizeof(array[0])

/* If we write too close to full freespace in decoder rate buffer, write() call
   sometimes get blocked which is undesirable so leave some unused freespace */
#define VIDEO_RESERVED_FREESPACE    (524288u)    /* For VIDEO, 512KB */
#define AUDIO_RESERVED_FREESPACE    (10240u)    /* For AUDIO, 10KB */

#define TEN_MINUTES_IN_PTS_UNITS    (10 * 60 * 90000)

#define MAX_DEVICE_ENTRIES  (4)

#define DECODER_DEMUX_INPUT_MAX_ONE_CHUNK_SIZE (385024) /* Bytest */
#define DECODER_DEMUX_INPUT_MAX_CHUNKS         (16)
#define DECODER_DEMUX_INPUT_BUFFER_ALLIGNMENT  (188) /* Bytest */

/* Rounds down the given 'num' to the next multiple of 'unit'.*/
#define ROUND_DOWN(num, unit)                 ((num) - ((num) % (unit)))

#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
#define IRIS_MPL_LIVE_INVALID_DEVICE_HANDLE           (-1)

#define IRIS_ADAPTATION_FIELD_FLAG_BIT                (0x30U)
#define IRIS_ADAPTATION_FIELD_PLUS_PAYLOAD            (0x30U)
#define IRIS_ADAPTATION_FIELD_NO_PAYLOAD              (0x20U)
#define IRIS_MAX_ADAPTATION_FIELD_LENGTH              (183U)

/* Length of TS packet header */
#define IRIS_TS_HEADER_LEN                            4

/* Offset of adaptation length field from start of TS packet */
#define IRIS_ADAPT_LEN_FIELD_OFFSET                   4

/* Length of field specifying adaptation field length */
#define IRIS_ADAPT_LEN_FIELD_LENGTH                   1

#define IRIS_MPEG_PACKET_SIZE                         188
#define IRIS_TS_SYNC_BYTE                             (0x47)

#define IRIS_IMPL_LIVE_DEVICE_LIVE_SHARING_TSFILTER_MEMORY_POOL_SIZE ((2 * 1024 * 1024) + 1024) /* 2MB */
#define IRIS_IMPL_LIVE_DEVICE_LIVE_SHARING_TSFILTER_SCD_BUFFER_SIZE (2096952) /* 2MB */
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */

typedef struct _DAI_TUNER_DEMUX_OUTPUT
{
    int      dmxout_cdip_handle;
    int      remux_cdip_handle;
    uint8_t  *p_device_buff;     /* Start location of device buffer */
    uint32_t device_buff_size;   /* Size of device buffer */
    uint8_t  *p_device_buff_end; /* End location of device buffer */
} DAI_TUNER_DEMUX_OUTPUT;

typedef struct _DAI_DECODER_DEMUX_INPUT
{
    int      dmxin_cdip_handle;
    uint8_t  *p_device_buff;
    uint32_t device_buff_size;
} DAI_DECODER_DEMUX_INPUT;

typedef struct _DAI_MPL_DEVICE_ENTRY {
    DAI_DEVICE_HANDLE      dai_device_handle;
    DAI_MPL_SESSION_HANDLE dai_session_handle;
    E_DAI_MPL_DEVICE_TYPE  dai_device_type;
    union
    {
        int                     cdip_handle;
        DAI_TUNER_DEMUX_OUTPUT  tuner_dmx_out;
        DAI_DECODER_DEMUX_INPUT decoder_dmx_in;
    }device;
} DAI_MPL_DEVICE_ENTRY;

/* MPL device config data grouped together for readability */
typedef struct _DAI_MPL_DEVICE_CONFIG
{
    /* Tuner Demux output params */
    uint32_t TunerDmxOutBufferSize;
    uint32_t TunerDmxOutWriteThresholdPercentage;

    /* Decoder Demux Input params */
    uint32_t DecoderDmxInBufferSize;
    uint32_t DecoderDmxInBufferMaxQueueSize;

    /* SWTSP: PCR clock user jitter in ms */
    uint32_t clock_user_jitter_in_ms;

    bool is_audio_decoder_clock_source;

    /* For SWTSP, Some platform supports descrambling in decoder connected ts channel.
     * So configure the descrambler in plyback ts chain for those platform.
     */
    bool is_descrambler_config_in_playback;

    /* SWTSP: whether configure the clock in PCR baseline or not */
    bool is_config_pcr_baseline;

    /* SWTSP: whether change the baseline dynamically or not */
    bool dyanmic_baseline_enabled;
} DAI_MPL_DEVICE_CONFIG;

#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
/* Live sharing remux related data gropu */
typedef struct _IRIS_IMPL_LIVE_SHARE_REMUX
{
    uint8_t                   iris_live_ts_left_pkt [IRIS_MPEG_PACKET_SIZE];
    uint8_t                   *p_scd_ts_buffer;
    int                       remux_device_fd;
    int                       selected_scd_pid;
    IRIS_IMPL_MEM_POOLHANDLE  pool_handle;
    IRIS_IMPL_CIRCULAR_BUFFER ts_scd_buffmgr;
    uint8_t                   iris_live_ts_left_byte;
}IRIS_IMPL_LIVE_SHARE_REMUX;
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static DAI_MPL_DEVICE_CONFIG f_config = { 0 };

static bool f_is_initialized = false;

static DAI_MPL_DEVICE_ENTRY f_devices_entries[MAX_DEVICE_ENTRIES];

#if defined(IRIS_LIVE_SWTSP)
static uint32_t f_chunk_ip_max_queue_size = 0;
static uint32_t f_chunk_ip_alignment = 0;
static uint32_t f_chunk_ip_max_buffer_size = 0;
#endif

#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
IRIS_IMPL_LIVE_SHARE_REMUX f_live_share_remux;
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */

extern int H2CAV_GetClockValue(DEVICE_NO decoder,ClockValue *clock_value);

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static DAI_MPL_DEVICE_ENTRY* DaiMpl_GetFreeDeviceEntry(void);

#if defined(IRIS_LIVE_SWTSP)
static DAI_SDK_MPL_STATUS DaiMpl_OpenConfigureTunerDmxOut(int tuner_dmxout_fd,
                                    uint8_t **p_demux_output_mmaped_buffer);
static DAI_SDK_MPL_STATUS DaiMpl_OpenConfigureDecoderDmxIn(int decoder_dmxin_fd,
                                    uint8_t **p_decoder_dmxin_mmaped_buffer);
#endif

static DAI_SDK_MPL_STATUS DaiMpl_VideoBufferStatus(_in_ int cdip_handle,
                                                   _out_ uint32_t *p_buffer_size,
                                                   _out_ uint32_t *p_actual_bytes_available);

static DAI_SDK_MPL_STATUS DaiMpl_AudioBufferStatus(_in_ int cdip_handle,
                                                   _out_ uint32_t *p_buffer_size,
                                                   _out_ uint32_t *p_actual_bytes_available);

static DAI_SDK_MPL_STATUS DaiMpl_ReadConfig(void);

#if defined(IRIS_LIVE_PTS_HIGH_INVALID_HANDLING)
void Iris_Mpl_Live_AdjustIncorrectPTS(_in_ DAI_MPL_SESSION_HANDLE session_handle,
                              _in_out_ IRIS_MPL_PTS_t *p_pts);
#endif

static unsigned long DaiMpl_Os_GetPageSize(void);

static MDM_DEVICE_TYPE DaiMpl_ConvertToMdmDevType(
                                    _in_ E_DAI_MPL_DEVICE_TYPE mpl_dev_type);

#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
static const char* Iris_Mpl_Live_DevTypeToStr(_in_ E_DAI_MPL_DEVICE_TYPE mpl_dev_type);
#endif

#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
static void Iris_Impl_Live_CheckAndCloseLiveSharingScdRemux(
                                        _in_ XCONNECTION xcon);

static IRIS_IMPL_STATUS Iris_Impl_Live_ReadTSChunk_ExtractLiveSCDTs (_in_ DAI_DEVICE_HANDLE device_handle,
                                                        _in_ uint8_t *p_buffer,
                                                        _in_ uint32_t bufsize,
                                                        _out_ uint32_t *p_actual_bytes_read);

static uint32_t Iris_Impl_Live_WriteSCDChunk (uint8_t *p_scd_ts_data, uint32_t no_of_bytes);

static int Iris_Impl_Live_ConvertTsToPES( uint8_t *p_ts_buffer,
                                                 uint32_t ts_available_bytes,
                                                 uint8_t *p_pes_dest_buffer,
                                                 uint32_t pes_dest_buffer_size,
                                                 uint32_t *p_pes_parsed_bytes);
#else
static IRIS_IMPL_STATUS Iris_Impl_Live_ReadTSChunk (_in_ DAI_DEVICE_HANDLE device_handle,
                                                    _in_ uint8_t *p_buffer,
                                                    _in_ uint32_t bufsize,
                                                    _out_ uint32_t *p_actual_bytes_read);
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*============================================================================*/
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_Init(void)
{
    DAI_SDK_MPL_STATUS ret_status = DAI_SDK_MPL_STATUS_FAILURE;
    SYSTEM_STATUS status;
    uint32_t idx;
    uint32_t clock_user_jitter_in_ms        = 0;
    bool  is_config_descrambler_in_pb_chain = FALSE;
    bool is_config_pcr_baseline             = FALSE;

    DAI_MPL_LOG_FN_ENTRY("IRIS_MPL_LIVE_DEVICE_Init");
    DAI_MPL_LOG_MIL(("f_is_initialized %d", f_is_initialized));

    if (false == f_is_initialized)
    {
        for (idx = 0u; idx < ARRAY_SIZE(f_devices_entries); idx++)
        {
            f_devices_entries[idx].dai_device_handle = DAI_DEVICE_HANDLE_INVALID;
        }

        status = DaiMpl_ReadConfig();
        if (DAI_SDK_MPL_STATUS_OK != status)
        {
            DAI_MPL_LOG_ERROR(("DaiMpl_ReadConfig failed. status:0x%X", status));
        }
        else
        {
            is_config_descrambler_in_pb_chain = f_config.is_descrambler_config_in_playback;

            is_config_pcr_baseline = f_config.is_config_pcr_baseline;
            clock_user_jitter_in_ms = f_config.clock_user_jitter_in_ms;

            Demux_DaiSdkSetDeviceConfigParams(clock_user_jitter_in_ms,
                                                is_config_descrambler_in_pb_chain,
                                                is_config_pcr_baseline );

            ret_status = DAI_SDK_MPL_STATUS_OK;
        }

#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
        memset(&f_live_share_remux, 0, sizeof(IRIS_IMPL_LIVE_SHARE_REMUX));
        if (IRIS_IMPL_STATUS_OK  != (status = IRIS_IMPL_UTIL_MEM_CreatePool(&f_live_share_remux.pool_handle,
                IRIS_IMPL_LIVE_DEVICE_LIVE_SHARING_TSFILTER_MEMORY_POOL_SIZE)))
        {
            IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_MEM_CreatePool %u", status));
            ret_status = DAI_SDK_MPL_STATUS_FAILURE;
        }
        else
        {
            ret_status = DAI_SDK_MPL_STATUS_OK;
        }
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */

        f_is_initialized = true;
    }
    else
    {
        DAI_MPL_LOG_WARN(("DAI_MPL_DEVICE Already initialized"));
    }

    DAI_MPL_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*============================================================================*/
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_Term(void)
{
    DAI_SDK_MPL_STATUS ret_status = DAI_SDK_MPL_STATUS_FAILURE;

    DAI_MPL_LOG_FN_ENTRY("IRIS_MPL_LIVE_DEVICE_Term");
    DAI_MPL_LOG_MIL(("f_is_initialized %d", f_is_initialized));

    if (true == f_is_initialized)
    {
#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
        if (IRIS_IMPL_STATUS_OK != (IRIS_IMPL_UTIL_MEM_DestroyPool(f_live_share_remux.pool_handle)))
        {
            IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_MEM_DestroyPool failed"));
        }
        else
        {
            ret_status = DAI_SDK_MPL_STATUS_OK;
        }

        f_live_share_remux.pool_handle = NULL;
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */
        {
            ret_status = DAI_SDK_MPL_STATUS_OK;
        }

        f_is_initialized = FALSE;
    }
    else
    {
        DAI_MPL_LOG_ERROR(("DAI_MPL_DEVICE not initialized"));
    }

    DAI_MPL_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*============================================================================*/
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_GetDeviceHandle(_in_ DAI_MPL_SESSION_HANDLE session_handle,
                                                  _in_ E_DAI_MPL_DEVICE_TYPE device_type,
                                                  _out_ DAI_DEVICE_HANDLE *p_device_handle,
                                                  _out_ DAI_MPL_DEVICE_PARAMS *p_device_params)
{
    DAI_SDK_MPL_STATUS ret_status = DAI_SDK_MPL_STATUS_FAILURE;
    int result;
    char device_path_name[NDS_MAX_DEV_LENGTH];
    DAI_MPL_DEVICE_ENTRY *p_entry;
    int vid_es_fd = -1;
#if defined(IRIS_LIVE_SWESP)
    int aud_es_fd = -1;
#endif
#if defined(IRIS_LIVE_SWTSP)
    int tuner_dmxout_fd = -1;
    int decoder_dmxin_fd = -1;
    int remux_fd = -1;
    uint8_t  *p_device_buff = NULL;
#endif
    XCONNECTION xconn = (XCONNECTION) session_handle;

    DAI_MPL_LOG_FN_ENTRY("IRIS_MPL_LIVE_DEVICE_GetDeviceHandle");
    DAI_MPL_LOG_MIL(("session_handle %p, device_type %s",
                    session_handle, Iris_Mpl_Live_DevTypeToStr(device_type)));

    switch (device_type)
    {
#if defined(IRIS_LIVE_SWESP)
        case E_DAI_MPL_DEVICE_TYPE_VIDEO_ESFILTER:
        {
            result = Demux_GetElementaryFilterFD(xconn, &aud_es_fd, &vid_es_fd);
            if (FEATURE_NOT_SUPPORTED == result)
            {
                DAI_MPL_LOG_WARN(("Demux_GetElementaryFilterFD not supported"));
                ret_status = DAI_SDK_MPL_STATUS_NOT_IMPLEMENTED;
            }
            else if (OK != result)
            {
                DAI_MPL_LOG_ERROR(("Demux_GetElementaryFilterFD failed"));
            }
            else
            {
                *p_device_handle = vid_es_fd;
                ret_status = DAI_SDK_MPL_STATUS_OK;
            }
            break;
        }

        case E_DAI_MPL_DEVICE_TYPE_AUDIO_ESFILTER:
        {
            result = Demux_GetElementaryFilterFD(xconn, &aud_es_fd, &vid_es_fd);
            if (FEATURE_NOT_SUPPORTED == result)
            {
                DAI_MPL_LOG_WARN(("Demux_GetElementaryFilterFD not supported"));
                ret_status = DAI_SDK_MPL_STATUS_NOT_IMPLEMENTED;
            }
            else if (OK != result)
            {
                DAI_MPL_LOG_ERROR(("Demux_GetElementaryFilterFD failed"));
            }
            else
            {
                *p_device_handle = aud_es_fd;
                ret_status = DAI_SDK_MPL_STATUS_OK;
            }
            break;
        }
#endif /* IRIS_LIVE_SWESP */

        case E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER:
        case E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER:
        {
            result = iMDM_DEVICE_ResolveNameByXcon((uint32_t) xconn,
                                                   DaiMpl_ConvertToMdmDevType(device_type),
                                                   device_path_name);
            if (0 != result)
            {
                DAI_MPL_LOG_ERROR(("iMDM_DEVICE_ResolveNameByXcon failed"));
            }
            else
            {
                result = iCDIP_GetFDFromDevName(device_path_name, &vid_es_fd);
                if (0 != result)
                {
                    DAI_MPL_LOG_ERROR(("iCDIP_GetFDFromDevName failed"));
                }
                else if (NULL == (p_entry = DaiMpl_GetFreeDeviceEntry()))
                {
                    DAI_MPL_LOG_ERROR(("DaiMpl_GetFreeDeviceEntry failed"));
                }
                else
                {
                    p_entry->device.cdip_handle = vid_es_fd;
                    p_entry->dai_device_type = device_type;
                    p_entry->dai_session_handle = session_handle;
                    p_entry->dai_device_handle = (DAI_DEVICE_HANDLE) p_entry;
                    *p_device_handle = p_entry->dai_device_handle;
                    ret_status = DAI_SDK_MPL_STATUS_OK;
                }
            }
            break;
        }

#if defined(IRIS_LIVE_SWTSP)
        case E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT:
        {
            if ( OK !=Demux_RoutePlaybackChain(xconn,
                                               &f_chunk_ip_max_queue_size,
                                               &f_chunk_ip_alignment,
                                               &f_chunk_ip_max_buffer_size))
            {
               DAI_MPL_LOG_ERROR(("Demux_RoutePlaybackChain:Failed"));
               ret_status = DAI_SDK_MPL_STATUS_FAILURE;
            }

            result = Demux_GetFDByDeviceType(DaiMpl_ConvertToMdmDevType(device_type),
                                            &tuner_dmxout_fd, &p_device_buff);
            if (OK != result)
            {
                DAI_MPL_LOG_ERROR(("TUNER_DEMUX_OUTPUT: Demux_GetFDByDeviceType Failed"));
            }
            else
            {
                result = Demux_GetFDByDeviceType(MDM_DEVICE_DEMUX_REMUX, &remux_fd, NULL);
                if (OK != result)
                {
                    DAI_MPL_LOG_ERROR(("TUNER_DEMUX_REMUX: Demux_GetFDByDeviceType Failed"));
                }
                else
                {
                    ret_status = DaiMpl_OpenConfigureTunerDmxOut(tuner_dmxout_fd,
                                                                &p_device_buff);
                    if (ret_status == DAI_SDK_MPL_STATUS_OK)
                    {
                        if (NULL == (p_entry = DaiMpl_GetFreeDeviceEntry()))
                        {
                            DAI_MPL_LOG_ERROR(("DaiMpl_GetDeviceEntry(INVALID) failed"));
                        }
                        else
                        {
                            p_entry->dai_device_type = device_type;
                            p_entry->dai_session_handle = session_handle;
                            p_entry->dai_device_handle = (DAI_DEVICE_HANDLE) p_entry;

                            p_entry->device.tuner_dmx_out.remux_cdip_handle = remux_fd;

                            p_entry->device.tuner_dmx_out.dmxout_cdip_handle = tuner_dmxout_fd;
                            p_entry->device.tuner_dmx_out.p_device_buff = p_device_buff;
                            p_entry->device.tuner_dmx_out.device_buff_size = f_config.TunerDmxOutBufferSize;
                            p_entry->device.tuner_dmx_out.p_device_buff_end = p_device_buff + f_config.TunerDmxOutBufferSize;

                            *p_device_handle = p_entry->dai_device_handle;
                            ret_status = DAI_SDK_MPL_STATUS_OK;
                        }
                    }
                }
            }
            break;
        }

        case E_DAI_MPL_DEVICE_TYPE_DECODER_DEMUX_INPUT:
        {
            result = Demux_GetFDByDeviceType(DaiMpl_ConvertToMdmDevType(device_type),
                                            &decoder_dmxin_fd, &p_device_buff);
            if ((OK != result) || (decoder_dmxin_fd == -1))
            {
                DAI_MPL_LOG_ERROR(("Demux_GetFDByDeviceType Failed"));
            }
            else
            {
                ret_status = DaiMpl_OpenConfigureDecoderDmxIn(decoder_dmxin_fd,
                                                              &p_device_buff);
                if (ret_status == DAI_SDK_MPL_STATUS_OK)
                {
                    if (NULL == (p_entry = DaiMpl_GetFreeDeviceEntry()))
                    {
                        DAI_MPL_LOG_ERROR(("DaiMpl_GetDeviceEntry(INVALID) failed"));
                    }
                    else
                    {
                        if( ( f_chunk_ip_max_queue_size >= DECODER_DEMUX_INPUT_MAX_CHUNKS) ||( f_chunk_ip_max_queue_size == 0 ) )
                        {
                            f_chunk_ip_max_queue_size = DECODER_DEMUX_INPUT_MAX_CHUNKS;
                        }

                        DAI_MPL_LOG_INFO((" Chunk info Max_Q{%u} Align{%u} buf size{%u}", f_chunk_ip_max_queue_size
                                                                                        ,f_chunk_ip_alignment
                                                                                        ,f_chunk_ip_max_buffer_size ));

                        p_entry->dai_device_type = device_type;
                        p_entry->dai_session_handle = session_handle;
                        p_entry->dai_device_handle = (DAI_DEVICE_HANDLE) p_entry;

                        p_entry->device.decoder_dmx_in.dmxin_cdip_handle = decoder_dmxin_fd;
                        p_entry->device.decoder_dmx_in.p_device_buff = p_device_buff;
                        p_entry->device.decoder_dmx_in.device_buff_size = f_config.DecoderDmxInBufferSize;

                        /* output param updation */
                        p_device_params->p_device_buff = p_device_buff;
                        p_device_params->device_buff_size = f_config.DecoderDmxInBufferSize;
                        p_device_params->device_buff_required_alignment = DECODER_DEMUX_INPUT_BUFFER_ALLIGNMENT;
                        p_device_params->max_chunks = f_chunk_ip_max_queue_size;
                        p_device_params->max_chunk_size = DECODER_DEMUX_INPUT_MAX_ONE_CHUNK_SIZE;

                        *p_device_handle = p_entry->dai_device_handle;
                        ret_status = DAI_SDK_MPL_STATUS_OK;
                    }
                }
            }
            break;
        }
#endif /* IRIS_LIVE_SWTSP */

        case E_DAI_MPL_DEVICE_TYPE_UNDEF:
        case E_DAI_MPL_DEVICE_TYPE_LAST:
        default:
        {
            DAI_MPL_LOG_ERROR(("INVALID/UNSUPPORTED device_type %s",
                                Iris_Mpl_Live_DevTypeToStr(device_type)));
            break;
        }
    }

    return ret_status;
}

/*============================================================================*/
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_StartDevice(_in_ DAI_MPL_SESSION_HANDLE session_handle,
                                              _in_ E_DAI_MPL_DEVICE_TYPE device_type,
                                              _in_ DAI_DEVICE_HANDLE device_handle,
                                              _in_ bool is_restarting_live_after_ad)
{
    DAI_SDK_MPL_STATUS      ret_status = DAI_SDK_MPL_STATUS_FAILURE;
    int                     res = -1;
    DEVICE_NO               x_demux_dev_no = 0u;
    PRODUCER_DEV_TYPE       x_prod_type = PDT_UNSPECIFIED;
    DEVICE_NO               x_prod_dev_no = 0u;
    CONSUMER_DEV_TYPE       x_cons_type = CDT_UNSPECIFIED;
    DEVICE_NO               x_cons_dev_no = 0u;
    HDI_STATUS              hdi_stat = OK;
    XCONNECTION             xconn = (XCONNECTION) session_handle;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t               push_threshold = 0;
#else
    XULONG                  push_threshold = 0;
#endif /* ENABLE_LP64_SUPPORT */
    uint32_t                TunerDmxOutWriteThresholdPercentage = 0;
    int                     requested_events = 0;

    DAI_MPL_LOG_FN_ENTRY("IRIS_MPL_LIVE_DEVICE_StartDevice");
    DAI_MPL_LOG_MIL(("session_handle %p, device_type %s, device_handle %p",
                    session_handle, Iris_Mpl_Live_DevTypeToStr(device_type),
                    device_handle));

    if (DAI_DEVICE_HANDLE_INVALID == device_handle)
    {
        DAI_MPL_LOG_FATAL(("Invalid Device Handle for XCON %u", xconn));
        ret_status = DAI_SDK_MPL_STATUS_INVALID_PARAM;
        GOTO_DAI_MPL_EXIT_LABEL;
    }

    switch (device_type)
    {
        case E_DAI_MPL_DEVICE_TYPE_VIDEO_ESFILTER:
        {
            res = Demux_StartStopVideoElementryFilter(xconn, TRUE);
            break;
        }

        case E_DAI_MPL_DEVICE_TYPE_AUDIO_ESFILTER:
        {
            res = Demux_StartStopAudioElementryFilter(xconn, TRUE);
            break;
        }

        case E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER:
        {
            DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;

            if ((TRUE == f_config.dyanmic_baseline_enabled) &&
               (FALSE == is_restarting_live_after_ad))
            {
                res = iCDIP_ioctl_wait (p_entry->device.cdip_handle, VIDEO_DECODER_START, NULL);
            }
            else
            {
                hdi_stat = COREResolveXconnectionXt(xconn, &x_demux_dev_no,
                                                &x_prod_type, &x_prod_dev_no,
                                                &x_cons_type, &x_cons_dev_no);
                if (OK != hdi_stat)
                {
                    DAI_MPL_LOG_FATAL(("session_handle %p: COREResolveXconnectionXt(xcon %u) FAILED",
                                       session_handle, xconn));
                }
                else
                {
                    /* dai-sdk will only call Start/Stop when the particular component
                     * is under dai-sdk control. And we ensure that CORE removes the
                     * component from dai-sdk control before directly controlling the
                     * decoders so calling HDI API from dai-sdk thread is safe */
                    res = HDIStartVideoXt(x_cons_dev_no);
                    if (OK != res)
                    {
                        DAI_MPL_LOG_ERROR(("HDIStartVideoXt failed %d", res));
                    }
                }
            }
            break;
        }

        case E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER:
        {
            DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;

            if ((TRUE == f_config.dyanmic_baseline_enabled) &&
               (FALSE == is_restarting_live_after_ad))
            {
                res = iCDIP_ioctl_wait (p_entry->device.cdip_handle, AUDIO_DECODER_START_EX, NULL);
            }
            else
            {
                hdi_stat = COREResolveXconnectionXt(xconn, &x_demux_dev_no,
                                                &x_prod_type, &x_prod_dev_no,
                                                &x_cons_type, &x_cons_dev_no);
                if (OK != hdi_stat)
                {
                    DAI_MPL_LOG_FATAL(("session_handle %p: COREResolveXconnectionXt(xcon %u) FAILED",
                                       session_handle, xconn));
                }
                else
                {
                    /* dai-sdk will only call Start/Stop when the particular component
                     * is under dai-sdk control. And we ensure that CORE removes the
                     * component from dai-sdk control before directly controlling the
                     * decoders so calling HDI API from dai-sdk thread is safe */
                    res = HDIStartAudioXt(x_cons_dev_no);
                    if (OK != res)
                    {
                        DAI_MPL_LOG_ERROR(("HDIStartAudioXt failed %d", res));
                    }
                }
            }
            break;
        }

#if defined(IRIS_LIVE_SWTSP)
        case E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT:
        {
            DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;

            res = iCDIP_ioctl_wait(p_entry->device.tuner_dmx_out.remux_cdip_handle,
                                DEMUX_START, NULL);

            TunerDmxOutWriteThresholdPercentage = f_config.TunerDmxOutWriteThresholdPercentage;

            /* set high threshold */
            push_threshold = (f_config.TunerDmxOutBufferSize * TunerDmxOutWriteThresholdPercentage) / 100;

            res = CDI_IOCTL_PTR (p_entry->device.tuner_dmx_out.dmxout_cdip_handle, DEMUX_SET_HIGH_THRESHOLD, &push_threshold);
            if (res != 0)
            {
                DAI_MPL_LOG_ERROR(("TUNER_DMXOUT: DEMUX_SET_HIGH_THRESHOLD failed"));
            }

            /* subscribe for demux output events */
            requested_events = DEMUX_EVENT_HIGH_THRESHOLD_CROSSED | DEMUX_EVENT_DATA_DISCARDED;

            res = CDI_IOCTL_INT (p_entry->device.tuner_dmx_out.dmxout_cdip_handle, DEMUX_SUBSCRIBE_EVENTS, requested_events);
            if (res != 0)
            {
                DAI_MPL_LOG_ERROR(("TUNER_DMXOUT: DEMUX_SUBSCRIBE_EVENTS failed"));
            }

            break;
        }

        case E_DAI_MPL_DEVICE_TYPE_DECODER_DEMUX_INPUT:
        {
            /* Nothing To Do. */
            res = 0;
            break;
        }
#endif /* IRIS_LIVE_SWTSP */

        case E_DAI_MPL_DEVICE_TYPE_UNDEF:
        case E_DAI_MPL_DEVICE_TYPE_LAST:
        default:
        {
            DAI_MPL_LOG_ERROR(("INVALID device_type %s",
                                Iris_Mpl_Live_DevTypeToStr(device_type)));
            ret_status = DAI_SDK_MPL_STATUS_INVALID_PARAM;
            break;
        }
    }

    if (0 != res)
    {
        DAI_MPL_LOG_ERROR(("Start failed for device_handle %ld of device_type %s, Err %d",
                           device_handle, Iris_Mpl_Live_DevTypeToStr(device_type), res));
    }
    else
    {
        ret_status = DAI_SDK_MPL_STATUS_OK;
    }

DAI_MPL_EXIT_POINT:
    return ret_status;
}

/*============================================================================*/
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_StopDevice(_in_ DAI_MPL_SESSION_HANDLE session_handle,
                                             _in_ E_DAI_MPL_DEVICE_TYPE device_type,
                                             _in_ DAI_DEVICE_HANDLE device_handle,
                                             _in_ bool flush_buffer)
{
    DAI_SDK_MPL_STATUS      ret_status = DAI_SDK_MPL_STATUS_FAILURE;
    int                     res = -1;
    DEVICE_NO               x_demux_dev_no = 0u;
    PRODUCER_DEV_TYPE       x_prod_type = PDT_UNSPECIFIED;
    DEVICE_NO               x_prod_dev_no = 0u;
    CONSUMER_DEV_TYPE       x_cons_type = CDT_UNSPECIFIED;
    DEVICE_NO               x_cons_dev_no = 0u;
    XCONNECTION             xconn = (XCONNECTION) session_handle;

    DAI_MPL_LOG_FN_ENTRY("IRIS_MPL_LIVE_DEVICE_StopDevice");
    DAI_MPL_LOG_MIL(("session_handle %p, device_type %s, device_handle %p, flush %d",
                    session_handle, Iris_Mpl_Live_DevTypeToStr(device_type),
                    device_handle, flush_buffer));

    if (DAI_DEVICE_HANDLE_INVALID == device_handle)
    {
        DAI_MPL_LOG_FATAL(("Invalid Device Handle for XCON %u", xconn));
        ret_status = DAI_SDK_MPL_STATUS_INVALID_PARAM;
        GOTO_DAI_MPL_EXIT_LABEL;
    }

    switch (device_type)
    {
        case E_DAI_MPL_DEVICE_TYPE_VIDEO_ESFILTER:
        {
            res = Demux_StartStopVideoElementryFilter(xconn, FALSE);
            break;
        }

        case E_DAI_MPL_DEVICE_TYPE_AUDIO_ESFILTER:
        {
            res = Demux_StartStopAudioElementryFilter(xconn, FALSE);
            break;
        }

        case E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER:
        {
            DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;

            if (TRUE == flush_buffer)
            {
                if (OK != COREResolveXconnectionXt(xconn, &x_demux_dev_no,
                                                   &x_prod_type, &x_prod_dev_no,
                                                   &x_cons_type, &x_cons_dev_no))
                {
                    DAI_MPL_LOG_FATAL(("session_handle %p: COREResolveXconnectionXt(xcon %u) FAILED",
                                       session_handle, xconn));
                }
                else
                {
                    /* dai-sdk will only call Start/Stop when the particular component
                     * is under dai-sdk control. And we ensure that CORE removes the
                     * component from dai-sdk control before directly controlling the
                     * decoders so calling HDI API from dai-sdk thread is safe */
                    res = HDIStopVideoXt(x_cons_dev_no, FZ_FRAME);
                }
            }
            else
            {
                res = iCDIP_ioctl_wait (p_entry->device.cdip_handle, VIDEO_DECODER_STOP, NULL);
            }

            break;
        }

        case E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER:
        {
            DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;

            if (TRUE == flush_buffer)
            {
                if (OK != COREResolveXconnectionXt(xconn, &x_demux_dev_no,
                                                   &x_prod_type, &x_prod_dev_no,
                                                   &x_cons_type, &x_cons_dev_no))
                {
                    DAI_MPL_LOG_FATAL(("session_handle %p: COREResolveXconnectionXt(xcon %u) FAILED",
                                       session_handle, xconn));
                }
                else
                {
                    /* dai-sdk will only call Start/Stop when the particular component
                     * is under dai-sdk control. And we ensure that CORE removes the
                     * component from dai-sdk control before directly controlling the
                     * decoders so calling HDI API from dai-sdk thread is safe */
                    res = HDIStopAudioXt(x_cons_dev_no);
                }
            }
            else
            {
                res = iCDIP_ioctl_wait (p_entry->device.cdip_handle, AUDIO_DECODER_STOP, NULL);
            }

            break;
        }

#if defined(IRIS_LIVE_SWTSP)
        case E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT:
        {
            DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;
            DemuxBufferChunk chunk_info = {0};
            size_t           bytes_to_release = 0;

            res = CDI_IOCTL_PTR(p_entry->device.tuner_dmx_out.dmxout_cdip_handle, DEMUX_OUTPUT_NEXT_CHUNK, &chunk_info);
            if (res != 0)
            {
                DAI_MPL_LOG_ERROR(("DEMUX_OUTPUT_NEXT_CHUNK failed"));
            }
            else
            {
                bytes_to_release = chunk_info.length + chunk_info.lengthAux;
                res = CDI_IOCTL_PTR(p_entry->device.tuner_dmx_out.dmxout_cdip_handle, DEMUX_OUTPUT_RELEASE_CHUNK, &bytes_to_release);
                if (res != 0)
                {
                    DAI_MPL_LOG_ERROR(("DEMUX_OUTPUT_RELEASE_CHUNK failed"));
                }
            }

            res = iCDIP_ioctl_wait (p_entry->device.tuner_dmx_out.remux_cdip_handle,
                                    DEMUX_STOP, 0);
            break;
        }

        case E_DAI_MPL_DEVICE_TYPE_DECODER_DEMUX_INPUT:
        {
            if (TRUE == flush_buffer)
            {
                DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;

                res = CDI_IOCTL_PTR (p_entry->device.decoder_dmx_in.dmxin_cdip_handle,
                                     DEMUX_CHUNKINPUT_FLUSH_QUEUE, NULL);
                if (res != 0)
                {
                    DAI_MPL_LOG_ERROR(("ioctl(DEMUX_CHUNKINPUT_FLUSH_QUEUE) failed %d", res));
                }
            }
            else
            {
                res = 0;
            }
            break;
        }
#endif /* IRIS_LIVE_SWTSP */

        case E_DAI_MPL_DEVICE_TYPE_UNDEF:
        case E_DAI_MPL_DEVICE_TYPE_LAST:
        default:
        {
            DAI_MPL_LOG_ERROR(("INVALID device_type %s",
                                Iris_Mpl_Live_DevTypeToStr(device_type)));
            ret_status = DAI_SDK_MPL_STATUS_INVALID_PARAM;
            break;
        }
    }

    if (0 != res)
    {
        DAI_MPL_LOG_ERROR(("Stop/flush failed for device_handle %ld of device_type %s",
                           device_handle, Iris_Mpl_Live_DevTypeToStr(device_type)));
    }
    else
    {
        ret_status = DAI_SDK_MPL_STATUS_OK;
    }

DAI_MPL_EXIT_POINT:
    return ret_status;
}

/*============================================================================*/
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_ReadChunk(_in_ DAI_DEVICE_HANDLE device_handle,
                                          _in_ uint8_t *p_buffer,
                                          _in_ uint32_t bufsize,
                                          _out_ uint32_t *p_actual_bytes_read)
{
    DAI_SDK_MPL_STATUS status = DAI_SDK_MPL_STATUS_OK;
    uint32_t available_bytes;
    uint32_t bytes_to_read;
    ssize_t bytes_read;
    int device_fd = (int) device_handle;
    uint32_t ret_stat = 0;

    DAI_MPL_LOG_FN_ENTRY("IRIS_MPL_LIVE_DEVICE_ReadChunk");

    /* Avoiding pes_filter_handle validation for each call
     * Believing on client will pass valid pes_filter_handle
     */
    ret_stat = CDI_IOCTL_PTR(device_fd, DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE, &available_bytes);

    if (0 != ret_stat)
    {
        DAI_MPL_LOG_ERROR(("ioctl(DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE) failed for fd %d stat:%d", device_fd, ret_stat));
        status = DAI_SDK_MPL_STATUS_FAILURE;
    }
    else
    {
        if (available_bytes > bufsize)
        {
            bytes_to_read = bufsize;
        }
        else
        {
            bytes_to_read = available_bytes;
        }

        bytes_read = CDI_READ(device_fd, p_buffer, bytes_to_read);

        if (-1 == bytes_read)
        {
            DAI_MPL_LOG_ERROR(("read() failed"));
            status = DAI_SDK_MPL_STATUS_FAILURE;
        }
        else
        {
            *p_actual_bytes_read = (uint32_t) bytes_read;
        }

        DAI_MPL_LOG_INFO(("device_handle:%u bufsize:%u available_bytes:%u actual_bytes_read:%u",
                          device_handle, bufsize, available_bytes, *p_actual_bytes_read));
    }

    DAI_MPL_LOG_FN_EXIT(status);
    return status;
}

/*============================================================================*/
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_ReadTSChunk(_in_ DAI_DEVICE_HANDLE device_handle,
                                            _in_ uint8_t *p_buffer,
                                            _in_ uint32_t bufsize,
                                            _out_ uint32_t *p_actual_bytes_read)
{
   /* CAUTION - Performance critical code. Variables are initialized only when necessary.
     * Ensure any new variables are not used before assignment.
     */
    DAI_SDK_MPL_STATUS status = DAI_SDK_MPL_STATUS_FAILURE;

#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
    status = Iris_Impl_Live_ReadTSChunk_ExtractLiveSCDTs(
                                        device_handle,
                                        p_buffer,
                                        bufsize,
                                        p_actual_bytes_read);
#else
    status = Iris_Impl_Live_ReadTSChunk(
                                        device_handle,
                                        p_buffer,
                                        bufsize,
                                        p_actual_bytes_read);
#endif

    return status;
}

/*============================================================================*/
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(_in_ DAI_MPL_SESSION_HANDLE session_handle,
                                                      _in_ E_DAI_MPL_DEVICE_TYPE device_type,
                                                      _in_ DAI_DEVICE_HANDLE device_handle)
{
    DAI_SDK_MPL_STATUS ret_status = DAI_SDK_MPL_STATUS_FAILURE;
    XCONNECTION xconn = (XCONNECTION) session_handle;

    DAI_MPL_DECLARE_FUNCTION("IRIS_MPl_LIVE_DEVICE_ReleaseDeviceHandle");
    DAI_MPL_LOG_MIL(("session_handle %p, device_type %s",
                    session_handle, Iris_Mpl_Live_DevTypeToStr(device_type)));

    UNUSED_PARAM(xconn);

    switch (device_type)
    {
        case E_DAI_MPL_DEVICE_TYPE_VIDEO_ESFILTER:
        case E_DAI_MPL_DEVICE_TYPE_AUDIO_ESFILTER:
        {
            /* Currently nothing to do. Devices will be closed as part of XCONNECTION free */
            ret_status = DAI_SDK_MPL_STATUS_OK;
            break;
        }

        case E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER:
        case E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER:
        {
            DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;
            p_entry->dai_device_handle = DAI_DEVICE_HANDLE_INVALID;
            ret_status = DAI_SDK_MPL_STATUS_OK;
            break;
        }

#if defined(IRIS_LIVE_SWTSP)
        case E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT:
        {
            int res = -1;
            DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;

            res = CDI_MUNMAP (p_entry->device.tuner_dmx_out.p_device_buff,
                            p_entry->device.tuner_dmx_out.device_buff_size);
            if (res != 0)
            {
                DAI_MPL_LOG_ERROR(("DEMUX_OUTPUT: munmap failed"));
            }
            else
            {
                p_entry->device.tuner_dmx_out.p_device_buff = NULL;
                p_entry->dai_device_handle = DAI_DEVICE_HANDLE_INVALID;
                ret_status = DAI_SDK_MPL_STATUS_OK;
            }

#ifndef DAI_SDK_MPL_PVR_SUPPORT
            if (Demux_RemuxRemoveConfiguredTpid() != OK)
            {
                DAI_MPL_LOG_ERROR(("DEMUX_OUTPUT: Demux_RemuxRemoveConfiguredTpid failed"));
                ret_status = DAI_SDK_MPL_STATUS_FAILURE;
            }
#endif /* !DAI_SDK_MPL_PVR_SUPPORT */
            break;
        }

        case E_DAI_MPL_DEVICE_TYPE_DECODER_DEMUX_INPUT:
        {
            int res = -1;
            DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;

            res = CDI_MUNMAP(p_entry->device.decoder_dmx_in.p_device_buff,
                            p_entry->device.decoder_dmx_in.device_buff_size);
            if (res != 0)
            {
                DAI_MPL_LOG_ERROR(("DEMUX_INPUT: munmap failed"));
            }
            else
            {
                p_entry->device.decoder_dmx_in.p_device_buff = NULL;
                p_entry->dai_device_handle = DAI_DEVICE_HANDLE_INVALID;
                ret_status = DAI_SDK_MPL_STATUS_OK;
            }

#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
            /* In SCD collection from live remux configuration, both SCD and
             * live xcon uses same physical remux device. But uses different
             * remux device proxy fd using CDI_PROXY layer. So need to close
             * the SCD proxy fd, before before live remux device closed.
             */
            Iris_Impl_Live_CheckAndCloseLiveSharingScdRemux (xconn);
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */

            Demux_UnRoutePlaybackChain (xconn);
            f_chunk_ip_max_queue_size = 0;
            f_chunk_ip_alignment = 0;
            f_chunk_ip_max_buffer_size = 0;
            break;
        }
#endif /* IRIS_LIVE_SWTSP */

        case E_DAI_MPL_DEVICE_TYPE_UNDEF:
        case E_DAI_MPL_DEVICE_TYPE_LAST:
        default:
        {
            DAI_MPL_LOG_ERROR(("INVALID device_type %s",
                                Iris_Mpl_Live_DevTypeToStr(device_type)));
            break;
        }
    }

    return ret_status;
}

/*============================================================================*/
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_GetCurrentBufferStatus(_in_ DAI_DEVICE_HANDLE device_handle,
                                             _out_ uint32_t *p_buffer_size,
                                             _out_ uint32_t *p_available_bytes )
{
    DAI_SDK_MPL_STATUS ret_status;
    DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;

    DAI_MPL_DECLARE_FUNCTION("IRIS_MPL_LIVE_DEVICE_GetCurrentBufferStatus");

    switch (p_entry->dai_device_type)
    {
        case E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER:
        {
            ret_status = DaiMpl_VideoBufferStatus(p_entry->device.cdip_handle, p_buffer_size,
                                                  p_available_bytes);
            break;
        }

        case E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER:
        {
            ret_status = DaiMpl_AudioBufferStatus(p_entry->device.cdip_handle, p_buffer_size,
                                                  p_available_bytes);
            break;
        }

        case E_DAI_MPL_DEVICE_TYPE_VIDEO_ESFILTER:
        case E_DAI_MPL_DEVICE_TYPE_AUDIO_ESFILTER:
        case E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT:
        case E_DAI_MPL_DEVICE_TYPE_DECODER_DEMUX_INPUT:
        case E_DAI_MPL_DEVICE_TYPE_UNDEF:
        case E_DAI_MPL_DEVICE_TYPE_LAST:
        default:
        {
            DAI_MPL_LOG_ERROR(("INVALID device_type %s",
                                Iris_Mpl_Live_DevTypeToStr(p_entry->dai_device_type)));
            ret_status = DAI_SDK_MPL_STATUS_FAILURE;
            break;
        }
    }

    return ret_status;
}

/*============================================================================*/
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_InjectChunk(_in_ DAI_DEVICE_HANDLE device_handle,
                                              _in_ uint8_t *p_buffer,
                                              _in_ uint32_t bufsize,
                                              _in_ uint32_t chunk_id)
{
    DAI_SDK_MPL_STATUS     status   = DAI_SDK_MPL_STATUS_FAILURE;
    DAI_MPL_DEVICE_ENTRY   *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;
    int                    res = -1;
    DemuxChunkListReadyEx  chunks_ex; /* from cdi issue 8 */
    DemuxChunkDescriptorEx chunk_ex;  /* from cdi issue 8 */
    uint8_t                *p_start_address = NULL;
    uint8_t                *p_end_address   = NULL;
    size_t                 size = 0;

    DAI_MPL_DECLARE_FUNCTION ("IRIS_MPL_LIVE_DEVICE_InjectChunk");

    DAI_MPL_XERR_GO((bufsize % DECODER_DEMUX_INPUT_BUFFER_ALLIGNMENT) == 0);

    p_start_address = (uint8_t *) ROUND_DOWN ((uintptr_t)p_buffer, (uint32_t)DaiMpl_Os_GetPageSize());
    p_end_address   = p_buffer + bufsize;
    size            = p_end_address - p_start_address;

    DAI_MPL_LOG_VERBOSE(("chunk_id %u: p_buffer %p, bufsize %u, p_start %p, p_end %p",
                        chunk_id, p_buffer, bufsize, p_start_address, p_end_address));

    if (msync (p_start_address, (size_t)size, MS_SYNC) != 0)
    {
        DAI_MPL_LOG_ERROR(("MSYNC Failed. Address %u, Size %u", p_start_address, size));
    }

    chunk_ex.ptr = p_buffer;
    chunk_ex.length = bufsize;
    chunk_ex.chunkID = chunk_id;
    chunk_ex.command = DEMUX_CHUNKINPUT_CMD_DATA;

    /* set the chunks struct for CHUNK_LIST_READY_EX */
    chunks_ex.numChunks = 1;
    /* As chunklist contains only one chunk , we will assign to the chunkList the same value.*/
    chunks_ex.chunkListID = chunk_id;
    chunks_ex.chunks = &chunk_ex;

    res = CDI_IOCTL_PTR(p_entry->device.decoder_dmx_in.dmxin_cdip_handle,
                        DEMUX_CHUNKINPUT_CHUNK_LIST_READY_EX, &chunks_ex);
    if (res != 0)
    {
        DAI_MPL_LOG_ERROR(("Can not release chunk in demux output buffer"));
        GOTO_DAI_MPL_EXIT_LABEL;
    }

    status = DAI_SDK_MPL_STATUS_OK;

DAI_MPL_EXIT_POINT:
    return status;
}

/*============================================================================*/
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_GetLastConsumedChunk(_in_ DAI_DEVICE_HANDLE device_handle,
                                                       _out_ uint32_t *p_chunk_id)
{
    DAI_SDK_MPL_STATUS status = DAI_SDK_MPL_STATUS_FAILURE;
    int res = -1;
    DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;

    DAI_MPL_DECLARE_FUNCTION ("IRIS_MPl_LIVE_DEVICE_GetLastConsumedChunk");

    res = CDI_IOCTL_PTR(p_entry->device.decoder_dmx_in.dmxin_cdip_handle,
                        DEMUX_CHUNKINPUT_GET_STATUS, p_chunk_id);
    if (res != 0)
    {
        DAI_MPL_LOG_ERROR(("Can not release chunk in demux output buffer"));
        GOTO_DAI_MPL_EXIT_LABEL;
    }

    status = DAI_SDK_MPL_STATUS_OK;

DAI_MPL_EXIT_POINT:
    return status;
}

/*============================================================================*/
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_GetDeviceConfigParams (_out_ E_DAI_MPL_INJECTION_MODE *p_inj_mode,
                                                         _out_ bool *p_is_pcr_baseline,
                                                         _out_ bool *p_is_audio_decoder_base_line,
                                                         _out_ bool *p_dynamic_baseline_enabled)
{
    DAI_SDK_MPL_STATUS ret_status = DAI_SDK_MPL_STATUS_OK;

    if (NULL != p_inj_mode)
    {
#ifdef FEATURE_DAI_SDK_SWTSP
        *p_inj_mode = E_DAI_MPL_INJECTION_MODE_SWTSP;
#else
        /* For now, we assume SWESP support by default. */
        *p_inj_mode = E_DAI_MPL_INJECTION_MODE_SWESP;
#endif
    }

    if( f_config.is_config_pcr_baseline == TRUE )
    {
        if (NULL != p_is_pcr_baseline)
        {
            *p_is_pcr_baseline = TRUE;

            if (NULL != p_dynamic_baseline_enabled)
            {
                *p_dynamic_baseline_enabled = f_config.dyanmic_baseline_enabled;
            }

            if( NULL != p_is_audio_decoder_base_line)
            {
                *p_is_audio_decoder_base_line = FALSE;
            }
        }
    }
    else
    {
        if (NULL != p_is_pcr_baseline)
        {
            *p_is_pcr_baseline = FALSE;
        }
        if (NULL != p_dynamic_baseline_enabled)
        {
            *p_dynamic_baseline_enabled = f_config.dyanmic_baseline_enabled;
        }
        if( NULL != p_is_audio_decoder_base_line)
        {
            *p_is_audio_decoder_base_line = f_config.is_audio_decoder_clock_source;
        }
    }

    DAI_MPL_LOG_MIL(("p_is_pcr_baseline %d, p_is_audio_decoder_base_line %d, "
                    "p_dynamic_baseline_enabled %d",
                    *p_is_pcr_baseline, *p_is_audio_decoder_base_line,
                    *p_dynamic_baseline_enabled));

    return ret_status;
}

/*============================================================================*/
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_GetSTCClock (_in_ DAI_MPL_SESSION_HANDLE session_handle, _out_ DAI_MPL_PTS_t *p_mpl_stc)
/*!<
  \Description: Get current STC clock .
  \Parameters:
  \- session_handle : session handle
    \Returns: return current stc or if any failure return error code
  \*--------------------------------------------------------------------------*/
{
    DAI_SDK_MPL_STATUS      status = DAI_SDK_MPL_STATUS_FAILURE;
    ClockValue              clock_value = { 0 };
    DEVICE_NO               x_demux_dev_no = 0u;
    PRODUCER_DEV_TYPE       x_prod_type = PDT_UNSPECIFIED;
    DEVICE_NO               x_prod_dev_no = 0u;
    CONSUMER_DEV_TYPE       x_cons_type = CDT_UNSPECIFIED;
    DEVICE_NO               x_cons_dev_no = 0u;
    XCONNECTION             xconn = (XCONNECTION) session_handle;

    DAI_MPL_DECLARE_FUNCTION ("IRIS_MPL_LIVE_DEVICE_GetSTCClock");

    if (OK != COREResolveXconnectionXt(xconn, &x_demux_dev_no,
                                       &x_prod_type, &x_prod_dev_no,
                                       &x_cons_type, &x_cons_dev_no))
    {
        DAI_MPL_LOG_FATAL(("session_handle %p: COREResolveXconnectionXt(xcon %u) FAILED",
                           session_handle, xconn));
    }
    else
    {
       if ( H2CAV_GetClockValue(x_cons_dev_no, &clock_value ) == 0 )
       {
           p_mpl_stc->high = clock_value.high;
           p_mpl_stc->low = clock_value.low;
           status = DAI_SDK_MPL_STATUS_OK;
       }
       else
       {
          DAI_MPL_LOG_ERROR(("STC Failed"));
       }
    }

   return status;
}

/*============================================================================*/
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_AddRemoveComponent (_in_ DAI_DEVICE_HANDLE device_handle,
                                                      _in_ E_DAI_MPL_DEVICE_TYPE device_type,
                                                      _in_ bool is_add,
                                                      _in_ E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE comp_type,
                                                      _in_ uint32_t tpid)
{
    int                  res = -1;
    DAI_SDK_MPL_STATUS   status = DAI_SDK_MPL_STATUS_OK;
    DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;
    HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE shim_pid_type;
    DEVICE_NO               x_demux_dev_no = 0u;
    PRODUCER_DEV_TYPE       x_prod_type = PDT_UNSPECIFIED;
    DEVICE_NO               x_prod_dev_no = 0u;
    CONSUMER_DEV_TYPE       x_cons_type = CDT_UNSPECIFIED;
    DEVICE_NO               x_cons_dev_no = 0u;
    HDI_STATUS              hdi_stat = OK;

    DAI_MPL_DECLARE_FUNCTION ("IRIS_MPL_LIVE_DEVICE_AddRemoveComponent");
    DAI_MPL_LOG_MIL(("device_handle %p, device_type %s, is_add %u, tpid %u",
                    device_handle, Iris_Mpl_Live_DevTypeToStr(device_type),
                    is_add, tpid));

    switch (comp_type)
    {
        case E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO:
        case E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_AUDIO:
        {
            if (TRUE == is_add)
            {
                res = iCDIP_ioctl_wait(p_entry->device.tuner_dmx_out.remux_cdip_handle,
                                    DEMUX_REMUX_ADD_TPID, &tpid);
                if (res != 0)
                {
                    DAI_MPL_LOG_ERROR(("ioctl(DEMUX_REMUX_ADD_TPID) failed %d", res));
                    status = DAI_SDK_MPL_STATUS_FAILURE;
                }
            }
            else
            {
                res = iCDIP_ioctl_wait(p_entry->device.tuner_dmx_out.remux_cdip_handle,
                                    DEMUX_REMUX_REMOVE_TPID, &tpid);
                if (res != 0)
                {
                    DAI_MPL_LOG_ERROR(("ioctl(DEMUX_REMUX_REMOVE_TPID) failed %d", res));
                    status = DAI_SDK_MPL_STATUS_FAILURE;
                }
            }
        }
        break;

        case E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_EMM:
        case E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_AUDIO_ECM:
        case E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO_ECM:
        {
#ifdef IRIS_LIVE_SWTSP
            hdi_stat = COREResolveXconnectionXt(
                                               (XCONNECTION)p_entry->dai_session_handle, &x_demux_dev_no,
                                               &x_prod_type, &x_prod_dev_no,
                                               &x_cons_type, &x_cons_dev_no);

            if (OK != hdi_stat)
            {
                DAI_MPL_LOG_ERROR(("COREResolveXconnectionXt(xcon %u) FAILED",
                                   p_entry->dai_session_handle));
                status = DAI_SDK_MPL_STATUS_FAILURE;
            }
            else
            {
                if (E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_EMM == comp_type)
                {
                    shim_pid_type = HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_EMM;
                }
                else if (E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_AUDIO_ECM == comp_type)
                {
                    shim_pid_type = HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_AUDIO_ECM;
                }
                else if (E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO_ECM == comp_type)
                {
                    shim_pid_type = HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_VIDEO_ECM;
                }

                status = HDISHIM_DEMUX_SwtspConfigureTpidToRemuxDevice (x_demux_dev_no,
                                                                        tpid,
                                                                        shim_pid_type);
                if (OK != status)
                {
                    DAI_MPL_LOG_ERROR(("HDISHIM_DEMUX_SwtspConfigureTpidToRemuxDevice FAILED"));
                    status = DAI_SDK_MPL_STATUS_FAILURE;
                }
            }
#endif /* IRIS_LIVE_SWTSP */
        }
        break;

        default:
            DAI_MPL_LOG_ERROR(("Invalid Pid type %d", comp_type));
            break;
    }

    return status;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_DEVICE_GetVideoDecoderHandle(_in_ DAI_MPL_SESSION_HANDLE session_handle,
                                                    _out_ DAI_DEVICE_HANDLE* p_video_decoder_fd)
{
    IRIS_IMPL_STATUS iris_ret_stat = IRIS_IMPL_STATUS_FAILED;
    int result;
    char device_path_name[NDS_MAX_DEV_LENGTH];
    int vid_decoder_fd = -1;

    XCONNECTION xconn = (XCONNECTION) session_handle;

    DAI_MPL_LOG_FN_ENTRY("IRIS_MPL_LIVE_DEVICE_GetVideoDecoderHandle");
    DAI_MPL_LOG_MIL(("session_handle %p", session_handle));

    *p_video_decoder_fd = vid_decoder_fd;

    result = iMDM_DEVICE_ResolveNameByXcon((uint32_t) xconn,
                                           DaiMpl_ConvertToMdmDevType(E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER),
                                           device_path_name);
    if (0 != result)
    {
        DAI_MPL_LOG_ERROR(("iMDM_DEVICE_ResolveNameByXcon failed"));
    }
    else
    {
        result = iCDIP_GetFDFromDevName(device_path_name, &vid_decoder_fd);
        if (0 != result)
        {
            DAI_MPL_LOG_ERROR(("iCDIP_GetFDFromDevName failed"));
        }
        else
        {
            *p_video_decoder_fd = vid_decoder_fd;
            iris_ret_stat = IRIS_IMPL_STATUS_OK;
        }
    }

    DAI_MPL_LOG_FN_EXIT(iris_ret_stat);
    return iris_ret_stat;
}

#if defined(IRIS_LIVE_PTS_HIGH_INVALID_HANDLING)
/*----------------------------------------------------------------------------*/
void Iris_Mpl_Live_AdjustIncorrectPTS(_in_ DAI_MPL_SESSION_HANDLE session_handle,
                              _in_out_ IRIS_MPL_PTS_t *p_pts)
{
    DAI_MPL_PTS_t   mpl_stc = {0};

    /* One driver issue in DMT4 platform is that most significant bit in PTS
     * high is always set. So we only take least significant bit in PTS high.
     * NOTE: This issue means we cannot differentiate real INVALID_PTS from
     * drivers signaled by most significant bit in PTS high being set.
     * For this usecase, we depend on FRAME PRESENTED check in iris-mpl-live.c
     * IRIS_MPL_LIVE_GetDisplayPTS(). */
    p_pts->high = (p_pts->high & IRIS_IMPL_UTIL_PTS_HIGH_FIELD_MASK);

    /* Another driver issue in DMT4 platform is that least significant bit in
     * PTS high is sometimes incorrectly set when it is not actually set in
     * stream. To workaround this issue, we query the STC from driver (which is
     * correctly given) and adjust PTS depending on STC using below logic.
     * LOGIC: If PTS and STC are not near by 10 minutes (10 minutes is selected
     * as chances of PTS and STC drifting by that much is very low), then we
     * inverse high bit of PTS and check. If adjusted PTS is near to STC, then
     * we return adjusted PTS else we return the PTS from drivers.
     * NOTE: We do not use STC directly as STC may continue to increment in
     * cases where display in frozen (PTS will be stuck in that case). */
    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_GetSTCClock(session_handle,
                                                          &mpl_stc))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetSTCClock() FAILED !!"));
    }
    else
    {
        IRIS_IMPL_PTS_t driver_pts_64 = IRIS_IMPL_UTIL_PTS_FROM_U32(p_pts->high, p_pts->low);
        IRIS_IMPL_PTS_t driver_stc_64 = IRIS_IMPL_UTIL_PTS_FROM_U32(mpl_stc.high, mpl_stc.low);
        IRIS_IMPL_PTS_t max_accepted_stc_pts_diff =
                                IRIS_IMPL_UTIL_PTS_FROM_U32(0, TEN_MINUTES_IN_PTS_UNITS);

        if (!IRIS_IMPL_UTIL_PTS_IsPtsNear(driver_pts_64, driver_stc_64,
                                max_accepted_stc_pts_diff))
        {
            IRIS_MPL_PTS_t adjusted_pts;
            IRIS_IMPL_PTS_t adjusted_pts_64;
            adjusted_pts.low = p_pts->low;
            adjusted_pts.high = (p_pts->high) ? 0 : 1;  /* inverse high bit */
            adjusted_pts_64 = IRIS_IMPL_UTIL_PTS_FROM_U32(adjusted_pts.high, adjusted_pts.low);

            if (IRIS_IMPL_UTIL_PTS_IsPtsNear(adjusted_pts_64, driver_stc_64,
                                    max_accepted_stc_pts_diff))
            {
                IRIS_LOG_MIL(("DRIVER ISSUE HANDLING: DriverPTS %llu (%llu ms), "
                            "DriverSTC %llu (%llu ms), AdjustedPTS %llu (%llu ms)",
                            driver_pts_64, driver_pts_64 / IRIS_IMPL_UTIL_PTS_TICKS_PER_MS,
                            driver_stc_64, driver_stc_64 / IRIS_IMPL_UTIL_PTS_TICKS_PER_MS,
                            adjusted_pts_64, adjusted_pts_64 / IRIS_IMPL_UTIL_PTS_TICKS_PER_MS));
                p_pts->high = adjusted_pts.high;
            }
        }
    }
}
#endif

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_DEVICE_GetVideoDecoderPts(
                                    _in_ DAI_MPL_SESSION_HANDLE session_handle,
                                    _in_ DAI_DEVICE_HANDLE video_decoder_fd,
                                    _out_ IRIS_MPL_PTS_t *p_pts)
{
    IRIS_IMPL_STATUS iris_ret_stat = IRIS_IMPL_STATUS_FAILED;
    int result;
    PTS cdi_pts;

    if(video_decoder_fd != DAI_DEVICE_HANDLE_INVALID)
    {
        result = iCDIP_ioctl_wait(video_decoder_fd, VIDEO_DECODER_GET_PTS, &cdi_pts);
        if (0 != result)
        {
            DAI_MPL_LOG_ERROR(("ioctl(VIDEO_DECODER_GET_PTS) failed for cdip handle %d and device fd %p",
                               video_decoder_fd, video_decoder_fd));
        }
        else
        {
            p_pts->high = cdi_pts.high;
            p_pts->low = cdi_pts.low;

#if defined(IRIS_LIVE_PTS_HIGH_INVALID_HANDLING)
            Iris_Mpl_Live_AdjustIncorrectPTS(session_handle, p_pts);
#endif

            if (p_pts->high & 0x80000000)
            {
                DAI_MPL_LOG_WARN(("INVALID_PTS from decoder so FRAME not yet PRESENTED !!!"));
                iris_ret_stat = IRIS_IMPL_STATUS_NOT_AVAILABLE;
            }
            else
            {
                iris_ret_stat = IRIS_IMPL_STATUS_OK;
            }
        }
    }
    else
    {
        DAI_MPL_LOG_ERROR(("invalid video decoder device fd"));
    }

    return iris_ret_stat;
}

/*----------------------------------------------------------------------------*/
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_Video_WriteChunk(_in_ DAI_DEVICE_HANDLE device_handle,
                                             _in_ uint8_t *p_buffer,
                                             _in_ uint32_t bufsize,
                                             _out_ uint32_t *p_actual_bytes_written)
{
    DAI_SDK_MPL_STATUS ret_status = DAI_SDK_MPL_STATUS_OK;
    VideoDecoderRateBufferState buffer_state;
    int res;
    ssize_t bytes_written;
    size_t bytes_to_write;
    int real_posix_fd;
    size_t freespace;
    size_t buflevel_with_reserved_space;
    DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;

    DAI_MPL_DECLARE_FUNCTION("IRIS_MPL_LIVE_DEVICE_Video_WriteChunk");

    res = iCDIP_ioctl_wait(p_entry->device.cdip_handle, VIDEO_DECODER_GET_RATE_BUFFER_STATE, &buffer_state);

    if (0 != res)
    {
        DAI_MPL_LOG_ERROR(("ioctl(VIDEO_DECODER_GET_RATE_BUFFER_STATE) failed"));
        ret_status = DAI_SDK_MPL_STATUS_FAILURE;
    }
    else if (0 != iCDIP_GetFD(p_entry->device.cdip_handle, &real_posix_fd))
    {
        DAI_MPL_LOG_ERROR(("iCDIP_GetFD() failed"));
        ret_status = DAI_SDK_MPL_STATUS_FAILURE;
    }
    else
    {
        /* If we write too close to full freespace in decoder rate buffer, write() call
           sometimes get blocked which is undesirable so leave some unused freespace */
        buflevel_with_reserved_space = buffer_state.currentLevel + VIDEO_RESERVED_FREESPACE;
        if (buffer_state.size > buflevel_with_reserved_space)
        {
            freespace = buffer_state.size - buflevel_with_reserved_space;
            if (freespace > bufsize)
            {
                bytes_to_write = bufsize;
            }
            else
            {
                bytes_to_write = freespace;
            }

            bytes_written = CDI_WRITE(real_posix_fd, p_buffer, bytes_to_write);

            if (-1 == bytes_written)
            {
                DAI_MPL_LOG_ERROR(("write() failed"));
                ret_status = DAI_SDK_MPL_STATUS_FAILURE;
            }
            else
            {
                *p_actual_bytes_written = (uint32_t) bytes_written;
            }

            DAI_MPL_LOG_INFO(("VidDec: bufSz %u, bufLevel %u, ReqBytesToWrite %u, "
                              "ActBytesToWrite %u, BytesWritten %u",
                              buffer_state.size, buffer_state.currentLevel,
                              bufsize, bytes_to_write, bytes_written));
        }
        else
        {
            DAI_MPL_LOG_WARN(("DECODER buffer full, size %u, currentLevel %u, reserved freespace %u",
                              buffer_state.size, buffer_state.currentLevel,
                              VIDEO_RESERVED_FREESPACE));
            *p_actual_bytes_written = 0u;
        }
    }

    return ret_status;
}

/*----------------------------------------------------------------------------*/
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_Audio_WriteChunk(_in_ DAI_DEVICE_HANDLE device_handle,
                                             _in_ uint8_t *p_buffer,
                                             _in_ uint32_t bufsize,
                                             _out_ uint32_t *p_actual_bytes_written)
{
    DAI_SDK_MPL_STATUS ret_status = DAI_SDK_MPL_STATUS_OK;
    AudioDecoderRateBufferState buffer_state;
    int res;
    ssize_t bytes_written;
    size_t bytes_to_write;
    int real_posix_fd;
    size_t freespace;
    size_t buflevel_with_reserved_space;
    DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;

    DAI_MPL_DECLARE_FUNCTION("IRIS_MPL_LIVE_DEVICE_Audio_WriteChunk");

    res = iCDIP_ioctl_wait(p_entry->device.cdip_handle, AUDIO_DECODER_GET_RATE_BUFFER_STATE, &buffer_state);

    if (0 != res)
    {
        DAI_MPL_LOG_ERROR(("ioctl(AUDIO_DECODER_GET_RATE_BUFFER_STATE) failed"));
        ret_status = DAI_SDK_MPL_STATUS_FAILURE;
    }
    else if (0 != iCDIP_GetFD(p_entry->device.cdip_handle, &real_posix_fd))
    {
        DAI_MPL_LOG_ERROR(("iCDIP_GetFD() failed"));
        ret_status = DAI_SDK_MPL_STATUS_FAILURE;
    }
    else
    {
        /* If we write too close to full freespace in decoder rate buffer, write() call
           sometimes get blocked which is undesirable so leave some unused freespace */
        buflevel_with_reserved_space = buffer_state.currentLevel + AUDIO_RESERVED_FREESPACE;
        if (buffer_state.size > buflevel_with_reserved_space)
        {
            freespace = buffer_state.size - buflevel_with_reserved_space;
            if (freespace > bufsize)
            {
                bytes_to_write = bufsize;
            }
            else
            {
                bytes_to_write = freespace;
            }

            bytes_written = CDI_WRITE(real_posix_fd, p_buffer, bytes_to_write);

            if (-1 == bytes_written)
            {
                DAI_MPL_LOG_ERROR(("write() failed"));
                ret_status = DAI_SDK_MPL_STATUS_FAILURE;
            }
            else
            {
                *p_actual_bytes_written = (uint32_t) bytes_written;
            }

            DAI_MPL_LOG_INFO(("AudDec: bufSz %u, bufLevel %u, ReqBytesToWrite %u, "
                              "ActBytesToWrite %u, BytesWritten %u",
                              buffer_state.size, buffer_state.currentLevel,
                              bufsize, bytes_to_write, bytes_written));
        }
        else
        {
            DAI_MPL_LOG_WARN(("DECODER buffer full, size %u, currentLevel %u, reserved freespace %u",
                              buffer_state.size, buffer_state.currentLevel,
                              AUDIO_RESERVED_FREESPACE));
            *p_actual_bytes_written = 0u;
        }
    }

    return ret_status;
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/*----------------------------------------------------------------------------*/
static DAI_MPL_DEVICE_ENTRY* DaiMpl_GetFreeDeviceEntry(void)
{
    DAI_MPL_DEVICE_ENTRY *p_this = NULL;
    uint32_t idx;

    for (idx = 0u; idx < ARRAY_SIZE(f_devices_entries); idx++)
    {
        if (f_devices_entries[idx].dai_device_handle == DAI_DEVICE_HANDLE_INVALID)
        {
            p_this = &(f_devices_entries[idx]);
        }
    }

    return p_this;
}

/*----------------------------------------------------------------------------*/
static DAI_SDK_MPL_STATUS DaiMpl_AudioBufferStatus(_in_ int cdip_handle,
                                                   _out_ uint32_t *p_buffer_size,
                                                   _out_ uint32_t *p_actual_bytes_available)
{
    DAI_SDK_MPL_STATUS ret_status = DAI_SDK_MPL_STATUS_OK;
    AudioDecoderRateBufferState buffer_state;
    int res;

    DAI_MPL_DECLARE_FUNCTION("DaiMpl_AudioBufferStatus");

    res = iCDIP_ioctl_wait(cdip_handle, AUDIO_DECODER_GET_RATE_BUFFER_STATE, &buffer_state);
    if (0 != res)
    {
        DAI_MPL_LOG_ERROR(("ioctl(AUDIO_DECODER_GET_RATE_BUFFER_STATE) failed"));
        ret_status = DAI_SDK_MPL_STATUS_FAILURE;
    }
    else
    {
        *p_buffer_size = buffer_state.size;
        *p_actual_bytes_available = buffer_state.currentLevel;
    }
    return ret_status;
}

/*----------------------------------------------------------------------------*/
static DAI_SDK_MPL_STATUS DaiMpl_VideoBufferStatus(_in_ int cdip_handle,
                                                   _out_ uint32_t *p_buffer_size,
                                                   _out_ uint32_t *p_actual_bytes_available)
{
    DAI_SDK_MPL_STATUS ret_status = DAI_SDK_MPL_STATUS_OK;
    VideoDecoderRateBufferState buffer_state;
    int res;

    DAI_MPL_DECLARE_FUNCTION("DaiMpl_VideoBufferStatus");

    res = iCDIP_ioctl_wait(cdip_handle, VIDEO_DECODER_GET_RATE_BUFFER_STATE, &buffer_state);
    if (0 != res)
    {
        DAI_MPL_LOG_ERROR(("ioctl(VIDEO_DECODER_GET_RATE_BUFFER_STATE) failed"));
        ret_status = DAI_SDK_MPL_STATUS_FAILURE;
    }
    else
    {
        *p_buffer_size = buffer_state.size;
        *p_actual_bytes_available = buffer_state.currentLevel;
    }
    return ret_status;
}

#if defined(IRIS_LIVE_SWTSP)
/*----------------------------------------------------------------------------*/
static DAI_SDK_MPL_STATUS DaiMpl_OpenConfigureTunerDmxOut (int tuner_dmxout_fd,
                                                           uint8_t **p_demux_output_mmaped_buffer)
{
    DAI_SDK_MPL_STATUS status = DAI_SDK_MPL_STATUS_FAILURE;
    uint32_t           tuner_dmxout_buffer_size = 0;

    DAI_MPL_DECLARE_FUNCTION("DaiMpl_OpenConfigureTunerDmxOut");

    tuner_dmxout_buffer_size = f_config.TunerDmxOutBufferSize;

    /* memory map the demux output buffer */
    *p_demux_output_mmaped_buffer = (uint8_t*) CDI_MMAP (0,
                                                     tuner_dmxout_buffer_size,
                                                     (unsigned)PROT_READ|(unsigned)PROT_WRITE,
                                                     MAP_SHARED,
                                                     tuner_dmxout_fd,
                                                     0);
    if (*p_demux_output_mmaped_buffer == MAP_FAILED)
    {
        DAI_MPL_LOG_ERROR(("TUNER_DMXOUT: MMAP Failed"));
        GOTO_DAI_MPL_EXIT_LABEL;
    }
    else
    {
        DAI_MPL_LOG_INFO(("TUNER_DMXOUT: Buffer MMAPED. fd:%d, size %d, address %p",
                          tuner_dmxout_fd,
                          tuner_dmxout_buffer_size,
                          *p_demux_output_mmaped_buffer));
    }

    status = DAI_SDK_MPL_STATUS_OK;

DAI_MPL_EXIT_POINT:
    return status;
}

/*----------------------------------------------------------------------------*/
static DAI_SDK_MPL_STATUS DaiMpl_OpenConfigureDecoderDmxIn (int decoder_dmxin_fd,
                                                            uint8_t **p_decoder_dmxin_mmaped_buffer)
{
    DAI_SDK_MPL_STATUS status = DAI_SDK_MPL_STATUS_FAILURE;
    uint32_t decoder_dmxin_buffer_size = 0;

    DAI_MPL_DECLARE_FUNCTION("DaiMpl_OpenConfigureDecoderDmxIn");

    decoder_dmxin_buffer_size = f_config.DecoderDmxInBufferSize;

    /* set values to uninitialized */
    *p_decoder_dmxin_mmaped_buffer = NULL;

    /* Chunk input must work with mmaped buffer */
    *p_decoder_dmxin_mmaped_buffer = (uint8_t *) CDI_MMAP(0,
                                                   decoder_dmxin_buffer_size,
                                                   (unsigned)PROT_READ|(unsigned)PROT_WRITE,
                                                   MAP_SHARED,
                                                   decoder_dmxin_fd,
                                                   0);
    if (*p_decoder_dmxin_mmaped_buffer == MAP_FAILED)
    {
        DAI_MPL_LOG_ERROR(("DECODER_DMXIN: MMAP Failed"));
        GOTO_DAI_MPL_EXIT_LABEL;
    }
    else
    {
        DAI_MPL_LOG_INFO(("DECODER_DMXIN: Buffer MMAPED. fd:%d, size %d, address %p",
                          decoder_dmxin_fd,
                          decoder_dmxin_buffer_size,
                          *p_decoder_dmxin_mmaped_buffer));
    }

    status = DAI_SDK_MPL_STATUS_OK;

DAI_MPL_EXIT_POINT:
    return status;
}
#endif /* IRIS_LIVE_SWTSP */

#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
/******************************************************************************
 *  Function Name : IRIS_MPL_LIVE_DEVICE_ConfigureSCDPES
 *****************************************************************************/
 /*!
 *  \brief         Live sharing TS filter configuration for SCD collection
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if configure succeed
 *                      IRIS_IMPL_STATUS_FAILED - if configure fails
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_DEVICE_ConfigureSCDPES(
                                    _in_ IRIS_MPL_TAG service_tag,
                                    _in_ IRIS_TSPID_t tspid,
                                    _out_ int *p_filter_device_handle)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    HDI_STATUS       hdi_status = OK;
    int              remux_fd = -1;
    IRIS_IMPL_LIVE_SHARE_REMUX *p_live_share_remux = &f_live_share_remux;

    DAI_MPL_LOG_FN_ENTRY("IRIS_MPL_LIVE_DEVICE_ConfigureSCDPES");

    if (NULL != p_live_share_remux->pool_handle)
    {
        status = IRIS_IMPL_UTIL_MEM_AllocateStaticP(
                  p_live_share_remux->pool_handle,
                  IRIS_IMPL_LIVE_DEVICE_LIVE_SHARING_TSFILTER_SCD_BUFFER_SIZE,
                  (void*)&p_live_share_remux->p_scd_ts_buffer);

        if (NULL != p_live_share_remux->p_scd_ts_buffer)
        {
            if (IRIS_IMPL_STATUS_OK != IRIS_IMPL_UTIL_CIRCBUF_SetBuffer(
                                       &p_live_share_remux->ts_scd_buffmgr,
                                       p_live_share_remux->p_scd_ts_buffer,
                                       IRIS_IMPL_LIVE_DEVICE_LIVE_SHARING_TSFILTER_SCD_BUFFER_SIZE))
            {
                IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_CIRCBUF_SetBuffer failed"));
                status = IRIS_IMPL_STATUS_FAILED;
            }
        }
        else
        {
            status = IRIS_IMPL_STATUS_FAILED;
            IRIS_LOG_ERROR(("Mem alloc failed"));
        }

        if (IRIS_IMPL_STATUS_OK == status)
        {
            hdi_status = HDISHIM_DEMUX_OpenConfigureLiveRemuxForSCD ((XCONNECTION)service_tag, &remux_fd);

            if (OK != hdi_status)
            {
                IRIS_LOG_ERROR(("REMUX: HDISHIM_DEMUX_OpenConfigureLiveRemuxForSCD Failed"));
                status = IRIS_IMPL_STATUS_FAILED;
            }
            else
            {
                hdi_status = HDISHIM_DEMUX_LiveRemuxAddPid ((XCONNECTION)service_tag, remux_fd, tspid);

                if (OK != hdi_status)
                {
                    IRIS_LOG_ERROR(("HDISHIM_DEMUX_LiveRemuxAddPid failed %d", hdi_status));
                    status = IRIS_IMPL_STATUS_FAILED;
                }
                else
                {
                    p_live_share_remux->selected_scd_pid = tspid;
                    p_live_share_remux->remux_device_fd = remux_fd;
                    *p_filter_device_handle = remux_fd;
                    p_live_share_remux->iris_live_ts_left_byte = 0;
                    IRIS_LOG_MIL(("LiveSharingTSFilter_Configure Success, pid %u", p_live_share_remux->selected_scd_pid));
                }
            }
        }
    }
    else
    {
        status = IRIS_IMPL_STATUS_FAILED;
        IRIS_LOG_ERROR(("Mempool is not ready"));
    }

    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_LIVE_DEVICE_CloseSCDPES
 *****************************************************************************/
 /*!
 *  \brief         Live sharing TS filter configuration for SCD collection
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if close succeed
 *                      IRIS_IMPL_STATUS_FAILED - if close fails
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_DEVICE_CloseSCDPES(
                                    _in_ IRIS_MPL_TAG service_tag)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    IRIS_IMPL_LIVE_SHARE_REMUX *p_live_share_remux = &f_live_share_remux;

    DAI_MPL_LOG_FN_ENTRY("IRIS_MPL_LIVE_DEVICE_CloseSCDPES");

    Iris_Impl_Live_CheckAndCloseLiveSharingScdRemux ((XCONNECTION)service_tag);

    IRIS_IMPL_UTIL_CIRCBUF_Empty (&p_live_share_remux->ts_scd_buffmgr);
    p_live_share_remux->selected_scd_pid = 0;

    status = IRIS_IMPL_UTIL_MEM_FreeStaticP (p_live_share_remux->pool_handle,
                                             (void*)p_live_share_remux->p_scd_ts_buffer);
    if (IRIS_IMPL_STATUS_OK != status)
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_MEM_FreeStaticP %u", status ));
    }

    IRIS_LOG_MIL(("LiveSharingTSFilter_Close Success"));
    p_live_share_remux->p_scd_ts_buffer = NULL;
    status = IRIS_IMPL_STATUS_OK;

    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_LIVE_DEVICE_ReadSCDPES
 *****************************************************************************/
 /*!
 *  \brief         Live sharing TS filter configuration for SCD collection
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if succeed
 *                      IRIS_IMPL_STATUS_FAILED - if any error
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_DEVICE_ReadSCDPES(
                                    _in_ uint32_t bufsize,
                                    _in_ uint8_t *p_buffer,
                                    _out_ uint32_t *p_actual_bytes_read)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_FAILED;
    uint8_t         *p_where = NULL, *p_where_aux = NULL;
    uint32_t        amount = 0u, amount_aux = 0u;
    uint32_t        pes_bytes =0;
    uint32_t        pes_bytes_aux = 0;
    uint32_t        ts_parsed_byte =0;
    uint32_t        ts_parsed_byte_aux = 0;
    IRIS_IMPL_LIVE_SHARE_REMUX *p_live_share_remux = &f_live_share_remux;

    DAI_MPL_LOG_FN_ENTRY("IRIS_MPL_LIVE_DEVICE_ReadSCDPES");

    status = IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers(
                                    &p_live_share_remux->ts_scd_buffmgr,
                                    IRIS_IMPL_UTIL_CIRCBUF_GetSize(&p_live_share_remux->ts_scd_buffmgr),
                                    0u,
                                    &p_where,
                                    &amount,
                                    &p_where_aux,
                                    &amount_aux);

    if (IRIS_IMPL_STATUS_OK == status)
    {
        if (amount > 0)
        {
            ts_parsed_byte = Iris_Impl_Live_ConvertTsToPES(
                                        p_where,
                                        amount,
                                        p_buffer,
                                        bufsize,
                                        &pes_bytes);

            /* If we have some more space in p_buffer, copy the maximum possible lengthAux data */
            if ((bufsize > pes_bytes) && (amount_aux != 0))
            {
                ts_parsed_byte_aux = Iris_Impl_Live_ConvertTsToPES(
                                            p_where_aux,
                                            amount_aux,
                                            (p_buffer + pes_bytes),
                                            (bufsize - pes_bytes),
                                            &pes_bytes_aux);
            }
        }

        *p_actual_bytes_read = pes_bytes + pes_bytes_aux;

        if (IRIS_IMPL_STATUS_OK != IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers(
                                                    &p_live_share_remux->ts_scd_buffmgr,
                                                    (ts_parsed_byte + ts_parsed_byte_aux)))
        {
            IRIS_LOG_ERROR (("IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers() failed 0x%08X", status));
        }
        else
        {
            status = IRIS_IMPL_STATUS_OK;
        }
    }
    else
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers failed. 0x%08X", status));
    }

    return status;
}

/******************************************************************************
 *  Function Name : Iris_Impl_Live_CheckAndCloseLiveSharingScdRemux
 *****************************************************************************/
 /*!
 *  \brief         In SCD collection from live remux configuration, both SCD
 *                 and live xcon uses same physical remux device. But uses
 *                 different remux device proxy fd using CDI_PROXY layer.
 *                 So need to close the SCD proxy fd, before before live remux
 *                 device closed.
 *
 *  \return        void
 *
 *****************************************************************************/
static void Iris_Impl_Live_CheckAndCloseLiveSharingScdRemux(
                                        _in_ XCONNECTION xcon)
{
    IRIS_IMPL_LIVE_SHARE_REMUX *p_live_share_remux = &f_live_share_remux;
    HDI_STATUS                 hdi_status = OK;

    DAI_MPL_LOG_FN_ENTRY("Iris_Impl_Live_CheckAndCloseLiveSharingScdRemux");

    if (IRIS_MPL_LIVE_INVALID_DEVICE_HANDLE != p_live_share_remux->remux_device_fd)
    {
        hdi_status = HDISHIM_DEMUX_LiveRemuxRemovePid (xcon,
                                              p_live_share_remux->remux_device_fd,
                                              p_live_share_remux->selected_scd_pid);
        if (OK != hdi_status)
        {
            IRIS_LOG_ERROR(("HDISHIM_DEMUX_LiveRemuxRemovePid failed %d", hdi_status));
        }

        hdi_status = HDISHIM_DEMUX_CloseLiveRemux (p_live_share_remux->remux_device_fd);
        if (OK != hdi_status)
        {
            IRIS_LOG_ERROR(("HDISHIM_DEMUX_CloseLiveRemux failed %d", hdi_status));
        }

        p_live_share_remux->remux_device_fd = IRIS_MPL_LIVE_INVALID_DEVICE_HANDLE;
    }
}

/******************************************************************************
 *  Function Name : Iris_Impl_Live_ReadTSChunk_ExtractLiveSCDTs
 *****************************************************************************/
 /*!
 *  \brief         Read TS chunk
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if Init succeed
 *                      IRIS_IMPL_STATUS_FAILED - if Init fails
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Impl_Live_ReadTSChunk_ExtractLiveSCDTs(
                                        _in_ DAI_DEVICE_HANDLE device_handle,
                                        _in_ uint8_t *p_buffer,
                                        _in_ uint32_t bufsize,
                                        _out_ uint32_t *p_actual_bytes_read)
{
   /* CAUTION - Performance critical code. Variables are initialized only when necessary.
     * Ensure any new variables are not used before assignment.
     */
    IRIS_IMPL_STATUS   status = DAI_SDK_MPL_STATUS_FAILURE;
    int                  res = -1;
    uint32_t             bytes_to_read = 0;
    DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;
    DemuxBufferChunk     chunk_info;
    int                  events;
    size_t               bytes_to_release;
    unsigned char        *temp_ts_buffer = NULL;
    uint32_t             scd_data_copied_offset = 0;
    uint32_t             live_data_copied_offset = 0;
    uint32_t             loop;
    int                  ts_pid;
    IRIS_IMPL_LIVE_SHARE_REMUX *p_live_share_remux = &f_live_share_remux;

    DAI_MPL_LOG_FN_ENTRY("Iris_Impl_Live_ReadTSChunk_ExtractLiveSCDTs");

    /* get events */
    res = CDI_IOCTL_PTR(p_entry->device.tuner_dmx_out.dmxout_cdip_handle, DEMUX_GET_EVENTS, &events);

    if (res != 0)
    {
        IRIS_LOG_ERROR(("DEMUX_GET_EVENTS failed"));
        GOTO_DAI_MPL_EXIT_LABEL;
    }

    if (events & DEMUX_EVENT_DATA_DISCARDED)
    {
        IRIS_LOG_WARN(("Demux Output Buffer OverFlow"));
    }

    if (events & DEMUX_EVENT_HIGH_THRESHOLD_CROSSED)
    {
        DAI_MPL_LOG_WARN(("DmxOutput Buff High threshold has been crossed"));
    }

    res = CDI_IOCTL_PTR(p_entry->device.tuner_dmx_out.dmxout_cdip_handle, DEMUX_OUTPUT_NEXT_CHUNK, &chunk_info);

    if (res != 0)
    {
        IRIS_LOG_ERROR(("DEMUX_OUTPUT_NEXT_CHUNK failed"));
        GOTO_DAI_MPL_EXIT_LABEL;
    }

    DAI_MPL_XERR_GO((chunk_info.length % DECODER_DEMUX_INPUT_BUFFER_ALLIGNMENT) == 0);
    DAI_MPL_XERR_GO((chunk_info.lengthAux % DECODER_DEMUX_INPUT_BUFFER_ALLIGNMENT) == 0);

    if (chunk_info.length > 0)
    {
        if (chunk_info.length >= bufsize)
        {
            bytes_to_read = bufsize;
        }
        else
        {
            bytes_to_read = chunk_info.length;
        }

        /* @@@ Performance critical area. safeC ignored @@@ */

        /* NOTE: This code gets executed very frequently so is performace critical.
          * Also caller of ReadTSChunk and code
          * Before this will already be doing bounds check before calling memcpy.
          * so avoiding SafeC in this API to avoid performance overhead.
          */

        /* sanity check : demux output buffer boundary validation. */
        if ((p_entry->device.tuner_dmx_out.p_device_buff + chunk_info.offset + bytes_to_read) <= p_entry->device.tuner_dmx_out.p_device_buff_end)
        {
            /* Copy the main region data into given buffer. */
            temp_ts_buffer = p_entry->device.tuner_dmx_out.p_device_buff + chunk_info.offset;
            for (loop = 0; loop < chunk_info.length; loop += IRIS_MPEG_PACKET_SIZE)
            {
                if (temp_ts_buffer[loop] == IRIS_TS_SYNC_BYTE)
                {
                    ts_pid = ((temp_ts_buffer[loop+1] & 0x1F) << 8) | temp_ts_buffer[loop+2];

                    /* If SCD PID received copy SCD data to scd temp buffer */
                    if (ts_pid == p_live_share_remux->selected_scd_pid)
                    {
                        scd_data_copied_offset += Iris_Impl_Live_WriteSCDChunk (temp_ts_buffer+loop, IRIS_MPEG_PACKET_SIZE);
                    }
                    else /* If AV PID received copy AV data to Swtsp  buffer */
                    {
                        if (live_data_copied_offset < bufsize)
                        {
                            /* Copy the main region data into given buffer. */
                            memcpy (p_buffer + live_data_copied_offset, (temp_ts_buffer+loop), IRIS_MPEG_PACKET_SIZE);
                            live_data_copied_offset += IRIS_MPEG_PACKET_SIZE;
                        }
                        else
                        {
                            break;
                        }
                    }
                 }
             }

            /* If we have some more space in p_buffer, copy the maximum possible lengthAux data */
            if ((bufsize > live_data_copied_offset) && (chunk_info.lengthAux != 0))
            {
                /* Copy the aux region data into given buffer. */
                temp_ts_buffer = p_entry->device.tuner_dmx_out.p_device_buff;
                for (loop = 0; loop < chunk_info.lengthAux; loop += IRIS_MPEG_PACKET_SIZE)
                {
                    if (temp_ts_buffer[loop] == IRIS_TS_SYNC_BYTE)
                    {
                        ts_pid = (( temp_ts_buffer[loop+1] & 0x1F) << 8) | temp_ts_buffer[loop+2];

                        /* If SCD PID received copy SCD data to scd temp buffer */
                        if (ts_pid == p_live_share_remux->selected_scd_pid)
                        {
                            scd_data_copied_offset += Iris_Impl_Live_WriteSCDChunk (temp_ts_buffer+loop, IRIS_MPEG_PACKET_SIZE);
                        }
                        else
                        {
                            if (live_data_copied_offset < bufsize)
                            {
                                /* Copy the aux region data into given buffer. */
                                memcpy (p_buffer + live_data_copied_offset, (temp_ts_buffer+loop), IRIS_MPEG_PACKET_SIZE);
                                live_data_copied_offset += IRIS_MPEG_PACKET_SIZE;
                            }
                            else
                            {
                                break;
                            }
                        }
                     }
                }
            }

            bytes_to_release = live_data_copied_offset + scd_data_copied_offset;
            *p_actual_bytes_read = live_data_copied_offset;

            res = CDI_IOCTL_PTR(p_entry->device.tuner_dmx_out.dmxout_cdip_handle, DEMUX_OUTPUT_RELEASE_CHUNK, &bytes_to_release);

            if (res != 0)
            {
                IRIS_LOG_ERROR(("Can not release chunk in demux output buffer"));
                GOTO_DAI_MPL_EXIT_LABEL;
            }
        }
        else
        {
            IRIS_LOG_ERROR(("Boundary exceeded - Illegal access."));
            GOTO_DAI_MPL_EXIT_LABEL;
        }
    }
    else
    {
        *p_actual_bytes_read = 0;
    }

    status = DAI_SDK_MPL_STATUS_OK;

DAI_MPL_EXIT_POINT:

    DAI_MPL_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : Iris_Impl_Live_WriteSCDChunk
 *****************************************************************************/
 /*!
 *  \brief         Write SCD chunk to ciruclar buffer
 *
 *
 *  \return        Returns no_of_bytes
 *
 *****************************************************************************/
static uint32_t Iris_Impl_Live_WriteSCDChunk (uint8_t *p_scd_ts_data, uint32_t no_of_bytes)
{
    uint32_t space;
    uint8_t  *p_address;
    uint32_t space_aux;
    uint8_t  *p_address_aux;
    uint32_t bytes_copied = 0;
    uint32_t bytes_copied_aux = 0;
    IRIS_IMPL_LIVE_SHARE_REMUX *p_live_share_remux = &f_live_share_remux;

    DAI_MPL_LOG_FN_ENTRY("Iris_Impl_Live_WriteSCDChunk");

    if (NULL != p_live_share_remux->p_scd_ts_buffer)
    {
        /* get local scd buffer writer pointers */
        IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers (&p_live_share_remux->ts_scd_buffmgr,
                                      &space,
                                      &p_address,
                                      &space_aux,
                                      &p_address_aux);

        IRIS_XERR_GO ((space == 0) || (p_address != NULL));
        IRIS_XERR_GO ((space_aux == 0) || (p_address_aux != NULL));

        if ((space + space_aux) >= 188)
        {
            if (space >= no_of_bytes)
            {
                memcpy (p_address, p_scd_ts_data, no_of_bytes);
                bytes_copied = no_of_bytes;
            }
            else
            {
                memcpy (p_address, p_scd_ts_data, space);
                bytes_copied = space;

                if (space_aux != 0)
                {
                    if (space_aux >= ((no_of_bytes - space)))
                    {
                        memcpy (p_address_aux, p_scd_ts_data, no_of_bytes - space);
                        bytes_copied_aux = no_of_bytes - space;
                    }
                    else
                    {
                        memcpy (p_address_aux, p_scd_ts_data, space_aux);
                        bytes_copied_aux = space_aux;
                    }
                }
            }

            if (IRIS_IMPL_STATUS_OK != IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(
                                                  &p_live_share_remux->ts_scd_buffmgr,
                                                  (bytes_copied + bytes_copied_aux)))
            {
                IRIS_LOG_ERROR (("IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers() failed"));
            }
        }
    }

EXIT_POINT:
    /* No need to block the live AV data. Instaed,we may loose some scd
     * data to make smooth live injection.
     */
    return no_of_bytes;
}

/******************************************************************************
 *  Function Name : Iris_Impl_Live_ConvertTsToPES
 *****************************************************************************/
 /*!
 *  \brief         Convert ts packets to PES packets
 *
 *
 *  \return        bytes converted
 *
 *****************************************************************************/
static int Iris_Impl_Live_ConvertTsToPES( uint8_t *p_ts_buffer,
                                                 uint32_t ts_available_bytes,
                                                 uint8_t *p_pes_dest_buffer,
                                                 uint32_t pes_dest_buffer_size,
                                                 uint32_t *p_pes_parsed_bytes)
{
    uint8_t         *p_packet_data;
    unsigned long   bytes_parsed;
    uint8_t         adaptation_length;
    uint8_t         payload_offset;
    bool            adaptation_field;
    unsigned char   *p_payload_buf;
    unsigned long   payload_bytes;
    uint32_t        dest_free_space;
    uint8_t         *p_dest_addr;
    uint32_t        pes_bytes_parsed = 0;
    IRIS_IMPL_LIVE_SHARE_REMUX *p_live_share_remux = &f_live_share_remux;

    DAI_MPL_LOG_FN_ENTRY("Iris_Impl_Live_ConvertTsToPES");

    bytes_parsed  = 0U;
    p_packet_data = p_ts_buffer;
    dest_free_space = pes_dest_buffer_size;
    p_dest_addr = p_pes_dest_buffer;

    if (p_live_share_remux->iris_live_ts_left_byte > 0)
    {
        if ( dest_free_space >= p_live_share_remux->iris_live_ts_left_byte )
        {
            /* #@Skip SafeC@#: performance critical code, bounds-check done before call */
            memcpy(p_dest_addr, p_live_share_remux->iris_live_ts_left_pkt, p_live_share_remux->iris_live_ts_left_byte);
            dest_free_space -= p_live_share_remux->iris_live_ts_left_byte;
            p_dest_addr += p_live_share_remux->iris_live_ts_left_byte;
            pes_bytes_parsed = p_live_share_remux->iris_live_ts_left_byte;
            p_live_share_remux->iris_live_ts_left_byte = 0;
        }
        else
        {
            /* #@Skip SafeC@#: performance critical code, bounds-check done before call */
            memcpy(p_dest_addr, p_live_share_remux->iris_live_ts_left_pkt, dest_free_space);
            p_live_share_remux->iris_live_ts_left_byte -= dest_free_space;
            memmove(p_live_share_remux->iris_live_ts_left_pkt,
                   (p_live_share_remux->iris_live_ts_left_pkt + dest_free_space),
                   p_live_share_remux->iris_live_ts_left_byte);
            pes_bytes_parsed = dest_free_space;
            dest_free_space = 0;
        }
    }

    while ((dest_free_space > 0) && (bytes_parsed < ts_available_bytes))
    {
        adaptation_length = 0u;
        adaptation_field = FALSE;

        /* TS packet has adaptation field and start of payload in same packet */
        if (((p_packet_data[3] & IRIS_ADAPTATION_FIELD_FLAG_BIT) == IRIS_ADAPTATION_FIELD_PLUS_PAYLOAD) ||
            ((p_packet_data[3] & IRIS_ADAPTATION_FIELD_FLAG_BIT) == IRIS_ADAPTATION_FIELD_NO_PAYLOAD))
        {
            adaptation_length = p_packet_data[IRIS_ADAPT_LEN_FIELD_OFFSET];

            if (adaptation_length <= IRIS_MAX_ADAPTATION_FIELD_LENGTH)
            {
                adaptation_field = TRUE;
                payload_offset = IRIS_TS_HEADER_LEN + IRIS_ADAPT_LEN_FIELD_LENGTH + adaptation_length;
            }
            else
            {
                IRIS_LOG_WARN(("Invalid adaptation length[%d]", adaptation_length));
                payload_offset = IRIS_MPEG_PACKET_SIZE;
            }
        }
        else
        {
            payload_offset = IRIS_TS_HEADER_LEN;
        }

        if (payload_offset < IRIS_MPEG_PACKET_SIZE)
        {
            p_payload_buf = p_packet_data + payload_offset;
            payload_bytes = (IRIS_MPEG_PACKET_SIZE - payload_offset);

            if (dest_free_space >= payload_bytes)
            {
                /* #@Skip SafeC@#: performance critical code, bounds-check done before call */
                memcpy(p_dest_addr, p_payload_buf, payload_bytes);
                dest_free_space -= payload_bytes;
                p_dest_addr += payload_bytes;
                pes_bytes_parsed += payload_bytes;
            }
            else if( dest_free_space > 0)
            {
                /* #@Skip SafeC@#: performance critical code, bounds-check done before call */
                memcpy(p_dest_addr, p_payload_buf, dest_free_space);
                pes_bytes_parsed += dest_free_space;

                p_live_share_remux->iris_live_ts_left_byte = (payload_bytes - dest_free_space);
                memcpy (p_live_share_remux->iris_live_ts_left_pkt,
                       (p_payload_buf+dest_free_space),
                       p_live_share_remux->iris_live_ts_left_byte);
                dest_free_space = 0;

                bytes_parsed += IRIS_MPEG_PACKET_SIZE;
                break;
            }
            else
            {
                break;
            }
        }
        bytes_parsed += IRIS_MPEG_PACKET_SIZE;
        p_packet_data += IRIS_MPEG_PACKET_SIZE;
    }

    *p_pes_parsed_bytes = pes_bytes_parsed;
    return bytes_parsed;
}

#else
/*============================================================================*/
static IRIS_IMPL_STATUS Iris_Impl_Live_ReadTSChunk (_in_ DAI_DEVICE_HANDLE device_handle,
                                                    _in_ uint8_t *p_buffer,
                                                    _in_ uint32_t bufsize,
                                                    _out_ uint32_t *p_actual_bytes_read)
{
    DAI_SDK_MPL_STATUS   status = DAI_SDK_MPL_STATUS_FAILURE;
    int                  res = -1;
    uint32_t             bytes_to_read = 0;
    uint32_t             bytes_to_read_aux = 0;
    DAI_MPL_DEVICE_ENTRY *p_entry = (DAI_MPL_DEVICE_ENTRY*) device_handle;
    DemuxBufferChunk     chunk_info;
    int                  events;
    size_t               bytes_to_release = 0;

    DAI_MPL_LOG_FN_ENTRY("IRIS_MPL_LIVE_DEVICE_ReadTSChunk");

    /* get events */
    res = CDI_IOCTL_PTR(p_entry->device.tuner_dmx_out.dmxout_cdip_handle,
                        DEMUX_GET_EVENTS, &events);
    if (res != 0)
    {
        DAI_MPL_LOG_ERROR(("DEMUX_GET_EVENTS failed"));
        GOTO_DAI_MPL_EXIT_LABEL;
    }

    if (events & DEMUX_EVENT_DATA_DISCARDED)
    {
        DAI_MPL_LOG_WARN(("Demux Output Buffer OverFlow"));
    }

    if (events & DEMUX_EVENT_HIGH_THRESHOLD_CROSSED)
    {
        DAI_MPL_LOG_WARN(("DmxOutput Buff High threshold has been crossed"));
    }

    res = CDI_IOCTL_PTR(p_entry->device.tuner_dmx_out.dmxout_cdip_handle,
                        DEMUX_OUTPUT_NEXT_CHUNK, &chunk_info);
    if (res != 0)
    {
        DAI_MPL_LOG_ERROR(("DEMUX_OUTPUT_NEXT_CHUNK failed"));
        GOTO_DAI_MPL_EXIT_LABEL;
    }

    DAI_MPL_XERR_GO((chunk_info.length % DECODER_DEMUX_INPUT_BUFFER_ALLIGNMENT) == 0);
    DAI_MPL_XERR_GO((chunk_info.lengthAux % DECODER_DEMUX_INPUT_BUFFER_ALLIGNMENT) == 0);

    if (chunk_info.length > 0)
    {
        if (chunk_info.length >= bufsize)
        {
            bytes_to_read = bufsize;
        }
        else
        {
            bytes_to_read = chunk_info.length;
        }

        /* @@@ Performance critical area. safeC ignored @@@ */

        /* NOTE: This code gets executed very frequently so is performace critical.
          * Also caller of ReadTSChunk and code before this will already be doing bounds check before calling memcpy.
          * so avoiding SafeC in this API to avoid performance overhead.
          */

        /* sanity check : demux output buffer boundary validation. */
        if ((p_entry->device.tuner_dmx_out.p_device_buff + chunk_info.offset + bytes_to_read)
                        <= p_entry->device.tuner_dmx_out.p_device_buff_end)
        {
            /* Copy the main region data into given buffer. */
            memcpy (p_buffer,
                    (p_entry->device.tuner_dmx_out.p_device_buff + chunk_info.offset),
                    bytes_to_read);

            /* If we have some more space in p_buffer, copy the maximum possible lengthAux data */
            if ((bufsize > bytes_to_read) && (chunk_info.lengthAux != 0))
            {
                if (bufsize >= (bytes_to_read + chunk_info.lengthAux))
                {
                    bytes_to_read_aux = chunk_info.lengthAux;
                }
                else
                {
                    bytes_to_read_aux = bufsize - bytes_to_read;
                }

                /* Copy the aux region data into given buffer. */
                memcpy (p_buffer + bytes_to_read,
                        p_entry->device.tuner_dmx_out.p_device_buff,
                        bytes_to_read_aux);
            }

            bytes_to_release = bytes_to_read + bytes_to_read_aux;
            *p_actual_bytes_read = bytes_to_release;

            res = CDI_IOCTL_PTR(p_entry->device.tuner_dmx_out.dmxout_cdip_handle,
                                DEMUX_OUTPUT_RELEASE_CHUNK, &bytes_to_release);
            if (res != 0)
            {
                DAI_MPL_LOG_ERROR(("Can not release chunk in demux output buffer"));
                GOTO_DAI_MPL_EXIT_LABEL;
            }
        }
        else
        {
            DAI_MPL_LOG_ERROR(("Boundary exceeded - Illegal access."));
            GOTO_DAI_MPL_EXIT_LABEL;
        }
    }
    else
    {
        *p_actual_bytes_read = 0;
    }

    status = DAI_SDK_MPL_STATUS_OK;

DAI_MPL_EXIT_POINT:

    DAI_MPL_LOG_FN_EXIT(status);
    return status;
}
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */

/*----------------------------------------------------------------------------*/
static DAI_SDK_MPL_STATUS DaiMpl_ReadConfig (void)
{
    DAI_SDK_MPL_STATUS status = DAI_SDK_MPL_STATUS_FAILURE;
    SYSTEM_STATUS sysconf_status;
    SYSTEMCONFIG_HANDLE dev_cfg_file_handle;
    SYSTEMCONFIG_HANDLE dai_cfg_file_handle;

    DAI_MPL_DECLARE_FUNCTION("DaiMpl_ReadConfig");
    sysconf_status = SYSTEMCONFIG_OpenFile(IRIS_IMPL_CONFIG_FILENAME,
                                           &dev_cfg_file_handle);
    if (!SYSTEM_STATUS_IS_OK(sysconf_status))
    {
        DAI_MPL_LOG_ERROR(("Could not open DAI_MPL_DEVICE config file, status=0X%08x", sysconf_status));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(sysconf_status = SYSTEMCONFIG_GetIntegerValue(dev_cfg_file_handle,
                                                                               "TUNER_DEMUX_OUTPUT",
                                                                               "MaxDemuxOutputBufferSize188",
                                                                               &f_config.TunerDmxOutBufferSize)))
        {
            DAI_MPL_LOG_ERROR(("DAI_MPL_DEVICE config read failed for MaxDemuxOutputBufferSize188, stat=0X%08x", sysconf_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sysconf_status = SYSTEMCONFIG_GetIntegerValue(dev_cfg_file_handle,
                                                                               "TUNER_DEMUX_OUTPUT",
                                                                               "WriteThresholdPercentage",
                                                                               &f_config.TunerDmxOutWriteThresholdPercentage)))
        {
            DAI_MPL_LOG_ERROR(("DAI_MPL_DEVICE config read failed for WriteThresholdPercentage, stat=0X%08x", sysconf_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sysconf_status = SYSTEMCONFIG_GetIntegerValue(dev_cfg_file_handle,
                                                                               "DECODER_DEMUX_INPUT",
                                                                               "DemuxInputBufferMaxQueueSize",
                                                                               &f_config.DecoderDmxInBufferMaxQueueSize)))
        {
            DAI_MPL_LOG_ERROR(("DAI_MPL_DEVICE config read failed for DecoderDmxInBufferMaxQueueSize, stat=0X%08x", sysconf_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sysconf_status = SYSTEMCONFIG_GetIntegerValue(dev_cfg_file_handle,
                                                                               "DECODER_DEMUX_INPUT",
                                                                               "LocalDemuxInputBufferSize188",
                                                                               &f_config.DecoderDmxInBufferSize)))
        {
            DAI_MPL_LOG_ERROR(("DAI_MPL_DEVICE config read failed for LocalDemuxInputBufferSize188, stat=0X%08x", sysconf_status));
        }

        DAI_MPL_LOG_MIL(("TUNER_DEMUX_OUTPUT.MaxDemuxOutputBufferSize188 %u, "
                        "TUNER_DEMUX_OUTPUT.WriteThresholdPercentage %u, "
                        "DECODER_DEMUX_INPUT.DemuxInputBufferMaxQueueSize %u, "
                        "DECODER_DEMUX_INPUT.LocalDemuxInputBufferSize188 %u",
                        f_config.TunerDmxOutBufferSize,
                        f_config.TunerDmxOutWriteThresholdPercentage,
                        f_config.DecoderDmxInBufferMaxQueueSize,
                        f_config.DecoderDmxInBufferSize));

        sysconf_status = SYSTEMCONFIG_CloseFile(dev_cfg_file_handle);
        if (!SYSTEM_STATUS_IS_OK(sysconf_status))
        {
            DAI_MPL_LOG_ERROR(("Could not close config file, status=0X%08x", sysconf_status));
        }
        else
        {
            status = DAI_SDK_MPL_STATUS_OK;
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        sysconf_status = SYSTEMCONFIG_OpenFile(IRIS_IMPL_CONFIG_FILENAME,
                                               &dai_cfg_file_handle);
        if (!SYSTEM_STATUS_IS_OK(sysconf_status))
        {
            DAI_MPL_LOG_ERROR(("Could not open DAI_MPL_DAI config file, status=0X%08x", sysconf_status));
            status = DAI_SDK_MPL_STATUS_FAILURE;
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(sysconf_status = SYSTEMCONFIG_GetBooleanValue(dai_cfg_file_handle,
                                                                                   "DAI_DEVICE_CONFIG",
                                                                                   "DAI_CONFIG_DESCRAMBLER_IN_PLAYBACK_CHAIN",
                                                                                   &f_config.is_descrambler_config_in_playback)))
            {
                DAI_MPL_LOG_ERROR(("DAI_MPL_DAI config read failed for DAI_CONFIG_DESCRAMBLER_IN_PLAYBACK_CHAIN, stat=0X%08x", sysconf_status));
                status = DAI_SDK_MPL_STATUS_FAILURE;
            }
            else if (!SYSTEM_STATUS_IS_OK(sysconf_status = SYSTEMCONFIG_GetBooleanValue(dai_cfg_file_handle,
                                                                                   "DAI_DEVICE_CONFIG",
                                                                                   "DAI_CONFIG_PCR_BASELINE",
                                                                                   &f_config.is_config_pcr_baseline)))
            {
                DAI_MPL_LOG_ERROR(("DAI_MPL_DEVICE config read failed for DAI_CONFIG_PCR_BASELINE, stat=0X%08x", sysconf_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(sysconf_status = SYSTEMCONFIG_GetIntegerValue(dai_cfg_file_handle,
                                                                                   "DAI_DEVICE_CONFIG",
                                                                                   "CLOCK_USER_JITTER_IN_MS",
                                                                                   &f_config.clock_user_jitter_in_ms)))
            {
                DAI_MPL_LOG_ERROR(("DAI_MPL_DEVICE config read failed for CLOCK_USER_JITTER_IN_MS, stat=0X%08x", sysconf_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(sysconf_status = SYSTEMCONFIG_GetBooleanValue(dai_cfg_file_handle,
                                                                                   "DAI_DEVICE_CONFIG",
                                                                                   "DAI_CONFIG_DYNAMIC_BASELINE",
                                                                                   &f_config.dyanmic_baseline_enabled)))
            {
                DAI_MPL_LOG_ERROR(("DAI_MPL_DEVICE config read failed for DAI_CONFIG_DYNAMIC_BASELINE, stat=0X%08x", sysconf_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(sysconf_status = SYSTEMCONFIG_GetBooleanValue(dai_cfg_file_handle,
                                                                                   "DAI_DEVICE_CONFIG",
                                                                                   "DAI_CONFIG_AUDIO_DECODER_BASELINE",
                                                                                   &f_config.is_audio_decoder_clock_source)))
            {
                DAI_MPL_LOG_ERROR(("DAI_MPL_DEVICE config read failed for DAI_CONFIG_AUDIO_DECODER_BASELINE, stat=0X%08x", sysconf_status));
            }

            DAI_MPL_LOG_MIL(("DAI_DEVICE_CONFIG.DAI_CONFIG_DESCRAMBLER_IN_PLAYBACK_CHAIN %d, "
                            "DAI_DEVICE_CONFIG.DAI_CONFIG_PCR_BASELINE %d, "
                            "DAI_DEVICE_CONFIG.CLOCK_USER_JITTER_IN_MS %u, "
                            "DAI_DEVICE_CONFIG.DAI_CONFIG_DYNAMIC_BASELINE %d, "
                            "DAI_DEVICE_CONFIG.DAI_CONFIG_AUDIO_DECODER_BASELINE %d",
                            f_config.is_descrambler_config_in_playback,
                            f_config.is_config_pcr_baseline,
                            f_config.clock_user_jitter_in_ms,
                            f_config.dyanmic_baseline_enabled,
                            f_config.is_audio_decoder_clock_source));

            sysconf_status = SYSTEMCONFIG_CloseFile(dai_cfg_file_handle);
            if (!SYSTEM_STATUS_IS_OK(sysconf_status))
            {
                status = DAI_SDK_MPL_STATUS_FAILURE;
                DAI_MPL_LOG_ERROR(("Could not close config file, status=0X%08x", sysconf_status));
            }
            else
            {
                status = DAI_SDK_MPL_STATUS_OK;
            }
        }
    }

    return status;
}

/*----------------------------------------------------------------------------*/
static unsigned long DaiMpl_Os_GetPageSize(void)
{
    long page_size = 0;

    /* @@@@@@ Copied from Mediastreamer ms_port_posix_common.c file @@@@@@ */

#ifndef _SC_PAGE_SIZE
    /* if there is no _SC_PAGE_SIZE defined, there is also no sysconf defined.
     * @todo not sure what is PAGESIZE. was taken from old define in ms_utils.h
     */
    page_size = (unsigned long)PAGESIZE;
#else /* _SC_PAGE_SIZE */
    page_size = sysconf((int)_SC_PAGE_SIZE);

    if (page_size < 0)
    {
        page_size = 1;
    }
#endif /* _SC_PAGE_SIZE */

    return (unsigned long)page_size;
}

/*----------------------------------------------------------------------------*/
static MDM_DEVICE_TYPE DaiMpl_ConvertToMdmDevType(_in_ E_DAI_MPL_DEVICE_TYPE mpl_dev_type)
/*!<
  \Description: Converts DAI device type to CORE MDM device type.
  \Parameters:
  \- dev_type : E_DAI_MPL_DEVICE_TYPE to convert
  \Returns: MDM_DEVICE_TYPE corresponding to given E_DAI_MPL_DEVICE_TYPE
  \*--------------------------------------------------------------------------*/
{
    DAI_MPL_DECLARE_FUNCTION("DaiMpl_ConvertToMdmDevType");

    switch (mpl_dev_type)
    {
        case E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER:
            return MDM_DEVICE_VIDEO_DECODER;
        case E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER:
            return MDM_DEVICE_AUDIO_DECODER;
        case E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT:
            return MDM_DEVICE_DEMUX_OUTPUT;
        case E_DAI_MPL_DEVICE_TYPE_DECODER_DEMUX_INPUT:
            return MDM_DEVICE_DEMUX_CHUNK_INPUT;
        default:
            DAI_MPL_LOG_ERROR(("Unhandled device type %d", mpl_dev_type));
            return MDM_DEVICE_UNKNOWN;
    }
}

#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
/*----------------------------------------------------------------------------*/
static const char* Iris_Mpl_Live_DevTypeToStr(_in_ E_DAI_MPL_DEVICE_TYPE mpl_dev_type)
/*!<
  \Description: Converts DAI device type to string.
  \Parameters:
  \- dev_type : E_DAI_MPL_DEVICE_TYPE to convert
  \Returns: string representation corresponding to given E_DAI_MPL_DEVICE_TYPE
  \*--------------------------------------------------------------------------*/
{
    DAI_MPL_DECLARE_FUNCTION("Iris_Mpl_Live_DevTypeToStr");

    switch (mpl_dev_type)
    {
        case E_DAI_MPL_DEVICE_TYPE_UNDEF:
            return "UNDEF";
        case E_DAI_MPL_DEVICE_TYPE_VIDEO_ESFILTER:
            return "VIDEO_ESFILTER";
        case E_DAI_MPL_DEVICE_TYPE_AUDIO_ESFILTER:
            return "AUDIO_ESFILTER";
        case E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER:
            return "VIDEO_DECODER";
        case E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER:
            return "AUDIO_DECODER";
        case E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT:
            return "TUNER_DEMUX_OUTPUT";
        case E_DAI_MPL_DEVICE_TYPE_DECODER_DEMUX_INPUT:
            return "DECODER_DEMUX_INPUT";
        case E_DAI_MPL_DEVICE_TYPE_LAST:
            return "LAST";
    }

    DAI_MPL_LOG_ERROR(("Unknown E_DAI_MPL_DEVICE_TYPE %d", mpl_dev_type));
    return "UNKNOWN";
}
#endif
