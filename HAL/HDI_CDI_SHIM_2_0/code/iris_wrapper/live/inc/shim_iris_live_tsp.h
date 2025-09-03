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
*  File Name           : shim_iris_live_tsp.h
*  Author              : Karthikeyan
*  Originated          :
*
*  Description         : Implementation of SHIM IRIS LIVE TSP
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */

#include "shim_iris_live.h"
#include "mdm_device.h"

typedef enum _HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE
{
    HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_INVALID       = 0x00,
    HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_EMM           = 0x01,
    HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_AUDIO_ECM     = 0x02,
    HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_VIDEO_ECM     = 0x03,
    HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_TELETEXT_ECM  = 0x04,
    HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_SUBTITLE_ECM  = 0x05,
    HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_TELETEXT      = 0x06,
    HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE_LAST          = 0x07
}HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE;

/* ========================================================================= */
/*                         SHIM IRIS SWTSP LIVE API FUNCTIONS                */
/* ========================================================================= */

void SHIM_SetReservedDemuxForLiveSWTSP(DEVICE_NO reserved_playback_demux );
int Demux_GetFDByDeviceType (MDM_DEVICE_TYPE device_type, int *p_dev_fd, uint8_t **p_device_mmap_buff);
int Demux_RemuxRemoveConfiguredTpid (void);
int Demux_RoutePlaybackChain(XCONNECTION xconnection,
                             uint32_t *p_chunk_ip_max_queue_size,
                             uint32_t *p_chunk_ip_alignment,
                             uint32_t *p_chunk_ip_max_buffer_size);
int Demux_UnRoutePlaybackChain (XCONNECTION xconnection);
void SHIM_Iris_ConfigureSWTSP(bool is_config_descrambler_in_pb_chain,bool is_config_pcr_baseline,bool is_avoid_dolby_plus_config,bool is_audio_decoder_clock_source,bool dynamic_baseline_enabled);

HDI_STATUS HDISHIM_DEMUX_SwtspConfigureTpidToRemuxDevice (DEVICE_NO vdemux_id,
                                                          int tpid,
                                                          HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE pid_type);
HDI_STATUS HDISHIM_DEMUX_OpenConfigureLiveRemuxForSCD (XCONNECTION xconnection,
                                    int *remux_posix_fd);
HDI_STATUS HDISHIM_DEMUX_CloseLiveRemux (int remux_posix_fd);
HDI_STATUS HDISHIM_DEMUX_LiveRemuxAddPid (XCONNECTION xconnection,
                                      int remux_posix_fd,
                                      int tpid);
HDI_STATUS HDISHIM_DEMUX_LiveRemuxRemovePid (XCONNECTION xconnection,
                                      int remux_posix_fd,
                                      int tpid);
/*============================================================================*/


