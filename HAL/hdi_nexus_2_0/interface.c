#include "type.h"
#include "hditype.h"
#include "hdimodem.h"
#include "type.h"
#include "hdiusrio.h"
#include "hdirs232.h"
#include "hdicable.h"
#include "osw_iface.h"
#include "hdiether.h"
#include "hdidrive.h"
#include "hdisys.h"
#include "xtvtypes.h"
#include "hdishim_demux.h"
#include "osw_ether.h"
#include "hdifront.h"
#include "hdidemux.h"
#include "osw_pnp.h"
#include "hdivideo.h"
#include "hdishim_av.h"
#include "hdiaudio.h"
#include "hdishim_common.h"
#include "hx_vcr.h"
#include "shim_ip.h"
#include "hdisectn.h"
#include "common.h"
#include "osw_wifi.h"
#include "ndstypes.h"
#include "mdm_device.h"
#include "shimflash.h"
#include "hdiipstr.h"
#include "ucos.h"

#include "diagout.h"

#define NEXUS_MAX_FRONTENDS 32

#ifdef ENABLE_NEXUS_DRIVER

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
#include "hdivideo.h"
#include "nexus_recpump.h"
#include "nexus_surface_client.h"

unsigned int         g_hFrontend;
NEXUS_ParserBand     g_parserBand;

void message_dataready_callback(void *context, int param)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
}

void message_overflow_callback(void *context, int param)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
}

void configure_parserband(void *frontend_handle);

void configure_parserband(void *frontend_handle)
{
    NEXUS_ParserBand                parserBand;
    NEXUS_ParserBandSettings        parserBandSettings;
    NEXUS_FrontendHandle            frontend = (NEXUS_FrontendHandle)frontend_handle;
    NEXUS_FrontendUserParameters    userParams = {0};
    NEXUS_Error                     rc;

    parserBand        = NEXUS_ParserBand_Open(NEXUS_ParserBand_e0);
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

    printf("%d %s>>%s() - rc %d, g_parserBand 0x%X 0x%X\n", __LINE__, __FILE__, __FUNCTION__, rc, g_parserBand, parserBandSettings.sourceTypeSettings.mtsif);
}

void get_section(void *frontend_handle, NEXUS_ParserBand g_parserBand)
{
    NEXUS_PidChannelHandle            pidChannel;
    NEXUS_MessageHandle             msg_handle;
    NEXUS_MessageSettings            openSettings;
    NEXUS_MessageStartSettings        startSettings;
    NEXUS_PidChannelSettings        pidChannelSettings;
    NEXUS_Error                     rc;
    unsigned                        count = 10;
    NEXUS_FrontendUserParameters    userParams = {0};
    NEXUS_ParserBand                parserBand = g_parserBand;

    NEXUS_PidChannel_GetDefaultSettings(&pidChannelSettings);

    /* PAT is on pid channel 0x0 */
    pidChannel = NEXUS_PidChannel_Open(parserBand, 0x0, &pidChannelSettings);

    NEXUS_Message_GetDefaultSettings(&openSettings);
    openSettings.dataReady.callback         = message_dataready_callback;
    openSettings.maxContiguousMessageSize    = 4096;

    msg_handle = NEXUS_Message_Open(&openSettings);

    NEXUS_Message_GetDefaultStartSettings(msg_handle, &startSettings);
    startSettings.pidChannel = pidChannel;

#if 1
    printf("%d %s>>%s() - pidChannel 0x%X, %d %d %d,\n",
            __LINE__, __FILE__, __FUNCTION__,
            startSettings.pidChannel,
            startSettings.format,
            startSettings.bufferMode,
            startSettings.bank);
#endif

    rc = NEXUS_Message_Start(msg_handle, &startSettings);
    printf("%d %s>>%s() - msg_handle 0x%X, rc %d\n", __LINE__, __FILE__, __FUNCTION__, msg_handle, rc);

    /* Read the PAT a few times */
    while (count--) {
        const uint8_t *buffer;
        size_t size;
        int programNum, message_length;

        sleep(1);

        rc = NEXUS_Message_GetBuffer(msg_handle, (const void **)&buffer, &size);

        printf("%d %s>>%s() - rc %d, size %d\n", __LINE__, __FILE__, __FUNCTION__, rc, size);

        if (!size)
        {
            continue;
        }

#define TS_READ_16( BUF ) ((uint16_t)((BUF)[0]<<8|(BUF)[1]))
#define TS_PSI_GET_SECTION_LENGTH( BUF )    (uint16_t)(TS_READ_16( &(BUF)[1] ) & 0x0FFF)

        /* We should always get whole PAT's because maxContiguousMessageSize is 4K */
        message_length = TS_PSI_GET_SECTION_LENGTH(buffer) + 3;
        //BDBG_ASSERT(size >= (size_t)message_length);

        printf("Found PAT: id=%d size=%d\n", buffer[0], message_length);
        for (programNum=0;programNum<(TS_PSI_GET_SECTION_LENGTH(buffer)-7)/4;programNum++) {
            unsigned byteOffset = 8 + programNum*4;
            printf("  program %d: pid 0x%x\n",
                TS_READ_16( &buffer[byteOffset] ),
                (uint16_t)(TS_READ_16( &buffer[byteOffset+2] ) & 0x1FFF));
        }

        /* XPT HW is configured to pad all messages to 4 bytes. If we are calling NEXUS_Message_ReadComplete
        based on message length and not the size returned by NEXUS_Message_GetBuffer, then we must add that pad.
        If we are wrong, NEXUS_Message_ReadComplete will fail. */
        if (message_length % 4) {
            message_length += 4 - (message_length % 4);
        }

        /* only complete one PAT */
        rc = NEXUS_Message_ReadComplete(msg_handle, message_length);

        if (size)
        {
            break;
        }
        //BDBG_ASSERT(!rc);
    }

    NEXUS_Message_Stop(msg_handle);
    NEXUS_Message_Close(msg_handle);
    NEXUS_PidChannel_Close(pidChannel);
}


static void lock_callback(void *context, int param)
{
    NEXUS_FrontendHandle frontend = (NEXUS_FrontendHandle)context;
    NEXUS_FrontendSatelliteStatus status;

    NEXUS_Frontend_GetSatelliteStatus(frontend, &status);
    printf("%d %s>>%s()  - frontend 0x%X, demodLocked = %s\n",
                __LINE__, __FILE__, __FUNCTION__, frontend, (status.demodLocked ? "locked" : "unlocked"));
}

#if 1

typedef enum _nexus_frontend_type
{
    NEXUS_FRONTEND_INVALID,
    NEXUS_FRONTEND_SATELLITE  = 0x0001,
    NEXUS_FRONTEND_CABLE      = 0x0002,
    NEXUS_FRONTEND_TERRISTRIAL= 0x0004,
    NEXUS_FRONTEND_MEMORY     = 0x0008,
    NEXUS_FRONTEND_IP         = 0x0010

}NEXUS_FRONTEND_TYPE_EX;

typedef struct _nexus_rf_frontend
{
    SHORT                     phy_dev_no;             /* physical device number from tuner0, tuner1 onwards */
    int                     fe_type;                 /* refers one or more combination of FRONTEND_TYPE_EX;FRONTEND_INVALID is assigned till the tuner is identified */
    NEXUS_FRONTEND_TYPE_EX    active_fe_type;         /* used to find active device index from feIndexMask; INVALID(0xFF) is assigned till the tuner is active */
    SHORT                     satFeIndex;             /* index of SAT FE; INVALID(0xFF) is assigned when SAT FE is not available */
    SHORT                     cableFeIndex;             /* index of CABLE FE; INVALID(0xFF) is assigned when CABLE FE is not available */
    SHORT                     TerrFeIndex;             /* index of TERR FE; INVALID(0xFF) is assigned when TERR FE is not available */
    BOOLEAN                  isMultiModeTuner;        /* to identify multimode tuner which refers the same physical tuner */
    BOOLEAN                  isPluggable;             /* to identify whether it is USB tuner or RF tuner */
    BOOLEAN                  isInserted;             /* to identify whether the USB tuner is inserted */
    int                     hFrontend;                 /* file descriptor of tuner device */


}NEXUS_SHIM_RF_FRONTEND;

NEXUS_SHIM_RF_FRONTEND gTunerInfo[NEXUS_MAX_FRONTENDS];

typedef  struct satSettings
{
    NEXUS_FrontendSatelliteSettings          sat;
    NEXUS_FrontendDiseqcSettings             diseqc;
    uint8_t                                  diseqcChannel;
    NEXUS_FrontendSatelliteCapabilities      satCapabilities;
    NEXUS_FrontendSatelliteRuntimeSettings   runSettings;
} satSettings_struct;


HDI_STATUS FrontEndInit(void);

static void Video_StreamChanged_Callback(void *context, int param)
{
    int                         ret_val;
    NEXUS_VideoDecoderStatus    v_decoder_status;

    ret_val = NEXUS_SimpleVideoDecoder_GetStatus((NEXUS_SimpleVideoDecoderHandle)context, &v_decoder_status);

    printf("VIDEO_Callback() - ret_val %d, numDecoded %d, numDisplayed %d, numIFramesDisplayed %d, time %u\n",
                ret_val
            ,   v_decoder_status.numDecoded
            ,   v_decoder_status.numDisplayed
            ,   v_decoder_status.numIFramesDisplayed
            ,   OSTimeGetInMilliSecs());
}

static void AUDIO_P_SourceChangedCallback(void *pParam1, int param2)
{
    int                         ret_val;
    NEXUS_AudioDecoderStatus    DecoderStatus;

    ret_val = NEXUS_SimpleAudioDecoder_GetStatus((NEXUS_SimpleAudioDecoderHandle)pParam1, &DecoderStatus);

    printf("AUDIO_Callback() - ret_val %d, started %d, locked %d, framesDecoded %d, time %u\n",
                        ret_val,
                        DecoderStatus.started,
                        DecoderStatus.locked,
                        DecoderStatus.framesDecoded,
                        OSTimeGetInMilliSecs());
}

#define  TSHIFT_F_NAME          "t_001.ts"
#define  TSHIFT_I_NAME          "t_001.nav"
#define  TSHIFT_REC_IN_MINUTES  15

#define  TSHIFT_REC_VID_PID     1304
#define  TSHIFT_REC_AUD_PID     1305
#define  TSHIFT_REC_PCR_PID     1304

#define  TSHIFT_REC_VID_CODEC   NEXUS_VideoCodec_eMpeg2 //0x0F
#define  TSHIFT_REC_AUD_CODEC   NEXUS_AudioCodec_eMpeg //0x04

void play_av(NEXUS_ParserBand parserBand)
{
    NxClient_AllocSettings                  allocSettings;
    NxClient_AllocResults                   allocResults;
    NxClient_ConnectSettings                connectSettings;
    unsigned                                connectId;
    NEXUS_Error                             rc;
    NEXUS_PidChannelHandle                  stc_pidChannel;
    NEXUS_SimpleStcChannelHandle            stcChannel;
    NEXUS_SimpleVideoDecoderHandle          videoDecoder;
    NEXUS_SimpleVideoDecoderStartSettings   videoProgram;

    NEXUS_SimpleAudioDecoderHandle          audioDecoder;
    NEXUS_SimpleAudioDecoderStartSettings   audioProgram;

    NEXUS_SurfaceClientHandle               hSurfaceClient;
    NEXUS_SurfaceClientHandle               hSurfaceClientVideo;
    NEXUS_SurfaceClientSettings             surfaceClientSettings;
    NEXUS_SimpleStcChannelSettings          stcSettings;

    NEXUS_VideoDecoderSettings              v_decoder_settings;
    NEXUS_SimpleAudioDecoderSettings        a_decoder_settings;

    NxClient_GetDefaultAllocSettings(&allocSettings);
    allocSettings.simpleVideoDecoder    = 1;
    allocSettings.simpleAudioDecoder    = 1;
    allocSettings.surfaceClient         = 1;

    rc = NxClient_Alloc(&allocSettings, &allocResults);
    printf("%d %s>>CAN - %s() - rc 0x%X\n", __LINE__, __FILE__, __FUNCTION__, rc);

    videoDecoder = NEXUS_SimpleVideoDecoder_Acquire(allocResults.simpleVideoDecoder[0].id);
    printf("%d %s>>CAN - %s() - videoDecoder 0x%X \n", __LINE__, __FILE__, __FUNCTION__, videoDecoder);

    audioDecoder = NEXUS_SimpleAudioDecoder_Acquire(allocResults.simpleAudioDecoder.id);
    printf("%d %s>>CAN - %s() - audioDecoder 0x%X \n", __LINE__, __FILE__, __FUNCTION__, audioDecoder);

    hSurfaceClient = NEXUS_SurfaceClient_Acquire(allocResults.surfaceClient[0].id);
    printf("%d %s>>CAN - %s() - hSurfaceClient 0x%X \n", __LINE__, __FILE__, __FUNCTION__, hSurfaceClient);

    hSurfaceClientVideo = NEXUS_SurfaceClient_AcquireVideoWindow(hSurfaceClient, 0);
    printf("%d %s>>CAN - %s() - hSurfaceClientVideo 0x%X \n", __LINE__, __FILE__, __FUNCTION__, hSurfaceClientVideo);

    NEXUS_SurfaceClient_GetSettings(hSurfaceClientVideo, &surfaceClientSettings);

    surfaceClientSettings.composition.contentMode           = NEXUS_VideoWindowContentMode_eFull;
    surfaceClientSettings.composition.virtualDisplay.width  = 1280;
    surfaceClientSettings.composition.virtualDisplay.height = 720;
    surfaceClientSettings.composition.position.width        = 1280;
    surfaceClientSettings.composition.position.height       = 720;
    rc = NEXUS_SurfaceClient_SetSettings(hSurfaceClientVideo, &surfaceClientSettings);
    printf("%d %s>>CAN - %s() - rc 0x%X \n", __LINE__, __FILE__, __FUNCTION__, rc);

    NxClient_GetDefaultConnectSettings(&connectSettings);
    connectSettings.simpleAudioDecoder.id                                   = allocResults.simpleAudioDecoder.id;
    connectSettings.simpleVideoDecoder[0].id                                = allocResults.simpleVideoDecoder[0].id;
    connectSettings.simpleVideoDecoder[0].surfaceClientId                   = allocResults.surfaceClient[0].id;
    connectSettings.simpleVideoDecoder[0].windowId                          = 0;
    connectSettings.simpleVideoDecoder[0].decoderCapabilities.maxFormat     = NEXUS_VideoFormat_eUnknown;
    connectSettings.simpleVideoDecoder[0].decoderCapabilities.maxWidth      = 720;
    connectSettings.simpleVideoDecoder[0].decoderCapabilities.maxHeight     = 480;
    connectSettings.simpleVideoDecoder[0].windowCapabilities.type           = NxClient_VideoWindowType_eMain;
    rc = NxClient_Connect(&connectSettings, &connectId);
    printf("%d %s>>CAN - %s() - rc 0x%X \n", __LINE__, __FILE__, __FUNCTION__, rc);

    NEXUS_SimpleVideoDecoder_GetDefaultStartSettings(&videoProgram);
    videoProgram.settings.pidChannel    = NEXUS_PidChannel_Open(parserBand, TSHIFT_REC_VID_PID, NULL);
    videoProgram.settings.codec         = TSHIFT_REC_VID_CODEC;

    NEXUS_SimpleAudioDecoder_GetDefaultStartSettings(&audioProgram);
    audioProgram.primary.pidChannel = NEXUS_PidChannel_Open(parserBand, TSHIFT_REC_AUD_PID, NULL);
    audioProgram.primary.codec      = TSHIFT_REC_AUD_CODEC;

    printf("%d %s>>CAN - %s() - W %d, H %d, v_pidChannel 0x%X, a_pidChannel 0x%X\n",
                                __LINE__, __FILE__, __FUNCTION__,
                                videoProgram.maxWidth,
                                videoProgram.maxHeight,
                                videoProgram.settings.pidChannel,
                                audioProgram.primary.pidChannel);

    NEXUS_SimpleStcChannel_GetDefaultSettings(&stcSettings);

    stc_pidChannel = NEXUS_PidChannel_Open(parserBand, TSHIFT_REC_VID_CODEC, NULL);

    stcSettings.mode = NEXUS_StcChannelMode_ePcr;
    stcSettings.modeSettings.pcr.pidChannel = stc_pidChannel;
    stcChannel = NEXUS_SimpleStcChannel_Create(&stcSettings);
    printf("%d %s>>CAN - %s() - stcChannel 0x%X, stc_pidChannel 0x%X\n", __LINE__, __FILE__, __FUNCTION__, stcChannel, stc_pidChannel);

    rc = NEXUS_SimpleStcChannel_SetSettings(stcChannel, &stcSettings);
    printf("%d %s>>CAN - %s() - rc 0x%X\n", __LINE__, __FILE__, __FUNCTION__, rc);

    NEXUS_SimpleVideoDecoder_GetSettings(videoDecoder, &v_decoder_settings);
    v_decoder_settings.streamChanged.callback   = NULL; //Video_StreamChanged_Callback;
    v_decoder_settings.streamChanged.context    = NULL; //(void *)videoDecoder;
    rc = NEXUS_SimpleVideoDecoder_SetSettings(videoDecoder, &v_decoder_settings);
    printf("%d %s>>CAN - %s() - rc 0x%X\n", __LINE__, __FILE__, __FUNCTION__, rc);

    NEXUS_SimpleAudioDecoder_GetSettings(audioDecoder, &a_decoder_settings);
    a_decoder_settings.primary.sourceChanged.callback   = NULL;//AUDIO_P_SourceChangedCallback;
    a_decoder_settings.primary.sourceChanged.context    = NULL; //audioDecoder;
    rc = NEXUS_SimpleAudioDecoder_SetSettings(audioDecoder, &a_decoder_settings);
    printf("%d %s>>CAN - %s() - rc 0x%X\n", __LINE__, __FILE__, __FUNCTION__, rc);

    if(audioProgram.primary.pidChannel)
    {
        rc = NEXUS_SimpleAudioDecoder_SetStcChannel(audioDecoder, stcChannel);
        printf("%d %s>>CAN - %s() - rc 0x%X \n", __LINE__, __FILE__, __FUNCTION__, rc);

        rc = NEXUS_SimpleAudioDecoder_Start(audioDecoder, &audioProgram);
        printf("%d %s>>CAN - %s() - rc 0x%X, a_time %u\n", __LINE__, __FILE__, __FUNCTION__, rc, OSTimeGetInMilliSecs());
    }

    if(videoProgram.settings.pidChannel)
    {
        rc = NEXUS_SimpleVideoDecoder_SetStcChannel(videoDecoder, stcChannel);
        printf("%d %s>>CAN - %s() - rc 0x%X \n", __LINE__, __FILE__, __FUNCTION__, rc);

        rc = NEXUS_SimpleVideoDecoder_Start(videoDecoder, &videoProgram);
        printf("%d %s>>CAN - %s() - rc 0x%X, v_time %u\n", __LINE__, __FILE__, __FUNCTION__, rc, OSTimeGetInMilliSecs());

    }
}

static void lock_changed_callback(void *context, int param)
{
    printf("%d %s>>%s() - CAN\n", __LINE__, __FILE__, __FUNCTION__);
}

static void async_status_ready_callback(void *context, int param)
{
    printf("%d %s>>%s() - CAN\n", __LINE__, __FILE__, __FUNCTION__);
}

#include "nexus_file_fifo.h"
#include "nexus_recpump.h"
#include "nexus_record.h"

static int set_fifo_settings(NEXUS_FifoRecordHandle fifofile, unsigned interval, unsigned maxBitRate)
{
    NEXUS_Error                 rc = 1;
    NEXUS_FifoRecordSettings    fifoRecordSettings;

    printf("%d %s>>%s() - fifofile  0x%X\n", __LINE__, __FILE__, __FUNCTION__, fifofile);

    /* aychella/15Oct2018 - For testing */
#if 1
    NEXUS_FifoRecord_GetSettings(fifofile, &fifoRecordSettings);

    printf("line_no %d, interval %d, data %d %d, index %d %d\n",
                                        __LINE__,
                                        fifoRecordSettings.interval,
                                        fifoRecordSettings.data.soft,
                                        fifoRecordSettings.data.hard,
                                        fifoRecordSettings.index.soft,
                                        fifoRecordSettings.index.hard);

    fifoRecordSettings.interval = interval * 60;

/* aychella/15Oct2018 - For testing */
#if 0
#define B_DATA_ALIGN  ((188/4)*4096)
    fifoRecordSettings.data.soft    = /*(uint64_t)*/fifoRecordSettings.interval * (maxBitRate / 8);
    fifoRecordSettings.data.hard    = fifoRecordSettings.data.soft * 2;

    printf("line_no %d, interval %d, data %d %d, index %d %d\n",
                                        __LINE__,
                                        fifoRecordSettings.interval,
                                        fifoRecordSettings.data.soft,
                                        fifoRecordSettings.data.hard,
                                        fifoRecordSettings.index.soft,
                                        fifoRecordSettings.index.hard);

    fifoRecordSettings.data.soft -= fifoRecordSettings.data.soft % B_DATA_ALIGN;
    fifoRecordSettings.data.hard -= fifoRecordSettings.data.hard % B_DATA_ALIGN;
    fifoRecordSettings.index.soft = fifoRecordSettings.data.soft / 20;
    fifoRecordSettings.index.hard = fifoRecordSettings.index.soft * 2;

    printf("line_no %d, interval %d, data %d %d, index %d %d\n",
                                        __LINE__,
                                        fifoRecordSettings.interval,
                                        fifoRecordSettings.data.soft,
                                        fifoRecordSettings.data.hard,
                                        fifoRecordSettings.index.soft,
                                        fifoRecordSettings.index.hard);

    rc = NEXUS_FifoRecord_SetSettings(fifofile, &fifoRecordSettings);

#endif /* #if 0 */

#endif /* #if 0 */


    printf("rc %d, timeshift %d minutes, %d Mbps for file limit of %d MB\n", rc, interval, maxBitRate/1024/1024, (unsigned)(fifoRecordSettings.data.soft/1024/1024));
    //printf("%d %s>>%s() - timeshift %d minutes, %d Mbps for file limit of %d MB\n", __LINE__, __FILE__, __FUNCTION__, interval, maxBitRate/1024/1024, (unsigned)(fifoRecordSettings.data.soft/1024/1024));
    return 0;
}

void timeshift_record(void)
{
    NEXUS_Error                     rc                  = NEXUS_SUCCESS;
    NEXUS_ParserBand                parserBand          = 0;
    NEXUS_RecpumpOpenSettings       recpumpOpenSettings = {0};
    NEXUS_RecordPidChannelSettings  pidSettings         = {0};
    NEXUS_RecordSettings            recordSettings      = {0};
    NEXUS_PidChannelSettings        pidChannelSettings  = {0};

    NEXUS_RecordHandle              record;
    NEXUS_RecpumpHandle             recpump;

    NEXUS_PidChannelHandle          v_pidChannel;
    NEXUS_PidChannelHandle          a_pidChannel;
    NEXUS_PidChannelHandle          pcr_pidChannel;

    NEXUS_FifoRecordHandle          fifofile = NULL;
    NEXUS_FileRecordHandle          file     = NULL;

    fifofile = NEXUS_FifoRecord_Create(TSHIFT_F_NAME, NULL);
    printf("%d %s>>%s() - fifofile  0x%X, %s %s\n", __LINE__, __FILE__, __FUNCTION__, fifofile, TSHIFT_F_NAME, TSHIFT_I_NAME);

    set_fifo_settings(fifofile, TSHIFT_REC_IN_MINUTES, 5 * 1024 * 1024);
    printf("%d %s>>%s() - file 0x%X\n", __LINE__, __FILE__, __FUNCTION__, file);
    sleep(2);
    file = NEXUS_FifoRecord_GetFile(fifofile);
    printf("%d %s>>%s() - file 0x%X\n", __LINE__, __FILE__, __FUNCTION__, file);
    sleep(2);

    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);

    parserBand = g_parserBand;
    printf("%d %s>>%s() - parserBand 0x%X\n", __LINE__, __FILE__, __FUNCTION__, parserBand);

    NEXUS_Recpump_GetDefaultOpenSettings(&recpumpOpenSettings);
    recpumpOpenSettings.data.bufferSize         = 192512 * 8 * 4;
    recpumpOpenSettings.data.dataReadyThreshold = recpumpOpenSettings.data.bufferSize / 4;

    if(NULL == (recpump = NEXUS_Recpump_Open(NEXUS_ANY_ID, &recpumpOpenSettings)))
    {
        printf("%d %s>>%s() - unable to open recpump\n", __LINE__, __FILE__, __FUNCTION__);
        return -1;
    }

    if(NULL == (record = NEXUS_Record_Create()))
    {
        printf("%d %s>>%s() - unable to create record\n", __LINE__, __FILE__, __FUNCTION__);
        return -1;
    }
    NEXUS_Record_GetSettings(record, &recordSettings);
    recordSettings.recpump = recpump;

    recordSettings.recpumpSettings.timestampType        = NEXUS_TransportTimestampType_eNone;
    recordSettings.recpumpSettings.outputTransportType  = NEXUS_TransportType_eTs;

    NEXUS_Record_SetSettings(record, &recordSettings);

    /* Video PID settings */
    NEXUS_Record_GetDefaultPidChannelSettings(&pidSettings);
    NEXUS_PidChannel_GetDefaultSettings(&pidChannelSettings);

    pidSettings.recpumpSettings.pidType                     = NEXUS_PidType_eVideo;
    pidSettings.recpumpSettings.pidTypeSettings.video.index = true;
    pidSettings.recpumpSettings.pidTypeSettings.video.codec = TSHIFT_REC_VID_CODEC;
    v_pidChannel = NEXUS_PidChannel_Open(parserBand, TSHIFT_REC_VID_PID, &pidChannelSettings);
    NEXUS_Record_AddPidChannel(record, v_pidChannel, &pidSettings);

    /* Audio PID settings */
    NEXUS_Record_GetDefaultPidChannelSettings(&pidSettings);
    pidSettings.recpumpSettings.pidType = NEXUS_PidType_eAudio;
    a_pidChannel = NEXUS_PidChannel_Open(parserBand, TSHIFT_REC_AUD_PID, &pidChannelSettings);
    NEXUS_Record_AddPidChannel(record, a_pidChannel, &pidSettings);

    rc = NEXUS_Record_Start(record, file);
    printf("%d %s>>%s() - rc %d\n", __LINE__, __FILE__, __FUNCTION__, rc);
    sleep(300);

    return rc;
}

HDI_STATUS FrontEndInit_test(void)
{
    int                             i               = 0;
    uint16_t                        numRecPumps     = 0;
    NEXUS_Error                     nerror          = NEXUS_SUCCESS;
    NEXUS_TransportCapabilities     capabilities    = {0};

    /* query nexus for frontend capabilities and add to tuner lists */
    NEXUS_FrontendHandle            hFrontend         = NULL;
    NEXUS_FrontendAcquireSettings   settings        = {0};
    NEXUS_FrontendSatelliteSettings satSettings        = {0};
    NEXUS_FrontendQamSettings       qamSettings     = {0};
    NEXUS_FrontendCapabilities      frontendCapabilities;

    satSettings_struct                sat_settings    = {0};

    NxClient_JoinSettings    joinSettings    = {0};

    NxClient_GetDefaultJoinSettings(&joinSettings);

    snprintf(joinSettings.name, NXCLIENT_MAX_NAME, "%s", "evo_middleware");

    printf("%s : %d | running nexus client join \n",__func__,__LINE__);
    nerror = NxClient_Join(&joinSettings);

    memset(gTunerInfo, 0, NEXUS_MAX_FRONTENDS * sizeof(NEXUS_SHIM_RF_FRONTEND));

    printf("%d %s>>CAN - %s() - NEXUS_MAX_FRONTENDS  %d\n", __LINE__, __FILE__, __FUNCTION__, NEXUS_MAX_FRONTENDS);

    NEXUS_GetTransportCapabilities(&capabilities);

    printf("%d %s>>%s() - %d %d %d %d %d %d %d %d %d %d %d %d\n",
                __LINE__, __FILE__, __FUNCTION__,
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

    //for (i = 0; i < NEXUS_MAX_FRONTENDS; i++)
    {
        NEXUS_Frontend_GetDefaultAcquireSettings(&settings);
        settings.mode   = NEXUS_FrontendAcquireMode_eByIndex;
        settings.index  = NEXUS_InputBand_e0;

        hFrontend   = NEXUS_Frontend_Acquire(&settings);
        g_hFrontend = hFrontend;

        printf("%d %s>>CAN - %s() - i %d, hFrontend 0x%X\n", __LINE__, __FILE__, __FUNCTION__, i, hFrontend);

        configure_parserband((void *)g_hFrontend);

        if (NULL != hFrontend)
        {
            memset(&frontendCapabilities, 0, sizeof(frontendCapabilities));

            NEXUS_Frontend_GetCapabilities(hFrontend, &frontendCapabilities);

            printf("%d %s>>i %d, analog %d, ifd %d, ifdac %d, qam %d, docsis %s, vsb %d, sat %d, out %d, upstr %d, ofdm %d, scan %d\n",
                                                                    __LINE__,
                                                                    __FILE__,
                                                                    i,
                                                                    frontendCapabilities.analog,
                                                                    frontendCapabilities.ifd,
                                                                    frontendCapabilities.ifdac,
                                                                    frontendCapabilities.qam,
                                                                    frontendCapabilities.docsis,
                                                                    frontendCapabilities.vsb,
                                                                    frontendCapabilities.satellite,
                                                                    frontendCapabilities.outOfBand,
                                                                    frontendCapabilities.upstream,
                                                                    frontendCapabilities.ofdm,
                                                                    frontendCapabilities.scan);
            //break;
            //hFrontend = NULL;
        }
    }

    NEXUS_Frontend_GetDefaultSatelliteSettings(&satSettings);
    satSettings.frequency               = 1232000000;
    satSettings.mode                    = NEXUS_FrontendSatelliteMode_eDvb;
    satSettings.symbolRate              = 30000000; // 27500000;
    satSettings.lockCallback.callback   = NULL; //lock_callback;
    satSettings.lockCallback.context    = NULL; //hFrontend;

    //NEXUS_StartCallbacks(hFrontend);

    nerror = NEXUS_Frontend_TuneSatellite(hFrontend, &satSettings);
    printf("%d %s>>CAN - %s() - nerror %d\n", __LINE__, __FILE__, __FUNCTION__, nerror);
    sleep(1);

    while (1)
    {
        NEXUS_FrontendSatelliteStatus satStatus;

        nerror = NEXUS_Frontend_GetSatelliteStatus(hFrontend, &satStatus);
        if (nerror) {
            printf("unable to read status\n");
        }
        else {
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

            //NEXUS_Frontend_ResetStatus(hFrontend);
            break;
        }
        break;
    }
    printf("%d %s>>CAN - %s() - sleep 5 secs\n", __LINE__, __FILE__, __FUNCTION__);
    sleep(1);

    //get_section((void *)hFrontend, g_parserBand);

    printf("%d %s>>CAN - %s() - sleep 5 secs\n", __LINE__, __FILE__, __FUNCTION__);

    //play_av(g_parserBand);

    timeshift_record();

    //sleep(60);
    //Record_pids(g_parserBand);

    sleep(25);
    printf("%d %s>>CAN - %s() - nerror %d\n", __LINE__, __FILE__, __FUNCTION__, nerror);
}

enum {
    PID_INDEX_eVideo,
    PID_INDEX_eAudio,
    PID_INDEX_eSubtitle,
    PID_INDEX_ePAT,
    PID_INDEX_ePMT,
    PID_INDEX_eMax
};

#define CHUNK_SIZE        (188 * 128)
#define CHUNK_COUNT       (128)

static void data_dataready_callback(void *context, int param)
{
    void                 *pBuffer        = NULL;
    size_t                buffer_length     = 0;
    NEXUS_Error            err                = 0,
                        err_1            = 0;
    NEXUS_RecpumpHandle handle             = (NEXUS_RecpumpHandle)context;
    int                 written_len     = 0;
    static FILE         *fd_write         = NULL;

    err = NEXUS_Recpump_GetDataBuffer(handle, &pBuffer, &buffer_length);

    if(fd_write == NULL)
    {
        fd_write =fopen("data.ts","wb");
        if(fd_write == NULL)
        {
            printf("file open in wb+ failed\n");
        }
    }
    written_len = fwrite(pBuffer, 1, buffer_length, fd_write);

    err_1 = NEXUS_Recpump_DataReadComplete(handle,buffer_length);

    printf("DATA : handle 0x%X, err %d, err_1 %d, pBuffer 0x%X, buffer_length %d, written_len %d\n",
            handle, err, err_1, pBuffer, buffer_length, written_len);
}

static void index_dataready_callback(void *context, int param)
{
    void                 *pBuffer        = NULL;
    size_t                buffer_length     = 0;
    NEXUS_Error            err                = 0,
                        err_1            = 0;
    NEXUS_RecpumpHandle handle             = (NEXUS_RecpumpHandle)context;
    int                 written_len     = 0;
    static FILE         *fd_write         = NULL;

    err = NEXUS_Recpump_GetIndexBuffer(handle, &pBuffer, &buffer_length);

    if(fd_write == NULL)
    {
        fd_write =fopen("index.dat", "wb");
        if(fd_write == NULL)
        {
            printf("file open in wb+ failed\n");
        }
    }
    written_len = fwrite(pBuffer, 1, buffer_length, fd_write);

    err_1 = NEXUS_Recpump_IndexReadComplete(handle,buffer_length);

    printf("INDEX : handle 0x%X, err %d, err_1 %d, pBuffer 0x%X, buffer_length %d, written_len %d\n",
            handle, err, err_1, pBuffer, buffer_length, written_len);
}


static void overflow_callback(void *context, int param)
{
    printf("overflow %s\n", (const char *)context);
}

#define VIDEO_PID   0x59B
#define AUDIO_PID   0x59C

void Record_pids(NEXUS_ParserBand parserBand)
{
    int err;
    NEXUS_RecpumpOpenSettings     openSettings;
    NEXUS_RecpumpSettings         recpumpSettings;
    NEXUS_RecpumpHandle         recpump = NULL;
    NEXUS_PidChannelHandle         pidChannel[PID_INDEX_eMax] = {0};
    NEXUS_RecpumpStatus         status;

    /* Open Audio and Video PIDs */
    pidChannel[PID_INDEX_eVideo] = NEXUS_PidChannel_Open(parserBand, VIDEO_PID, NULL);
    pidChannel[PID_INDEX_eAudio] = NEXUS_PidChannel_Open(parserBand, AUDIO_PID, NULL);

    NEXUS_Recpump_GetDefaultOpenSettings(&openSettings);
    openSettings.data.alignment                    = 12;
    openSettings.data.atomSize                     = CHUNK_SIZE;
    openSettings.data.bufferSize                 = (CHUNK_COUNT * CHUNK_SIZE);
    openSettings.data.dataReadyThreshold        = CHUNK_SIZE;

    recpump = NEXUS_Recpump_Open(0, &openSettings);
    printf("%d %s>>%s() - recpump 0x%X\n", __LINE__, __FILE__, __FUNCTION__, recpump);

    NEXUS_Recpump_GetSettings(recpump, &recpumpSettings);
    recpumpSettings.data.dataReady.callback        = data_dataready_callback;
    recpumpSettings.data.dataReady.context         = recpump;
    recpumpSettings.index.dataReady.callback     = index_dataready_callback;     /* same callback */
    recpumpSettings.index.dataReady.context     = recpump;                         /* same event */
    recpumpSettings.data.overflow.callback         = overflow_callback;
    recpumpSettings.data.overflow.context         = "data";
    recpumpSettings.index.overflow.callback     = overflow_callback;
    recpumpSettings.index.overflow.context         = "index";

    err = NEXUS_Recpump_SetSettings(recpump, &recpumpSettings);
    printf("%d %s>>%s() - err %d\n", __LINE__, __FILE__, __FUNCTION__, err);

    /* Open Audio and Video PIDs */
    {
        NEXUS_RecpumpAddPidChannelSettings pidSettings;

        NEXUS_Recpump_GetDefaultAddPidChannelSettings(&pidSettings);

        pidSettings.pidType                        = NEXUS_PidType_eVideo;
        pidSettings.pidTypeSettings.video.index = true;
        pidSettings.pidTypeSettings.video.codec = NEXUS_VideoCodec_eMpeg2;

        err = NEXUS_Recpump_AddPidChannel(recpump, pidChannel[PID_INDEX_eVideo], &pidSettings);
        printf("%d %s>>%s() - err %d\n", __LINE__, __FILE__, __FUNCTION__, err);

        pidSettings.pidType                        = NEXUS_PidType_eAudio;
        err = NEXUS_Recpump_AddPidChannel(recpump, pidChannel[PID_INDEX_eAudio], &pidSettings);
        printf("%d %s>>%s() - err %d\n", __LINE__, __FILE__, __FUNCTION__, err);
    }
    err = NEXUS_Recpump_Start(recpump);
    printf("%d %s>>%s() - err %d\n", __LINE__, __FILE__, __FUNCTION__, err);

    sleep(60);
    /* To retreive buffer base */
    NEXUS_Recpump_GetStatus(recpump, &status);

    {
        NEXUS_Recpump_Close(recpump);
    }

    return 1;
}
#endif

HDI_STATUS HDIInit_1(ULONG *self_test_result_p)
{
    NEXUS_Error              nerror            = NEXUS_SUCCESS;
    NxClient_JoinSettings    joinSettings    = {0};

    NxClient_GetDefaultJoinSettings(&joinSettings);
    nerror = NxClient_Join(&joinSettings);

    printf("%d %s>>%s() - NxClient_Join() - nerror %d\n", __LINE__, __FILE__, __FUNCTION__, nerror);
    //printf("%s %d | calling FrontEndInit",__func__,__LINE__);
    //FrontEndInit();

    return FEATURE_NOT_SUPPORTED;
}
#else
HDI_STATUS HDIInit_2(ULONG *self_test_result_p)
{
    #error "interface - 2"
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}
#endif

HDI_STATUS HDIPlaceModemOnHook(MODEM_HOOK_STATUSES *hook_status_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIDeallocatePesFilterXt_2(DEVICE_NO device_no, UBYTE pes_data_filter_id)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIConfigurePesFilterXt_2(DEVICE_NO device_no, UBYTE pes_data_filter_id, USHORT filter_qualifier, USHORT pid)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIDisablePesFilterXt_2(DEVICE_NO device_no, UBYTE pes_data_filter_id)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetPcrXt_2(DEVICE_NO demux_device, PCR *pcr_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIAllocatePesFilterXt_2(DEVICE_NO device_no, UBYTE pes_data_filter_id)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIRequestRS232Tx (UBYTE  *buffer_p,
                              USHORT num_bytes,
                              TAG    request_tag,
                              UBYTE  event_qualifier)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDICancelRS232Tx (void)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}


HDI_STATUS HDISetRS232BaudRate (LOW_SPEED_BAUD_RATES baud_rate)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}


HDI_STATUS HDISetRS232FlowControl (FLOW_CONTROL_METHODS flow_control)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}


HDI_STATUS HDISetModemParameters (MODEM_PARAMS *modem_configuration_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}


HDI_STATUS HDIDocsisCMSetMulticastList(UBYTE *pMACAddr, USHORT elems)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIDocsisCMSend(UBYTE *buffer, USHORT length, SFID serviceFlowID)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIDocsisCMDown(void)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIDocsisCMInitialise(CM_TYPE *cable_modem, UBYTE *mac_address)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIDocsisCMOpen(BOOLEAN euroDOCSIS)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}



HDI_STATUS HDIDocsisCMSendDone(    UBYTE *buffer,
                                USHORT length,
                                SFID serviceFlowID,
                                CM_NETWORK_STATUS *error)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSWEnableNetworkDeviceMonitoring(OSWIfName ifName)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}


HDI_STATUS HDIEthernetOpen(void)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}


HDI_STATUS HDIEthernetClose(void)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIEthernetSendDone(UBYTE *buffer, USHORT length, EN_NETWORK_STATUS *error)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetOperatingMode_2(OPERATING_MODES mode)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIConfigurePowerDevice_2(POWER_DEVICE_CONFIG *configuration_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetAVRoutingMode (AV_ROUTING_MODES scart_routing_mode,
                                AV_ROUTING_MODES rf_routing_mode)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetScartPin8 (SCART_PIN8_LEVELS vcr_pin8_level,
                            SCART_PIN8_LEVELS tv_pin8_level)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetWakeupSource_2(ULONG  *wake_up_source_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

/* aychella/10Aug2018 - For testing */
#if 0
HDI_STATUS HDISHIM_RequestSectionAcquisitionXtEx(DEVICE_NO              device_no,
                                                    XCONNECTION        xconnection,
                                                    SUB_TABLE_PARAMS   *sub_table_filter_params_p,
                                                    ACQUISITION_PARAMS *acquisition_filter_params_p,
                                                    USHORT             event_qualifier,
                                                    TAG                request_tag,
                                                    TAG                *acquisition_tag_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}
#endif /* #if 0 */

HDI_STATUS HDICancelSectionAcquisitionXt_2(DEVICE_NO device_no,
                                    TAG acquisition_tag)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_RequestSectionAcquisitionXt_2(
                                            DEVICE_NO                 device_no,
                                            XCONNECTION             xconnection,
                                            SECTION_FILTER_PARAMS     *filter_params_p,
                                            USHORT                  event_qualifier,
                                            TAG                     request_tag,
                                            TAG                      *acquisition_tag_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetLineStatus (LINE_STATUSES *status_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSWGetNetworkIfaceName(OSW_NETWORK_DEV_TYPE OSW_NW_DevType, unsigned int uiPort, OSWIfName OsIfName)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetRfSignalStrengthCapXt_2( RF_FRONT_ENDS front_end,
                                        DEVICE_NO device_no,
                                        RF_STRENGTH_CAPS *strength_caps_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetIRReceiverPower (BOOLEAN state)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_SetSatSingleRFInletMode(BOOLEAN bSingleRFInletModeFlag)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISendDiseqcCommandXt_2(DEVICE_NO     device_no,
                                     USHORT         command_len,
                                    const UBYTE *command,
                                    TAG         tag)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
        return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetAudioPTSXt(DEVICE_NO decoder, PTS * audio_pts)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetVideoPTSXt(DEVICE_NO decoder, PTS * video_pts)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetTsBufferInputThresholdXt (RF_FRONT_ENDS     front_end,
                                           DEVICE_NO         device_no,
                                           ULONG             high_threshold,
                                               ULONG             low_threshold)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetTsBufferLevelXt(RF_FRONT_ENDS front_end,
                                 DEVICE_NO device_no,
                                 ULONG *buffer_level_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSWTestPnPMassStorageDevice(UBYTE device_no, OSW_PNP_MSD_TEST_TYPE test_type, UBYTE *request_id)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_ConfigurePCMMixWeightWithAudioDecoder(DEVICE_NO dev_no,PCMPLAYER_DESC  pcmplayer_list)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_EnablePCMMixing(DEVICE_NO dev_no,BOOLEAN enable)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_SetPcmSilenceThreshold(DEVICE_NO dev_no,BYTE threshold)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIDisableClockSyncDecoderLock(DEVICE_NO decoder)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIEnableClockSyncDecoderLock(DEVICE_NO decoder)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIDisablePcrRecoveryXt_2(DEVICE_NO demux_device)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIEnablePcrRecoveryXt_2(DEVICE_NO demux_device)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIDeactivateRfFrontEndXt_2(XCONNECTION        xconnection,
                                        RF_FRONT_ENDS     front_end,
                                        DEVICE_NO         device_no)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIActivateRfFrontEndXt_2(XCONNECTION         xconnection,
                                    RF_FRONT_ENDS     front_end,
                                    DEVICE_NO         device_no)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIMSetXconnHandle(PRODUCER_DEV_TYPE device_type, DEVICE_NO device_no, XCONNECTION xconn, XCONNECTION_HANDLE xconn_handle)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIRequestIPLockXt (DEVICE_NO ipfe_no, ACTION_TYPE action, IP_ADDRESS_FILTER_LIST* addr_filter_list_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

/* aychella/08Oct2018 - For testing */
#if 0
HDI_STATUS HDIStartPlayXt(TAG handle)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}
#endif /* #if 0 */

HDI_STATUS  HDISelectLnbPolarisationControlXt_2(RF_FRONT_ENDS     front_end,
                                            DEVICE_NO             device_no,
                                            POLARISATION_MODES     mode)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIActivateLnb22KHzToneXt_2(RF_FRONT_ENDS     front_end,
                                        DEVICE_NO     device_no,
                                        BOOLEAN     state)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetDigitalLockCapability(DIGITAL_FRONTEND_CAPS *digital_capability_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetRfSignalStrengthXt_2(RF_FRONT_ENDS front_end,
                                DEVICE_NO device_no,
                                UBYTE *signal_strength_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetRfCNRXt_2(RF_FRONT_ENDS front_end, DEVICE_NO device_no, UBYTE *cnr_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS    HDISetLnbPolarisationXt_2(RF_FRONT_ENDS     front_end,
                                    DEVICE_NO         device_no,
                                    POLARISATION     signal_polarisation)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIRequestSatLockXtEx_2(DEVICE_NO                 device_no,
                             MODULATION_PARAMS_EX     *modulation_p,
                             RATE_PARAMS             *rate_p)
{
        printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
        return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS    HDIRequestSatLockXt_2(DEVICE_NO device_no,
                                MODULATION_PARAMS *modulation_p,
                                RATE_PARAMS    *rate_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIRequestDigitalLockXt_2(DEVICE_NO device_no, DIGITAL_TUNE_REQUEST *request_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetDemuxInputBufferSizeXt(DEVICE_NO demux, ULONG * size)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIMReSetXconnHandle(PRODUCER_DEV_TYPE device_type, DEVICE_NO device_no, XCONNECTION xconn)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIStopIEC958AC3AudioXt(DEVICE_NO decoder)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIStartIEC958AC3AudioXt(DEVICE_NO decoder)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetRFModulatorFrequency(ULONG vision_carrier)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetScartVideoFormat (SCART_VIDEO_FORMATS vcr_video_format,
                                   SCART_VIDEO_FORMATS tv_video_format)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIPlaySoundFileInLoop (DEVICE_NO     decoder,
                                  AUDIO_TYPE     audio_type,
                                  UBYTE         *audio_sample,
                              ULONG         number_of_bytes,
                              ULONG         event_qualifier,
                              ULONG         loop_count)
{
        printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
        return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIPreventTaping(BOOLEAN taping_prevented)
{
        printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
        return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetAntiTapingParams(ANTI_TAPING_PARAMS* anti_taping_p)
{
        printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
        return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetClosedCaptioningModeXt(DEVICE_NO decoder, BOOLEAN captioning_state)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
        return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_SetXconnParam(XCONNECTION xconnection, PARAM_INFO_TYPE param_info_type, void *param_info)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

/* aychella/08Oct2018 - For testing */
#if 0
HDI_STATUS HDIGetPlayPositionXt(TAG tag, ULONG *offset_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}
#endif /* #if 0 */

/* aychella/08Oct2018 - For testing */
#if 0
HDI_STATUS HDISetPlayPositionXt(TAG tag, OFFSET_TYPE offset_type, LONG value)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}
#endif /* #if 0 */


/* aychella/08Oct2018 - For testing */
#if 0
HDI_STATUS HDISetPlaySpeedXt(TAG tag, LONG speed)
{
        printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
        return FEATURE_NOT_SUPPORTED;
}
#endif /* #if 0 */

/* aychella/08Oct2018 - For testing */
#if 0
HDI_STATUS HDISHIM_OpenPlayXt(XCONNECTION xconnection, SHIM_OPEN_PARAMS *params , TAG *tag_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}
#endif /* #if 0 */

/* aychella/08Oct2018 - For testing */
#if 0
HDI_STATUS HDIStopPlayXt(TAG tag)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}
#endif /* #if 0 */

/* aychella/07Oct2018 - For testing */
#if 0
HDI_STATUS HDICloseFileXt(TAG tag)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}
#endif /* #if 0 */

HDI_STATUS HDISHIM_RegisterIPEventCb (XCONNECTION Xconnection, IP_EVENTNFYCLBK Callback)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_PMTProcessingComplete( XCONNECTION xconnection )
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_GetHDCPStatusXtEx (DEVICE_NO             decoder,
                                        AV_PORT             port,
                                        HDCP_STATE_EX         *xmit_state,
                                        USHORT                 *bstatus,
                                        BOOLEAN             *copy_protected,
                                        HDISHIM_HDCP_VER    *hdcp_ver)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIEnableHDCPXt (DEVICE_NO decoder, AV_PORT port)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIConstrainHDImageSizeXt( DEVICE_NO decoder,
                                      AV_PORT     port,
                                      BOOLEAN     constrain)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetEEDIDBlockXt (DEVICE_NO decoder, AV_PORT port, USHORT block_number)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_GetHDMIPortConfig(DEVICE_NO decoder, AV_PORT port, HDISHIM_HDMI_PortConfig *hdmi_status)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_GetSinkHDCPSupportEx(DEVICE_NO decoder, AV_PORT port, HDISHIM_HDCP_VER *sink_hdcp_ver)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetMixScreenOffsetXt(DEVICE_NO device,
                                    BYTE horizontal,
                                    BYTE vertical)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetIEC958AudioDelay(USHORT Delay)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}


HDI_STATUS HDISHIMEnableVideoport (AV_PORT port,BOOLEAN enable)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}


HDI_STATUS HDIDisableHDCPXt (DEVICE_NO decoder, AV_PORT port)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS  HDISetDecoderContext(DEVICE_NO decoder, HDI_DECODER_CONTEXT *decoder_context)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return OK;
}

HDI_STATUS  HDISwapVideo(DEVICE_NO decoder_a, DEVICE_NO decoder_b)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_SetSevenSegmentDisplayLuminosityLevel( SSDLuminosityLevel    Lumnlevel )
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_GetSevenSegmentDisplayLuminosityLevel( SSDLuminosityLevel *pLumnlevel )
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

// CAN -- NEEDED STT_EV_QUEUE

/* flash sector description */
typedef struct sector_descp
{
  void  *start_sector;
  ULONG size_sector;
} SECTOR_DESCP;


/* flash description */
typedef struct flash_descp
{
  void         *start_main_code;
  void         *start_write_area;
  ULONG        size_write_area;
  USHORT       sectors;
  SECTOR_DESCP *sector_table_p;
} FLASH_DESCP;

#define MAX_FH_SIZE    768
static char         fh_data[MAX_FH_SIZE] = {0};
static FLASH_DESCP  fh_descp = {0};

HDI_STATUS HDIGetFlashDescp( void **flash_descp_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);

    fh_descp.start_write_area = fh_data;
    *flash_descp_p = &fh_descp;
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetBCAAddress( void **bca_address_p)
{



        *bca_address_p = shim_memory_alloc(512 * sizeof(LONG));
        if(*bca_address_p)
        {
        memset(*bca_address_p, 0, (512 * sizeof(LONG)));
        return OK;

        }
        else
            {

            return FEATURE_NOT_SUPPORTED;

        }



}

HDI_STATUS HDIGetFlashDescp2( void **flash_descp_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIResetModem (void)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIDisableOffHookDetection(BOOLEAN disabled)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIDialNumber (UBYTE *number_string_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIRequestModemTx (UBYTE      *buffer_p,
                                 USHORT num_bytes,
                                 TAG    request_tag,
                                 UBYTE  event_qualifier)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_DemuxUnrouteXt_2(DEVICE_NO demux_device, XCONNECTION xconnection)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
        return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIMDisablePesFifoFilter(DEVICE_NO device_no,
                                UBYTE pes_data_filter_id,
                                XCONNECTION xconnection)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIMConfigurePesFifoFilter(DEVICE_NO device_no, UBYTE pes_data_filter_id,
                                  USHORT filter_qualifier,
                                  USHORT pid,
                                  XCONNECTION xconnection)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}


/* aychella/07Oct2018 - For testing */
#if 0
HDI_STATUS HDIOpenPlayXt(XCONNECTION xconnection, UBYTE *path_p, TAG *tag_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}
#endif /* #if 0 */

/* aychella/07Oct2018 - For testing */
#if 0
HDI_STATUS HDISHIM_OpenRecordXt(XCONNECTION xconnection, SHIM_OPEN_PARAMS *params, TAG *tag_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}
#endif /* #if 0 */
#if 0

HDI_STATUS HDISavePmtDataXt(XCONNECTION xconnection, USHORT data_length, UBYTE *pmt_data)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

/* aychella/07Oct2018 - For testing */
HDI_STATUS HDIStartRecordXt(TAG tag)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIStopRecordXt(TAG tag)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}
#endif /* #if 0 */

HDI_STATUS HDISHIM_ControlUsbDevice(DeviceName deviceName, BOOLEAN isEnable)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDICancelModemTx (void)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_WifiGetDeviceCapability(OSWIfName wifiInterfaceName, OSW_PNP_WIFI_DEVICE_CAPS *capabilities)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_WifiGetNumScanResultEntries(OSWIfName wifiInterfaceName,
                                            ULONG     *numEntries)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_WifiGetScanResults(OSWIfName wifiInterfaceName,
                                    ULONG ap_index,
                                    OSW_PNP_WIFI_SCAN_INFO *scanInfo)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_WifiGetApInfo(OSWIfName                         wifiInterfaceName,
                                OSW_PNP_WIFI_MAC_ADDRESS    BSSIDAP,
                                OSW_PNP_WIFI_AP_INFO          *ApInfo)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_WifiGetWpsCredentials(OSWIfName                         wifiInterfaceName,
                                     OSW_PNP_WIFI_AP_CREDENTIALS     *credentials)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_WifiGenerateWpsDevicePwd (OSWIfName                         wifiInterfaceName,
                                         OSW_PNP_WIFI_DEVICE_PASSWORD     *devicePwd)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_WifiGetApConnectionInfo(OSWIfName  wifiInterfaceName, OSW_PNP_WIFI_AP*  ApConnectionInfo)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_WifiGetDiagnostic(OSWIfName wifiInterfaceName,uint32_t diagnosticType, OSW_WIFI_DIAGNOSTIC_DATA *diagnosticData)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_WifiScanRequest(OSWIfName wifiInterfaceName, UBYTE band)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_WifiConnectAp(OSWIfName                     wifiInterfaceName,
                             OSW_PNP_WIFI_AP             *wifiAp,
                             OSW_PNP_WIFI_AP_CONNECT     *encryptionInfo)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_WifiInitiateWpsRegistration (
                                            OSWIfName                     wifiInterfaceName,
                                            OSW_PNP_WIFI_WPS_REGISTER     *registerInfo)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_WifiPowerControl(OSWIfName wifiInterfaceName, OSW_PNP_USB_WIFI_POWER_LEVEL powerState)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_WifiInterfaceConfigure(
                                     OSWIfName                         wifiInterfaceName,
                                     OSW_PNP_WIFI_INTERFACE_CONFIG   interfaceConfig)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_WifiAbortScanRequest(OSWIfName wifiInterfaceName)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_WifiDisconnectAp(OSWIfName wifiInterfaceName)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_WifiCancelWpsRegistration(OSWIfName wifiInterfaceName)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_FlashFileGetSize(const ULONG file_id, ULONG *file_size)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_FlashFileClose(const ULONG file_id)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_FlashCreateDirectory(char* pathname, int perm)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_FlashGetNoOfFiles( char* dirpath,ULONG *no_of_files)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_FlashGetFiles( char* dirpath, HDISHIM_FILE_INFO *filelist,ULONG no_of_instances)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_FlashFileOpen(  const UBYTE       *filename,
                                   int               open_mode,
                                   const BOOLEAN   create,
                                   ULONG           *file_id,
                                   const ULONG       perm)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_FlashFileWrite( const ULONG file_id,
                                   const ULONG offset,
                                   const UBYTE *data,
                                   const ULONG length,
                                   int           whence)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_FlashFileDelete(const UBYTE *filename)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_FlashDeleteDirectory(char* pathname)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_FlashFileRead(const ULONG file_id,
                                 const ULONG offset,
                                 UBYTE       *data,
                                 ULONG       *length,
                                 int         whence)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIDisableDecoderXt_2(DEVICE_NO decoder)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIEnableDecoderXt_2(XCONNECTION xconnection, DEVICE_NO decoder)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_SetHDCPProtocolOrder (HDISHIM_HDCP_VER *hdcp_protocol_list)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

int CDI_TranslateXconnection(unsigned long x_connection, int request_type, char *devfilename)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

#if 0
NDS_STATUS32 RECCTL_OpenRecordControl(NDS_ULONG x_connection,NDS_ULONG *handle)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

NDS_STATUS32 RECCTL_GetProperties(NDS_ULONG handle, NDS_ULONG property_id, NDS_UBYTE *ret_desc_list, NDS_ULONG *ret_desc_list_len)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

NDS_STATUS32 RECCTL_SetCorruptionParams(NDS_ULONG handle, NDS_UBYTE filler_value, NDS_UBYTE start_position)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

NDS_STATUS32 RECCTL_SetupPidsForRecord(NDS_ULONG handle, NDS_UBYTE *descriptors,NDS_ULONG descriptors_length)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

NDS_STATUS32 RECCTL_CloseRecordControl(NDS_ULONG  handle)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}
#endif

HDI_STATUS HDI2CDIEnableOSD( int         decoder,
                              int         viewport,
                              BOOLEAN     enable)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

int HDI2CDIBlenderWaitForHDBlenderVSync(int vSyncCount)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS ContigMemoryInit(size_t heap_size)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

void* ContigMalloc(size_t size)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

const char* GetHDI2CDI_ShimRcsId (void)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_StoreGetNumberOfPartitions(SHIMDeviceName deviceName, uint32_t * const numPartitions)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    *numPartitions = 1;
    return 0;
}

OSW_STATUS OSW_StoreGetDeviceInfoByName(const SHIMDeviceName             deviceName,
                                          OSW_STORAGE_DEVICE_INFO * const deviceInfo)
{
	deviceInfo->device.name     = "/data/data";
	deviceInfo->device.name     = "/NDS/bin/";
	deviceInfo->device.length   = strlen(deviceInfo->device.name);
	deviceInfo->deviceType      = OSW_STORAGE_TYPE_MASS_STORAGE;
	deviceInfo->features        = 0;
	deviceInfo->powerState      = OSW_STORAGE_POWER_NORMAL;
	deviceInfo->sectorCount     = 1000;
	deviceInfo->sectorSize      = 4096;

	return 0;
}

OSW_STATUS OSW_StoreGetPartitionInfo(SHIMDeviceName                      deviceName,
                                      const uint32_t                          partitionNumber,
                                      OSW_STORAGE_PARTITION_INFO * const     partitionInfo)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    partitionInfo->deviceName.name = "/data/data/com.cisco.catis/";
    partitionInfo->deviceName.name = "/NDS/bin/";

    partitionInfo->deviceName.length = strlen(partitionInfo->deviceName.name);
    partitionInfo->features = 0;
    partitionInfo->numSectors = 1000;
    partitionInfo->startSector = 0;
    partitionInfo->type = OSW_STORAGE_PARTITION_FS_EXT_GENERIC;
    return 0;
}

OSW_STATUS OSW_StoreUnmountPartition(const ShimStoragePartitionMountPoint mountPoint,const uint32_t unmountFlags)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_StoreStartPartitionSession(SHIMDeviceName deviceName, ShimStoragePartitionSessionId * const sessionId)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_StoreDeletePartition(const ShimStoragePartitionSessionId         sessionId,
                                    const OSW_STORAGE_PARTITION_INFO * const     partition)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_StoreFinishPartitionSession(const ShimStoragePartitionSessionId sessionId,const int commit)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_StoreCreatePartition(const ShimStoragePartitionSessionId sessionId,
                                    OSW_STORAGE_PARTITION_INFO * const     partition)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_StoreFormatPartition(const OSW_STORAGE_PARTITION_INFO * const partition,const void * const fsData)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_StoreMountPartition(const ShimStoragePartitionMountPoint mountPoint,
                               const OSW_STORAGE_PARTITION_INFO * const partition,
                               const uint32_t mountFlags,
                               const void * const mountData)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

OSW_STATUS OSW_StoreCheckPartition(const OSW_STORAGE_PARTITION_INFO * const partition, const uint32_t checkFlags)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

int iMDM_DEVICE_ResolveID (uint32_t h_media_connection, MDM_DEVICE_TYPE device_type, uint32_t *device_id)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

int iMDM_DEVICE_ResolveName ( uint32_t h_media_connection, MDM_DEVICE_TYPE device_type, char *device_name)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

int Demux_StartStopVideoElementryFilter(XCONNECTION xconn, unsigned char mode)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

int Demux_StartStopAudioElementryFilter(XCONNECTION xconn, unsigned char mode)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_GetOrgVideoStatusXt (DEVICE_NO decoder, VIDEO_STATUS *v_status_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_SetEEDIDPreference(UBYTE  enable)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetHDConstrainedImageSizeXt( DEVICE_NO decoder, AV_PORT port, USHORT horizontal, USHORT vertical)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

#if 1
HDI_STATUS HDIRequestDigitalStatusXt( DIGITAL_TUNE_MODE mode,
                      DEVICE_NO device_no,
                      DIGITAL_LOCK_STATUS *digital_status_p,
                      DIGITAL_TUNE_PARAMS *locked_info_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}
#endif


#if 0
typedef  unsigned char        NDS_UBYTE;
typedef  unsigned short       NDS_USHORT;
typedef  unsigned long        NDS_ULONG;
typedef  unsigned char        NDS_BOOLEAN;

int CAMETA_ExtendedControlFunction( NDS_ULONG                      context_handle,
                                    NDS_ULONG                      request_type,
                                    void                         *request_params,
                                    NDS_ULONG                         request_params_length,
                                    NDS_BYTE                     *additional_desc,
                                    NDS_ULONG                     additional_desc_length)
{

}
#endif

HDI_STATUS ContigMsync(void)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
}

NDS_STATUS X_ShutDownVerifier (int shutdown_type)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return NOT_OK;
}

#ifndef ENABLE_VGC_SESSION_SUPPORT
NDS_STATUS X_PerformVerifierOperation( NDS_ULONG operation_id,
                                       NDS_UBYTE *operation_input_data,
                                       NDS_ULONG operation_input_data_size,
                                       NDS_UBYTE *operation_output_data,
                                       NDS_ULONG *operation_output_data_size )
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return (NOT_OK);
}
#endif /*ENABLE_VGC_SESSION_SUPPORT*/

NEXUS_SHIM_RF_FRONTEND gTunerInfoNexus[NEXUS_MAX_FRONTENDS];

HDI_STATUS FrontEndInit(void)
{
    int                             device_no        = 0;
    int                             fe_index         = 0;
    NEXUS_Error                      nerror            = NEXUS_SUCCESS;

    /* query nexus for frontend capabilities and add to tuner lists */
    NEXUS_FrontendHandle             hFrontend         = NULL;
    NEXUS_FrontendAcquireSettings    settings        = {0};
    NEXUS_FrontendSatelliteSettings satSettings        = {0};

    FRONTEND_CAPABILITIES            capabilties_ex[NEXUS_MAX_FRONTENDS] = {0};

    memset(gTunerInfoNexus, 0, NEXUS_MAX_FRONTENDS * sizeof(NEXUS_SHIM_RF_FRONTEND));

    for(device_no = 0; device_no < NEXUS_MAX_FRONTENDS; ++device_no)
    {
        gTunerInfoNexus[device_no].active_fe_type    = FRONTEND_INVALID;
        gTunerInfoNexus[device_no].fe_type          = FRONTEND_INVALID;
        gTunerInfoNexus[device_no].isMultiModeTuner    = FALSE;
        gTunerInfoNexus[device_no].isInserted       = FALSE;
        gTunerInfoNexus[device_no].satFeIndex       = -1;
        gTunerInfoNexus[device_no].cableFeIndex     = -1;
        gTunerInfoNexus[device_no].TerrFeIndex      = -1;
        gTunerInfoNexus[device_no].phy_dev_no       = 0xff;
        gTunerInfoNexus[device_no].hFrontend        = -1;
    }

    NEXUS_Frontend_GetDefaultAcquireSettings(&settings);
    settings.mode = NEXUS_FrontendAcquireMode_eByIndex;

    for (device_no = 0; device_no < NEXUS_MAX_FRONTENDS; device_no++)
    {
        settings.index = device_no;
        hFrontend       = NEXUS_Frontend_Acquire(&settings);

        if (NULL != hFrontend)
        {
            NEXUS_FrontendCapabilities frontendCapabilities;
            memset(&frontendCapabilities, 0, sizeof(frontendCapabilities));

            NEXUS_Frontend_GetCapabilities(hFrontend, &frontendCapabilities);

            capabilties_ex[device_no].fe_types        = FRONTEND_SATELLITE;;
            capabilties_ex[device_no].device_no        = device_no;
            capabilties_ex[device_no].numOfCaps        = 1;
            capabilties_ex[device_no].pTunerCaps     = shim_memory_alloc((capabilties_ex[device_no].numOfCaps)*sizeof(RF_FE_CAPS));

            if(capabilties_ex[device_no].pTunerCaps == NULL)
            {
                printf("%d %s>>%s() - malloc failed for the size %d\n", __LINE__, __FILE__, __FUNCTION__, ((capabilties_ex[device_no].numOfCaps)*sizeof(RF_FE_CAPS)));
                return NEXUS_OS_ERROR;
            }
            memset(capabilties_ex[device_no].pTunerCaps, 0, ((capabilties_ex[device_no].numOfCaps)*sizeof(RF_FE_CAPS)));

            for(fe_index = 0; fe_index < capabilties_ex[device_no].numOfCaps; ++fe_index)
            {
                capabilties_ex[device_no].pTunerCaps[fe_index].fe_type            = FRONTEND_SATELLITE;
                capabilties_ex[device_no].pTunerCaps[fe_index].min_frequency    = NEXUS_SATELLITE_PEAKSCAN_MIN_FREQ;
                capabilties_ex[device_no].pTunerCaps[fe_index].max_frequency      = NEXUS_SATELLITE_PEAKSCAN_MAX_FREQ;

                gTunerInfoNexus[device_no].phy_dev_no        = device_no;
                gTunerInfoNexus[device_no].fe_type             = FRONTEND_SATELLITE;
                gTunerInfoNexus[device_no].active_fe_type     = FRONTEND_SATELLITE;
                gTunerInfoNexus[device_no].isInserted        = TRUE;
                gTunerInfoNexus[device_no].hFrontend        = hFrontend;

                if(frontendCapabilities.satellite)
                {
                    gTunerInfoNexus[device_no].satFeIndex    = 0; //

                    capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.mode            = SATELLITE_DVB_S;
                    capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.mod            =
                    capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.rolloff        =
                    capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.bLnbVoltage    = TRUE;
                    capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.bLnbCurrent    = FALSE;
                    capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.bLnbPulse        = FALSE;
                }
            }
            hFrontend = NULL;
        }
    }
    CORESetRfFrontendCapabilities(device_no, capabilties_ex);

#if 0
    NEXUS_Frontend_GetDefaultSatelliteSettings(&satSettings);
    satSettings.frequency                = 1130000000;
    satSettings.mode                    = NEXUS_FrontendSatelliteMode_eDvb;
    satSettings.symbolRate                = 27500000;
    satSettings.lockCallback.callback    = lock_callback;
    satSettings.lockCallback.context    = hFrontend;

    nerror = NEXUS_Frontend_TuneSatellite(hFrontend, &satSettings);

    while (1)
    {
        NEXUS_FrontendSatelliteStatus satStatus;
        nerror = NEXUS_Frontend_GetSatelliteStatus(hFrontend, &satStatus);
        if (nerror) {
            printf("unable to read status\n");
        }
        else {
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
            if(satStatus.demodLocked)
                break;
        }
    }
#endif
    printf("%d %s>>CAN - %s() - nerror %d\n", __LINE__, __FILE__, __FUNCTION__, nerror);
    sleep(5);
}


HDI_STATUS HDIDemuxRouteXt_2(DEVICE_NO demux_device,
                                 XCONNECTION xconnection,
                                 PRODUCER_DEV_TYPE prod_type,
                                 DEVICE_NO prod_device,
                                 CONSUMER_DEV_TYPE cons_type,
                                 DEVICE_NO cons_device)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return (NOT_OK);
}

HDI_STATUS HDIDemuxUnrouteXt_2(DEVICE_NO demux_device)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return (NOT_OK);
}

HDI_STATUS HDIRequestSectionAcquisitionXt_2(DEVICE_NO device_no,
                                                SUB_TABLE_PARAMS   *sub_table_filter_params_p,
                                                ACQUISITION_PARAMS *acquisition_filter_params_p,
                                                USHORT             event_qualifier,
                                                TAG                request_tag,
                                                TAG                *acquisition_tag_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return (NOT_OK);
}

HDI_STATUS HDISetConsumerPidsXt_2(DEVICE_NO vdemux_id, UBYTE no_components, ESDESC *pid_list)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return (NOT_OK);
}

HDI_STATUS CORESetRfFrontEndsXt (DEVICE_NO satellite_front_end,
    DEVICE_NO cable_front_end, DEVICE_NO terrestrial_front_end,
                                 DEVICE_NO reserved_1, DEVICE_NO reserved_2)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return (NOT_OK);
}

HDI_STATUS CORESetRfRangeXt (RF_FRONT_ENDS front_end, DEVICE_NO device_no,
    ULONG min_frequency, ULONG max_frequency)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return (NOT_OK);
}

HDI_STATUS CORESetLnbSupportedModesXt (RF_FRONT_ENDS front_end,
    DEVICE_NO device_no, BOOLEAN voltage, BOOLEAN current, BOOLEAN pulse)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return (NOT_OK);
}

HDI_STATUS CORESetDemuxesXt (DEVICE_NO demuxes)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return (NOT_OK);
}

HDI_STATUS CORESetDemuxCapabilitiesXt(DEVICE_NO device_no, DEMUX_CAPABILITY *pcap)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return (NOT_OK);
}


HDI_STATUS HDISHIM_GetHotPlugAvailability(char *pcInterface_name_p, BOOLEAN *pbHot_Plug_Availability_p)
{
    return (NOT_OK);
}

HDI_STATUS HDIEthernetSend(UBYTE *buffer, USHORT length)
{
    return (FEATURE_NOT_SUPPORTED);
}

HDI_STATUS HDIEthernetSetMulticastList(UBYTE *pMACAddr, USHORT elems)
{
    return (FEATURE_NOT_SUPPORTED);
}

void StartVideo(void);

void StartVideo(void)
{
    int device_no = 0;
    int num_pids = 1;

    ESDESC         es_pid;
    HDI_STATUS    HdiErrCode = BERR_NOT_INITIALIZED;

    es_pid.type   = ESD_VIDEO;
    es_pid.es_pid = 577;

    HdiErrCode = HDIDemuxRouteXt( 0, 1, 1, 0, 1, 0);

    if(HdiErrCode)
    {
        printf("%s %d > HDIDemuxRouteXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDIDemuxRouteXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDISetConsumerPidsXt(device_no, num_pids, &es_pid);

    if(HdiErrCode)
    {
        printf("%s %d > HDISetConsumerPidsXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDISetConsumerPidsXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = VIDEO_EnableDecoder( 1, 0);

    if ( BERR_SUCCESS != HdiErrCode )
    {
        printf("%s %d > HDIEnableVideoXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDIEnableVideoXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDIStartVideoXt(device_no);

    if(HdiErrCode)
    {
        printf("%s %d > HDIStartVideoXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDIStartVideoXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }
}


void PlayAudioVideo( void );

void PlayAudioVideo( void )
{
    int device_no     = 0;
    int num_pids    = 3;
    int loopcount    = 0;
    int scale = 5;
    ESDESC         es_pid[3];
    HDI_STATUS    HdiErrCode = BERR_NOT_INITIALIZED;

    AUDIO_STATUS audio_status = {0};

    es_pid[0].type        = ESD_VIDEO;
    es_pid[0].es_pid     = 577;

    es_pid[1].type        = ESD_AUDIO;
    es_pid[1].es_pid     = 578;

    es_pid[2].type        = ESD_PCR;
    es_pid[2].es_pid     = 577;

    int volume[12] = {-20, -15, -10, -5, 0, -5, -10, -15, -20, 0, -10, 0};

    HD_RESOLUTION     resolution;
    ASPECT_RATIOS     aspect_ratio;
    VIDEO_SCAN_MODE scan_mode;

    HdiErrCode = HDIDemuxRouteXt( 0, 1, 1, 0, 1, 0);

    if(HdiErrCode)
    {
        printf("%s %d > HDIDemuxRouteXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDIDemuxRouteXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDISetConsumerPidsXt(device_no, num_pids, &es_pid);

    if(HdiErrCode)
    {
        printf("%s %d > HDISetConsumerPidsXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDISetConsumerPidsXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDIEnableDecoderXt( 1, 0);

    if ( BERR_SUCCESS != HdiErrCode )
    {
        printf("%s %d > HDIEnableDecoderXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDIEnableDecoderXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDIEnableHDIOVideoWindowsXt(device_no,HDMI,0,1);

    if ( BERR_SUCCESS != HdiErrCode )
    {
        printf("%s %d > HDIEnableHDIOVideoWindowsXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDIEnableHDIOVideoWindowsXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDISetHDOutputVideoWindowXt(device_no,HDMI,0,0,640,360);

    if(HdiErrCode)
    {
        printf("%s %d > HDISetHDOutputVideoWindowXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDISetHDOutputVideoWindowXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDIEnableVideoPlaneXt( device_no, 1 );

    if(HdiErrCode)
    {
        printf("%s %d > HDIStartVideoXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDIStartVideoXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDIStartVideoXt(device_no);

    if(HdiErrCode)
    {
        printf("%s %d > HDIStartVideoXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDIStartVideoXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDIStartAudioXt(device_no);

    if(HdiErrCode)
    {
        printf("%s %d > HDIStartAudioXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDIStartAudioXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    sleep(10);

    HdiErrCode = HDIGetHDVideoStatusXt(device_no,HDMI,&resolution,&aspect_ratio,&scan_mode);

    printf("%s %d > VideoStatus EC[%d] Res:H[%d]V[%d] Scanrate[%d] AspectRatio[%d] ScanMode[%d]\n"
                                        ,    __FILE__, __LINE__
                                        ,    HdiErrCode
                                        ,    resolution.horizontal
                                        ,    resolution.vertical
                                        ,    resolution.scan_rate
                                        ,    aspect_ratio
                                        ,    scan_mode );
    while (1)
    {
        HdiErrCode = HDIMoveHDOutputVideoWindowXt(device_no,HDMI,50,50,50,50,scale);

        if(HdiErrCode)
        {
            printf("%s %d > HDISetHDOutputVideoWindowXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

            return ;
        }
        else
        {
            printf("%s %d > HDISetHDOutputVideoWindowXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
        }


        scale+=2;

        sleep(10);

        if (scale>20)
        {
            break;
        }
    }
}

void Test_Set_Resolution(int device_no)
{
    HDI_STATUS        HdiErrCode = BERR_NOT_INITIALIZED;
    HD_RESOLUTION     resolution;
    VIDEO_SCAN_MODE scan_mode;
    int             loop = 1;

    for ( loop = 0; loop < 5; ++loop )
    {
        switch ( loop )
        {
            case 0:
            {
                /*576p -> 720x576p*/
                resolution.horizontal    = 720;
                resolution.vertical        = 576;
                scan_mode = PROGRESSIVE;
            }
                break;

            case 1:
            {
                /*576p -> 720x576p*/
                resolution.horizontal    = 720;
                resolution.vertical        = 576;
                scan_mode = INTERLACED;
            }
                break;

            case 2:
            {
                /*720p -> 1280x720p*/
                resolution.horizontal    = 1280;
                resolution.vertical        = 720;
                scan_mode = PROGRESSIVE;
            }
                break;

            case 3:
            {
                /*1080p->1920x1080p*/
                resolution.horizontal    = 1920;
                resolution.vertical        = 1080;
                scan_mode = PROGRESSIVE;
            }
                break;

            case 4:
            {
                /*1080p->1920x1080i*/
                resolution.horizontal    = 1920;
                resolution.vertical        = 1080;
                scan_mode = INTERLACED;
            }
                break;
        }

        HdiErrCode = HDISetHDResolutionXt(device_no,HDMI,&resolution,scan_mode);

        if(HdiErrCode)
        {
            printf("%s %d > SetHDResolutionXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );
        }
        sleep (20);
    }
}


void VideoSettings( void );

void VideoSettings( void )
{
    int device_no     = 0;
    int num_pids    = 3;
    int loopcount    = 0;
    int scale = 100;
    ESDESC         es_pid[3];
    HDI_STATUS    HdiErrCode = BERR_NOT_INITIALIZED;

    AUDIO_STATUS audio_status = {0};

    es_pid[0].type        = ESD_VIDEO;
    es_pid[0].es_pid     = 577;

    es_pid[1].type        = ESD_AUDIO;
    es_pid[1].es_pid     = 578;

    es_pid[2].type        = ESD_PCR;
    es_pid[2].es_pid     = 577;

    int volume[12] = {-20, -15, -10, -5, 0, -5, -10, -15, -20, 0, -10, 0};

    HD_RESOLUTION     resolution;
    ASPECT_RATIOS     aspect_ratio;
    VIDEO_SCAN_MODE scan_mode;

    HdiErrCode = HDIDemuxRouteXt( 0, 1, 1, 0, 1, 0);

    if(HdiErrCode)
    {
        printf("%s %d > HDIDemuxRouteXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDIDemuxRouteXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDISetConsumerPidsXt(device_no, num_pids, &es_pid);

    if(HdiErrCode)
    {
        printf("%s %d > HDISetConsumerPidsXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDISetConsumerPidsXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDIEnableDecoderXt( 1, 0);

    if ( BERR_SUCCESS != HdiErrCode )
    {
        printf("%s %d > HDIEnableDecoderXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDIEnableDecoderXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDIEnableVideoPlaneXt( device_no, 1 );

    if(HdiErrCode)
    {
        printf("%s %d > HDIStartVideoXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDIStartVideoXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDISetHDInputVideoWindowXt(device_no,HDMI,0,0,640,360);

    if(HdiErrCode)
    {
        printf("%s %d > SetHDInputVideoWindow Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > SetHDInputVideoWindow Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDISetHDOutputVideoWindowXt(device_no,HDMI,0,0,1280,720);

    if(HdiErrCode)
    {
        printf("%s %d > HDISetHDOutputVideoWindowXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDISetHDOutputVideoWindowXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDIEnableHDIOVideoWindowsXt(device_no,HDMI,1,1);

    if ( BERR_SUCCESS != HdiErrCode )
    {
        printf("%s %d > HDIEnableHDIOVideoWindowsXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDIEnableHDIOVideoWindowsXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDIStartVideoXt(device_no);

    if(HdiErrCode)
    {
        printf("%s %d > HDIStartVideoXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDIStartVideoXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    HdiErrCode = HDIStartAudioXt(device_no);

    if(HdiErrCode)
    {
        printf("%s %d > HDIStartAudioXt Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > HDIStartAudioXt Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    while(1)sleep(15);

    return;
}

void Test_AspectRatio(void)
{
    int device_no     = 0;
    int num_pids    = 3;
    int loopcount    = 0;
    int scale = 100;
    ESDESC         es_pid[3];
    HDI_STATUS    HdiErrCode = BERR_NOT_INITIALIZED;

    AUDIO_STATUS audio_status = {0};

    es_pid[0].type        = ESD_VIDEO;
    es_pid[0].es_pid     = 577;

    es_pid[1].type        = ESD_AUDIO;
    es_pid[1].es_pid     = 578;

    es_pid[2].type        = ESD_PCR;
    es_pid[2].es_pid     = 577;

    int volume[12] = {-20, -15, -10, -5, 0, -5, -10, -15, -20, 0, -10, 0};

    HD_RESOLUTION     resolution;
    ASPECT_RATIOS     aspect_ratio;
    VIDEO_SCAN_MODE scan_mode;

    HdiErrCode = HDIDemuxRouteXt( 0, 1, 1, 0, 1, 0);

    Test_Set_Resolution(device_no);

    HdiErrCode = HDISetHDTVAspectRatioXt(device_no,HDMI,AR4_3);

    if(HdiErrCode)
    {
        printf("%s %d > SetHDTVAspectRatio[4:3] Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > SetHDTVAspectRatio[4:3] Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    sleep(10);

    HdiErrCode = HDISetHDTVAspectRatioXt(device_no,HDMI,AR16_9);

    if(HdiErrCode)
    {
        printf("%s %d > SetHDTVAspectRatio[16:9] Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > SetHDTVAspectRatio[16:9] Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    sleep(10);

    for (loopcount = 0; loopcount < 2; ++loopcount)
    {
        HdiErrCode = HDIMoveHDOutputVideoWindowXt(device_no,HDMI,scale,scale,300,300,1);

        if(HdiErrCode)
        {
            printf("%s %d > MoveHDOutputVideoWindow Fail %d \n", __FILE__, __LINE__, HdiErrCode );

            return ;
        }
        else
        {
//            printf("%s %d > MoveHDOutputVideoWindow Suces %d \n", __FILE__, __LINE__, HdiErrCode );
        }


        scale+=50;

        sleep(5);
    }

    HdiErrCode = HDISetHDInputVideoWindowXt(device_no,HDMI,300,300,200,200);


    if(HdiErrCode)
    {
        printf("%s %d > SetHDInputVideoWindow Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > SetHDInputVideoWindow Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    sleep(10);

    HdiErrCode = HDIEnableHDLetterPillarboxXt(device_no,HDMI,1,1);

    if(HdiErrCode)
    {
        printf("%s %d > EnableHDLetterPillarbox Fail %d \n", __FILE__, __LINE__, HdiErrCode );

        return ;
    }
    else
    {
        printf("%s %d > EnableHDLetterPillarbox Suces %d \n", __FILE__, __LINE__, HdiErrCode );
    }

    sleep(10);

    return ;
}


HDI_STATUS HDISHIM_TriggerRefreshStream(XCONNECTION xconnection, SHIM_STREAM_TYPE stream_type)
{
    return NOT_OK;

}


HDI_STATUS HDISHIM_SetEncodingType(DEVICE_NO decoder,ULONG encodingFormat)
{
    return NOT_OK;
}

unsigned int HDISHIM_CurrHDCPProtocol(void)
{
    return 0;
}

unsigned short HDISHIM_BlenderZlistPIPOverOSD(BOOLEAN enable)
{
    return 0;
}

HDI_STATUS HDIActivateFrontPanelLED(LED_TYPE led, BOOLEAN state)
{
    return 0;
}

HDI_STATUS HDISetActiveIRUnit(UBYTE ir_unit)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

HDI_STATUS HDIGetActiveIRUnit(UBYTE *ir_unit_p)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

HDI_STATUS HDIDisplayFrontPanelText (DEVICE_NO device_no, FP_TEXT *fp_text_p)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

HDI_STATUS HDIClearFrontPanelText (DEVICE_NO device_no)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

HDI_STATUS HDIGenerateTone(UBYTE duration)
{
    return 2;
}

HDI_STATUS HDIActivateSevenSegmentDigit(DIGIT_NUMBER digit, DIGIT_DESCP descriptor)
{
    return 2;
}

HDI_STATUS HDISetKeyRepeatPeriod(UBYTE hold_time, UBYTE repeat_period)
{
    return 2;
}

HDI_STATUS    HDIActivateAutoCommandIndicator(BOOLEAN command_state)
{
    return 2;
}


#define NO_OF_CHANNELS  3

typedef struct _RECORD_CHANNEL_INFO
{
    int                     program_id;

    int                     video_pid;
    int                     video_codec;

    int                     audio_pid;
    int                     audio_codec;

    int                     subt_pid;

    unsigned char           file_name[64];
    unsigned char           index_name[64];

    NEXUS_RecordHandle      record;
    NEXUS_FileRecordHandle  file;
    NEXUS_RecpumpHandle     recpump;

    NEXUS_PidChannelHandle  v_pidChannel;
    NEXUS_PidChannelHandle  a_pidChannel;
    NEXUS_PidChannelHandle  subt_pidChannel;

}RECORD_CHANNEL_INFO;

RECORD_CHANNEL_INFO st_rec_channel[NO_OF_CHANNELS] =
{
    {2204, 0x59B, NEXUS_VideoCodec_eH264, 0x59C, NEXUS_AudioCodec_eMpeg, 0x5A2, 0, 0, 0, 0, 0, 0, 0, 0},
    {2081, 0x151, NEXUS_VideoCodec_eH264, 0x152, NEXUS_AudioCodec_eMpeg, 0x153, 0, 0, 0, 0, 0, 0, 0, 0},
    {2206, 0x151, NEXUS_VideoCodec_eH264, 0x152, NEXUS_AudioCodec_eMpeg, 0x153, 0, 0, 0, 0, 0, 0, 0, 0}
};

/* aychella/05Jun2018 - For testing */
#if 0
-rwxrwx--- media_rw media_rw 10059776 2015-01-01 00:03 2081_3376.mpg
-rwxrwx--- media_rw media_rw    72320 2015-01-01 00:03 2081_3376.nav
-rwxrwx--- media_rw media_rw 22908928 2015-01-01 00:03 2204_3379.mpg
-rwxrwx--- media_rw media_rw    35200 2015-01-01 00:03 2204_3379.nav
-rwxrwx--- media_rw media_rw 10129408 2015-01-01 00:03 2206_3381.mpg
-rwxrwx--- media_rw media_rw    73280 2015-01-01 00:03 2206_3381.nav
#endif /* #if 0 */

int record_given_channel(RECORD_CHANNEL_INFO *pst_rec_channel);

int start_record(int index)
{
    printf("%d %s>>%s() - index %d\n", __LINE__, __FILE__, __FUNCTION__, index);

    if(index >= NO_OF_CHANNELS)
    {
        printf("%d %s>>%s() - out of array\n", __LINE__, __FILE__, __FUNCTION__);
        return 1;
    }
    record_given_channel(&st_rec_channel[index]);
}

int record_given_channel(RECORD_CHANNEL_INFO *pst_rec_channel)
{
    NEXUS_Error                     rc                     = NEXUS_SUCCESS;
    NEXUS_ParserBand                 parserBand            = 0;
    NEXUS_RecpumpOpenSettings         recpumpOpenSettings = {0};
    NEXUS_RecordPidChannelSettings     pidSettings         = {0};
    NEXUS_RecordSettings             recordSettings      = {0};
    NEXUS_PidChannelSettings        pidChannelSettings  = {0};
    unsigned int                    time_t              = 0;

    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);

    parserBand = g_parserBand;
    printf("%d %s>>%s() - parserBand 0x%X\n", __LINE__, __FILE__, __FUNCTION__, parserBand);

    //Record_pids(parserBand);
    //sleep(60);

    NEXUS_Recpump_GetDefaultOpenSettings(&recpumpOpenSettings);
    recpumpOpenSettings.data.bufferSize = 192512 * 8;
    recpumpOpenSettings.data.dataReadyThreshold = recpumpOpenSettings.data.bufferSize / 4;

    if(NULL == (pst_rec_channel->recpump = NEXUS_Recpump_Open(NEXUS_ANY_ID, &recpumpOpenSettings)))
    {
        printf("%d %s>>%s() - unable to open recpump\n", __LINE__, __FILE__, __FUNCTION__);
        return -1;
    }

    if(NULL == (pst_rec_channel->record = NEXUS_Record_Create()))
    {
        printf("%d %s>>%s() - unable to create record\n", __LINE__, __FILE__, __FUNCTION__);
        return -1;
    }

    NEXUS_Record_GetSettings(pst_rec_channel->record, &recordSettings);
    recordSettings.recpump = pst_rec_channel->recpump;

    recordSettings.recpumpSettings.timestampType        = NEXUS_TransportTimestampType_eNone;
    recordSettings.recpumpSettings.outputTransportType  = NEXUS_TransportType_eTs;

    NEXUS_Record_SetSettings(pst_rec_channel->record, &recordSettings);

    time_t = OSTimeGet();

    memset(pst_rec_channel->file_name, 0, sizeof(pst_rec_channel->file_name));
    memset(pst_rec_channel->index_name, 0, sizeof(pst_rec_channel->index_name));

    sprintf(pst_rec_channel->file_name, "%d_%d.mpg", pst_rec_channel->program_id, time_t);
    sprintf(pst_rec_channel->index_name, "%d_%d.nav", pst_rec_channel->program_id, time_t);

    printf("%d %s>>%s() - %s %s\n",
                            __LINE__,
                            __FILE__,
                            __FUNCTION__,
                            pst_rec_channel->file_name,
                            pst_rec_channel->index_name);

    pst_rec_channel->file = NEXUS_FileRecord_OpenPosix(pst_rec_channel->file_name, pst_rec_channel->index_name);

    /* Video PID settings */
    NEXUS_Record_GetDefaultPidChannelSettings(&pidSettings);
    NEXUS_PidChannel_GetDefaultSettings(&pidChannelSettings);

    pidSettings.recpumpSettings.pidType                     = NEXUS_PidType_eVideo;
    pidSettings.recpumpSettings.pidTypeSettings.video.index = true;
    pidSettings.recpumpSettings.pidTypeSettings.video.codec = pst_rec_channel->video_codec;
    pst_rec_channel->v_pidChannel = NEXUS_PidChannel_Open(parserBand, pst_rec_channel->video_pid, &pidChannelSettings);
    NEXUS_Record_AddPidChannel(pst_rec_channel->record, pst_rec_channel->v_pidChannel, &pidSettings);

    /* Audio PID settings */
    NEXUS_Record_GetDefaultPidChannelSettings(&pidSettings);
    pidSettings.recpumpSettings.pidType = NEXUS_PidType_eAudio;
    pst_rec_channel->a_pidChannel = NEXUS_PidChannel_Open(parserBand, pst_rec_channel->audio_pid, &pidChannelSettings);
    NEXUS_Record_AddPidChannel(pst_rec_channel->record, pst_rec_channel->a_pidChannel, &pidSettings);

    rc = NEXUS_Record_Start(pst_rec_channel->record, pst_rec_channel->file);
    printf("%d %s>>%s() - rc %d\n", __LINE__, __FILE__, __FUNCTION__, rc);
    //sleep(3);

    return rc;
}

extern NEXUS_SimpleVideoDecoderHandle   ghVideoDecoder;
extern NEXUS_SimpleAudioDecoderHandle   ghAudioDecoder;

#define VIDEO_PID   0x59B
#define AUDIO_PID   0x59C

void play_given_file(void)
{
    NEXUS_Error                             rc;

    NEXUS_PlaypumpHandle                    playpump;
    NEXUS_PlaypumpOpenSettings              playpumpOpenSettings;
    NEXUS_PlaybackHandle                    playback;
    NEXUS_PlaybackSettings                  playbackSettings;
    NEXUS_PlaybackPidChannelSettings        playbackPidSettings;
    NEXUS_FilePlayHandle                    file;

    NEXUS_SimpleVideoDecoderHandle          videoDecoder;// = ghVideoDecoder;
    NEXUS_SimpleAudioDecoderHandle          audioDecoder;// = ghAudioDecoder;
    NEXUS_SimpleVideoDecoderStartSettings   videoProgram;
    NEXUS_SimpleAudioDecoderStartSettings   audioProgram;
    NEXUS_SimpleStcChannelHandle            stcChannel;
    NEXUS_PlaybackStartSettings             playbackStartSettings;

    file = NEXUS_FilePlay_OpenPosix("data.ts", "data.dat");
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
    playbackSettings.playpumpSettings.transportType = NEXUS_TransportType_eTs;
    rc = NEXUS_Playback_SetSettings(playback, &playbackSettings);
    printf("%d %s>>%s() - rc 0x%X\n", __LINE__, __FILE__, __FUNCTION__, rc);

    NEXUS_SimpleAudioDecoder_GetDefaultStartSettings(&audioProgram);
    NEXUS_SimpleVideoDecoder_GetDefaultStartSettings(&videoProgram);

    NEXUS_Playback_GetDefaultPidChannelSettings(&playbackPidSettings);
    playbackPidSettings.pidSettings.pidType = NEXUS_PidType_eAudio;
    playbackPidSettings.pidTypeSettings.audio.simpleDecoder = audioDecoder;
    audioProgram.primary.pidChannel = NEXUS_Playback_OpenPidChannel(playback, AUDIO_PID, &playbackPidSettings);
    audioProgram.primary.codec      = NEXUS_AudioCodec_eMpeg;

    playbackPidSettings.pidSettings.pidType         = NEXUS_PidType_eVideo;
    playbackPidSettings.pidTypeSettings.video.codec = NEXUS_VideoCodec_eMpeg2;
    playbackPidSettings.pidTypeSettings.video.index = true;
    playbackPidSettings.pidTypeSettings.video.simpleDecoder = videoDecoder;
    videoProgram.settings.pidChannel = NEXUS_Playback_OpenPidChannel(playback, VIDEO_PID, &playbackPidSettings);
    videoProgram.settings.codec = NEXUS_VideoCodec_eMpeg2;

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

HDI_STATUS HDIRequestCableLockXt(DEVICE_NO device_no, DVB_CABLE_PARAMS *cable_p)
{
    return 2;
}

HDI_STATUS HDISetCableBandPlanXt(DEVICE_NO device_no, CHANNEL_MODE channel_mode)
{
    return 2;
}


void play_given_file_1(void)
{
    NEXUS_Error                             rc;
    NEXUS_PlaypumpHandle                    playpump;
    NEXUS_PlaypumpOpenSettings              playpumpOpenSettings;
    NEXUS_PlaybackHandle                    playback;
    NEXUS_PlaybackSettings                  playbackSettings;
    NEXUS_PlaybackPidChannelSettings        playbackPidSettings;
    NEXUS_FilePlayHandle                    file;

    NEXUS_PlaybackStartSettings             playbackStartSettings;

    NxClient_AllocSettings                  allocSettings;
    NxClient_AllocResults                   allocResults;
    NxClient_ConnectSettings                connectSettings;
    unsigned                                connectId;
    NEXUS_PidChannelHandle                  stc_pidChannel;
    NEXUS_SimpleStcChannelHandle            stcChannel;
    NEXUS_SimpleVideoDecoderHandle          videoDecoder;
    NEXUS_SimpleVideoDecoderStartSettings   videoProgram;

    NEXUS_SimpleAudioDecoderHandle          audioDecoder;
    NEXUS_SimpleAudioDecoderStartSettings   audioProgram;

    NEXUS_SurfaceClientHandle               hSurfaceClient;
    NEXUS_SurfaceClientHandle               hSurfaceClientVideo;
    NEXUS_SurfaceClientSettings             surfaceClientSettings;
    NEXUS_SimpleStcChannelSettings          stcSettings;

    NxClient_GetDefaultAllocSettings(&allocSettings);
    allocSettings.simpleVideoDecoder    = 1;
    allocSettings.simpleAudioDecoder    = 1;
    allocSettings.surfaceClient         = 1;

    rc = NxClient_Alloc(&allocSettings, &allocResults);
    printf("%d %s>>CAN - %s() - rc 0x%X\n", __LINE__, __FILE__, __FUNCTION__, rc);

    videoDecoder = NEXUS_SimpleVideoDecoder_Acquire(allocResults.simpleVideoDecoder[0].id);
    printf("%d %s>>CAN - %s() - videoDecoder 0x%X \n", __LINE__, __FILE__, __FUNCTION__, videoDecoder);

    audioDecoder = NEXUS_SimpleAudioDecoder_Acquire(allocResults.simpleAudioDecoder.id);
    printf("%d %s>>CAN - %s() - audioDecoder 0x%X \n", __LINE__, __FILE__, __FUNCTION__, audioDecoder);

    hSurfaceClient = NEXUS_SurfaceClient_Acquire(allocResults.surfaceClient[0].id);
    printf("%d %s>>CAN - %s() - hSurfaceClient 0x%X \n", __LINE__, __FILE__, __FUNCTION__, hSurfaceClient);

    hSurfaceClientVideo = NEXUS_SurfaceClient_AcquireVideoWindow(hSurfaceClient, 0);
    printf("%d %s>>CAN - %s() - hSurfaceClientVideo 0x%X \n", __LINE__, __FILE__, __FUNCTION__, hSurfaceClientVideo);

    NEXUS_SurfaceClient_GetSettings(hSurfaceClientVideo, &surfaceClientSettings);

    surfaceClientSettings.composition.contentMode           = NEXUS_VideoWindowContentMode_eFull;
    surfaceClientSettings.composition.virtualDisplay.width  = 1280;
    surfaceClientSettings.composition.virtualDisplay.height = 720;
    surfaceClientSettings.composition.position.width        = 1280;
    surfaceClientSettings.composition.position.height       = 720;
    rc = NEXUS_SurfaceClient_SetSettings(hSurfaceClientVideo, &surfaceClientSettings);
    printf("%d %s>>CAN - %s() - rc 0x%X \n", __LINE__, __FILE__, __FUNCTION__, rc);

    NxClient_GetDefaultConnectSettings(&connectSettings);
    connectSettings.simpleAudioDecoder.id                                   = allocResults.simpleAudioDecoder.id;
    connectSettings.simpleVideoDecoder[0].id                                = allocResults.simpleVideoDecoder[0].id;
    connectSettings.simpleVideoDecoder[0].surfaceClientId                   = allocResults.surfaceClient[0].id;
    connectSettings.simpleVideoDecoder[0].windowId                          = 0;
    connectSettings.simpleVideoDecoder[0].decoderCapabilities.maxFormat     = NEXUS_VideoFormat_eUnknown;
    connectSettings.simpleVideoDecoder[0].decoderCapabilities.maxWidth      = 720;
    connectSettings.simpleVideoDecoder[0].decoderCapabilities.maxHeight     = 480;
    connectSettings.simpleVideoDecoder[0].windowCapabilities.type           = NxClient_VideoWindowType_eMain;
    rc = NxClient_Connect(&connectSettings, &connectId);
    printf("%d %s>>CAN - %s() - rc 0x%X \n", __LINE__, __FILE__, __FUNCTION__, rc);

    file = NEXUS_FilePlay_OpenPosix("006.ts", NULL);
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
    playbackSettings.playpumpSettings.transportType = NEXUS_TransportType_eTs;
    playbackSettings.beginningOfStreamAction = NEXUS_PlaybackLoopMode_ePause;
    playbackSettings.endOfStreamAction = NEXUS_PlaybackLoopMode_ePause;
    rc = NEXUS_Playback_SetSettings(playback, &playbackSettings);
    printf("%d %s>>%s() - rc 0x%X\n", __LINE__, __FILE__, __FUNCTION__, rc);

    NEXUS_SimpleAudioDecoder_GetDefaultStartSettings(&audioProgram);
    NEXUS_SimpleVideoDecoder_GetDefaultStartSettings(&videoProgram);

    NEXUS_Playback_GetDefaultPidChannelSettings(&playbackPidSettings);
    playbackPidSettings.pidSettings.pidType = NEXUS_PidType_eAudio;
    playbackPidSettings.pidTypeSettings.audio.simpleDecoder = audioDecoder;
    audioProgram.primary.pidChannel = NEXUS_Playback_OpenPidChannel(playback, 1857, &playbackPidSettings);
    audioProgram.primary.codec      = NEXUS_AudioCodec_eMpeg;

    playbackPidSettings.pidSettings.pidType         = NEXUS_PidType_eVideo;
    playbackPidSettings.pidTypeSettings.video.codec = NEXUS_VideoCodec_eMpeg2;
    playbackPidSettings.pidTypeSettings.video.index = true;
    playbackPidSettings.pidTypeSettings.video.simpleDecoder = videoDecoder;
    videoProgram.settings.pidChannel = NEXUS_Playback_OpenPidChannel(playback, 1856, &playbackPidSettings);
    videoProgram.settings.codec = NEXUS_VideoCodec_eMpeg2;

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

    rc = NEXUS_Playback_Start(playback, file, NULL);
    printf("%d %s>>%s() - rc 0x%X\n", __LINE__, __FILE__, __FUNCTION__, rc);

    sleep(600);
}


