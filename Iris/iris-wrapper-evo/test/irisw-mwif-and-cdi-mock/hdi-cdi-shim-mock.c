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
*  Project Nam      : IRIS-IMPL
*  Task/Module Name : test
*  File Name        : safec-mock.c
*  Author           : Pravin Chenthilkumar
*  Originated       :
*  Description      : Provides MOCK/FAKE implementation for SafeC functions
*                     used inside IRIS-IMPL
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

/* XTV includes */
#include "xtvtypes.h"   /* For XCONNECTION */

/* HDISHIM includes */
#include "mdm_device.h"
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdiaudio.h"
#include "shim_dmx_interface.h"
#include "shim_iris_live_esp.h"
#include "shim_iris_live_tsp.h"
#include "clocksync.h"              /* For 'ClockValue' */
#if defined (IRIS_DATA_VIA_REMUX) || (IRIS_DATA_VIA_LIVE_SHARING_REMUX)
#include "shim_iris_data_remux.h"
#else
#include "shim_iris_data_pes.h"
#endif

#include "cdi-fd-mock.h"
#include "cdi-mock.h"
#include "hdi-cdi-shim-mock.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */


/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static IRIS_IMPL_PTS_t f_current_stc;

static int f_open_filter_count = 0;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
extern int H2CAV_GetClockValue(DEVICE_NO decoder,ClockValue *clock_value);

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*============================================================================*/
HDI_STATUS Demux_GetElementaryFilterFD(XCONNECTION xconn, int *p_aud_es_fd, int *p_vid_es_fd)
{
    return 0;
}

/*============================================================================*/
int Demux_StartStopVideoElementryFilter(XCONNECTION xconn, unsigned char mode)
{
    return 0;
}

/*============================================================================*/
int Demux_StartStopAudioElementryFilter(XCONNECTION xconn, unsigned char mode)
{
    return 0;
}

/*============================================================================*/
int iMDM_DEVICE_ResolveNameByXcon(uint32_t h_media_connection,
                                     MDM_DEVICE_TYPE device_type,
                                     char *device_name)
{
    return 0;
}

/*============================================================================*/
int Demux_GetFDByDeviceType(MDM_DEVICE_TYPE device_type, int *p_dev_fd,
                            uint8_t **p_device_mmap_buff)
{
    switch (device_type)
    {
        case MDM_DEVICE_DEMUX_OUTPUT:
            *p_dev_fd = DEMUX_OUTPUT_CDI_FD;
            break;

        case MDM_DEVICE_DEMUX_CHUNK_INPUT:
            *p_dev_fd = CHUNK_INPUT_CDI_FD;
            break;

        case MDM_DEVICE_DEMUX_REMUX:
            *p_dev_fd = REMUX_CDI_FD;
            break;

        default:
            *p_dev_fd = -1;
            return -1;
    }

    return 0;
}

/*============================================================================*/
HDI_STATUS HDIStartVideoXt(DEVICE_NO decoder)
{
    return OK;
}

/*============================================================================*/
HDI_STATUS HDIStopVideoXt(DEVICE_NO decoder, VIDEO_STOP_MODES video_stop_mode)
{
    return OK;
}

/*============================================================================*/
HDI_STATUS HDIStartAudioXt(DEVICE_NO decoder)
{
    return OK;
}

/*============================================================================*/
HDI_STATUS HDIStopAudioXt(DEVICE_NO decoder)
{
    return OK;
}

/*============================================================================*/
int Demux_RemuxRemoveConfiguredTpid(void)
{
    return 0;
}

/*============================================================================*/
void Demux_DaiSdkSetDeviceConfigParams(uint32_t clock_user_jitter_in_ms,
                                    bool is_config_descrambler_in_pb_chain,
                                    bool is_config_pcr_baseline)
{

}

/*============================================================================*/
int Demux_RoutePlaybackChain (XCONNECTION xconnection,
                              uint32_t *p_chunk_ip_max_queue_size,
                              uint32_t *p_chunk_ip_alignment,
                              uint32_t *p_chunk_ip_max_buffer_size)
{
    *p_chunk_ip_max_queue_size = 4u;
    *p_chunk_ip_alignment = 1u;
    *p_chunk_ip_max_buffer_size = (188u * 5u);
    return 0;
}

/*============================================================================*/
int Demux_UnRoutePlaybackChain (XCONNECTION xconnection)
{
    return 0;
}

/*============================================================================*/
int H2CAV_GetClockValue(DEVICE_NO decoder,ClockValue *clock_value)
{
    clock_value->high = IRIS_IMPL_UTIL_PTS_HIGH(&f_current_stc);
    clock_value->low = IRIS_IMPL_UTIL_PTS_LOW(&f_current_stc);
    return 0;
}

#if defined (IRIS_DATA_VIA_REMUX) || (IRIS_DATA_VIA_LIVE_SHARING_REMUX)
/*============================================================================*/
HDI_STATUS HDISHIM_DEMUX_OpenConfigTsFilter(XCONNECTION xconnection,
                                            HDISHIM_DEMUX_TSFILTER_PARAMS *p_tsfilter_params,
                                            int *p_dmx_output_posix_fd,
                                            int *p_dmx_remux_posix_fd )
{
    f_open_filter_count++;
    *p_dmx_output_posix_fd = DEMUX_OUTPUT_CDI_FD;
    return OK;
}

/*============================================================================*/
HDI_STATUS HDISHIM_DEMUX_StartTsFilter(XCONNECTION xconnection,
                                       int remux_posix_fd)
{
    return OK;
}

/*============================================================================*/
HDI_STATUS HDISHIM_DEMUX_StopTsFilter(XCONNECTION xconnection,
                                      int remux_posix_fd)
{
    return OK;
}

/*============================================================================*/
HDI_STATUS HDISHIM_DEMUX_CloseTsFilter(XCONNECTION xconnection,
                                       int dmx_output_posix_fd,
                                       int dmx_remux_posix_fd,
                                       int scd_pid)
{
    if (f_open_filter_count > 0)
    {
        f_open_filter_count--;
        return OK;
    }
    else
    {
        return NOT_OK;
    }
}

#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
HDI_STATUS HDISHIM_DEMUX_OpenConfigureLiveRemuxForSCD (XCONNECTION xconnection,
                                    int *remux_posix_fd)
{
    f_open_filter_count++;
    *remux_posix_fd = DEMUX_OUTPUT_CDI_FD;
    return OK;
}

HDI_STATUS HDISHIM_DEMUX_CloseLiveRemux (int remux_posix_fd)
{
    if (f_open_filter_count > 0)
    {
        f_open_filter_count--;
        return OK;
    }
    else
    {
        return NOT_OK;
    }
}

HDI_STATUS HDISHIM_DEMUX_LiveRemuxAddPid (XCONNECTION xconnection,
                                      int remux_posix_fd,
                                      int tpid)
{
    return OK;
}

HDI_STATUS HDISHIM_DEMUX_LiveRemuxRemovePid (XCONNECTION xconnection,
                                      int remux_posix_fd,
                                      int tpid)
{
    return OK;
}
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */

#else
/*============================================================================*/
HDI_STATUS HDISHIM_DEMUX_OpenConfigEsFilter(XCONNECTION xconnection,
                                            HDISHIM_DEMUX_ESFILTER_PARAMS *p_esfilter_params,
                                            int *p_esfilter_posix_fd)
{
    f_open_filter_count++;
    *p_esfilter_posix_fd = ESFILTER_CDI_FD;
    return OK;
}

/*============================================================================*/
HDI_STATUS HDISHIM_DEMUX_StartEsFilter(XCONNECTION xconnection,
                                       int esfilter_posix_fd)
{
    return OK;
}

/*============================================================================*/
HDI_STATUS HDISHIM_DEMUX_StopEsFilter(XCONNECTION xconnection,
                                      int esfilter_posix_fd)
{
    return OK;
}

/*===========================================================================*/
HDI_STATUS HDISHIM_DEMUX_CloseEsFilter(XCONNECTION xconnection,
                                       int esfilter_posix_fd)
{
    if (f_open_filter_count > 0)
    {
        f_open_filter_count--;
        return OK;
    }
    else
    {
        return NOT_OK;
    }
}
#endif

HDI_STATUS HDISHIM_DEMUX_SwtspConfigureTpidToRemuxDevice (DEVICE_NO vdemux_id,
                                                          int tpid,
                                                          HDISHIM_IRIS_RECORD_TS_CHANNEL_PID_TYPE pid_type)
{
    return NOT_OK;
}

/* ========================================================================= */
/*                 MOCK CONTROL/QUERY INTERFACE FUNCTIONS                    */
/* ========================================================================= */

/*===========================================================================*/
int SHIM_MOCK_GetOpenFilterCount(void)
{
    return f_open_filter_count;
}

/*===========================================================================*/
void CDI_MOCK_SetClockSTC(IRIS_IMPL_PTS_t current_stc)
{
    f_current_stc = current_stc;
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

