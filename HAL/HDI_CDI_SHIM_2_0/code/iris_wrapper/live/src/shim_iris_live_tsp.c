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
*  Project Name        : IRIS SHIM IMPLEMENTATION
*  Task/Module Name    : SHIM_IRIS_WRAPPER
*  File Name           : shim_iris_live_swtsp.c
*  Author              : Karthikeyan
*  Originated          :
*
*  Description         : Implementation of IRIS-MPL-LIVE SWTSP MPL layer.
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */

#include "shim_iris_live_tsp.h"
#include "shim_iris_live_priv.h"

#include "shim_dmx_interface.h"
#include "shim_decoder.h"
#include "shim_videodecoder.h"
#include "shim_audiodecoder.h"
#include "shim_clocksync.h"
#include "shim_debug.h"
#include "shim_dmx_priv.h"

#include "demuxchunkinput.h"
#include "systemconfig.h"


/* SHIM is responsible to set the buffer size to driver and DAI MPL is resposible to mmap/unmap the driver buffer
 * and share buffer params to dai-sdk-core. So ensure both SHIM and MPL using same buffer params.
 * Buffer size should be MPEG TS packet size 188 bytes multiple.

 * Below buffer size values are common for all SWTSP enabled platform. */
#define SHIM_DAI_SDK_TUNER_DEMUXOUT_BUFFER_SIZE     (2068000) /* Bytes */
#define SHIM_DAI_SDK_DECODER_DEMUXIN_BUFFER_SIZE    (1128000) /* Bytes */
#define IRIS_LIVE_INVALID_FD                        (-1)


typedef struct _SHIM_DAI_SWTSP_CONFIG_PARAM
{
    bool     is_config_descrambler_in_pb_chain; /* whether configure the descrambler in playback chain or record chain */
    SHIM_CLOCKSYNC_SOURCE clocksync_source;     /* selected clocksync source for the DAI service  */
    bool     is_avoid_dolby_plus_config;        /* whether configure the dolby plus audio support or not */
    bool     dynamic_baseline_enabled;
}SHIM_DAI_SWTSP_CONFIG_PARAM;

typedef struct {
    uint32_t chunk_ip_max_queue_size;
    uint32_t chunk_ip_required_alignment;
    uint32_t chunk_ip_max_buffer_size;
} CHUNK_CONFIG_INFO;

typedef struct _SHIM_DAI_SDK_CONFIGURED_PID_INFO{
    int pid;
    HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE pid_type;
}SHIM_DAI_SDK_CONFIGURED_PID_INFO;

typedef struct _SHIM_DAI_SDK_SWTSP_PARAM
{
    CHUNK_CONFIG_INFO chunk_config_info;
    int      tuner_dmxout_fd;
    int      tuner_dmx_remux_fd;
    int      decoder_dmx_chunkinput_fd;
    SHIM_DAI_SDK_CONFIGURED_PID_INFO configured_pid_info[HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_LAST]; /* configured pids list in remux device */
    int      remux_config_pid_count;            /* remux configured pids count */
    int      configured_emm_pid;                /* emm pid which is configured in remux device */
    DEVICE_NO  reserved_vdemux_for_live_via_swtsp;
}SHIM_DAI_SDK_SWTSP_PARAM;

static SHIM_DAI_SDK_SWTSP_PARAM f_swtsp_param = { 0 };
static SHIM_DAI_SWTSP_CONFIG_PARAM f_dai_tsp_config_param = {0};
static int                 f_rec_tschannel_no = 0;
static int                 f_rec_dmx_group_no = 0;

static bool shim_iris_IsPidConfiguredInRecordChain (UBYTE pid_type);
static HDI_STATUS shim_iris_RoutePlaybackChain (DEVICE_NO vdemux_id,
                                              XCONNECTION xconnection);
static HDI_STATUS shim_iris_UnrouteLive (DEVICE_NO play_demux_device,
                                                DEVICE_NO record_demux_device,
                                                XCONNECTION xconnection);
static HDI_STATUS shim_iris_RouteLive(DEVICE_NO vdemux_id,
                                             XCONNECTION xconnection);
static  HDI_STATUS shim_iris_GetChunkInputCaps(int chunk_input_dev_fd);
static BOOLEAN shim_iris_IsPIDConfiguredInRemux (int tpid,
                                                 HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE pid_type);
static bool shim_iris_IsDolbyAudioType (UBYTE audio_type);
static HDI_STATUS shim_iris_PrepareLiveChain (XCONNECTION xconnection,
                                       uint32_t *p_chunk_ip_max_queue_size,
                                       uint32_t *p_chunk_ip_alignment,
                                       uint32_t *p_chunk_ip_max_buffer_size);

static HDI_STATUS shim_iris_UnroutePlaybackChain (XCONNECTION xconnection);

static int shim_iris_GetDeviceFDByType (MDM_DEVICE_TYPE device_type,
                                        int *p_dev_fd,
                                        uint8_t **p_device_mmap_buff);
static HDI_STATUS shim_iris_RemoveRecordTpid (void);
static HDI_STATUS shim_iris_ConfigureDecoderDmxIn (void);
static HDI_STATUS shim_iris_ConfigureTunerDmxOut (void);
static SHIM_DMX_STATUS shim_iris_CloseReservedPlaybackTschannel( int virtual_dmx_no,XCONNECTION xconn);

extern HDI_STATUS shim_record_device_open(DEVICE_NO vdemux_id,
                                   bool is_remux_reuse,
                                   bool use_cmchannel_lower_path);

extern HDI_STATUS shim_record_device_prepare(DEVICE_NO vdemux_id);
extern int SHIM_GetFreeChunkInputByTschannel( int demux_group, int tschannel_no );
extern HDI_STATUS shim_deallocate_record_device(DEVICE_NO demux_no);
extern HDI_STATUS shim_remux_release(int tschannel_no, int dmx_group_no);
extern HDI_STATUS shim_config_remux_tpid(DEVICE_NO device_no,uint32_t tpid);
extern HDI_STATUS SHIM_SetUserClockSyncJitterValue( int devno, uint32_t ClockJitter);

void SHIM_Iris_GetPreferredDaiClockSyncSource(XCONNECTION xconnection,
                                              SHIM_CLOCKSYNC_SOURCE *p_preferred_clock_source);
void SHIM_Iris_SwitchPreferredDaiClockSyncSource(XCONNECTION xconnection,
                                                 UBYTE audio_type,
                                                 SHIM_CLOCKSYNC_SOURCE *p_selected_clock_source,
                                                 SHIM_CLOCKSYNC_SOURCE *p_preferred_clock_source);

/* ========================================================================= */
/*                         SHIM IRIS DATA API FUNCTIONS                        */
/* ========================================================================= */


/*************************************************************************************************/
/*  FUNCTION    :   shim_iris_UnroutePlaybackChain()                                               */
/*  DESCRIPTION :   Release and close playback chain for swtsp                                   */
/*  INPUTS      :   xconnection - xconnection id                                                 */
/*  OUTPUTS     :                                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static HDI_STATUS shim_iris_UnroutePlaybackChain (XCONNECTION xconnection)
{
    HDI_STATUS retstatus = OK;
    DEVICE_NO             vdemux_no;
    PRODUCER_DEV_TYPE     x_prod_type;
    DEVICE_NO             x_prod_dev_no;
    CONSUMER_DEV_TYPE     x_cons_type;
    DEVICE_NO             x_cons_dev_no;

    retstatus = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                      &x_cons_type, &x_cons_dev_no);
    if (retstatus != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "COREResolveXconnectionXt returned %u", retstatus);
    }

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);

    retstatus = shim_iris_UnrouteLive(SHIM_GetReservedDemuxForLiveViaSWTSP(), vdemux_no, xconnection);
    if (retstatus != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "shim_iris_UnrouteLive returned %u", retstatus);
    }

    f_swtsp_param.chunk_config_info.chunk_ip_max_queue_size = 0;
    f_swtsp_param.chunk_config_info.chunk_ip_required_alignment = 0;
    f_swtsp_param.chunk_config_info.chunk_ip_max_buffer_size = 0;
    return retstatus;
}

/*************************************************************************************************/
/*  FUNCTION    :   shim_iris_RouteLive()                                                        */
/*  DESCRIPTION :   open and configure playback chain for swtsp                                  */
/*  INPUTS      :   xconnection - xconnection id                                                 */
/*                  vdemux_id - demux instance                                                   */
/*  OUTPUTS     :                                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static HDI_STATUS shim_iris_RouteLive(DEVICE_NO vdemux_id, XCONNECTION xconnection)
{
    HDI_STATUS retval = OK;

    if( (retval = shim_record_device_open(vdemux_id, FALSE, TRUE))!= NOT_OK)
    {
        PVR_DBG(FEATURE_PVR_RECORD, SHIM_LOG_DEBUG_LOW, "Record device open is successfull");
    }
    else
    {
        PVR_DBG(FEATURE_PVR_RECORD, SHIM_LOG_ERROR, "Record device open not successfull");
    }

    if( shim_iris_RoutePlaybackChain(SHIM_GetReservedDemuxForLiveViaSWTSP(),
                                   xconnection) != OK )
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "shim_iris_RoutePlaybackChain failed");
    }

    if( (retval = shim_record_device_prepare(vdemux_id))!= NOT_OK)
    {
        PVR_DBG(FEATURE_PVR_RECORD, SHIM_LOG_DEBUG_LOW, "SWTSP Record device configure is successful");
    }
    else
    {
        PVR_DBG(FEATURE_PVR_RECORD, SHIM_LOG_ERROR, "SWTSP Record device configure is not successful");
    }

    return retval;
}

/*************************************************************************************************/
/*  FUNCTION    :   shim_iris_RoutePlaybackChain()                                               */
/*  DESCRIPTION :   open and configure playback chain for swtsp                                  */
/*  INPUTS      :   xconnection - xconnection id                                                 */
/*                  vdemux_id - demux instance                                                   */
/*  OUTPUTS     :                                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static HDI_STATUS shim_iris_RoutePlaybackChain(DEVICE_NO vdemux_id,
                                           XCONNECTION xconnection)
{
    int                 tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL  *tschannel = NULL;
    char device_path[NDS_MAX_DEV_LENGTH] = { 0 };
    int  result = OK;
    HDI_STATUS retval = OK;

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_ENTRY, "DEVICE_CHAIN Reserved rb  vdemux_id    = %d"
                      "xconnection  = %d\n",
                       vdemux_id, xconnection);

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_id);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_id, tschannel_no, dmx_group_no);

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    /* We don' t need any semaphore protection because,
     * the route and unroute fuctions are called on
     * the same thread context
     */
    tschannel = (shim_vdmx[dmx_group_no].ts_channel + tschannel_no);


    if(!(tschannel->hdi_caps_mask & (DMCX_HDPLAYBACK)))
    {
        DMX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Returning HARWARE_RESTRICTION");
        retval = HARDWARE_RESTRICTION;
    }
    else
    {
            char        chunk_path[NDS_MAX_DEV_LENGTH];
            DeviceName  source;
            int chunkinput_index = -1;


            chunkinput_index = SHIM_GetFreeChunkInputByTschannel(dmx_group_no, tschannel_no);

            if (-1 != chunkinput_index)
            {
                sprintf(chunk_path, "%s%d%s%d", DEMUX_DEVICE_NAME, dmx_group_no, CHUNK_INPUT
                    , shim_vdmx[dmx_group_no].chunk_input_device[chunkinput_index].chunk_input_hardware_id);

                shim_vdmx[dmx_group_no].ts_channel[tschannel_no].chunk_input_hw_id = shim_vdmx[dmx_group_no].chunk_input_device[chunkinput_index].chunk_input_hardware_id;
            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,
                    "Failed to get free chunkinput for xconnection:%d dmx_group_no:%d tschannel_no:%d ",xconnection,dmx_group_no,tschannel_no );
                retval = NOT_OK;
            }

        if (0 != (result = iMDM_DEVICE_ResolveNameByXcon (xconnection, MDM_DEVICE_DEMUX_OUTPUT, device_path)))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "iMDM_DEVICE_ResolveNameByXcon failed");
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, "Demux Output device_path %s", device_path);

            f_swtsp_param.tuner_dmxout_fd = DEMUX_OPEN (device_path, O_RDWR);
            if (f_swtsp_param.tuner_dmxout_fd == IRIS_LIVE_INVALID_FD)
            {
                result = NOT_OK;
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "TUNER_DMXOUT: Device open failed");
            }
        }

        if (0 != (result = iMDM_DEVICE_ResolveNameByXcon (xconnection, MDM_DEVICE_DEMUX_REMUX, device_path)))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "iMDM_DEVICE_ResolveNameByXcon failed");
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, "Muxer device_path %s", device_path);

            /* Remux device opened in shim_record_device_open itself, This extra call to
             * iCDIP_open api will reference count and get remux fd of already opened
             * remux device. To avoid extern fd this extra call is used
             */
            f_swtsp_param.tuner_dmx_remux_fd = MUXER_OPEN (device_path, O_RDWR);
            if (f_swtsp_param.tuner_dmx_remux_fd == IRIS_LIVE_INVALID_FD)
            {
                result = NOT_OK;
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DEMUX_REMUX: device open failed");
            }
        }

        if (0 != (result = iMDM_DEVICE_ResolveNameByXcon (xconnection, MDM_DEVICE_DEMUX_CHUNK_INPUT, device_path)))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "iMDM_DEVICE_ResolveNameByXcon failed");
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, "Chunk Input device_path %s", device_path);

            f_swtsp_param.decoder_dmx_chunkinput_fd = DEMUX_OPEN (device_path, O_RDWR);
            if (f_swtsp_param.decoder_dmx_chunkinput_fd == IRIS_LIVE_INVALID_FD)
            {
                result = NOT_OK;
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DEMUX_CHUNKINPUT: device open failed");
            }
            else
            {
                if( OK != shim_iris_GetChunkInputCaps(f_swtsp_param.decoder_dmx_chunkinput_fd))
                {
                    memset(&f_swtsp_param.chunk_config_info, 0x00, sizeof(CHUNK_CONFIG_INFO));
                    DEMUX_DBG (FEATURE_DMX_CONFIG,DMX_ERR, " shim_iris_GetChunkInputCaps failed fd{%d} "
                                                           , f_swtsp_param.decoder_dmx_chunkinput_fd);
                }
            }
        }

        if (OK == result)
        {
            if (OK != (result = shim_iris_ConfigureTunerDmxOut ()))
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "shim_iris_ConfigureTunerDmxOut Failed");
            }

            if (OK != (result = shim_iris_ConfigureDecoderDmxIn ()))
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "shim_iris_ConfigureTunerDmxOut Failed");
            }
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DAI_SDK SWTSP Device open Failed");
        }

            /* Open and attach the ts channel */
            source.name     = chunk_path;
            /* device name length should be  passed always including null character as per CDI spec*/
            source.length   = strlen(chunk_path) + 1;

            if(dmx_tschannel_open_attach(dmx_group_no, tschannel_no, xconnection, DEMUX_TS_MODE_MPEG,
                                           &source) != SHIM_DMX_OK)
            {
                DMX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
                retval = NOT_OK;
            }
       }

    return retval;
}

/*************************************************************************************************/
/*  FUNCTION    :   shim_iris_IsPidConfiguredInRecordChain()                                    */
/*  DESCRIPTION :   Check whether given pid is need to configure in REMUX                        */
/*                  device for not to record it.                                                 */
/*  INPUTS      :   pid_type - type of pid                                                       */
/*  OUTPUTS     :   None                                                                         */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static bool shim_iris_IsPidConfiguredInRecordChain(UBYTE pid_type)
{
    switch (pid_type)
    {
#ifdef SHIM_CONFIG_NEW_STREAM_TYPES_SUPPORT
        case ESD_VIDEO:
        case ESD_VIDEO_HD:
        case ESD_VIDEO_MPEG1:
        /* Private ESD types */
        case ESD_VIDEO_VC1:
        case ESD_VIDEO_SO_SPARK:
        case ESD_VIDEO_ON2_VP6:
        case ESD_VIDEO_YUV422:
        case ESD_VIDEO_YUV420:
        case ESD_VIDEO_MPEG4:
        case ESD_VIDEO_MPEG4_HD:
        case ESD_VIDEO_MPEG4_P2:
        case ESD_VIDEO_HEVC:
        /* Private Audio stream types */
        case ESD_AUDIO_DTS:
        case ESD_AUDIO_DOLBY_TRUE_HD:
        case ESD_AUDIO_WMA9:
        case ESD_AUDIO_WMA_PRO:
        case ESD_AUDIO_FLAC:
        case ESD_AUDIO_VORBIS:
        /* Standard audio stream type */
        case ESD_AUDIO:
        case ESD_AUDIO_AC3:
        case ESD_AUDIO_DOLBY_PLUS:
        case ESD_AUDIO_MPEG4:
        case ESD_AUDIO_MPEG4_HE_AAC:
        case ESD_AUDIO_MPEG4_HE_AAC_V2:
        case ESD_AUDIO_MPEG2_AAC:
#else
        case ESD_VIDEO:
        case ESD_VIDEO_HD:
        case ESD_VIDEO_MPEG4:
        case ESD_VIDEO_MPEG4_HD:
        case ESD_VIDEO_HEVC:
        case ESD_AUDIO:
        case ESD_AUDIO_AC3:
        case ESD_AUDIO_DOLBY_PLUS:
        case ESD_AUDIO_MPEG4:
        case ESD_AUDIO_MPEG4_HE_AAC:
        case ESD_AUDIO_MPEG4_HE_AAC_V2:
        case ESD_AUDIO_MPEG2_AAC:
#endif /* SHIM_CONFIG_NEW_STREAM_TYPES_SUPPORT */

#ifdef IRIS_LIVE_SWTSP_CLOCKFILTER_CONFIG_IN_PLAYBACK_TSCHANNEL
        case ESD_PCR:
#endif /* IRIS_LIVE_SWTSP_CLOCKFILTER_CONFIG_IN_PLAYBACK_TSCHANNEL */
            return TRUE;

        /* We only need to add TELETEXT PID in REMUX if descrambler attached to
           Playback chain (DECODER DEMUX) */
        case ESD_TELETEXT:
            return SHIM_SwtspGetConfigDescramblerInPlaybackChain();

        default:
            return FALSE;
    }
}

/*************************************************************************************************/
/*  FUNCTION    :   shim_iris_RemoveRecordTpid ()                                                */
/*  DESCRIPTION :   Remove configured tpid in remux device                                       */
/*  INPUTS      :   None                                                                         */
/*  OUTPUTS     :   None                                                                         */
/*  NOTES       :   None                                                                         */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static HDI_STATUS shim_iris_RemoveRecordTpid (void)
{
    HDI_STATUS result = OK;
    int loop = 0;
    int tpid = 0;
    int rv = -1;

    if (TRUE == SHIM_SwtspGetConfigDescramblerInPlaybackChain())
    {
        if (IRIS_LIVE_INVALID_FD != f_swtsp_param.tuner_dmx_remux_fd)
        {
            for (loop = 0; loop < HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_LAST; loop ++)
            {
                tpid = f_swtsp_param.configured_pid_info[loop].pid;

                if (tpid != 0)
                {
                    if ((rv = REMUX_IOCTL (f_swtsp_param.tuner_dmx_remux_fd, DEMUX_REMUX_REMOVE_TPID, &tpid)) == -1)
                    {
                        REMUX_DBG (ALL_FEATURES, LOG_ERROR, "IOCTL DEMUX_REMUX_REMOVE_TPID failed for PID %d, errno %d", tpid, errno);
                        result = NOT_OK;
                    }
                }

                /* reset to 0, irrespective of ioctl return status */
                f_swtsp_param.configured_pid_info[loop].pid = 0 ;
                f_swtsp_param.configured_pid_info[loop].pid_type = HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_INVALID;
            }

            f_swtsp_param.remux_config_pid_count = 0;
        }
        else
        {
            REMUX_DBG (ALL_FEATURES, LOG_ERROR, "tuner_dmx_remux_fd is invalid");
            result = NOT_OK;
        }
    }

    return result;
}

/*************************************************************************************************/
/*  FUNCTION    :   shim_iris_GetDeviceFDByType()                                                */
/*  DESCRIPTION :   return the fd and mmaped buffer for requested device type .                  */
/*  INPUTS      :                                                                                */
/*  OUTPUTS     :   device id and mmapped buffer address                                         */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static int shim_iris_GetDeviceFDByType (MDM_DEVICE_TYPE device_type, int *p_dev_fd, uint8_t **p_device_mmap_buff)
{
    int ret_stat = OK;

    switch (device_type)
    {
        case MDM_DEVICE_DEMUX_OUTPUT:
        {
            if (f_swtsp_param.tuner_dmxout_fd != IRIS_LIVE_INVALID_FD)
            {
                *p_dev_fd = f_swtsp_param.tuner_dmxout_fd;
                *p_device_mmap_buff = NULL;
            }
            else
            {
                ret_stat = NOT_OK;
                *p_dev_fd = IRIS_LIVE_INVALID_FD;
                *p_device_mmap_buff = NULL;
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "TUNER_DMXOUT: Device Not Opened");
            }
            break;
        }

        case MDM_DEVICE_DEMUX_REMUX:
        {
            if (f_swtsp_param.tuner_dmx_remux_fd != IRIS_LIVE_INVALID_FD)
            {
                *p_dev_fd = f_swtsp_param.tuner_dmx_remux_fd;
            }
            else
            {
                ret_stat = NOT_OK;
                *p_dev_fd = IRIS_LIVE_INVALID_FD;
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DEMUX_REMUX: Device Not Opened");
            }
            break;
        }

        case MDM_DEVICE_DEMUX_CHUNK_INPUT:
        {
            if (f_swtsp_param.decoder_dmx_chunkinput_fd != IRIS_LIVE_INVALID_FD)
            {
                *p_dev_fd = f_swtsp_param.decoder_dmx_chunkinput_fd;
                *p_device_mmap_buff = NULL;
            }
            else
            {
                ret_stat = NOT_OK;
                *p_dev_fd = IRIS_LIVE_INVALID_FD;
                *p_device_mmap_buff = NULL;
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "CHUNK_INPUT: Device Not Opened");
            }
            break;
        }

        default:
            ret_stat = NOT_OK;
            break;
    }

    return ret_stat;
}

/*************************************************************************************************/
/*  FUNCTION    :   shim_iris_PrepareLiveChain()                                                 */
/*  DESCRIPTION :   Prepare playback chain for swtsp                                             */
/*  INPUTS      :   xconnection - xconnection id                                                 */
/*  OUTPUTS     :                                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static HDI_STATUS shim_iris_PrepareLiveChain (XCONNECTION xconnection,
                                       uint32_t *p_chunk_ip_max_queue_size,
                                       uint32_t *p_chunk_ip_alignment,
                                       uint32_t *p_chunk_ip_max_buffer_size)
{
    HDI_STATUS        retval = OK;
    DEVICE_NO         vdemux_no;
    PRODUCER_DEV_TYPE x_prod_type;
    DEVICE_NO         x_prod_dev_no;
    CONSUMER_DEV_TYPE x_cons_type;
    DEVICE_NO         x_cons_dev_no;

    retval = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                      &x_cons_type, &x_cons_dev_no);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "COREResolveXconnectionXt returned %u", retval);
    }

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);

    retval = shim_iris_RouteLive(vdemux_no, xconnection);
    if (OK != retval)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR,
                  "shim_iris_RouteLive() failed retval %u", retval);

        return retval;
    }

    *p_chunk_ip_max_buffer_size = f_swtsp_param.chunk_config_info.chunk_ip_max_buffer_size;
    *p_chunk_ip_max_queue_size = f_swtsp_param.chunk_config_info.chunk_ip_max_queue_size;
    *p_chunk_ip_alignment = f_swtsp_param.chunk_config_info.chunk_ip_required_alignment;
    return retval;
}

/*************************************************************************************************/
/*  FUNCTION    :   shim_iris_UnrouteLive()                                               */
/*  DESCRIPTION :   Unroute the playback TS channel and record device                            */
/*  INPUTS      :                                                                                */
/*  OUTPUTS     :   None.                                                                        */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static HDI_STATUS shim_iris_UnrouteLive(DEVICE_NO play_demux_device,
                                        DEVICE_NO record_demux_device,
                                        XCONNECTION xconnection )
{
    HDI_STATUS                      retval = OK;
    int                             dmx_group_no=0;
    int                             tschannel_no=0;

    /* record device */
    VALIDATE_DMX_TSCHANNEL_NO(record_demux_device);

    DMX_MAIN_FORMULATE_TSCHANNEL_NO(record_demux_device, tschannel_no, dmx_group_no);

    VALIDATE_DMX_GROUP(dmx_group_no);
    VALIDATE_DMX_TSCHANNEL_NO(tschannel_no);

    /* Release SWTSP related live record resources here. Depends on demux device no,
    * differentiate the record and playback demux device chain connection which is used for live.
    * so only remux device which is used to record the live will be freed and available for next allocation.
    */
    if ((retval = shim_deallocate_record_device(record_demux_device)) != NOT_OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, "SWTSP - Live Record device deallocate is successfull");
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "SWTSP - Live Record device deallocate is failed");
    }

    retval = DEMUX_CLOSE (f_swtsp_param.decoder_dmx_chunkinput_fd);
    if (-1 == retval)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "close of chunkinput device returned %u", retval);
    }

    /* Remux close is handled in shim_deallocate_record_device
     * Extra remux close to clear reference count of extra remux
     * opened for to get remux fd
     */
    f_swtsp_param.decoder_dmx_chunkinput_fd = IRIS_LIVE_INVALID_FD;
    retval = REMUX_CLOSE (f_swtsp_param.tuner_dmx_remux_fd);
    if (-1 == retval)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "close of remux device returned %u", retval);
    }

    f_swtsp_param.tuner_dmx_remux_fd      = IRIS_LIVE_INVALID_FD;
    retval = DEMUX_CLOSE (f_swtsp_param.tuner_dmxout_fd);
    if ( -1 == retval)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "close of demux output device returned %u", retval);
    }
    f_swtsp_param.tuner_dmxout_fd         = IRIS_LIVE_INVALID_FD;

    retval = shim_remux_release (tschannel_no, dmx_group_no);
    if (OK != retval)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"shim_remux_release failed. tschannel_no:%d dmx_group_no:%d", tschannel_no, dmx_group_no);
    }
     /* playback device */
     /* Release SWTSP related live playback resources here. Depends on demux device no,
       * differentiate the record and playback demux device chain connection which is used for live.
       * so only chunk input device which is used to playback the live will be freed and available for next allocation.
       */
     if(shim_iris_CloseReservedPlaybackTschannel(play_demux_device, xconnection) != SHIM_DMX_OK)
     {
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Error returned from dmx_tschannel_close");
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
         retval = NOT_OK;
     }
     else
     {
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "Demux unroute live via swtsp success");
     }

    return retval;
}

/*************************************************************************************************/
/*  FUNCTION    :   shim_iris_ConfigureTunerDmxOut()                                             */
/*  DESCRIPTION :   Configure the Demux output device.                                           */
/*  INPUTS      :                                                                                */
/*  OUTPUTS     :   None.                                                                        */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static HDI_STATUS shim_iris_ConfigureTunerDmxOut (void)
{
    HDI_STATUS result = OK;
#ifdef ENABLE_LP64_SUPPORT
    intptr_t   tuner_dmxout_buffer_size = 0;
#else
    int        tuner_dmxout_buffer_size = 0;
#endif /* ENABLE_LP64_SUPPORT */

    tuner_dmxout_buffer_size = SHIM_DAI_SDK_TUNER_DEMUXOUT_BUFFER_SIZE;
    /* set the demux output buffer size */
    if ((DEMUX_CONFIG_IOCTL (f_swtsp_param.tuner_dmxout_fd, DEMUX_SET_BUFFER_SIZE, &tuner_dmxout_buffer_size)) < 0)
    {
        result = NOT_OK;
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "TUNER_DMXOUT: DEMUX_SET_BUFFER_SIZE Failed");
    }

    return result;
}

/*************************************************************************************************/
/*  FUNCTION    :   shim_iris_ConfigureDecoderDmxIn()                                            */
/*  DESCRIPTION :   Configure the Chunk input device.                                            */
/*  INPUTS      :                                                                                */
/*  OUTPUTS     :   None                                                                         */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static HDI_STATUS shim_iris_ConfigureDecoderDmxIn (void)
{
    HDI_STATUS result = OK;
#ifdef ENABLE_LP64_SUPPORT
    size_t       decoder_dmxin_buffer_size = 0;
#else
    unsigned int decoder_dmxin_buffer_size = 0;
#endif /* ENABLE_LP64_SUPPORT */

    decoder_dmxin_buffer_size = SHIM_DAI_SDK_DECODER_DEMUXIN_BUFFER_SIZE;
    /* set the demux chunk input buffer size */
    if ((DEMUX_CONFIG_IOCTL (f_swtsp_param.decoder_dmx_chunkinput_fd, DEMUX_SET_BUFFER_SIZE, &decoder_dmxin_buffer_size)) < 0)
    {
        result = NOT_OK;
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DECODER_DMXIN: DEMUX_SET_BUFFER_SIZE Failed");
    }

    return result;
}

/*************************************************************************************************/
/*  FUNCTION    :   shim_iris_IsDolbyAudioType ()                                               */
/*  DESCRIPTION :   check whether audio encoding type is dolby or not                            */
/*  INPUTS      :   audio_type - requested audio type                                            */
/*  OUTPUTS     :   TRUE or FALSE                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static bool shim_iris_IsDolbyAudioType (UBYTE audio_type)
{
    bool is_dolby_audio = FALSE;

    if ((ESD_AUDIO_AC3 == audio_type) || (ESD_AUDIO_DOLBY_PLUS == audio_type))
    {
        is_dolby_audio = TRUE;
    }

    return is_dolby_audio;
}

/*************************************************************************************************/
/*  FUNCTION    :   shim_iris_GetChunkInputCaps ()                                               */
/*  DESCRIPTION :   Get chunk input connectable ts channel                                       */
/*  INPUTS      :   chunk_input_dev_fd - chunk input fd                                          */
/*  OUTPUTS     :   status                                                                       */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static  HDI_STATUS shim_iris_GetChunkInputCaps( int chunk_input_dev_fd )
{
    uint32_t chunk_input_caps_version;
    DemuxChunkinputCapsEx chunk_input_caps_ex;
    DemuxChunkinputCapsV0 caps_v0;
    DemuxChunkinputCapsV1 caps_v1;
    DemuxChunkinputCapsV2 caps_v2;
    DemuxChunkinputCapsV3 caps_v3; /* from cdi issue8:
    contains smooth rewind and tpid monitoring */
    DemuxChunkinputCapsV4 caps_v4;

    /* buffer size max is supported only for DEMUX_CHUNKINPUT_CAP_V4 */
    f_swtsp_param.chunk_config_info.chunk_ip_max_buffer_size = 0;

    /* get the max entries in queue and the required alignment */
    if (DEMUX_CONFIG_IOCTL(chunk_input_dev_fd, DEMUX_CHUNKINPUT_GET_CAPS_EX_VERSIONS, &chunk_input_caps_version) < 0)
    {
        DEMUX_DBG (FEATURE_DMX_CONFIG,DMX_ERR, " DEMUX_CHUNKINPUT_GET_CAPS_EX_VERSIONS failed =%d ", chunk_input_caps_version);
        return NOT_OK;
    }

    /* according to the fill chunk input caps version, fill the structure to be passed
    to DEMUX_CHUNKINPUT_GET_CAPS_EX */
    if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V4)
    {
        chunk_input_caps_ex.version = DEMUX_CHUNKINPUT_CAP_V4;
        chunk_input_caps_ex.capability = (void*)&caps_v4;
        chunk_input_caps_ex.capabilitySize = sizeof(caps_v4);
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V3)
    {
        chunk_input_caps_ex.version = DEMUX_CHUNKINPUT_CAP_V3;
        chunk_input_caps_ex.capability = (void*)&caps_v3;
        chunk_input_caps_ex.capabilitySize = sizeof(caps_v3);
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V2)
    {
        chunk_input_caps_ex.version = DEMUX_CHUNKINPUT_CAP_V2;
        chunk_input_caps_ex.capability = (void*)&caps_v2;
        chunk_input_caps_ex.capabilitySize = sizeof(caps_v2);
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V1)
    {
        chunk_input_caps_ex.version = DEMUX_CHUNKINPUT_CAP_V1;
        chunk_input_caps_ex.capability = &caps_v1;
        chunk_input_caps_ex.capabilitySize = sizeof(caps_v1);
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V0)
    {
        chunk_input_caps_ex.version = DEMUX_CHUNKINPUT_CAP_V0;
        chunk_input_caps_ex.capability = (void*)&caps_v0;
        chunk_input_caps_ex.capabilitySize = sizeof(caps_v0);
    }
    else
    {
        DEMUX_DBG (FEATURE_DMX_CONFIG,DMX_ERR, "unsupported chunk input caps version =%d ", chunk_input_caps_version);
        return NOT_OK;
    }

    /* Get the demux chunk input capabilities */
    if ((DEMUX_CONFIG_IOCTL(chunk_input_dev_fd, DEMUX_CHUNKINPUT_GET_CAPS_EX, &chunk_input_caps_ex)) < 0)
    {
        DEMUX_DBG (FEATURE_DMX_CONFIG,DMX_ERR, "Failed to get chunk input caps ex fd=%d ", chunk_input_dev_fd);
        return NOT_OK;
    }

    /* retrieve caps' info according to caps version */
    if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V4)
    {
        f_swtsp_param.chunk_config_info.chunk_ip_max_queue_size = caps_v4.numChunkQueueEntriesMax;
        f_swtsp_param.chunk_config_info.chunk_ip_required_alignment = caps_v4.chunkStartAlignment;
        f_swtsp_param.chunk_config_info.chunk_ip_max_buffer_size = caps_v4.bufferSizeMax;
    }

    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V3)
    {
        f_swtsp_param.chunk_config_info.chunk_ip_max_queue_size= caps_v3.numChunkQueueEntriesMax;
        f_swtsp_param.chunk_config_info.chunk_ip_required_alignment = caps_v3.chunkStartAlignment;
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V2)
    {
        f_swtsp_param.chunk_config_info.chunk_ip_max_queue_size = caps_v2.numChunkQueueEntriesMax;
        f_swtsp_param.chunk_config_info.chunk_ip_required_alignment = caps_v2.chunkStartAlignment;
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V1)
    {
        f_swtsp_param.chunk_config_info.chunk_ip_max_queue_size = caps_v1.numChunkQueueEntriesMax;
        f_swtsp_param.chunk_config_info.chunk_ip_required_alignment = caps_v1.chunkStartAlignment;
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V0)
    {
        f_swtsp_param.chunk_config_info.chunk_ip_max_queue_size = caps_v0.numChunkQueueEntriesMax;
        f_swtsp_param.chunk_config_info.chunk_ip_required_alignment = caps_v0.chunkStartAlignment;
    }
    else
    {
        DEMUX_DBG (FEATURE_DMX_CONFIG,DMX_ERR, "unsupported chunk input caps");
        return NOT_OK;
    }

    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MSG, "Chunk_info MaxQ{%u} Alignment{%u} Max Buf Size{%u}"
                                       ,f_swtsp_param.chunk_config_info.chunk_ip_max_queue_size
                                       , f_swtsp_param.chunk_config_info.chunk_ip_required_alignment
                                       ,f_swtsp_param.chunk_config_info.chunk_ip_max_buffer_size);

    return OK;
}

/*************************************************************************************************/
/*  FUNCTION    :   shim_iris_IsPIDConfiguredInRemux()                                          */
/*  DESCRIPTION :   Check the PID was already configured or not in Remux                         */
/*  INPUTS      :   tpid     - TS pid                                                            */
/*                  pid_type - type of the pid                                                   */
/*  OUTPUTS     :   TRUE or FALSE                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static BOOLEAN shim_iris_IsPIDConfiguredInRemux (int tpid,
                                                 HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE pid_type)
{
    int pid_index = 0;
    int is_same_pid_found = FALSE;

    if (TRUE == SHIM_SwtspGetConfigDescramblerInPlaybackChain())
    {
        for (pid_index = 0; pid_index < (int)HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_LAST; pid_index ++)
        {
            if (f_swtsp_param.configured_pid_info[pid_index].pid_type == pid_type)
            {
                /* same pid for same type */
                if (f_swtsp_param.configured_pid_info[pid_index].pid == tpid)
                {
                    is_same_pid_found = TRUE;
                    break;
                }
            }
        }
    }

    return is_same_pid_found;
}

/*************************************************************************************************/
/*  FUNCTION    :   shim_iris_CloseReservedPlaybackTschannel()                                */
/*  DESCRIPTION :   Check the PID was already configured or not in Remux                         */
/*  INPUTS      :   tpid     - TS pid                                                            */
/*                  pid_type - type of the pid                                                   */
/*  OUTPUTS     :   TRUE or FALSE                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static SHIM_DMX_STATUS shim_iris_CloseReservedPlaybackTschannel( int virtual_dmx_no,XCONNECTION xconn)
{
    int                             dmx_group_no=0;
    int                             tschannel_no=0;
    SHIM_DMX_TSCHANNEL  *tschannel   = NULL;
    UBYTE                         os_err       = -1;
    int                              retval;
    uint8_t                       tpidfilter_id = 0;

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY, "DEVICE_CHAIN virtual_demux_no= %d", virtual_dmx_no);

    VALIDATE_DMX_TSCHANNEL_NO(virtual_dmx_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(virtual_dmx_no, tschannel_no, dmx_group_no);

    VALIDATE_DMX_GROUP(dmx_group_no);
    VALIDATE_DMX_TSCHANNEL_NO(tschannel_no);
    if(!shim_vdmx[dmx_group_no].ts_channel){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "The tschannel structure is empty, check whether initialization failed");
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }

    if(!shim_vdmx[dmx_group_no].ts_channel){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "Returning PARAMETER_ERROR");
        return SHIM_DMX_NOT_OK;
    }
    /* The parameters passed are correct, proceeding to the actual part */

    OSSemPend(shim_vdmx[dmx_group_no].ts_sem,
               0, &os_err);

    if(os_err != OS_NO_ERR){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Pending on the semaphore failed");
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }


   tschannel = (shim_vdmx[dmx_group_no].ts_channel + tschannel_no);
    if(!tschannel || !tschannel->isRouted){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "The tschannel is not routed, check whether HDIDemuxRouteXt passed");

        os_err = OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        if(os_err != OS_NO_ERR)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "Semaphore posting failed");
        }

        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }

    if (-1 != tschannel->chunk_input_hw_id)
    {
        shim_vdmx[dmx_group_no].chunk_input_device[tschannel->chunk_input_hw_id].Isused = FALSE;
        tschannel->chunk_input_hw_id = -1;

        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG, "Resetting the chunk_input_hw_id and Isused status");
    }

    if(tschannel->tpid_list_sect){
        SHIM_DMX_TPID_FILTER_LIST *list = tschannel->tpid_list_sect;
        SHIM_DMX_SECTION_FILTER_LIST *sect_list;

        /* Close the tpid list*/

        while(list)
        {
            tpidfilter_id = list->_tpid_id;
            sect_list =  (shim_vdmx[dmx_group_no].tpid_data + tpidfilter_id)->sect_filter;

            if(sect_list)
            {
            /* Close the section list */
                while(sect_list)
                {
                    int tag = 0;
                    tag = list->_tpid_id | sect_list->list_id<<8;
                    dmx_tpid_resource_deallocate(dmx_group_no, tschannel_no, SHIM_DMX_FILTER_TYPE_SECTION_FILTER, SHIM_DMX_FILTER_CONSUMER_MW_CORE, tag);

                    sect_list = (shim_vdmx[dmx_group_no].tpid_data + tpidfilter_id)->sect_filter;
                }
                list=tschannel->tpid_list_sect;
            }
            else
            {
                /* Yet to find the root cause for sect_list as NULL [CSCve64258] */
                /*Below code is for the cases where tplist is present and section list is not present, by moving tplist to next will avoid the infinite loop*/
                list=tschannel->tpid_list_sect->next;
            }
        }
        if(tschannel->tpid_list_sect)
        {
          DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "TS channel close went WRONG for section filters.. FIX IT");
        }
    }

    OSSemPend(tschannel->es_sem, 0, &os_err);
    if(tschannel->tpid_list_es_clock){
        SHIM_DMX_TPID_FILTER_LIST *list = tschannel->tpid_list_es_clock;
        SHIM_DMX_TPID_FILTER *tpidfilter;

        while(list){
            tpidfilter = shim_vdmx[dmx_group_no].tpid_data + list->_tpid_id;
            retval = dmx_tschannel_remove_tpid(tschannel, list->_tpid_id, SHIM_DMX_FILTER_TYPE_ES_FILTER | SHIM_DMX_FILTER_TYPE_CLOCK_FILTER);
            if(retval != OK)
            {
               DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "dmx_tschannel_remove_tpid FAILED");
            }
            retval = dmx_tpid_close(tpidfilter);
            if(retval != OK)
            {
               DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "dmx_tpid_close FAILED");
            }
            list = tschannel->tpid_list_es_clock;
        }
        if(tschannel->tpid_list_es_clock)
        {
          DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "TS channel close went WRONG for es/clock filters.. FIX IT");
        }
    }

    OSSemPost(tschannel->es_sem);

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG, "Closing the TS channel device fd:%d",tschannel->fd);
    retval = DEMUX_TSCHANNEL_CLOSE(tschannel->fd);

    /*xconnection of the tschannel is resetted*/
    tschannel ->xconn = 0;
    tschannel->isRouted = FALSE;
    tschannel->fd = IRIS_LIVE_INVALID_FD;

    if (retval == -1)
    {
       DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DEMUX_TSCHANNEL_CLOSE failed error no %d", errno);
    }

   os_err = OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
   if(os_err != OS_NO_ERR)
   {
      DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "Semaphore posting failed");
      DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT OK");
      return SHIM_DMX_NOT_OK;
   }

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning OK");
    return SHIM_DMX_OK;
}

/*============================================================================*/
/******************************************************************************
 * Function    :  Demux_GetFDByDeviceType
 * Description :  This API will return the fd and mmaped buffer for requested device type.
 * Inputs      :  device_type - type of device
 *
 * Ouputs      :  p_dev_fd - fd of requested device type
 *                p_device_mmap_buff - buffer mmapeed address
 *
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
int Demux_GetFDByDeviceType (MDM_DEVICE_TYPE device_type, int *p_dev_fd, uint8_t **p_device_mmap_buff)
{
    int ret_stat = NOT_OK;

    *p_dev_fd = IRIS_LIVE_INVALID_FD;
    ret_stat = shim_iris_GetDeviceFDByType (device_type, p_dev_fd, p_device_mmap_buff);

    return ret_stat;
}

/******************************************************************************
 * Function    :  Demux_RemuxRemoveConfiguredTpid
 * Description :  Remove configured tpid in remux device
 * Inputs      :
 *
 * Ouputs      :
 *
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
int Demux_RemuxRemoveConfiguredTpid (void)
{
    int ret_stat = NOT_OK;

    if ((ret_stat = shim_iris_RemoveRecordTpid ()) != OK)
    {
        REMUX_DBG (ALL_FEATURES, SHIM_LOG_ERROR, "shim_iris_RemoveRecordTpid() Failed");
    }

    return ret_stat;
}

/******************************************************************************
 * Function    :  Demux_RoutePlaybackChain
 * Description :  Configure playback chain of swtsp
 * Inputs      :
 *
 * Ouputs      :
 *
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
int Demux_RoutePlaybackChain (XCONNECTION xconnection,
                              uint32_t *p_chunk_ip_max_queue_size,
                              uint32_t *p_chunk_ip_alignment,
                              uint32_t *p_chunk_ip_max_buffer_size)
{
    int ret_stat = NOT_OK;

    if ((ret_stat = shim_iris_PrepareLiveChain (xconnection,
                                                p_chunk_ip_max_queue_size,
                                                p_chunk_ip_alignment,
                                                p_chunk_ip_max_buffer_size)) != OK)
    {
        DEMUX_DBG (FEATURE_DMX_TSCHANNEL, SHIM_LOG_ERROR, "shim_iris_PrepareLiveChain() Failed");
    }
    return ret_stat;
}

/******************************************************************************
 * Function    :  Demux_UnRoutePlaybackChain
 * Description :  close playback chain of swtsp
 * Inputs      :
 *
 * Ouputs      :
 *
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
int Demux_UnRoutePlaybackChain (XCONNECTION xconnection)
{
    int ret_stat = NOT_OK;

    if ((ret_stat = shim_iris_UnroutePlaybackChain (xconnection)) != OK)
    {
        DEMUX_DBG (FEATURE_DMX_TSCHANNEL, SHIM_LOG_ERROR, "shim_iris_UnroutePlaybackChain() Failed");
    }

    return ret_stat;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_SwtspGetConfigDescramblerInPlaybackChain()                              */
/*  DESCRIPTION :   Whether configure the descrambler in record ts chain or playback ts chain.   */
/*  INPUTS      :                                                                                */
/*  OUTPUTS     :                                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
bool SHIM_SwtspGetConfigDescramblerInPlaybackChain (void)
{
    return f_dai_tsp_config_param.is_config_descrambler_in_pb_chain;
}


/*************************************************************************************************/
/*  FUNCTION    :   SHIM_GetReservedDemuxForLiveViaSWTSP()                                       */
/*  DESCRIPTION :   return internally reserved demux device used for live via swtsp .            */
/*  INPUTS      :                                                                                */
/*  OUTPUTS     :   Demux device id reserved for swtsp                                           */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
void SHIM_SetReservedDemuxForLiveSWTSP(DEVICE_NO reserved_playback_demux )
{
    f_swtsp_param.reserved_vdemux_for_live_via_swtsp = reserved_playback_demux;
}


/*************************************************************************************************/
/*  FUNCTION    :   SHIM_GetReservedDemuxForLiveViaSWTSP()                                       */
/*  DESCRIPTION :   return internally reserved demux device used for live via swtsp .            */
/*  INPUTS      :                                                                                */
/*  OUTPUTS     :   Demux device id reserved for swtsp                                           */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
DEVICE_NO SHIM_GetReservedDemuxForLiveViaSWTSP(void)
{
    return f_swtsp_param.reserved_vdemux_for_live_via_swtsp;
}

/*************************************************************************************************/
/*  FUNCTION    :   HDISHIM_DEMUX_SwtspConfigureTpidToRemuxDevice()                              */
/*  DESCRIPTION :   Set the TS pids in remux device                                              */
/*  INPUTS      :   vdemux_id - demux device no                                                  */
/*                  tpid - TS pid                                                                */
/*                  pid_type - type of the pid                                                   */
/*  OUTPUTS     :   None                                                                         */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
HDI_STATUS HDISHIM_DEMUX_SwtspConfigureTpidToRemuxDevice (DEVICE_NO vdemux_id,
                                                          int tpid,
                                                          HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE pid_type)
{
    HDI_STATUS result = OK;
    BOOLEAN is_same_pid_found = FALSE;
    int rv;

    if (TRUE == SHIM_SwtspGetConfigDescramblerInPlaybackChain())
    {
        do
        {
            if ((pid_type > HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_INVALID) &&
                (pid_type < HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_LAST))
            {
                if (HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_EMM == pid_type)
                {
                    if (IRIS_LIVE_INVALID_FD != f_swtsp_param.tuner_dmx_remux_fd)
                    {
                        if (0 != f_swtsp_param.configured_emm_pid)
                        {
                            if ((rv = REMUX_IOCTL (f_swtsp_param.tuner_dmx_remux_fd,
                                                   DEMUX_REMUX_REMOVE_TPID,
                                                   &f_swtsp_param.configured_emm_pid)) == -1)
                            {
                                REMUX_DBG (ALL_FEATURES, LOG_ERROR, "IOCTL DEMUX_REMUX_REMOVE_TPID failed for PID %d, errno %d",
                                                                  f_swtsp_param.configured_emm_pid, errno);
                                result = NOT_OK;
                            }

                            f_swtsp_param.configured_emm_pid = 0;
                        }
                    }
                    else
                    {
                        f_swtsp_param.configured_emm_pid = tpid;
                        break;
                    }
                }

                /* Configure the PID only after remove the already configured pid
                 * for same type. EMM PID was removal and configure was happen in existing code.
                 * so avoid this handle for EMM.
                */
                if (HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_EMM != pid_type)
                {
                    is_same_pid_found = shim_iris_IsPIDConfiguredInRemux (tpid,pid_type);

                    if (is_same_pid_found == TRUE)
                    {
                        REMUX_DBG (ALL_FEATURES, LOG_DEBUG_MSG, " same pid %d was found in the tpid list", tpid);
                        break;
                    }
                    else
                    {
                        /* if already the pid is avialble for same type so remove the existing pid
                         * before configure the new pid
                        */
                        if (f_swtsp_param.configured_pid_info[pid_type].pid != 0)
                        {
                            if ((rv = REMUX_IOCTL (f_swtsp_param.tuner_dmx_remux_fd,
                                                   DEMUX_REMUX_REMOVE_TPID,
                                                   &f_swtsp_param.configured_pid_info[pid_type].pid)) == -1)
                            {
                                REMUX_DBG (ALL_FEATURES, LOG_ERROR, "IOCTL DEMUX_REMUX_REMOVE_TPID failed for PID %d, errno %d",
                                                                  f_swtsp_param.configured_pid_info[pid_type].pid, errno);
                                result = NOT_OK;
                            }
                            else
                            {
                                f_swtsp_param.configured_pid_info[pid_type].pid = 0;
                            }
                        }
                    }
                }

                if ((result = shim_config_remux_tpid (vdemux_id, tpid)) != OK)
                {
                    REMUX_DBG(ALL_FEATURES,LOG_ERROR,"shim_config_remux_tpid failed for pid %d", tpid);
                }
                else
                {
                    if (HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_EMM != pid_type)
                    {
                        f_swtsp_param.configured_pid_info[pid_type].pid = tpid;
                        f_swtsp_param.configured_pid_info[pid_type].pid_type =  pid_type;
                    }
                    else
                    {
                        f_swtsp_param.configured_emm_pid = tpid;
                    }
                }
            }
            else
            {
                result = NOT_OK;
            }

        }while (0);
    }

    return result;
}

/*************************************************************************************************/
/*  FUNCTION    :   HDISHIM_SWTSP_SetVideoBaseLineForUnSupportedAudio()                          */
/*  DESCRIPTION :   Set the vidoe baseline for AC3 Audio Language                                */
/*  INPUTS      :   cons_dev_no - Consumer Device number                                         */
/*                        jittermode    -  type of Jitter mode                                   */
/*                        userjitter      - user jitter                                          */
/*  OUTPUTS     :   None                                                                         */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
HDI_STATUS HDISHIM_SWTSP_SetVideoBaseLineForUnSupportedAudio (int cons_dev_no,
                                                              uint32_t jittermode,
                                                              BOOLEAN UserJitter)
{
    uint8_t    clkSourceIndex = 0xFF;
    DeviceName deviceName;
    HDI_STATUS retstatus = OK;
    char       clock_source_path[NDS_MAX_DEV_LENGTH];

    CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_CHAIN cons_dev_no[%d] for Video clock source VideoDecoderNr[%d]\n",
                  cons_dev_no,gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

    memset(clock_source_path, 0, NDS_MAX_DEV_LENGTH);
    clkSourceIndex = (uint8_t)  gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr;
    sprintf(clock_source_path, "%s%d", VIDEO_DECODER_DEVICE_X, (int)gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

    deviceName.name = clock_source_path;
    deviceName.length = strlen(clock_source_path) + 1;

    if (OK == H2CAV_AttachClockSource (clkSourceIndex, &deviceName, SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER, FALSE, jittermode, UserJitter))
    {
         CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "H2CAV_AttachClockSource succeeded");
    }
    else
    {
        CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "ERROR !!! Failed to set CLOCK SYNC source");
        retstatus = NOT_OK;
    }

    return retstatus;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_SWTSP_IsAvoidDolbyPlusSupport()                                         */
/*  DESCRIPTION :   check the dolby plus support                                                 */
/*  INPUTS      :   -                                                                            */
/*  OUTPUTS     :   TRUE or FALSE                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
bool SHIM_SWTSP_IsAvoidDolbyPlusSupport ( void )
{
  return f_dai_tsp_config_param.is_avoid_dolby_plus_config;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_SWTSP_IsBaselineSwitchEnabled()                                         */
/*  DESCRIPTION :   check whether platform supports dynamic baseline switch support or not       */
/*  INPUTS      :                                                                                */
/*  OUTPUTS     :   TRUE or FALSE                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
bool SHIM_SWTSP_IsBaselineSwitchEnabled (void)
{
    return f_dai_tsp_config_param.dynamic_baseline_enabled;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_Iris_GetPlaybackTschannel()                                             */
/*  DESCRIPTION :   Get ts channel of playback swts live                                         */
/*  INPUTS      :   xconnection - xconnection                                                    */
/*  OUTPUTS     :   pp_tschannel - return playback ts channel                                    */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
HDI_STATUS SHIM_Iris_GetPlaybackTschannel( int xconnection, SHIM_DMX_TSCHANNEL**pp_tschannel )
{
    HDI_STATUS            status = OK;
    int device_no = 0,tschannel_no = 0,dmx_group_no = 0;

    if (XCIsLiveSubstitutionAvailable (xconnection))
    {
        /* Reset the value here and retrieve again using playback ts channel */
        tschannel_no = 0;
        dmx_group_no = 0;
        *pp_tschannel    = NULL;

        device_no = SHIM_GetReservedDemuxForLiveViaSWTSP();

        /* Validate the retrieve the tschannel ptr again using playback ts channel no */
        VALIDATE_DMX_TSCHANNEL_NO(device_no);
        DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

        status = dmx_tschannel_get_instance(dmx_group_no, tschannel_no,pp_tschannel  );
        if(status != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
            status = NOT_OK;
        }
    }
    return status;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_Iris_ConfigurePidForDecramblerInPlaybackChain()                         */
/*  DESCRIPTION :   Configure tpid playback chain when descrambler is connected to pb            */
/*  INPUTS      :   xconnection   - connection                                                   */
/*                  vdemux_id  - demux id                                                        */
/*                  es_pid    - es pid                                                           */
/*                  type - es type                                                               */
/*  OUTPUTS     :   None                                                                         */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
void SHIM_Iris_ConfigurePidForDecramblerInPlaybackChain(XCONNECTION xconnection,
                                                        DEVICE_NO vdemux_id,
                                                        USHORT  es_pid,
                                                        UBYTE type)
{
    int retval;

    if (XCIsLiveSubstitutionAvailable(xconnection))
    {
        /* Need to set teletext pids in REMUX if descrambler
           is attached to the playback chain.
           Other pid (VIDEO/AUDIO) config done from DAI SDK */
        if ((ESD_TELETEXT == type) &&
            (SHIM_SwtspGetConfigDescramblerInPlaybackChain()))
        {
            if ((retval = HDISHIM_DEMUX_SwtspConfigureTpidToRemuxDevice (vdemux_id,
                                                                         es_pid,
                                                                         HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_TELETEXT)) != OK)
            {
                DEMUX_DBG (FEATURE_DMX_TPID, DMX_ERR, "HDISHIM_DEMUX_SwtspConfigureTpidToRemuxDevice Failed");
            }
        }
    }
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_Iris_SwitchTschannelForPlayback()                                       */
/*  DESCRIPTION :   switch to playback ts channel for pid configure                              */
/*  INPUTS      :   xconnection   - connection                                                   */
/*                  pid_type  - pid type                                                         */
/*                  es_pid    - es pid                                                           */
/*  OUTPUT      :   p_tschannel_no  - playback ts channel number                                 */
/*              :   p_dmx_group_no  - demux group number of playback                             */
/*                  p_tschannel     - playback ts channel                                        */
/*  Return      :   status                                                                       */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
HDI_STATUS SHIM_Iris_SwitchTschannelForPlayback (XCONNECTION xconnection,
                                                UBYTE  pid_type,
                                                int *p_tschannel_no,
                                                int *p_dmx_group_no,
                                                SHIM_DMX_TSCHANNEL  *p_tschannel)
{
    int                 pb_tschannel_no = 0;
    int                 pb_dmx_group_no = 0;
    int retval = OK;

    if(XCIsLiveSubstitutionAvailable(xconnection))
    {
        DMX_MAIN_FORMULATE_TSCHANNEL_NO(SHIM_GetReservedDemuxForLiveViaSWTSP(),pb_tschannel_no, pb_dmx_group_no);

        /* configure the devices with playback ts channel no only for audio, video and teletext. */
        if (TRUE == shim_iris_IsPidConfiguredInRecordChain(pid_type))
        {
            f_rec_tschannel_no = *p_tschannel_no;
            f_rec_dmx_group_no = *p_dmx_group_no;

            *p_tschannel_no = pb_tschannel_no;
            *p_dmx_group_no = pb_dmx_group_no;

            retval = dmx_tschannel_get_instance (*p_dmx_group_no, *p_tschannel_no, p_tschannel);
            if (retval != OK)
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
            }
        }
    }

    return retval;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_Iris_GetPreferredDaiClockSyncSource()                                   */
/*  DESCRIPTION :   Select preferred clock source based on configuration value                   */
/*  INPUTS      :   xconnection   - connection                                                   */
/*                                                                                               */
/*                  ..............                                                               */
/*  OUTPUTS     :   p_preferred_clock_source - clock source selected                             */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
void SHIM_Iris_GetPreferredDaiClockSyncSource(XCONNECTION xconnection,
                                              SHIM_CLOCKSYNC_SOURCE *p_preferred_clock_source)
{
   if ( XCIsLiveSubstitutionAvailable(xconnection) &&
      ( f_dai_tsp_config_param.clocksync_source == SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER ))
   {
       *p_preferred_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
   }
   else if ( XCIsLiveSubstitutionAvailable(xconnection) &&
      ( f_dai_tsp_config_param.clocksync_source == SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER ))
   {
       *p_preferred_clock_source = SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
   }
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_Iris_ConfigureSWTSP()                                                   */
/*  DESCRIPTION :   Configure swtsp specific configuration                                       */
/*  INPUTS      :   is_config_descrambler_in_pb_chain   - Connect descrambler at pb chain        */
/*                  is_config_pcr_baseline  -       TRUE if PCR is selected for clock source     */
/*                  is_avoid_dolby_plus_config    - TRUE to avoid DDP config                     */
/*                  is_audio_decoder_clock_source - TRUE if audio is clock source                */
/*                  dynamic_baseline_enabled   - dynamic switch of clock source                  */
/*  OUTPUTS     :   None                                                                         */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
void SHIM_Iris_ConfigureSWTSP(bool is_config_descrambler_in_pb_chain,
                            bool is_config_pcr_baseline,
                            bool is_avoid_dolby_plus_config,
                            bool is_audio_decoder_clock_source,
                            bool dynamic_baseline_enabled )
{
    if( is_config_pcr_baseline == TRUE )
    {
        f_dai_tsp_config_param.clocksync_source            = SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER;
    }
    else
    {
        if ( is_audio_decoder_clock_source == TRUE )
        {
            f_dai_tsp_config_param.clocksync_source            = SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
        }
        else
        {
            f_dai_tsp_config_param.clocksync_source            = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
        }
    }

    f_dai_tsp_config_param.dynamic_baseline_enabled = dynamic_baseline_enabled;
    f_dai_tsp_config_param.is_avoid_dolby_plus_config = is_avoid_dolby_plus_config;
#ifdef SHIM_CONFIG_IRIS_DESCRAMBLER_AT_RECORD
    f_dai_tsp_config_param.is_config_descrambler_in_pb_chain = FALSE;
#else
    f_dai_tsp_config_param.is_config_descrambler_in_pb_chain = is_config_descrambler_in_pb_chain;
#endif /* SHIM_CONFIG_IRIS_DESCRAMBLER_AT_RECORD */
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_Iris_SwitchPreferredDaiClockSyncSource()                                */
/*  DESCRIPTION :   Switch prefered clock source in case of dynamic base selected                */
/*  INPUTS      :   xconnection   - connection                                                   */
/*                  audio_type  - audio stream type                                              */
/*                                                                                               */
/*  OUTPUTS     :   p_selected_clock_source  - Selected clock source                             */
/*                  p_preferred_clock_source - Based on audio type preferred clock source        */
/*                  es_pid    - es pid                                                           */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
void SHIM_Iris_SwitchPreferredDaiClockSyncSource(XCONNECTION xconnection,
                                                UBYTE audio_type,
                                                SHIM_CLOCKSYNC_SOURCE *p_selected_clock_source,
                                                SHIM_CLOCKSYNC_SOURCE *p_preferred_clock_source )
{
    /* For DAI_SDK_SWTSP also, audio decoder will be used as clock source
     *
     * Audio decoder will used as a clock source for live via swtsp if audio present.
     * This may change if platform support Jitter
     */
    if (XCIsLiveSubstitutionAvailable(xconnection))
    {
        if (SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER != f_dai_tsp_config_param.clocksync_source)
        {
            if (SHIM_SWTSP_IsBaselineSwitchEnabled () && shim_iris_IsDolbyAudioType (audio_type))
            {
                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_MILESTONE,
                            "Selecting VIDEO as clocksource for DOLBY Audio");
                *p_selected_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
            }
            else
            {
                *p_preferred_clock_source = f_dai_tsp_config_param.clocksync_source;
                *p_selected_clock_source = f_dai_tsp_config_param.clocksync_source;
            }
        }
    }
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_Iris_IsConfigureClockFilterSource()                                     */
/*  DESCRIPTION :   Check if it is clock source or pluggable tuner                               */
/*  INPUTS      :   xconnection   - connection                                                   */
/*                  IsPluggableTuner  - is pluggable tuner                                       */
/*  OUTPUTS     :   TRUE or FALSE                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
bool SHIM_Iris_IsConfigureClockFilterSource (XCONNECTION xconnection, int IsPluggableTuner)
{
    if (!(XCIsLiveSubstitutionAvailable(xconnection)) ||
    (SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER == f_dai_tsp_config_param.clocksync_source)||
    (IsPluggableTuner == TRUE))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_Iris_ConfigureClockSyncJitter()                                         */
/*  DESCRIPTION :   Configure Clock jitter value                                                 */
/*  INPUTS      :   xconnection   - connection                                                   */
/*                  clkSourceIndex  - Clcok index                                                */
/*                                                                                               */
/*  OUTPUTS     :   p_jittermode  - Jitter mode                                                  */
/*                  p_UserJitter  - TRUE if jitter value need to use                             */
/*                  p_ConfigurePCRMode - PCR Mode                                                */
/*                                                                                               */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
void SHIM_Iris_ConfigureClockSyncJitter(XCONNECTION xconnection,
                                        uint8_t clkSourceIndex,
                                        uint32_t *p_jittermode,
                                        BOOLEAN *p_UserJitter,
                                        BOOLEAN *p_ConfigurePCRMode )
{
    if((XCIsLiveSubstitutionAvailable(xconnection)) &&
     (SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER == f_dai_tsp_config_param.clocksync_source))
    {
        SHIM_SetUserClockSyncJitterValue (clkSourceIndex,
                                          150);
        *p_ConfigurePCRMode = TRUE;
        *p_jittermode = CLOCK_SYNC_PCRMODE_HIGH_JITTER;
        *p_UserJitter = TRUE;
    }
    else
    {
        /* Reset the user jitter value here */
        SHIM_SetUserClockSyncJitterValue (clkSourceIndex, 0);
    }
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_Iris_IsPCRBaseLineConfiguredForIrisService()                            */
/*  DESCRIPTION :   Return if PCR is selected as clock source                                    */
/*  INPUTS      :   xconnection   - connection                                                   */
/*                                                                                               */
/*  OUTPUTS     :   TRUE or FALSE                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
bool SHIM_Iris_IsPCRBaseLineConfiguredForIrisService (XCONNECTION xconnection)
{
    bool pcr_baseline = FALSE;
    if (XCIsLiveSubstitutionAvailable (xconnection) &&
       (SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER == f_dai_tsp_config_param.clocksync_source))
    {
        pcr_baseline = TRUE;
    }
    return pcr_baseline;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_Iris_IsClockFilterAttachedInLiveTschannel()                             */
/*  DESCRIPTION :   Return if clock filter is attached to Live ts channel                        */
/*  INPUTS      :   xconnection   - connection                                                   */
/*                  dmx_group_no  - demux id                                                     */
/*                  p_tschannel   - live ts channel                                              */
/*                                                                                               */
/*  OUTPUTS     :   p_found TRUE or FALSE                                                        */
/*                  .................                                                            */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
void SHIM_Iris_IsClockFilterAttachedInLiveTschannel(XCONNECTION xconnection,
                                                    int dmx_group_no,
                                                    SHIM_DMX_TSCHANNEL   *p_tschannel,
                                                    int  *p_found)
{
    int                 clk_filter_dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL  *clk_filter_tschannel = NULL;
    int                 retval;
    SHIM_DMX_TPID_FILTER   *tpid_data = NULL;

    if (TRUE == XCIsLiveSubstitutionAvailable(xconnection) &&
       (FALSE == shim_iris_IsPidConfiguredInRecordChain(ESD_PCR)))
    {
        retval = dmx_tschannel_get_instance (f_rec_dmx_group_no, f_rec_tschannel_no, &clk_filter_tschannel);
        if (retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
        }
        clk_filter_dmx_group_no = f_rec_dmx_group_no;
    }
    else
    {
        clk_filter_dmx_group_no = dmx_group_no;
        clk_filter_tschannel    = p_tschannel;
    }

    tpid_data = shim_vdmx[clk_filter_dmx_group_no].tpid_data;

    retval = dmx_tschannel_find_consumer_type(clk_filter_tschannel,
                                        SHIM_DMX_FILTER_CONSUMER_CLOCK,
                                        &tpid_data,
                                        p_found);
}

/******************************************************************************
 * Function:       shim_dai_swtsp_remove_remux_tpid
 * Inputs:         device_no, tpid
 * Ouputs:
 * Returns:        valid status
 * Description:
 ******************************************************************************/
HDI_STATUS shim_dai_swtsp_remove_remux_tpid (DEVICE_NO device_no, uint32_t tpid)
{
    HDI_STATUS status = OK;
    SHIM_DMX_REMUX *remuxDev = NULL;
    int rv = -1;
    int remux_no = SHIM_INVALID_REMUX_ID;
    int dmx_group_no=0;
    int tschannel_no=0;

    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);
    remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;
    if (SHIM_INVALID_REMUX_ID == remux_no)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
        return NOT_OK;
    }
    remuxDev = shim_vdmx[dmx_group_no].remux_data + remux_no;

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No: %d, TPID  :%d",device_no,tpid);


    if((rv = REMUX_IOCTL(remuxDev->fd,DEMUX_REMUX_REMOVE_TPID,&tpid)) == -1)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR," IOCTL DEMUX_REMUX_REMOVE_TPID failed for PID = %d x-connection = %d errno = %d ",tpid,shim_vdmx[dmx_group_no].ts_channel[tschannel_no].xconn,errno);
        status= NOT_OK;
    }
    else
    {
        REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Pid = %d   xconnection = %d  removed from the remux Tpid list successfully ",tpid,shim_vdmx[dmx_group_no].ts_channel[tschannel_no].xconn);
    }

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status : %d ",status);
    return status;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_OpenConfigureLiveRemuxForSCD
 * Description  : This API will open the remux device through proxy layer
 *
 * Precondition : remux device should be open for live xcon before this call.
 *
 * Inputs       : xconnection - xconnection no
 *
 * Ouputs      : remux_posix_fd - fd of remux device
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_OpenConfigureLiveRemuxForSCD (XCONNECTION xconnection,
                                    int *remux_posix_fd)
{
    HDI_STATUS status = OK;
    char        device_path[NDS_MAX_DEV_LENGTH] = { 0 };

    /* Here remux device will open only when live remux device opened case*/
    if (f_swtsp_param.tuner_dmx_remux_fd != IRIS_LIVE_INVALID_FD)
    {
         if (0 != (iMDM_DEVICE_ResolveNameByXcon (xconnection, MDM_DEVICE_DEMUX_REMUX, device_path)))
         {
              status = NOT_OK;
              DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "iMDM_DEVICE_ResolveNameByXcon failed");
         }
         else
         {
              DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, "Muxer device_path %s", device_path);

              /* Remux device opened in shim_record_device_open itself, This extra call to
               * iCDIP_open api will reference count and get remux fd of already opened
               * remux device. To avoid extern fd this extra call is used
               */
              *remux_posix_fd = MUXER_OPEN (device_path, O_RDWR);
              if (*remux_posix_fd == IRIS_LIVE_INVALID_FD)
              {
                   status = NOT_OK;
                   DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DEMUX_REMUX: device open failed");
              }
         }
    }
    else
    {
        *remux_posix_fd = IRIS_LIVE_INVALID_FD;
         status = NOT_OK;
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DEMUX_REMUX: Live Remux device not opened yet");
    }

    return status;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_CloseLiveRemux
 * Description  : This API will close the remux device through proxy layer
 *
 * Precondition : remux device should be open.
 *
 * Inputs       : remux_posix_fd - valid remux device fd
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_CloseLiveRemux (int remux_posix_fd)
{
    HDI_STATUS            retval = OK;
    HDI_STATUS            status = OK;

    if (IRIS_LIVE_INVALID_FD != remux_posix_fd)
    {
        retval = REMUX_CLOSE (remux_posix_fd);
        if (-1 == retval)
        {
            status = NOT_OK;
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "close of remux device returned %u", retval);
        }
    }
    else
    {
        status = NOT_OK;
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "Invalid Remux Fd");
    }

    return status;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_LiveRemuxAddPid
 * Description  : This API will add the pid into remux device with given posix file
 *                descriptor and associated xconnection.
 *
 * Precondition : remux started/configured by
 *                HDISHIM_DEMUX_StartTsFilter/HDISHIM_DEMUX_OpenConfigTsFilter call
 *
 * Inputs       : xconnection - xconnection no
 *                remux_posix_fd - posix fd of remux
 *                tpid - pid to add
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_LiveRemuxAddPid (XCONNECTION xconnection,
                                      int remux_posix_fd,
                                      int tpid)
{
    HDI_STATUS            retval;
    DEVICE_NO             vdemux_no;
    PRODUCER_DEV_TYPE     x_prod_type;
    DEVICE_NO             x_prod_dev_no;
    CONSUMER_DEV_TYPE     x_cons_type;
    DEVICE_NO             x_cons_dev_no;
    int                   tschannel_no = 0, dmx_group_no = 0;
    UBYTE                 err;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_NTRY, "XCONN %u, remux_posix_fd %d",
              xconnection, remux_posix_fd);

    if (IRIS_LIVE_INVALID_FD != remux_posix_fd)
    {
        retval = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                          &x_cons_type, &x_cons_dev_no);
        if (retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "COREResolveXconnectionXt returned %u", retval);
            return  NOT_OK;
        }

        VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);
        DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_no, tschannel_no, dmx_group_no);

        if (!shim_vdmx[dmx_group_no].ts_channel)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "Tschannel for %d demux id is not initialised, "
                      "Check for initialisation errors", dmx_group_no);
            return NOT_OK;
        }

        OSSemPend(shim_vdmx[dmx_group_no].ts_sem, 0, &err);

        retval = iCDIP_ioctl_wait (remux_posix_fd, DEMUX_REMUX_ADD_TPID, &tpid);
        if( retval != 0 )
        {
            REMUX_DBG(ALL_FEATURES,LOG_ERROR,"DEMUX_REMUX_ADD_TPID failed" );
        }

        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
    }
    else
    {
        retval = NOT_OK;
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "Invalid Remux Fd");
    }

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "XCONN %u: retval %u", xconnection, retval);
    return retval;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_LiveRemuxRemovePid
 * Description  : This API will remove the added pid from remux device with given posix file
 *                descriptor and associated xconnection.
 *
 * Precondition : pid added by HDISHIM_DEMUX_AddPid call
 *
 * Inputs       : xconnection - xconnection no
 *                remux_posix_fd - posix fd of remux
 *                tpid - pid to remove
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_LiveRemuxRemovePid (XCONNECTION xconnection,
                                      int remux_posix_fd,
                                      int tpid)
{
    HDI_STATUS            retval;
    DEVICE_NO             vdemux_no;
    PRODUCER_DEV_TYPE     x_prod_type;
    DEVICE_NO             x_prod_dev_no;
    CONSUMER_DEV_TYPE     x_cons_type;
    DEVICE_NO             x_cons_dev_no;
    int                   tschannel_no = 0, dmx_group_no = 0;
    UBYTE                 err;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_NTRY, "XCONN %u, remux_posix_fd %d",
              xconnection, remux_posix_fd);

    if (IRIS_LIVE_INVALID_FD != remux_posix_fd)
    {
        retval = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                          &x_cons_type, &x_cons_dev_no);
        if (retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "COREResolveXconnectionXt returned %u", retval);
            return  NOT_OK;
        }

        VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);
        DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_no, tschannel_no, dmx_group_no);

        if (!shim_vdmx[dmx_group_no].ts_channel)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "Tschannel for %d demux id is not initialised, "
                      "Check for initialisation errors", dmx_group_no);
            return NOT_OK;
        }

        OSSemPend(shim_vdmx[dmx_group_no].ts_sem, 0, &err);

        retval = iCDIP_ioctl_wait (remux_posix_fd, DEMUX_REMUX_REMOVE_TPID, &tpid);
        if( retval != 0 )
        {
            REMUX_DBG(ALL_FEATURES,LOG_ERROR,"DEMUX_REMUX_REMOVE_TPID failed" );
        }

        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
    }
    else
    {
        retval = NOT_OK;
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "Invalid Remux Fd");
    }

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "XCONN %u: retval %u", xconnection, retval);
    return retval;
}
/* EOF */
