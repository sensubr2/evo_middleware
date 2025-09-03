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
*  File Name           : shim_iris_live_esp.c
*  Author              : Karthikeyan
*  Originated          :
*
*  Description         : Implementation of SHIM IRIS LIVE ESP method
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */

#include "shim_iris_live_esp.h"
#include "shim_iris_live_priv.h"

#include "system_common.h"

#include "shim_dmx_interface.h"
#include "shim_decoder.h"
#include "shim_videodecoder.h"
#include "shim_audiodecoder.h"
#include "shim_clocksync.h"
#include "shim_debug.h"
#include "shim_dmx_priv.h"
#include "systemconfig.h"

/* es filter buffer assigned to video 1 MB */
#ifndef VIDEO_ES_FILTER_BUFFER_SIZE
#define VIDEO_ES_FILTER_BUFFER_SIZE     1048576
#endif /* VIDEO_ES_FILTER_BUFFER_SIZE */

/* es filter buffer assigned to audio 160 KB */
#ifndef AUDIO_ES_FILTER_BUFFER_SIZE
#define AUDIO_ES_FILTER_BUFFER_SIZE     163840
#endif /* AUDIO_ES_FILTER_BUFFER_SIZE */



typedef struct _SHIM_DAI_SWESP_CONFIG_PARAM
{
    uint32_t clock_user_jitter_in_ms;           /* PCR clock user jitter in ms */
}SHIM_DAI_SWESP_CONFIG_PARAM;

SHIM_DAI_SWESP_CONFIG_PARAM f_dai_swesp_config_param = {0};

static bool is_audio_configure_pending = FALSE;
static bool is_last_service_pcr_pid_set = FALSE;

extern SHIM_VIDEO_DECODER   gVideoDecoder[];
extern SHIM_AUDIO_DECODER   gAudioDecoder[];


/* ========================================================================= */
/*                         SHIM IRIS DATA API FUNCTIONS                        */
/* ========================================================================= */

extern BOOLEAN XCIsLiveSubstitutionAvailable (XCONNECTION xconnection);
extern HDI_STATUS SHIMConfigureVideoDecoder(int decoder);
extern HDI_STATUS SHIMConfigureAudioDecoder(int decoder);

/*============================================================================*/


/******************************************************************************
 * Function    :  SHIM_Iris_ResetVideoDecoderToDemuxSource
 * Description :  This API reconfigure video decoder to demux source when it is from memory input mode
 * Inputs      :  decoder decoder instance
 *
 * Ouputs      :  None
 *
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS  SHIM_Iris_ResetVideoDecoderToDemuxSource (DEVICE_NO decoder )
{
    HDI_STATUS result;

    if (XCIsLiveSubstitutionAvailable (gVideoDecoder[decoder].xconnection))
    {
        if (gVideoDecoder[decoder].config.source != VIDEO_DECODER_INPUT_DEMUX)
        {
            gVideoDecoder[decoder].config.source = VIDEO_DECODER_INPUT_DEMUX;

            result = SHIMConfigureVideoDecoder(decoder);
            if (result != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER, SHIM_LOG_ERROR,
                                 "SHIMConfigureVideoDecoder() failed. decoder %d",
                                 (int)decoder);
                result = NOT_OK;
            }
        }
    }
    return result;
}

/******************************************************************************
 * Function    :  SHIM_Iris_ResetAudioDecoderToDemuxSource
 * Description :  This API reconfigure Audio decoder to demux source when it is from memory input mode
 * Inputs      :  decoder decoder instance
 *
 * Ouputs      :  None
 *
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS  SHIM_Iris_ResetAudioDecoderToDemuxSource (DEVICE_NO decoder)
{
    HDI_STATUS result;

    if (XCIsLiveSubstitutionAvailable (gVideoDecoder[decoder].xconnection))
    {
        if (gAudioDecoder[decoder].config.source != AUDIO_DECODER_INPUT_DEMUX)
        {
            gAudioDecoder[decoder].config.source = AUDIO_DECODER_INPUT_DEMUX;

            result = SHIMConfigureAudioDecoder(decoder);
            if (result !=OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                                 "SHIMConfigureAudioDecoder() failed. decoder %d",
                                 (int)decoder);
                result = NOT_OK;
            }
        }
    }
    return result;
}

/******************************************************************************
 * Function    :  Demux_GetElementaryFilterFD
 * Description :  This API will return the audio and video elementary stream filter fd associated with xconnection
 * Inputs      :  xconn - xconnection no
 *
 * Ouputs      :  p_aud_es_fd - fd of audio elementary stream filter
 *             :  p_vid_es_fd - fd of video elementary stream filter
 *
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS Demux_GetElementaryFilterFD (XCONNECTION xconn, int *p_aud_es_fd, int *p_vid_es_fd)
{
    int                  tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL   *tschannel = NULL;
    SHIM_DMX_TPID_FILTER *tpidfilter=NULL;
    SHIM_DMX_ESFILTER    *es_filter=NULL;
    HDI_STATUS           retval=OK;
    DEVICE_NO            demux_no;
    PRODUCER_DEV_TYPE    x_prod_type;
    DEVICE_NO            x_prod_dev_no;
    CONSUMER_DEV_TYPE    x_cons_type;
    DEVICE_NO            x_cons_dev_no;
    UBYTE                err;

    DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_ENTRY,"Xconnection  :%d ",xconn);

    /* initialize to return -1 incase we do not find VIDEO or AUDIO component */
    *p_aud_es_fd = -1;
    *p_vid_es_fd = -1;

    retval = COREResolveXconnectionXt(xconn, &demux_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_ERROR,"COREResolveXconnectionXt returned %u", retval);
        return  NOT_OK;
    }

    VALIDATE_DMX_TSCHANNEL_NO(demux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_no, tschannel_no, dmx_group_no);

    if (!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_ERROR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    OSSemPend (shim_vdmx[dmx_group_no].ts_sem, 0, &err);

    retval = dmx_tschannel_get_instance (dmx_group_no, tschannel_no, &tschannel);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return OK;
    }

    /* retrieve audio elementary stream filter fd */
    tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
    retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER, -1, &tpidfilter);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_esfilter_from_filterId() FAILED");
    }

    if(tpidfilter)
    {
        OSSemPend(tschannel->es_sem, 0, &err);

        retval = dmx_tpid_get_opened_es_filter(tpidfilter, &es_filter);
        if (retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_get_opened_es_filter() FAILED");
        }
        else
        {
            *p_aud_es_fd = es_filter->fd;
        }

        OSSemPost(tschannel->es_sem);
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "No Audio ES filter found");
    }

    /* retrieve video elementary stream filter fd */
    tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
    retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER, -1, &tpidfilter);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_esfilter_from_filterId() FAILED");
    }

    if (tpidfilter)
    {
        OSSemPend(tschannel->es_sem, 0, &err);

        retval = dmx_tpid_get_opened_es_filter(tpidfilter, &es_filter);
        if (retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_get_opened_es_filter() FAILED");
        }
        else
        {
            *p_vid_es_fd = es_filter->fd;
        }

        OSSemPost(tschannel->es_sem);
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "No Video ES filter found");
    }

    OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
    return retval;
}

/******************************************************************************
 * Function    :  SHIM_Iris_ConfigureEsfilterAsAlternate
 * Description :  This API configure esfilter as memory output mode
 * Inputs      :  xconn - xconnection no
 *                filter_cons_type  - filter connection type
 *                es_filter  - esfilter params
 *
 * Ouputs      :
 *             :
 *
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_Iris_ConfigureEsfilterAsAlternate(XCONNECTION xconnection, SHIM_DMX_FILTER_CONSUMER_TYPE filter_cons_type, SHIM_DMX_ESFILTER *es_filter)
{
    int retval=OK;

    if(XCIsLiveSubstitutionAvailable(xconnection))
    {
        if(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER)
        {
            retval = dmx_es_filter_set_bufSize(es_filter, VIDEO_ES_FILTER_BUFFER_SIZE);
            if(retval != OK)
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_set_bufSize() FAILED for video");
            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MIL, "Video esfilter configured for memory output with buffer size %d",VIDEO_ES_FILTER_BUFFER_SIZE );
            }
        }
        if(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER)
        {
            retval = dmx_es_filter_set_bufSize(es_filter, AUDIO_ES_FILTER_BUFFER_SIZE);
            if(retval != OK)
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_set_bufSize() FAILED for audio");
            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MIL, "Audio esfilter configured for memory output with buffer size %d",AUDIO_ES_FILTER_BUFFER_SIZE );
            }
        }
    }
    return retval;
}

/******************************************************************************
 * Function    :  SHIM_Iris_ConfigureSWESP
 * Description :  This API store clock jitter value from dai-sdk
 * Inputs      :  clock_user_jitter_in_ms  - jitter value in msec
 *
 * Ouputs      :
 *             :
 * Returns     :
 *
 ******************************************************************************/
void SHIM_Iris_ConfigureSWESP(uint32_t clock_user_jitter_in_ms)
{
    f_dai_swesp_config_param.clock_user_jitter_in_ms = clock_user_jitter_in_ms;
}

/******************************************************************************
 * Function    :  SHIM_Iris_ConfigureClockSyncJitter
 * Description :  This API update the clock jitter value from dai-sdk
 * Inputs      :  xconnection  - xconnection
 *                clkSourceIndex  - clock index
 *
 * Ouputs      :  p_jittermode   - return jitter mode for iris service
 *             :  p_UserJitter   - Whether to use jitter value or not
 *             :  p_ConfigurePCRMode - PCR mode value
 *
 * Returns     :
 *
 ******************************************************************************/
void SHIM_Iris_ConfigureClockSyncJitter(XCONNECTION xconnection, uint8_t clkSourceIndex, uint32_t *p_jittermode,BOOLEAN *p_UserJitter, BOOLEAN *p_ConfigurePCRMode )
{
    if((XCIsLiveSubstitutionAvailable(xconnection)) &&
       (0 != f_dai_swesp_config_param.clock_user_jitter_in_ms))
    {
        SHIM_SetUserClockSyncJitterValue (clkSourceIndex,
                                          f_dai_swesp_config_param.clock_user_jitter_in_ms);
        *p_jittermode = CLOCK_SYNC_PCRMODE_HIGH_JITTER;
        *p_UserJitter = TRUE;
        *p_ConfigurePCRMode = TRUE;
    }
}

/******************************************************************************
 * Function    :  SHIM_Iris_NotifyAudioDecoderStart
 * Description :  Audio decoder start handler from shim
 * Inputs      :  xConnection - xconnection value
 *                decoder - decoder instance
 *
 * Ouputs      :
 *             :
 *
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_Iris_NotifyAudioDecoderStart(XCONNECTION xConnection, DEVICE_NO decoder )
{
    HDI_STATUS result=OK;
    int        rval;

    if(XCIsLiveSubstitutionAvailable(xConnection))
    {
        /* In Memory input mode some platforms requires configure ioctl call on decoder start*/
        if(is_audio_configure_pending)
        {
            if( (gAudioDecoder[decoder].capsEx.version & AUDIO_DECODER_CAP_V5 )&& \
                ((( AudioDecoderCapsV5 *)(gAudioDecoder[decoder].capsEx.capability))->features & AUDIO_DECODER_FEATURE_SECURE_PIPELINE ) && \
                (gAudioDecoder[decoder].bIsSecure == true ))
            {
                rval = VIDEODECODER_IOCTL(gAudioDecoder[decoder].fd, AUDIO_DECODER_CONFIGURE_EX3, &gAudioDecoder[decoder].configEx3);
            }
            else
            {
                rval = AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd, AUDIO_DECODER_CONFIGURE_EX2, &gAudioDecoder[decoder].config);
            }

            if(rval != 0)
            {
                AUDIODECODER_DBG(ALL_FEATURES,LOG_ERROR,"IOCTL AUDIO_DECODER_CONFIGURE_EX returned failure. errno = %d", errno);
                result = NOT_OK;
            }
        }
    }
    return result;
}

/******************************************************************************
 * Function    :  SHIM_Iris_NotifyAudioDecoderStop
 * Description :  Audio decoder stop handler from shim
 * Inputs      :  xConnection - xconnection value
 *
 * Ouputs      :
 *             :
 *
 * Returns     :
 *
 ******************************************************************************/
void SHIM_Iris_NotifyAudioDecoderStop(XCONNECTION xConnection )
{
    if(XCIsLiveSubstitutionAvailable(xConnection))
    {
        is_audio_configure_pending = TRUE;
    }
}

/******************************************************************************
 * Function    :  SHIM_UpdateLastServicePCRAvailableStatus
 * Description :  Update the last pcr available status
 * Inputs      :  pcr_status - status pcr of last service
 *
 * Ouputs      :
 *             :
 *
 * Returns     :
 *
 ******************************************************************************/
void SHIM_UpdateLastServicePCRAvailableStatus  (bool pcr_status)
{
    is_last_service_pcr_pid_set = pcr_status;
}


/******************************************************************************
 * Function    :  SHIM_Iris_CheckAndRestartClockFilter
 * Description :  Check if if we are switcing from non pct to pcr swesp service, then reset clock filter
 * Inputs      :  xConnection - xconnection value
 *                clockfilter - clock filter
 *
 * Ouputs      : 
 *             :
 *
 * Returns     :
 *
 ******************************************************************************/
void SHIM_Iris_CheckAndRestartClockFilter(XCONNECTION xconnection, SHIM_DMX_CLOCK_FILTER *clockfilter)
{
    HDI_STATUS status = OK;

    if ((XCIsLiveSubstitutionAvailable(xconnection) && (is_last_service_pcr_pid_set == TRUE)))
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_MSG, "dmx_clock_filter_stop: clock_filter:%d state = %u", clockfilter->filter_id, clockfilter->state);
        status = dmx_clock_filter_stop(clockfilter);
        if(status != OK)
        {
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"dmx_clock_filter_stop FAILED");
        }
    }

    is_last_service_pcr_pid_set = FALSE;
}

