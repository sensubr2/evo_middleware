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
*  File Name           : shim_iris_live.c
*  Author              : Karthikeyan
*  Originated          :
*
*  Description         : Implementation of SHIM IRIS LIVE
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */

#include "shim_iris_live_esp.h"
#include "shim_iris_live_tsp.h"

#include "system_common.h"
#include "shim_dmx_interface.h"
#include "shim_decoder.h"
#include "shim_videodecoder.h"
#include "shim_audiodecoder.h"
#include "shim_clocksync.h"
#include "shim_debug.h"
#include "shim_dmx_priv.h"
#include "systemconfig.h"


#define SHIM_IRIS_CONFIG_FILENAME    "iris_impl.cfg"

/* BEGIN_IRIS_LIVE_FIX_DYNAMIC_SUBT_WA */
/* PURPOSE: Caldero v3 platform video freeze in IRIS channel when dynamic subt change */
#ifdef IRIS_LIVE_FIX_DYNAMIC_SUBT_WA
static bool is_ca_enabled_for_subtitle = FALSE;
#endif
/* END_IRIS_LIVE_FIX_DYNAMIC_SUBT_WA */

#ifdef IRIS_LIVE_FIX_VIDEO_PARAMS
#define VIDEO_PARAMETER_EVENT_RETRY_DELAY 5
static UBYTE gWaitForPictureParameter;
#endif /*IRIS_LIVE_FIX_VIDEO_PARAMS */

extern BOOLEAN XCIsLiveSubstitutionAvailable (XCONNECTION xconnection);
/* ========================================================================== */
/*                         SHIM IRIS LIVE API FUNCTIONS                       */
/* ========================================================================== */

/*============================================================================*/


/*************************************************************************************************/
/*  FUNCTION    :   Demux_DaiSdkSetDeviceConfigParams()                                          */
/*  DESCRIPTION :   set the configuration params specific to platform.                           */
/*  INPUTS      :   clock_user_jitter_in_ms - Clock Jitter  in MS                                */
/*                  is_config_descrambler_in_pb_chain -  SWTSP specific device config            */
/*                  is_config_pcr_baseline - SWTSP specific device config                        */
/*  OUTPUTS     :                                                                                */
/*  NOTES       :   None.                                                                        */
/*  RETURN      :   None                                                                         */
/*************************************************************************************************/
 void Demux_DaiSdkSetDeviceConfigParams(uint32_t clock_user_jitter_in_ms,
                                        bool is_config_descrambler_in_pb_chain,
                                        bool is_config_pcr_baseline )
{
    SYSTEM_STATUS sysconf_status;
    SYSTEMCONFIG_HANDLE dai_cfg_file_handle;
    bool is_audio_decoder_clock_source = TRUE;

    bool     is_avoid_dolby_plus_config;        /* whether configure the dolby plus audio support or not */
    bool     dynamic_baseline_enabled;

    is_config_descrambler_in_pb_chain = is_config_descrambler_in_pb_chain;

    sysconf_status = SYSTEMCONFIG_OpenFile(SHIM_IRIS_CONFIG_FILENAME,
                                           &dai_cfg_file_handle);
    if (!SYSTEM_STATUS_IS_OK(sysconf_status))
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR,
                  "Could not open DAI config file, status=0X%08x", sysconf_status);
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(sysconf_status = SYSTEMCONFIG_GetBooleanValue(dai_cfg_file_handle,
                                                                               "DAI_DEVICE_CONFIG",
                                                                               "DAI_AVOID_DOLBY_PLUS_CONFIG",
                                                                               &is_avoid_dolby_plus_config)))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,
                      "DAI_DEVICE config read failed for DAI_AVOID_DOLBY_PLUS_CONFIG  stat=0X%08x", sysconf_status);
        }
        else if (!SYSTEM_STATUS_IS_OK(sysconf_status = SYSTEMCONFIG_GetBooleanValue(dai_cfg_file_handle,
                                                                               "DAI_DEVICE_CONFIG",
                                                                               "DAI_CONFIG_DYNAMIC_BASELINE",
                                                                               &dynamic_baseline_enabled)))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,
                      "DAI_DEVICE config read failed for DAI_CONFIG_DYNAMIC_BASELINE stat=0X%08x", sysconf_status);
        }
        else if (!SYSTEM_STATUS_IS_OK(sysconf_status = SYSTEMCONFIG_GetBooleanValue(dai_cfg_file_handle,
                                                                               "DAI_DEVICE_CONFIG",
                                                                               "DAI_CONFIG_AUDIO_DECODER_BASELINE",
                                                                               &is_audio_decoder_clock_source)))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,
                      "DAI_DEVICE config read failed for DAI_CONFIG_DYNAMIC_BASELINE stat=0X%08x", sysconf_status);
        }
        sysconf_status = SYSTEMCONFIG_CloseFile(dai_cfg_file_handle);
        if (!SYSTEM_STATUS_IS_OK(sysconf_status))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"Could not close config file status=0X%08x", sysconf_status);
        }
    }

#ifdef IRIS_LIVE_SWESP
    SHIM_Iris_ConfigureSWESP(clock_user_jitter_in_ms);
#endif /* IRIS_LIVE_SWESP */

#ifdef IRIS_LIVE_SWTSP
    SHIM_Iris_ConfigureSWTSP(is_config_descrambler_in_pb_chain,
                            is_config_pcr_baseline,
                            is_avoid_dolby_plus_config,
                            is_audio_decoder_clock_source,
                            dynamic_baseline_enabled);
#endif /* IRIS_LIVE_SWTSP */

    DEMUX_DBG(FEATURE_DMX_CONFIG,
              DMX_IMP_MSG,
              "DAI Device Config: descrambler_in_pb_chain %u, clock_user_jitter %ums, avoid_dolby_plus_config %u, dynamic_bl_enabled %u",
              is_config_descrambler_in_pb_chain,
              clock_user_jitter_in_ms,
              is_avoid_dolby_plus_config,
              dynamic_baseline_enabled);
}

/******************************************************************************
 * Function:       SHIM_PostClockPrimedToCore
 * Inputs:         DEVICE_NO
 * Ouputs:         None
 * Returns:        None
 * Description:    This function will post Clock Primed notification to core
 ******************************************************************************/
void SHIM_PostClockPrimedToCore(DEVICE_NO decoder)
{
    OS_STATUS                 osStatus      = OS_NO_ERR;
    HDI_PL_CLOCK_PRIMED_XT    ClockPrimedPl = {0};

    ClockPrimedPl.xconnection = gVideoDecoder[decoder].xconnection;

    osStatus = OSQPostToCore(HDI_EV_CLOCK_PRIMED_XT,&ClockPrimedPl, sizeof(ClockPrimedPl));
    if (osStatus != OS_NO_ERR)
    {
        CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned error. retval = %d",osStatus);
    }
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_IsAttachAudioDecoderAsClockSource()                                     */
/*  DESCRIPTION :   Taking decision to attach audio decoder as  clock source.                    */
/*  INPUTS      :   xconnection - valid xcon                                                     */
/*                  es_pid - elementary pid                                                      */
/*  OUTPUTS     :   None.                                                                        */
/*  RETURNS     :   TRUE/FALSE                                                                   */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
bool SHIM_IsAttachAudioDecoderAsClockSource (XCONNECTION xconnection,
                                             USHORT es_pid)
{
    bool isAttach = TRUE;

#ifdef IRIS_LIVE_SWESP
    /* When some platforms such as TataSky ASLAN are configured with SWESP memory mode, decoder
     * stops consuming data when we tune from radio service without PCR to AV service.
     * Fix was to not configure decoder as clock source and leave the chain in free running mode.
     */
    if (XCIsLiveSubstitutionAvailable(xconnection))
    {
        isAttach = FALSE;
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MSG,
                  "skipping AUDIO clock source check for audio only service xcon %u",
                  xconnection);
    }
#elif IRIS_LIVE_SWTSP
    /* During clear pid call for audio, again clock sync device source is reattached with audio
     * decoder. This reattach call causing descrambling failure issue only in DAI enabled service
     * (SW mode). So skipping attach clock source call for audio decoder during clear pid.
     */
    if (XCIsLiveXConnection(xconnection) && (ESD_CLEAR_PID == es_pid))
    {
        isAttach = FALSE;
    }
#endif /* IRIS_LIVE_SWESP */

    return isAttach;
}

/******************************************************************************
 * Function:       SHIMIsNewFramePresentedEvent
 * Inputs:         decoder and events.
 * Ouputs:         TRUE or FALSE
 * Returns:        None
 * Description:    This APis decide to consider new frame event or not
 ******************************************************************************/
bool SHIMIsNewFramePresentedEvent(DEVICE_NO decoder, int events)
{
    bool isframepresentedevent = FALSE;

    /* In DMT6 platforms, PARAMETER_CHANGE not received when going from good
     * service to unauthorised service and back to good service resulting in
     * blank (FRAME_PRESENTED dropped by this logic). So this logic is disabled
     * in these platforms by enabling below define.
     */
#if !defined(SHIM_CONFIG_ALLOW_FRAME_PRESENT_BEFORE_PARAMS_UPDATE)
    if(XCIsLiveSubstitutionAvailable(gVideoDecoder[decoder].xconnection))
    {
        if(((events & VIDEO_DECODER_EVENT_FRAME_PRESENTED) && ((gVideoDecoder[decoder].bIsVideoParameterChanged)
            || (events & VIDEO_DECODER_EVENT_PARAMETER_CHANGE))))
        {
            isframepresentedevent = TRUE;
        }
    }
    else
#endif /* !defined(SHIM_CONFIG_ALLOW_FRAME_PRESENT_BEFORE_PARAMS_UPDATE) */
    {
        if(events & VIDEO_DECODER_EVENT_FRAME_PRESENTED)
        {
            isframepresentedevent = TRUE;
        }
    }

    return isframepresentedevent;
}

/******************************************************************************
 * Function:       SHIM_Iris_NotifyVideoDecoderStarted
 * Inputs:         decoder instance
 * Ouputs:
 * Returns:
 * Description:    Video decoder start handler from shim
 ******************************************************************************/
void SHIM_Iris_NotifyVideoDecoderStarted ( DEVICE_NO decoder )
{
#ifdef IRIS_LIVE_FIX_VIDEO_PARAMS
    gWaitForPictureParameter = FALSE;
#endif
    gVideoDecoder[decoder].bPostFirstVideoParamsChangedEvent = TRUE;
}

/* BEGIN_IRIS_LIVE_FIX_DYNAMIC_SUBT_WA */
/* PURPOSE: Caldero v3 platform video freeze in IRIS channel when dynamic subt change */
#ifdef IRIS_LIVE_FIX_DYNAMIC_SUBT_WA
/*************************************************************************************************/
/*  FUNCTION    :   HDISHIM_DEMUX_GetSubtitleCAEnableStatus()                                    */
/*  DESCRIPTION :   Get the Subtitle ca enabled status.                                          */
/*  INPUTS      :   None                                                                         */
/*  OUTPUTS     :   None.                                                                        */
/*  RETURNS     :   1) Scrambled subtitle if CA Verify done = TRUE, CA Verify not done = FALSE   */
/*                  2) Clear Subtitle = TRUE                                                     */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
BOOLEAN  HDISHIM_DEMUX_GetSubtitleCAEnableStatus (void)
{
    return is_ca_enabled_for_subtitle;
}

/*************************************************************************************************/
/*  FUNCTION    :   HDISHIM_DEMUX_UpdateSubtitleCAEnableStatus()                                 */
/*  DESCRIPTION :   Set the Subtitle ca enabled status                                           */
/*  INPUTS      :   ca_status - Set or Reset the subtitle CA status flag                         */
/*  OUTPUTS     :   None.                                                                        */
/*  RETURNS     :   None.                                                                        */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   CORE_4_0                                                                     */
/*************************************************************************************************/
void HDISHIM_DEMUX_UpdateSubtitleCAEnableStatus (BOOLEAN ca_status)
{
    is_ca_enabled_for_subtitle = ca_status;
}
#endif
/* END_IRIS_LIVE_FIX_DYNAMIC_SUBT_WA */


#ifdef IRIS_LIVE_FIX_VIDEO_PARAMS
/******************************************************************************************
 * Function:       SHIM_Iris_CheckVideoParamsValid
 * Inputs:         decoder instance
 * Ouputs:         timout value of picture not updated
 * Returns:
 * Description:    Validate picture parameter from decoder and report timeput if any error
 ******************************************************************************************/
void SHIM_Iris_CheckVideoParamsValid ( DEVICE_NO decoder, unsigned long int *p_timeout )
{
    HDI_PL_VIDEO_STATUS_CHANGED_XT videoStatusPl = {0};
    VIDEO_SCAN_MODE scan_mode;
    VIDEO_HDR_PARAMS    hdr_params = {0};
    HDI_STATUS status;

    GetVideoStatus(decoder,
                  &(videoStatusPl.video_state),
                  &scan_mode,
                  &hdr_params);

    if( gWaitForPictureParameter == FALSE )
    {
        if( videoStatusPl.video_state.horz_size == 0 || \
            videoStatusPl.video_state.vert_size == 0 )
        {
            gWaitForPictureParameter = TRUE;
            /*Since video parameters are still invalid, setting up the thread
            *timeout value to 50ms. After this timeout,video parameter values
            *is again queried in driver, if its valid then post parameter
            *change event again*/
            *p_timeout = VIDEO_PARAMETER_EVENT_RETRY_DELAY;
        }
    }
    else
    {
        if( (videoStatusPl.video_state.horz_size != 0) && \
           (videoStatusPl.video_state.vert_size != 0) )
        {
            status=SHIMHandleVideoDecoderEvents(decoder,VIDEO_DECODER_EVENT_PARAMETER_CHANGE);
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,
                             "video decoder parameter changed for decoder_no:%d",
                             decoder);
            if(OK != status)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,
                             "SHIMHandleVideoDecoderEvents failed returned %d",
                             status);
            }
            gWaitForPictureParameter = FALSE;
            *p_timeout = SHIM_INFINITE_TIMEOUT;
        }
    }

}

/******************************************************************************
 * Function:       SHIM_Iris_IsWaitForValidPictureParamEvent
 * Inputs:
 * Ouputs:
 * Returns:        valid picture params are updated or not
 * Description:    Return valid picutre is updated or not
 ******************************************************************************/

bool SHIM_Iris_IsWaitForValidPictureParamEvent (void )
{
    return gWaitForPictureParameter;
}

#endif /* IRIS_LIVE_FIX_VIDEO_PARAMS */

