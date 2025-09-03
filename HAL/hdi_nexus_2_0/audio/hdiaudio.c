#include "ucos.h"

/* NDS include files */
#include "hditype.h"
#include "xtvtypes.h"
#include "bstd.h"
#include "type.h"

#include "hdiaudio.h"
#include "hdievent.h"

#include "nexus_simple_audio_decoder.h"
//#include "nexus_simple_audio_playback.h"
#include "nexus_audio_output.h"
#include "nexus_audio_dac.h"
#include "nexus_spdif_output.h"
#include "hdidemux_impl.h"
#include "nxclient_global.h"

#include "diagout.h"

BDBG_MODULE(hdiaudio);

#ifdef _DEBUG
#define DBG_MSG_AUDIO(X)        //NEXUS_SHIM_MSG(X)
#define DBG_WRN_AUDIO(X)        //NEXUS_SHIM_WRN(X)
#define DBG_ERR_AUDIO(X)         NEXUS_SHIM_ERR(X)
#else
#define DBG_MSG_AUDIO(X)
#define DBG_WRN_AUDIO(X)
#define DBG_ERR_AUDIO(X)
#endif //_DEBUG

/****************************************************************************
    Macros, Defines and Enums
****************************************************************************/

typedef enum eAudioDecoderType
{
    eAudioDecoderTypeDecode = 0,
    eAudioDecoderTypeMax

} eAudioDecoderType;

typedef enum eAudioDecoderState
{
    eAudioDecoderStateStopped       =   0,
    eAudioDecoderStateStopPending   =   1,
    eAudioDecoderStateStartPending  =   2,
    eAudioDecoderStateStarted       =   3,

} eAudioDecoderState;

#define UINTY_GAIN_ZERO         0

#define mMapNexuxMpegLayer(x)   (x == NEXUS_AudioMpegLayer_e1) ? 1 : \
                                (x == NEXUS_AudioMpegLayer_e2) ? 2 : \
                                (x == NEXUS_AudioMpegLayer_e3) ? 3 : -1

#define mMapNexusMpegMode(x)    (x == NEXUS_AudioMpegChannelMode_eStereo) ? STEREO_MODE : \
                                (x == NEXUS_AudioMpegChannelMode_eIntensityStereo) ? JOINT_STEREO_MODE : \
                                (x == NEXUS_AudioMpegChannelMode_eDualChannel) ? DUAL_CHANNEL_MODE : \
                                (x == NEXUS_AudioMpegChannelMode_eSingleChannel) ? SINGLE_CHANNEL_MODE : -1

#define mMapNexusMpegSampleRate(x) (x == 48000) ? SAMPLING_48 : \
                                   (x == 44100) ? SAMPLING_44_1 : \
                                   (x == 32000) ? SAMPLING_32 : -1

#define mMapHDIAC3Downmix(x)     (x == SURROUND_STEREO) ? NEXUS_AudioDecoderDolbyStereoDownmixMode_eDolbySurroundCompatible : \
                                (x == CONVENTIONAL_STEREO) ? NEXUS_AudioDecoderDolbyStereoDownmixMode_eStandard : -1

#define mMapHDIAudioRouting(x)     (x == AUDIO_NORMAL) ? NEXUS_AudioDecoderDualMonoMode_eStereo : \
                                (x == AUDIO_LEFT) ? NEXUS_AudioDecoderDualMonoMode_eLeft : \
                                (x == AUDIO_RIGHT) ? NEXUS_AudioDecoderDualMonoMode_eRight : \
                                (x == AUDIO_MONO) ? NEXUS_AudioDecoderDualMonoMode_eMix : -1

#define HDI_STATE_CHANGE                    0x0001
#define HDI_AUDIO_CODING_STANDARD_CHANGE    0x0002
#define HDI_AUDIO_DECODING_PARMS_CHANGE     0x0004
#define NUM_AUDIO_DECODERS                  1

typedef struct tAudioDriver
{
    Mutex_t                                 *hAudioMutex;
    DIGITAL_AUDIO_SOURCES                   CurrentSpdifMode;
    AUDIO_STATUS                            CurrentAudioStatus;
    XCONNECTION                             Xconn;
    bool                                    DecoderEnabled;
    eAudioDecoderState                      AudioDecoderState[eAudioDecoderTypeMax];
    AUDIO_STATE                             LastReportedState;
    const AudioConfig                       *pAudioConfig;
    BOOLEAN                                 bAudioMute;
    OPERATING_MODES                         operatingMode;

    bool                                    bLiveAudioStarted[eAudioDecoderTypeMax];
    bool                                    bIsStarted;
    BOOLEAN                                 bHasHdmiOutput;
    BOOLEAN                                 bHasSpdifOutput;

    HDI_PL_AUDIO_STATUS_CHANGED_XT          AudioStatus;

    NEXUS_SimpleAudioDecoderHandle          hAudioDecoder[eAudioDecoderTypeMax];
    NEXUS_SimpleAudioDecoderStartSettings   DecoderStartSettings;
    NEXUS_PidChannelHandle                  hAudioPidChannel;

} tAudioDriver;

static tAudioDriver     gAudioDriver;
static DOLBY_OP_MODE    gDolbyOpMode;
static AC3_DYN_RANGE    gAc3DynRange;

DEVICE_NO g_decoder;

#define AUDIO_SOURCE_CHANGED_EVENT          1
#define AUDIO_LOCK_CHANGED_EVENT            2
#define AUDIO_FIRST_PTS_EVENT               3
#define AUDIO_STREAM_STATUS_AVAILABLE_EVENT 4
#define AUDIO_DEMUX_CHANGED_EVENT           5

typedef struct _audio_update_pl
{
    unsigned int    enable_decoder_count;
    tAudioDriver    *pst_decoder;

} audio_update_pl;

#define     audio_update_q_size        255
OS_EVENT    *audio_update_ev_queue;
void        *audio_update_queue[audio_update_q_size];
static void Audio_Update_Task(void *param);

static HDI_STATUS AUDIO_P_GetXconnection(DEVICE_NO decoder, XCONNECTION *pXconn);
static bool AUDIO_P_EnabledAVDevice(DEVICE_NO decoder);
static HDI_STATUS AUDIO_P_IsValidAVDevice(DEVICE_NO decoder);
static HDI_STATUS AUDIO_P_SetAudioMute (BOOLEAN mute);

static void AUDIO_P_DemuxChanged_Callback(void *context, int param)
{
    HDI_STATUS      hdiStatus;
    audio_update_pl st_audio_update_pl;

    if(context == NULL)
    {
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received param is NULL"));
        return;
    }
    st_audio_update_pl.enable_decoder_count = param;
    st_audio_update_pl.pst_decoder          = (tAudioDriver *)context;

    if(OK != (hdiStatus = OSQPostPayload(audio_update_ev_queue, AUDIO_DEMUX_CHANGED_EVENT, &st_audio_update_pl, sizeof(audio_update_pl))))
    {
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "context 0x%X, param %d status %d", context, param, hdiStatus));
    }
    DBG_WRN_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "AUDIO_DEMUX_CHANGED_EVENT"));
}

static void AUDIO_P_SourceChangedCallback(void *context, int param)
{
    HDI_STATUS      hdiStatus;
    audio_update_pl st_audio_update_pl;

    if(context == NULL)
    {
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received param is NULL"));
        return;
    }
    st_audio_update_pl.enable_decoder_count = param;
    st_audio_update_pl.pst_decoder          = (tAudioDriver *)context;

    if(OK != (hdiStatus = OSQPostPayload(audio_update_ev_queue, AUDIO_SOURCE_CHANGED_EVENT, &st_audio_update_pl, sizeof(audio_update_pl))))
    {
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "context 0x%X, param %d status %d", context, param, hdiStatus));
    }
    DBG_WRN_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "AUDIO_SOURCE_CHANGED_EVENT"));
}

static void AUDIO_P_LockChangedCallback(void *context, int param)
{
    HDI_STATUS      hdiStatus;
    audio_update_pl st_audio_update_pl;

    if(context == NULL)
    {
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received param is NULL"));
        return;
    }
    st_audio_update_pl.enable_decoder_count = param;
    st_audio_update_pl.pst_decoder          = (tAudioDriver *)context;

    if(OK != (hdiStatus = OSQPostPayload(audio_update_ev_queue, AUDIO_LOCK_CHANGED_EVENT, &st_audio_update_pl, sizeof(audio_update_pl))))
    {
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "context 0x%X, param %d status %d", context, param, hdiStatus));
    }
    DBG_WRN_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "AUDIO_LOCK_CHANGED_EVENT"));
}

static void AUDIO_P_FirstPtsCallback(void *context, int param)
{
    HDI_STATUS      hdiStatus;
    audio_update_pl st_audio_update_pl;

    if(context == NULL)
    {
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received param is NULL"));
        return;
    }
    st_audio_update_pl.enable_decoder_count = param;
    st_audio_update_pl.pst_decoder          = (tAudioDriver *)context;

    if(OK != (hdiStatus = OSQPostPayload(audio_update_ev_queue, AUDIO_FIRST_PTS_EVENT, &st_audio_update_pl, sizeof(audio_update_pl))))
    {
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "context 0x%X, param %d status %d", context, param, hdiStatus));
    }
    DBG_WRN_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "AUDIO_FIRST_PTS_EVENT"));
}

static void AUDIO_P_StreamStatusAvailableCallback(void *context, int param)
{
    HDI_STATUS      hdiStatus;
    audio_update_pl st_audio_update_pl;

    if(context == NULL)
    {
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received param is NULL"));
        return;
    }
    st_audio_update_pl.enable_decoder_count = param;
    st_audio_update_pl.pst_decoder          = (tAudioDriver *)context;

    if(OK != (hdiStatus = OSQPostPayload(audio_update_ev_queue, AUDIO_STREAM_STATUS_AVAILABLE_EVENT, &st_audio_update_pl, sizeof(audio_update_pl))))
    {
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "context 0x%X, param %d status %d", context, param, hdiStatus));
    }
    DBG_WRN_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "AUDIO_STREAM_STATUS_AVAILABLE_EVENT"));
}

static void Audio_Update_Task(void *param)
{
    static bool                     IsDecoderRunning    = false;
    NEXUS_Error                     ret_val             = 0;
    UBYTE                           err;
    XCONNECTION                     Xconn;
    NEXUS_AudioDecoderStatus        DecoderStatus;
    HDI_PL_AUDIO_STATUS_CHANGED_XT  AudioStatus;
    const char                      *asAudioState[] = {"AUDIO_RUNNING", "AUDIO_STOPPED", "AUDIO_ERROR"};

    OSMsg                           *msg        = NULL;
    void                            *payload    = NULL;
    ULONG                           msg_event   = 0;
    ULONG                           wait_time   = 500;
    audio_update_pl                 *pst_audio_update_pl;
    unsigned int                    enable_decoder_count;
    tAudioDriver                    *pDecoder   = NULL;

    while(1)
    {
        if(NULL == (msg = OSQPend(audio_update_ev_queue, wait_time, &err)))
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Q empty"));
            continue;
        }
        Mutex_Lock(gAudioDriver.hAudioMutex);

        msg_event   = msg->msg_ev;
        payload     = msg->msg_pl;

        pst_audio_update_pl     = (audio_update_pl *)payload;
        pDecoder                = pst_audio_update_pl->pst_decoder;
        enable_decoder_count    = pst_audio_update_pl->enable_decoder_count;

        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "msg_event %d", msg_event));

        switch(msg_event)
        {
            case AUDIO_SOURCE_CHANGED_EVENT:
            case AUDIO_LOCK_CHANGED_EVENT:
            case AUDIO_FIRST_PTS_EVENT:
            case AUDIO_STREAM_STATUS_AVAILABLE_EVENT:
            {
                ret_val = NEXUS_SimpleAudioDecoder_GetStatus(gAudioDriver.hAudioDecoder[eAudioDecoderTypeDecode], &DecoderStatus);

                if(DecoderStatus.valid && (DecoderStatus.started == NEXUS_AudioRunningState_eStarted))
                {
                    switch(DecoderStatus.codec)
                    {
                        case NEXUS_AudioCodec_eMpeg:
                        {
                            AudioStatus.audio_state.standard_id                                 = MPEG;
                            AudioStatus.audio_state.parameters.mpeg_status.layer                = mMapNexuxMpegLayer(DecoderStatus.codecStatus.mpeg.layer);
                            AudioStatus.audio_state.parameters.mpeg_status.mode                 = mMapNexusMpegMode(DecoderStatus.codecStatus.mpeg.channelMode);
                            AudioStatus.audio_state.parameters.mpeg_status.sampling_frequency   = mMapNexusMpegSampleRate(DecoderStatus.sampleRate);

                            DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "standard_id = %d, mpeg layer = %d, mpeg mode = %d, sampling rate = %d"
                                                        , AudioStatus.audio_state.standard_id
                                                        , AudioStatus.audio_state.parameters.mpeg_status.layer
                                                        , AudioStatus.audio_state.parameters.mpeg_status.mode
                                                        , AudioStatus.audio_state.parameters.mpeg_status.sampling_frequency));
                        }
                        break;

                        case NEXUS_AudioCodec_eAac:
                        case NEXUS_AudioCodec_eAacPlus: //NEXUS_AudioCodec_eAacPlusLoas
                        case NEXUS_AudioCodec_eAacPlusAdts:
                        {
                            DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "codec %d", DecoderStatus.codec));
                            /*Nothing for this because there is no union for AAC*/
                        }
                        break;

                        case NEXUS_AudioCodec_eAc3:
                        case NEXUS_AudioCodec_eAc3Plus:
                        {
                            /*To do when AC3 will be supported*/
                            AudioStatus.audio_state.standard_id = AC3;
                            DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "codec %d", DecoderStatus.codec));
                        }
                        break;

                        default:
                            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unknown codec %d", DecoderStatus.codec));
                        break;
                    }
                    AudioStatus.audio_state.state = AUDIO_RUNNING;

                    /*Audio Unlock -> Audio lock: Fill all payloads as possible*/
                    if(gAudioDriver.AudioStatus.audio_state.state !=  AUDIO_RUNNING)
                    {
                        AudioStatus.change_mask = HDI_STATE_CHANGE | HDI_AUDIO_CODING_STANDARD_CHANGE | HDI_AUDIO_DECODING_PARMS_CHANGE;
                    }
                    /*Audio lock-> Audio lock: It means sourcechanged callback from audio decoder*/
                    else
                    {
                        /*This case will not happen in BCM hdi driver. It's unlock case*/
                        if(gAudioDriver.AudioStatus.audio_state.standard_id != AudioStatus.audio_state.standard_id)
                        {
                            AudioStatus.change_mask |= HDI_AUDIO_CODING_STANDARD_CHANGE;
                        }
                        /*Sourcechanged callback is not fully verified with current audio raptor to happens for mode or samplerate change*/
                        if(AudioStatus.audio_state.standard_id == MPEG)
                        {
                            if(!memcmp(&gAudioDriver.AudioStatus.audio_state.parameters,
                                            &AudioStatus.audio_state.parameters, sizeof(HDI_PL_AUDIO_STATUS_CHANGED_XT)))
                            {
                                AudioStatus.change_mask |= HDI_AUDIO_DECODING_PARMS_CHANGE;
                            }
                        }
                        else
                        {
                            /*To do when AC3 will be supported*/
                        }
                    }
                    AUDIO_P_GetXconnection(0, &Xconn);

                    AudioStatus.xconnection         = Xconn;
                    gAudioDriver.LastReportedState  = AUDIO_RUNNING;

                    OSQPostToCore(HDI_EV_AUDIO_STATUS_CHANGED_XT, &AudioStatus, sizeof(HDI_PL_AUDIO_STATUS_CHANGED_XT));

                    IsDecoderRunning = true;
                    DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "New STATE: %s", asAudioState[AudioStatus.audio_state.state]));
                }
                else
                {
                    gAudioDriver.LastReportedState  = AUDIO_STOPPED;

                    AudioStatus.audio_state.state   = AUDIO_STOPPED;
                    AudioStatus.xconnection         = Xconn;

                    OSQPostToCore(HDI_EV_AUDIO_STATUS_CHANGED_XT, &AudioStatus, sizeof(HDI_PL_AUDIO_STATUS_CHANGED_XT));

                    IsDecoderRunning = false;
                }
            }
            break;

            case AUDIO_DEMUX_CHANGED_EVENT:
            {
                DEMUX_DemuxStatus   demuxStatus;
                NEXUS_Error         ErrorCode;
                XCONNECTION         Xconn;
                HDI_STATUS          RetCode = OK;

                if(OK != (RetCode = AUDIO_P_GetXconnection(0, &Xconn)))
                {
                    DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NO_XCONNECTION"));
                    RetCode = NOT_OK;
                    break;
                }
                else if(DEMUX_GetDemuxStatus(Xconn, &demuxStatus) != OK)
                {
                    DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error getting the Demux state."));
                    RetCode = NOT_OK;
                    break;
                }

                if(gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] == eAudioDecoderStateStarted)
                {
                    NEXUS_AudioDecoder_Stop(gAudioDriver.hAudioDecoder[eAudioDecoderTypeDecode]);
                    gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] = eAudioDecoderStateStartPending;
                    gAudioDriver.bLiveAudioStarted[eAudioDecoderTypeDecode] = false;
                }

                if(gAudioDriver.AudioStatus.audio_state.state == AUDIO_RUNNING)
                {
                    gAudioDriver.AudioStatus.audio_state.state  = AUDIO_STOPPED;
                    gAudioDriver.AudioStatus.change_mask        = HDI_STATE_CHANGE;
                    gAudioDriver.AudioStatus.xconnection        = Xconn;

                    OSQPostToCore(HDI_EV_AUDIO_STATUS_CHANGED_XT, &gAudioDriver.AudioStatus, sizeof(HDI_PL_AUDIO_STATUS_CHANGED_XT));

                    gAudioDriver.LastReportedState = AUDIO_STOPPED;

                    DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "New STATE: %s", "AUDIO_STOPPED"));
                }
                gAudioDriver.hAudioPidChannel = demuxStatus.audioPidChannel;

                NEXUS_SimpleAudioDecoder_GetDefaultStartSettings(&gAudioDriver.DecoderStartSettings);

                gAudioDriver.DecoderStartSettings.primary.pidChannel    = demuxStatus.audioPidChannel;
                gAudioDriver.DecoderStartSettings.primary.codec         = demuxStatus.audioCodec;
                //gAudioDriver.DecoderStartSettings.primary.stcChannel    = demuxStatus.stcChannel;

                if(gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] == eAudioDecoderStateStartPending)
                {
                    DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Started the decoder "));

                    if(NEXUS_SUCCESS != (ErrorCode = NEXUS_SimpleAudioDecoder_Start(gAudioDriver.hAudioDecoder[eAudioDecoderTypeDecode],
                                                                                    &gAudioDriver.DecoderStartSettings)))
                    {
                        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error restarting audio decoder "));
                        RetCode = NOT_OK;
                        break;
                    }
                    else
                    {
                        gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] = eAudioDecoderStateStarted;
                        gAudioDriver.bLiveAudioStarted[eAudioDecoderTypeDecode] = true;
                    }
                }
            }
            break;
        }
        gAudioDriver.AudioStatus = AudioStatus;

        OSFreeMsgBuffer(msg);

        Mutex_Unlock(gAudioDriver.hAudioMutex);
    }
}

void *get_audio_decoder(void)
{
    DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TBD - please change this....0x%X", gAudioDriver.hAudioDecoder[0]));
    return gAudioDriver.hAudioDecoder[0];
}

void set_audio_decoder(void)
{
    gAudioDriver.hAudioDecoder[0] = g_BspCfgHandles.hAudioDecoder[0];
    gAudioDriver.hAudioDecoder[1] = g_BspCfgHandles.hAudioDecoder[1];
}

HDI_STATUS AUDIO_Init(void)
{
    int                             Count;
    NEXUS_Error                     ret_val = 0;
    BERR_Code                       rc      = BERR_SUCCESS;
    NEXUS_AudioDecoderCodecSettings AudioDecoderCodecSettings;

    gAudioDriver.hAudioDecoder[eAudioDecoderTypeDecode] = g_BspCfgHandles.hAudioDecoder[0];

    NEXUS_SimpleAudioDecoder_GetCodecSettings(gAudioDriver.hAudioDecoder[eAudioDecoderTypeDecode],
                                                NEXUS_SimpleAudioDecoderSelector_ePrimary,
                                                NEXUS_AudioCodec_eAacPlus,
                                                &AudioDecoderCodecSettings);

    AudioDecoderCodecSettings.codec                                 = NEXUS_AudioCodec_eAacPlus;
    AudioDecoderCodecSettings.codecSettings.aacPlus.drcMode         = NEXUS_AudioDecoderDolbyPulseDrcMode_eRf;
    AudioDecoderCodecSettings.codecSettings.aacPlus.drcTargetLevel  = AUDIO_AAC_DRC_TARGET_LEVEL;

    NEXUS_SimpleAudioDecoder_SetCodecSettings(gAudioDriver.hAudioDecoder[eAudioDecoderTypeDecode],
                                                NEXUS_SimpleAudioDecoderSelector_ePrimary,
                                                &AudioDecoderCodecSettings);

    NEXUS_SimpleAudioDecoder_GetCodecSettings(gAudioDriver.hAudioDecoder[eAudioDecoderTypeDecode],
                                                NEXUS_SimpleAudioDecoderSelector_ePrimary,
                                                NEXUS_AudioCodec_eAac,
                                                &AudioDecoderCodecSettings);

    AudioDecoderCodecSettings.codec                             = NEXUS_AudioCodec_eAac;
    AudioDecoderCodecSettings.codecSettings.aac.drcMode         = NEXUS_AudioDecoderDolbyPulseDrcMode_eRf;
    AudioDecoderCodecSettings.codecSettings.aac.drcTargetLevel  = AUDIO_AAC_DRC_TARGET_LEVEL;

    NEXUS_SimpleAudioDecoder_SetCodecSettings(gAudioDriver.hAudioDecoder[eAudioDecoderTypeDecode],
                                                NEXUS_SimpleAudioDecoderSelector_ePrimary,
                                                &AudioDecoderCodecSettings);
    gAudioDriver.bHasHdmiOutput     = true;
    gAudioDriver.bHasSpdifOutput    = true;

    for(Count = 0; Count < eAudioDecoderTypeMax; Count++)
    {
        gAudioDriver.AudioDecoderState[Count] = eAudioDecoderStateStopped;
        gAudioDriver.bLiveAudioStarted[Count] = false;
    }

    GetAudioConfig(&(gAudioDriver.pAudioConfig));

    {
        NxClient_AudioSettings      OutputSettings;
        NEXUS_AudioOutputSettings   OOutputSettings;
        BYTE                        left_level,
                                    right_level;
        int                         leftadj,
                                    rightadj;

        left_level = right_level = UINTY_GAIN_ZERO - MIN_AUDIO_LEVEL;

        if(gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType == NEXUS_AudioVolumeType_eDecibel)
        {
            leftadj     = gAudioDriver.pAudioConfig->AudioLevels.AudioVolumeTblDb[left_level];
            rightadj    = gAudioDriver.pAudioConfig->AudioLevels.AudioVolumeTblDb[right_level];
        }
        else
        {
            leftadj     = left_level * (NEXUS_AUDIO_VOLUME_LINEAR_NORMAL- NEXUS_AUDIO_VOLUME_LINEAR_MIN) / (NUM_AUDIO_LEVELS - 1);
            rightadj    = right_level * (NEXUS_AUDIO_VOLUME_LINEAR_NORMAL- NEXUS_AUDIO_VOLUME_LINEAR_MIN) / (NUM_AUDIO_LEVELS - 1);
        }
        NxClient_GetAudioSettings(&OutputSettings);

        OutputSettings.dac.volumeType   = gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType;
        OutputSettings.dac.leftVolume   = leftadj;
        OutputSettings.dac.rightVolume  = rightadj;
        OutputSettings.dac.muted        = false;

        if(gAudioDriver.bHasHdmiOutput)
        {
            OutputSettings.hdmi.volumeType   = gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType;
            OutputSettings.hdmi.leftVolume   = leftadj;
            OutputSettings.hdmi.rightVolume  = rightadj;
            OutputSettings.hdmi.muted        = false;
        }

        if(gAudioDriver.bHasSpdifOutput)
        {
            OutputSettings.spdif.volumeType   = gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType;
            OutputSettings.spdif.leftVolume   = leftadj;
            OutputSettings.spdif.rightVolume  = rightadj;
            OutputSettings.spdif.muted        = false;
        }

        if(NEXUS_SUCCESS != (ret_val = NxClient_SetAudioSettings(&OutputSettings)))
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error starting the Audio decoder."));
        }
        gAudioDriver.bAudioMute = false;
    }
    CORESetAudioLimits(gAudioDriver.pAudioConfig->AudioLevels.minAudioLevel,
                        gAudioDriver.pAudioConfig->AudioLevels.maxAudioLevel,
                        gAudioDriver.pAudioConfig->AudioLevels.balanceControl);

    CORESetDigitalAudioDelayLimit(0, 50);
    CORESetDigitalAudioDelayLimit(1, 50);
    CORESetIEC958AudioDelayLimit(50);

    gAudioDriver.LastReportedState              = AUDIO_STOPPED;
    gAudioDriver.AudioStatus.audio_state.state  = AUDIO_STOPPED;

    if(OK != (rc = Mutex_Init(&gAudioDriver.hAudioMutex, NULL)))
    {
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to create AudioMutex"));
        return NOT_OK;
    }

    if(NULL == (audio_update_ev_queue = OSQCreate(audio_update_queue, audio_update_q_size)))
    {
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "audio_update_ev_queue is NULL"));
        return NOT_OK;
    }

    if(OK != OSAddTask(Audio_Update_Task, 150, NULL, 32 * 1024))
    {
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error in creating audio_Update_Task"));
        return NOT_OK;
    }

    DEMUX_RegisterAudioCallback((DEMUX_Callback) AUDIO_P_DemuxChanged_Callback, &gAudioDriver, 0);

    return OK;
}

static HDI_STATUS AUDIO_P_SetAudioMute(BOOLEAN mute)
{
    NxClient_AudioSettings  OutputSettings;
    NEXUS_Error             ErrorCode;
    HDI_STATUS              RetCode = OK;

    if((mute != TRUE) && (mute != FALSE))
    {
        return PARAMETER_ERROR;
    }

    NxClient_GetAudioSettings(&OutputSettings);

    DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Set Audio mute GetSettings M[%d] LV[%d] RV[%d]"
                                            , OutputSettings.muted
                                            , OutputSettings.leftVolume
                                            , OutputSettings.rightVolume));
    if(mute)
    {
        OutputSettings.muted        = true;
        OutputSettings.dac.muted    = true;
    }
    else
    {
        OutputSettings.muted        = false;
        OutputSettings.dac.muted    = false;
    }

    if(gAudioDriver.bHasHdmiOutput)
    {
        NxClient_GetAudioSettings(&OutputSettings);

        if(mute)
        {
            OutputSettings.muted        = true;
            OutputSettings.hdmi.muted   = true;
        }
        else
        {
            OutputSettings.muted        = false;
            OutputSettings.hdmi.muted   = false;
        }
    }

    if(gAudioDriver.bHasSpdifOutput)
    {
        if(mute)
        {
            OutputSettings.muted        = true;
            OutputSettings.spdif.muted  = true;
        }
        else
        {
            OutputSettings.muted        = false;
            OutputSettings.spdif.muted  = false;
        }
    }

    if(NEXUS_SUCCESS != (ErrorCode = NxClient_SetAudioSettings(&OutputSettings)))
    {
        RetCode = NOT_OK;
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error setting mute"));
    }
    return RetCode;
}

HDI_STATUS AUDIO_SetOperatingMode(OPERATING_MODES mode)
{
    HDI_STATUS hdiStatus = OK;

    Mutex_Lock(gAudioDriver.hAudioMutex);

    if (gAudioDriver.operatingMode == mode)
    {
        goto noErrComplete;
    }

    switch (mode)
    {
        case NORMAL_MODE:
        {
            if (gAudioDriver.bAudioMute == FALSE)
            {
                AUDIO_P_SetAudioMute(false);
            }
        }
        break;

        case STANDBY_MODE:
        {
            if(gAudioDriver.bAudioMute == FALSE)
            {
                AUDIO_P_SetAudioMute(true);
            }
        }
        break;

        case SHUTDOWN_MODE:
        {
            /* Clean up */
        }
        break;

        default:
        {
            hdiStatus = PARAMETER_ERROR;
            goto errComplete;
        }
        break;
    }

    gAudioDriver.operatingMode = mode;

errComplete:
noErrComplete:
    Mutex_Unlock(gAudioDriver.hAudioMutex);

    return hdiStatus;
}

HDI_STATUS AUDIO_DisableDecoder(DEVICE_NO decoder)
{
    Mutex_Lock(gAudioDriver.hAudioMutex);

    DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "[%ld]", decoder));
    gAudioDriver.DecoderEnabled = false;

    Mutex_Unlock(gAudioDriver.hAudioMutex);
    return OK;
}

HDI_STATUS AUDIO_EnableDecoder(XCONNECTION xconn, DEVICE_NO decoder)
{
    Mutex_Lock(gAudioDriver.hAudioMutex);

    DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld : xconn %d", decoder, xconn));
    gAudioDriver.Xconn          = xconn;
    gAudioDriver.DecoderEnabled = true;

    Mutex_Unlock(gAudioDriver.hAudioMutex);
    return OK;
}

bool AUDIO_IsDecoderStarted(DEVICE_NO decoder)
{
    bool ret_val = 0;

    Mutex_Lock(gAudioDriver.hAudioMutex);

    ret_val = gAudioDriver.bIsStarted;

    Mutex_Unlock(gAudioDriver.hAudioMutex);

    return ret_val;
}

static HDI_STATUS AUDIO_P_GetXconnection(DEVICE_NO decoder, XCONNECTION *pXconn)
{
    HDI_STATUS RetCode;

    Mutex_Lock(gAudioDriver.hAudioMutex);

    if(gAudioDriver.DecoderEnabled)
    {
        *pXconn = gAudioDriver.Xconn;
        RetCode = OK;
    }
    else
    {
        RetCode = NO_XCONNECTION;
        *pXconn = 0;
    }
    Mutex_Unlock(gAudioDriver.hAudioMutex);
    return RetCode;
}

static HDI_STATUS AUDIO_P_IsValidAVDevice(DEVICE_NO decoder)
{
    if(decoder >= NUM_AUDIO_DECODERS)
    {
        return PARAMETER_ERROR;
    }
    return OK;
}

static bool AUDIO_P_EnabledAVDevice(DEVICE_NO decoder)
{
    bool ret_val = 0;

    Mutex_Lock(gAudioDriver.hAudioMutex);

    ret_val = gAudioDriver.DecoderEnabled;

    Mutex_Unlock(gAudioDriver.hAudioMutex);

    return ret_val;
}

HDI_STATUS HDIStartAudioXt(DEVICE_NO decoder)
{
    NEXUS_Error                         ErrorCode;
    HDI_STATUS                          RetCode = OK;
    NEXUS_SimpleAudioDecoderSettings    DecoderSettings;
    DEMUX_DemuxStatus                   demuxStatus;
    XCONNECTION                         Xconn;
    static unsigned int                 enable_decoder_count = 0

    DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %d", decoder));

    Mutex_Lock(gAudioDriver.hAudioMutex);

    do
    {
        if (!AUDIO_P_EnabledAVDevice(decoder))
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "No X connection "));
            RetCode = NO_XCONNECTION;
            break;
        }
        else if(OK != (RetCode = AUDIO_P_GetXconnection(0, &Xconn)))
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, " Get X Connection "));
            RetCode = NO_XCONNECTION;
            break;
        }
        else if(DEMUX_GetDemuxStatus(Xconn, &demuxStatus) != OK)
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "StartAVDevice -  Get DemuxStatus Xcon[%lu] demux:AudCodec[%d] AudPidChnl[%#X] PcrPidchnl[%#X] Stc[%#X]"
                                                                    ,    Xconn
                                                                    ,    demuxStatus.audioCodec
                                                                    ,    demuxStatus.audioPidChannel
                                                                    ,    demuxStatus.pcrPidChannel
                                                                    ,    demuxStatus.stcChannel ));
            RetCode = NO_PID;
            break;
        }
        else if(demuxStatus.audioPidChannel == NULL)
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "StartAVDevice - Ko:NULL AudioPIDChannel "));
            RetCode = NO_PID;
            break;
        }
        g_decoder                       = decoder;
        gAudioDriver.hAudioPidChannel    = demuxStatus.audioPidChannel;

        NEXUS_SimpleAudioDecoder_GetSettings(gAudioDriver.hAudioDecoder[eAudioDecoderTypeDecode], &DecoderSettings);

        ++enable_decoder_count;

        DecoderSettings.primary.sourceChanged.callback  = AUDIO_P_SourceChangedCallback;
        DecoderSettings.primary.sourceChanged.context   = &gAudioDriver;
        DecoderSettings.primary.sourceChanged.param     = enable_decoder_count;

        DecoderSettings.primary.lockChanged.callback    = AUDIO_P_LockChangedCallback;
        DecoderSettings.primary.lockChanged.context     = &gAudioDriver;
        DecoderSettings.primary.lockChanged.param       = enable_decoder_count;

        DecoderSettings.primary.firstPts.callback       = AUDIO_P_FirstPtsCallback;
        DecoderSettings.primary.firstPts.context        = &gAudioDriver;
        DecoderSettings.primary.firstPts.param          = enable_decoder_count;

        DecoderSettings.primary.streamStatusAvailable.callback = AUDIO_P_StreamStatusAvailableCallback;
        DecoderSettings.primary.streamStatusAvailable.context   = &gAudioDriver;
        DecoderSettings.primary.streamStatusAvailable.param     = enable_decoder_count;

        if(NEXUS_SUCCESS != (ErrorCode = NEXUS_SimpleAudioDecoder_SetSettings(gAudioDriver.hAudioDecoder[eAudioDecoderTypeDecode],
                                                                                &DecoderSettings)))
        {
            DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "audioCodec %d, AudioDecoderState %d, pidChannel 0x%X",
                                        demuxStatus.audioCodec,
                                        gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode],
                                        gAudioDriver.DecoderStartSettings.primary.pidChannel));
        }
        NEXUS_SimpleAudioDecoder_GetDefaultStartSettings(&gAudioDriver.DecoderStartSettings);

        gAudioDriver.DecoderStartSettings.primary.pidChannel = demuxStatus.audioPidChannel;
        gAudioDriver.DecoderStartSettings.primary.codec      = demuxStatus.audioCodec;
        //gAudioDriver.DecoderStartSettings.primary.stcChannel = demuxStatus.stcChannel;

        DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "stcChannel 0x%X", demuxStatus.stcChannel));

        if(OK != (ErrorCode = NEXUS_SimpleAudioDecoder_SetStcChannel(gAudioDriver.hAudioDecoder[eAudioDecoderTypeDecode],
                                                                        demuxStatus.stcChannel)))
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "SetStcChannel - ErrorCode %d", ErrorCode));
            RetCode = NO_PID;
            break;
        }
        else if(OK != (ErrorCode = NEXUS_SimpleAudioDecoder_Start(gAudioDriver.hAudioDecoder[eAudioDecoderTypeDecode],
                                                                    &gAudioDriver.DecoderStartSettings)))
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "AudioDecoder_Start - ErrorCode %d", ErrorCode));
            RetCode = NO_PID;
            break;
        }
        gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] = eAudioDecoderStateStarted;
        gAudioDriver.bLiveAudioStarted[eAudioDecoderTypeDecode] = true;
        gAudioDriver.bIsStarted                                 = true;

    }while(0);

    Mutex_Unlock(gAudioDriver.hAudioMutex);

    DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "RetCode %d", RetCode));

    return RetCode;
}

HDI_STATUS HDIStopAudioXt (DEVICE_NO decoder)
{
    HDI_STATUS  RetCode = OK;

    DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "AudioDecoderState %d", gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode]));

    Mutex_Lock(gAudioDriver.hAudioMutex);

    do
    {
        if(!AUDIO_P_EnabledAVDevice(decoder))
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "[%d]: NO_XCONNECTION", decoder));
            RetCode = NO_XCONNECTION;
            break;
        }
        NEXUS_SimpleAudioDecoder_Stop(gAudioDriver.hAudioDecoder[eAudioDecoderTypeDecode]);

        gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] = eAudioDecoderStateStopped;
        gAudioDriver.bLiveAudioStarted[eAudioDecoderTypeDecode] = false;
        gAudioDriver.bIsStarted = false;

        if(gAudioDriver.AudioStatus.audio_state.state == AUDIO_RUNNING)
        {
            XCONNECTION Xconn;

            gAudioDriver.AudioStatus.audio_state.state  = AUDIO_STOPPED;
            gAudioDriver.AudioStatus.change_mask        = HDI_STATE_CHANGE;

            AUDIO_P_GetXconnection(0, &Xconn);

            gAudioDriver.AudioStatus.xconnection = Xconn;

            OSQPostToCore(HDI_EV_AUDIO_STATUS_CHANGED_XT, &gAudioDriver.AudioStatus, sizeof(HDI_PL_AUDIO_STATUS_CHANGED_XT));

            gAudioDriver.LastReportedState = AUDIO_STOPPED;

            DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "New STATE: %s", "AUDIO_STOPPED"));
        }
    }while(0);

    Mutex_Unlock(gAudioDriver.hAudioMutex);

    return OK;
}

void stopDecoder()
{
    HDIStopAudioXt(g_decoder);
}

HDI_STATUS HDISetAC3Downmixing(AC3_DOWNMIX_METHODS downmixing)
{
    DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FEATURE_NOT_SUPPORTED"));
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetAudioStatusXt(DEVICE_NO decoder, AUDIO_STATUS *a_status_p)
{
    HDI_STATUS                  RetCode;
    NEXUS_AudioDecoderStatus    DecoderStatus;
    unsigned int                NexusErrCode;

    Mutex_Lock(gAudioDriver.hAudioMutex);

    do
    {
        if(a_status_p == NULL)
        {
            break;
        }

        if(!AUDIO_P_EnabledAVDevice(decoder))
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "[%d]: NO_XCONNECTION", decoder));
            RetCode = NO_XCONNECTION;
            break;
        }
        memset((void*)a_status_p, 0, sizeof(AUDIO_STATUS));

        NexusErrCode = NEXUS_SimpleAudioDecoder_GetStatus(gAudioDriver.hAudioDecoder[eAudioDecoderTypeDecode], &DecoderStatus);

        if(gAudioDriver.LastReportedState == AUDIO_RUNNING)
        {
            a_status_p->state = AUDIO_RUNNING;

            switch(DecoderStatus.codec)
            {
                case NEXUS_AudioCodec_eMpeg:
                {
                    a_status_p->standard_id                     = MPEG;
                    a_status_p->parameters.mpeg_status.layer    = mMapNexuxMpegLayer(DecoderStatus.codecStatus.mpeg.layer);
                    a_status_p->parameters.mpeg_status.mode     = mMapNexusMpegMode(DecoderStatus.codecStatus.mpeg.channelMode);
                    a_status_p->parameters.mpeg_status.sampling_frequency = mMapNexusMpegSampleRate(DecoderStatus.sampleRate);
                }
                break;

                case NEXUS_AudioCodec_eAacLoas:
                case NEXUS_AudioCodec_eAac:
                case NEXUS_AudioCodec_eAacPlus: //NEXUS_AudioCodec_eAacPlusLoas
                case NEXUS_AudioCodec_eAacPlusAdts:
                {
                    DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "IMPLEMENT %d", FEATURE_NOT_SUPPORTED));
                }
                break;

                case NEXUS_AudioCodec_eAc3:
                case NEXUS_AudioCodec_eAc3Plus:
                {
                    DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "IMPLEMENT %d", FEATURE_NOT_SUPPORTED));
                }
                break;

                default:
                    DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unknown codec %d", DecoderStatus.codec));
            }
        }
        else
        {
            a_status_p->state = AUDIO_STOPPED;
        }

    }while(0);

    Mutex_Unlock(gAudioDriver.hAudioMutex);

    return OK;
}

HDI_STATUS HDISetAudioRouting (AUDIO_ROUTING routing_mode)
{
    NEXUS_Error                         ErrorCode;
    HDI_STATUS                          RetCode = OK;
    NEXUS_SimpleAudioDecoderSettings    DecoderSettings;
    NxClient_AudioSettings              outputSettings;

    DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%d", routing_mode));

    switch(routing_mode)
    {
        case AUDIO_NORMAL:
        case AUDIO_MONO:
        case AUDIO_LEFT:
        case AUDIO_RIGHT:
            break;

        default:
            return PARAMETER_ERROR;
    }
    Mutex_Lock(gAudioDriver.hAudioMutex);

    do
    {
        NEXUS_SimpleAudioDecoder_GetSettings(gAudioDriver.hAudioDecoder[eAudioDecoderTypeDecode], &DecoderSettings);

        DecoderSettings.primary.volumeMatrix[0][0] = NEXUS_AUDIO_VOLUME_LINEAR_NORMAL;
        DecoderSettings.primary.volumeMatrix[0][1] = 0;
        DecoderSettings.primary.volumeMatrix[1][0] = 0;
        DecoderSettings.primary.volumeMatrix[1][1] = NEXUS_AUDIO_VOLUME_LINEAR_NORMAL;

        switch(routing_mode)
        {
            case AUDIO_MONO:
            {
                DecoderSettings.primary.volumeMatrix[0][0] = NEXUS_AUDIO_VOLUME_LINEAR_NORMAL/2;
                DecoderSettings.primary.volumeMatrix[0][1] = NEXUS_AUDIO_VOLUME_LINEAR_NORMAL/2;
                DecoderSettings.primary.volumeMatrix[1][0] = NEXUS_AUDIO_VOLUME_LINEAR_NORMAL/2;
                DecoderSettings.primary.volumeMatrix[1][1] = NEXUS_AUDIO_VOLUME_LINEAR_NORMAL/2;

                DecoderSettings.primary.dualMonoMode = NEXUS_AudioDecoderDualMonoMode_eMix;
            }
            break;

            case AUDIO_LEFT:
            {
                DecoderSettings.primary.dualMonoMode = NEXUS_AudioDecoderDualMonoMode_eLeft;
            }
            break;

            case AUDIO_RIGHT :
            {
                DecoderSettings.primary.dualMonoMode = NEXUS_AudioDecoderDualMonoMode_eRight;
            }
            break;

            case AUDIO_NORMAL:
            default:
            {
                DecoderSettings.primary.dualMonoMode = NEXUS_AudioDecoderDualMonoMode_eStereo;
            }
            break;
        }

        if(NEXUS_SUCCESS != (ErrorCode = NEXUS_SimpleAudioDecoder_SetSettings(gAudioDriver.hAudioDecoder[eAudioDecoderTypeDecode],
                                                                                &DecoderSettings)))
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error setting the Audio decoder settings."));
            RetCode = NOT_OK;
            break;
        }

        outputSettings.volumeType = NEXUS_AudioVolumeType_eLinear;
        NxClient_GetAudioSettings(&outputSettings);

        switch(routing_mode)
        {
            case AUDIO_LEFT:
            {
                outputSettings.dac.channelMode      = NEXUS_AudioChannelMode_eLeft;
                outputSettings.hdmi.channelMode     = NEXUS_AudioChannelMode_eLeft;
                outputSettings.spdif.channelMode    = NEXUS_AudioChannelMode_eLeft;
            }
            break;

            case AUDIO_RIGHT :
            {
                outputSettings.dac.channelMode      = NEXUS_AudioChannelMode_eRight;
                outputSettings.hdmi.channelMode     = NEXUS_AudioChannelMode_eRight;
                outputSettings.spdif.channelMode    = NEXUS_AudioChannelMode_eRight;
            }
            break;

            case AUDIO_NORMAL:
            default:
            {
                outputSettings.dac.channelMode      = NEXUS_AudioChannelMode_eStereo;
                outputSettings.hdmi.channelMode     = NEXUS_AudioChannelMode_eStereo;
                outputSettings.spdif.channelMode    = NEXUS_AudioChannelMode_eStereo;
            }
            break;
        }

        if(NEXUS_SUCCESS != (ErrorCode = NxClient_SetAudioSettings(&outputSettings)))
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error starting the Audio decoder."));
            RetCode = NOT_OK;
        }

    }while(0);

    Mutex_Unlock(gAudioDriver.hAudioMutex);

    return RetCode;
}

HDI_STATUS HDISetAudioLevels (BYTE left_level, BYTE right_level)
{
    NEXUS_Error             ErrorCode;
    HDI_STATUS              RetCode = OK;
    int                     leftadj,
                            rightadj;
    NxClient_AudioSettings  OutputSettings;

    DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%d %d", left_level, right_level));

    Mutex_Lock(gAudioDriver.hAudioMutex);

    do
    {
        if (left_level < gAudioDriver.pAudioConfig->AudioLevels.minAudioLevel ||
            left_level > gAudioDriver.pAudioConfig->AudioLevels.maxAudioLevel)
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Left[%d] Min[%d] Max[%d]"
                                                    , left_level
                                                    , gAudioDriver.pAudioConfig->AudioLevels.minAudioLevel
                                                    , gAudioDriver.pAudioConfig->AudioLevels.maxAudioLevel ));
            RetCode = PARAMETER_ERROR;
            break;
        }

        if (right_level < gAudioDriver.pAudioConfig->AudioLevels.minAudioLevel ||
            right_level > gAudioDriver.pAudioConfig->AudioLevels.maxAudioLevel)
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Right[%d] Min[%d] Max[%d]"
                                                    , right_level
                                                    , gAudioDriver.pAudioConfig->AudioLevels.minAudioLevel
                                                    , gAudioDriver.pAudioConfig->AudioLevels.maxAudioLevel));
            RetCode = PARAMETER_ERROR;
            break;
        }

        /* Adjust levels so that are all between 0 and NUM_AUDIO_LEVELS */
        left_level  = (left_level - MIN_AUDIO_LEVEL);
        right_level = (right_level - MIN_AUDIO_LEVEL);

        if(gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType == NEXUS_AudioVolumeType_eDecibel)
        {
            leftadj     = gAudioDriver.pAudioConfig->AudioLevels.AudioVolumeTblDb[left_level];
            rightadj    = gAudioDriver.pAudioConfig->AudioLevels.AudioVolumeTblDb[right_level];
        }
        else
        {
            leftadj     = left_level*(NEXUS_AUDIO_VOLUME_LINEAR_NORMAL- NEXUS_AUDIO_VOLUME_LINEAR_MIN) / (NUM_AUDIO_LEVELS - 1);
            rightadj    = right_level*(NEXUS_AUDIO_VOLUME_LINEAR_NORMAL- NEXUS_AUDIO_VOLUME_LINEAR_MIN) / (NUM_AUDIO_LEVELS - 1);
        }
        NxClient_GetAudioSettings(&OutputSettings);

        DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "{leftVolume[%d] rightVolume[%d]} {LV[%d] RV[%d]} VolTyp[%d]"
                                            , OutputSettings.leftVolume
                                            , OutputSettings.rightVolume
                                            , leftadj
                                            , rightadj
                                            , OutputSettings.volumeType));

        OutputSettings.leftVolume       = leftadj;
        OutputSettings.rightVolume      = rightadj;

        OutputSettings.dac.leftVolume   = leftadj;
        OutputSettings.dac.leftVolume   = rightadj;
        OutputSettings.volumeType       = gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType;

        if(gAudioDriver.bHasHdmiOutput)
        {
            OutputSettings.hdmi.leftVolume  = leftadj;
            OutputSettings.hdmi.leftVolume  = rightadj;
            OutputSettings.hdmi.volumeType  = gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType;
        }

        if(gAudioDriver.bHasSpdifOutput)
        {
            OutputSettings.spdif.leftVolume     = leftadj;
            OutputSettings.spdif.rightVolume    = rightadj;
            OutputSettings.spdif.volumeType     = gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType;
        }

        if(NEXUS_SUCCESS != (ErrorCode = NxClient_SetAudioSettings(&OutputSettings)))
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "ErrorCode %d", ErrorCode));
            RetCode = NOT_OK;
        }

    }while(0);

    Mutex_Unlock(gAudioDriver.hAudioMutex);

    return RetCode;
}


HDI_STATUS HDISetAudioMute (BOOLEAN mute)
{
    HDI_STATUS hdiStatus = OK;

    Mutex_Lock(gAudioDriver.hAudioMutex);

    do
    {
        if(gAudioDriver.bAudioMute == mute)
        {
            break;
        }

        gAudioDriver.bAudioMute = mute;

        if(gAudioDriver.operatingMode != NORMAL_MODE)
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Inv Operating Mode"));
            break;
        }
        hdiStatus = AUDIO_P_SetAudioMute(mute);

    }while(0);

    Mutex_Unlock(gAudioDriver.hAudioMutex);

    return hdiStatus;
}

HDI_STATUS HDIPlaySoundFileXt(DEVICE_NO decoder,
                                AUDIO_TYPE audio_type,
                                UBYTE *audio_sample,
                                ULONG number_of_bytes,
                                ULONG event_qualifier)
{
    DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "[FEATURE_NOT_SUPPORTED %d]", decoder));
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIStopSoundFileXt(DEVICE_NO decoder)
{
    DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "FEATURE_NOT_SUPPORTED [%d]", decoder));
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetAC3DynamicRangeMode (AC3_DYN_RANGE mode)
{
    gAc3DynRange = mode;
    DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "gAc3DynRange %d", gAc3DynRange));
    return OK;
}

HDI_STATUS HDISetDolbyDigitalOpMode(DOLBY_OP_MODE mode)
{
    gDolbyOpMode = mode;
    DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "gDolbyOpMode %d", gDolbyOpMode));
    return OK;
}

HDI_STATUS HDISetDigitalAudioMute(BOOLEAN mute)
{
    NxClient_AudioSettings  OutputSettings;
    HDI_STATUS              hdistatus = OK;
    NEXUS_Error             ErrorCode;

    Mutex_Lock(gAudioDriver.hAudioMutex);

    do
    {
        NxClient_GetAudioSettings(&OutputSettings);

        OutputSettings.dac.muted = false;

        if(mute)
        {
            if(gAudioDriver.bHasSpdifOutput == true)
            {
                OutputSettings.hdmi.muted    = true;
            }

            if(gAudioDriver.bHasSpdifOutput == true)
            {
                OutputSettings.spdif.muted    = true;
            }
        }
        else
        {
            if(gAudioDriver.bHasSpdifOutput == true)
            {
                OutputSettings.hdmi.muted    = false;
            }

            if(gAudioDriver.bHasSpdifOutput == true)
            {
                OutputSettings.spdif.muted    = false;
            }
        }

        if(NEXUS_SUCCESS != (ErrorCode = NxClient_SetAudioSettings(&OutputSettings)))
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error setting HDISetDigitalAudioMute EC[%d]", ErrorCode));
            hdistatus =  NOT_OK;
            break;
        }

    }while(0);

    Mutex_Unlock(gAudioDriver.hAudioMutex);
    return OK;
}

HDI_STATUS HDISetDigitalAudioSourceXt(DEVICE_NO decoder, DIGITAL_AUDIO_OUTPUT output, DIGITAL_AUDIO_SOURCES source )
{
    HDI_STATUS              hdistatus = OK;
    NEXUS_Error             ErrorCode;
    NxClient_AudioSettings  OutputSettings;

    Mutex_Lock(gAudioDriver.hAudioMutex);

    do
    {
        NxClient_GetAudioSettings(&OutputSettings);

        DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Decoder[%d] Op[%d] Aud.Src[%d], %d %d"
                                                                ,    decoder
                                                                ,    output
                                                                ,    source
                                                                ,   OutputSettings.hdmi.outputMode
                                                                ,   OutputSettings.spdif.outputMode));

        if((output == HDMI_OUTPUT) && (gAudioDriver.bHasHdmiOutput == true))
        {
            switch(source)
            {
                case DECODED_PCM:
                {
                    OutputSettings.hdmi.outputMode = NxClient_AudioOutputMode_ePcm;
                }
                break;

                case UNDECODED_AC3:
                {
                    OutputSettings.hdmi.outputMode = NxClient_AudioOutputMode_ePassthrough;
                }
                break;

                case TRANSCODED_AC3:
                {
                    OutputSettings.hdmi.outputMode = NxClient_AudioOutputMode_eTranscode;
                }
                break;

                default:
                    OutputSettings.hdmi.outputMode = NxClient_AudioOutputMode_eAuto;
            }
        }
        else if((output == IEC958_OUTPUT) && (gAudioDriver.bHasSpdifOutput == true))
        {
            switch(source)
            {
                case DECODED_PCM:
                {
                    OutputSettings.spdif.outputMode = NxClient_AudioOutputMode_ePcm;
                }
                break;

                case UNDECODED_AC3:
                case TRANSCODED_AC3:
                {
                    OutputSettings.spdif.outputMode = NxClient_AudioOutputMode_ePassthrough;
                }
                break;

                default:
                    OutputSettings.spdif.outputMode = NxClient_AudioOutputMode_eAuto;
            }
        }

        if(NEXUS_SUCCESS != (ErrorCode = NxClient_SetAudioSettings(&OutputSettings)))
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error EC[%d]", ErrorCode));
            hdistatus = NOT_OK;
            break;
        }
    }
    while(0);

    Mutex_Unlock(gAudioDriver.hAudioMutex);
    return OK;
}

HDI_STATUS HDIStartDigitalAudioXt(DEVICE_NO decoder, DIGITAL_AUDIO_OUTPUT output )
{
    DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FEATURE_NOT_IMPLEMENTED %d", FEATURE_NOT_IMPLEMENTED));
    return (FEATURE_NOT_IMPLEMENTED);
}

HDI_STATUS HDIStopDigitalAudioXt(DEVICE_NO decoder, DIGITAL_AUDIO_OUTPUT output)
{
    DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FEATURE_NOT_IMPLEMENTED %d", FEATURE_NOT_IMPLEMENTED));
    return (FEATURE_NOT_IMPLEMENTED);
}

HDI_STATUS HDISetDigitalAudioDelay(DIGITAL_AUDIO_OUTPUT output, USHORT delay)
{
    HDI_STATUS              hdistatus = OK;
    NxClient_AudioSettings  OutputSettings;
    NEXUS_Error             ErrorCode;

    Mutex_Lock(gAudioDriver.hAudioMutex);

    do
    {
        DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "op[%d] delay[%d]", output, delay));

        NxClient_GetAudioSettings(&OutputSettings);

        if((output == HDMI_OUTPUT) && (gAudioDriver.bHasHdmiOutput == true))
        {
            OutputSettings.hdmi.additionalDelay = (unsigned)delay;
        }
        else if((output == IEC958_OUTPUT) && (gAudioDriver.bHasSpdifOutput == true))
        {
            OutputSettings.spdif.additionalDelay = (unsigned)delay;
        }

        if(NEXUS_SUCCESS != (ErrorCode = NxClient_SetAudioSettings(&OutputSettings)))
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "SetDigitalAudioDelay EC[%d]",ErrorCode));
            hdistatus = NOT_OK;
        }
    }while(0);

    Mutex_Unlock(gAudioDriver.hAudioMutex);

    return hdistatus;
}


HDI_STATUS HDISetDigitalAudioLevel(DIGITAL_AUDIO_OUTPUT output, BYTE volume_level)
{
    NxClient_AudioSettings  OutputSettings;
    NEXUS_Error             ErrorCode;
    HDI_STATUS              RetCode = OK;
    BYTE                    left_level,
                            right_level;
    int                     leftadj,
                            rightadj;

    Mutex_Lock(gAudioDriver.hAudioMutex);

    do
    {
        DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%d", volume_level));

        if (volume_level < gAudioDriver.pAudioConfig->AudioLevels.minAudioLevel ||
            volume_level > gAudioDriver.pAudioConfig->AudioLevels.maxAudioLevel)
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Left[%d] Min[%d] Max[%d]"
                                                    , left_level
                                                    , gAudioDriver.pAudioConfig->AudioLevels.minAudioLevel
                                                    , gAudioDriver.pAudioConfig->AudioLevels.maxAudioLevel ));
            RetCode = PARAMETER_ERROR;
            break;
        }

        left_level  = (volume_level - MIN_AUDIO_LEVEL);
        right_level = (volume_level - MIN_AUDIO_LEVEL);

        if(gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType == NEXUS_AudioVolumeType_eDecibel)
        {
            leftadj     = gAudioDriver.pAudioConfig->AudioLevels.AudioVolumeTblDb[left_level];
            rightadj    = gAudioDriver.pAudioConfig->AudioLevels.AudioVolumeTblDb[right_level];
        }
        else
        {
            leftadj     = left_level * (NEXUS_AUDIO_VOLUME_LINEAR_NORMAL - NEXUS_AUDIO_VOLUME_LINEAR_MIN) / (NUM_AUDIO_LEVELS - 1);
            rightadj    = right_level * (NEXUS_AUDIO_VOLUME_LINEAR_NORMAL - NEXUS_AUDIO_VOLUME_LINEAR_MIN) / (NUM_AUDIO_LEVELS - 1);
        }
        NxClient_GetAudioSettings(&OutputSettings);

        DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Driver{L.V[%d] R.V[%d]} Calculatd{L.V[%d] R.V[%d]} VolTyp %d:%d"
                                            ,    OutputSettings.leftVolume
                                            ,    OutputSettings.rightVolume
                                            ,    leftadj
                                            ,    rightadj
                                            ,    OutputSettings.volumeType
                                            ,    gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType));

        if((HDMI_OUTPUT == output) && (gAudioDriver.bHasHdmiOutput == true))
        {
            OutputSettings.hdmi.leftVolume  = leftadj;
            OutputSettings.hdmi.rightVolume = rightadj;
            OutputSettings.hdmi.volumeType  = gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType;
        }
        else if((IEC958_OUTPUT == output) && (gAudioDriver.bHasSpdifOutput == true))
        {
            if(gAudioDriver.bHasSpdifOutput == true)
            {
                OutputSettings.spdif.leftVolume     = leftadj;
                OutputSettings.spdif.rightVolume    = rightadj;
                OutputSettings.spdif.volumeType     = gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType;
            }
        }

        if(NEXUS_SUCCESS != (ErrorCode = NxClient_SetAudioSettings(&OutputSettings)))
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "SetDigitalAudioDelay EC[%d]",ErrorCode));
            RetCode = NOT_OK;
            break;
        }

    }while(0);

    Mutex_Unlock(gAudioDriver.hAudioMutex);
    return RetCode;
}

HDI_STATUS HDISetIEC958AudioSourceXt(DEVICE_NO decoder, DIGITAL_AUDIO_SOURCES source)
{
    HDI_STATUS              RetCode = OK;
    NEXUS_Error             ErrorCode;
    NxClient_AudioSettings  OutputSettings;

    Mutex_Lock(gAudioDriver.hAudioMutex);

    do
    {
        NxClient_GetAudioSettings(&OutputSettings);

        DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Decoder[%d] Aud.Src[%d], %d %d"
                                                                ,   decoder
                                                                ,   source
                                                                ,   OutputSettings.hdmi.outputMode
                                                                ,   OutputSettings.spdif.outputMode));
        switch(source)
        {
            case DECODED_PCM:
            {
                OutputSettings.spdif.outputMode = NxClient_AudioOutputMode_ePcm;
            }
            break;

            case UNDECODED_AC3:
            case TRANSCODED_AC3:
            {
                OutputSettings.spdif.outputMode = NxClient_AudioOutputMode_ePassthrough;
            }
            break;

            default:
                OutputSettings.spdif.outputMode = NxClient_AudioOutputMode_eAuto;
        }

        if (NEXUS_SUCCESS != (ErrorCode = NxClient_SetAudioSettings(&OutputSettings)))
        {
            DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error EC[%d]",ErrorCode));
            RetCode = NOT_OK;
            break;
        }

    }while(0);

    Mutex_Unlock(gAudioDriver.hAudioMutex);

    return RetCode;
}

typedef enum
{
   /* 0 */ DIGITAL_AUDIO_USER_PREF_PCM,
   /* 1 */ DIGITAL_AUDIO_USER_PREF_AC3,
   /* 2 */ DIGITAL_AUDIO_USER_PREF_AC3_PLUS
} DIGITAL_AUDIO_USER_PREFERNCE;

HDI_STATUS HDISHIM_SetDigitalAudioOutputPreference(DEVICE_NO                        decoder,
                                                    DIGITAL_AUDIO_OUTPUT            output_device,
                                                    DIGITAL_AUDIO_USER_PREFERNCE    output_preference)
{
    DBG_WRN_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FEATURE_NOT_SUPPORTED decoder %d, output_preference %d, output_preference %d",
                                                decoder,
                                                output_device,
                                                output_preference));
    return OK;
}

