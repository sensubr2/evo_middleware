#include "nxclient_config.h"
#include "nexus_base_types.h"
#include "nexus_frontend.h"
#include "nexus_platform_features.h"
#include "nxclient.h"
#include "nexus_message.h"
#include "nexus_parser_band.h"
#include "nexus_core_utils.h"

#include "nexus_simple_stc_channel.h"
#include "nexus_simple_video_decoder.h"
#include "nexus_video_types.h"

#include "nexus_simple_audio_decoder.h"
#include "nexus_audio_types.h"
#include "nexus_recpump.h"
#include "nexus_record.h"

unsigned int         g_hFrontend;
NEXUS_ParserBand     g_parserBand;

#define VIDEO_PID       0x241
#define VIDEO_CODEC     NEXUS_VideoCodec_eMpeg2

#define AUDIO_PID       0x242
#define AUDIO_CODEC     NEXUS_AudioCodec_eMpeg

#define SLEEP_TIME      5

NEXUS_SimpleVideoDecoderHandle  ghVideoDecoder;
NEXUS_SimpleAudioDecoderHandle     ghAudioDecoder;

void playback_file(NEXUS_SimpleVideoDecoderHandle videoDecoder, NEXUS_SimpleAudioDecoderHandle audioDecoder)
{
    NEXUS_Error                             rc;
    NEXUS_PlaypumpHandle                    playpump;
    NEXUS_PlaypumpOpenSettings              playpumpOpenSettings;
    NEXUS_PlaybackHandle                    playback;
    NEXUS_PlaybackSettings                  playbackSettings;
    NEXUS_PlaybackPidChannelSettings        playbackPidSettings;
    NEXUS_FilePlayHandle                    file;
    NEXUS_SimpleVideoDecoderStartSettings   videoProgram;
    NEXUS_SimpleAudioDecoderStartSettings   audioProgram;
    NEXUS_SimpleStcChannelHandle            stcChannel;
    NEXUS_PlaybackStartSettings             playbackStartSettings;

    file = NEXUS_FilePlay_OpenPosix("stream.mpg", "stream.nav");
    printf("%d %s>>%s() - file 0x%X\n", __LINE__, __FILE__, __FUNCTION__, file);

    NEXUS_Playpump_GetDefaultOpenSettings(&playpumpOpenSettings);
    playpump = NEXUS_Playpump_Open(NEXUS_ANY_ID, &playpumpOpenSettings);
    printf("%d %s>>%s() - playpump 0x%X\n", __LINE__, __FILE__, __FUNCTION__, playpump);

    playback = NEXUS_Playback_Create();
    printf("%d %s>>%s() - playback 0x%X\n", __LINE__, __FILE__, __FUNCTION__, playback);

    stcChannel = NEXUS_SimpleStcChannel_Create(NULL);
    printf("%d %s>>%s() - stcChannel 0x%X\n", __LINE__, __FILE__, __FUNCTION__, stcChannel);

    NEXUS_Playback_GetSettings(playback, &playbackSettings);
    playbackSettings.playpump           = playpump;
    playbackSettings.simpleStcChannel   = stcChannel;
    playbackSettings.stcTrick           = true;
    rc = NEXUS_Playback_SetSettings(playback, &playbackSettings);
    printf("%d %s>>%s() - rc 0x%X\n", __LINE__, __FILE__, __FUNCTION__, rc);

    NEXUS_SimpleAudioDecoder_GetDefaultStartSettings(&audioProgram);
    NEXUS_SimpleVideoDecoder_GetDefaultStartSettings(&videoProgram);

    NEXUS_Playback_GetDefaultPidChannelSettings(&playbackPidSettings);
    playbackPidSettings.pidSettings.pidType = NEXUS_PidType_eAudio;
    playbackPidSettings.pidTypeSettings.audio.simpleDecoder = audioDecoder;
    audioProgram.primary.pidChannel = NEXUS_Playback_OpenPidChannel(playback, AUDIO_PID, &playbackPidSettings);
    audioProgram.primary.codec      = AUDIO_CODEC;

    playbackPidSettings.pidSettings.pidType         = NEXUS_PidType_eVideo;
    playbackPidSettings.pidTypeSettings.video.codec = VIDEO_CODEC;
    playbackPidSettings.pidTypeSettings.video.index = true;
    playbackPidSettings.pidTypeSettings.video.simpleDecoder = videoDecoder;
    videoProgram.settings.pidChannel = NEXUS_Playback_OpenPidChannel(playback, VIDEO_PID, &playbackPidSettings);
    videoProgram.settings.codec = VIDEO_CODEC;

    if(videoProgram.settings.pidChannel)
    {
        rc = NEXUS_SimpleVideoDecoder_SetStcChannel(videoDecoder, stcChannel);
        printf("%d %s>>%s() - rc 0x%X\n", __LINE__, __FILE__, __FUNCTION__, rc);
    }

    if(audioProgram.primary.pidChannel)
    {
        rc = NEXUS_SimpleAudioDecoder_SetStcChannel(audioDecoder, stcChannel);
        printf("%d %s>>%s() - rc 0x%X\n", __LINE__, __FILE__, __FUNCTION__, rc);
    }

    if(videoProgram.settings.pidChannel)
    {
        rc = NEXUS_SimpleVideoDecoder_Start(videoDecoder, &videoProgram);
        printf("%d %s>>%s() - rc 0x%X\n", __LINE__, __FILE__, __FUNCTION__, rc);
    }

    if(audioProgram.primary.pidChannel)
    {
        rc = NEXUS_SimpleAudioDecoder_Start(audioDecoder, &audioProgram);
        printf("%d %s>>%s() - rc 0x%X\n", __LINE__, __FILE__, __FUNCTION__, rc);
    }

    NEXUS_Playback_GetDefaultStartSettings(&playbackStartSettings);

    rc = NEXUS_Playback_Start(playback, file, &playbackStartSettings);
    printf("%d %s>>%s() - rc 0x%X\n", __LINE__, __FILE__, __FUNCTION__, rc);
}

void record_audio_video(NEXUS_ParserBand parserBand)
{
    NEXUS_Error                     rc                     = NEXUS_SUCCESS;
    NEXUS_RecordSettings             recordSettings      = {0};
    NEXUS_RecpumpOpenSettings         recpumpOpenSettings = {0};
    NEXUS_RecordPidChannelSettings     pidSettings         = {0};
    NEXUS_RecpumpHandle             recpump_handle      = NULL;
    NEXUS_RecordHandle              record_handle       = NULL;
    NEXUS_FileRecordHandle          record_file_handle  = NULL;
    NEXUS_PidChannelHandle          pidChannel_vid_hndl = NULL;
    NEXUS_PidChannelHandle          pidChannel_aud_hndl = NULL;

    printf("%d>>%s() - entry\n", __LINE__, __FUNCTION__);
    printf("%d>>%s() - parserBand 0x%X\n", __LINE__, __FUNCTION__, parserBand);

    NEXUS_Recpump_GetDefaultOpenSettings(&recpumpOpenSettings);
    recpumpOpenSettings.data.bufferSize = 192512 * 8 * 4;
    recpumpOpenSettings.data.dataReadyThreshold = recpumpOpenSettings.data.bufferSize / 4;

    recpumpOpenSettings.index.bufferSize = 192512 * 4;
    recpumpOpenSettings.index.dataReadyThreshold = recpumpOpenSettings.index.bufferSize / 4;

    if(NULL == (recpump_handle = NEXUS_Recpump_Open(NEXUS_ANY_ID, &recpumpOpenSettings)))
    {
        printf("%d>>%s() - unable to open recpump\n", __LINE__, __FUNCTION__);
        return -1;
    }

    if(NULL == (record_handle = NEXUS_Record_Create()))
    {
        printf("%d>>%s() - unable to create record\n", __LINE__, __FUNCTION__);
        return -1;
    }

    NEXUS_Record_GetSettings(record_handle, &recordSettings);
    recordSettings.recpump                          = recpump_handle;
    recordSettings.recpumpSettings.timestampType    = NEXUS_TransportTimestampType_eNone;
    NEXUS_Record_SetSettings(record_handle, &recordSettings);
    if(NULL == (record_file_handle = NEXUS_FileRecord_OpenPosix("stream.mpg", "stream.nav")))
    {
        printf("%d>>%s() - unable to create record file\n", __LINE__, __FUNCTION__);
    }

    /* Video PID settings */
    NEXUS_Record_GetDefaultPidChannelSettings(&pidSettings);
    pidSettings.recpumpSettings.pidType                     = NEXUS_PidType_eVideo;
    pidSettings.recpumpSettings.pidTypeSettings.video.index = true;
    pidSettings.recpumpSettings.pidTypeSettings.video.codec = VIDEO_CODEC;
    if(NULL == (pidChannel_vid_hndl = NEXUS_PidChannel_Open(parserBand, VIDEO_PID, NULL)))
    {
        printf("%d>>%s() - unable to open pidchannel for video pid\n", __LINE__, __FUNCTION__);
    }
    NEXUS_Record_AddPidChannel(record_handle, pidChannel_vid_hndl, &pidSettings);

    /* Audio PID settings */
    NEXUS_Record_GetDefaultPidChannelSettings(&pidSettings);
    pidSettings.recpumpSettings.pidType = NEXUS_PidType_eAudio;

    if(NULL == (pidChannel_aud_hndl = NEXUS_PidChannel_Open(parserBand, AUDIO_PID, NULL)))
    {
        printf("%d>>%s() - unable to open pidchannel for audio pid\n", __LINE__, __FUNCTION__);
    }
    NEXUS_Record_AddPidChannel(record_handle, pidChannel_aud_hndl, &pidSettings);

    if(0 != (rc = NEXUS_Record_Start(record_handle, record_file_handle)))
    {
        printf("%d>>%s() - start record failure - rc %d\n", __LINE__, __FUNCTION__, rc);
    }

    printf("%d>>%s() - exit\n", __LINE__, __FUNCTION__);

    return rc;
}

void play_audio_video(NEXUS_ParserBand parserBand)
{
    NxClient_AllocSettings                     allocSettings;
    NxClient_AllocResults                     allocResults;
    NxClient_ConnectSettings                 connectSettings;
    unsigned                                 connectId;
    NEXUS_Error                             rc;
    NEXUS_SimpleStcChannelHandle             stcChannel;
    NEXUS_SimpleVideoDecoderHandle             videoDecoder;
    NEXUS_SimpleVideoDecoderStartSettings     videoProgram;

    NEXUS_SimpleAudioDecoderHandle             audioDecoder;
    NEXUS_SimpleAudioDecoderStartSettings     audioProgram;

    printf("%d>>CAN - %s() - entry\n", __LINE__, __FUNCTION__);

    NxClient_GetDefaultAllocSettings(&allocSettings);
    allocSettings.simpleVideoDecoder     = 1;
    allocSettings.simpleAudioDecoder     = 1;

    if(0 != (rc = NxClient_Alloc(&allocSettings, &allocResults)))
    {
        printf("%d>>CAN - %s() - NxClient_Alloc failed error %d \n", __LINE__, __FUNCTION__,rc);
    }

    if(0 == (stcChannel = NEXUS_SimpleStcChannel_Create(NULL)))
    {
        printf("%d>>CAN - %s() - NEXUS_SimpleStcChannel_Create failed error %d \n", __LINE__, __FUNCTION__,rc);
    }

    allocResults.simpleVideoDecoder[0].id = allocResults.simpleVideoDecoder[0].id;

    if(0 == (videoDecoder = NEXUS_SimpleVideoDecoder_Acquire(allocResults.simpleVideoDecoder[0].id)))
    {
        printf("%d>>CAN - %s() %d - NEXUS_SimpleVideoDecoder_Acquire failed error\n", __LINE__, __FUNCTION__,rc);
    }

    if(0 == (audioDecoder = NEXUS_SimpleAudioDecoder_Acquire(allocResults.simpleAudioDecoder.id)))
    {
        printf("%d>>CAN - %s() - NEXUS_SimpleAudioDecoder_Acquire failed error %d \n", __LINE__, __FUNCTION__,rc);
    }

    NxClient_GetDefaultConnectSettings(&connectSettings);
    connectSettings.simpleVideoDecoder[0].id = allocResults.simpleVideoDecoder[0].id;
    connectSettings.simpleAudioDecoder.id      = allocResults.simpleAudioDecoder.id;
    if(0 != (rc = NxClient_Connect(&connectSettings, &connectId)))
    {
        printf("%d>>CAN - %s() - NxClient_Connect failed error %d \n", __LINE__, __FUNCTION__,rc);
    }

#if 0
    NEXUS_SimpleVideoDecoder_GetDefaultStartSettings(&videoProgram);
    printf("%s :: %d | videoProgram.width = %d | videoProgram.height = %d \n",__func__,__LINE__,videoProgram.maxWidth,videoProgram.maxHeight);
    videoProgram.settings.pidChannel     = NEXUS_PidChannel_Open(parserBand, VIDEO_PID, NULL);
    videoProgram.settings.codec         = VIDEO_CODEC;

    videoProgram.maxWidth   = 720;
    videoProgram.maxHeight  = 480;
    printf("%s :: %d | videoProgram.width = %d | videoProgram.height = %d \n",__func__,__LINE__,videoProgram.maxWidth,videoProgram.maxHeight);

    if(videoProgram.settings.pidChannel)
    {
        if(0 != (rc = NEXUS_SimpleVideoDecoder_SetStcChannel(videoDecoder, stcChannel)))
        {
            printf("%d>>CAN - %s() - NEXUS_SimpleVideoDecoder_SetStcChannel failed error %d \n", __LINE__, __FUNCTION__,rc);
        }

        if(0 != (rc = NEXUS_SimpleVideoDecoder_Start(videoDecoder, &videoProgram)))
        {
            printf("%d>>CAN - %s() - NEXUS_SimpleVideoDecoder_Start failed error %d \n", __LINE__, __FUNCTION__,rc);
        }
    }

    NEXUS_SimpleAudioDecoder_GetDefaultStartSettings(&audioProgram);
    audioProgram.primary.pidChannel = NEXUS_PidChannel_Open(parserBand, AUDIO_PID, NULL);
    audioProgram.primary.codec         = AUDIO_CODEC;
    if(audioProgram.primary.pidChannel)
    {
        if(0 != (rc = NEXUS_SimpleAudioDecoder_SetStcChannel(audioDecoder, stcChannel)))
        {
            printf("%d>>CAN - %s() NEXUS_SimpleAudioDecoder_SetStcChannel failed - error %d \n", __LINE__, __FUNCTION__,rc);
        }

        if(0 != (rc = NEXUS_SimpleAudioDecoder_Start(audioDecoder, &audioProgram)))
        {
            printf("%d>>CAN - %s() NEXUS_SimpleAudioDecoder_Start failed - error %d \n", __LINE__, __FUNCTION__,rc);
        }
    }
#else
    playback_file(videoDecoder, audioDecoder);
#endif /* #if 0 */
    printf("%d>>CAN - %s() - exit\n", __LINE__, __FUNCTION__);
}

void configure_parserband_test(void *frontend_handle)
{
    NEXUS_ParserBand                parserBand;
    NEXUS_ParserBandSettings        parserBandSettings;
    NEXUS_FrontendHandle            frontend = (NEXUS_FrontendHandle)frontend_handle;
    NEXUS_FrontendUserParameters    userParams = {0};
    NEXUS_Error                     rc;

    parserBand        = NEXUS_ParserBand_Open(NEXUS_ParserBand_e1);
    g_parserBand    = parserBand;

    NEXUS_ParserBand_GetSettings(parserBand, &parserBandSettings);

    rc = NEXUS_Frontend_GetUserParameters(frontend, &userParams);
    if((rc == 0) && userParams.isMtsif)
    {
        parserBandSettings.sourceType                = NEXUS_ParserBandSourceType_eMtsif;
        parserBandSettings.sourceTypeSettings.mtsif = NEXUS_Frontend_GetConnector(frontend);
        parserBandSettings.transportType            = NEXUS_TransportType_eTs;
    }
    else
    {
        parserBandSettings.sourceType                    = NEXUS_ParserBandSourceType_eInputBand;
        parserBandSettings.sourceTypeSettings.inputBand = userParams.param1;
        parserBandSettings.transportType                = NEXUS_TransportType_eTs;
    }
    rc = NEXUS_ParserBand_SetSettings(parserBand, &parserBandSettings);

    printf("%d>>%s() - rc %d, g_parserBand 0x%X 0x%X\n", __LINE__, __FUNCTION__, rc, g_parserBand, parserBandSettings.sourceTypeSettings.mtsif);
}

static void lock_callback(void *context, int param)
{
    NEXUS_FrontendHandle frontend = (NEXUS_FrontendHandle)context;
    NEXUS_FrontendSatelliteStatus status;

    NEXUS_Frontend_GetSatelliteStatus(frontend, &status);
    printf("%d>>%s()  - frontend 0x%X, demodLocked = %s\n",
                __LINE__, __FUNCTION__, frontend, (status.demodLocked ? "locked" : "unlocked"));
}

int rec_play_test(void)
{
    int                             i                 = 0;
    NEXUS_Error                      nerror            = NEXUS_SUCCESS;
    NEXUS_TransportCapabilities     capabilities    = {0};

    /* query nexus for frontend capabilities and add to tuner lists */
    NEXUS_FrontendHandle             hFrontend         = NULL;
    NEXUS_FrontendAcquireSettings    settings        = {0};
    NEXUS_FrontendSatelliteSettings satSettings        = {0};
    NEXUS_FrontendCapabilities         frontendCap     = {0};
    NxClient_JoinSettings            joinSettings    = {0};

    NxClient_GetDefaultJoinSettings(&joinSettings);

    snprintf(joinSettings.name, NXCLIENT_MAX_NAME, "%s", "evo_middleware");
    nerror = NxClient_Join(&joinSettings);

    printf("%d>>%s() - nerror %d\n", __LINE__, __FUNCTION__, nerror);

    NEXUS_GetTransportCapabilities(&capabilities);

    printf("%d>>%s() - %d %d %d %d %d %d %d %d %d %d %d %d\n",
                __LINE__, __FUNCTION__,
                capabilities.numInputBands,
                capabilities.numParserBands,
                capabilities.numPidChannels,
                capabilities.numMessageCapablePidChannels,
                capabilities.numPlaypumps,
                capabilities.numRecpumps,
                capabilities.numTpitPids,
                capabilities.numPacketSubs,
                capabilities.numStcs,
                capabilities.numStcChannels,
                capabilities.numTimebases,
                capabilities.numRemux);

    NEXUS_Frontend_GetDefaultAcquireSettings(&settings);
    settings.mode    = NEXUS_FrontendAcquireMode_eByIndex;
    settings.index     = NEXUS_ANY_ID;

    hFrontend           = NEXUS_Frontend_Acquire(&settings);
    g_hFrontend        = hFrontend;

    printf("%d>>CAN - %s() - i %d, hFrontend 0x%X\n", __LINE__, __FUNCTION__, i, hFrontend);

    configure_parserband_test((void *)g_hFrontend);

    if (NULL != hFrontend)
    {
        memset(&frontendCap, 0, sizeof(frontendCap));

        NEXUS_Frontend_GetCapabilities(hFrontend, &frontendCap);

        printf("%d>>i %d, analog %d, ifd %d, ifdac %d, qam %d, docsis %s, vsb %d, sat %d, out %d, upstr %d, ofdm %d, scan %d\n",
                                                                __LINE__,
                                                                __FILE__,
                                                                i,
                                                                frontendCap.analog,
                                                                frontendCap.ifd,
                                                                frontendCap.ifdac,
                                                                frontendCap.qam,
                                                                frontendCap.docsis,
                                                                frontendCap.vsb,
                                                                frontendCap.satellite,
                                                                frontendCap.outOfBand,
                                                                frontendCap.upstream,
                                                                frontendCap.ofdm,
                                                                frontendCap.scan);
    }

    NEXUS_Frontend_GetDefaultSatelliteSettings(&satSettings);
    satSettings.frequency                = 1230000000;
    satSettings.mode                    = NEXUS_FrontendSatelliteMode_eDvb;
    satSettings.symbolRate                = 30000000;
    satSettings.lockCallback.callback    = lock_callback;
    satSettings.lockCallback.context    = hFrontend;

    //nerror = NEXUS_Frontend_TuneSatellite(hFrontend, &satSettings);
    printf("%d>>CAN - %s() - nerror %d\n", __LINE__, __FUNCTION__, nerror);
    printf("%d>>CAN - %s() - sleep %d secs\n", __LINE__, __FUNCTION__, SLEEP_TIME);
    sleep(SLEEP_TIME);

    while(1)
    {
        NEXUS_FrontendSatelliteStatus satStatus;

        nerror = NEXUS_Frontend_GetSatelliteStatus(hFrontend, &satStatus);
        if(nerror)
        {
            printf("unable to read status\n");
        }
        else
        {
            printf(
                "Sat Status\n"
                "  frequency    %u\n"
                "  symbolRate    %u\n"
                "  tunerLocked    %d\n"
                "  demodLocked    %d\n",
                    satStatus.settings.frequency,
                    satStatus.settings.symbolRate,
                    satStatus.tunerLocked,
                    satStatus.demodLocked);

            break;
        }
        break;
    }

    play_audio_video(g_parserBand);

    //record_audio_video(g_parserBand);

    printf("%d>>CAN - %s() - sleep %d secs\n", __LINE__, __FUNCTION__, 60 * SLEEP_TIME);
    sleep(60 * SLEEP_TIME);
}


